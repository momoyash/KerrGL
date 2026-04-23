#include "physics.h"
#include <algorithm>

namespace bh {

static constexpr double F_CAM = 1.0 - RS / R_CAM;

std::array<double, 5> deriv(const State& s, double /*L2*/, double Lz) {
    double r  = std::max(s.r, RS * 1.0005);
    double f  = std::max(1.0 - RS / r, 1e-6);
    double st = s.theta;
    double ct = std::cos(st);
    st        = std::sin(st);
    if (std::abs(st) < 1e-7) st = (st >= 0 ? 1.0 : -1.0) * 1e-7;
    double st2 = st * st;
    double r2  = r * r;
    double r3  = r2 * r;

    double dr   = f * s.pr;
    double dth  = s.ptheta / r2;
    double dphi = Lz / (r2 * st2);
    double dpr  = M * E_CAM * E_CAM / (r2 * f * f)
                - M * s.pr * s.pr / r2
                + s.ptheta * s.ptheta / r3
                + Lz * Lz / (r3 * st2);
    double dpth = Lz * Lz * ct / (r2 * st2 * st);

    // Null-geodesic constraint: keep pr on the light-cone
    double rhs = E_CAM * E_CAM / f - (s.ptheta * s.ptheta + Lz * Lz / st2) / r2;
    if (rhs > 0.0) {
        double pr_null = std::copysign(std::sqrt(rhs / f), s.pr);
        if (std::abs((s.pr - pr_null) / pr_null) > 1e-4)
            const_cast<State&>(s).pr = pr_null;
    }
    return {dr, dth, dphi, dpr, dpth};
}

State rk4_step(const State& s, double h, double L2, double Lz) {
    auto k1 = deriv(s, L2, Lz);
    State s2{s.r + 0.5*h*k1[0], s.theta + 0.5*h*k1[1], s.phi + 0.5*h*k1[2],
             s.pr + 0.5*h*k1[3], s.ptheta + 0.5*h*k1[4]};
    auto k2 = deriv(s2, L2, Lz);
    State s3{s.r + 0.5*h*k2[0], s.theta + 0.5*h*k2[1], s.phi + 0.5*h*k2[2],
             s.pr + 0.5*h*k2[3], s.ptheta + 0.5*h*k2[4]};
    auto k3 = deriv(s3, L2, Lz);
    State s4{s.r + h*k3[0], s.theta + h*k3[1], s.phi + h*k3[2],
             s.pr + h*k3[3], s.ptheta + h*k3[4]};
    auto k4 = deriv(s4, L2, Lz);
    return {
        s.r      + h * (k1[0] + 2*k2[0] + 2*k3[0] + k4[0]) / 6.0,
        s.theta  + h * (k1[1] + 2*k2[1] + 2*k3[1] + k4[1]) / 6.0,
        s.phi    + h * (k1[2] + 2*k2[2] + 2*k3[2] + k4[2]) / 6.0,
        s.pr     + h * (k1[3] + 2*k2[3] + 2*k3[3] + k4[3]) / 6.0,
        s.ptheta + h * (k1[4] + 2*k2[4] + 2*k3[4] + k4[4]) / 6.0,
    };
}

RayInit ray_init(double alpha, double beta, double cam_phi) {
    double r   = R_CAM;
    double th  = THETA_CAM;
    double sf  = std::sqrt(F_CAM);
    double st  = std::sin(th);

    double norm = std::sqrt(R_CAM*R_CAM + alpha*alpha + beta*beta);
    double n_r  = -R_CAM / norm;
    double n_ph = -alpha / norm;
    double n_th = -beta  / norm;

    double pr0     = n_r / sf;
    double ptheta0 = r * n_th;
    double Lz      = r * st * n_ph;
    double L2      = ptheta0*ptheta0 + Lz*Lz / std::max(st*st, EPS);

    return {{r, th, cam_phi, pr0, ptheta0}, L2, Lz};
}

double disk_emissivity(double r) {
    if (r < R_ISCO || r > R_DISK) return 0.0;
    double x = R_ISCO / r;
    return std::pow(x, 2.5) * std::exp(-0.04 * (r - R_ISCO));
}

RayResult trace_ray(double alpha, double beta, double cam_phi) {
    auto init    = ray_init(alpha, beta, cam_phi);
    State state  = init.state;
    const double L2 = init.L2;
    const double Lz = init.Lz;

    RayResult result{};
    result.b_impact    = std::sqrt(L2);
    result.final_theta = state.theta;
    result.final_phi   = state.phi;

    double prev_theta = state.theta;
    double prev_r     = state.r;
    double prev_phi   = state.phi;

    for (int step = 0; step < MAX_STEP; ++step) {

        if (state.r <= RS * 1.005) {
            result.captured = true;
            return result;
        }
        if (state.pr > 0.0 && state.r >= R_ESCAPE) {
            result.escaped     = true;
            result.final_theta = state.theta;
            result.final_phi   = state.phi;
            break;
        }

        State next = rk4_step(state, H_STEP, L2, Lz);

        if (next.theta < 0.0) { next.theta = -next.theta;       next.ptheta = -next.ptheta; }
        if (next.theta > PI)  { next.theta = 2.0*PI - next.theta; next.ptheta = -next.ptheta; }
        next.theta = std::clamp(next.theta, 1e-6, PI - 1e-6);
        if (!std::isfinite(next.r)) { result.captured = true; return result; }

        // Photon ring — accumulate proximity to unstable photon orbit at r=3M
        if (std::abs(state.r - 3.0*M) < 0.12*M && state.pr < 0.0) {
            double c = 1.0 - std::abs(state.r - 3.0*M) / (0.12*M);
            result.photon_boost += 0.012 * c * c;
        }

        // Detect accretion disk crossing (equatorial plane: theta = pi/2)
        double cross_prev = prev_theta - 0.5*PI;
        double cross_next = next.theta - 0.5*PI;
        if (cross_prev * cross_next <= 0.0 && result.n_hits < 4) {
            double frac   = std::abs(cross_prev) / (std::abs(cross_prev) + std::abs(cross_next) + EPS);
            double r_hit  = prev_r   + frac * (next.r   - prev_r);
            double ph_hit = prev_phi + frac * (next.phi  - prev_phi);

            if (r_hit >= R_ISCO && r_hit <= R_DISK) {
                double Omega      = std::sqrt(M / (r_hit*r_hit*r_hit));
                double ut_em      = 1.0 / std::sqrt(1.0 - 3.0*M/r_hit + EPS);
                double one_plus_z = ut_em * (E_CAM - Lz * Omega);
                if (one_plus_z <= 0.0) one_plus_z = EPS;

                DiskHit& hit  = result.hits[result.n_hits++];
                hit.r          = r_hit;
                hit.phi        = ph_hit;
                hit.one_plus_z = one_plus_z;
                hit.beaming    = 1.0 / std::pow(one_plus_z, 4.0);
                hit.brightness = disk_emissivity(r_hit);
            }
        }

        prev_theta = next.theta;
        prev_r     = next.r;
        prev_phi   = next.phi;
        state      = next;
    }

    return result;
}

} // namespace bh

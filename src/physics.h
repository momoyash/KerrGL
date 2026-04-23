#pragma once
#include <array>
#include <cmath>

namespace bh
{

    // Physical constants — Schwarzschild metric, geometrized units (M=1, c=G=1)
    constexpr double M = 1.0;
    constexpr double PI = 3.14159265358979323846;
    constexpr double RS = 2.0 * M;                   // Schwarzschild radius
    constexpr double R_ISCO = 6.0 * M;               // Innermost stable circular orbit
    constexpr double R_DISK = 22.0 * M;              // Outer accretion disk edge
    constexpr double R_CAM = 40.0 * M;               // Camera distance
    constexpr double R_ESCAPE = 55.0 * M;            // Ray escape threshold
    constexpr double THETA_CAM = 50.0 * PI / 180.0;  // Camera inclination above equatorial plane
    constexpr double B_CRITICAL = 5.196152422706632; // Critical impact parameter (photon sphere)
    constexpr double E_CAM = 0.9746794;              // Conserved energy per unit mass for camera
    constexpr double EPS = 1e-9;

    // Geodesic state in Boyer-Lindquist / Schwarzschild coordinates
    struct State
    {
        double r;      // radial coordinate
        double theta;  // polar angle (0=north pole, pi/2=equatorial)
        double phi;    // azimuthal angle
        double pr;     // conjugate radial momentum
        double ptheta; // conjugate polar momentum
    };

    // Ray initial conditions derived from a camera pixel
    struct RayInit
    {
        State state;
        double L2; // total angular momentum squared (conserved)
        double Lz; // z-component of angular momentum (conserved)
    };

    // Physics data for a single disk-plane crossing
    struct DiskHit
    {
        double r;          // radial distance at intersection [M]
        double phi;        // azimuthal angle at intersection [rad]
        double one_plus_z; // total redshift factor (1+z): gravitational + Doppler
        double beaming;    // relativistic beaming factor 1/(1+z)^4
        double brightness; // disk emissivity (Novikov-Thorne radial profile)
    };

    // Complete physical result for one traced ray
    struct RayResult
    {
        bool escaped;        // ray reached R_ESCAPE
        bool captured;       // ray fell through event horizon
        double b_impact;     // impact parameter = sqrt(L2)
        double photon_boost; // proximity accumulation near photon sphere r=3M

        // Disk plane crossings (up to 4 — primary + ghost images)
        int n_hits;
        DiskHit hits[4];

        // Final ray direction if escaped (spherical coords)
        double final_theta;
        double final_phi;
    };

    constexpr double H_STEP = 0.07; // RK4 affine-parameter step size
    constexpr int MAX_STEP = 5000;  // maximum integration steps per ray

    // Schwarzschild geodesic derivatives (equation of motion)
    std::array<double, 5> deriv(const State &s, double L2, double Lz);

    // Single 4th-order Runge-Kutta step along the geodesic
    State rk4_step(const State &s, double h, double L2, double Lz);

    // Initialize a ray from camera screen coordinates (alpha, beta).
    // cam_phi rotates the camera azimuthally (0 by default; use for animation).
    RayInit ray_init(double alpha, double beta, double cam_phi = 0.0);

    // Novikov-Thorne-style radial emissivity profile: (R_ISCO/r)^2.5 * exp(...)
    // Returns 0 outside [R_ISCO, R_DISK]. No angular texture — pure physics.
    double disk_emissivity(double r);

    // Trace one ray and return all physical quantities.
    // alpha, beta are signed screen-space distances (field of view = ±14M by default).
    RayResult trace_ray(double alpha, double beta, double cam_phi = 0.0);

} // namespace bh

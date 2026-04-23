# KerrGL — Real-Time Kerr Black Hole Raytracer

A real-time GPU raytracer of a spinning (Kerr) black hole, rendered entirely inside an OpenGL 4.3 compute shader. Null geodesics are integrated with adaptive RK4 in Boyer-Lindquist coordinates using the Carter separation of the Hamilton-Jacobi equation — the same equations used in general-relativistic magnetohydrodynamics codes and the Event Horizon Telescope pipeline.

---

## Features

- **Kerr metric geodesics** — full Boyer-Lindquist coordinates with the Carter constant Q as the third conserved quantity (alongside energy E and z-angular momentum Lz)
- **ZAMO tetrad initial conditions** — photon momenta computed from the Zero Angular Momentum Observer frame, correctly accounting for frame dragging at the camera position
- **Doppler-shifted blackbody disk** — each disk hit computes the relativistic g-factor, shifts the emitted temperature to T_obs = g · T_em, and maps through a Planck/CIE-xy → linear sRGB pipeline; approaching side blueshifts and brightens, receding side redshifts and dims
- **Relativistic beaming** — disk intensity scaled by g⁴; up to 4 lensed disk crossings per ray (secondary/tertiary images), each fading at 0.42×
- **Dynamic ISCO** — inner disk edge tracks the prograde Kerr ISCO, shrinking from 6M (Schwarzschild) to ~1.2M at near-maximal spin
- **Photon ring** — sharp warm-gold glow at the photon orbit radius, bleeds into bloom
- **Volumetric disk thickness** — Gaussian falloff in cos θ gives the disk depth and haze above/below the midplane
- **FBM turbulence** — 5-octave value noise in a Keplerian co-rotating frame drives spiral arms and gas structure
- **HDR pipeline** — compute writes RGBA16F; 6-level bloom mip chain (13-tap Karis-averaged downsample + tent upsample additive) feeds an ACES filmic tonemap + γ 2.2 composite
- **Adaptive RK4** — step size scales with distance from the horizon and disk proximity; ~3× fewer iterations average for equal fidelity
- **Milky Way starfield** — procedural tilted galactic band, bulge, FBM dust lanes, and three star magnitude tiers; bright stars bloom
- **Spacetime grid overlay** — Flamm's paraboloid projected onto the equatorial plane, colored by local curvature
- **2D lensing demo** — standalone `Lensing2D` executable for a top-down Schwarzschild lens view
- **Discrete GPU** — NvOptimus and AmdPowerXpress export symbols ensure the render always runs on the dedicated GPU

---

## Gallery

| a = 0 (Schwarzschild) | a = 0.9 (Kerr) |
|---|---|
| Symmetric disk, photon shadow at r = 6M | Asymmetric beaming, inner disk at ~2.3M, frame-drag shifts photon ring |

---

## Building

**Requirements:** CMake ≥ 3.21, vcpkg, OpenGL 4.3-capable GPU (GTX 900+ / RX 400+ / any RTX)

```bash
git clone <this-repo>
cd KerrGL

cmake -B build -DCMAKE_TOOLCHAIN_FILE=<path/to/vcpkg>/scripts/buildsystems/vcpkg.cmake

cmake --build build --config Release
```

Run:
```bash
./build/Release/KerrGL.exe
```

vcpkg fetches `glfw3`, `glew`, and `glm` automatically.

---

## Controls

| Input | Action |
|---|---|
| Left-drag | Orbit camera around the black hole |
| Scroll | Zoom in / out |
| `G` key | Toggle Newtonian gravity simulation for orbiting stars |
| Right-click (hold) | Same as G |

---

## Configuration

Open `src/main.cpp` and change the constant near the top:

```cpp
static constexpr float SPIN = 0.9f;   // 0 = Schwarzschild, ~0.998 = near-maximal Kerr
```

Rebuild. The spin value propagates to the shader via the Disk UBO and updates the ISCO, horizon radius, photon orbits, and beaming automatically.

| SPIN | ISCO | Event horizon | Notes |
|------|------|---------------|-------|
| 0.0  | 6.0 M | 2.00 M | Schwarzschild limit, symmetric disk |
| 0.9  | 2.32 M | 1.44 M | Strong beaming asymmetry |
| 0.998 | 1.24 M | 1.06 M | Near-maximal, extreme blueshift |

---

## Project Structure

```
KerrGL/
  src/
    main.cpp          — OpenGL host: window, UBOs, bloom pipeline, RK4 orbit sim
    lensing.cpp       — standalone 2D Schwarzschild lensing demo
    physics.h / .cpp  — CPU-side Schwarzschild geodesic reference
  shaders/
    kerr.comp         — GLSL 4.30 compute shader: Kerr geodesics, disk, sky
    grid.vert / .frag — Flamm paraboloid spacetime grid
    post.vert         — shared fullscreen triangle vertex shader
    bloom_down.frag   — 13-tap Karis-averaged downsample
    bloom_up.frag     — 3×3 tent additive upsample
    final.frag        — scene + bloom composite, ACES tonemap, gamma
  CMakeLists.txt
  vcpkg.json
```

---

## Physics

The compute shader traces null geodesics (paths of light) in Kerr spacetime using the first-order Carter form:

```
Σ dr/dλ     = p_r          p_r²    = R(r)  = [E(r²+a²) - aLz]² - Δ[(Lz-aE)² + Q]
Σ dθ/dλ     = p_θ          p_θ²    = Θ(θ)  = Q - cos²θ[a²(1-E²) + Lz²/sin²θ]
Σ dφ/dλ     = -aE + Lz/sin²θ + aP/Δ
dp_r/dλ     = R′(r) / (2Σ)
dp_θ/dλ     = Θ′(θ) / (2Σ)
```

where `Σ = r² + a²cos²θ`, `Δ = r² - 2r + a²`, `P = E(r²+a²) - aLz`, and `λ` is the affine parameter.

Initial momenta are set from the ZAMO tetrad at the camera position, which correctly handles the frame-dragging contribution to the conserved energy `E`. Observed disk color is computed via the g-factor `g = (E - Lz·Ω) · u^t`, shifting the emitted blackbody temperature and scaling intensity by g⁴.

---

## References

- Foundational structure based on [kavan010/black_hole](https://github.com/kavan010/black_hole)
- Kerr geodesic equations: Chandrasekhar, *The Mathematical Theory of Black Holes* (1983), Ch. 7
- Carter constant and separation: Carter, B. (1968), *Phys. Rev.* 174, 1559
- Relativistic disk physics: Novikov & Thorne (1973); Page & Thorne (1974)
- ZAMO tetrad construction: Bardeen, Press & Teukolsky (1972), *ApJ* 178, 347
- Bloom filter: Jimenez, "Next Generation Post Processing in Call of Duty: Advanced Warfare" (2014)
- Blackbody CCT approximation: Krystek & Kim

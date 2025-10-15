# Shallow Water (SWE) in MOOSE — Design and Code Trace

This document describes the formulation, numerical discretization, and code mapping of the
shallow water equations (SWE) implemented under `modules/shallow_water`. It also records
observed behavior and planned improvements, to facilitate expert review.

## 1. Governing Equations

We solve the depth-averaged 2D shallow water equations in conservative form on a fixed bed:

- Conserved variables: U = [h, hu, hv]
  - h: water depth (m)
  - hu, hv: depth-integrated momenta (m^2/s), hu = h u, hv = h v
- Bathymetry: b(x, y) (m), positive upward; free-surface elevation (water level): η = h + b
- Gravity: g (m/s^2)

PDE system:

- Mass:      ∂t h     + ∂x(hu)              + ∂y(hv)              = 0
- Momentum:  ∂t (hu)  + ∂x(hu u + ½ g h^2) + ∂y(hv u)            = -g h ∂x b - τx
- Momentum:  ∂t (hv)  + ∂x(hu v)           + ∂y(hv v + ½ g h^2)  = -g h ∂y b - τy

Friction terms (τx, τy) are optional (e.g., Manning); initially disabled in still-water tests.

## 2. Discretization Overview

- Spatial scheme: cell-centered finite volume (FV) via MOOSE DG interfaces (rDG style).
- Primary unknowns use `family = MONOMIAL`, `order = CONSTANT` (DG0). Inter-cell coupling occurs
  via face fluxes. Higher-order monomial bases for the primary variables are not supported by the
  reconstruction/limiting logic and are not tested. Accuracy beyond first order is achieved via
  MUSCL piecewise-linear reconstruction with limiters, not p-refinement of the FE space.
- Time discretization: standard transient executioner (fully implicit by default in tests).
- Fluxes: numerical Riemann solvers (HLL, HLLC) on faces; bed effects via hydrostatic
  reconstruction of h at faces.
- Well balancing: a hydrostatic correction DGKernel for momentum ensures lake-at-rest (η = const)
  is preserved with hydrostatic reconstruction.

### 2.1 Face state reconstruction

Hydrostatic reconstruction (Audusse et al.) modifies face depths using bed elevations on each
side:

- Given left/right cell states (hL, bL) and (hR, bR), define ηL = hL + bL, ηR = hR + bR, and
  b* = max(bL, bR). Reconstructed face depths:

  hL* = max(0, ηL − b*) ,  hR* = max(0, ηR − b*)

- Momentums are rescaled: (huL*, hvL*) = hL*/hL · (huL, hvL) if hL > 0, similarly on right.
- Riemann problem is solved using [h*, (hu)*, (hv)*] and face normal to produce flux.

### 2.2 Well-balanced correction (momentum)

To compensate for pressure gradient discretization, a face-based hydrostatic correction is
added to momentum residuals:

- Left contribution:  + ½ g (hL^2 − hL*^2) n_component
- Right contribution: − ½ g (hR^2 − hR*^2) n_component

which cancels the discrete bed-slope effect in lake-at-rest (η = const) when paired with the
hydrostatic reconstruction in the flux.

### 2.3 Wet/dry and positivity

- Depth is clipped at h ≥ 0 before reconstruction and wave-speed estimates.
- Small depth threshold `dry_depth` (ε) prevents division by zero; momenta set to zero when
  h < ε for velocity computations.

## 3. Code Map (Files and Responsibilities)

### 3.1 Base app

- `include/base/ShallowWaterApp.h`, `src/base/ShallowWaterApp.C`:
  - Registers all objects labeled for `ShallowWaterApp`.

### 3.2 Materials (properties at faces)

- `SWERDGReconstruction`
  - `include/materials/SWERDGReconstruction.h`, `src/materials/SWERDGReconstruction.C`
  - Computes face-extrapolated values for `[h, hu, hv]`.
  - Supports MUSCL piecewise-linear reconstruction when paired with a slope reconstruction
    and limiter userobject, e.g. `SlopeReconstructionMultiDSWE` with `SlopeLimitingBarthJespersen`
    or `SlopeLimitingVenkatakrishnan`. Falls back to first-order pass-through if no limiter is
    provided.

### 3.3 Numerical fluxes (UserObjects)

- `SWENumericalFluxBase`
  - `include/userobjects/SWENumericalFluxBase.h`, `src/userobjects/SWENumericalFluxBase.C`
  - Base contains `g` and `dry_depth` parameters.

- `SWENumericalFluxHLL`
  - `include/userobjects/SWENumericalFluxHLL.h`, `src/userobjects/SWENumericalFluxHLL.C`
  - Rusanov/HLL flux for SWE; uses hydrostatic reconstruction on face states.

- `SWENumericalFluxHLLC`
  - `include/userobjects/SWENumericalFluxHLLC.h`, `src/userobjects/SWENumericalFluxHLLC.C`
  - HLLC flux for SWE, using normal/tangential decomposition; hydrostatic reconstruction
    applied before calling the solver.

### 3.4 DG Kernels (face contributions)

- `SWEFVFluxDGKernel`
  - `include/dgkernels/SWEFVFluxDGKernel.h`, `src/dgkernels/SWEFVFluxDGKernel.C`
  - Assembles numerical flux on internal faces for variables `[h, hu, hv]`.
  - Reads face values from materials (`h`, `hu`, `hv`, `b`), calls the flux UO, distributes
    contributions to current and neighbor. Requires cell-constant bathymetry and gravity fields
    (supply `b_var` and `gravity` as MONOMIAL/CONSTANT variables).

- `SWEHydrostaticCorrectionDGKernel`
  - `include/dgkernels/SWEHydrostaticCorrectionDGKernel.h`,
    `src/dgkernels/SWEHydrostaticCorrectionDGKernel.C`
  - Adds the Audusse hydrostatic correction to momentum equations on internal faces.

### 3.5 Boundary fluxes and BCs

- Walls (reflective): `SWEWallBoundaryFlux`
  - `include/userobjects/SWEWallBoundaryFlux.h`, `src/userobjects/SWEWallBoundaryFlux.C`
  - Builds a ghost state by reflecting the normal velocity and computes a Rusanov flux with
    pressure to enforce zero normal flow consistently.

- General BC wrapper: `SWEFluxBC`
  - `include/bcs/SWEFluxBC.h`, `src/bcs/SWEFluxBC.C`
  - Applies a `BoundaryFluxBase` UO to `[h, hu, hv]` using face values.
  - Optional `b_var` passes a cell-constant bathymetry as a fourth entry to boundary fluxes.

- Open/outflow (ghost-state Riemann): `SWEOpenBoundaryRiemannFlux`
  - `include/userobjects/SWEOpenBoundaryRiemannFlux.h`, `src/userobjects/SWEOpenBoundaryRiemannFlux.C`
  - Builds boundary ghost state from farfield stage/dry and interior characteristic; calls the same
    HLL/HLLC numerical flux as used internally (with hydrostatic reconstruction). Well-balanced for
    lake-at-rest with variable bathymetry when `b_var` is provided in `SWEFluxBC`.

### 3.6 Sources (optional)

- `SWEBedSlopeSource`
  - `include/kernels/SWEBedSlopeSource.h`, `src/kernels/SWEBedSlopeSource.C`
  - Adds −g h ∇b to momentum; disabled in well-balanced lake-at-rest tests to avoid double
    counting with hydrostatic reconstruction.

- `SWEFrictionSource` (optional Manning friction)
  - `include/kernels/SWEFrictionSource.h`, `src/kernels/SWEFrictionSource.C`

### 3.7 Tests / examples

- `test/tests/still_water/still_water.i`
  - Flat bed; checks lake-at-rest without bed variations.

- MUSCL + limiters examples/tests:
  - `examples/wet_dry/wet_dry_muscl2d.i`, `examples/wet_dry/wet_dry_muscl2d_venkat.i`
  - `examples/dam_break/2d_dam_break_strip_HLLC_MUSCL.i`,
    `examples/dam_break/2d_dam_break_strip_HLLC_MUSCL_venkat.i`

### 3.8 Docs

- Each object has a corresponding page under `doc/content/source/...`
- Module overview: `doc/content/index.md`

## 4. Algorithmic Details

### 4.1 Face normal/tangential decomposition

For HLLC, velocities are decomposed into normal and tangential components relative to the face
normal n = (nx, ny): un = (hu nx + hv ny)/h and ut = (hu tx + hv ty)/h with t = (−ny, nx), to
build normal Riemann states while advecting tangential velocity appropriately.

### 4.2 Wave speeds and wet/dry

- HLLC uses SL ≈ min(unL − cL, unR − cR), SR ≈ max(unL + cL, unR + cR), and an estimate for SM.
- In dry states (h < ε), velocities default to 0 and wave speeds to ±√(g h).

### 4.3 Jacobians

- Flux UOs provide approximate analytic Jacobians (physical flux + simple stabilization), with
  smax treated constant; sufficient for robust Newton.
- Hydrostatic correction DGKernel provides Jacobians w.r.t. h only; cross-coupling is negligible
  for balance purposes.

## 5. Known Issues and Observations

- Periodic tests with DG/FV can drift at domain edges even with very small time steps. Root cause:
  MOOSE’s `[Periodic]` creates nodal DOF constraints for FE fields, but does not create face pairs
  for DG/FV. DGKernels thus do not assemble across periodic faces, effectively leaving “hidden
  walls.” Resolution requires: (a) extending face pairing so periodic faces behave as internal
  faces for DG/FV, or (b) a dedicated periodic-face DGKernel that assembles two-sided flux and
  hydrostatic correction contributions.

## 6. Next Steps / Proposed Fixes

1) Wall well-balancing
   - Implemented boundary hydrostatic correction for momentum as an FV BC
     (`SWEFVHydrostaticCorrectionBC`) to complement the interior elemental correction.
     For reflective walls with identical ghost bathymetry this contribution vanishes,
     but the BC provides the correct hook for nontrivial boundary reconstructions.

2) Periodic with DG
   - Add a periodic-face DGKernel (or extend FaceInfo) so periodic faces are treated exactly
     like interior faces for flux and hydrostatic correction. Use a point locator to find the
     partner element, assemble two-sided residuals and Jacobians.

3) Diagnostics and regression
   - Add `eta_err = eta − eta_ref` with min/max/avg postprocessors to all lake-at-rest tests.
   - Add time-step refinement checks and (optionally) HLL vs. HLLC toggles to gauge sensitivity.

4) Positivity-preserving limiting (optional)
   - Introduce a positivity limiter to guarantee h ≥ 0 after face reconstruction and flux update.

5) (reserved)

## 7. Summary of Design Choices

- FV/DG (cell-centered) chosen for robustness with shocks and wet/dry fronts; interfaces handled
  by numerical Riemann solvers.
- Hydrostatic reconstruction plus a dedicated hydrostatic correction DGKernel for well-balancing.
- Reflective wall BC via ghost-state Riemann flux; will be enhanced to be hydrostatic-consistent.
- Periodic DG support requires explicit face pairing beyond nodal constraints; tabled for now.

---

Please refer to the inline docs for per-class parameters and usage examples (`doc/content`).
This document should provide sufficient context to review the current approach, identify the
remaining source of lake-at-rest imbalance at walls, and evaluate the options for periodic DG.

## 8. Future: Higher-Order DGp Design (not yet implemented)

Goal: extend from DG0 (cell averages) to DGp (p ≥ 1) for `h`, `hu`, `hv`, retaining robustness at
wet/dry fronts and well-balancing with hydrostatic reconstruction.

- FE space and DOFs
  - Use discontinuous FE for primary variables (e.g., `family = LAGRANGE`, `order = FIRST/SECOND`,
    with discontinuous basis), or a higher-order monomial basis where appropriate.
  - Ensure quadrature rules on elements and faces are of sufficient order to integrate p-degree
    polynomials and Riemann-based fluxes accurately.

- Face states and assembly
  - Evaluate variable traces directly from DG polynomials at face quadrature points (no FV-style
    linear reconstruction). The DG face flux kernel (`SWEFVFluxDGKernel`) can accept direct face
    evaluations instead of material-provided reconstructions.
  - Maintain hydrostatic reconstruction at faces using the evaluated left/right `h` and `b`
    values; momentum rescaling remains unchanged.

- Cell-average tracking and well-balancing
  - For lake-at-rest well-balancing and positivity enforcement, access the element-average
    (mean-mode) of `h`; for hierarchical bases this is a DOF, otherwise compute via mass-matrix
    projection. Hydrostatic correction remains as a separate DGKernel operating on face
    contributions.

- Limiting and stabilization for DGp
  - Introduce hierarchical/modal limiters for DG (e.g., Krivodonova moment limiter, TVB-type),
    with a positivity-preserving correction for `h` (e.g., Zhang–Shu) that scales higher modes
    while preserving the cell average.
  - Provide a smooth, AD-friendly limiter option (e.g., Venkatakrishnan-style on reconstructed
    edge values or hierarchical modes) for robust implicit solves.
  - Couple momentum limiting to depth limiting near wet/dry fronts to avoid spurious velocities.

- Time integration
  - Support both implicit and SSP explicit schemes. For explicit DGp, consider SSPRK time
    integrators and CFL control; for implicit, rely on differentiable limiters to preserve
    Newton convergence.

- Code structure and compatibility
  - Add a face-evaluation material or extend `SWERDGReconstruction` to dispatch between (a)
    DG0+MUSCL and (b) DGp direct polynomial traces, controlled via a parameter.
  - Encapsulate cell-average extraction and limiter application in re-usable utilities so the
    flux and hydrostatic correction kernels remain unchanged.

- Validation
  - Smooth convergence tests (manufactured solutions) to verify order p+1 in L2 for smooth flows.
  - Lake-at-rest over variable bathymetry, moving bores, and wet/dry benchmarks with limiters on.

This section outlines design only; no DGp code is presently implemented.

## 9. Finite Volume (FV) vs RDG for SWE

MOOSE includes a native Finite Volume (FV) infrastructure (`FVKernel`, `FVFluxKernel`, `FVFluxBC`,
`FaceArgInterface`, limiters such as Venkatakrishnan). Our current SWE implementation uses
RDG-style DGKernels with DG0 variables and MUSCL reconstruction. Below we weigh both options.

Strengths of MOOSE FV
- Integration: first-class FV support with face-centric assembly (`FaceInfo`), FV kernels/BCs,
  ICs, and postprocessors; potentially simpler code for DG0 unknowns.
- Limiters: built-in limiter framework (including Venkatakrishnan) for face value construction in
  advection; could be leveraged for SWE flux limiting with minimal bespoke code.
- Performance: FV maps naturally to one DOF per cell, reducing shape-function overhead compared to
  FE/DG data paths when staying at DG0.

Strengths of RDG approach (current)
- System flux userobjects: existing SWE fluxes (HLL/HLLC), hydrostatic reconstruction, and
  hydrostatic correction are already implemented and validated in RDG form.
- MUSCL in multi-D: custom reconstruction (`SlopeReconstructionMultiDSWE`) and limiters (including
  Venkatakrishnan and Barth–Jespersen) are tailored to SWE variables, with positivity/robustness
  near wet/dry fronts.
- DGp pathway: RDG provides a more direct path to higher-order DGp extension using the existing
  DGKernel/test/shape infrastructure.

Considerations and uncertainties
- Periodic faces: RDG DGKernels currently do not assemble across periodic pairs; FV’s face pairing
  may or may not resolve this out of the box and would need verification for SWE-style multi-var
  fluxes.
- Multi-variable coupling: FVFluxKernels are typically scalar; SWE needs coupled access to `h`,
  `hu`, `hv`, `b`, and `g` to compute a vector flux. This is feasible (coupled variables in one
  kernel), but requires careful Jacobian assembly similar to the current RDG kernels.
- Well-balancing: Hydrostatic reconstruction and the dedicated hydrostatic correction need to be
  re-implemented in FV. Achievable, but work is non-trivial and should be regression-tested.

Provisional recommendation
- For DG0 (cell-averaged) shallow water, MOOSE FV could simplify the implementation and might
  yield maintainability and potential performance benefits. However, given the existing, tested
  RDG stack (including MUSCL and hydrostatic correction), an immediate switch offers limited user
  value unless FV measurably improves performance, periodic face handling, or code simplicity.
- For future DGp, RDG is the natural foundation. FV would remain DG0-oriented unless extended with
  high-order reconstructions and complex limiters, which begins to overlap with DGp complexity.

If migration to MOOSE FV is pursued, a staged plan could be:
1) Shared flux library: refactor HLL/HLLC + hydrostatic reconstruction into reusable utilities
   callable from both RDG and FV kernels to avoid duplication.
2) FV prototypes: implement `SWEFVFluxKernel` (internal faces) and an FV analog of the hydrostatic
   correction. Reproduce current RDG test matrix (still water, wet/dry, dam-break), compare results
   and performance.
3) Parity and periodic faces: validate periodic boundaries; if FV handles periodic pairs cleanly,
   document this advantage.
4) Decision: if FV shows clear wins for DG0, deprecate the RDG DG0 path in favor of FV while
   retaining RDG as the basis for future DGp. Otherwise, keep RDG as-is.

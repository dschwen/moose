Spherical SWE on a Sphere — Frames, Fluxes, and Coriolis

This note outlines how to extend the current finite‑volume (DG0/MUSCL) shallow‑water
discretization in this module to 2D meshes on the surface of a sphere. The two
key ingredients are: (1) performing all flux computations in a local face‑tangent
frame, and (2) carrying momentum in a local, per‑element tangent basis, with
optional Coriolis forcing as a source term.

1) Geometry and Frames
- Mesh: use `SphereSurfaceMeshGenerator` to produce a 2D surface mesh embedded in 3D.
  Coordinates live in R³, but the PDE is posed on the 2D manifold.
- Per‑element frame {e1,e2,n}:
  - n = normalize(xc) is the outward radial unit (xc: element centroid).
  - e1 = normalize(ref × n), where ref is a fixed vector (e.g. ẑ) with a fallback near the poles.
  - e2 = n × e1 to complete a right‑handed tangent basis.
- Per‑face frame {n_tan, t_tan}:
  - n_tan is the in‑surface unit normal pointing “outward” from the face’s element side.
    Compute by projecting the FaceInfo normal onto the tangent plane and renormalizing.
  - t_tan = n_surf × n_tan (right‑handed, tangent).

This repository introduces a `SphericalFrame` UserObject that provides cached
per‑element frames and per‑face frames to downstream objects (flux kernels,
sources, etc.).

2) State Representation and Transforms
- Variables: keep two scalar momentum components per element, `m1 = h*u1` and `m2 = h*u2`, defined
  along the per‑element basis {e1,e2}. Depth h remains scalar. (An extrinsic 3‑component momentum
  is possible, but not necessary.)
- At a face: rotate each side’s momentum from its element basis into the shared face frame
  {n_tan, t_tan} to form face‑local normal/tangential components (un, ut). Velocities follow as
  u = m/h with the usual dry guards.

3) Fluxes and Well‑Balancing
- Hydrostatic reconstruction (Audusse) is unchanged: reconstruct depths with bathymetry and rescale
  momenta before the Riemann solve.
- HLL/HLLC flux: computed in the face‑local frame using the reconstructed states and the face
  normal/tangent vectors; pressure term is `0.5*g*h^2` acting along the face normal.
- Hydrostatic correction: identical to the planar formulation, but the momentum component which
  receives the correction is the one aligned with `n_tan` (for the given face). Boundary correction
  follows the same rule.

4) Coriolis Forcing (Optional)
- Add a source kernel acting on momentum:
  - Compute latitude from element centroid: `lat = asin(n · ẑ)`.
  - `f = 2*Ω*sin(lat)`; in the local tangent plane, apply `ṁ = f * k × m` with k = n.
  - Numerically this is a ±90° rotation of the 2‑vector (m1,m2) in the {e1,e2} basis.

5) Implementation Path
- Geometry UO: `SphericalFrame` (added here) exposes {e1,e2,n} and {n_tan,t_tan} with caching.
- Flux kernels: update `SWEFVFluxKernel` / `SWEFVHLLCFluxKernel` to consume frames from
  `SphericalFrame` and operate in 3D by projecting onto {n_tan,t_tan} per face.
- Hydrostatic correction: rotate contributions into the correct momentum component using frames.
- Tests: start with spherical lake‑at‑rest (flat and bump bathymetry), then add Coriolis cases.

This approach keeps the existing, robust hydrostatic reconstruction/HLL(HLLC) machinery intact by
working in a face‑local frame, and isolates all spherical geometry concerns in a single, reusable
UserObject.


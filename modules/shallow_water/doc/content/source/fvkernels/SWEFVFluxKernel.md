# SWEFVFluxKernel

!syntax description /FVKernels/SWEFVFluxKernel

## Overview

The kernel discretizes the flux and bed slope terms of the shallow water equations for the water
depth $h$ and the momentum $(hu, hv)$ over a bed of elevation $b$,

!equation id=swe
\begin{aligned}
\frac{\partial h}{\partial t} + \nabla \cdot (h \vec{u}) &= 0, \\
\frac{\partial (h \vec{u})}{\partial t}
  + \nabla \cdot \left(h \vec{u} \otimes \vec{u} + \tfrac{1}{2} g h^2 \mathbf{I}\right)
  &= -g h \nabla b,
\end{aligned}

with the velocity $\vec{u} = (u, v)$ and the gravitational acceleration $g$ (`gravity`).

The kernel is declared once, on `variable = h`, with the momentum variables given by `hu` and
`hv`. It solves one Riemann problem per face and adds the result to the residuals and Jacobians of
all three equations in both adjacent cells. Do not add further instances on `hu` or `hv`. All three
variables must be finite volume solution variables. The Jacobian is obtained by automatic
differentiation.

With the outward unit normal $\vec{n}$ and the area $A_f$ of face $f$ of cell $K$, the kernel
contributes

!equation id=residual
\sum_{f \in \partial K} A_f
\left[ \mathbf{F}\left(\mathbf{U}^*_{K,f}, \mathbf{U}^*_{N,f}; \vec{n}\right)
+ \begin{pmatrix} 0 \\ p_{K,f}\, \vec{n} \end{pmatrix} \right]

to the residual of cell $K$, where $N$ is the neighbor across $f$, $\mathbf{F}$ is the numerical
flux, $\mathbf{U}^*$ are the hydrostatically reconstructed face states and $p_{K,f}$ is the bed
slope pressure term, all defined below.

## Face reconstruction

The `limiter` parameter selects the reconstruction of $h$, $hu$, $hv$ and $b$ from each side of a
face. The default `upwind` uses the cell values and is first order; the other options apply a
limited linear reconstruction that uses the cell gradients. The reconstructed depth is clipped at
zero.

Two safeguards apply to limited reconstructions:

- If either cell adjacent to the face, or any face neighbor of those two cells, is dry, the face
  uses the cell values. The depth is clipped at the bed in dry cells, so next to them the gradients
  of $h$ and $b$ no longer cancel for a flat free surface.
- Depth and momentum are reconstructed independently, so their ratio at a face can exceed every
  velocity in the adjacent cells where the water is shallow. Each component of the face velocity
  is therefore bounded by the corresponding velocities of the two adjacent cells, and the face
  momentum is recomputed from the bounded velocity.

The `bathymetry` functor must be a finite volume variable for a lake at rest to be preserved over
a non-flat bed.

## Hydrostatic reconstruction

The face states $(h_L, \vec{u}_L, b_L)$ and $(h_R, \vec{u}_R, b_R)$ are modified by the hydrostatic
reconstruction of Audusse et al., SIAM J. Sci. Comput. 25 (2004), before they enter the Riemann
solver. Both depths are measured from the higher of the two bed elevations and the velocities are
kept:

!equation id=hydrostatic
b^* = \max(b_L, b_R), \qquad
h^*_K = \max(h_K + b_K - b^*, 0), \qquad
(h\vec{u})^*_K = h^*_K \vec{u}_K, \qquad K \in \{L, R\}.

A flat free surface, $h_L + b_L = h_R + b_R$, thus gives identical states on both sides of the
face.

## Bed slope pressure term

Each cell adds a pressure term to its own momentum balance at each of its faces. With the cell
centroid values $h_K$, $b_K$, the cell's reconstructed face values $h_{K,f}$, $b_{K,f}$ and its
hydrostatically reconstructed face depth $h^*_{K,f}$,

!equation id=bed_slope_pressure
p_{K,f} = \frac{g}{2} \left[ h_{K,f}^2 - \left(h^*_{K,f}\right)^2
- \left(h_{K,f} + h_K\right) \left(b_K - b_{K,f}\right) \right].

The first two terms replace the pressure of the reconstructed depth with the pressure of the face
depth (Audusse et al., eq. 2.14). The last term is the bed slope source inside the cell, between
the centroid and the face (ibid., eq. 4.3, written per face); it vanishes for `limiter = upwind`,
where $b_{K,f} = b_K$.

For a lake at rest, $\vec{u} = 0$ and $h + b$ constant, the numerical flux reduces to
$\tfrac{1}{2} g (h^*_{K,f})^2 \vec{n}$ and the sum of flux and pressure term is
$\tfrac{1}{2} g h_K^2 \vec{n}$ on every face of the cell. This sums to zero over a closed cell, so
the state is preserved to round-off. For moving water, summing $p_{K,f} \vec{n} A_f$ over the faces
is a consistent discretization of $g h \nabla b$ that is second-order accurate if the face values
are. No separate bed slope source kernel is needed.

The `vanLeer` and `min_mod` limiters balance a lake at rest only to about $10^{-9}$; `upwind` and
`venkatakrishnan` balance it to round-off. The Jacobian is exact for `upwind` and `sou`; the
`venkatakrishnan`, `min_mod` and `quick` limiters omit the derivatives of the limiter with respect
to the neighboring cell extrema, so implicit solves with them use an approximate Jacobian while
explicit time integration is unaffected.

## Numerical flux

The `flux` parameter selects the HLL or the HLLC (default) approximate Riemann solver. With the
normal velocity $u_n = \vec{u} \cdot \vec{n}$ and the celerity $c = \sqrt{g h^*}$ of the
reconstructed states, the wave speed estimates are the smallest and largest characteristic speeds
of the two states (Davis, SIAM J. Sci. Stat. Comput. 9 (1988)):

!equation id=wave_speeds
S_L = \min(u_{n,L} - c_L,\; u_{n,R} - c_R), \qquad
S_R = \max(u_{n,L} + c_L,\; u_{n,R} + c_R).

A dry state has $u_n = c = 0$. With these speeds the flux is a continuous function of the two
states down to a dry bed. It is the flux of the central-upwind scheme of Kurganov and Petrova,
Commun. Math. Sci. 5 (2007), which keeps the depth non-negative in explicit time integration
under a CFL condition.

In the face frame, with $\mathbf{U} = (h, h u_n, h u_t)$ and the physical flux
$\mathbf{F}(\mathbf{U}) = (h u_n,\; h u_n^2 + \tfrac{1}{2} g h^2,\; h u_n u_t)$, the HLL flux is

!equation id=hll
\mathbf{F}^{HLL} =
\begin{cases}
\mathbf{F}_L & S_L \ge 0, \\
\dfrac{S_R \mathbf{F}_L - S_L \mathbf{F}_R + S_L S_R (\mathbf{U}_R - \mathbf{U}_L)}{S_R - S_L}
  & S_L < 0 < S_R, \\
\mathbf{F}_R & S_R \le 0.
\end{cases}

HLLC differs from HLL only in the tangential momentum flux in the subsonic case
$S_L < 0 < S_R$, which is the HLL mass flux times the tangential velocity upwinded with the speed
of the contact wave,

!equation id=contact_speed
S^* = \frac{S_L h_R (u_{n,R} - S_R) - S_R h_L (u_{n,L} - S_L)}
           {h_R (u_{n,R} - S_R) - h_L (u_{n,L} - S_L)}, \qquad
F^{HLLC}_{h u_t} = F^{HLL}_{h}
\begin{cases} u_{t,L} & S^* \ge 0, \\ u_{t,R} & S^* < 0. \end{cases}

The momentum flux is rotated back into Cartesian components before assembly.

## Dry cells

The velocity of a state is desingularized following Kurganov and Petrova (2007),

!equation id=desingularization
\vec{u} = \frac{\sqrt{2}\, h\, \vec{q}}{\sqrt{h^4 + \max(h^4, \epsilon^4)}},

with $\epsilon$ given by `dry_depth`. This is $\vec{q} / h$ for $h \ge \epsilon$ and decreases
continuously to zero with the depth below it, which avoids dividing the momentum by a vanishing
depth. The hydrostatic reconstruction, the wave speed estimates and the velocity bounds use this
velocity.

No part of the scheme switches discontinuously between a wet and a dry treatment, so the residual
is a continuous function of the solution. Newton's method requires this of an implicit time
integration: it cannot converge to a state at which the residual jumps.

## Surface meshes

On a surface mesh embedded in three dimensions, such as a sphere, the momentum is the Cartesian
vector $(hu, hv, hw)$ tangent to the surface and [!param](/FVKernels/SWEFVFluxKernel/hw) must be
given. The two cells adjacent to a face lie in different planes. Each side resolves its momentum
along its own normal, which is perpendicular to the face within the plane of its cell, and along
the tangent of the face, which both sides share. The Riemann problem is solved for these normal
and tangential components, and each cell receives the momentum flux along its own normal. This
transports the momentum across the fold between the two planes and accounts for the curvature of
the surface without metric terms or a coordinate singularity at the poles. The lake at rest is
preserved to round-off, also across faces with hanging nodes.

The cell gradients of the framework use a single normal per face, which cannot lie in the planes
of both adjacent cells, so on a surface mesh the kernel computes its own. With `limiter = sou`
each cell fits a gradient within its plane to the differences with its face neighbors by weighted
least squares, after projecting their centroids onto the plane, and extrapolates to the face. The
gradient of a constant field vanishes. The free surface elevation $h + b$ and the velocity are
reconstructed and the bed keeps its cell value, so a level free surface gives level face values
and the face depth stays positive in a shallow cell next to deep water. The face momentum is the
product of the face depth and the face velocity. Momentum is not reconstructed directly because
it changes in proportion to the depth where the bed drops between two cells, and its linear
profile is unstable there. The reconstruction is
not limited, the velocity bound above is not
applied, and the Jacobian is exact. A cell next to a dry cell, a cell with fewer than two
neighbors and a cell whose neighbors lie along one line use the cell values. Only `upwind` and
`sou` are available on surface meshes.

A face also uses the cell values if the bed elevation of one of its two cells differs from that
of a face neighbor by more than the fraction
[!param](/FVKernels/SWEFVFluxKernel/max_relative_bed_step) of the smaller of their depths. The
flow is not smooth on the scale of the cells across such a step, and the hydrostatic
reconstruction itself loses accuracy once the step is comparable to the depth. During an implicit
solve the depths of the old time step decide. A face of a cell that has a face neighbor of a
different refinement level uses the cell values as well, because the reconstruction loses accuracy
at such a transition and spins up an eddy on the scale of the cells there.

The linear reconstruction requires faces that coincide on both sides. A hanging node that has
been moved off the edge of the larger cell, for example onto the sphere, leaves the pressure
forces on that cell unbalanced in a moving flow; [SWESphereProjectionGenerator.md] keeps hanging
nodes on the edge.

The linear reconstruction matters for wave propagation: a standing gravity wave resolved with 74
cells per wavelength keeps 77% of its amplitude per period with `upwind` and 99% with `sou`.

The unlimited reconstruction has no dissipation for rotational flow, which then accumulates over
long times. In a global tide run of 80 days on a uniform mesh of 7 bisections of the icosahedron
the time-mean free surface elevation reached an rms of 0.25 m with `sou`, against 0.06 m with
`upwind`, so `upwind` is the choice for long tide runs.

On the steady geostrophic flow of Williamson et al. (1992), test case 2, with
[SWEFVCoriolisSource.md] the $L^1$ errors of depth and momentum converge at first order with
`upwind` and at second order with `sou`, which lowers the depth error on a mesh of 5120 cells
from 0.14 to 0.0027.

## Usage

An input needs one [FVTimeKernel.md] per variable and a single `SWEFVFluxKernel`:

!listing modules/shallow_water/test/tests/benchmarks/dam_break_stoker/stoker_fv.i block=FVKernels

Boundaries require a boundary condition of the same construction, such as [SWEFVWallBC.md],
[SWEFVOutflowBC.md] or [SWEFVStageDischargeBC.md].

For flows with wet-dry fronts or a limited reconstruction, integrate in time with
[ExplicitSSPRungeKutta.md] (`order = 2`) and a CFL-limited time step, which
[SWECFLTimeStepSize.md] provides.

## Convergence

In the L1 norm of the depth error under simultaneous mesh and time step refinement:

| Problem | Time integrator | `limiter = upwind` | `limiter = venkatakrishnan` |
| - | - | - | - |
| Stoker wet-bed dam break | implicit Euler | 0.6 | 0.8 |
| Stoker wet-bed dam break | SSP RK2 | 0.6 | 1.2 |
| Ritter dry-bed dam break | SSP RK2 | 0.5 | 1 |

A shock limits any scheme to first order in L1.

!syntax parameters /FVKernels/SWEFVFluxKernel

!syntax inputs /FVKernels/SWEFVFluxKernel

!syntax children /FVKernels/SWEFVFluxKernel

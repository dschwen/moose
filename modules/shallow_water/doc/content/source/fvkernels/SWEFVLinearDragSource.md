# SWEFVLinearDragSource

!syntax description /FVKernels/SWEFVLinearDragSource

The kernel adds a drag proportional to the depth-averaged velocity to a momentum equation of the
finite volume discretization of the shallow water equations. With the momentum
$\mathbf{q} = h \mathbf{u}$, the source of the momentum component $q_i$ is

\begin{equation}
S_i = -C u_i = -C \frac{q_i}{h},
\end{equation}

where $h$ is the water depth and $C$ the [!param](/FVKernels/SWEFVLinearDragSource/coefficient),
which has the unit of a velocity: the drag stress is $\rho C \mathbf{u}$ with the density $\rho$.
Without other forces the momentum decays as $\exp(-C t / h)$.

The component is selected by the [!param](/FVKernels/SWEFVLinearDragSource/variable), so each
momentum equation needs its own kernel. On a surface mesh embedded in three dimensions the
momentum has the third component [!param](/FVKernels/SWEFVLinearDragSource/hw). The velocity is
desingularized below the depth [!param](/FVKernels/SWEFVLinearDragSource/dry_depth) as in
[SWEFVFluxKernel.md], so the drag vanishes continuously with the depth. The coefficient is a
functor and may vary in space and time.

With explicit time integration, a forward Euler step multiplies the momentum by
$1 - C \Delta t / h$, which is unstable for $C \Delta t / h > 2$.

## Internal wave drag

Tidal flow of the stratified deep ocean over rough bathymetry generates internal waves, which
remove energy from the depth-averaged tide. A shallow water model has no stratification and
needs a parameterization of this drag; without it a global tide model dissipates energy only by
bed friction in shallow seas and overestimates the tides of the open ocean.
[Jayne and St. Laurent](https://doi.org/10.1029/2000GL012044) (Geophys. Res. Lett. 28, 811-814,
2001) proposed the coefficient

\begin{equation}
C = \frac{1}{2} \kappa h_r^2 N_b,
\end{equation}

where $h_r^2$ is the variance of the bathymetry that the model does not resolve, $N_b$ the
buoyancy frequency at the bed and $\kappa$ a topographic wavenumber, which is the tunable
parameter of the scheme. A customary value is $\kappa = 2 \pi / 10\,\text{km}$; tide models tune
it, or a factor multiplying $C$ that is of order one
([Pal et al.](https://doi.org/10.5194/gmd-16-1297-2023), Geosci. Model Dev. 16, 1297, 2023),
to match the observed tides, and the best value depends on the mesh resolution.

$N_b$ follows from a hydrographic climatology. Where none is at hand, tide models use the
horizontally uniform profile $N(z) = N_0 \exp(-z / 1300\,\text{m})$ with
$N_0 = 5.24 \times 10^{-3}\,\text{s}^{-1}$ and the depth $z$ below the sea surface, a fit to
climatology that [Davies et al.](https://doi.org/10.5194/esd-11-291-2020) (Earth Syst. Dynam.
11, 291-299, 2020), among others, attribute to Zaron and Egbert (Ocean Modelling 14, 257-278,
2006).
The buoyancy frequency at a bed of depth $H$ is then $N_b = N_0 \exp(-H / 1300\,\text{m})$.

The script `modules/shallow_water/examples/ocean_tide/make_wave_drag_image.py` computes $C$ from
the ETOPO1 global relief model with this profile and stores it as a 16 bit grayscale image on the
pixel grid of the bathymetry image of the ocean tide example. $h_r^2$ is the variance of the
elevation within a pixel, and $C$ is zero where the ocean is less than 500 m deep, since the
drag is a process of the deep ocean. One gray level is $10^{-5}$ m/s. The following blocks
add the drag to `ocean_tide_base.i`:

```
[Functions]
  # internal wave drag coefficient in m/s as a function of east longitude and latitude in degrees
  [wave_drag_image]
    type = ImageFunction
    file = wave_drag_one_degree.png
    origin = '-180 -90 0'
    dimensions = '360 180 0'
    # drag coefficient of one gray level, SCALE in make_wave_drag_image.py
    scale = 1e-5
  []
  [wave_drag]
    type = SWELongitudeLatitudeFunction
    function = wave_drag_image
  []
[]

[FVKernels]
  [wave_drag_hu]
    type = SWEFVLinearDragSource
    variable = hu
    coefficient = wave_drag
  []
  [wave_drag_hv]
    type = SWEFVLinearDragSource
    variable = hv
    coefficient = wave_drag
  []
  [wave_drag_hw]
    type = SWEFVLinearDragSource
    variable = hw
    coefficient = wave_drag
  []
[]
```

!syntax parameters /FVKernels/SWEFVLinearDragSource

!syntax inputs /FVKernels/SWEFVLinearDragSource

!syntax children /FVKernels/SWEFVLinearDragSource

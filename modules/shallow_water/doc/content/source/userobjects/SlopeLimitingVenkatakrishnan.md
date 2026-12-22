# SlopeLimitingVenkatakrishnan

!syntax description /UserObjects/SlopeLimitingVenkatakrishnan

This object belongs to the rdg-module based discretization. The native finite volume path selects
its limiter with the `limiter` parameter of [SWEFVFluxKernel.md] instead.

The limiter scales the gradient of each variable provided by a slope reconstruction user object
(e.g. [SlopeReconstructionMultiDSWE.md]) by a factor $\phi \in [0, 1]$, the minimum over the sides
of the cell of

!equation
\phi(r) = \frac{r^2 + 2r + \beta}{r^2 + r + 2 + \beta},

clipped to $[0, 1]$, where $r$ is the ratio of the largest admissible change, set by the extrema
of the cell and its side neighbor, to the change the unlimited gradient produces at the side
centroid, and $\beta$ is the `beta` parameter. The function is smooth in $r$, which helps Newton
convergence compared to [SlopeLimitingBarthJespersen.md].

With `couple_momentum_to_h = true` (default) the factors of the second and third variable
(the momentum components) are additionally bounded by the factor of the first (the depth).

!syntax parameters /UserObjects/SlopeLimitingVenkatakrishnan

!syntax inputs /UserObjects/SlopeLimitingVenkatakrishnan

!syntax children /UserObjects/SlopeLimitingVenkatakrishnan

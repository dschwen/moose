# SWEFluxBC

!syntax description /BCs/SWEFluxBC

!syntax parameters /BCs/SWEFluxBC

!syntax inputs /BCs/SWEFluxBC

!syntax children /BCs/SWEFluxBC

Note

- The BC evaluates the boundary flux user object given by `boundary_flux` (e.g.
  [SWEWallBoundaryFlux.md]) and applies the component that belongs to `variable`; declare one
  instance per equation.
- A cell-constant bathymetry field can be passed via the optional `b_var` parameter. The state
  vector handed to the boundary flux is then `(h, hu, hv, b, g)` instead of `(h, hu, hv, g)`, for
  boundary flux user objects that apply hydrostatic reconstruction. [SWEWallBoundaryFlux.md]
  accepts `b` but does not need it, since its ghost state has the bed elevation of the boundary
  cell.
- `gravity` is a coupled cell-constant field; a constant such as `gravity = 9.81` is accepted.

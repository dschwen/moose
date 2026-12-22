# SlopeReconstructionMultiDSWE

!syntax description /UserObjects/SlopeReconstructionMultiDSWE

This object belongs to the rdg-module based discretization; the native finite volume path
([SWEFVFluxKernel.md]) does not use it.

For each cell it computes the gradients of the cell averages of `h`, `hu` and `hv` by a
least-squares fit over the face neighbors and stores them, together with the cell averages and the
side centroids and areas, for a multi-dimensional slope limiter such as
[SlopeLimitingBarthJespersen.md] or [SlopeLimitingVenkatakrishnan.md].

- `weight_model` weights each neighbor equally (`none`) or by the inverse squared centroid distance
  (`inverse_distance2`, default).
- `tikhonov_eps` is added to the diagonal of the 2x2 normal equations.
- Cells with fewer than `min_neighbors` neighbors get zero gradients.
- The momentum gradients are zeroed in cells with `h` below `dry_depth`.
- With `positivity_guard = true` the depth gradient is scaled down so that the depth extrapolated
  to every side centroid stays above `dry_depth + positivity_eps`.

Only the x- and y-components of the gradients are computed.

!syntax parameters /UserObjects/SlopeReconstructionMultiDSWE

!syntax inputs /UserObjects/SlopeReconstructionMultiDSWE

!syntax children /UserObjects/SlopeReconstructionMultiDSWE

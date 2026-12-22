# SphericalFrame

!syntax description /UserObjects/SphericalFrame

The object assumes a surface mesh of a sphere centered at the origin and provides two queries to
other objects through its C++ interface:

- `elementFrame` returns, for an element, the outward radial unit vector $\vec{n}_s$ at the
  element centroid and an orthonormal tangent basis $\vec{e}_1 = \vec{r} \times \vec{n}_s /
  |\vec{r} \times \vec{n}_s|$, $\vec{e}_2 = \vec{n}_s \times \vec{e}_1$. The reference direction
  $\vec{r}$ is the z-axis, or the x-axis where $|\vec{n}_s \cdot \hat{z}| > 0.95$ (near the
  poles). Element frames are cached.
- `faceFrame` returns, for a face, the face normal projected into the tangent plane of the sphere
  at the face centroid and normalized, $\vec{n}_t$, and the tangent
  $\vec{t} = \vec{n}_s \times \vec{n}_t$.

The object performs no computation during execution and no object in the module currently queries
it.

!syntax parameters /UserObjects/SphericalFrame

!syntax inputs /UserObjects/SphericalFrame

!syntax children /UserObjects/SphericalFrame

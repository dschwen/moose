# SWESphereProjectionGenerator

!syntax description /Mesh/SWESphereProjectionGenerator

Refining part of a mesh of a sphere, for example with [RefineBlockGenerator.md], places the new
nodes on the flat parent elements. This generator moves the nodes to the distance
[!param](/Mesh/SWESphereProjectionGenerator/radius) from
[!param](/Mesh/SWESphereProjectionGenerator/center).

A hanging node, on a side that a refined element shares with a coarser one, is not moved onto the
sphere. It is projected onto the straight edge of the coarser element instead, so that the sides
of the finer elements coincide with that edge. With `limiter = sou`, [SWEFVFluxKernel.md] assumes
this: on the steady geostrophic flow of Williamson et al. (1992), test case 2, with a patch of
the mesh refined once, hanging nodes on the sphere raise the largest depth error after three
revolutions from 0.010 to 0.035, and hanging nodes on the edges leave it unchanged.

The graded ocean tide example applies the generator after each refinement:

!listing modules/shallow_water/examples/ocean_tide/ocean_tide_graded.i block=Mesh

!syntax parameters /Mesh/SWESphereProjectionGenerator

!syntax inputs /Mesh/SWESphereProjectionGenerator

!syntax children /Mesh/SWESphereProjectionGenerator

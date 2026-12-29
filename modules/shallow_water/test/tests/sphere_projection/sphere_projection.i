# A sphere surface mesh with a patch that is refined twice. The nodes that the refinement adds
# are moved onto the sphere, except for the hanging nodes around the patch, which are placed on
# the edges of the coarser elements.

[Mesh]
  [sphere]
    type = SphereSurfaceMeshGenerator
    radius = 2
    depth = 1
  []
  [patch]
    type = ParsedSubdomainMeshGenerator
    input = sphere
    combinatorial_geometry = 'x > 1'
    block_id = 1
  []
  [refine]
    type = RefineBlockGenerator
    input = patch
    block = 1
    refinement = 2
  []
  [project]
    type = SWESphereProjectionGenerator
    input = refine
    radius = 2
  []
[]

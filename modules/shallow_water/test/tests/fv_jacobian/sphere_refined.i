# Jacobian test on a sphere with a refined patch, see sphere.i. With the linear reconstruction the
# faces at and next to the hanging nodes use the cell values and the others the reconstructed
# values.

!include sphere.i

[Mesh]
  final_generator = project
  [patch]
    type = ParsedSubdomainMeshGenerator
    input = sphere
    combinatorial_geometry = 'x > 0.6'
    block_id = 1
  []
  [refine]
    type = RefineBlockGenerator
    input = patch
    block = 1
    refinement = 1
  []
  [project]
    type = SWESphereProjectionGenerator
    input = refine
    radius = 1
  []
[]

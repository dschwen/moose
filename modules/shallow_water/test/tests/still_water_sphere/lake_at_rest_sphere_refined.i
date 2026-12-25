# Lake at rest on a sphere with a patch of cells that is refined twice, see
# lake_at_rest_sphere.i. The nodes that the refinement adds are moved onto the sphere, which
# leaves hanging nodes that do not lie on the edges of the coarse cells.

!include lake_at_rest_sphere.i

[Mesh]
  final_generator = snap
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
    refinement = 2
  []
  [snap]
    type = ParsedNodeTransformGenerator
    input = refine
    x_function = 'x / sqrt(x^2 + y^2 + z^2)'
    y_function = 'y / sqrt(x^2 + y^2 + z^2)'
    z_function = 'z / sqrt(x^2 + y^2 + z^2)'
  []
[]

[Executioner]
  # a quarter of the step of the uniform mesh for cells of a quarter of the size
  dt := 0.00125
[]

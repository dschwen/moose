# Jacobian of SWEFVLinearDragSource on a sphere, where the momentum is a Cartesian vector
# (hu, hv, hw), for a non-uniform state. The drag coefficient varies in space and is of order one
# so that the drag terms are of the same magnitude as the time derivative terms in the Jacobian.

[GlobalParams]
  h = h
  hu = hu
  hv = hv
  hw = hw
[]

[Mesh]
  [sphere]
    type = SphereSurfaceMeshGenerator
    radius = 1
    depth = 1
  []
[]

[Variables]
  [h]
    type = MooseVariableFVReal
  []
  [hu]
    type = MooseVariableFVReal
  []
  [hv]
    type = MooseVariableFVReal
  []
  [hw]
    type = MooseVariableFVReal
  []
[]

[Functions]
  [h_fn]
    type = ParsedFunction
    expression = '1 + 0.3 * x * y - 0.2 * z'
  []
  # Momentum of two superposed rigid rotations, about the z- and the x-axis, which is tangent to
  # the sphere
  [hu_fn]
    type = ParsedFunction
    expression = '-3 * y'
  []
  [hv_fn]
    type = ParsedFunction
    expression = '3 * x - 2 * z'
  []
  [hw_fn]
    type = ParsedFunction
    expression = '2 * y'
  []
  [coefficient_fn]
    type = ParsedFunction
    expression = '1 + 0.5 * x - 0.3 * z'
  []
[]

[FVICs]
  [h]
    type = FVFunctionIC
    variable = h
    function = h_fn
  []
  [hu]
    type = FVFunctionIC
    variable = hu
    function = hu_fn
  []
  [hv]
    type = FVFunctionIC
    variable = hv
    function = hv_fn
  []
  [hw]
    type = FVFunctionIC
    variable = hw
    function = hw_fn
  []
[]

[FVKernels]
  [time_h]
    type = FVTimeKernel
    variable = h
  []
  [time_hu]
    type = FVTimeKernel
    variable = hu
  []
  [time_hv]
    type = FVTimeKernel
    variable = hv
  []
  [time_hw]
    type = FVTimeKernel
    variable = hw
  []
  [drag_hu]
    type = SWEFVLinearDragSource
    variable = hu
    coefficient = coefficient_fn
  []
  [drag_hv]
    type = SWEFVLinearDragSource
    variable = hv
    coefficient = coefficient_fn
  []
  [drag_hw]
    type = SWEFVLinearDragSource
    variable = hw
    coefficient = coefficient_fn
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  dt = 1
  num_steps = 1
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
[]

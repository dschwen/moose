# Jacobian test of the shallow water finite volume objects on a sphere, where the momentum is a
# Cartesian vector (hu, hv, hw): face fluxes, Coriolis force and bed friction for a smooth wet
# state over a non-constant bed.

flux = hllc

[GlobalParams]
  hu = hu
  hv = hv
  hw = hw
  h = h
  # rotation axis oblique to all coordinate axes; the rate is large so that the Coriolis terms are
  # comparable to the time derivative terms in the Jacobian
  rotation_vector = '3 -2 5'
  # unphysically rough bed, for the same reason
  manning_coefficient = 0.3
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

[AuxVariables]
  [b]
    type = MooseVariableFVReal
  []
[]

[Functions]
  [b_fn]
    type = ParsedFunction
    expression = '0.1 * x + 0.05 * y * z'
  []
  [h_fn]
    type = ParsedFunction
    expression = '1 + 0.3 * x * y - 0.2 * z'
  []
  # Momentum of two superposed rigid rotations, about the z- and the x-axis, which is tangent to
  # the sphere. The velocity reaches about 4, above the wave speed sqrt(g h) of about 3.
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
  [b]
    type = FVFunctionIC
    variable = b
    function = b_fn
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
  [flux]
    type = SWEFVFluxKernel
    variable = h
    bathymetry = b
    flux = ${flux}
  []
  [coriolis_hu]
    type = SWEFVCoriolisSource
    variable = hu
  []
  [coriolis_hv]
    type = SWEFVCoriolisSource
    variable = hv
  []
  [coriolis_hw]
    type = SWEFVCoriolisSource
    variable = hw
  []
  [friction_hu]
    type = SWEFVFrictionSource
    variable = hu
  []
  [friction_hv]
    type = SWEFVFrictionSource
    variable = hv
  []
  [friction_hw]
    type = SWEFVFrictionSource
    variable = hw
  []
[]

[Executioner]
  type = Transient
  dt = 0.1
  num_steps = 1
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
[]

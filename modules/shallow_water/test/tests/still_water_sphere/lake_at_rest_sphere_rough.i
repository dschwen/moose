[Mesh]
  [sphere]
    type = SphereSurfaceMeshGenerator
    radius = 1.0
    depth = 4
  []
[]

[GlobalParams]
  family = MONOMIAL
  order = CONSTANT
[]

[UserObjects]
  [frame]
    type = SphericalFrame
  []
[]

[Variables]
  [h]
    fv = true
  []
  [hu]
    fv = true
  []
  [hv]
    fv = true
  []
[]

[Functions]
  [eta0]
    type = ConstantFunction
    value = 1.0
  []
  # multi-modal bathymetry (zonal ridge + local bump)
  [bathy]
    type = ParsedFunction
    expression = "0.03*(x^2 - y^2) + 0.04*exp(-30*((x-0.6)^2 + (y-0.1)^2 + (z-0.1)^2))"
  []
  [h_init]
    type = ParsedFunction
    expression = "max(eta - b, 0)"
    symbol_names = 'eta b'
    symbol_values = 'eta0 bathy'
  []
[]

[ICs]
  [h0]
    type = FunctionIC
    variable = h
    function = h_init
  []
  [hu0]
    type = ConstantIC
    variable = hu
    value = 0
  []
  [hv0]
    type = ConstantIC
    variable = hv
    value = 0
  []
[]

[AuxVariables]
  [b]
    fv = true
    family = MONOMIAL
    order = CONSTANT
  []
  [g]
    fv = true
    family = MONOMIAL
    order = CONSTANT
  []
  [eta]
    fv = true
    family = MONOMIAL
    order = CONSTANT
  []
[]

[AuxKernels]
  [b_aux]
    type = FunctionAux
    variable = b
    function = bathy
    execute_on = 'INITIAL'
  []
  [g_aux]
    type = FunctionAux
    variable = g
    function = 9.81
    execute_on = 'INITIAL'
  []
  [eta_aux]
    type = ParsedAux
    variable = eta
    expression = 'h + b'
    coupled_variables = 'h b'
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

[FVKernels]
  [th]
    type = FVTimeKernel
    variable = h
  []
  [thu]
    type = FVTimeKernel
    variable = hu
  []
  [thv]
    type = FVTimeKernel
    variable = hv
  []

  [flux_h]
    type = SWEFVFluxKernel
    variable = h
    h = h
    hu = hu
    hv = hv
    b_var = b
    gravity = g
    dry_depth = 1e-6
    limiter = venkatakrishnan
    spherical_frame = frame
  []
  [flux_hu]
    type = SWEFVFluxKernel
    variable = hu
    h = h
    hu = hu
    hv = hv
    b_var = b
    gravity = g
    dry_depth = 1e-6
    limiter = venkatakrishnan
    spherical_frame = frame
  []
  [flux_hv]
    type = SWEFVFluxKernel
    variable = hv
    h = h
    hu = hu
    hv = hv
    b_var = b
    gravity = g
    dry_depth = 1e-6
    limiter = venkatakrishnan
    spherical_frame = frame
  []

  [hydro_hu]
    type = SWEFVHydrostaticCorrection
    variable = hu
    h = h
    hu = hu
    hv = hv
    b_var = b
    gravity = g
    dry_depth = 1e-6
    spherical_frame = frame
  []
  [hydro_hv]
    type = SWEFVHydrostaticCorrection
    variable = hv
    h = h
    hu = hu
    hv = hv
    b_var = b
    gravity = g
    dry_depth = 1e-6
    spherical_frame = frame
  []
[]

[Executioner]
  type = Transient
  dt = 1e-2
  num_steps = 5
  nl_abs_tol = 1e-12
  petsc_options_iname = '-pc_type -ksp_type'
  petsc_options_value = 'lu preonly'
[]

[Postprocessors]
  [min_eta]
    type = ElementExtremeValue
    variable = eta
    value_type = min
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [max_eta]
    type = ElementExtremeValue
    variable = eta
    value_type = max
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

[Outputs]
  csv = true
  print_linear_residuals = false
  file_base = lake_at_rest_sphere_rough
[]

[Mesh]
  [sphere]
    type = SphereSurfaceMeshGenerator
    radius = 1.0
    elem_type = TRI3
    nx = 24
    ny = 12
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
  [eta_base]
    type = ConstantFunction
    value = 1.0
  []
  [bathy]
    type = ParsedFunction
    expression = "0.03*(x^2 - y^2) + 0.02*z"
  []
  # Non-flat initial free surface perturbation
  [eta_pert]
    type = ParsedFunction
    expression = "eta0 + 0.05*exp(-40*((x-0.7)^2 + (y+0.2)^2 + z^2))"
    symbol_names = 'eta0'
    symbol_values = 'eta_base'
  []
  [h_init]
    type = ParsedFunction
    expression = "max(eta_pert - b, 0)"
    symbol_names = 'eta_pert b'
    symbol_values = 'eta_pert bathy'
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
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [g_aux]
    type = FunctionAux
    variable = g
    function = 9.81
    execute_on = 'INITIAL TIMESTEP_END'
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
    type = SWEFVHLLCFluxKernel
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
    type = SWEFVHLLCFluxKernel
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
    type = SWEFVHLLCFluxKernel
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
  dt = 5e-3
  num_steps = 400
  nl_abs_tol = 1e-10
[]

[Outputs]
  exodus = true
  csv = true
  print_linear_residuals = false
  file_base = nonflat_surface_evolution
[]


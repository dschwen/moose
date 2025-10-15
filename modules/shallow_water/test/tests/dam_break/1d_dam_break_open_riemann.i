[Mesh]
  type = GeneratedMesh
  dim = 2
  nx = 50
  ny = 3
  xmax = 1.0
  ymax = 0.1
[]

[GlobalParams]
  family = MONOMIAL
  order = CONSTANT
[]

[Variables]
  [h]
  []
  [hu]
  []
  [hv]
  []
[]

[Functions]
  [flat]
    type = ConstantFunction
    value = 0.0
  []
  [h_init]
    type = ParsedFunction
    expression = 'tanh((x-0.5)*20)*0.4+0.6'
  []
[]

[UserObjects]
  [hllc]
    type = SWENumericalFluxHLL
    gravity = 9.81
    dry_depth = 1e-6
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [open_outlet]
    type = SWEOpenBoundaryRiemannFlux
    numerical_flux = hllc
    gravity = 9.81
    dry_depth = 1e-6
    farfield_mode = dry           # dam-break to vacuum at outlet
    u_n_infty = 0.0
    u_t_infty = 0.0
    allow_backflow = true
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [wall]
    type = SWEWallBoundaryFlux
    execute_on = 'INITIAL TIMESTEP_END'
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
    value = 0.0
  []
  [hv0]
    type = ConstantIC
    variable = hv
    value = 0.0
  []
[]

[Materials]
  [recon]
    type = SWERDGReconstruction
    h = h
    hu = hu
    hv = hv
  []
[]

[AuxVariables]
  [b_field]
    family = MONOMIAL
    order = CONSTANT
  []
  [eta]
    family = MONOMIAL
    order = CONSTANT
  []
[]

[AuxKernels]
  [b_out]
    type = FunctionAux
    variable = b_field
    function = flat
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [eta_aux]
    type = ParsedAux
    variable = eta
    expression = 'h + b_field'
    coupled_variables = 'h b_field'
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

[DGKernels]
  [flux_h]
    type = SWEFVFluxDGKernel
    variable = h
    h = h
    hu = hu
    hv = hv
    numerical_flux = hllc
    b_var = b_field
  []
  [flux_hu]
    type = SWEFVFluxDGKernel
    variable = hu
    h = h
    hu = hu
    hv = hv
    numerical_flux = hllc
    b_var = b_field
  []
  [flux_hv]
    type = SWEFVFluxDGKernel
    variable = hv
    h = h
    hu = hu
    hv = hv
    numerical_flux = hllc
    b_var = b_field
  []
  [corr_hu]
    type = SWEHydrostaticCorrectionDGKernel
    variable = hu
    h = h
    hu = hu
    hv = hv
    b_var = b_field
  []
  [corr_hv]
    type = SWEHydrostaticCorrectionDGKernel
    variable = hv
    h = h
    hu = hu
    hv = hv
    b_var = b_field
  []
[]

[BCs]
  [obch]
    type = SWEFluxBC
    variable = h
    boundary = 'left'
    h = h
    hu = hu
    hv = hv
    boundary_flux = open_outlet
    b_var = b_field
  []
  [obchu]
    type = SWEFluxBC
    variable = hu
    boundary = 'left'
    h = h
    hu = hu
    hv = hv
    boundary_flux = open_outlet
    b_var = b_field
  []
  [obchv]
    type = SWEFluxBC
    variable = hv
    boundary = 'left'
    h = h
    hu = hu
    hv = hv
    boundary_flux = open_outlet
    b_var = b_field
  []

  [wbch]
    type = SWEFluxBC
    variable = h
    boundary = 'right top bottom'
    h = h
    hu = hu
    hv = hv
    boundary_flux = wall
    b_var = b_field
  []
  [wbchu]
    type = SWEFluxBC
    variable = hu
    boundary = 'right top bottom'
    h = h
    hu = hu
    hv = hv
    boundary_flux = wall
    b_var = b_field
  []
  [wbchv]
    type = SWEFluxBC
    variable = hv
    boundary = 'right top bottom'
    h = h
    hu = hu
    hv = hv
    boundary_flux = wall
    b_var = b_field
  []
[]

[Kernels]
  [th]
    type = TimeDerivative
    variable = h
  []
  [thu]
    type = TimeDerivative
    variable = hu
  []
  [thv]
    type = TimeDerivative
    variable = hv
  []
[]

[Executioner]
  type = Transient
  dt = 1e-2
  num_steps = 100
  nl_abs_tol = 1e-12
[]

[Outputs]
  exodus = true
  print_linear_residuals = false
[]


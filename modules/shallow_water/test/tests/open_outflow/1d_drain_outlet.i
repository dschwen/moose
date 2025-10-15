[Mesh]
  type = GeneratedMesh
  dim = 2
  nx = 60
  ny = 3
  xmax = 1.2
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
  [eta0]
    type = ConstantFunction
    value = 1.0
  []
  [eta_out]
    type = ConstantFunction
    value = 0.9
  []
  [h_init]
    type = ParsedFunction
    expression = 'max(eta0 - b, 0)'
    vars = 'eta0 b'
    vals = 'eta0 flat'
  []
[]

[UserObjects]
  [hll]
    type = SWENumericalFluxHLL
    gravity = 9.81
    dry_depth = 1e-6
  []
  [open_outlet]
    type = SWEOpenBoundaryRiemannFlux
    numerical_flux = hll
    gravity = 9.81
    dry_depth = 1e-6
    farfield_mode = stage
    eta_infty = 0.9
    u_n_infty = 0.0
    u_t_infty = 0.0
    allow_backflow = true
  []
  [wall]
    type = SWEWallBoundaryFlux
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
[]

[AuxKernels]
  [b_out]
    type = FunctionAux
    variable = b_field
    function = flat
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
    numerical_flux = hll
    b_var = b_field
  []
  [flux_hu]
    type = SWEFVFluxDGKernel
    variable = hu
    h = h
    hu = hu
    hv = hv
    numerical_flux = hll
    b_var = b_field
  []
  [flux_hv]
    type = SWEFVFluxDGKernel
    variable = hv
    h = h
    hu = hu
    hv = hv
    numerical_flux = hll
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
  [left_h]
    type = SWEFluxBC
    variable = h
    boundary = 'left'
    h = h
    hu = hu
    hv = hv
    boundary_flux = wall
    b_var = b_field
  []
  [left_hu]
    type = SWEFluxBC
    variable = hu
    boundary = 'left'
    h = h
    hu = hu
    hv = hv
    boundary_flux = wall
    b_var = b_field
  []
  [left_hv]
    type = SWEFluxBC
    variable = hv
    boundary = 'left'
    h = h
    hu = hu
    hv = hv
    boundary_flux = wall
    b_var = b_field
  []

  [right_h]
    type = SWEFluxBC
    variable = h
    boundary = 'right'
    h = h
    hu = hu
    hv = hv
    boundary_flux = open_outlet
    b_var = b_field
  []
  [right_hu]
    type = SWEFluxBC
    variable = hu
    boundary = 'right'
    h = h
    hu = hu
    hv = hv
    boundary_flux = open_outlet
    b_var = b_field
  []
  [right_hv]
    type = SWEFluxBC
    variable = hv
    boundary = 'right'
    h = h
    hu = hu
    hv = hv
    boundary_flux = open_outlet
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
  num_steps = 150
  nl_abs_tol = 1e-12
[]

[Outputs]
  exodus = false
  print_linear_residuals = false
[]


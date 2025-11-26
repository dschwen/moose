# 1D dam-break in a thin 2D strip using FV (hydrostatic HLL) with reflective walls

[Mesh]
  type = GeneratedMesh
  dim = 1
  nx = 50
  xmax = 1.0
[]

[GlobalParams]
  family = MONOMIAL
  order = CONSTANT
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
  [flat]
    type = ConstantFunction
    value = 0.0
  []
  [h_init]
    type = ParsedFunction
    expression = 'tanh((x-0.5)*20)*0.4+0.6'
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

[AuxVariables]
  [b_field]
    family = MONOMIAL
    order = CONSTANT
    fv = true
  []
  [gravity]
    family = MONOMIAL
    order = CONSTANT
    fv = true
  []
[]

[AuxKernels]
  [b_out]
    type = FunctionAux
    variable = b_field
    function = flat
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [g_aux]
    type = FunctionAux
    variable = gravity
    function = 9.81
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

[FVKernels]
  # Time derivative terms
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

  # Internal face fluxes
  [flux_h]
    type = SWEFVFluxKernel
    variable = h
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [flux_hu]
    type = SWEFVFluxKernel
    variable = hu
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [flux_hv]
    type = SWEFVFluxKernel
    variable = hv
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []

  # Hydrostatic correction for well-balanced scheme (momentum only)
  [hydro_hu]
    type = SWEFVHydrostaticCorrection
    variable = hu
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [hydro_hv]
    type = SWEFVHydrostaticCorrection
    variable = hv
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
[]

[FVBCs]
  [wbch]
    type = SWEFVWallBC
    variable = h
    boundary = 'left right'
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [wbchu]
    type = SWEFVWallBC
    variable = hu
    boundary = 'left right'
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [wbchv]
    type = SWEFVWallBC
    variable = hv
    boundary = 'left right'
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  # Boundary hydrostatic correction on momentum
  [hydro_bc_hu]
    type = SWEFVHydrostaticCorrectionBC
    variable = hu
    boundary = 'left right'
    h = h
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [hydro_bc_hv]
    type = SWEFVHydrostaticCorrectionBC
    variable = hv
    boundary = 'left right'
    h = h
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
[]

[Executioner]
  type = Transient
  dt = 1e-3
  num_steps = 51
  nl_abs_tol = 1e-12
  line_search = basic
  petsc_options_iname = '-pc_type -ksp_type -snes_linesearch_type'
  petsc_options_value = 'lu preonly basic'
[]

[Outputs]
  print_linear_residuals = false
  csv = true
  file_base = 1d_dam_break_walled_FV_out
  #execute_on = 'FINAL'
[]

[VectorPostprocessors]
  [h_profile]
    type = LineValueSampler
    start_point = '0.01 0 0'
    end_point = '0.99 0 0'
    num_points = 50
    sort_by = x
    variable = h
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

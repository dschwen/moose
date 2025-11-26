N = 50

[Mesh]
  type = GeneratedMesh
  dim = 1
  nx = ${N}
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
  [hL]
    type = ConstantFunction
    value = 1.0
  []
  [hR]
    type = ConstantFunction
    value = 0.5
  []
  [h_init]
    type = ParsedFunction
    expression = "if(x<0.5, hL, hR)"
    symbol_names = 'hL hR'
    symbol_values = 'hL hR'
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
  # time derivatives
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

  # fluxes (HLLC)
  [flux_h]
    type = SWEFVHLLCFluxKernel
    variable = h
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [flux_hu]
    type = SWEFVHLLCFluxKernel
    variable = hu
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [flux_hv]
    type = SWEFVHLLCFluxKernel
    variable = hv
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []

  # hydrostatic correction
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
  nl_abs_tol = 1e-12
  num_steps = 51
  line_search = basic
  petsc_options_iname = '-pc_type -ksp_type -snes_linesearch_type'
  petsc_options_value = 'lu preonly basic'
[]

[Outputs]
  print_linear_residuals = false
  csv = true
  file_base = 1d_dam_break_walled_FV_HLLC_out
  #execute_on = 'FINAL'
[]

[VectorPostprocessors]
  [h_profile]
    type = LineValueSampler
    start_point = '${fparse 0.5/N} 0 0'
    end_point = '${fparse 1-0.5/N} 0 0'
    num_points = ${N}
    sort_by = x
    variable = h
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

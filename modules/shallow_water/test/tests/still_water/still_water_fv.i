# Shallow-water lake at rest test using FV discretization
#
# This tests the well-balanced property: a flat water surface (eta = const)
# should remain flat even over variable bathymetry when the hydrostatic
# reconstruction and correction are properly implemented.
#
# Variables:
# - h  : water depth (m)
# - hu : depth-integrated x-momentum (m^2/s) = h*u
# - hv : depth-integrated y-momentum (m^2/s) = h*v
#
# Water surface elevation: eta = h + b
# where b is bathymetry (bed elevation)

[Mesh]
  type = GeneratedMesh
  dim = 2
  nx = 20
  ny = 20
  xmax = 1.0
  ymax = 1.0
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

# Command-line overrides for testing different configurations
surface=flat
bathymetry=bump

[Functions]
  [flat_bathymetry]
    type = ConstantFunction
    value = 0
  []
  [bump_bathymetry]
    type = ParsedFunction
    expression = "0.1*exp(-100*((x-0.5)^2 + (y-0.5)^2))"
  []

  [flat_surface]
    type = ConstantFunction
    value = 1
  []
  [bump_surface]
    type = ParsedFunction
    expression = "1 + 0.1*exp(-100*((x-0.5)^2 + (y-0.5)^2))"
  []

  [h_init]
    type = ParsedFunction
    expression = "max(eta-bump, 0)"
    symbol_names = 'eta bump'
    symbol_values = '${surface}_surface ${bathymetry}_bathymetry'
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
  [eta]
    family = MONOMIAL
    order = CONSTANT
    fv = true
  []
[]

[AuxKernels]
  [b_out]
    type = FunctionAux
    variable = b_field
    function = ${bathymetry}_bathymetry
    execute_on = 'INITIAL'
  []
  [g_aux]
    type = FunctionAux
    variable = gravity
    function = 9.81
    execute_on = 'INITIAL'
  []
  [eta_aux]
    type = ParsedAux
    variable = eta
    expression = 'h + b_field'
    coupled_variables = 'h b_field'
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

[FVKernels]
  # Time derivatives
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
    boundary = 'left right top bottom'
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
    boundary = 'left right top bottom'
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
    boundary = 'left right top bottom'
    h = h
    hu = hu
    hv = hv
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  # Boundary hydrostatic correction for momentum (complements interior elemental correction)
  [hydro_bc_hu]
    type = SWEFVHydrostaticCorrectionBC
    variable = hu
    boundary = 'left right top bottom'
    h = h
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
  [hydro_bc_hv]
    type = SWEFVHydrostaticCorrectionBC
    variable = hv
    boundary = 'left right top bottom'
    h = h
    b_var = b_field
    gravity = gravity
    dry_depth = 1e-6
  []
[]

[Executioner]
  type = Transient
  dt = 1e-2
  num_steps = 10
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
  [eta_range]
    type = DifferencePostprocessor
    value1 = max_eta
    value2 = min_eta
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]

[Preconditioning]
  [fdp]
    type = FDP
    full = true
  []
[]

[Outputs]
  file_base = still_water_fv_${surface}_on_${bathymetry}
  csv = true
  print_linear_residuals = false
[]

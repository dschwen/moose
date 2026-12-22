# Wet-bed dam break benchmark (Stoker, 1957).
#
# A dam at x0 separates still water of depth h_l (left) and h_r (right) over a flat bed. After the
# dam is removed a rarefaction travels left and a shock travels right, with a constant middle state
# (h_m, u_m) between them. The exact solution is self-similar in xi = (x - x0) / t and is used both
# as the initial condition and as the reference for the L1 errors.

g = 9.81
h_l = 1
h_r = 0.5
x0 = 0.5

# Middle state of the exact solution for the g, h_l and h_r above. h_m is the root of
#   2 (sqrt(g h_l) - sqrt(g h_m)) = (h_m - h_r) sqrt(g (h_m + h_r) / (2 h_m h_r)),
# u_m = 2 (sqrt(g h_l) - sqrt(g h_m)) and the shock speed is s = h_m u_m / (h_m - h_r).
h_m = 0.7269204461872865
u_m = 0.9233639019770798
s = 2.957918120187525

# Courant number of the time step with respect to the fastest wave, u_m + sqrt(g h_m), rounded up
courant = 0.5
wave_speed = 3.6

flux = SWENumericalFluxHLLC

[GlobalParams]
  family = MONOMIAL
  order = CONSTANT
  h = h
  hu = hu
  hv = hv
  gravity = ${g}
[]

[Mesh]
  type = GeneratedMesh
  dim = 1
  nx = 50
[]

[Variables]
  [h]
  []
  [hu]
  []
  [hv]
  []
[]

[AuxVariables]
  [b]
  []
[]

[Functions]
  [h_exact]
    type = ParsedFunction
    expression = 'xi := (x - ${x0}) / max(t, 1e-12);
                  c_l := sqrt(${g} * ${h_l});
                  if(xi < -c_l, ${h_l},
                  if(xi < ${u_m} - sqrt(${g} * ${h_m}), (2 * c_l - xi)^2 / (9 * ${g}),
                  if(xi < ${s}, ${h_m}, ${h_r})))'
  []
  [hu_exact]
    type = ParsedFunction
    expression = 'xi := (x - ${x0}) / max(t, 1e-12);
                  c_l := sqrt(${g} * ${h_l});
                  if(xi < -c_l, 0,
                  if(xi < ${u_m} - sqrt(${g} * ${h_m}),
                     (2 * c_l - xi)^2 / (9 * ${g}) * 2 / 3 * (c_l + xi),
                  if(xi < ${s}, ${h_m} * ${u_m}, 0)))'
  []
[]

[ICs]
  [h]
    type = FunctionIC
    variable = h
    function = h_exact
  []
[]

[UserObjects]
  [flux]
    type = ${flux}
  []
  [wall]
    type = SWEWallBoundaryFlux
  []
  [limiter]
    type = SlopeLimitingOneDSWE
    scheme = mc
    # slopes are lagged over the nonlinear solve
    execute_on = 'INITIAL TIMESTEP_BEGIN TIMESTEP_END'
  []
[]

[Materials]
  [reconstruction]
    type = SWERDGReconstruction
    slope_limiting = limiter
  []
[]

[Kernels]
  [time_h]
    type = TimeDerivative
    variable = h
  []
  [time_hu]
    type = TimeDerivative
    variable = hu
  []
  [time_hv]
    type = TimeDerivative
    variable = hv
  []
[]

[DGKernels]
  [flux_h]
    type = SWEFVFluxDGKernel
    variable = h
    b_var = b
    numerical_flux = flux
  []
  [flux_hu]
    type = SWEFVFluxDGKernel
    variable = hu
    b_var = b
    numerical_flux = flux
  []
  [flux_hv]
    type = SWEFVFluxDGKernel
    variable = hv
    b_var = b
    numerical_flux = flux
  []
[]

[BCs]
  [wall_h]
    type = SWEFluxBC
    variable = h
    boundary = 'left right'
    boundary_flux = wall
  []
  [wall_hu]
    type = SWEFluxBC
    variable = hu
    boundary = 'left right'
    boundary_flux = wall
  []
  [wall_hv]
    type = SWEFluxBC
    variable = hv
    boundary = 'left right'
    boundary_flux = wall
  []
[]

[Postprocessors]
  [dx]
    type = AverageElementSize
    execute_on = INITIAL
  []
  [dt]
    type = ScalePostprocessor
    value = dx
    scaling_factor = ${fparse courant / wave_speed}
    execute_on = INITIAL
  []
  [l1_h]
    type = ElementL1Error
    variable = h
    function = h_exact
  []
  [l1_hu]
    type = ElementL1Error
    variable = hu
    function = hu_exact
  []
[]

[Executioner]
  type = Transient
  # the waves stay clear of the walls until t = 0.15
  end_time = 0.05
  # refine the time step with the mesh at a fixed Courant number
  [TimeStepper]
    type = PostprocessorDT
    postprocessor = dt
  []
  nl_abs_tol = 1e-10
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
[]

[Outputs]
  csv = true
  execute_on = FINAL
  print_linear_residuals = false
[]

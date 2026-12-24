# Decay of a uniform flow over a flat bed by a drag proportional to the velocity.
#
# The state is uniform, so the fluxes vanish and are left out. The depth h0 stays constant and the
# momentum q = (hu, hv) obeys the ordinary differential equation
#   dq/dt = -C q / h0,
# whose solution is q(t) = q0 exp(-C t / h0). Here C / h0 = 0.5 1/s, so that at t = 2 the momentum
# is q0 exp(-1), i.e. hu = 0.367879 and hv = 0.183940.
#
# A Crank-Nicolson step multiplies the momentum by (1 - r dt / 2) / (1 + r dt / 2) with the decay
# rate r = C / h0. Its relative error at the time t is r t (r dt)^2 / 12 to leading order, which is
# 5.2e-5 for dt = 0.05: the computed momentum is hu = 0.367860 and hv = 0.183930.

h0 = 2
C = 1

[GlobalParams]
  h = h
  hu = hu
  hv = hv
[]

[Mesh]
  type = GeneratedMesh
  dim = 1
  nx = 4
[]

[Variables]
  [h]
    type = MooseVariableFVReal
    initial_condition = ${h0}
  []
  [hu]
    type = MooseVariableFVReal
    initial_condition = 1
  []
  [hv]
    type = MooseVariableFVReal
    initial_condition = 0.5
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
  [drag_hu]
    type = SWEFVLinearDragSource
    variable = hu
    coefficient = ${C}
  []
  [drag_hv]
    type = SWEFVLinearDragSource
    variable = hv
    coefficient = ${C}
  []
[]

[Postprocessors]
  [hu_avg]
    type = ElementAverageValue
    variable = hu
  []
  [hv_avg]
    type = ElementAverageValue
    variable = hv
  []
[]

[Executioner]
  type = Transient
  scheme = crank-nicolson
  solve_type = NEWTON
  dt = 0.05
  end_time = 2
  nl_abs_tol = 1e-12
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
[]

[Outputs]
  csv = true
  execute_on = FINAL
  print_linear_residuals = false
[]

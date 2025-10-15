[Mesh]
  [sphere]
    type = SphereSurfaceMeshGenerator
    radius = 6378137 # Earth radius in m
  []
[]

[Problem]
  solve = false
[]

[Variables]
  [u]
  []
[]

[AuxVariables]
  [g]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [gravity]
    variable = g
    type = TidalGravityAux
    simulation_start_datetime = '2025-09-08 17:00'
    simulation_timezone = -6 # Boise
    execute_on = 'INITIAL TIMESTEP_END'
    g0=0
  []
[]

[Postprocessors]
  [g_min]
    type = ElementExtremeValue
    variable = g
    value_type = min
  []
  [g_max]
    type = ElementExtremeValue
    variable = g
    value_type = max
  []
[]

[Executioner]
  type = Transient
  dt = 1800 # 1/2 h
  num_steps = 200
[]

[Outputs]
  exodus = true
[]

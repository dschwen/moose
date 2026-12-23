# Tides of the global ocean with realistic bathymetry on the rotating Earth, driven by the
# tide-generating forces of the Sun and the Moon. The mesh is the surface of the Earth in meters
# in the Earth-centered Earth-fixed frame (+x through the Greenwich meridian on the equator, +z
# through the north pole), and the momentum is a Cartesian vector (hu, hv, hw). All quantities are
# in SI units.
#
# The bed elevation is the ETOPO1 global relief model (NOAA National Geophysical Data Center,
# 2009, doi:10.7289/V5C8276M), smoothed and subsampled to one degree in etopo1_one_degree.csv
# (first row: east longitude, first column: latitude, both in degrees; values in meters above sea
# level). Land cells are dry. Self-attraction and loading of the tide and the body tide of the
# solid Earth are neglected.

# mean radius of the Earth
radius = 6.371e6
# sidereal rotation rate of the Earth in rad/s
omega = 7.292115e-5
# number of bisection steps of the icosahedron; 6 gives 81920 triangles with edges of about 120 km
refinement = 6
# Manning roughness coefficient in s/m^(1/3), a common value for the sea bed
manning = 0.025
# water depth in meters above which a cell is shown as ocean in the output of eta
wet_depth = 0.1

[GlobalParams]
  h = h
  hu = hu
  hv = hv
  hw = hw
  bathymetry = b
  rotation_vector = '0 0 ${omega}'
  manning_coefficient = ${manning}
  # the friction is stiff in the thin layers of water at the coasts
  limit_to_time_step = true
  start_datetime = '2025-09-08 00:00'
[]

[Mesh]
  [sphere]
    type = SphereSurfaceMeshGenerator
    radius = ${radius}
    depth = ${refinement}
  []
[]

[Functions]
  [etopo]
    type = PiecewiseBilinear
    data_file = etopo1_one_degree.csv
    xaxis = 0
    yaxis = 1
  []
  [bed]
    type = SWELongitudeLatitudeFunction
    function = etopo
  []
  # ocean at rest with its surface at sea level
  [depth]
    type = ParsedFunction
    expression = 'max(-bed, 0)'
    symbol_names = 'bed'
    symbol_values = 'bed'
  []
[]

[Variables]
  [h]
    type = MooseVariableFVReal
  []
  [hu]
    type = MooseVariableFVReal
  []
  [hv]
    type = MooseVariableFVReal
  []
  [hw]
    type = MooseVariableFVReal
  []
[]

[AuxVariables]
  # bed elevation above sea level
  [b]
    type = MooseVariableFVReal
  []
  # elevation of the free surface above sea level, zero on land
  [eta]
    type = MooseVariableFVReal
  []
[]

[FVICs]
  [h]
    type = FVFunctionIC
    variable = h
    function = depth
  []
  [b]
    type = FVFunctionIC
    variable = b
    function = bed
  []
[]

[AuxKernels]
  [eta]
    type = ParsedAux
    variable = eta
    expression = 'if(h > ${wet_depth}, h + b, 0)'
    coupled_variables = 'h b'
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
  [time_hw]
    type = FVTimeKernel
    variable = hw
  []
  [flux]
    type = SWEFVFluxKernel
    variable = h
  []
  [coriolis_hu]
    type = SWEFVCoriolisSource
    variable = hu
  []
  [coriolis_hv]
    type = SWEFVCoriolisSource
    variable = hv
  []
  [coriolis_hw]
    type = SWEFVCoriolisSource
    variable = hw
  []
  [tide_hu]
    type = SWEFVTidalForce
    variable = hu
  []
  [tide_hv]
    type = SWEFVTidalForce
    variable = hv
  []
  [tide_hw]
    type = SWEFVTidalForce
    variable = hw
  []
  [friction_hu]
    type = SWEFVFrictionSource
    variable = hu
  []
  [friction_hv]
    type = SWEFVFrictionSource
    variable = hv
  []
  [friction_hw]
    type = SWEFVFrictionSource
    variable = hw
  []
[]

[Postprocessors]
  [dt]
    type = SWECFLTimeStepSize
  []
  [eta_min]
    type = ElementExtremeValue
    variable = eta
    value_type = min
  []
  [eta_max]
    type = ElementExtremeValue
    variable = eta
    value_type = max
  []
  # volume of the ocean, which is conserved
  [volume]
    type = ElementIntegralVariablePostprocessor
    variable = h
  []
[]

[Executioner]
  type = Transient
  [TimeIntegrator]
    type = ExplicitSSPRungeKutta
    order = 2
  []
  # four days
  end_time = 345600
  [TimeStepper]
    type = PostprocessorDT
    postprocessor = dt
  []
[]

[Outputs]
  csv = true
  print_linear_residuals = false
  [exodus]
    type = Exodus
    # one frame every half hour
    min_simulation_time_interval = 1800
  []
[]

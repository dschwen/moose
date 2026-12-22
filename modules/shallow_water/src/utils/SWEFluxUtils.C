//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFluxUtils.h"
#include "InputParameters.h"

namespace SWE
{
MooseEnum
fluxTypeOptions()
{
  return MooseEnum("hll hllc", "hllc");
}

InputParameters
fluxParams()
{
  InputParameters params = emptyInputParameters();
  params.addRequiredCoupledVar("hu", "x-momentum per unit area, h*u");
  params.addRequiredCoupledVar("hv", "y-momentum per unit area, h*v");
  params.addParam<MooseFunctorName>(
      "bathymetry",
      "0",
      "Bed elevation. This must be a finite volume variable for the scheme to preserve a lake at "
      "rest over a non-flat bed.");
  // standard acceleration of gravity in m/s^2
  params.addParam<MooseFunctorName>("gravity", "9.81", "Gravitational acceleration");
  params.addParam<MooseEnum>("flux", fluxTypeOptions(), "Approximate Riemann solver");
  // a depth of one micrometer in SI units, far below any resolved flow depth
  params.addRangeCheckedParam<Real>(
      "dry_depth",
      1e-6,
      "dry_depth>0",
      "Water depth at or below which a cell is treated as dry and at rest");
  return params;
}
} // namespace SWE

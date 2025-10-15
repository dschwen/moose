//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFVHydrostaticCorrectionBC.h"

registerADMooseObject("ShallowWaterApp", SWEFVHydrostaticCorrectionBC);

InputParameters
SWEFVHydrostaticCorrectionBC::validParams()
{
  InputParameters params = FVFluxBC::validParams();
  params.addClassDescription(
      "Boundary hydrostatic pressure correction for SWE momentum equations.");
  params.addRequiredCoupledVar("h", "Conserved variable: water depth");
  params.addRequiredCoupledVar("b_var", "Cell-constant bathymetry");
  params.addRequiredCoupledVar("gravity", "Cell-constant gravity");
  params.addParam<Real>("dry_depth", 1e-6, "Depth threshold for dry state");
  return params;
}

SWEFVHydrostaticCorrectionBC::SWEFVHydrostaticCorrectionBC(const InputParameters & params)
  : FVFluxBC(params),
    _h(adCoupledValue("h")),
    _b(adCoupledValue("b_var")),
    _g(adCoupledValue("gravity")),
    _h_var(coupled("h")),
    _hu_var(_var.sys().system().variable_number("hu")),
    _hv_var(_var.sys().system().variable_number("hv")),
    _equation_index(0),
    _dry_depth(getParam<Real>("dry_depth"))
{
  if (_var.number() == _h_var)
    _equation_index = 0;
  else if (_var.name() == "hu")
    _equation_index = 1;
  else if (_var.name() == "hv")
    _equation_index = 2;
  else
    mooseError("SWEFVHydrostaticCorrectionBC: variable must be one of h, hu, hv");
}

ADReal
SWEFVHydrostaticCorrectionBC::computeQpResidual()
{
  // Only momentum equations get correction
  if (_equation_index == 0)
    return ADReal(0.0);

  const ADReal hL = std::max(_h[_qp], ADReal(0.0));
  const ADReal bL = _b[_qp];
  const ADReal g = _g[_qp];

  // Boundary hydrostatic reconstruction: use ghost bathymetry equal to interior (wall) -> b* = bL
  // This reduces to hL* = hL for walls; psiL = 0. This BC is provided for completeness and
  // future open boundary treatments.
  const ADReal etaL = hL + bL;
  const ADReal bstar = bL;
  const ADReal hLstar = std::max(ADReal(0.0), etaL - bstar);

  const ADReal psiL = 0.5 * g * (hL * hL - hLstar * hLstar);

  const auto & n = normal();
  const ADReal ncomp = (_equation_index == 1) ? n(0) : n(1);

  // Return psiL * n_component (FVFluxBC handles scaling by face area and orientation)
  return psiL * ncomp;
}


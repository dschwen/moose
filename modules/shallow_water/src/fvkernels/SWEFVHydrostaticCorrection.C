//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFVHydrostaticCorrection.h"
#include "SWEFluxUtils.h"

registerADMooseObject("ShallowWaterApp", SWEFVHydrostaticCorrection);

InputParameters
SWEFVHydrostaticCorrection::validParams()
{
  InputParameters params = FVFluxKernel::validParams();
  params.addClassDescription(
      "Hydrostatic correction for SWE momentum equations to preserve lake-at-rest. "
      "Apply to hu and hv variables on internal faces.");
  params.addRequiredCoupledVar("h", "Conserved variable: water depth");
  params.addRequiredCoupledVar("hu", "Conserved variable: x-momentum (h*u)");
  params.addRequiredCoupledVar("hv", "Conserved variable: y-momentum (h*v)");
  params.addRequiredCoupledVar("b_var", "Cell-constant bathymetry");
  params.addRequiredCoupledVar("gravity", "Cell-constant gravity");
  params.addParam<Real>("dry_depth", 1e-6, "Depth threshold for dry state");
  return params;
}

SWEFVHydrostaticCorrection::SWEFVHydrostaticCorrection(const InputParameters & params)
  : FVFluxKernel(params),
    _h_elem(adCoupledValue("h")),
    _h_neighbor(adCoupledNeighborValue("h")),
    _b_elem(adCoupledValue("b_var")),
    _b_neighbor(adCoupledNeighborValue("b_var")),
    _g_elem(adCoupledValue("gravity")),
    _g_neighbor(adCoupledNeighborValue("gravity")),
    _h_var(coupled("h")),
    _hu_var(coupled("hu")),
    _hv_var(coupled("hv")),
    _equation_index(0),
    _dry_depth(getParam<Real>("dry_depth"))
{
  // Map the kernel variable to equation index
  if (_var.number() == _h_var)
    _equation_index = 0;
  else if (_var.number() == _hu_var)
    _equation_index = 1;
  else if (_var.number() == _hv_var)
    _equation_index = 2;
  else
    mooseError("SWEFVHydrostaticCorrection: variable must be one of h, hu, hv");

  // No correction for mass equation
  if (_equation_index == 0)
    mooseWarning("SWEFVHydrostaticCorrection applied to h (mass) - no correction needed. "
                 "Only apply to momentum variables hu and hv.");
}

ADReal
SWEFVHydrostaticCorrection::computeQpResidual()
{
  // No correction for mass equation
  if (_equation_index == 0)
    return ADReal(0.0);

  // Get original (unreconstructed) states
  const ADReal hL = _h_elem[_qp];
  const ADReal bL = _b_elem[_qp];
  const ADReal gL = _g_elem[_qp];

  const ADReal hR = _h_neighbor[_qp];
  const ADReal bR = _b_neighbor[_qp];
  const ADReal gR = _g_neighbor[_qp];

  // Hydrostatic reconstruction to get h*
  const ADReal etaL = hL + bL;
  const ADReal etaR = hR + bR;
  const ADReal bstar = std::max(bL, bR);
  const ADReal zero(0.0);
  const ADReal hLstar = std::max(zero, etaL - bstar);
  const ADReal hRstar = std::max(zero, etaR - bstar);

  // Average gravity
  const ADReal g = 0.5 * (gL + gR);

  // Pressure difference correction
  const ADReal psiL = 0.5 * g * (hL * hL - hLstar * hLstar);
  const ADReal psiR = 0.5 * g * (hR * hR - hRstar * hRstar);

  // Select normal component based on equation
  const auto & n = normal();
  const Real ncomp = (_equation_index == 1) ? n(0) : n(1);

  // Correction: left contributes +psi*n, right contributes -psi*n
  // This balances the pressure gradient at lake-at-rest
  const ADReal correction = (psiL - psiR) * ncomp;

  return correction;
}

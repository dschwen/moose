//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFVFluxKernel.h"
#include "SWEFluxUtils.h"

registerADMooseObject("ShallowWaterApp", SWEFVFluxKernel);

InputParameters
SWEFVFluxKernel::validParams()
{
  InputParameters params = FVFluxKernel::validParams();
  params.addClassDescription(
      "FV face flux for shallow-water equations (h, hu, hv) with hydrostatic HLL flux.");
  params.addRequiredCoupledVar("h", "Conserved variable: water depth");
  params.addRequiredCoupledVar("hu", "Conserved variable: x-momentum (h*u)");
  params.addRequiredCoupledVar("hv", "Conserved variable: y-momentum (h*v)");
  params.addRequiredCoupledVar("b_var", "Cell-constant bathymetry");
  params.addRequiredCoupledVar("gravity", "Cell-constant gravity");
  params.addParam<Real>("dry_depth", 1e-6, "Depth threshold for dry state");
  return params;
}

SWEFVFluxKernel::SWEFVFluxKernel(const InputParameters & params)
  : FVFluxKernel(params),
    _h_elem(adCoupledValue("h")),
    _hu_elem(adCoupledValue("hu")),
    _hv_elem(adCoupledValue("hv")),
    _h_neighbor(adCoupledNeighborValue("h")),
    _hu_neighbor(adCoupledNeighborValue("hu")),
    _hv_neighbor(adCoupledNeighborValue("hv")),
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
    mooseError("SWEFVFluxKernel: variable must be one of h, hu, hv");
}

ADReal
SWEFVFluxKernel::computeQpResidual()
{
  // Pack left and right states
  SWE::State<true> left{
      _h_elem[_qp], _hu_elem[_qp], _hv_elem[_qp], _b_elem[_qp], _g_elem[_qp]};

  SWE::State<true> right{
      _h_neighbor[_qp], _hu_neighbor[_qp], _hv_neighbor[_qp], _b_neighbor[_qp], _g_neighbor[_qp]};

  // Hydrostatic reconstruction
  auto [Lstar, Rstar] = SWE::hydrostaticReconstruction<true>(left, right, _dry_depth);

  // Compute HLL flux for this equation
  const ADReal Fnum = SWE::hllFlux<true>(Lstar, Rstar, normal(), _equation_index, _dry_depth);

  // FV flux residual uses -F · n convention
  return -Fnum;
}

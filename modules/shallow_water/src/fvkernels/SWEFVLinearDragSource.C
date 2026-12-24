//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFVLinearDragSource.h"
#include "SWEFluxUtils.h"

registerMooseObject("ShallowWaterApp", SWEFVLinearDragSource);

InputParameters
SWEFVLinearDragSource::validParams()
{
  InputParameters params = FVElementalKernel::validParams();
  params.addClassDescription(
      "Drag proportional to the depth-averaged velocity in a momentum equation of the shallow "
      "water equations. The kernel acts on the momentum component given by its variable.");
  params.addRequiredParam<MooseFunctorName>("h", "Water depth");
  params.addRequiredParam<MooseFunctorName>("hu", "x-momentum per unit area, h*u");
  params.addRequiredParam<MooseFunctorName>("hv", "y-momentum per unit area, h*v");
  params.addParam<MooseFunctorName>(
      "hw", "z-momentum per unit area, h*w, on a surface mesh embedded in three dimensions");
  params.addRequiredParam<MooseFunctorName>(
      "coefficient",
      "Drag coefficient with the unit of a velocity. The drag stress divided by the density is "
      "the coefficient times the depth-averaged velocity.");
  // a depth of one micrometer in SI units, far below any resolved flow depth
  params.addRangeCheckedParam<Real>(
      "dry_depth",
      1e-6,
      "dry_depth>0",
      "Water depth below which the velocity is reduced continuously to zero instead of being the "
      "ratio of momentum and depth");
  return params;
}

SWEFVLinearDragSource::SWEFVLinearDragSource(const InputParameters & params)
  : FVElementalKernel(params),
    _h(getFunctor<ADReal>("h")),
    _hu(getFunctor<ADReal>("hu")),
    _hv(getFunctor<ADReal>("hv")),
    _hw(isParamValid("hw") ? &getFunctor<ADReal>("hw") : nullptr),
    _coefficient(getFunctor<ADReal>("coefficient")),
    _dry_depth(getParam<Real>("dry_depth"))
{
  if (_var.name() == getParam<MooseFunctorName>("hu"))
    _component = 0;
  else if (_var.name() == getParam<MooseFunctorName>("hv"))
    _component = 1;
  else if (_hw && _var.name() == getParam<MooseFunctorName>("hw"))
    _component = 2;
  else
    paramError("variable",
               "The kernel must act on one of the momentum variables 'hu', 'hv' or 'hw'.");
}

ADReal
SWEFVLinearDragSource::computeQpResidual()
{
  const auto elem_arg = makeElemArg(_current_elem);
  const auto time = determineState();

  SWE::State<ADReal> state;
  state.h = _h(elem_arg, time);
  state.q = {_hu(elem_arg, time), _hv(elem_arg, time), _hw ? (*_hw)(elem_arg, time) : ADReal(0)};

  // The drag -C u is moved to the left-hand side of the momentum equation. The desingularized
  // velocity vanishes in a dry cell.
  return _coefficient(elem_arg, time) * SWE::velocity(state, _dry_depth)(_component);
}

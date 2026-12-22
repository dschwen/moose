//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFVStageDischargeBC.h"

registerMooseObject("ShallowWaterApp", SWEFVStageDischargeBC);

InputParameters
SWEFVStageDischargeBC::validParams()
{
  InputParameters params = SWEFVFluxBCBase::validParams();
  params.addClassDescription(
      "Open boundary for subcritical shallow water flow that prescribes the free surface "
      "elevation, the normal discharge per unit width, or both. The boundary condition acts on "
      "the water depth variable and assembles the mass and both momentum equations.");
  params.addParam<MooseFunctorName>("stage",
                                    "Free surface elevation, water depth plus bed elevation");
  params.addParam<MooseFunctorName>(
      "discharge", "Discharge per unit width normal to the boundary, positive into the domain");
  return params;
}

SWEFVStageDischargeBC::SWEFVStageDischargeBC(const InputParameters & params)
  : SWEFVFluxBCBase(params),
    _stage(isParamValid("stage") ? &getFunctor<ADReal>("stage") : nullptr),
    _discharge(isParamValid("discharge") ? &getFunctor<ADReal>("discharge") : nullptr)
{
  if (!_stage && !_discharge)
    paramError("stage", "At least one of 'stage' and 'discharge' must be provided.");
}

SWE::State<ADReal>
SWEFVStageDischargeBC::ghostState(const SWE::State<ADReal> & interior,
                                  const ADReal & g,
                                  const RealVectorValue & normal,
                                  const Moose::FaceArg & face,
                                  const Moose::StateArg & time) const
{
  using std::max;
  using std::sqrt;

  const Real nx = normal(0);
  const Real ny = normal(1);

  // velocity of the boundary cell along the outward normal and along the tangent (-ny, nx)
  const auto [u, v] = SWE::velocity(interior, _dry_depth);
  const ADReal un = u * nx + v * ny;
  const ADReal ut = -u * ny + v * nx;

  // the bed is extrapolated, so the hydrostatic reconstruction leaves both depths unchanged
  SWE::State<ADReal> ghost;
  ghost.b = interior.b;
  ghost.h = _stage ? max((*_stage)(face, time) - interior.b, ADReal(0)) : interior.h;

  // ghost momentum along the outward normal and along the tangent
  ADReal hun, hut;
  if (_discharge)
  {
    hun = -(*_discharge)(face, time);
    hut = _stage ? ADReal(0) : ADReal(ghost.h * ut);
  }
  else
  {
    // Gravity wave celerity. A dry state has none, and the derivative of the square root is
    // unbounded at zero depth.
    const auto celerity = [&](const ADReal & h)
    { return MetaPhysicL::raw_value(h) > _dry_depth ? ADReal(sqrt(g * h)) : ADReal(0); };

    // un + 2 c is invariant along the characteristic that travels from the boundary cell to the
    // boundary
    hun = ghost.h * (un + 2 * (celerity(interior.h) - celerity(ghost.h)));
    hut = ghost.h * ut;
  }

  ghost.hu = hun * nx - hut * ny;
  ghost.hv = hun * ny + hut * nx;
  return ghost;
}

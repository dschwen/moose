//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFVWallBC.h"
#include "SWEFluxUtils.h"
#include "SphericalFrame.h"

registerADMooseObject("ShallowWaterApp", SWEFVWallBC);

InputParameters
SWEFVWallBC::validParams()
{
  InputParameters params = FVFluxBC::validParams();
  params.addClassDescription(
      "Reflective wall FV boundary for shallow water equations with hydrostatic HLL flux.");
  params.addRequiredCoupledVar("h", "Conserved variable: water depth");
  params.addRequiredCoupledVar("hu", "Conserved variable: x-momentum (h*u)");
  params.addRequiredCoupledVar("hv", "Conserved variable: y-momentum (h*v)");
  params.addRequiredCoupledVar("b_var", "Cell-constant bathymetry");
  params.addRequiredCoupledVar("gravity", "Cell-constant gravity");
  params.addParam<Real>("dry_depth", 1e-6, "Depth threshold for dry state");
  params.addParam<UserObjectName>(
      "spherical_frame",
      "Optional SphericalFrame UserObject to enable spherical face-local reflection");
  return params;
}

SWEFVWallBC::SWEFVWallBC(const InputParameters & params)
  : FVFluxBC(params),
    _h(adCoupledValue("h")),
    _hu(adCoupledValue("hu")),
    _hv(adCoupledValue("hv")),
    _b(adCoupledValue("b_var")),
    _g(adCoupledValue("gravity")),
    _h_var(coupled("h")),
    _hu_var(coupled("hu")),
    _hv_var(coupled("hv")),
    _equation_index(0),
    _dry_depth(getParam<Real>("dry_depth"))
{
  if (isParamValid("spherical_frame"))
    _spherical_frame = &getUserObject<SphericalFrame>("spherical_frame");
  if (_var.number() == _h_var)
    _equation_index = 0;
  else if (_var.number() == _hu_var)
    _equation_index = 1;
  else if (_var.number() == _hv_var)
    _equation_index = 2;
  else
    mooseError("SWEFVWallBC: variable must be one of h, hu, hv");
}

ADReal
SWEFVWallBC::computeQpResidual()
{
  const ADReal eps(_dry_depth);
  ADRealVectorValue n = normal();
  RealVectorValue t(-MetaPhysicL::raw_value(n(1)), MetaPhysicL::raw_value(n(0)), 0);
  if (_spherical_frame)
  {
    RealVectorValue n_tan, t_tan;
    _spherical_frame->faceFrame(*_face_info, n_tan, t_tan);
    n = ADRealVectorValue(n_tan(0), n_tan(1), n_tan(2));
    t = t_tan;
  }
  const auto nx = n(0), ny = n(1);

  // Interior state
  SWE::State<true> interior{_h[_qp], _hu[_qp], _hv[_qp], _b[_qp], _g[_qp]};

  // Reflective ghost state: reverse normal velocity component
  const ADReal hI_safe = std::max(interior.h, eps);
  const ADReal unI = (interior.hu * nx + interior.hv * ny) / hI_safe;
  const ADReal utI = (interior.hu * t(0) + interior.hv * t(1)) / hI_safe;

  // Ghost: flip normal velocity
  const ADReal unG = -unI;
  const ADReal utG = utI;

  // Reconstruct ghost velocity in (x,y) coordinates
  const ADReal uG = unG * nx - utG * ny;
  const ADReal vG = unG * ny + utG * nx;

  SWE::State<true> ghost{
      interior.h,         // Same depth
      interior.h * uG,    // Reflected momentum
      interior.h * vG,    // Reflected momentum
      interior.b,         // Same bathymetry
      interior.g          // Same gravity
  };

  // Hydrostatic reconstruction at boundary
  auto [Istar, Gstar] = SWE::hydrostaticReconstruction<true>(interior, ghost, _dry_depth);

  // Compute HLL flux with ghost state (use local normal in spherical mode)
  const ADRealVectorValue nloc = _spherical_frame ? ADRealVectorValue(1, 0, 0) : n;
  const ADReal Fnum = SWE::hllFlux<true>(Istar, Gstar, nloc, _equation_index, _dry_depth);
  return Fnum;
}

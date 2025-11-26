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
#include "Limiter.h"
#include "SphericalFrame.h"
#include "Limiter.h"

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
  MooseEnum limiter = Moose::FV::moose_limiter_type;
  limiter = "venkatakrishnan";
  params.addParam<MooseEnum>("limiter", limiter, "Limiter to reconstruct face states");
  params.addParam<bool>("correct_skewness", false, "Apply skew correction for face interpolation");
  params.addParam<UserObjectName>(
      "spherical_frame",
      "Optional SphericalFrame UserObject to enable spherical face-local frames (surface meshes)");
  return params;
}

SWEFVFluxKernel::SWEFVFluxKernel(const InputParameters & params)
  : FVFluxKernel(params),
    _limiter_type(static_cast<Moose::FV::LimiterType>(static_cast<int>(getParam<MooseEnum>("limiter")))),
    _correct_skewness(getParam<bool>("correct_skewness")),
    _h_functor(getFunctor<ADReal>("h")),
    _hu_functor(getFunctor<ADReal>("hu")),
    _hv_functor(getFunctor<ADReal>("hv")),
    _b_functor(getFunctor<ADReal>("b_var")),
    _g_functor(getFunctor<ADReal>("gravity")),
    _spherical_frame(isParamValid("spherical_frame")
                         ? &getUserObject<SphericalFrame>("spherical_frame")
                         : nullptr),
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
  // Determine upwind direction; optionally on a sphere use face-local normal
  const ADReal eps(_dry_depth);
  ADRealVectorValue n_cart = normal();
  if (_spherical_frame)
  {
    RealVectorValue n_tan, t_tan;
    _spherical_frame->faceFrame(*_face_info, n_tan, t_tan);
    n_cart = ADRealVectorValue(n_tan(0), n_tan(1), n_tan(2)); // use in-surface normal for orientation only
  }
  const ADReal hLc = std::max(_h_elem[_qp], eps);
  const ADReal hRc = std::max(_h_neighbor[_qp], eps);
  const ADReal unL_c = (_hu_elem[_qp] * n_cart(0) + _hv_elem[_qp] * n_cart(1)) / hLc;
  const ADReal unR_c = (_hu_neighbor[_qp] * n_cart(0) + _hv_neighbor[_qp] * n_cart(1)) / hRc;
  const Real un_avg = 0.5 * (MetaPhysicL::raw_value(unL_c) + MetaPhysicL::raw_value(unR_c));

  // Face reconstruction using limiter with upwind orientation
  const auto state = determineState();
  const bool left_is_upwind = (un_avg >= 0.0);
  const auto face_left = makeFace(*_face_info, _limiter_type, left_is_upwind, _correct_skewness, &state);
  const auto face_right = makeFace(*_face_info, _limiter_type, !left_is_upwind, _correct_skewness, &state);

  SWE::State<true> left{_h_functor(face_left, state),
                        _hu_functor(face_left, state),
                        _hv_functor(face_left, state),
                        _b_functor(face_left, state),
                        _g_functor(face_left, state)};

  SWE::State<true> right{_h_functor(face_right, state),
                         _hu_functor(face_right, state),
                         _hv_functor(face_right, state),
                         _b_functor(face_right, state),
                         _g_functor(face_right, state)};

  // If spherical frame provided, rotate momentum components from element basis to face-local
  RealVectorValue n_local(1, 0, 0); // default planar normal in local (n,t) coords
  if (_spherical_frame)
  {
    RealVectorValue e1L, e2L, nL, e1R, e2R, nR, n_tan, t_tan;
    _spherical_frame->elementFrame(_face_info->elemPtr(), e1L, e2L, nL);
    _spherical_frame->elementFrame(_face_info->neighborPtr(), e1R, e2R, nR);
    _spherical_frame->faceFrame(*_face_info, n_tan, t_tan);

    // Build 3D momentum vectors and project onto (n_tan, t_tan)
    const ADReal mL_n = (e1L * n_tan) * left.hu + (e2L * n_tan) * left.hv;
    const ADReal mL_t = (e1L * t_tan) * left.hu + (e2L * t_tan) * left.hv;
    const ADReal mR_n = (e1R * n_tan) * right.hu + (e2R * n_tan) * right.hv;
    const ADReal mR_t = (e1R * t_tan) * right.hu + (e2R * t_tan) * right.hv;
    left.hu = mL_n;
    left.hv = mL_t;
    right.hu = mR_n;
    right.hv = mR_t;
  }

  // Hydrostatic reconstruction
  auto [Lstar, Rstar] = SWE::hydrostaticReconstruction<true>(left, right, _dry_depth);

  // Compute HLL flux for this equation (F · n outward from elem)
  ADRealVectorValue nvec = normal();
  if (_spherical_frame)
    nvec = ADRealVectorValue(1, 0, 0);
  const ADReal Fnum = SWE::hllFlux<true>(Lstar, Rstar, nvec, _equation_index, _dry_depth);
  return Fnum;
}

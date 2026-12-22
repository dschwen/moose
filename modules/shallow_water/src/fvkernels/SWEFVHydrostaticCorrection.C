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
#include "MooseMesh.h"
#include "SphericalFrame.h"

registerADMooseObject("ShallowWaterApp", SWEFVHydrostaticCorrection);

InputParameters
SWEFVHydrostaticCorrection::validParams()
{
  InputParameters params = FVElementalKernel::validParams();
  params.addClassDescription(
      "Hydrostatic pressure correction for SWE momentum equations. "
      "Sums face contributions to achieve well-balanced discretization.");
  params.addRequiredCoupledVar("h", "Conserved variable: water depth");
  params.addRequiredCoupledVar("hu", "Conserved variable: x-momentum (h*u)");
  params.addRequiredCoupledVar("hv", "Conserved variable: y-momentum (h*v)");
  params.addRequiredCoupledVar("b_var", "Cell-constant bathymetry");
  params.addRequiredCoupledVar("gravity", "Cell-constant gravity");
  params.addParam<Real>("dry_depth", 1e-6, "Depth threshold for dry state");
  params.addParam<UserObjectName>(
      "spherical_frame",
      "Optional SphericalFrame UserObject to project momentum correction components on a sphere");
  return params;
}

SWEFVHydrostaticCorrection::SWEFVHydrostaticCorrection(const InputParameters & params)
  : FVElementalKernel(params),
    _h_elem(adCoupledValue("h")),
    _b_elem(adCoupledValue("b_var")),
    _g_elem(adCoupledValue("gravity")),
    _h_functor(getFunctor<ADReal>("h")),
    _b_functor(getFunctor<ADReal>("b_var")),
    _g_functor(getFunctor<ADReal>("gravity")),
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

  // Sum contributions from all faces of the element
  ADReal correction(0.0);

  // Get element state
  const ADReal hL = _h_elem[_qp];
  const ADReal bL = _b_elem[_qp];
  const ADReal gL = _g_elem[_qp];

  // Loop over element faces
  for (unsigned int side = 0; side < _current_elem->n_sides(); ++side)
  {
    // Get face information
    const Elem * neighbor = _current_elem->neighbor_ptr(side);

    // Skip boundary faces (handled by BCs)
    if (!neighbor)
      continue;

    // Get face info
    auto face_info = _mesh.faceInfo(_current_elem, side);
    Real orientation = 1.0;
    if (!face_info)
    {
      face_info = _mesh.faceInfo(neighbor, neighbor->which_neighbor_am_i(_current_elem));
      orientation = -1.0;
    }

    RealVectorValue normal = orientation * face_info->normal();
    RealVectorValue e1, e2, n_surf;
    const SphericalFrame * sframe = nullptr;
    if (isParamValid("spherical_frame"))
    {
      sframe = &getUserObject<SphericalFrame>("spherical_frame");
      RealVectorValue n_tan, t_tan;
      sframe->faceFrame(*face_info, n_tan, t_tan);
      normal = n_tan;
      sframe->elementFrame(_current_elem, e1, e2, n_surf);
    }
    const Real face_area = face_info->faceArea();

    // Get neighbor state using functors
    const auto neighbor_elem_arg = makeElemArg(neighbor);
    const auto state_arg = determineState();

    const ADReal hR = _h_functor(neighbor_elem_arg, state_arg);
    const ADReal bR = _b_functor(neighbor_elem_arg, state_arg);
    const ADReal gR = _g_functor(neighbor_elem_arg, state_arg);

    // Hydrostatic reconstruction
    const ADReal etaL = hL + bL;
    const ADReal etaR = hR + bR;
    const ADReal bstar = std::max(bL, bR);
    const ADReal zero(0.0);
    const ADReal hLstar = std::max(zero, etaL - bstar);
    const ADReal hRstar = std::max(zero, etaR - bstar);

    // Average gravity
    const ADReal g = 0.5 * (gL + gR);

    // Pressure difference correction for this face
    const ADReal psiL = 0.5 * g * (hL * hL - hLstar * hLstar);

    // Select normal component based on equation
    Real ncomp;
    if (!sframe)
      ncomp = (_equation_index == 1) ? normal(0) : normal(1);
    else
      ncomp = (_equation_index == 1 ? (normal * e1) : (normal * e2));

    // Add contribution: psiL * n_component * face_area
    // Divided by element volume to get volumetric source
    correction += psiL * ncomp * face_area / _assembly.elemVolume();
  }

  return correction;
}

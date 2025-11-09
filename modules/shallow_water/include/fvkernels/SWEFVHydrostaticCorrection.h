//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "FVElementalKernel.h"
#include "MooseVariableFV.h"
class SphericalFrame;

/**
 * Hydrostatic pressure correction for shallow water momentum equations.
 * This is a volumetric source term that sums face contributions to achieve
 * well-balanced discretization (preserves lake-at-rest over variable bathymetry).
 */
class SWEFVHydrostaticCorrection : public FVElementalKernel
{
public:
  static InputParameters validParams();

  SWEFVHydrostaticCorrection(const InputParameters & parameters);

protected:
  virtual ADReal computeQpResidual() override;

  /// Water depth on element
  const ADVariableValue & _h_elem;
  /// Bathymetry on element
  const ADVariableValue & _b_elem;
  /// Gravity on element
  const ADVariableValue & _g_elem;

  /// Functors for neighbor access
  const Moose::Functor<ADReal> & _h_functor;
  const Moose::Functor<ADReal> & _b_functor;
  const Moose::Functor<ADReal> & _g_functor;

  /// Variable numbers for equation identification
  const unsigned int _h_var;
  const unsigned int _hu_var;
  const unsigned int _hv_var;

  /// Which equation (0=h, 1=hu, 2=hv)
  unsigned int _equation_index;

  /// Dry state threshold
  const Real _dry_depth;

  // Optional spherical frame for component projection
  const SphericalFrame * _spherical_frame = nullptr;
};

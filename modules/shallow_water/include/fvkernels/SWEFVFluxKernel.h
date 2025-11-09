//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "FVFluxKernel.h"

class SphericalFrame;

/**
 * Finite-volume face flux for 2D shallow-water equations using hydrostatic reconstruction
 * and HLL (Rusanov/HLL) numerical flux. Computes the k-th component (k=0,1,2 for h,hu,hv)
 * based on the variable this kernel is applied to.
 */
class SWEFVFluxKernel : public FVFluxKernel
{
public:
  static InputParameters validParams();

  SWEFVFluxKernel(const InputParameters & params);

protected:
  virtual ADReal computeQpResidual() override;

  // Face reconstruction controls
  Moose::FV::LimiterType _limiter_type;
  const bool _correct_skewness;

  // Variable functors for face evaluation
  const Moose::Functor<ADReal> & _h_functor;
  const Moose::Functor<ADReal> & _hu_functor;
  const Moose::Functor<ADReal> & _hv_functor;
  const Moose::Functor<ADReal> & _b_functor;
  const Moose::Functor<ADReal> & _g_functor;

  // Optional spherical frame for surface meshes
  const SphericalFrame * _spherical_frame = nullptr;

  // Coupled variables (elem and neighbor values are available via AD interfaces)
  const ADVariableValue & _h_elem;
  const ADVariableValue & _hu_elem;
  const ADVariableValue & _hv_elem;
  const ADVariableValue & _h_neighbor;
  const ADVariableValue & _hu_neighbor;
  const ADVariableValue & _hv_neighbor;

  // Cell-constant bathymetry and gravity
  const ADVariableValue & _b_elem;
  const ADVariableValue & _b_neighbor;
  const ADVariableValue & _g_elem;
  const ADVariableValue & _g_neighbor;

  // Equation index mapping for the current variable (0=h,1=hu,2=hv)
  const unsigned int _h_var;
  const unsigned int _hu_var;
  const unsigned int _hv_var;
  unsigned int _equation_index;

  // Parameters
  const Real _dry_depth;
};

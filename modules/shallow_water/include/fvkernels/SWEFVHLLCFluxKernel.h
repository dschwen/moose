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
 * FV face flux kernel for shallow-water equations using HLLC with hydrostatic reconstruction.
 */
class SWEFVHLLCFluxKernel : public FVFluxKernel
{
public:
  static InputParameters validParams();
  SWEFVHLLCFluxKernel(const InputParameters & params);

protected:
  ADReal computeQpResidual() override;

  // Face reconstruction controls
  Moose::FV::LimiterType _limiter_type;
  const bool _correct_skewness;

  // Variable functors
  const Moose::Functor<ADReal> & _h_functor;
  const Moose::Functor<ADReal> & _hu_functor;
  const Moose::Functor<ADReal> & _hv_functor;
  const Moose::Functor<ADReal> & _b_functor;
  const Moose::Functor<ADReal> & _g_functor;

  // Optional spherical frame
  const SphericalFrame * _spherical_frame = nullptr;

  // Coupled variables and aux
  const ADVariableValue & _h_elem;
  const ADVariableValue & _hu_elem;
  const ADVariableValue & _hv_elem;
  const ADVariableValue & _h_neighbor;
  const ADVariableValue & _hu_neighbor;
  const ADVariableValue & _hv_neighbor;
  const ADVariableValue & _b_elem;
  const ADVariableValue & _b_neighbor;
  const ADVariableValue & _g_elem;
  const ADVariableValue & _g_neighbor;

  unsigned int _equation_index;
  const unsigned int _h_var;
  const unsigned int _hu_var;
  const unsigned int _hv_var;
  const Real _dry_depth;
};

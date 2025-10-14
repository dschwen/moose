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

/**
 * Adds hydrostatic correction to momentum equations for well-balanced shallow water scheme.
 * This ensures lake-at-rest (eta = const) is preserved when using hydrostatic reconstruction.
 *
 * Should be applied to momentum variables (hu, hv) on all internal faces where
 * SWEFVFluxKernel is used.
 */
class SWEFVHydrostaticCorrection : public FVFluxKernel
{
public:
  static InputParameters validParams();

  SWEFVHydrostaticCorrection(const InputParameters & params);

protected:
  virtual ADReal computeQpResidual() override;

  // Coupled variables
  const ADVariableValue & _h_elem;
  const ADVariableValue & _h_neighbor;
  const ADVariableValue & _b_elem;
  const ADVariableValue & _b_neighbor;
  const ADVariableValue & _g_elem;
  const ADVariableValue & _g_neighbor;

  // Equation index mapping
  const unsigned int _h_var;
  const unsigned int _hu_var;
  const unsigned int _hv_var;
  unsigned int _equation_index;

  // Dry depth threshold
  const Real _dry_depth;
};

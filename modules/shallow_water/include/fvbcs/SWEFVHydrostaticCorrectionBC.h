//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "FVFluxBC.h"

/**
 * FV boundary contribution for the shallow-water hydrostatic correction on momentum equations.
 *
 * This adds the one-sided Audusse-style hydrostatic pressure correction on boundary faces to
 * maintain well-balancing in conjunction with the interior hydrostatic correction elemental kernel.
 *
 * Residual contribution (momentum only):
 *   R += psi_L * n_component, with psi_L = 0.5 * g * (h_L^2 - h_L*^2)
 * where h_L* is obtained via hydrostatic reconstruction using a boundary bathymetry on the ghost
 * side. For reflective walls this reduces to psi_L = 0.
 */
class SWEFVHydrostaticCorrectionBC : public FVFluxBC
{
public:
  static InputParameters validParams();
  SWEFVHydrostaticCorrectionBC(const InputParameters & params);

protected:
  ADReal computeQpResidual() override;

  // Coupled primary and auxiliary fields
  const ADVariableValue & _h;
  const ADVariableValue & _b;
  const ADVariableValue & _g;

  // Variable numbering to select equation index
  const unsigned int _h_var;
  const unsigned int _hu_var;
  const unsigned int _hv_var;
  unsigned int _equation_index;

  // Parameters
  const Real _dry_depth;
};


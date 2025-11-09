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
class SphericalFrame;

/**
 * Reflective wall boundary condition for SWE in FV form.
 * Builds a ghost state by reflecting the normal velocity and computes
 * hydrostatic HLL flux to supply zero mass flux and consistent pressure.
 */
class SWEFVWallBC : public FVFluxBC
{
public:
  static InputParameters validParams();

  SWEFVWallBC(const InputParameters & params);

protected:
  virtual ADReal computeQpResidual() override;

  // Coupled conserved variables
  const ADVariableValue & _h;
  const ADVariableValue & _hu;
  const ADVariableValue & _hv;

  // Cell-constant fields
  const ADVariableValue & _b;
  const ADVariableValue & _g;

  // Variable indices for equation mapping
  const unsigned int _h_var;
  const unsigned int _hu_var;
  const unsigned int _hv_var;
  unsigned int _equation_index;

  const Real _dry_depth;

  // Optional spherical frame
  const SphericalFrame * _spherical_frame = nullptr;
};

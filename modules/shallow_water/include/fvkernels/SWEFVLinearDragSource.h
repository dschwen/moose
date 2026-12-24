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

/**
 * Drag proportional to the depth-averaged velocity in a momentum equation of the shallow water
 * equations for the conserved variables (h, hu, hv), such as the drag by the generation of
 * internal waves over rough bathymetry. The kernel acts on the momentum component given by its
 * variable.
 */
class SWEFVLinearDragSource : public FVElementalKernel
{
public:
  static InputParameters validParams();
  SWEFVLinearDragSource(const InputParameters & params);

protected:
  ADReal computeQpResidual() override;

  /// Conserved variables h, hu, hv
  const Moose::Functor<ADReal> & _h;
  const Moose::Functor<ADReal> & _hu;
  const Moose::Functor<ADReal> & _hv;
  /// z-momentum, or nullptr on planar meshes
  const Moose::Functor<ADReal> * const _hw;
  /// Drag coefficient C, the ratio of the stress divided by the density to the velocity
  const Moose::Functor<ADReal> & _coefficient;
  /// Water depth below which the velocity is desingularized
  const Real _dry_depth;
  /// Cartesian component of the momentum that the kernel variable holds
  unsigned int _component;
};

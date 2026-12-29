//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "MeshGenerator.h"

/**
 * Moves the nodes of a surface mesh onto a sphere, for example after refining part of a mesh of
 * a sphere. A hanging node is placed on the edge of the coarser element it borders instead, so
 * the faces of the finer elements along that edge coincide with it. Finite volume fluxes with a
 * linear reconstruction are not consistent across faces that leave the edge of the coarse cell.
 */
class SWESphereProjectionGenerator : public MeshGenerator
{
public:
  static InputParameters validParams();

  SWESphereProjectionGenerator(const InputParameters & parameters);

  std::unique_ptr<MeshBase> generate() override;

protected:
  /// the mesh to modify
  std::unique_ptr<MeshBase> & _input;
  /// radius of the sphere
  const Real _radius;
  /// center of the sphere
  const Point _center;
};

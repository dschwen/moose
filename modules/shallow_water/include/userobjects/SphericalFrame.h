//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "ElementUserObject.h"
#include "FaceInfo.h"
#include <unordered_map>

/**
 * Provides cached tangent frames on a spherical surface mesh.
 *
 * Per-element: returns an orthonormal tangent basis {e1,e2} and outward radial n.
 * Per-face: returns the in-surface unit normal n_tan (pointing outward from elem) and
 * a tangent t_tan = n_surf × n_tan, both orthonormal and tangent to the sphere.
 */
class SphericalFrame : public ElementUserObject
{
public:
  static InputParameters validParams();
  SphericalFrame(const InputParameters & params);

  void initialize() override {}
  void execute() override {}
  void finalize() override {}
  void threadJoin(const UserObject & /*uo*/) override {}

  // Per-element frame at current element
  void elementFrame(const Elem * elem,
                    RealVectorValue & e1,
                    RealVectorValue & e2,
                    RealVectorValue & n_surf) const;

  // Per-face frame for a given face info (face normal is assumed outward wrt elem)
  void faceFrame(const FaceInfo & fi,
                 RealVectorValue & n_tan,
                 RealVectorValue & t_tan) const;

private:
  static RealVectorValue normalizeVec(const RealVectorValue & v);
  static RealVectorValue projectTangent(const RealVectorValue & v, const RealVectorValue & n);

  // Cached frames: elem id -> {e1,e2,n}
  mutable std::unordered_map<dof_id_type, std::array<RealVectorValue, 3>> _elem_frames;
};

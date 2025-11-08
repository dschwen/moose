//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SphericalFrame.h"
#include "libmesh/elem.h"

registerMooseObject("ShallowWaterApp", SphericalFrame);

InputParameters
SphericalFrame::validParams()
{
  InputParameters params = ElementUserObject::validParams();
  params.addClassDescription(
      "Computes per-element tangent frames and per-face tangent/normal frames on a sphere.");
  return params;
}

SphericalFrame::SphericalFrame(const InputParameters & params) : ElementUserObject(params) {}

RealVectorValue
SphericalFrame::normalizeVec(const RealVectorValue & v)
{
  const Real n = v.norm();
  if (n > 0.0)
    return v / n;
  return RealVectorValue(0, 0, 0);
}

RealVectorValue
SphericalFrame::projectTangent(const RealVectorValue & v, const RealVectorValue & n)
{
  // Remove normal component: v_tan = v - (v·n) n
  return v - (v * n) * n;
}

void
SphericalFrame::elementFrame(const Elem * elem,
                             RealVectorValue & e1,
                             RealVectorValue & e2,
                             RealVectorValue & n_surf) const
{
  const dof_id_type id = elem->id();
  auto it = _elem_frames.find(id);
  if (it != _elem_frames.end())
  {
    e1 = it->second[0];
    e2 = it->second[1];
    n_surf = it->second[2];
    return;
  }

  // Compute from element centroid
  const Point xc = elem->vertex_average();
  n_surf = normalizeVec(RealVectorValue(xc(0), xc(1), xc(2)));

  // Choose reference close to global z-axis, switch at poles
  RealVectorValue ref(0, 0, 1);
  if (std::abs(n_surf * ref) > 0.95) // near poles -> use x-axis
    ref = RealVectorValue(1, 0, 0);

  e1 = normalizeVec(ref.cross(n_surf));
  e2 = n_surf.cross(e1);

  _elem_frames.emplace(id, std::array<RealVectorValue, 3>{e1, e2, n_surf});
}

void
SphericalFrame::faceFrame(const FaceInfo & fi, RealVectorValue & n_tan, RealVectorValue & t_tan) const
{
  // Surface normal at face centroid
  const Point fc = fi.faceCentroid();
  const RealVectorValue n_surf = normalizeVec(RealVectorValue(fc(0), fc(1), fc(2)));

  // Start from FaceInfo normal and project to tangent plane to ensure in-surface
  RealVectorValue nf = fi.normal();
  n_tan = projectTangent(nf, n_surf);
  const Real nt_norm = n_tan.norm();
  if (nt_norm <= 1e-14)
  {
    // Fallback: use direction from elem centroid to neighbor centroid
    const RealVectorValue d = RealVectorValue(fi.neighborCentroid() - fi.elemCentroid());
    const RealVectorValue d_tan = projectTangent(d, n_surf);
    // normal is perpendicular to the face edge direction; use cross(n_surf, edge_tangent)
    n_tan = normalizeVec(n_surf.cross(d_tan));
  }
  else
    n_tan /= nt_norm;

  // Right-handed tangent along the face
  t_tan = n_surf.cross(n_tan);
}


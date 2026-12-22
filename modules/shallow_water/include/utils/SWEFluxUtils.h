//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "ADReal.h"
#include "MooseTypes.h"
#include "MooseEnum.h"

#include "libmesh/vector_value.h"

#include <array>
#include <cmath>
#include <utility>

class InputParameters;
class FaceInfo;
namespace libMesh
{
class Elem;
}

/**
 * Face-local building blocks of the finite volume discretization of the shallow water equations
 * for the water depth h and the momentum vector q = h u. All functions are templated on the scalar type so that
 * they serve both residual (Real) and automatic differentiation (ADReal) evaluations.
 */
namespace SWE
{
/// Approximate Riemann solvers
enum class FluxType
{
  HLL,
  HLLC
};

/// Options for the 'flux' parameter, in the order of FluxType
MooseEnum fluxTypeOptions();

/// Parameters shared by the objects that evaluate the numerical flux
InputParameters fluxParams();

/// Water depth, Cartesian momentum vector and bed elevation on one side of a face
template <typename T>
struct State
{
  T h;
  libMesh::VectorValue<T> q;
  T b;
};

/**
 * Directions in which the momentum is resolved at a face. On a planar mesh both normals are the
 * face normal. On a surface embedded in three dimensions the two cells adjacent to a face lie in
 * different planes: each side then has its own normal, perpendicular to the face within the plane
 * of its cell, while the tangent along the face is common to both. Projecting the momentum of
 * each cell onto its own normal and applying the flux along it transports the momentum across
 * the fold between the two planes, which is how the curvature of the surface enters the scheme.
 */
struct FaceFrame
{
  /// unit normal in the plane of the element, pointing out of the element
  libMesh::VectorValue<Real> n_elem;
  /// unit normal in the plane of the neighbor, pointing into the neighbor
  libMesh::VectorValue<Real> n_neighbor;
  /// unit tangent along the face
  libMesh::VectorValue<Real> t;
};

/**
 * Frame of a face
 * @param embedded_surface whether the mesh is a surface embedded in three dimensions
 */
FaceFrame faceFrame(const FaceInfo & fi, bool embedded_surface);

/// Unit normal of a two-dimensional element embedded in three dimensions
libMesh::VectorValue<Real> surfaceNormal(const libMesh::Elem & elem);

/**
 * Velocity of a state. Cells shallower than dry_depth are treated as being at rest, which avoids
 * dividing the momentum by a vanishing depth.
 */
template <typename T>
libMesh::VectorValue<T>
velocity(const State<T> & s, const Real dry_depth)
{
  if (MetaPhysicL::raw_value(s.h) <= dry_depth)
    return libMesh::VectorValue<T>(T(0), T(0), T(0));
  return s.q / s.h;
}

/**
 * Bound the velocity of a reconstructed face state by the velocities of the two cells adjacent to
 * the face. Depth and momentum are reconstructed independently, so in shallow water next to a
 * wet-dry front their ratio at a face can exceed any velocity present in the cells, which
 * destabilizes the scheme. The momentum of the face state is recomputed from the bounded velocity.
 */
template <typename T>
void
boundVelocity(State<T> & face,
              const State<T> & cell_a,
              const State<T> & cell_b,
              const Real dry_depth)
{
  using std::max;
  using std::min;

  const auto u = velocity(face, dry_depth);
  const auto ua = velocity(cell_a, dry_depth);
  const auto ub = velocity(cell_b, dry_depth);
  for (const auto i : make_range(Moose::dim))
    face.q(i) = face.h * max(min(u(i), max(ua(i), ub(i))), min(ua(i), ub(i)));
}

/**
 * Hydrostatic reconstruction of Audusse et al., SIAM J. Sci. Comput. 25 (2004). Both depths are
 * measured from the higher of the two bed elevations and the velocities are kept, so that a flat
 * free surface produces identical states on both sides of the face.
 */
template <typename T>
std::pair<State<T>, State<T>>
hydrostaticReconstruction(const State<T> & left, const State<T> & right, const Real dry_depth)
{
  using std::max;

  const T b_star = max(left.b, right.b);
  const auto reconstruct = [&](const State<T> & s)
  {
    State<T> r;
    r.b = b_star;
    r.h = max(T(s.h + s.b - b_star), T(0));
    r.q = r.h * velocity(s, dry_depth);
    return r;
  };

  return {reconstruct(left), reconstruct(right)};
}

/**
 * Numerical flux through a face from the left to the right state.
 * @param n_left unit normal on the left side, pointing toward the right state
 * @param n_right unit normal on the right side, pointing away from the left state
 * @param t unit tangent along the face
 * @return the fluxes of mass, normal momentum and tangential momentum. The momentum fluxes act
 * along the normal and the tangent of the side they are applied to.
 *
 * The wave speed estimates are those of Toro, "Shock-Capturing Methods for Free-Surface Shallow
 * Flows" (2001), ch. 10, including the dry-bed limits. The HLLC flux differs from HLL only in the
 * tangential momentum, which is advected with the mass flux and upwinded with the speed of the
 * contact wave.
 */
template <typename T>
std::array<T, 3>
numericalFlux(const State<T> & left,
              const State<T> & right,
              const T & g,
              const libMesh::VectorValue<Real> & n_left,
              const libMesh::VectorValue<Real> & n_right,
              const libMesh::VectorValue<Real> & t,
              const FluxType type,
              const Real dry_depth)
{
  using std::max;
  using std::min;
  using std::sqrt;

  const bool wet_l = MetaPhysicL::raw_value(left.h) > dry_depth;
  const bool wet_r = MetaPhysicL::raw_value(right.h) > dry_depth;
  if (!wet_l && !wet_r)
    return {{T(0), T(0), T(0)}};

  // normal and tangential velocities and gravity wave celerities
  const auto vel_l = velocity(left, dry_depth);
  const auto vel_r = velocity(right, dry_depth);
  const T unl = vel_l * n_left;
  const T utl = vel_l * t;
  const T unr = vel_r * n_right;
  const T utr = vel_r * t;
  const T cl = wet_l ? T(sqrt(g * left.h)) : T(0);
  const T cr = wet_r ? T(sqrt(g * right.h)) : T(0);

  // fastest left and right going waves; a dry side is bounded by the front of the rarefaction
  // that spreads from the wet side
  T sl, sr;
  if (!wet_r)
  {
    sl = unl - cl;
    sr = unl + 2 * cl;
  }
  else if (!wet_l)
  {
    sl = unr - 2 * cr;
    sr = unr + cr;
  }
  else
  {
    sl = min(T(unl - cl), T(unr - cr));
    sr = max(T(unl + cl), T(unr + cr));
  }

  // conserved variables and physical fluxes in the face frame (mass, normal and tangential momentum)
  const std::array<T, 3> u_l = {{left.h, left.h * unl, left.h * utl}};
  const std::array<T, 3> u_r = {{right.h, right.h * unr, right.h * utr}};
  const std::array<T, 3> f_l = {
      {u_l[1], u_l[1] * unl + 0.5 * g * left.h * left.h, u_l[1] * utl}};
  const std::array<T, 3> f_r = {
      {u_r[1], u_r[1] * unr + 0.5 * g * right.h * right.h, u_r[1] * utr}};

  std::array<T, 3> f;
  if (MetaPhysicL::raw_value(sl) >= 0)
    f = f_l;
  else if (MetaPhysicL::raw_value(sr) <= 0)
    f = f_r;
  else
  {
    for (const auto k : make_range(3))
      f[k] = (sr * f_l[k] - sl * f_r[k] + sl * sr * (u_r[k] - u_l[k])) / (sr - sl);

    if (type == FluxType::HLLC)
    {
      // speed of the contact wave; the denominator is negative whenever one side is wet
      const T s_star = (sl * right.h * (unr - sr) - sr * left.h * (unl - sl)) /
                       (right.h * (unr - sr) - left.h * (unl - sl));
      f[2] = f[0] * (MetaPhysicL::raw_value(s_star) >= 0 ? utl : utr);
    }
  }

  return f;
}

/**
 * Pressure term that a cell adds to its own momentum balance at a face, as a multiple of the
 * outward unit normal. It makes the scheme well-balanced: together with the flux of the
 * hydrostatically reconstructed states it sums to zero over the faces of a cell for a lake at
 * rest (h + b constant), and for moving water it is a consistent discretization of the bed slope
 * source g h grad(b) that is second-order accurate if the face values are.
 *
 * @param g gravitational acceleration
 * @param h_cell depth at the cell centroid
 * @param b_cell bed elevation at the cell centroid
 * @param face this cell's reconstructed state at the face
 * @param h_star this cell's depth at the face after hydrostatic reconstruction
 */
template <typename T>
T
bedSlopePressure(
    const T & g, const T & h_cell, const T & b_cell, const State<T> & face, const T & h_star)
{
  // The first term replaces the pressure of the reconstructed depth with the pressure of the face
  // depth (Audusse et al. 2004, eq. 2.14). The second term is the bed slope source inside the
  // cell, between the centroid and the face (ibid., eq. 4.3, written per face).
  return 0.5 * g * (face.h * face.h - h_star * h_star - (face.h + h_cell) * (b_cell - face.b));
}
} // namespace SWE

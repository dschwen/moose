//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWEFVFluxKernel.h"
#include "Limiter.h"
#include "SystemBase.h"

registerMooseObject("ShallowWaterApp", SWEFVFluxKernel);

InputParameters
SWEFVFluxKernel::validParams()
{
  InputParameters params = FVFluxKernel::validParams();
  params += SWE::fluxParams();
  params.addClassDescription(
      "Well-balanced HLL or HLLC face fluxes of the shallow water equations. The kernel acts on "
      "the water depth variable and assembles the mass and all momentum equations.");
  MooseEnum limiter = Moose::FV::moose_limiter_type;
  limiter = "upwind";
  params.addParam<MooseEnum>(
      "limiter",
      limiter,
      "Limiter of the linear reconstruction of depth, momentum and bed elevation at the faces. "
      "'upwind' uses the cell values (first order).");
  params.addRangeCheckedParam<Real>(
      "max_relative_bed_step",
      0.2,
      "max_relative_bed_step >= 0",
      "On a surface mesh, a face uses the cell values if the bed elevation of one of its two cells "
      "differs from that of a face neighbor by more than this fraction of the smaller of their "
      "depths.");
  // limited reconstructions use the cell gradients on both sides of a face
  params.set<unsigned short>("ghost_layers") = 2;
  return params;
}

SWEFVFluxKernel::SWEFVFluxKernel(const InputParameters & params)
  : FVFluxKernel(params),
    _h(getFunctor<ADReal>(_var.name())),
    _hu(getFunctor<ADReal>("hu")),
    _hv(getFunctor<ADReal>("hv")),
    _hw(isCoupled("hw") ? &getFunctor<ADReal>("hw") : nullptr),
    _b(getFunctor<ADReal>("bathymetry")),
    _g(getFunctor<ADReal>("gravity")),
    _vars({&_var, getFieldVar("hu", 0), getFieldVar("hv", 0)}),
    _flux_type(getParam<MooseEnum>("flux").getEnum<SWE::FluxType>()),
    _limiter_type(Moose::FV::LimiterType(int(getParam<MooseEnum>("limiter")))),
    _dry_depth(getParam<Real>("dry_depth")),
    _max_relative_bed_step(getParam<Real>("max_relative_bed_step"))
{
  if (_hw)
  {
    _vars.push_back(getFieldVar("hw", 0));
    // The cell gradients of the variables are computed with a single normal per face, which
    // cannot lie in the planes of both adjacent cells of a curved surface, so the gradient of a
    // constant field does not vanish. Surface meshes use the gradients of surfaceFaceState()
    // instead, which are not limited.
    if (_limiter_type != Moose::FV::LimiterType::Upwind &&
        _limiter_type != Moose::FV::LimiterType::SOU)
      paramError("limiter",
                 "Only 'upwind' and 'sou' are supported on a surface mesh embedded in three "
                 "dimensions.");
  }
  else if (_subproblem.mesh().getMesh().spatial_dimension() == 3)
    paramError("hw",
               "On a surface mesh embedded in three dimensions the momentum has three Cartesian "
               "components and 'hw' must be provided.");

  for (const auto * const var : _vars)
    if (!var->isFV() || var->kind() != Moose::VarKindType::VAR_SOLVER)
      paramError("variable",
                 "The water depth and the momentum components must be finite volume solution "
                 "variables.");
}

ADReal
SWEFVFluxKernel::computeQpResidual()
{
  mooseError("SWEFVFluxKernel assembles its residuals in assemble()");
}

void
SWEFVFluxKernel::computeResidual(const FaceInfo & fi)
{
  assemble(fi, Assemble::RESIDUAL);
}

void
SWEFVFluxKernel::computeJacobian(const FaceInfo & fi)
{
  assemble(fi, Assemble::JACOBIAN);
}

void
SWEFVFluxKernel::computeResidualAndJacobian(const FaceInfo & fi)
{
  assemble(fi, Assemble::BOTH);
}

SWE::State<ADReal>
SWEFVFluxKernel::faceState(const Moose::FaceArg & face, const Moose::StateArg & time) const
{
  using std::max;
  return {max(_h(face, time), ADReal(0)),
          {_hu(face, time), _hv(face, time), _hw ? (*_hw)(face, time) : ADReal(0)},
          _b(face, time)};
}

SWE::State<ADReal>
SWEFVFluxKernel::elemState(const Moose::ElemArg & elem, const Moose::StateArg & time) const
{
  return {_h(elem, time),
          {_hu(elem, time), _hv(elem, time), _hw ? (*_hw)(elem, time) : ADReal(0)},
          _b(elem, time)};
}

bool
SWEFVFluxKernel::nearDry(const Elem & elem, const Moose::StateArg & time) const
{
  // A cell outside the blocks of the depth variable, such as land next to a block-restricted
  // ocean, counts as dry: the limited reconstruction would evaluate the variables there.
  const auto dry = [&](const Elem & e)
  {
    return !_var.hasBlocks(e.subdomain_id()) ||
           MetaPhysicL::raw_value(_h(makeElemArg(&e), time)) <= _dry_depth;
  };

  if (dry(elem))
    return true;
  for (const auto * const neighbor : elem.neighbor_ptr_range())
    if (neighbor && neighbor != libMesh::remote_elem)
    {
      // an inactive neighbor has no degrees of freedom; its children next to the cell do
      if (!neighbor->active())
      {
        std::vector<const Elem *> family;
        neighbor->active_family_tree_by_neighbor(family, &elem);
        for (const auto * const child : family)
          if (dry(*child))
            return true;
      }
      else if (dry(*neighbor))
        return true;
    }
  return false;
}

std::vector<const Elem *>
SWEFVFluxKernel::activeNeighbors(const Elem & elem) const
{
  std::vector<const Elem *> neighbors;
  std::vector<const Elem *> family;
  for (const auto * const neighbor : elem.neighbor_ptr_range())
  {
    if (!neighbor || neighbor == libMesh::remote_elem)
      continue;
    family.clear();
    if (neighbor->active())
      family.push_back(neighbor);
    else
      neighbor->active_family_tree_by_neighbor(family, &elem);
    for (const auto * const candidate : family)
      if (_var.hasBlocks(candidate->subdomain_id()))
        neighbors.push_back(candidate);
  }
  return neighbors;
}

bool
SWEFVFluxKernel::steepBed(const Elem & elem, const Moose::StateArg & time) const
{
  const auto cell = elemState(makeElemArg(&elem), time);
  for (const auto * const neighbor : activeNeighbors(elem))
  {
    const auto other = elemState(makeElemArg(neighbor), time);
    if (std::abs(MetaPhysicL::raw_value(other.b - cell.b)) >
        _max_relative_bed_step *
            std::min(MetaPhysicL::raw_value(other.h), MetaPhysicL::raw_value(cell.h)))
      return true;
  }
  return false;
}

bool
SWEFVFluxKernel::nearRefinementTransition(const Elem & elem) const
{
  for (const auto * const neighbor : activeNeighbors(elem))
    if (neighbor->level() != elem.level())
      return true;
  return false;
}

SWE::State<ADReal>
SWEFVFluxKernel::surfaceFaceState(const Elem & elem,
                                  const Point & face_point,
                                  const Moose::StateArg & time) const
{
  using std::max;

  // Free surface elevation and velocity of a cell. The velocity varies smoothly where the bed
  // drops between two cells, whereas the momentum changes in proportion to the depth, so a linear
  // profile of the momentum would assign a shallow cell face velocities many times those of the
  // flow.
  const auto values = [&](const SWE::State<ADReal> & s)
  {
    const auto u = SWE::velocity(s, _dry_depth);
    return std::array<ADReal, 4>{{s.h + s.b, u(0), u(1), u(2)}};
  };
  const auto & mesh = _subproblem.mesh();
  const auto cell_state = elemState(makeElemArg(&elem), time);
  const auto cell = values(cell_state);
  const auto centroid = mesh.elemInfo(elem.id()).centroid();

  // orthonormal basis of the plane of the cell
  const RealVectorValue e1 = (elem.point(1) - elem.point(0)).unit();
  const RealVectorValue e2 = SWE::surfaceNormal(elem).cross(e1);

  // Normal equations of the weighted least-squares fit of the gradient (g1, g2) in that basis
  // to the differences with the neighbors, whose centroids are projected onto the plane. The
  // inverse squared distance weights make the fit independent of the cell size.
  Real a11 = 0, a12 = 0, a22 = 0;
  std::array<ADReal, 4> r1, r2;
  r1.fill(0);
  r2.fill(0);
  const auto neighbors = activeNeighbors(elem);
  for (const auto * const neighbor : neighbors)
  {
    const RealVectorValue d = mesh.elemInfo(neighbor->id()).centroid() - centroid;
    const Real d1 = d * e1, d2 = d * e2;
    const Real w = 1 / (d1 * d1 + d2 * d2);
    a11 += w * d1 * d1;
    a12 += w * d1 * d2;
    a22 += w * d2 * d2;
    const auto other = values(elemState(makeElemArg(neighbor), time));
    for (const auto j : index_range(cell))
    {
      r1[j] += w * d1 * (other[j] - cell[j]);
      r2[j] += w * d2 * (other[j] - cell[j]);
    }
  }

  // With unit weights per direction a11 + a22 is the number of neighbors and the determinant
  // vanishes when they lie along one line through the cell. 1e-6 rejects directions within
  // about 0.06 degrees of each other, far from any usable cell shape.
  const Real det = a11 * a22 - a12 * a12;
  const bool fit = neighbors.size() >= 2 && det > 1e-6;

  const RealVectorValue delta = face_point - centroid;
  const Real delta1 = delta * e1, delta2 = delta * e2;
  std::array<ADReal, 4> face = cell;
  if (fit)
    for (const auto j : index_range(cell))
      face[j] +=
          ((a22 * r1[j] - a12 * r2[j]) * delta1 + (a11 * r2[j] - a12 * r1[j]) * delta2) / det;

  // The bed keeps its cell value, so the depth follows the free surface. A linear profile of the
  // depth would become negative in a shallow cell next to deep water.
  SWE::State<ADReal> state;
  state.b = cell_state.b;
  state.h = max(ADReal(face[0] - state.b), ADReal(0));
  state.q = {state.h * face[1], state.h * face[2], state.h * face[3]};
  return state;
}

void
SWEFVFluxKernel::assemble(const FaceInfo & fi, const Assemble what)
{
  if (skipForBoundary(fi))
    return;

  _face_info = &fi;
  _normal = fi.normal();
  _face_type = fi.faceType(std::make_pair(_var.number(), _var.sys().number()));
  if (_face_type != FaceInfo::VarFaceNeighbors::BOTH)
    mooseError("The shallow water variables must be defined on both sides of every face that has "
               "no boundary condition.");

  // face states reconstructed from the element and from the neighbor side
  const auto time = determineState();
  // The depth is clipped at the bed in dry cells, so near them the gradients of depth and bed
  // elevation no longer cancel for a flat free surface. The limited reconstruction of a face
  // draws on the neighbors of both adjacent cells, so if any of those is dry the face uses the
  // cell values, which keeps a wet-dry front well-balanced.
  //
  // On a surface mesh a face next to a bed step that is large compared to the depth also uses
  // the cell values. The flow is not smooth on the scale of the cells there and the linear
  // profiles overshoot. During an implicit solve the depths of the old time step decide, so
  // that no face changes between the two reconstructions from one Newton iteration to the next.
  //
  // The same holds for a face of a cell that has a face neighbor of a different refinement
  // level. The reconstruction loses accuracy at such a transition and has no dissipation for
  // rotational flow, so it spins up an eddy on the scale of the cells there. In the graded ocean
  // tide example with a base refinement of 5 the free surface of a single coarse cell at a
  // transition rose to 4.6 m within 8 days; with cell values at the transitions it does not.
  const auto bed_step_time =
      _subproblem.isTransient() && time.state == 0 ? Moose::oldState() : time;
  const bool cell_values =
      _limiter_type == Moose::FV::LimiterType::Upwind || nearDry(fi.elem(), time) ||
      nearDry(fi.neighbor(), time) ||
      (_hw && (steepBed(fi.elem(), bed_step_time) || steepBed(fi.neighbor(), bed_step_time) ||
               nearRefinementTransition(fi.elem()) || nearRefinementTransition(fi.neighbor())));
  const auto limiter = cell_values ? Moose::FV::LimiterType::Upwind : _limiter_type;
  const bool surface_reconstruction = _hw && limiter != Moose::FV::LimiterType::Upwind;
  auto left = surface_reconstruction ? surfaceFaceState(fi.elem(), fi.faceCentroid(), time)
                                     : faceState(makeFace(fi, limiter, true, false, &time), time);
  auto right = surface_reconstruction ? surfaceFaceState(fi.neighbor(), fi.faceCentroid(), time)
                                      : faceState(makeFace(fi, limiter, false, false, &time), time);
  const auto g = _g(makeCDFace(fi), time);

  const auto elem_state = elemState(elemArg(), time);
  const auto neighbor_state = elemState(neighborArg(), time);
  // The bound is not applied to the reconstruction on a surface mesh: it clips the linear
  // profile of a smooth flow wherever the two cells have nearly equal velocity components,
  // which is common for the Cartesian components of a flow on a curved surface.
  if (limiter != Moose::FV::LimiterType::Upwind && !surface_reconstruction)
  {
    SWE::boundVelocity(left, elem_state, neighbor_state, _dry_depth);
    SWE::boundVelocity(right, elem_state, neighbor_state, _dry_depth);
  }

  const auto [left_star, right_star] = SWE::hydrostaticReconstruction(left, right, _dry_depth);
  const auto frame = SWE::faceFrame(fi, _hw != nullptr);
  const auto flux = SWE::numericalFlux(
      left_star, right_star, g, frame.n_elem, frame.n_neighbor, frame.t, _flux_type, _dry_depth);

  const auto p_elem = SWE::bedSlopePressure(g, elem_state.h, elem_state.b, left, left_star.h);
  const auto p_neighbor =
      SWE::bedSlopePressure(g, neighbor_state.h, neighbor_state.b, right, right_star.h);

  // The normals point out of the element and into the neighbor. Each side receives the momentum
  // flux along its own normal.
  const Real area = fi.faceArea() * fi.faceCoord();
  const ADReal mass_residual = area * flux[0];
  const ADRealVectorValue elem_momentum_residual =
      area * ((flux[1] + p_elem) * frame.n_elem + flux[2] * frame.t);
  const ADRealVectorValue neighbor_momentum_residual =
      -area * ((flux[1] + p_neighbor) * frame.n_neighbor + flux[2] * frame.t);

  const auto add = [&](const Elem & elem, const ADReal & mass, const ADRealVectorValue & momentum)
  {
    for (const auto k : index_range(_vars))
    {
      const std::array<ADReal, 1> residual = {{k == 0 ? mass : momentum(k - 1)}};
      const std::array<dof_id_type, 1> dof = {
          {elem.dof_number(_sys.number(), _vars[k]->number(), 0)}};
      const auto scaling = _vars[k]->scalingFactor();
      switch (what)
      {
        case Assemble::RESIDUAL:
          addResiduals(_assembly, residual, dof, scaling);
          break;
        case Assemble::JACOBIAN:
          addJacobian(_assembly, residual, dof, scaling);
          break;
        case Assemble::BOTH:
          addResidualsAndJacobian(_assembly, residual, dof, scaling);
          break;
      }
    }
  };

  add(fi.elem(), mass_residual, elem_momentum_residual);
  add(fi.neighbor(), -mass_residual, neighbor_momentum_residual);
}

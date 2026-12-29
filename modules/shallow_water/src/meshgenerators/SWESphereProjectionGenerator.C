//* This file is part of the MOOSE framework
//* https://mooseframework.inl.gov
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SWESphereProjectionGenerator.h"

#include "libmesh/elem.h"
#include "libmesh/remote_elem.h"

#include <map>
#include <utility>

registerMooseObject("ShallowWaterApp", SWESphereProjectionGenerator);

InputParameters
SWESphereProjectionGenerator::validParams()
{
  InputParameters params = MeshGenerator::validParams();
  params.addClassDescription(
      "Moves the nodes of a surface mesh onto a sphere and places each hanging node on the edge "
      "of the coarser element it borders.");
  params.addRequiredParam<MeshGeneratorName>("input", "The mesh we want to modify");
  params.addRequiredRangeCheckedParam<Real>("radius", "radius > 0", "Radius of the sphere");
  params.addParam<Point>("center", Point(0, 0, 0), "Center of the sphere");
  return params;
}

SWESphereProjectionGenerator::SWESphereProjectionGenerator(const InputParameters & parameters)
  : MeshGenerator(parameters),
    _input(getMesh("input")),
    _radius(getParam<Real>("radius")),
    _center(getParam<Point>("center"))
{
}

std::unique_ptr<MeshBase>
SWESphereProjectionGenerator::generate()
{
  std::unique_ptr<MeshBase> mesh = std::move(_input);

  // each hanging node with the two end nodes of the edge of the coarser element it lies on
  std::map<const Node *, std::pair<const Node *, const Node *>> hanging;
  for (const auto & elem : mesh->active_element_ptr_range())
    for (const auto s : elem->side_index_range())
    {
      const auto * const neighbor = elem->neighbor_ptr(s);
      if (!neighbor || neighbor == libMesh::remote_elem || neighbor->level() >= elem->level())
        continue;

      // the coarser neighbor points back at the ancestor of the element on its own level
      const Elem * ancestor = elem;
      while (ancestor->level() > neighbor->level())
        ancestor = ancestor->parent();
      const auto edge = neighbor->nodes_on_side(neighbor->which_neighbor_am_i(ancestor));
      const auto * const begin = neighbor->node_ptr(edge[0]);
      const auto * const end = neighbor->node_ptr(edge[1]);

      for (const auto n : elem->nodes_on_side(s))
      {
        const auto * const node = elem->node_ptr(n);
        if (node != begin && node != end)
          hanging.emplace(node, std::make_pair(begin, end));
      }
    }

  for (auto & node : mesh->node_ptr_range())
    if (!hanging.count(node))
    {
      const Point r = *node - _center;
      *node = _center + r * (_radius / r.norm());
    }

  // The end nodes of the coarse edges are in their final positions now. The orthogonal
  // projection keeps the relative position of a node along the edge, which matters where the
  // elements on the fine side are more than one level finer.
  for (const auto & [node, ends] : hanging)
  {
    const Point & a = *ends.first;
    const Point edge = *ends.second - a;
    *mesh->node_ptr(node->id()) = a + edge * (((*node - a) * edge) / edge.norm_sq());
  }

  return mesh;
}

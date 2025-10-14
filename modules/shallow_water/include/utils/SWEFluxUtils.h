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

namespace SWE
{

/**
 * Shallow water state vector for one side of a face
 */
template <bool is_ad>
struct State
{
  GenericReal<is_ad> h;   // Water depth
  GenericReal<is_ad> hu;  // x-momentum (h*u)
  GenericReal<is_ad> hv;  // y-momentum (h*v)
  GenericReal<is_ad> b;   // Bathymetry
  GenericReal<is_ad> g;   // Gravity
};

/**
 * Hydrostatic reconstruction following Audusse et al. (2004)
 * "A fast and stable well-balanced scheme with hydrostatic reconstruction
 * for shallow water flows"
 *
 * Given left and right states, computes reconstructed depths h* such that:
 * - Lake at rest (eta = const) is preserved exactly
 * - Depth remains non-negative
 * - Momentum is rescaled consistently
 *
 * @param left Left cell state (h, hu, hv, b, g)
 * @param right Right cell state (h, hu, hv, b, g)
 * @param dry_depth Small threshold for dry state detection
 * @return Pair of reconstructed states (left*, right*)
 */
template <bool is_ad>
std::pair<State<is_ad>, State<is_ad>>
hydrostaticReconstruction(const State<is_ad> & left, const State<is_ad> & right, Real dry_depth)
{
  using T = GenericReal<is_ad>;

  // Water surface elevation
  const T etaL = left.h + left.b;
  const T etaR = right.h + right.b;

  // Maximum bed elevation at interface
  const T bstar = std::max(left.b, right.b);
  const T zero(0.0);

  // Reconstructed depths (non-negative)
  State<is_ad> Lstar = left;
  State<is_ad> Rstar = right;

  Lstar.h = std::max(zero, etaL - bstar);
  Rstar.h = std::max(zero, etaR - bstar);

  // Safe denominators for dry states
  const T eps(dry_depth);
  const T hL_safe = std::max(left.h, eps);
  const T hR_safe = std::max(right.h, eps);
  const T hLs_safe = std::max(Lstar.h, eps);
  const T hRs_safe = std::max(Rstar.h, eps);

  // Rescale momentum to maintain velocity direction
  const T scaleL = Lstar.h / hL_safe;
  const T scaleR = Rstar.h / hR_safe;

  Lstar.hu = left.hu * scaleL;
  Lstar.hv = left.hv * scaleL;
  Rstar.hu = right.hu * scaleR;
  Rstar.hv = right.hv * scaleR;

  // Bathymetry and gravity at interface (average or consistent value)
  Lstar.b = bstar;
  Rstar.b = bstar;
  Lstar.g = 0.5 * (left.g + right.g);
  Rstar.g = Lstar.g;

  return {Lstar, Rstar};
}

/**
 * Compute HLL numerical flux for shallow water equations
 *
 * Uses Rusanov/HLL wave speed estimates with reconstructed states from
 * hydrostatic reconstruction. The flux is computed for a single equation
 * component (0=h, 1=hu, 2=hv).
 *
 * Note: Well-balancing requires additional hydrostatic pressure correction
 * applied as a volumetric source term (see SWEFVHydrostaticCorrection).
 *
 * @param Lstar Left reconstructed state (after hydrostatic reconstruction)
 * @param Rstar Right reconstructed state (after hydrostatic reconstruction)
 * @param normal Face normal vector (pointing from left to right)
 * @param equation_index Which equation (0=mass, 1=x-momentum, 2=y-momentum)
 * @param dry_depth Small threshold for dry state detection
 * @return HLL numerical flux for the specified equation
 */
template <bool is_ad>
GenericReal<is_ad>
hllFlux(const State<is_ad> & Lstar,
        const State<is_ad> & Rstar,
        const GenericRealVectorValue<is_ad> & normal,
        unsigned int equation_index,
        Real dry_depth)
{
  using T = GenericReal<is_ad>;

  const T eps(dry_depth);
  const auto nx = normal(0);
  const auto ny = normal(1);

  // Safe depths for velocity computation
  const T hLs_safe = std::max(Lstar.h, eps);
  const T hRs_safe = std::max(Rstar.h, eps);

  // Normal velocity components
  const T unL = (Lstar.hu * nx + Lstar.hv * ny) / hLs_safe;
  const T unR = (Rstar.hu * nx + Rstar.hv * ny) / hRs_safe;

  // Wave speeds (gravity waves)
  const T g = Lstar.g; // Already averaged in reconstruction
  const T cL = std::sqrt(g * Lstar.h);
  const T cR = std::sqrt(g * Rstar.h);

  // HLL wave speed estimates (Einfeldt)
  const T sL = std::min(unL - cL, unR - cR);
  const T sR = std::max(unL + cL, unR + cR);

  // Physical flux components in normal direction
  auto physicalFlux = [&](const State<is_ad> & s, unsigned int k) -> T {
    const T hs = std::max(s.h, eps);
    const T u = s.hu / hs;
    const T v = s.hv / hs;

    if (k == 0) // Mass flux
      return s.hu * nx + s.hv * ny;
    else if (k == 1) // x-momentum flux
      return (s.hu * u + 0.5 * s.g * s.h * s.h) * nx + (s.hu * v) * ny;
    else // y-momentum flux (k == 2)
      return (s.hu * v) * nx + (s.hv * v + 0.5 * s.g * s.h * s.h) * ny;
  };

  const T FL = physicalFlux(Lstar, equation_index);
  const T FR = physicalFlux(Rstar, equation_index);

  // Conservative variables
  auto conservedVar = [&](const State<is_ad> & s, unsigned int k) -> T {
    if (k == 0)
      return s.h;
    else if (k == 1)
      return s.hu;
    else
      return s.hv;
  };

  const T UL = conservedVar(Lstar, equation_index);
  const T UR = conservedVar(Rstar, equation_index);

  // HLL flux formula with upwinding
  T Fnum;
  if (MetaPhysicL::raw_value(sL) >= 0.0)
    Fnum = FL;
  else if (MetaPhysicL::raw_value(sR) <= 0.0)
    Fnum = FR;
  else
    Fnum = (sR * FL - sL * FR + sL * sR * (UR - UL)) / (sR - sL);

  return Fnum;
}

/**
 * Compute hydrostatic correction term for well-balanced scheme
 *
 * This corrects the momentum residual to exactly balance the pressure gradient
 * at lake-at-rest (eta = const). Must be applied on all faces where hydrostatic
 * reconstruction is used.
 *
 * @param left Left cell state (before reconstruction)
 * @param right Right cell state (before reconstruction)
 * @param Lstar Left reconstructed state
 * @param Rstar Right reconstructed state
 * @param normal Face normal vector (pointing from left to right)
 * @param equation_index Which momentum equation (1=x-momentum, 2=y-momentum)
 * @return Correction term to add to momentum residual
 */
template <bool is_ad>
GenericReal<is_ad>
hydrostaticCorrection(const State<is_ad> & left,
                      const State<is_ad> & right,
                      const State<is_ad> & Lstar,
                      const State<is_ad> & Rstar,
                      const GenericRealVectorValue<is_ad> & normal,
                      unsigned int equation_index)
{
  using T = GenericReal<is_ad>;

  if (equation_index == 0)
    return T(0.0); // No correction for mass equation

  // Correction is based on difference between original and reconstructed pressure
  const T g = Lstar.g; // Already averaged
  const auto nx = normal(equation_index == 1 ? 0 : 1); // Select normal component

  // Left contribution: + 0.5 * g * (hL^2 - hLstar^2) * n_component
  // Right contribution: - 0.5 * g * (hR^2 - hRstar^2) * n_component
  const T corrL = 0.5 * g * (left.h * left.h - Lstar.h * Lstar.h) * nx;
  const T corrR = -0.5 * g * (right.h * right.h - Rstar.h * Rstar.h) * nx;

  return corrL + corrR;
}

} // namespace SWE

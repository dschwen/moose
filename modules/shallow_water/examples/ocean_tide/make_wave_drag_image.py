#!/usr/bin/env python3
# This file is part of the MOOSE framework
# https://mooseframework.inl.gov
#
# All rights reserved, see COPYRIGHT for full restrictions
# https://github.com/idaholab/moose/blob/master/COPYRIGHT
#
# Licensed under LGPL 2.1, please see LICENSE for details
# https://www.gnu.org/licenses/lgpl-2.1.html
"""
Converts the ETOPO1 global relief model to a 16 bit grayscale image of the internal wave drag
coefficient for SWEFVLinearDragSource.

The input and the pixel grid are those of make_bathymetry_image.py. Each pixel holds the
coefficient of Jayne and St. Laurent, Geophys. Res. Lett. 28 (2001),

  C = 1/2 kappa h_r^2 N_b,

in units of SCALE, with north at the top and 180 degrees west at the left. h_r^2 is the variance
of the elevation of the ocean points within the pixel about their mean and N_b the buoyancy
frequency at their mean depth H,

  N_b = N0 exp(-H / DECAY_DEPTH).

The coefficient is zero where H is less than CUTOFF_DEPTH.
"""

import argparse

import numpy as np
from PIL import Image
from scipy.io import netcdf_file

# Buoyancy frequency at the sea surface in 1/s and its e-folding depth in meters, a fit to
# climatology attributed to Zaron and Egbert, Ocean Modelling 14 (2006), that global tide models
# use in place of a hydrographic data set, e.g. Davies et al., Earth Syst. Dynam. 11 (2020),
# sec. 2.1
N0 = 5.24e-3
DECAY_DEPTH = 1300
# Depth in meters below which the drag acts. Internal wave drag is a process of the stratified
# deep ocean; in shallower water the tide is damped by bed friction. This is the default cutoff
# depth of the topographic wave drag in MPAS-Ocean (config_topographic_wave_drag_cutoff_depth).
CUTOFF_DEPTH = 500
# Drag coefficient in m/s of one gray level. Values over rough bathymetry are of the order of
# 1e-3 to 1e-2 m/s, which this resolves to 1 percent or better. The largest value that can be
# stored is 0.655 m/s, for which the flow in an ocean 4000 m deep decays with the time constant
# h / C of 1.7 hours. Such a cell is overdamped on the time scale of a tide, so clipping larger
# values changes little. The number of clipped pixels is reported.
SCALE = 1e-5

parser = argparse.ArgumentParser(
    description=__doc__, formatter_class=argparse.RawTextHelpFormatter
)
parser.add_argument("input", help="NetCDF-3 file with the ETOPO1 altitude")
parser.add_argument("output", help="PNG file to write")
parser.add_argument("--pixels-per-degree", type=int, default=4)
parser.add_argument(
    "--kappa",
    type=float,
    # 2 pi / 10 km, the customary wavenumber of this drag, e.g. the default of KAPPA_ITIDES in
    # MOM6 and the wavelength of 10 km in Pal et al., Geosci. Model Dev. 16 (2023), eq. 7
    default=2 * np.pi / 1e4,
    help="topographic wavenumber in 1/m, the tunable parameter of the drag"
    " (default: 2 pi / 10 km)",
)
args = parser.parse_args()

z = netcdf_file(args.input, "r", mmap=False).variables["altitude"][:].astype(float)
# number of grid intervals per pixel
n = (z.shape[0] - 1) // (180 * args.pixels_per_degree)
if (z.shape[0] - 1) % (180 * args.pixels_per_degree) or z.shape[1] - 1 != 2 * (
    z.shape[0] - 1
):
    raise SystemExit("The grid does not divide into the requested pixels.")


def cell_mean(a, axis):
    """Trapezoidal mean over consecutive groups of n intervals along an axis"""
    a = np.moveaxis(a, axis, 0)
    inner = a[:-1].reshape(-1, n, *a.shape[1:]).sum(axis=1)
    mean = (inner + 0.5 * (a[n::n] - a[:-1:n])) / n
    return np.moveaxis(mean, 0, axis)


def pixel_mean(a):
    """Mean over the pixels"""
    return cell_mean(cell_mean(a, 0), 1)


# The moments of the ocean points are means over all points of a pixel, with the land points set
# to zero, divided by the ocean fraction of the pixel.
ocean = z < 0
fraction = pixel_mean(ocean.astype(float))
wet = fraction > 0
depth = np.zeros_like(fraction)
variance = np.zeros_like(fraction)
depth[wet] = -pixel_mean(np.where(ocean, z, 0))[wet] / fraction[wet]
variance[wet] = (
    pixel_mean(np.where(ocean, z**2, 0))[wet] / fraction[wet] - depth[wet] ** 2
)
# rounding can make the variance of a flat bed slightly negative
variance = np.maximum(variance, 0)

c = 0.5 * args.kappa * variance * N0 * np.exp(-depth / DECAY_DEPTH)
c[depth < CUTOFF_DEPTH] = 0

levels = np.rint(c / SCALE)
# largest value of an unsigned 16 bit integer
max_level = 65535
active = levels > 0
clipped = levels > max_level
print(
    f"Drag coefficient in {active.sum()} of {c.size} pixels: "
    f"median {np.median(c[active]) if active.any() else 0:.3g} m/s, "
    f"maximum {c.max():.3g} m/s"
)
print(
    f"Clipped to {max_level * SCALE:.3g} m/s in {clipped.sum()} pixels "
    f"({clipped.sum() / max(active.sum(), 1):.2%} of the pixels with drag)"
)
pixels = np.minimum(levels, max_level).astype(np.uint16)
# the data starts at the south pole, the image at the top
Image.fromarray(pixels[::-1]).save(args.output, optimize=True)

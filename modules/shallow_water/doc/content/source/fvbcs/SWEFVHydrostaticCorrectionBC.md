!object document id=modules/shallow_water/SWEFVHydrostaticCorrectionBC

!description

Boundary hydrostatic pressure correction for the shallow-water momentum equations used with the
finite volume (FV) formulation. This BC contributes the one-sided Audusse-style hydrostatic
correction on boundary faces to preserve the lake-at-rest state in conjunction with the interior
elemental hydrostatic correction.

For reflective walls where the ghost bathymetry equals the interior bathymetry, the hydrostatic
reconstruction yields h* = h on the interior side and this boundary contribution vanishes, as
expected. The BC provides the proper hook for nontrivial boundary reconstructions (e.g., open
boundaries) in future extensions.

!parameters /FVBCs/SWEFVHydrostaticCorrectionBC


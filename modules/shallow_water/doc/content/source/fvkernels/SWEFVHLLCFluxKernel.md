!object document id=modules/shallow_water/SWEFVHLLCFluxKernel

!description

Finite volume face flux kernel for the shallow-water equations (SWE) using an HLLC
Riemann solver with hydrostatic reconstruction of the face states. Use together with
`SWEFVHydrostaticCorrection` (elemental) and, if appropriate, `SWEFVHydrostaticCorrectionBC`
to achieve a well-balanced scheme.

!parameters /FVKernels/SWEFVHLLCFluxKernel


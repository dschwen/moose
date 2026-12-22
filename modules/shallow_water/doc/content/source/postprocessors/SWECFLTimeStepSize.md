# SWECFLTimeStepSize

!syntax description /Postprocessors/SWECFLTimeStepSize

The time step is

\begin{equation}
\Delta t = C \min_{K} \frac{h_{\min,K}}{|\mathbf{u}_K| + \sqrt{g h_K}},
\end{equation}

where the minimum is taken over the wet cells $K$, $h_{\min,K}$ is the shortest distance between
two vertices of the cell, $\mathbf{u}_K = (hu, hv)_K / h_K$ the velocity, $h_K$ the water depth,
$g$ the gravitational acceleration and $C$ the Courant number
[!param](/Postprocessors/SWECFLTimeStepSize/cfl). Cells with $h \le$
[!param](/Postprocessors/SWECFLTimeStepSize/dry_depth) are skipped. If every cell is dry the
postprocessor returns the largest representable number, so the time step should then be bounded
by the time stepper.

The postprocessor is executed on `INITIAL` and `TIMESTEP_END` and is meant to set the time step
of an explicit time integration through [PostprocessorDT.md].

!syntax parameters /Postprocessors/SWECFLTimeStepSize

!syntax inputs /Postprocessors/SWECFLTimeStepSize

!syntax children /Postprocessors/SWECFLTimeStepSize

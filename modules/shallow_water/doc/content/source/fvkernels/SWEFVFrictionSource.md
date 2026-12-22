# SWEFVFrictionSource

!syntax description /FVKernels/SWEFVFrictionSource

The kernel adds Manning bed friction to a momentum equation of the finite volume discretization
of the shallow water equations. With the momentum $\mathbf{q} = (hu, hv)$, the source of the
momentum component $q_i$ is

\begin{equation}
S_i = -\frac{g n^2 |\mathbf{q}| q_i}{h^{7/3}},
\end{equation}

where $h$ is the water depth, $g$ the gravitational acceleration and $n$ the Manning roughness
coefficient. This is the friction slope $n^2 |\mathbf{u}| u_i / h^{4/3}$ multiplied by $g h$ and
written in the conserved variables.

The component is selected by the [!param](/FVKernels/SWEFVFrictionSource/variable), so the two
momentum equations each need their own kernel. On a surface mesh embedded in three dimensions the
momentum has the third component [!param](/FVKernels/SWEFVFrictionSource/hw). Cells with $h \le$
[!param](/FVKernels/SWEFVFrictionSource/dry_depth) contribute no friction.
[!param](/FVKernels/SWEFVFrictionSource/manning_coefficient) and
[!param](/FVKernels/SWEFVFrictionSource/gravity) are functors and may vary in space and time.

The source is stiff in shallow water because of the factor $h^{-7/3}$, which favors an implicit
time integration of this term.

!syntax parameters /FVKernels/SWEFVFrictionSource

!syntax inputs /FVKernels/SWEFVFrictionSource

!syntax children /FVKernels/SWEFVFrictionSource

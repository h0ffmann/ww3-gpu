# Context: an ocean model ported by a language model {#sec:context}

Koldunov et al. [@koldunov2026] report the port of a whole ocean model by a large language model.
The model is FESOM2, an ocean and sea-ice model, and the authors are at the Alfred Wegener
Institute. Claude Code, with Claude Opus 4.7, translated it from Fortran to C and then from C to
C++/Kokkos. The people set the strategy, reviewed the plans and the diffs, and found physics and
validation errors. The agent read, translated, built the test harnesses, debugged, profiled and
wrote the documentation.

The C stage is the centre of their method. The clean C code is the reference, and each Kokkos
kernel keeps its C original as a "twin". The acceptance rule changes at each step. The C model is
compared with the Fortran by statistics: over five years, the RMS difference of the mean is
0.006 °C in sea-surface temperature. Only the Kokkos Serial model is byte-identical, and only to
the C model. The authors write that bit-for-bit agreement between Fortran and C "across compilers and
arithmetic orderings is neither attainable nor necessary". On the GPU, they accept differences up to a recorded ceiling for each
field.

The successor of WW3 is also in progress. NCEP Office Note 525 [@on525] decided to build
the successor as a new model in a new repository (its Section 3.3). Its Section 3.4.4 selects a
"dual approach": C++ is the initial development language, and Rust is tested in parallel or
after the C++ development, as resources allow. The same section accepts Fortran "as a solver
language only". We distinguish this future model [@ww4] from the WW3 code timed here.

Ikuyajolu et al. [@ikuyajolu2023] ported WW3 v6.07 wave action source
terms to GPUs. We ask how much time a complete single-grid program saves
when selected routines run on the GPU and the Fortran driver remains on
the host. The second question is whether the output bytes agree with a
specific Fortran build.

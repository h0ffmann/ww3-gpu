# Preface {.unnumbered}

This project exists to support Ondas & Ventos [@ondasventos], an operational wave forecast
system at the Federal University of Santa Catarina (UFSC). LabECO at UFSC runs WW3 operationally
for ReNOMO, the Brazilian national network for ocean observation and monitoring [@renomo].
ReNOMO started in 2023 with the CNPq/MCTI/Finep call 062/2022. More than 100 researchers from 31
Brazilian institutions take part in it [@renomo].

Each additional wind member requires another wave simulation. We isolate
one member with uniform wind. The timer covers the single-grid forecast
program, `ww3_shel`. It excludes downloading winds, preparing the grid,
building the model, converting output and plotting. These runs do not
establish the cost or accuracy of the operational system.

# Hosted Python runtime distribution

Extend the Python runner with named options for WW3-GPU cases and an argument
vector for the full Bash interface. Package the CUDA runtime separately from
the binding. Export from the staged runtime of the CUDA image and check the
result on the target Linux host before use. This work changes distribution
and process invocation. It has no model profile row or arithmetic changes.

Verify forwarding with a stand-in runner, check the real runner's help, and
exercise the archive and dynamic library checks with Linux fixtures. Model
execution and target GPU compatibility remain open (⚠).

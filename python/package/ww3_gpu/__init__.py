"""Run WAVEWATCH III cases through the WW3-GPU runtime."""

from ._native import run, run_cli

__all__ = ["run", "run_cli"]

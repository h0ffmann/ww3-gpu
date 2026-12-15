// SPDX-License-Identifier: MIT
use std::path::{absolute, PathBuf};

use pyo3::exceptions::{PyFileNotFoundError, PyValueError};
use pyo3::prelude::*;
use pyo3::types::{PyDict, PyList};

/// Run a prebuilt WW3-GPU case and return subprocess.CompletedProcess.
#[pyfunction]
#[pyo3(signature = (
    runtime, *, prebuilt=None, case=None, case_dir=None, gpu=false, kokkos=None,
    wind=None, temp=None, repeat=1, timers=false, build_only=false, output_dir=None, check=true, capture_output=false
))]
#[allow(clippy::too_many_arguments)]
fn run(
    py: Python<'_>,
    runtime: PathBuf,
    prebuilt: Option<PathBuf>,
    case: Option<&str>,
    case_dir: Option<PathBuf>,
    gpu: bool,
    kokkos: Option<&str>,
    wind: Option<PathBuf>,
    temp: Option<PathBuf>,
    repeat: i64,
    timers: bool,
    build_only: bool,
    output_dir: Option<PathBuf>,
    check: bool,
    capture_output: bool,
) -> PyResult<Py<PyAny>> {
    if case.is_some() && case_dir.is_some() {
        return Err(PyValueError::new_err("choose either case or case_dir"));
    }
    if !matches!(case, None | Some("smoke" | "full" | "coast")) {
        return Err(PyValueError::new_err("case must be smoke, full, or coast"));
    }
    if case_dir.is_none() && (wind.is_some() || temp.is_some()) {
        return Err(PyValueError::new_err("wind and temp require case_dir"));
    }

    if !(1..=99).contains(&repeat) {
        return Err(PyValueError::new_err("repeat must be between 1 and 99"));
    }
    if timers && repeat != 1 {
        return Err(PyValueError::new_err(
            "timers and repeat cannot be combined",
        ));
    }

    let argv = PyList::new(py, ["--ww3-gpu"])?;
    if let Some(path) = case_dir {
        argv.append("--case")?;
        argv.append(path)?;
    } else {
        argv.append(case.unwrap_or("smoke"))?;
    }
    argv.append(if gpu { "--gpu" } else { "--cpu" })?;
    for (flag, value) in [
        ("--kokkos", kokkos.map(PathBuf::from)),
        ("--wind", wind),
        ("--temp", temp),
    ] {
        if let Some(value) = value {
            argv.append(flag)?;
            argv.append(value)?;
        }
    }

    if repeat != 1 {
        argv.append("--repeat")?;
        argv.append(repeat.to_string())?;
    }
    if timers {
        argv.append("--timers")?;
    }
    if build_only {
        argv.append("--build-only")?;
    }
    launch(
        runtime,
        &argv,
        prebuilt,
        false,
        output_dir,
        check,
        capture_output,
    )
}

/// Call the shell runner with an exact argument vector.
#[pyfunction]
#[pyo3(signature = (runtime, args, *, prebuilt=None, source=false, output_dir=None, check=true, capture_output=false))]
fn run_cli(
    runtime: PathBuf,
    args: &Bound<'_, PyAny>,
    prebuilt: Option<PathBuf>,
    source: bool,
    output_dir: Option<PathBuf>,
    check: bool,
    capture_output: bool,
) -> PyResult<Py<PyAny>> {
    if args.is_instance_of::<pyo3::types::PyString>()
        || args.is_instance_of::<pyo3::types::PyBytes>()
    {
        return Err(pyo3::exceptions::PyTypeError::new_err(
            "args must be a sequence of argument tokens",
        ));
    }
    launch(
        runtime,
        &PyList::new(args.py(), args.extract::<Vec<PathBuf>>()?)?,
        prebuilt,
        source,
        output_dir,
        check,
        capture_output,
    )
}

fn launch(
    runtime: PathBuf,
    args: &Bound<'_, PyList>,
    prebuilt: Option<PathBuf>,
    source: bool,
    output_dir: Option<PathBuf>,
    check: bool,
    capture_output: bool,
) -> PyResult<Py<PyAny>> {
    if source && prebuilt.is_some() {
        return Err(PyValueError::new_err(
            "source and prebuilt cannot be combined",
        ));
    }
    let py = args.py();
    let runtime = absolute(runtime)?;
    let runner = runtime.join("scripts/ww3-gpu.sh");
    if !runner.is_file() {
        return Err(PyFileNotFoundError::new_err(format!(
            "WW3-GPU runner missing at {}",
            runner.display()
        )));
    }

    let argv = PyList::new(py, ["bash"])?;
    argv.append(runner)?;
    for arg in args {
        argv.append(arg)?;
    }

    let env = py.import("os")?.getattr("environ")?.call_method0("copy")?;
    if source {
        env.call_method1("pop", ("WW3GPU_PREBUILT", py.None()))?;
    } else {
        let prefix = absolute(prebuilt.unwrap_or_else(|| runtime.join("prebuilt")))?;
        if !prefix.is_dir() {
            return Err(PyFileNotFoundError::new_err(format!(
                "WW3-GPU prebuilt directory missing at {}",
                prefix.display()
            )));
        }
        env.set_item("WW3GPU_PREBUILT", &prefix)?;
        let lib = prefix.join("lib");
        if cfg!(target_os = "linux") && lib.is_dir() {
            if lib
                .as_os_str()
                .as_encoded_bytes()
                .iter()
                .any(|b| matches!(b, b':' | b';'))
            {
                return Err(PyValueError::new_err(
                    "runtime library path contains ':' or ';'",
                ));
            }
            let inherited = std::env::var_os("LD_LIBRARY_PATH").unwrap_or_default();
            let mut search = lib.into_os_string();
            if !inherited.is_empty() {
                search.push(":");
                search.push(inherited);
            }
            env.set_item("LD_LIBRARY_PATH", search)?;
        }
    }
    if let Some(path) = output_dir {
        env.set_item("WW3GPU_RUNS", absolute(path)?)?;
    }
    let options = PyDict::new(py);
    options.set_item("env", env)?;
    options.set_item("check", check)?;
    options.set_item("capture_output", capture_output)?;
    Ok(py
        .import("subprocess")?
        .call_method("run", (argv,), Some(&options))?
        .unbind())
}

#[pymodule]
fn _native(module: &Bound<'_, PyModule>) -> PyResult<()> {
    module.add_function(wrap_pyfunction!(run, module)?)?;
    module.add_function(wrap_pyfunction!(run_cli, module)?)
}

# Static check of PDLIB implicit solver callback signatures across the Fortran and C++ boundary

Date: 2026-12-04. Author: agent. Issue: #296 (MPI-21, queue #286).

## Question

Do the five host callbacks passed from Fortran (`model/src/w3kokkos_pdlibmd.F90` at `WW3@30cd0999`)
into C++ (`ww_pdlib_jgs_solve` in `kokkos/src/fortran_iface/pdlib_c.hpp` and `pdlib_shim.cpp` at
`f783275`) match across the `ISO_C_BINDING` / `extern "C"` boundary in symbol name, return type,
argument kinds, passing convention, and nullability guards?

## What was done

Inspected the baseline `f783275` with submodule pin `WW3@30cd0999` (`git rev-parse --short HEAD`
and `git -C WW3 rev-parse --short=8 HEAD` (v)). Read:

- `kokkos/src/fortran_iface/pdlib_c.hpp:33-37, :78-81` (callback typedefs and `ww_pdlib_jgs_solve`
  declaration),
- `kokkos/src/fortran_iface/pdlib_shim.cpp:134-137, :254-266, :578, :616, :727-767` (`Ctx` fields,
  `Hooks` adapters, `fBgs` flag setup, and `ww_pdlib_jgs_solve` definition and null checks),
- `kokkos/src/ww_kokkos/pdlib_jgs_block.hpp:773-781, :797-825` (hook call sites and branch guards),
- `model/src/w3kokkos_pdlibmd.F90:74-94, :117-128, :233-291, :635-657` at `WW3@30cd0999`
  (`ABSTRACT INTERFACE`, `WW_PDLIB_JGS_SOLVE` binding, `BIND(C)` hook implementations, and call
  site),
- `model/src/w3profsmd_pdlib.F90:5714, :5794, :6088-6091, :6110-6117, :6192` at `WW3@30cd0999`
  (original Fortran solver statements).

Checked the worktree for prebuilt library or object files (`find . -maxdepth 4 \( -name
'libww_kokkos*.a' -o -name 'libww_kokkos*.so' -o -name 'pdlib_shim.cpp.o' \)`): none exist, so
`nm` symbol inspection was skipped ⚠. Ran `bash scripts/vale.sh` on this report and
`docs/log/README.md`. Left all Fortran source, C++ code, algorithm, and reduction order unchanged.

## Result

All five callbacks of `ww_pdlib_jgs_solve` match across the Fortran and C++ boundary (v, static
inspection of `f783275` and `WW3@30cd0999`). The entry-point binding itself also matches:
`INTEGER(C_INT) FUNCTION WW_PDLIB_JGS_SOLVE (...) BIND(C, NAME='ww_pdlib_jgs_solve')`
(`model/src/w3kokkos_pdlibmd.F90:117-128`) pairs with `extern "C" int ww_pdlib_jgs_solve(...)`
(`kokkos/src/fortran_iface/pdlib_c.hpp:78-81`, `kokkos/src/fortran_iface/pdlib_shim.cpp:727-731`),
with `INTEGER(C_INT), VALUE :: IGRID` (`:121`) matching `int igrid` and seven `REAL(C_FLOAT),
VALUE` scalars (`:122`) matching seven `float` parameters (`dtg`, `facx`, `facy`, `vgx`, `vgy`,
`rd10`, `rd20`). Each `PROCEDURE(...)` dummy in the `BIND(C)` interface (`:123-127`) passes a C
function pointer matching the corresponding C typedef.

### Callback contract table

| Callback (role) | Fortran interface and `BIND(C)` subroutine (`WW3@30cd0999`) | C++ signature (`f783275`) | Return type | Argument kinds | Convention | Nullable and consumer guard |
|---|---|---|---|---|---|---|
| `exchange_va_zero` (halo exchange of `VA`) | `ABSTRACT INTERFACE` `SUBROUTINE HK_VOID () BIND(C)` (`model/src/w3kokkos_pdlibmd.F90:75-76`); dummy `PROCEDURE(HK_VOID) :: EXCHANGE_VA_ZERO` (`:123`); actual `HK_EXCHANGE_VA_ZERO () BIND(C)` (`:233-238`) calling `PDLIB_exchange2DREAL_zero(VA)` (`:237`) | `typedef void (*WwPdlibVoidFn)(void)` (`kokkos/src/fortran_iface/pdlib_c.hpp:33`); param at `pdlib_c.hpp:78`, `pdlib_shim.cpp:727`; invoked in `Hooks::exchange_va_zero` (`pdlib_shim.cpp:254`) | `void` / `SUBROUTINE` | none | none | Never null: `ww_pdlib_jgs_solve` rejects `exchange_va_zero == nullptr` with `WW_KOKKOS_ERR_BAD_SHAPE` (`pdlib_shim.cpp:734-736`). Called unconditionally at `pdlib_jgs_block.hpp:797, :802` and under `p.block_gauss_seidel` at `:808`. |
| `exchange_u_jac` (halo exchange of `U_JAC`) | `ABSTRACT INTERFACE` `SUBROUTINE HK_VOID () BIND(C)` (`model/src/w3kokkos_pdlibmd.F90:75-76`); dummy `PROCEDURE(HK_VOID) :: EXCHANGE_U_JAC` (`:124`); actual `HK_EXCHANGE_U_JAC () BIND(C)` (`:241-246`) calling `PDLIB_exchange2Dreal(U_JAC)` (`:245`) | `typedef void (*WwPdlibVoidFn)(void)` (`kokkos/src/fortran_iface/pdlib_c.hpp:33`); param at `pdlib_c.hpp:78`, `pdlib_shim.cpp:728`; invoked in `Hooks::exchange_u_jac` (`pdlib_shim.cpp:255`) | `void` / `SUBROUTINE` | none | none | Nullable only when `flag(c->flags, fBgs)` is true (`B_JGS_BLOCK_GAUSS_SEIDEL`): `ww_pdlib_jgs_solve` checks `(!flag(c->flags, fBgs) && exchange_u_jac == nullptr)` (`pdlib_shim.cpp:735-736`). Consumer calls `hooks.exchange_u_jac()` only in the `else` branch of `if (p.block_gauss_seidel)` (`pdlib_jgs_block.hpp:807-812`), where `p.block_gauss_seidel` comes from the same `fBgs` bit (`pdlib_shim.cpp:578, :616`). Fortran caller always passes non-null `HK_EXCHANGE_U_JAC` (`model/src/w3kokkos_pdlibmd.F90:653-654`). |
| `allreduce_int` (`MPI_SUM` of `is_converged`) | `ABSTRACT INTERFACE` `SUBROUTINE HK_I1 ( V ) BIND(C)` (`model/src/w3kokkos_pdlibmd.F90:77-80`); dummy `PROCEDURE(HK_I1) :: ALLREDUCE_INT` (`:125`); actual `HK_ALLREDUCE_INT ( V ) BIND(C)` (`:250-259`) running `MPI_ALLREDUCE` with `MPI_INT`, `MPI_SUM` (`:257`) | `typedef void (*WwPdlibIntFn)(int*)` (`kokkos/src/fortran_iface/pdlib_c.hpp:34`); param at `pdlib_c.hpp:79`, `pdlib_shim.cpp:728`; invoked in `Hooks::allreduce_sum_int` (`pdlib_shim.cpp:256-259`) via `c.allreduce_int(&v)` | `void` / `SUBROUTINE` | `INTEGER(C_INT)` <-> `int*` (1 element, `V(1)`) | By reference (in-out via assumed-size `V(*)` at `:79, :254`) | Never null: `ww_pdlib_jgs_solve` rejects `allreduce_int == nullptr` with `WW_KOKKOS_ERR_BAD_SHAPE` (`pdlib_shim.cpp:734-736`), even when `p.terminate_difference` is false. Consumer calls it only under `if (p.terminate_difference && nbiter % 10 == 0)` (`pdlib_jgs_block.hpp:814-815`). |
| `allreduce_norm` (`MPI_SUM` of `Sum_L2`) | `ABSTRACT INTERFACE` `SUBROUTINE HK_R8 ( V ) BIND(C)` (`model/src/w3kokkos_pdlibmd.F90:85-88`); dummy `PROCEDURE(HK_R8) :: ALLREDUCE_NORM` (`:126`); actual `HK_ALLREDUCE_NORM ( V ) BIND(C)` (`:264-276`) running `MPI_ALLREDUCE` with `rtype`, `MPI_SUM` (`:274`) | `typedef void (*WwPdlibR8Fn)(double*)` (`kokkos/src/fortran_iface/pdlib_c.hpp:36`); param at `pdlib_c.hpp:79`, `pdlib_shim.cpp:729`; invoked in `Hooks::allreduce_norm` (`pdlib_shim.cpp:260-263`) via `c.allreduce_norm(&v)` | `void` / `SUBROUTINE` | `REAL(C_DOUBLE)` <-> `double*` (1 element, `V(1)`) | By reference (in-out via assumed-size `V(*)` at `:87, :269`) | Never null: `ww_pdlib_jgs_solve` rejects `allreduce_norm == nullptr` with `WW_KOKKOS_ERR_BAD_SHAPE` (`pdlib_shim.cpp:734-736`), even when `p.terminate_norm` is false. Consumer calls it only under `if (p.terminate_norm)` (`pdlib_jgs_block.hpp:821-823`). |
| `report` (rank-0 iteration line) | `ABSTRACT INTERFACE` `SUBROUTINE HK_REP ( NB, IC, PC ) BIND(C)` (`model/src/w3kokkos_pdlibmd.F90:89-93`); dummy `PROCEDURE(HK_REP) :: REPORT` (`:127`); actual `HK_REPORT ( NB, IC, PC ) BIND(C)` (`:280-291`) calling `MPI_COMM_RANK` and writing on rank 0 (`:288-290`) | `typedef void (*WwPdlibReportFn)(int, int, double)` (`kokkos/src/fortran_iface/pdlib_c.hpp:37`); param at `pdlib_c.hpp:80`, `pdlib_shim.cpp:729`; invoked in `Hooks::report_iterations` (`pdlib_shim.cpp:264-266`) | `void` / `SUBROUTINE` | `INTEGER(C_INT)` <-> `int` (`NB`, `IC`); `REAL(C_DOUBLE)` <-> `double` (`PC`) | By value (`VALUE` at `:91-92, :285-286`) | Never null: `ww_pdlib_jgs_solve` rejects `report == nullptr` with `WW_KOKKOS_ERR_BAD_SHAPE` (`pdlib_shim.cpp:735-736`). Consumer calls it only under `if (p.terminate_difference && nbiter % 10 == 0)` (`pdlib_jgs_block.hpp:814, :818`). |

### Notes from the inspection

- **No ABI mismatch found (v)**: no repair patch is needed for the callback signatures or nullability
  guards.
- **Line-number comments**: comments in `kokkos/src/fortran_iface/pdlib_c.hpp:68-74` and
  `model/src/w3kokkos_pdlibmd.F90:15-19, :192, :240, :249, :261, :278` cite `w3profsmd_pdlib.F90`
  lines `:5712, :5792, :6086, :6088, :6108-6109, :6115, :6190`; at `WW3@30cd0999` those statements
  are two lines later (`:5714, :5794, :6088, :6090, :6110-6111, :6117, :6192`) (v). This is a
  comment-only offset and does not affect the ABI.
- **Scalar `REAL` assumption**: `W3KOKKOS_PDLIB_JGS` (`model/src/w3kokkos_pdlibmd.F90:642, :644,
  :655`) passes default `REAL` actuals to `REAL(C_FLOAT), VALUE` dummies (`:122`), which matches
  `float` under WW3's default 32-bit `REAL` build (v); a build with `-fdefault-real-8` would not
  match `C_FLOAT`.
- **Not verified at link or runtime ⚠**: no built `libww_kokkos` library was present in this
  worktree for `nm`, and compiling or linking the `#ifdef W3_PDLIB` branch of
  `model/src/w3kokkos_pdlibmd.F90` plus running the PDLIB regtests remain pending for the build
  ticket and the owner's validation phase.

## What it changes

Nothing in the code: the implicit PDLIB solver callback contract is verified statically at
`f783275` / `WW3@30cd0999` and recorded for #296. Link-time symbol verification with `nm` and
runtime execution under a `W3_PDLIB` + `W3_MPI` switch stay pending ⚠.

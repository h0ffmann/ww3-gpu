// kokkos/src/fortran_iface/pdlib_c.hpp
// The C ABI of the pdlib wiring unit (unit M6 of
// docs/plans/2026-11-01-002-mpi-kokkos-plan.md): the implicit block solver
// PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK of the unstructured-grid propagation, on this rank's
// YOW mesh, behind WW_KOKKOS_PDLIB. pdlib_shim.cpp implements it (its argument table is
// above ww_pdlib_jgs_setup); model/src/w3kokkos_pdlibmd.F90 on the fork branch
// ww3-gpu/m6-pdlib binds it (PATCH.md section 39). The rules of ww_kokkos_c.hpp hold:
// Fortran order, caller-owned arrays, float is WW3's REAL, INTEGER*2 is short, INTEGER*1
// is signed char, nothing throws. Every MPI call the solver makes stays Fortran: it runs
// in the callbacks of ww_pdlib_jgs_solve, in the Fortran's order, on the Fortran's own
// arrays; the kernels wrap the same storage (host), so no VA copy exists anywhere.
//
// SPDX-License-Identifier: MIT
#pragma once

#include "fortran_iface/ww_kokkos_c.hpp"

extern "C" {

/// Lengths of the packets of ww_pdlib_jgs_setup (the table in pdlib_shim.cpp): ipar the
/// mesh and grid sizes and the solver settings, rpar the REAL scalars (refpars3, DMIN,
/// DTH, FACHFA, CTMAX), dpar the REAL(8) thresholds (B_JGS_PMIN, _DIFF_THR, _NORM_THR).
/// The shim refuses other lengths.
enum { WW_PDLIB_JGS_NIPAR = 20, WW_PDLIB_JGS_NRPAR = 5, WW_PDLIB_JGS_NDPAR = 3 };

/// Lengths of the packets of ww_pdlib_explicit_setup (unit M6b, the table in
/// pdlib_shim.cpp): ipar the mesh and grid sizes, the cell-list extent and the scheme/path
/// flags, rpar the REAL scalars (refpars3). The shim refuses other lengths.
enum { WW_PDLIB_EXPL_NIPAR = 14, WW_PDLIB_EXPL_NRPAR = 1 };

/// The solver's host callbacks, Fortran bind(C) subroutines (w3kokkos_pdlibmd.F90). Each
/// runs the statement the Fortran solver runs at the same point.
typedef void (*WwPdlibVoidFn)(void);
typedef void (*WwPdlibIntFn)(int*);
typedef void (*WwPdlibR4Fn)(float*);
typedef void (*WwPdlibR8Fn)(double*);
typedef void (*WwPdlibReportFn)(int, int, double);

/// Bind grid igrid's PDLIB mesh and solver state. Every pointer is the address of the
/// Fortran array element named in the table in pdlib_shim.cpp; the arrays are caller-owned
/// and must stay allocated and unmoved until the process ends (the YOW pools and the
/// W3ADATMD/W3WDATMD/W3ODATMD/W3GDATMD allocatables and pointers are). Returns a
/// WwKokkosStatus: BAD_SHAPE for a packet length, a size contradiction or a cell
/// adjacency that does not list INE; UNSUPPORTED for a case this unit leaves to the
/// Fortran (B_JGS_TERMINATE_NORM with FSFREQSHIFT and FreqShiftMethod /= 1, FLSOU with
/// B_JGS_LIMITER, an allocated array the branch needs that is missing).
int ww_pdlib_jgs_setup(
    int igrid, const int* ipar, int nipar, const float* rpar, int nrpar, const double* dpar,
    int ndpar, const int* ine, const float* ien, const float* si, const int* ccon,
    const int* iplg, const int* ipgl_npa, const short* iobp_loc, const signed char* iobpd_loc,
    const signed char* iobdp_loc, const signed char* iobpa_loc, const int* mapsf,
    const float* clats, const float* ecos, const float* esin, const int* mapfs,
    const int* ia_p, const int* ja, const int* i_diag, const int* jx_to_jsea,
    const int* isp_prev_dir, const int* isp_next_dir, const float* sig, const float* dsip,
    const float* cg, const float* wn, float* va, float* vaold, float* aspar_jac, float* b_jac,
    float* u_jac, float* cad_the, float* cas_sig, float* cwnb_sig_m2, const float* tria03,
    const int* posi, const int* ie_cell, const int* pos_cell, const float* cx, const float* cy,
    const int* mapwn, const float* ec2, const float* esc, const float* es2,
    const float* cthg0s, const float* dw, const float* dddx, const float* dddy,
    const float* dcxdx, const float* dcxdy, const float* dcydx, const float* dcydy,
    const int* isbpi, const float* bbpi0, const float* bbpin, int flbpi, int nbi);

/// PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK for one propagation step on grid igrid, bound by
/// ww_pdlib_jgs_setup. dtg, facx, facy, vgx, vgy are the solver's dummies
/// (w3profsmd_pdlib.F90:5463); rd10, rd20 are DSEC21(TBPI0, TIME) and DSEC21(TBPI0, TBPIN)
/// as APPLY_BOUNDARY_CONDITION computes them (:5251-5253), 0 and 1 when not FLBPI. The
/// hooks run in the order of the Fortran's statements:
///   exchange_va_zero   CALL PDLIB_exchange2DREAL_zero(VA)  (:5712, :5792, :6086)
///   exchange_u_jac     CALL PDLIB_exchange2DREAL(U_JAC)    (:6088, Jacobi branch only)
///   allreduce_int      CALL MPI_ALLREDUCE(is_converged, itmp, 1, MPI_INT, MPI_SUM,
///                        MPI_COMM_WCMP, ierr) and the read-back of itmp  (:6108-6109)
///   allreduce_norm     CALL MPI_ALLREDUCE(Sum_L2, Sum_L2_GL, 1, rtype, MPI_SUM,
///                        MPI_COMM_WCMP, ierr)                            (:6190)
///   report             IF (myrank == 0) the iteration line of :6115
/// Returns a WwKokkosStatus; on success the Fortran's VA holds what the Fortran solver
/// would have left. A nonzero status stops the model (the wrapper calls EXTCDE), so the
/// UNSUPPORTED cases are decided once at setup, not per step.
int ww_pdlib_jgs_solve(int igrid, WwPdlibVoidFn exchange_va_zero, WwPdlibVoidFn exchange_u_jac,
                       WwPdlibIntFn allreduce_int, WwPdlibR8Fn allreduce_norm,
                       WwPdlibReportFn report, float dtg, float facx, float facy, float vgx,
                       float vgy, float rd10, float rd20);

/// Bind grid igrid's PDLIB mesh for the explicit paths (unit M6b, the assembly
/// pdlib_w3xypug of w3profsmd_pdlib.F90:626-866 and the solver pdlib_explicit_block of
/// :6408-6685). The pointer table is in pdlib_shim.cpp; the arrays are caller-owned and live
/// to the process end, except kk_ac / kk_u (the module buffers of w3kokkos_pdlibmd.F90 that
/// PDLIB_exchange1DREAL / PDLIB_exchange2DREAL exchange) and the optional kelem1 .. iterx,
/// the PDLIB_W3PROFSMD module arrays of :119-123, null on the per-component path (they are
/// allocated by BLOCK_SOLVER_EXPLICIT_INIT, FSTOTALEXP only, w3initmd.F90:944-946).
/// Returns a WwKokkosStatus: BAD_SHAPE for a packet length, a size contradiction or a
/// missing required array; UNSUPPORTED for the refused branches (FSFCT, whose translation
/// bounds the WII loop differently, awaiting the owner; FSNIMP, the Fortran's STOP; a block
/// path whose module arrays are missing).
int ww_pdlib_explicit_setup(int igrid, const int* ipar, int nipar, const float* rpar, int nrpar,
                            const int* ine, const float* ien, const float* si, const int* ccon,
                            const int* iplg, const int* ipgl_npa, const int* ie_cell,
                            const int* pos_cell, const short* iobp_loc,
                            const signed char* iobpd_loc, const signed char* iobdp_loc,
                            const signed char* iobpa_loc, const int* mapsf, const float* clats,
                            const float* ecos, const float* esin, const int* mapfs,
                            const float* sig, const float* cg, float* va, const float* cx,
                            const float* cy, const float* dw, const int* isbpi,
                            const float* bbpi0, const float* bbpin, float* kk_ac, float* kk_u,
                            int* iter, float* cflxymax, double* kelem1,
                            double* kelem2, double* kelem3, double* flall1,
                            double* flall2, double* flall3, double* nm,
                            double* dtsi, int* iter_x, int flbpi, int nbi);

/// PDLIB_W3XYPUG(ISP, FACX, FACY, DTG, VGX, VGY, LCALC) for one spectral component on grid
/// igrid (the caller loops ISPEC in W3WAVE, as the Fortran does). The hooks run in the
/// Fortran's order:
///   boundary_times  RD1, RD2 = DSEC21(TBPI0, TIME), DSEC21(TBPI0, TBPIN) (:807-809), only
///                   when FLBPI (the shim keeps 1.0 / 0.0 otherwise, :811-812)
///   allreduce_min   FIN(1)=DTMAX; MPI_ALLREDUCE(..., rtype, MPI_MIN, MPI_COMM_WCMP)
///                   (:1062-1064 FSN, :1385-1386 PSI)
///   exchange_ac     CALL PDLIB_exchange1DREAL(AC) (:1188 FSN, :1488 PSI) on kk_ac
/// A nonzero status stops the model (the wrapper calls EXTCDE).
int ww_pdlib_xypug(int igrid, int isp, WwPdlibR4Fn boundary_times, WwPdlibR4Fn allreduce_min,
                   WwPdlibVoidFn exchange_ac, float facx, float facy, float dtg, int lcalc);

/// PDLIB_EXPLICIT_BLOCK(IMOD, FACX, FACY, RD10, RD20, DTG, VGX, VGY, LCALC) on grid igrid;
/// RD10/RD20 are the dummies PDLIB_W3XYPUG_BLOCK_EXPLICIT computes (:2873-2879). The hooks
/// run in the Fortran's order, per IK:
///   allreduce_min   FIN(1)=DTMAXOUT; MPI_ALLREDUCE(..., MPI_MIN, ...) -> DTMAXGL (:6598-6600,
///                   LCALC only)
///   exchange_u      CALL PDLIB_exchange2DREAL(U) (:6626, :6670) on kk_u
/// A nonzero status stops the model. With LCALC false the Fortran reads stale heap bytes
/// (CGSIG, DTMAXGL) that no C++ reproduces; the kernel keeps its own last LCALC values
/// (port_report/PDLIB_EXPLICIT_BLOCK_KOKKOS.md).
int ww_pdlib_expl_block(int igrid, WwPdlibR4Fn allreduce_min, WwPdlibVoidFn exchange_u,
                        float facx, float facy, float rd10, float rd20, float dtg, int lcalc);

}  // extern "C"

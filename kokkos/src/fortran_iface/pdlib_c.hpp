// kokkos/src/fortran_iface/pdlib_c.hpp
// The C ABI of the pdlib wiring unit (unit M6 of
// docs/plans/2026-11-01-002-mpi-kokkos-plan.md): the implicit block solver
// PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK of the unstructured-grid propagation, on this rank's
// YOW mesh, behind WW_KOKKOS_PDLIB. pdlib_shim.cpp implements it (its argument table is
// above ww_pdlib_jgs_setup); model/src/w3kokkos_pdlibmd.F90 on the fork branch
// ww3-gpu/m6-pdlib binds it (PATCH.md section 38). The rules of ww_kokkos_c.hpp hold:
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

/// The solver's host callbacks, Fortran bind(C) subroutines (w3kokkos_pdlibmd.F90). Each
/// runs the statement the Fortran solver runs at the same point.
typedef void (*WwPdlibVoidFn)(void);
typedef void (*WwPdlibIntFn)(int*);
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

}  // extern "C"

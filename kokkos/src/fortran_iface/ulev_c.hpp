// kokkos/src/fortran_iface/ulev_c.hpp
// The C ABI of the ulev wiring unit: W3ULEV on the resident VA (PATCH.md section 46).
// ulev_shim.cpp implements it; WW3/model/src/w3kokkos_ulevmd.F90 mirrors it in
// ISO_C_BINDING interface blocks.
//
// SPDX-License-Identifier: MIT
#pragma once

extern "C" {

enum WwUlevIpar {
  WW_ULEV_NK = 0,
  WW_ULEV_NTH = 1,
  WW_ULEV_NSPEC = 2,
  WW_ULEV_NX = 3,
  WW_ULEV_NY = 4,
  WW_ULEV_NSEA = 5,
  WW_ULEV_MSEA = 6,
  WW_ULEV_NSEALM = 7,
  WW_ULEV_NSEATM = 8,
  WW_ULEV_IAPROC = 9,
  WW_ULEV_NAPROC = 10,
  WW_ULEV_GTYPE = 11,
  WW_ULEV_N1MAX = 12,
  WW_ULEV_NAR1D = 13,
  WW_ULEV_NIPAR = 14
};

enum WwUlevRpar {
  WW_ULEV_DMIN = 0,
  WW_ULEV_FACHFA = 1,
  WW_ULEV_DSIE = 2,
  WW_ULEV_NRPAR = 3
};

/// W3ULEV(VA, VA) on the resident spectrum of grid `igrid` (PATCH.md section 46).
///
/// VA(NSPEC, 0:NSEALM) is accessed through ww::resident::device_va and marked
/// device-written on exit, so no whole-spectrum host copy occurs when VA is
/// already resident. The smaller field arrays (MAPSTA, MAPST2, WLV, DW, WN, CG,
/// UST) are synced back to the host pointers so subsequent host/MPI readers see
/// the updated depth, wavenumbers, group velocities, and dry/wet masks.
///
/// Sets `*nk_err = 1` and returns WW_KOKKOS_OK without modifying arrays if NK < 2
/// (matching W3ULEV:2239-2242 so Fortran prints its message and calls EXTCDE).
int ww_ulev_va(int igrid, const int* ipar, int nipar, const float* rpar, int nrpar,
               int* tlev, const int* tln, float* va, int nspec, int nsealm,
               const int* mapsf, int* mapsta, int* mapst2, const float* zb,
               const float* wlev, float* wlv, float* dw, float* wn, float* cg,
               float* ust, const float* sig, const float* dsip, const int* mapwn,
               const float* ewn1, const float* ecg1, int* nk_err);

}  // extern "C"

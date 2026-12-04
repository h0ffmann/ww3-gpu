// kokkos/src/fortran_iface/resident_c.hpp
// The C ABI of the resident spectrum (WFIP-0005 units 1 and 2, the partial read of the pnt
// unit, PATCH.md section 16, the zeroed columns of the updv unit, section 17, and the partial
// write of ww3_multi's exchanges, section 26): declarations only.
// resident_shim.cpp implements the ww_va_* calls, srce_shim.cpp ww_srce_batch_va;
// model/src/w3kokkos_residentmd.F90 and w3kokkosmd.F90 on the fork
// (h0ffmann/WW3 ww3-gpu/kokkos-pnt) mirror them. The rules of ww_kokkos_c.hpp hold:
// Fortran order, caller-owned arrays, float is WW3's REAL, nothing throws.
//
// One context per grid `igrid` (W3GDATMD's IGRID): VA(NSPEC,0:NSEALM) of that grid,
// bound on the grid's first call to the address and shape it passes, and a device copy
// d_va. The state says which copy holds the newer bits: HOST (the start, and after every
// ww_va_host_write), DEVICE (after a kernel wrote d_va), BOTH. A host statement of W3WAVE
// that reads VA calls ww_va_host_read before it, one that writes VA ww_va_host_write;
// a kernel shim syncs d_va before its launch. With no kernel on d_va the state never
// leaves HOST and the host calls copy nothing (PATCH.md section 11).
//
// Diagnostics, read once, which ignore WW_KOKKOS_ALL as every *_COUNT flag does:
//   WW_KOKKOS_VA_RESIDENT=1  every host call first pushes a HOST array to the device, then
//                            copies d_va back over it, so a host write W3WAVE makes without
//                            its ww_va_host_write is overwritten and shows in the output;
//   WW_KOKKOS_VA_CHECK=1     every sync call first checks what the state claims, comparing bits
//                            only: unless HOST, the host VA still holds the bits of the last
//                            sync (a host write with no ww_va_host_write before it stops the
//                            model at the next call), and with BOTH so does d_va (a kernel that
//                            wrote d_va without marking it does too); it adds no copy, so it does
//                            not hide a missing mark the way WW_KOKKOS_VA_RESIDENT=1 does;
//   WW_KOKKOS_VA_POISON=1    after every kernel write of d_va the stale host VA is filled with a
//                            quiet NaN, so a host read that lacks its sync (or a column the
//                            partial read misses) puts NaN into the output; a correct run writes
//                            the same bits, since every host reader syncs first;
//   WW_KOKKOS_VA_COUNT=1     the traffic line and counters at exit (stderr).
// The last two, and the byte comparison of every model file in scripts/ww3-gpu.sh, came out of
// the mutation audit of docs/log/2026-10-17-mutation-audit.md.
// Under WW_KOKKOS_VA_RESIDENT=1 the partial read stays partial (a HOST array is pushed first, as
// every host call does), so a column W3IOPE, W3IOBC or W3IOTR reads and the list misses keeps stale bits there.
//
// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

// W3KOKKOSMD's BIND(C) packet. The reserved word makes all bytes explicit
// for the resident input shadow. Direction masks are a separate NTH x NPTS array.
struct ww_srce_ref1_point {
  double si;
  float reflc[4], clats, hpfac, hqfac, trnx, trny, berg;
  int refld[6], iobp, reserved;
};
static_assert(sizeof(ww_srce_ref1_point) == 80);

extern "C" {

/// Before a host read of VA: DEVICE -> one device-to-host copy, state BOTH; else no copy.
/// va is VA(1,0) of grid igrid, nspec = SIZE(VA,1), nsealm = UBOUND(VA,2). Returns a
/// WwKokkosStatus: BAD_SHAPE when va, nspec or nsealm differ from the grid's first call.
int ww_va_host_read(int igrid, float* va, int nspec, int nsealm);

/// Before a host write of VA: ww_va_host_read, then state HOST.
int ww_va_host_write(int igrid, float* va, int nspec, int nsealm);

/// Before W3IOPE (point output), W3IOBC ('WRITE', boundary output) or section 4 of W3IOTR
/// (track output) reads VA on the host, with WW_KOKKOS_IOPE=1 (the pnt unit, PATCH.md sections
/// 17 and 23): when the device holds the newer bits (state DEVICE), copy back only the
/// columns cols[0..ncol) of VA, W3WAVE's JSEA in 0..nsealm (duplicates allowed), gathered on the
/// device; otherwise (HOST, BOTH) nothing. The state is NOT changed: every other column of the
/// host VA stays stale, so the next ww_va_host_read still copies the whole array. A column
/// outside 0..nsealm is BAD_SHAPE. va, nspec, nsealm as for ww_va_host_read.
int ww_va_host_read_cols(int igrid, float* va, int nspec, int nsealm, int ncol, const int* cols);

/// After host statements that wrote the columns cols[0..ncol) of VA and no other (ww3_multi's
/// WMIOHG and WMIOEG between W3WAVE calls, PATCH.md section 26; a column they also read needs
/// ww_va_host_read_cols first): with state DEVICE or BOTH those host columns are copied into
/// d_va, packed into one buffer (only their bytes cross); with HOST nothing. The state is NOT
/// changed. Duplicates allowed; a column outside 0..nsealm is BAD_SHAPE. Under
/// WW_KOKKOS_VA_CHECK=1 the listed columns are taken as written and every other column must
/// still hold the bits of the last sync. Under WW_KOKKOS_VA_RESIDENT=1 d_va is then copied back
/// whole, so a column written and not listed shows in the output.
int ww_va_host_wrote_cols(int igrid, float* va, int nspec, int nsealm, int ncol, const int* cols);

/// Before a host statement whose only writes of VA set whole columns to 0, which
/// ww_va_device_zero_cols then repeats on d_va (W3UICE under WW_KOKKOS_UPDV=1, the updv unit,
/// PATCH.md section 17): no copy and no change of state. Under WW_KOKKOS_VA_RESIDENT=1 it is a
/// ww_va_host_read, so the host array holds d_va's bits and the state is BOTH.
int ww_va_host_update(int igrid, float* va, int nspec, int nsealm);

/// After that statement: d_va(:, cols[i]) = 0.0f for every listed column (0-based JSEA,
/// 0..nsealm) when d_va holds the newer or equal bits (state DEVICE or BOTH), so both copies keep
/// their relation; with state HOST nothing (the host write was the real one). State unchanged.
/// Under WW_KOKKOS_VA_RESIDENT=1 it then copies d_va back into a scratch array and returns
/// WW_KOKKOS_ERR_KERNEL when any column differs from the host VA, which ww_va_host_update had
/// made equal: a column the host zeroed and the list missed stops the model.
int ww_va_device_zero_cols(int igrid, float* va, int nspec, int nsealm, int ncol,
                           const int* cols);

/// Inside a kernel shim, before its launch reads d_va of a bound grid: HOST -> one
/// host-to-device copy, state BOTH; write = 1 then sets DEVICE (the launch follows).
int ww_va_device(int igrid, int write);

/// The traffic line and counters, to stderr. Printed at exit under WW_KOKKOS_VA_COUNT=1.
void ww_va_report(void);

/// ww_srce_batch() on the resident spectrum: the spectra of the npts active points are the
/// columns jsea[0..npts) (W3WAVE's JSEA, 1..NSEAL) of VA(NSPEC,0:NSEALM), read and written
/// in d_va (ww::resident::device_va syncs it first; state DEVICE after the launch), so VA
/// is not packed and does not cross for the source terms. va, nspec, nsealm as for
/// ww_va_host_read; every other argument as ww_srce_batch's, without spec. Status in
/// ww_srce_last_error().
void ww_srce_batch_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                      float* va, int nspec, int nsealm, int npts, const int* jsea,
                      const float* wn1, const float* cg1, const float* pin, float* psc,
                      float* whitecap, float* taubbl, float* tauice, int* shave);

// REF1 variant of the resident batch; one point packet and one direction column
// per packed JSEA. The legacy batch entry point retains its argument list.
void ww_srce_batch_ref1_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                      float* va, int nspec, int nsealm, int npts, const int* jsea,
                      const float* wn1, const float* cg1, const float* pin, float* psc,
                      float* whitecap, float* taubbl, float* tauice, int* shave,
                           const ww_srce_ref1_point* ref1, const std::int8_t* iobpd);

// Enable TR1 in the source integrator after checking the Fortran spectral layout.
int ww_srce_tr1_init(int igrid);

// IC4 grid settings and point coefficients for the resident W3SRCE batch.
int ww_srce_ic4_init(int igrid, int method, const float* ki, const float* fc,
                      const float* cn, float fmin, float kibk, float sig0, float sig_nkp1);
void ww_srce_batch_ice_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                      float* va, int nspec, int nsealm, int npts, const int* jsea,
                      const float* wn1, const float* cg1, const float* pin, float* psc,
                      float* whitecap, float* taubbl, float* tauice, int* shave,
                           const ww_srce_ref1_point* ref1, const std::int8_t* iobpd,
                          const float* ic4, int ice_flags);

// ABI 0.26: BT4, IC1, and IS1 grid setup and extended resident W3SRCE batch.
// fwtable has 301 floats (FWTABLE(0:300)); sbtcx has 10 floats (SBTCX(1:10)).
int ww_srce_bt4_init(int igrid, const float* sbtcx, float delab, const float* fwtable);
int ww_srce_ic1_init(int igrid);
int ww_srce_is1_init(int igrid, float is1c1, float is1c2);

// Extended resident batch: adds optional BT4 (bt4_in = 2*npts [d50, psic], bedform = 3*npts INOUT)
// and IC1 (ic1_in = npts [icep1], ic1_inflag = INFLAGS2(-7) as 0/1) buffers. Pass nullptr when off.
void ww_srce_batch_ext_va(int igrid, int it, int inflags24, int flogrd57, int flogrd58, float dtg,
                          float* va, int nspec, int nsealm, int npts, const int* jsea,
                          const float* wn1, const float* cg1, const float* pin, float* psc,
                          float* whitecap, float* taubbl, float* tauice, int* shave,
                          const ww_srce_ref1_point* ref1, const std::int8_t* iobpd,
                          const float* ic4, int ice_flags,
                          const float* bt4_in, float* bedform,
                          const float* ic1_in, int ic1_inflag);

}  // extern "C"

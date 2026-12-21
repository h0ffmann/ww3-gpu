! SPDX-License-Identifier: LGPL-3.0-or-later
! GNU Fortran W3IOGO read shim for the dedicated single-grid HS postprocessor.
! cd057c92 ww3_ounf.F90:321,648 omits IMOD. The hidden string length is last.
! MetOcean 7b9081da w3iogomd.F90:2902,3015 writes 25 flags per group.
subroutine metocean_read_hs(mode, unit, status, grid, length) bind(C, name="__wrap___w3iogomd_MOD_w3iogo")
  use iso_c_binding, only: c_char, c_int, c_size_t
  use w3gdatmd, only: w3setg, gname, filext, nsea, nx, ny, mapsta, mapst2
  use w3wdatmd, only: w3setw, time, dinit, w3dimw
  use w3adatmd, only: w3seta, hs, ainit, w3dima
  use w3odatmd, only: w3seto, ndse, ndst, nogrp, ngrpp, flogrd, undef, noswll, fnmpre, fnmgrd, ipass1, write1
  implicit none
  character(kind=c_char), intent(in) :: mode(*)
  integer(c_int), intent(in) :: unit
  integer(c_int), optional, intent(in) :: grid
  integer(c_int), intent(inout) :: status
  integer(c_size_t), value :: length
  integer, parameter :: slots = 25
  character(30) :: id, name
  character(10) :: version
  character(:), allocatable :: prefix
  integer :: groups, fields, sea, x, y, swell, ix, iy, ios
  integer, allocatable :: mask(:,:)
  logical :: flags(nogrp, slots)

  if (present(grid)) then
    if (grid /= 1) error stop 'Expected one grid'
  end if
  if (length /= 4) error stop 'Expected a grid read'
  if (any(mode(1:4) /= ['R','E','A','D'])) error stop 'Expected a grid read'
  call w3seto(1, ndse, ndst)
  call w3setg(1, ndse, ndst)
  call w3seta(1, ndse, ndst)
  call w3setw(1, ndse, ndst)
  if (ipass1 == 0) then
    prefix = trim(fnmpre)
    if (len_trim(fnmgrd) > 0) prefix = trim(fnmgrd)
    open(unit, file=prefix//'out_grd.'//trim(filext), form='unformatted', &
         status='old', action='read', convert='big_endian')
    read(unit) id, version, name, groups, fields, sea, x, y, undef, swell
    if (id /= 'WAVEWATCH III GRID OUTPUT FILE' .or. version /= '2019-10-04') error stop 'Unknown grid format'
    if (name /= gname .or. groups /= nogrp .or. fields /= slots .or. sea /= nsea .or. &
        x /= nx .or. y /= ny .or. swell /= noswll) error stop 'Incompatible MetOcean grid definition'
    write1 = .false.
  end if
  read(unit, iostat=ios) time, flags
  if (is_iostat_end(ios) .and. ipass1 > 0) then
    status = -1
    return
  end if
  if (ios /= 0) error stop 'Missing or incomplete time and flags'
  if (.not. flags(2,1) .or. count(flags) /= 1) error stop 'Expected HS alone'
  flogrd = flags(:,1:ngrpp)
  allocate(mask(ny,nx))
  read(unit) ((mask(iy,ix), ix=1,nx), iy=1,ny)
  mapsta = mod(mask + 2, 8) - 2
  mapst2 = (mask - mapsta) / 8
  if (.not. dinit) call w3dimw(1, ndse, ndst, .true.)
  if (.not. ainit) call w3dima(1, ndse, ndst, .true.)
  read(unit) hs(1:nsea)
  ipass1 = ipass1 + 1
  status = 0
end subroutine

! SPDX-License-Identifier: LGPL-3.0-or-later
! Output-only shim for the single-grid SHRD HS benchmark. GNU Fortran passes
! the length of INXOUT after IMOD (cd057c92 w3wavemd.F90:2962).
! MetOcean 7b9081da w3odatmd.F90:324 and w3iogomd.F90:2902,3015.
! The model supplies all data. Only the output flag array has extra slots.
subroutine metocean_hs(mode, unit, status, grid, length) bind(C, name="__wrap___w3iogomd_MOD_w3iogo")
  use iso_c_binding, only: c_char, c_int, c_size_t
  use w3gdatmd, only: gname, filext, nsea, nx, ny, mapsta, mapst2
  use w3wdatmd, only: time
  use w3adatmd, only: hs
  use w3odatmd, only: nogrp, ngrpp, flogrd, undef, noswll, ofiles, fnmpre, fnmgrd, ipass1, write1
  implicit none
  character(kind=c_char), intent(in) :: mode(*)
  integer(c_int), intent(in) :: unit, grid
  integer(c_int), intent(inout) :: status
  integer(c_size_t), value :: length
  integer, parameter :: slots = 25
  logical :: flags(nogrp, slots)
  character(:), allocatable :: prefix
  integer :: ix, iy

  if (length /= 5 .or. grid /= 1 .or. ofiles(1) /= 0) error stop 'Expected single-grid HS output'
  if (any(mode(1:5) /= ['W','R','I','T','E'])) error stop 'Expected a grid write'
  if (nogrp /= 10 .or. ngrpp /= 20 .or. .not. flogrd(2,1) .or. count(flogrd) /= 1) &
       error stop 'MetOcean output requires HS alone'
  if (ipass1 == 0) then
    prefix = trim(fnmpre)
    if (len_trim(fnmgrd) > 0) prefix = trim(fnmgrd)
    open(unit, file=prefix//'out_grd.'//trim(filext), form='unformatted', &
         status='new', action='write', convert='big_endian')
    write(unit) 'WAVEWATCH III GRID OUTPUT FILE', '2019-10-04', gname, nogrp, slots, nsea, nx, ny, undef, noswll
    write1 = .true.
  end if
  flags = .false.
  flags(:,1:ngrpp) = flogrd
  write(unit) time, flags
  write(unit) ((mapsta(iy,ix) + 8*mapst2(iy,ix), ix=1,nx), iy=1,ny)
  write(unit) hs(1:nsea)
  ipass1 = ipass1 + 1
  status = 0
end subroutine

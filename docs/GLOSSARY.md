# Glossary and remissive index

Every abbreviation, switch, routine, file and tool name used in this repository, with its
expansion, a one-sentence description and where it appears. Each expansion is tagged `(v)`
when it was checked against the named source (a WW3 source header, `switches.json`, the WW3
manual, or a file in this repo) and `⚠` when it is inferred or general knowledge; a `⚠` row is
a claim to verify, not a fact. The [index](#remissive-index) at the end lists every term
alphabetically with the section it lives in.

**WW3 naming patterns.** A file `w3xxxxmd.F90` is a Fortran *module* (`W3XXXXMD`) and the
routines inside it drop the `md`: `w3snl1md.F90` holds `W3SNL1` and `INSNL1`; `wm*` files are
the multi-grid (`ww3_multi`) counterparts and `ww3_*.F90` are programs. Source-term switches
come in numbered families that select one module each: `ST{n}` input/dissipation, `NL{n}`
nonlinear, `BT{n}` bottom friction, `DB{n}` depth breaking, `TR{n}` triads, `BS{n}` bottom
scattering, `IC{n}`/`IS{n}` ice, `LN{n}` linear input, `FLX{n}` stress, `REF{n}` reflection,
`PR{n}` propagation with `UQ`/`UNO` as the scheme; `0` always means "off". A *switch* is a
compile-time CPP key: the CMake build reads a whitespace-separated switch file, turns each
known key into `-DW3_<KEY>` and adds that key's `build_files` to the library
(`WW3/model/src/cmake/check_switches.cmake` `(v)`), so changing a switch means a full rebuild.
The manual chapter behind most switch rows is `WW3/manual/impl/switch.tex`.

## Models, projects and institutions

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| WW3 | WAVEWATCH III® `(v)` [README.md](../README.md) | NOAA/NCEP's third-generation spectral wind-wave model, the subject of this repo; `\ws` = "WAVEWATCH III" in `WW3/manual/defs.tex`. | everywhere; [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| WW4 | WAVEWATCH IV™ `(v)` [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md) | NOAA's ground-up C++ (with Rust) rewrite of WW3, pre-alpha in 2026, whose L1–L4 test structure this repo copied until ADR-0010 removed the port's own tests. | [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md), [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| SWAN | Simulating WAves Nearshore `(v)` [course/15-swan.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/15-swan.md) | TU Delft's implicit, unconditionally stable nearshore spectral model, the "other half" of the coastal toolkit. | [course/15-swan.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/15-swan.md) |
| SWASH | ⚠ not expanded in the repo; TU Delft's non-hydrostatic, phase-resolving sibling of SWAN | Phase-resolving model for runup and overtopping, where neither WW3 nor SWAN applies. | [course/15-swan.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/15-swan.md) |
| WAM | ⚠ likely "WAve Model" (the WAMDI Group, 1988) | The original third-generation model that WW3 and ECWAM descend from; `ST1`/`ST3` are its Cycle 3 / Cycle 4 physics (`WW3/model/src/w3src1md.F90`, `w3src3md.F90` headers `(v)`). | [docs/AWESOME-WW3_202609.md](AWESOME-WW3_202609.md) |
| ECWAM | ⚠ ECMWF's WAM | WAM's operational descendant at ECMWF, source of ERA5's wave fields. | [docs/AWESOME-WW3_202609.md](AWESOME-WW3_202609.md) |
| WAM6-GPU | WAM6-GPU v1.0, Yuan et al. (2024), *GMD* 17 `(v)` [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) | A whole-model GPU refactor of WAM that keeps fields device-resident and reports an order-of-magnitude gain; the counter-example to directive offloading. | [pubs/proposal/pt/05-justification.md](../pubs/proposal/pt/05-justification.md) |
| FESOM2 | Finite-volumE Sea ice–Ocean Model `(v)` (the title of Danilov et al. 2017, GMD 10:765, doi:10.5194/gmd-10-765-2017, as Koldunov et al. 2026 cite it, read 2026-10-16); that the 2 is a version number ⚠ | AWI's unstructured-mesh ocean–sea-ice model, which Koldunov et al. (2026) took from Fortran to C to C++/Kokkos with an LLM assistant; its two-stage route is compared with this repository's direct one in the note. | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |
| Omega | ⚠ E3SM's C++/Kokkos ocean model, the MPAS-Ocean successor | DOE project said to be rebuilding WW3's source terms in C++/Kokkos; the H100 plan's first action is to contact them. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| NOAA | National Oceanic and Atmospheric Administration `(v)` `WW3/regtests/bin/matrix.comp` header | US agency that distributes WW3 and owns the WAVEWATCH trademarks. | [README.md](../README.md) |
| NWS | National Weather Service `(v)` `WW3/regtests/bin/matrix.comp` header | NOAA's weather service, the trademark holder and primary funder of WW4. | [README.md](../README.md) |
| NCEP | National Centers for Environmental Prediction `(v)` `WW3/manual/start.tex` | The NOAA centre where WW3 was written and runs operationally. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| EMC | Environmental Modeling Center `(v)` `WW3/manual/start.tex` | NCEP's modelling centre; the GitHub organisation `NOAA-EMC` hosts WW3, WW4 and WW3-tools. | [README.md](../README.md) |
| NCO (NCEP) | NCEP Central Operations `(v)` `WW3/manual/impl/switch.tex` | The operations centre whose file-naming conventions the `NCO` switch enables; not the netCDF Operators of the same acronym. | [WW3 switches](#ww3-switches) |
| ON 525 / ON 528 | NCEP Office Note 525 (Phase I report, Tolman 2025) and 528 (Phase II report, 2026) `(v)` [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md) | The WW4 planning documents: language choice, governance, and the commitment to sunset WW3 once WW4 matures. | [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md), [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| UFS | ⚠ Unified Forecast System, NOAA's coupled forecasting system | The coupled system in which WW3 is the wave component via a NUOPC cap; regtests `ww3_ufs1.*` are its configurations. | [examples/README.md](../examples/README.md) |
| NUOPC / ESMF | National Unified Operational Prediction Capability / Earth System Modeling Framework `(v)` `WW3/manual/app/nuopc.tex` | The coupling layer and framework used by UFS; WW3's output type 7 ("coupling fields") serves them. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| OASIS | Ocean Atmosphere Sea Ice Soil `(v)` `WW3/manual/app/oasis.tex` | The CERFACS/CNRS coupler selected by the `OASIS` switch (`w3oacpmd.F90`); OASIS-MCT is its usual version. | [docs/AWESOME-WW3_202609.md](AWESOME-WW3_202609.md) |
| LabECO | Laboratório de Engenharia e Ciências Oceânicas `(v)` [pubs/proposal/pt/03-theme.md](../pubs/proposal/pt/03-theme.md) | The UFSC laboratory that runs WW3 operationally for ReNOMO and whose configuration the proposal optimises. | [pubs/proposal/pt/](../pubs/proposal/pt/) |
| UFSC | Universidade Federal de Santa Catarina `(v)` [pubs/proposal/pt/03-theme.md](../pubs/proposal/pt/03-theme.md) | Home of LabECO and of the co-advisor. | [pubs/proposal/meta.pt.yaml](../pubs/proposal/meta.pt.yaml) |
| MetOcean Solutions / MOS | MetOcean Solutions, the forecasting company whose WW3 builds `metocean/WW3` holds; "MOS" as its commits and tags write it (`7.14.mos-92e2cf6`, "embeding custom MOS changes") `(v)` `metocean/WW3` `README.md` on branch `mos-custom`, read 2026-10-29 | Not a fork on GitHub (no parent): tag `7.14` is NOAA-EMC/WW3 develop `3eb8161` (2023-06-08), branch `mos-custom` adds ten commits that change ST4's arithmetic (USTAR floors, `ISNAN` guards) and add `ww3_prnc_sea` and `ww3_swanbnd`. | [docs/log/2026-10-29-metocean-ww3-714-mos.md](log/2026-10-29-metocean-ww3-714-mos.md), [docker/Dockerfile.ondaseventos](../docker/Dockerfile.ondaseventos) |
| ondaseventos | LabECO's operational WW3 forecast system and the first consumer of ww3-gpu (marola is the second), repository `labeco/ondaseventos-forecast` on `codigos.ufsc.br` `(v)` the URL the owner gave on 2026-10-29; the repository is private and was not read ⚠ | Its WW3 version and switch file are not confirmed here; `docker/Dockerfile.ondaseventos` builds `metocean/WW3` `7.14.mos-92e2cf6` as the owner chose on 2026-10-29. | [docker/Dockerfile.ondaseventos](../docker/Dockerfile.ondaseventos), [docs/log/2026-10-29-metocean-ww3-714-mos.md](log/2026-10-29-metocean-ww3-714-mos.md), [docs/IFS_FORCING_202611.md](IFS_FORCING_202611.md) |
| UFRJ | Universidade Federal do Rio de Janeiro `(v)` [pubs/proposal/meta.pt.yaml](../pubs/proposal/meta.pt.yaml) | The university whose Escola Politécnica receives the graduation-project proposal. | [README.md](../README.md) |
| UFBA | Universidade Federal da Bahia ⚠ general knowledge | The university of the LOSUFBA group. | [docs/ADRs.md#adr-0008](ADRs.md#adr-0008) |
| LOSUFBA | ⚠ not expanded; the collaborating group at UFBA, named as the owner wrote it | The group whose Claude Team organization ADR-0008 plans the move to. | [docs/ADRs.md#adr-0008](ADRs.md#adr-0008) |
| DEL | Departamento de Engenharia Eletrônica e de Computação `(v)` [pubs/proposal/meta.pt.yaml](../pubs/proposal/meta.pt.yaml) | The UFRJ/Poli department whose proposal template and fixed section names `pubs/proposal/` follows. | [README.md](../README.md), [pubs/proposal/template.tex](../pubs/proposal/template.tex) |
| GTA | Grupo de Teleinformática e Automação `(v)` <https://www.gta.ufrj.br/~cruz/>, read 2026-10-16 | The DEL/UFRJ networking group of Prof. Pedro Cruz, to whom the easy pt-BR report is addressed. | [pubs/relatorio-gta/relatorio.easy.pt-BR.md](../pubs/relatorio-gta/relatorio.easy.pt-BR.md) |
| PTC | Português Técnico Controlado `(v)` <https://github.com/kayquer/portugues-tecnico-controlado> `SKILL.md`, version 1.1.0, commit `cfdffad`, read 2026-10-20 | A third-party skill (Kayque Rotondo, MIT) that rewrites pt-BR technical text so that each sentence has one reading, after the principle of ASD-STE100; the GTA report's third version is written with it, at level `descritivo`. Its mechanical rules are the Vale style `.vale/styles/PTC/` (`SKILL.md` v1.2.0, commit `8938f58`, read 2026-11-11), which `just vale --ptc` reports and never gates. | [pubs/relatorio-gta/relatorio.easy.pt-BR.md](../pubs/relatorio-gta/relatorio.easy.pt-BR.md) |
| ReNOMO | Rede Nacional de Observação e Monitoramento Oceânico `(v)` [pubs/proposal/pt/03-theme.md](../pubs/proposal/pt/03-theme.md) | The national ocean-observation network whose forecast cycle LabECO's WW3 feeds. | [pubs/proposal/pt/01-title.md](../pubs/proposal/pt/01-title.md) |
| CNPq / MCTI / Finep | ⚠ Conselho Nacional de Desenvolvimento Científico e Tecnológico / Ministério da Ciência, Tecnologia e Inovação / Financiadora de Estudos e Projetos; only the call number "062/2022" is `(v)` in [pubs/proposal/pt/03-theme.md](../pubs/proposal/pt/03-theme.md) | The funding call behind ReNOMO. | [pubs/proposal/pt/03-theme.md](../pubs/proposal/pt/03-theme.md) |
| ECMWF | European Centre for Medium-Range Weather Forecasts `(v)` <https://www.ecmwf.int/en/forecasts/datasets/open-data>, read 2026-11-11 | Producer of ERA5, of the IFS and of the `ST3` (WAM4+/Bidlot) lineage. | [docs/IFS_FORCING_202611.md](IFS_FORCING_202611.md) |
| chaceon | `h0ffmann/chaceon`, WAVEWATCH III rewritten in Rust with MetOcean's WW3 at `92e2cf66` as its reference `(v)` `chaceon/README.md` at `89a11e4`, read 2026-11-11 | The `chaceon/` submodule and the runtime `--chaceon` (`--cceon`) of `just run`: its `ww3_grid`, `ww3_strt`, `ww3_prnc` and `ww3_shel` run a case with no Fortran, and the script compares their files with `--ww3` built with chaceon's switch. No run on a real GPU at that pin, so `--chaceon --gpu` exits 5. | [docs/RUN_COMMAND_202611.md](RUN_COMMAND_202611.md), [VERSIONS.md](../VERSIONS.md), [docs/archify/ww3-gpu-runtimes.json](archify/ww3-gpu-runtimes.json) |
| Copernicus Marine Service / CMEMS | the marine service of the European Union's Copernicus programme, "CMEMS" from its former name Copernicus Marine Environment Monitoring Service ⚠; its product `GLOBAL_ANALYSISFORECAST_PHY_001_024` holds the dataset `cmems_mod_glo_phy-thetao_anfc_0.083deg_PT6H-i` `(v)` `copernicusmarine describe`, toolbox 2.5.1, 2026-11-11 | Where `scripts/cmems_get.sh` (`just temp`, `--temp cmems`) reads the sea surface temperature, through the Copernicus Marine Toolbox (`copernicusmarine subset`), which needs a free account. | [docs/RUN_COMMAND_202611.md](RUN_COMMAND_202611.md) |
| `thetao` | sea water potential temperature, in °C, the CF name `sea_water_potential_temperature` `(v)` the same `copernicusmarine describe` | The variable `just temp` takes at the shallowest level (0 to 1 m) as the sea surface temperature. WW3 does not read it: the air-sea temperature difference enters ST4 only under `STAB3`. | [docs/RUN_COMMAND_202611.md](RUN_COMMAND_202611.md) |
| IFS | Integrated Forecasting System, ECMWF's global forecast model `(v)` <https://www.ecmwf.int/en/forecasts/documentation-and-support/changes-ecmwf-model>, read 2026-11-11 | The atmospheric model whose 10 m winds `just ifs-get` fetches as forcing; ondaseventos names it as its wind source. | [docs/IFS_FORCING_202611.md](IFS_FORCING_202611.md) |
| ECMWF Open Data | ECMWF's anonymous download of a subset of its real-time forecasts, CC BY 4.0, at `data.ecmwf.int/forecasts` `(v)` read 2026-11-11 | Where `scripts/ifs_get.sh` reads IFS at 0.25°, one GRIB2 file and one JSON-lines `.index` per step. | [docs/IFS_FORCING_202611.md](IFS_FORCING_202611.md) |
| IFREMER / SHOM | ⚠ Institut Français de Recherche pour l'Exploitation de la Mer / Service Hydrographique et Océanographique de la Marine | The French institutions behind the "SHOM/Ifremer" `ST4` package (`WW3/model/src/w3src4md.F90` header `(v)`) and the `switch_Ifremer2` reference switch file. | [switches/README.md](../switches/README.md) |
| DOE / E3SM / ORNL / LANL | ⚠ US Department of Energy, Energy Exascale Earth System Model, Oak Ridge and Los Alamos National Laboratories | The institutions behind the 2023 OpenACC port of `W3SRCEMD` (Ikuyajolu et al.) and the Omega project. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md), [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| GMD (journal) | ⚠ *Geoscientific Model Development* | Journal of Ikuyajolu et al. (2023) and Yuan et al. (2024); not the `NL3` GMD of the physics section. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| WeatherNext 3 | Google DeepMind's ML weather forecast model, announced 2026-09-03 `(v)` [issue #45](https://github.com/h0ffmann/ww3-gpu/issues/45) | Predicts wind, temperature, pressure and SST in 64 ensemble members, with no wave variable; planned here as an alternative 10 m wind input to `ww3_prnc`. | [README.md](../README.md) |
| AIFS Single Wave | ECMWF's ML wave forecast, operational since 2026-05-12 `(v)` [issue #45](https://github.com/h0ffmann/ww3-gpu/issues/45) | 0.25°, 15-day Hs, period, direction and swell partitions; the ML wave reference in the Triton benchmark. | [README.md](../README.md) |
| marola | an open, non-profit platform for sea conditions and bathing-water quality at Brazilian beaches, built on public data (`marola-dev/marola`, DOI `10.5281/zenodo.23224155`) `(v)` [README.md](REPO_GUIDE_202611.md#related-work) | Related work by the same author; its MIP-0052 plans to run a spectral wave model for its own bays on this repo's groundwork. | [README.md](REPO_GUIDE_202611.md#related-work) |
| GFS-Wave | the WW3 wave component of GFS v16, in operations since 2021-03-22: three grids in a `ww3_multi` mosaic (global 10 arcmin, Southern Ocean 15 arcmin, Arctic 9 km), 50 x 36 spectral components, ST4 and the DIA, to 384 h `(v)` SCN 21-20 and NCO `gfs.v16.3.33` `parm/config/config.wave`, read 2026-10-16 | NOAA's production wave run, MPI on CPU nodes; its spectral grid is WW4's default. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| GEFS-Wave | the WW3 wave component of GEFS v12, since 2020-09-23: 31 members, 0.25°, 16 days, 33 x 36 spectral components `(v)` SCN 20-75 and NCO `gefs.v12.3.22` `parm/gefs_wave.parm`, read 2026-10-16 | NOAA's operational wave ensemble. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| GLWU | Great Lakes Wave Unstructured, WW3 on an unstructured mesh of the Great Lakes (253 010 nodes in `glwu.v2.0.7`) `(v)` SCN 17-75, read 2026-10-16 | NOAA's operational unstructured-grid WW3; `switch_NCEP_glwu` in `WW3-noaa/model/bin/`. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| GFS v17 | the proposed fully coupled upgrade of GFS (FV3 C1152, MOM6, CICE6), with WW3 on an unstructured grid, proposed for October 2026 `(v)` PNS 26-29, 2026-04-15, read 2026-10-16 | No Service Change Notice for it on 2026-10-16. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| WCOSS2 | Weather and Climate Operational Supercomputing System 2: NOAA's twin HPE Cray EX production machines, Cactus and Dogwood, AMD EPYC 7742, no GPUs `(v)` TOP500 system 179944 and NOAA releases of 2022-06-28 and 2026-07-27, read 2026-10-16 | Where GFS-Wave and GEFS-Wave run; moving to Google Cloud by December 2027. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| RDHPCS / Ursa / Rhea | NOAA's Research and Development High Performance Computing System; Ursa (58 nodes with two H100 NVL each) and Rhea (GPUs for AI and machine learning) are its machines `(v)` Ursa user guide and NOAA release of 2024-09-03, read 2026-10-16 | Where NOAA's GPUs are: research, not production. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| SENA | Software Engineering for Novel Architectures, NOAA's 2015 project to re-architect applications for GPUs and many-core CPUs `(v)` Hart, NOAA OCIO, HPC User Forum, 2015-09-09 | Its priority models did not include waves. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| AWI | Alfred Wegener Institute, Helmholtz Centre for Polar and Marine Research, Bremerhaven `(v)` (Koldunov et al. 2026, p. 1) | The institute that develops FESOM2 and wrote the FESOM2 port paper. | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |
| DKRZ | Deutsches Klimarechenzentrum, the German Climate Computing Center `(v)` (Koldunov et al. 2026, Acknowledgements) | Runs Levante, where the FESOM2 port was written and timed. | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |
| CVMix | ⚠ Community Vertical Mixing, a library of ocean vertical-mixing schemes; the paper calls it "the external mixing library" and does not expand it | Kept out of FESOM2's ported configuration; `src/cvmix_driver/` holds 5 588 Fortran lines at `9271ae92` `(v)`. | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |

## Wave physics and the spectrum

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| N | action density N(k, θ; x, t) = F/σ `(v)` [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) | The quantity WW3 transports, conserved in the presence of currents where energy is not; stored per point as `VA` ("storage array for spectra", `WW3/model/src/w3wdatmd.F90` `(v)`). | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| F, E | energy density spectrum F(k, θ) or E(σ, θ) `(v)` [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md), [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) | Wave energy per spectral bin; the DIA is applied to the energy spectrum and converted from action as A = E/σ. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md), [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| σ (SIG) | intrinsic (relative) radian frequency; `SIG` = "relative frequencies" array `(v)` `WW3/model/src/w3gdatmd.F90` | The frequency axis of the spectrum, allocated `SIG(0:NK+1)` with a zeroth bin: the reason the shim must receive `SIG(1)`. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| θ (TH) | direction; `TH` = "directions (radians)" `(v)` `WW3/model/src/w3gdatmd.F90` | The directional axis, `NTH` bins of width `DTH`. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| k (WN) | wavenumber; `WN` = "wavenumbers" for all sea points `(v)` `WW3/model/src/w3adatmd.F90` | The spatial wavenumber from the dispersion relation σ² = gk tanh(kd), solved by `WAVNU1`/`WAVNU3` or 20 Newton steps in the frozen benchmark input. | [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) |
| CG | group velocity; `CG` = "group velocities for all wave model grid points" `(v)` `WW3/model/src/w3adatmd.F90` | The speed at which energy travels, cg = g/(4πf) in deep water; the lowest frequency's CG sets the CFL limit. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| KDMEAN | mean relative depth k·d, "band-energy-weighted mean of kd" `(v)` [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) | The shallow-water scaling argument of the DIA, passed to `W3SNL1` as the expression `WNMEAN*DEPTH` `(v)` [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md). | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| NK, NTH, NSPEC | number of discrete wavenumbers, directions and spectral bins, `NSPEC = NK*NTH` `(v)` `WW3/model/src/w3gdatmd.F90` | The size of one spectrum; the spectral index is `ISP = ITH + (IK-1)*NTH` (θ fastest). | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md), [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| FREQ1 (FR1) | "first frequency (Hz)" `(v)` `WW3/model/nml/ww3_grid.nml`; `FR1` = "lowest frequency" `(v)` `w3gdatmd.F90` | The lowest frequency of the spectral grid; energy below it does not exist in the model. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| XFR | "frequency increment" factor σ(k+1)/σ(k) `(v)` `WW3/model/nml/ww3_grid.nml`, `w3gdatmd.F90` | The geometric ratio between frequency bins, 1.1 by default, so f_max = FREQ1·XFR^(NK−1). | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| DTH | "directional increments (radians)" `(v)` `WW3/model/src/w3gdatmd.F90` | 2π/NTH, the directional bin width. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| GRAV | acceleration of gravity, 9.806 m/s² `(v)` `WW3/model/src/constants.F90` | WW3's `g`, a default-`REAL` parameter. | [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) |
| PI, TPI, TPIINV | π, 2π and 1/(2π) `(v)` `WW3/model/src/constants.F90` | Built as `REAL` parameters in that order, which the port reproduces to keep bit parity. | [kokkos/src/ww_kokkos/snl1_config.hpp](../kokkos/src/ww_kokkos/snl1_config.hpp) |
| Hs (HS) | significant wave height, 4√(total energy) `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | The single most used output field, `hs` in the netCDF and the first row of the tolerances file. | [kokkos/tools/nccmp-tol/tolerances.txt](../kokkos/tools/nccmp-tol/tolerances.txt) |
| fp (FP) | peak frequency `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | The frequency of the spectral maximum; a noisy statistic. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| Tp | peak period `(v)` [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) | 1/fp; comparing it point-to-point against a buoy is discouraged in lesson 06. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| Tm, T01, T02, T0M1 | mean periods from different spectral moments `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | Not interchangeable; `T0M1` (energy period) is what engineering work wants and is a judged field of `nccmp-tol`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| dir, dp (DIR, DP) | mean direction and peak direction `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | Directional output fields in degrees, given a 1e-2 absolute tolerance because they are quantised by the bin width. | [kokkos/tools/nccmp-tol/README.md](../kokkos/tools/nccmp-tol/README.md) |
| SPR, EF, WND, DPT, USS, TUS, SXY, UST, CHA, PHS/PTP/PDIR | spread, 1-D spectrum, wind, depth, Stokes drift, radiation stress, friction velocity, Charnock, partitioned fields `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | The other output fields the course reaches for; the authoritative list is in `WW3/model/nml/ww3_ounf.nml`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md), [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| efth | 2-D spectrum `efth(time, station, frequency, direction)` in m²/Hz/rad `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | What `ww3_ounp` writes; integrating it recovers `Hs`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| S, D (VS, VD) | source term S and the diagonal term D of its derivative `(v)` `WW3/model/src/w3snl1md.F90` (W3SNL1 purpose) | Every source-term routine returns both, `D` for the semi-implicit integration in `W3SRCE`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md), [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| Sin, Snl, Sds, Sbot/Sbt, Sdb, Sice, Str, Sln | wind input, nonlinear four-wave interaction, dissipation (whitecapping), bottom friction, depth breaking, ice, triads, linear input `(v)` [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) | The terms of S = Sin + Snl + Sds + Sbot + Sdb + Sice + …, each selected by a switch family (`ST`, `NL`, `BT`, `DB`, `IC`, `TR`, `LN`). | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md), [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| DIA | Discrete Interaction Approximation, Hasselmann et al. (1985) `(v)` `WW3/model/src/w3snl1md.F90` header | The `NL1` approximation of Snl with two mirror-image quadruplets; the first kernel ported. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md), [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| quadruplet | four resonant wave components, one representative configuration in the DIA `(v)` [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) | Defined by `LAMBDA` (`LAM`, default 0.25); `INSNL1` precomputes its address tables and weights. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| GMD (NL3) | Generalized Multiple DIA `(v)` `WW3/model/src/w3snl3md.F90` | Several quadruplets with fitted coefficients (`genes_gmd` fits them). | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| WRT / XNL (NL2) | Webb–Resio–Tracy exact interactions `(v)` `WW3/manual/eqs/NL2.tex`, `\xnl` = "WRT" in `WW3/manual/defs.tex` | The "exact" Snl, ~1000× the cost of the DIA, research only. | [switches/README.md](../switches/README.md) |
| TSA / FBI (NL4) | Two-Scale Approximation / "generic shallow-water Boltzmann integral" `(v)` `WW3/manual/impl/switch.tex`, `WW3/model/src/w3snl4md.F90` | Resio & Perrie's alternative Snl. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| GKE (NL5) | Generalized Kinetic Equation `(v)` `WW3/manual/eqs/NL5.tex` | Resonant and quasi-resonant four-wave interactions (`w3snl5md.F90`, `w3gkemd.F90`). | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| GQM | Gaussian Quadrature Method (Lavrenov 2001) `(v)` `WW3/model/src/w3snl1md.F90` (`W3SNLGQM`) | The `IQTPE <= 0` branch of `NL1` that the port does not replace. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| JONSWAP | ⚠ Joint North Sea Wave Project (not expanded in the repo; `\js` = "JONSWAP" in `WW3/manual/defs.tex`) | The empirical fetch-limited spectrum (γ = 3.3) used as the sea state of the frozen benchmark input (the former L1 fixture), and the `BT1` bottom-friction formulation named after the same project. | [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) |
| PM | Pierson–Moskowitz fully developed limit, Hs = 0.0246·U10² `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | The ceiling `ww_fetch_analyse` prints for a fully developed sea. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| Kahma & Calkoen (K&C92) | Kahma & Calkoen (1992) fetch law, ê = 5.2e-7·x̂^0.9 `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | The empirical growth curve example 01 is compared against. | [examples/01-fetch-limited-growth/](../examples/01-fetch-limited-growth/) |
| fetch | distance from the upwind coastline over which the wind acts `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | The independent variable of fetch-limited growth; example 01's box has its coast at i = 1. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| CFL | ⚠ Courant–Friedrichs–Lewy condition (the manual only defines the macro `\cfl` = "CFL") | The explicit-scheme stability limit DTXY ≲ Δx/cg_max that ties the timestep to the grid spacing and lowest frequency. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md), [course/15-swan.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/15-swan.md) |
| GSE | Garden Sprinkler Effect `(v)` `WW3/manual/num/GSE.tex` | The break-up of a distant swell field into discrete beams because each direction bin travels as its own ray; `PR3` corrects it. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md), [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| UQ | ULTIMATE QUICKEST `(v)` `WW3/manual/defs.tex`, `WW3/model/src/w3uqckmd.F90` | The third-order explicit propagation scheme (`W3QCK1/2/3`), WW3's standard. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| UNO | Upstream Non-Oscillatory, second order (Li 2008) `(v)` the manual, 3.4.2 ([docs/ww3-manual/numerics.md](ww3-manual/numerics.md)); "UNO2 scheme" in the `WW3/model/src/w3uno2md.F90` header `(v)` | The second-order alternative to `UQ`. | [WW3 switches](#ww3-switches) |
| BJA | Bidlot, Janssen and Abdalla: the 2005 reshaping of the WAM cycle 4 dissipation `(v)` the manual, 2.3.10 | The default parameter set of `ST3`; the `ST4` input starts from the same wind input. | [docs/ww3-manual/source-terms.md](ww3-manual/source-terms.md) |
| SHOWEX | ⚠ Shoaling Waves Experiment (Ardhuin et al. 2003, `\showex` = "SHOWEX" in `WW3/manual/defs.tex`) | The movable-bed bottom-friction formulation of `BT4`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| LTA | Lumped Triad Approximation / Interaction (Eldeberky 1996) `(v)` `WW3/model/src/w3str1md.F90` | The `TR1` triad source term. | [WW3 switches](#ww3-switches) |
| BYDRZ | ⚠ Babanin–Young–Donelan–Rogers–Zieger (`ST6` is "BYDRZ source term package" in `WW3/manual/impl/switch.tex` `(v)`, not expanded there) | The observation-based `ST6` input/dissipation package (`w3src6md.F90`). | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| WAM4+ | WAM Cycle 4 physics by Janssen with Bidlot's extensions `(v)` `WW3/model/src/w3src3md.F90` | The `ST3` package and the wind-input lineage of `ST4`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| BETAMAX | master gain on wind input in `&SIN4` `(v)` [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) | The `ST4` tuning knob to resist reaching for before checking winds and bathymetry. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| MIZ | ⚠ marginal ice zone | Where the `IC*`/`IS*` ice physics act; `IS2` is "floe-size dependant scattering of waves in the marginal ice zone" (`w3sis2md.F90` `(v)`). | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| SMC | Spherical Multiple-Cell grid `(v)` [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) | Quad-tree-refined grid type used by the UK Met Office (`w3smcomd.F90`, `w3psmcmd.F90`). | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| RECT / CURV / UNST | rectilinear, curvilinear and unstructured `GRID%TYPE` `(v)` [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) | The three explicit grid types; `UNST` needs `PDLIB` for parallel runs. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| SMPL / TRPL / NONE | simple periodic, tripole and no closure `GRID%CLOS` `(v)` [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) | Index closure of global grids; tripole folds the top row to avoid the pole singularity. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| ZLIM, DMIN | coastline limit depth and absolute minimum water depth `(v)` `WW3/model/nml/ww3_grid.nml` | The "which points are land" threshold versus the floor applied to depth in the physics. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| FLAGTR | obstruction/transparency flag in `&MISC` `(v)` [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) | 0 = no subgrid obstruction file, 1–4 = transparencies at cell boundaries/centres with or without ice. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md), [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| shuffle / card deck | WW3's MPI decomposition of sea points across ranks `(v)` `WW3/manual/num/space_tri.tex` ("Card Deck approach"), [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md) | Deals sea points to ranks like cards for source terms and transposes (`W3GATH`/`W3SCAT`) for propagation; balances well, does not scale to exascale. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| phase-averaged | statistics of the spectrum, not individual crests `(v)` [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) | What WW3 and SWAN are; phase-resolving models (SWASH, XBeach) are a different class. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| partition (PHS, PTP, PDIR, NOSWLL) | watershed partitioning of the 2-D spectrum into wind sea + swell systems `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md), `WW3/model/src/w3partmd.F90` | Output fields `PHS(n)` etc. per system, `FIELD%PARTITION` selects which. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |

## WW3 switches

Sources: `WW3/model/src/cmake/switches.json` (the CMake build's list; it has a description
per *category*, not per switch, so `(v json)` below cites the category) and the manual chapter
`WW3/manual/impl/switch.tex` (`(v man)`). The lab's own files are
[switches/switch_lab_shrd](../switches/switch_lab_shrd), [switch_lab_mpi](../switches/switch_lab_mpi)
and [switch_lab_st6](../switches/switch_lab_st6), explained in [switches/README.md](../switches/README.md).
A key that is in neither `switches.json` nor any `#ifdef W3_<KEY>` in `model/src` is **inert**
in the 7.14 CMake build (`check_switches.cmake` only looks for keys it knows); five keys in the
lab files are in that state and are flagged below.

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| F90 | ⚠ legacy "Fortran 90 style / system calls" key ([switches/README.md](../switches/README.md)); **not in `switches.json`, no `W3_F90` guard, absent from all 558 upstream switch files** `(v)` | Inert in the CMake build; kept in the lab files for compatibility with old tutorials. | [switches/README.md](../switches/README.md) |
| NOGRB | "No package included" for GRIB `(v man)`; category "GRIB package" `(v json)` | No GRIB output; the alternative `NCEP2` needs NCEP's GRIB2 library. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| NCEP2 | NCEP GRIB2 package for IBM SP `(v man)` | GRIB output via NCEP libraries; not used here. | [switches/README.md](../switches/README.md) |
| NOPA | ⚠ legacy "no coupling to an external driver" key ([course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md)); **not in `switches.json`, no `W3_NOPA` guard, in 3 of 558 upstream switch files** `(v)` | Inert in the CMake build; coupling is opt-in through `COU`/`OASIS` instead. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| LRB4 | ⚠ legacy "4-byte record-length units for binary files" key ([course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md)); **not in `switches.json`, no `W3_LRB4` guard, in 2 of 558 upstream switch files** `(v)` | Inert in the CMake build (record length is handled elsewhere); harmless to keep. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| NC4 | legacy "enable netCDF-4 output" key, **inert in 7.14** `(v)`: absent from `model/src/cmake/switches.json` and `model/bin/all_switches`, no `W3_NC4` guard anywhere in `model/src`, present in 1 of 558 upstream switch files (`switch_NWS_rwps`). CMake emits `-DW3_NC4` for it, as it does `W3_<switch>` for every token in the file, but no source reads it; the classic `w3_make` scripts do not know it either | `ww3_ounf`/`ww3_ounp` are built whenever CMake finds netCDF (`NetCDF_Fortran_FOUND`); netCDF-3 vs -4 is the runtime `FILE%NETCDF` key (3 or 4) of `ww3_ounf.nml` (`NCTYPE` in the program, `ww3_ounf.F90:362`). The manual (`intro/about.tex`) records netCDF-3 support removed and NC4 made the default; `nc-config --has-nc4` is what `impl/compile.tex` asks you to check. Kept in `switches/switch_lab_*` as harmless. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md), [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| SHRD | "Shared memory model, no message passing" `(v man)`; categories "shared / distributed memory" and "message passing protocol" `(v json)` | The serial build; `SHRD` appears in both mandatory groups. | [switches/switch_lab_shrd](../switches/switch_lab_shrd) |
| DIST | "Distributed memory model" `(v man)` | Must be paired with `MPI`. | [switches/switch_lab_mpi](../switches/switch_lab_mpi) |
| MPI | "Message Passing Interface (MPI)" `(v man)` | The distributed-memory build, run with `mpirun -np N ww3_shel`. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| MPIBDI | "Experimental parallelization of multi-grid model initialization" `(v man)` | Experimental MPI option (`mpiexp` category `(v json)`). | — |
| MPIT | "Enable test output" of the MPI set-up `(v)` `w3initmd.F90:2126` (not in the WW3 manual or `switches.json` at `03adda91`); "Enable test output (MPI)" `w3initmd.F90:119`; listed among the test switches of `model/bin/sort_switch:141` | Test switch: writes the tables of MPI requests (formats 9010-9043 of `W3MPIO`). Not in the lab switch. | [kokkos/port_report/W3MPIO_KOKKOS.md](../kokkos/port_report/W3MPIO_KOKKOS.md) |
| OMPG | "General loop parallelization directives used for both exclusive OpenMP parallelization and hybrid MPI-OpenMP" `(v man)`; category "directive controlled threading" `(v json)` | Turns on the `!$OMP` regions such as the `W3SRCE` loop in `W3WAVE`; requires care with the unlocked phase-1 shim. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| OMPH | "Idem, but for directives used only for hybrid MPI-OpenMP parallelization" `(v man)`; requires `MPI` and `OMPG` `(v json)` | The hybrid layer on top of `OMPG`. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| OMP0 | ⚠ not in `switches.json` or the manual; a `W3_OMP0` guard wraps an `!$OMP PARALLEL DO` around the source-term loop in `WW3/model/src/w3wavemd.F90:1551` `(v)` | An older OpenMP path the shim's threading note also has to respect. | [kokkos/README.md](../kokkos/README.md), [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| B4B | "Enforce bit-for-bit reproducibility of OpenMP enabled code … currently only affects code compiled with the `SMC` switch" `(v man)`; category "bit-for-bit reproducability" `(v json)` | A switch, distinct from the `*_b4b` matrix variants below. | [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests) |
| PR0 / PR1 / PR2 / PR3 | no propagation / first-order / higher-order with the `art:BH87` dispersion correction (⚠ Booij & Holthuijsen 1987) / higher-order with the `tol:OMOD02b` averaging technique (⚠ Tolman 2002) `(v man)`; category "GSE aleviation" `(v json)` | The GSE-alleviation group; `PR3` selects `w3pro3md.F90` (`W3XYP3`, `W3KTP3`). | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| UQ / UNO | "Third-order (UQ) propagation scheme" / "Second-order (UNO) propagation scheme" `(v man)`; category "propagation scheme" `(v json)` | The scheme paired with `PR{n}`; `UQ` builds `w3uqckmd.F90`, `UNO` builds `w3uno2md.F90`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| SMC | "Activate SMC grid" `(v man)` | Builds `w3smcomd.F90`/`w3psmcmd.F90`. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| FLX0–FLX5 | stress computation: none (in source terms) / Wu (1980) / Tolman & Chalikov / idem with cap / Hwang (2011) / from atmospheric stress `(v man)`, module headers `w3flx1md`–`w3flx4md` `(v)` | Which friction-velocity formula feeds the input term; `ST4` conflicts with `FLX1–4` in `switches.json` `(v)`, so upstream pairs it with `FLX0`. See the `FLX2` caveat in [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md). | [switches/README.md](../switches/README.md) |
| FLD0 / FLD1 / FLD2 | "Diagnostic stress comp" `(v json)`; sea-state dependent τ after `art:Rei14` / `art:Don12` (⚠ Reichl 2014 / Donelan 2012) `(v man)` | Optional diagnostic stress. | — |
| LN0 / LN1 / SEED | "No linear input" / "Cavaleri and Malanotte-Rizzoli with filter" / "Spectral seeding" `(v man)`; category "linear input" `(v json)` | Seeds a spectrum from calm; `LN1` builds `w3sln1md.F90`. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| ST0–ST6 | input/whitecapping: none / WAM-3 / Tolman & Chalikov (1996) / WAM-4 and variants / Ardhuin et al. (2010) / BYDRZ `(v man)`; module headers `w3src0md`–`w3src6md` `(v)` | The matched input–dissipation packages; there is no `ST5` in the tree. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| STAB0 / STAB2 / STAB3 | no stability correction (no effect) / correction compatible with `ST2` only / `rep:AB02` correction (⚠ Abdalla & Bidlot 2002) for `ST3`/`ST4` `(v man)`; `STAB2` requires `ST2` `(v json)` | Air–sea stability correction on the wind input; `STAB0` has no `W3_STAB0` guard at all `(v)`. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| NL0–NL5 | quadruplet interactions: none / DIA or GQM / WRT exact / GMD / TSA / GKE `(v man)` (`NL5` from `w3snl5md.F90` `(v)`); category "quadruplet interactions" `(v json)` | `NL2` conflicts with `OMPG`/`OMPH` `(v json)`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| NLS | "Activate nonlinear smoother" `(v man)` | Builds `w3snlsmd.F90`. | — |
| BT0 / BT1 / BT4 / BT8 / BT9 | bottom friction: none / JONSWAP / SHOWEX / Dalrymple & Liu fluid mud / Ng fluid mud `(v man)`, module headers `(v)` | `BT4` needs a `D50` sediment map. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| DB0 / DB1 | depth-induced breaking: none / Battjes–Janssen `(v man)`, `w3sdb1md.F90` `(v)` | Surf-zone dissipation. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| MLIM | "Use Miche-style shallow water limiter" `(v man)`; category "Miche style limiter" `(v json)` | Caps `Hs` in shallow water inside `W3SRCE` (`W3_MLIM` block `(v)`). | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| TAUWBUG | `SIN4` namelist integer, 1 by default ("TAUWBUG is 1 is the bug is kept") `(v)` `WW3-noaa/model/src/w3gridmd.F90:1748`; stored as `SINTAILPAR(4)` (`:1846`) | With 0, `W3SRCE`'s second `W3SPR4` call reads an unset `LLWS` when `IT > 0`; the Kokkos `W3SRCE` leaves that case to the Fortran |
| TR0 / TR1 | triad interactions: none / Lumped Triad Interaction (LTA) `(v man)` | `w3str1md.F90`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| BS0 / BS1 | bottom scattering: none / Magne and Ardhuin `(v man)` | `w3sbs1md.F90`. | [switches/README.md](../switches/README.md) |
| IC0–IC5 | ice sink term: none / simple / Liu et al. / Wang & Shen viscoelastic / frequency-dependent / extended Fox–Squire and other models `(v man)`, `w3sic5md.F90` `(v)` | Ice dissipation family; `IC5` arrived in v6.06. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| IS0 / IS1 / IS2 | ice scattering: none / diffusive / floe-size dependent scattering and dissipation `(v man)` | `w3sis1md.F90`, `w3sis2md.F90`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| REF0 / REF1 | "No reflection" / "Enables reflection of shorelines and icebergs" `(v man)` | `REF1` needs a slope map. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| IG1 | "Second-order spectrum and free infragravity waves" `(v man)` | Builds `w3gig1md.F90`, `w3canomd.F90`. | — |
| UOST | "Enable the unresolved obstacles source term" `(v man)` | `w3uostmd.F90`. | — |
| XX0 | ⚠ legacy "no user-defined/experimental source term" key ([course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md)); **not in `switches.json`, no `W3_XX0` guard, absent from all 558 upstream switch files** `(v)`; the regtest `info` files still say `!/XXn` | Inert; the placeholder module `w3sxx0md` is not in the pinned tree either (`docs/KOKKOS_H100_PLAN_202609.md`). | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| WNT0 / WNT1 / WNT2 | wind interpolation in time: none / linear / approximately quadratic `(v man)` | Compile-time choice of forcing interpolation. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| WNX0 / WNX1 / WNX2 | wind interpolation in space: vector / approximately linear speed / approximately quadratic speed `(v man)` | Idem in space. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| CRT0 / CRT1 / CRT2, CRX0 / CRX1 / CRX2 | current interpolation in time and space, same scheme as `WNT`/`WNX` `(v man)` | Current forcing interpolation. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| RWND | "Correct wind speed for current velocity" `(v man)`; category "wind vs. current definition" `(v json)` | Wind taken relative to the current (`RWINDC` in `w3updtmd.F90` `(v)`). | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| WCOR | "wind speed correction" `(v json)` | Optional wind-speed correction. | — |
| WRST | "Save wind in restart and use in first time step in wmesmf" `(v man)` | Coupled-restart detail. | — |
| MGP / MGW (MGWIND) / MGG | moving-grid propagation, wind and GSE corrections `(v man)`; `MGWIND` is the JSON name `(v json)` | Continuously moving grid options. | — |
| SEC1 / TDYN / DSS0 / XW0 / XW1 / TIDE / REFRX | sub-second time steps / dynamic swell age / no frequency dispersion in diffusion / swell-only or growth-only diffusion in `UQ` / tidal analysis / refraction from phase-velocity gradients `(v man)` | Miscellaneous numerical options. | — |
| RTD | "Rotated grid option" `(v man)`; category "rotated grid" `(v json)` | Rotated-pole grids (`PoLat`, `PoLon` in `w3gdatmd.F90` `(v)`). | — |
| NNT | "Generate file test_data_nnn.ww3 with spectra and nonlinear interactions for training and testing of NNIA" `(v man)`; "NN training/test data generation" `(v json)` | Neural-network training dumps; also the only default importer of `NDSE` in `W3SRCE`, which is why `PATCH.md` adds its own. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| COU | "Activates the calculation of variables required for coupling" `(v man)`; requires `MPI` `(v json)` | Coupling fields on. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| OASIS / OASACM / OASOCM / OASICM | initialises the OASIS coupler / atmospheric / oceanic / sea-ice coupling fields `(v man)` | Builds `w3oacpmd.F90`, `w3agcmmd.F90`, `w3ogcmmd.F90`, `w3igcmmd.F90` `(v json)`. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| PDLIB | "Domain Decomposition for Explicit and Implicit Solver on triangular unstructured grids (ParMetis is required)" `(v man)`; PDLIB = Parallel Decomposition Library `(v)` `WW3/model/src/w3profsmd_pdlib.F90` | Unstructured-grid parallelism; the proposal tests on regular and unstructured grids and, if PDLIB's propagation dominates, gives rungs 3 and 4 to the source terms first. | [pubs/proposal/pt/04-scope.md](../pubs/proposal/pt/04-scope.md) |
| METIS / SCOTCH | "domain decomposition library" `(v json)`, both require `PDLIB` | The graph partitioner behind `PDLIB`. WW3's `FindSCOTCH` wants PT-Scotch (Scotch's MPI-parallel library) as five static archives under `SCOTCH_PATH`; `FindMETIS`/`FindParMETIS` read one `METIS_PATH`. picasso's `labs/pratico` builds both (`ptscotch-static`, `ww3-metis`) and its `ww3` shell exports them `(v)` [docs/TOOLCHAIN.md](TOOLCHAIN.md). | [docs/TOOLCHAIN.md](TOOLCHAIN.md) |
| SCRIP / SCRIPNC / SCRIPMPI | "Grid to grid interpolation" `(v json)`; SCRIP = Spherical Coordinate Remapping and Interpolation Package `(v)` `WW3/manual/manual.bib`; `SCRIPNC` stores remapping weights in netCDF `(v man)` | Remapping between grids in `ww3_multi` (`wmscrpmd.F90`). | [switches/README.md](../switches/README.md) |
| TRKNC | "Activates the NetCDF API in the wave system tracking post-processing program" `(v man)` | Used by `ww3_systrk`. | — |
| NCO | "Code modifications for operational implementation at NCO (NCEP Central Operations)" `(v man)` | In `switch_NCEP_st4`; not recommended for general use. | [Models, projects and institutions](#models-projects-and-institutions) |
| MPRF / MEMCHECK / SETUP / BIN2NC / ASCII | multi-grid profiling / memory check / zeta setup / netCDF instead of binary model output / ASCII output for `.ww3` files `(v json)` | Diagnostic and I/O options in `switches.json`. | — |
| O0–O16 | optional output: namelists (`O0`), boundary points (`O1`), status map and `mask.ww3` (`O2`), field preprocessor (`O3`), 1-D/2-D spectrum plots (`O4`/`O5`), wave-height map (`O6`), echo of homogeneous input and point-output diagnostics (`O7`), … buoy log (`O14`) `(v man)` | Verbosity keys; harmless to include, and `O2` is what writes `mask.ww3`. | [switches/README.md](../switches/README.md) |
| T, T0, T1, S | "Enable test output throughout the program(s)" (`T`, `Tn`) and "Enable subroutine tracing … `strace`" (`S`) `(v man)`; `W3_T0`/`W3_T1` guards exist in 20/32 source files `(v)` | Debug keys; the `#ifdef W3_T` `WRITE` is what blocks `PURE` on `W3SNL1`. | [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) |
| KOKKOS (proposed) | new category "C++/Kokkos port of the source terms", `build_files: w3kokkosmd.F90`, requires `NL1` `(v)` [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) | The switch the fork branch would add so `W3_KOKKOS` guards the shim calls; not applied in this repo. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| switch_default, switch_Ifremer2, switch_NCEP_st4 | upstream reference switch files in `WW3/model/bin/` `(v)` | 30 upstream files exist; `NCEP_st4` and `Ifremer2` both pair `ST4` with `FLX0`. | [switches/README.md](../switches/README.md) |
| switch_NCEP_st2 / switch_USACE_1 / switch_NRL3 | upstream reference switch files in `WW3-noaa/model/bin/` `(v)`: `ST2 STAB2 FLX3` with `NL1`, `PR3 UQ`, `DIST MPI` / `ST1 STAB0 FLX1` with `NL1`, `BT4`, `PDLIB SCOTCH` / `ST6 STAB0 FLX4` with `NL1`, `BT1`, `DB1`, `SEED` | The upstream sets that carry the `ST2`, `ST1` and `ST6` physics; the port reports translate against the lab switch with those keys swapped in. | [kokkos/port_report/INPTAB_KOKKOS.md](../kokkos/port_report/INPTAB_KOKKOS.md) |
| switch_PR3_UQ, switch_MPI | per-regtest switch files under `WW3/regtests/<test>/input/` `(v)` | What `just rt ww3_tp1.1 PR3_UQ` builds with. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| switch_NCEP_st4sbs / switch_NCEP_glwu / switch_NCEP_gwm / switch_NWS_rwps | NCEP's and the NWS's other reference switch files in `WW3-noaa/model/bin/` `(v)` | Against the Kokkos `W3SRCE` gate: `st4sbs` passes; `glwu` has `NL3`, `gwm` lacks `MLIM`, `rwps` has `PDLIB IC4 REF1 TR1` `(v)` `model/src/w3kokkosmd.F90:1767-1784` at `WW3@80644ba9`. | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |

## WW3 programs and files

Program purposes are from the `1. Purpose` header of `WW3/model/src/<program>.F90` `(v)`;
namelist keys from the annotated templates in `WW3/model/nml/` `(v)`.

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| ww3_grid | "Grid preprocessing program, which writes a model definition file containing the model parameter settings and grid data" `(v)` | Reads `ww3_grid.nml` plus ASCII bathymetry/mask and writes `mod_def.ww3`; the most important program. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| ww3_strt | "Generation of initial conditions for a cold start of WAVEWATCH III" `(v)` | Writes `restart.ww3`; optional, `ww3_shel` cold-starts from calm without it. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| ww3_prnc | "Pre-processing of the input water level, current, wind, ice fields, momentum and air density, as well as assimilation data … from NetCDF input" `(v)` | netCDF forcing → `wind.ww3`, `current.ww3`, `ice.ww3`, `level.ww3`; the program with the four silent failure modes. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| ww3_prep | "Pre-processing of the input … fields for the generic shell W3SHEL" `(v)` | The legacy ASCII/binary counterpart of `ww3_prnc`. | [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md) |
| ww3_shel | "A generic shell for WAVEWATCH III, using preformatted input fields" `(v)` | The single-grid model driver, the proposal's whole scope and the thing the benchmark times. | [pubs/proposal/pt/04-scope.md](../pubs/proposal/pt/04-scope.md) |
| ww3_multi | "Program shell or driver to run the multi-grid wave model (uncoupled)" `(v)` | The two-way mosaic driver (`wm*` modules); out of the proposal's scope and refused by the phase-1 shim. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| ww3_ounf | "Post-processing of grid output to NetCDF files" from `out_grd.ww3` `(v)` | Gridded fields → `ww3.*.nc`; what `nccmp-tol` and `L2_replay.sh` compare. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| ww3_ounp | "Post-processing of point output" from `out_pnt.ww3` `(v)` | Point spectra → `ww3.*_spec.nc`; also feeds `ww3_bounc`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| ww3_outf / ww3_outp | legacy "Post-processing of grid output" / "of point output" to ASCII `(v)` | Avoid; use the netCDF pair. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| ww3_bounc / ww3_bound | "Combines spectra files into a nest.ww3 file for boundary conditions" `(v)` (netCDF and legacy variants) | Nearest-point interpolation of parent spectra onto the child boundary. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md), [course/05-nesting.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/05-nesting.md) |
| ww3_trnc / ww3_trck | "Convert direct access track output file to netCDF file" / "… to free-format readable sequential file" `(v)` | Track output post-processing (`track_o.ww3` → `track.nc`). | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| ww3_gint | "Re-gridding binary output (out_grd.* files) to another grid" `(v)` | Grid interpolation of binary output. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| ww3_systrk | "Perform spatial and temporal tracking of wave systems, based on spectral partition (bulletin) output" `(v)` | Output type 6, "separated wave fields". | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| ww3_uprstr | "Update the WAVEWATCH III restart files based on the significant wave height analysis from any data assimilation system" `(v)` | Restart update from an `Hs` analysis. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| ww3_gspl / ww3_grib / ww3_prtide | grid splitting for hybrid `ww3_multi` parallelisation / GRIB post-processing / tide prediction `(v)` | Programs in the tree the course does not use. | — |
| mod_def.ww3 | model definition file, written by `ww3_grid` and read/written by `W3IOGR` `(v)` `WW3/model/src/w3iogrmd.F90` | Opaque binary holding grid, spectral discretisation, timesteps and physics namelists; every other program reads it, and a stale one explains most confusing behaviour. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| restart.ww3 | restart file, read/written by `W3IORS` `(v)` `WW3/model/src/w3iorsmd.F90` | The complete model state (`VA`) for continuing a run. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| out_grd.ww3 / out_pnt.ww3 | raw gridded / point output read by `ww3_ounf` / `ww3_ounp` `(v)` | Binary intermediates between the model and the netCDF post-processors. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| nest.ww3 | boundary-condition file written by `ww3_bounc` `(v)` | Picked up automatically by `ww3_shel` if present; there is no flag. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| wind.ww3, current.ww3, ice.ww3, level.ww3 | binary forcing files written by `ww3_prnc` `(v)` [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) | Interpolated forcing on the model grid. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| log.ww3 | the run log with the per-timestep input table `(v)` [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) | Where you see whether forcing ever arrived. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| mask.ww3 / mapsta.ww3 | ASCII land-sea mask (written under `O2`) / status map from `ww3_grid` `(v)` `WW3/manual/impl/switch.tex`, [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) | Open `mask.ww3` and look at it to check `IDLA`. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| param.scratch | the namelists `ww3_grid` actually used `(v)` [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) | What the model is really running, as opposed to what you configured. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| .nml / .inp | Fortran namelist input (order-independent) / legacy fixed-format input (`$` comments) `(v)` [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) | Both work in v7; everything here uses `.nml`, annotated templates live in `WW3/model/nml/`. | [course/00-orientation.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/00-orientation.md) |
| namelists.nml | the physics-tuning file pointed at by `GRID%NML` (`&MISC`, `&SIN4`, `&SDS4`, `&PRO3`, …) `(v)` `WW3/model/nml/namelists.nml`, [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) | Read by `ww3_grid`; blocks irrelevant to the switch are skipped silently. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| &SPECTRUM_NML, &RUN_NML, &TIMESTEPS_NML, &GRID_NML, &DEPTH_NML, &MASK_NML, &OBST_NML | the `ww3_grid.nml` blocks in dependency order `(v)` [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) | Spectral grid, term flags (`FLCX/FLCY/FLCTH/FLCK/FLSOU`), timesteps, grid, bathymetry, mask, obstructions. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| DTMAX / DTXY / DTKTH / DTMIN | "maximum global time step" / "maximum CFL time step for x-y" / "maximum CFL time step for k-th" / "minimum source term time step" (s) `(v)` `WW3/model/nml/ww3_grid.nml` | The four timesteps; the template's rule of thumb is `DTXY ≈ 0.9·Tcfl`, `DTMAX ≈ 3·DTXY`, `DTKTH ≈ DTMAX/2`, `DTMIN ≈ 10`. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md), [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| IDLA / IDFM | layout indicator (1 = line-by-line bottom to top, 3 = top to bottom, 2/4 single read) / format indicator (free, fixed, unformatted) `(v)` `WW3/model/nml/ww3_grid.nml` | Which way is up in an ASCII array; the classic upside-down-continent error. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| SF | scale factor multiplied into the values read (`value <= scale_fac * value_read + add_offset`) `(v)` `WW3/model/nml/ww3_grid.nml` | Set `DEPTH%SF = -1.` for a file of positive depths. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| INBND_COUNT / INBND_POINT | input boundary points, `INBND_POINT(n) = i j CONNECT` `(v)` `WW3/model/nml/ww3_grid.nml` | Where boundary spectra enter; points must be strictly inside the grid and `CONNECT = T` fills the segment. | [course/05-nesting.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/05-nesting.md) |
| UGOBCFILE | open-boundary list file for unstructured grids `(v)` [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) | Used by regtest `ww3_tp2.7`. | [examples/README.md](../examples/README.md) |
| &DOMAIN_NML, &INPUT_NML, &OUTPUT_TYPE_NML, &OUTPUT_DATE_NML | the `ww3_shel.nml` blocks `(v)` [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) | Run window, forcing flags (`'T'` file, `'H'` homogeneous, `'C'` coupler), what and when to output. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md) |
| HOMOG_COUNT / HOMOG_INPUT | homogeneous (constant) forcing without data files, e.g. `WND` "defined by speed, direction and airseatemp" `(v)` `WW3/model/nml/ww3_shel.nml` | How example 01 gets its 10 m/s wind. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md), [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| FIELD%TYPE | netCDF packing, `[2 = SHORT, 3 = it depends, 4 = REAL]`, template default 3 `(v)` `WW3/model/nml/ww3_ounf.nml` | Use 4 while learning; `ncdump` never unpacks type 2. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| FIELD%TIMESPLIT / FIELD%PARTITION / FIELD%LIST | file chunking `[0,4,6,8,10]` / partitions to write `'0 1 2 3'` / field names `(v)` `WW3/model/nml/ww3_ounf.nml` | Output-file layout controls. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md), [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| NFGRIDS / WINDLINE / ICELINE / CURRLINE / UNIPOINTS / WW3GRIDLINE | `ww3_multi` configuration lines in the UFS documentation `(v)` [course/05-nesting.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/05-nesting.md) | The multi-grid input structure; `UNIPOINTS` unifies point output across grids. | [course/05-nesting.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/05-nesting.md) |
| WW3_DATA / ww3_from_ftp.sh | the NOAA FTP data bundle and the script that fetches it `(v)` [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md), `WW3/model/bin/ww3_from_ftp.sh` | The binary half of the package needed by most regtests. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |

## WW3 modules, routines and regtests

Expansions are the `@brief` or `1. Purpose` header of the routine in `WW3/model/src/` at
7.14 `develop` `(v)`; line numbers where given are from [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md)
and [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md).

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| W3SNL1MD / w3snl1md.F90 | "Bundles routines to calculate nonlinear wave-wave interactions according to the Discrete Interaction Approximation (DIA) of Hasselmann et al. (JPO, 1985)" `(v)` | The `NL1` module: `INSNL1`, `W3SNL1` and `W3SNLGQM`. | [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md), [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| W3SNL1 | "Calculate nonlinear interactions and the diagonal term of its derivative" `(v)`, `w3snl1md.F90:115-473` | The DIA kernel, `(A, CG, KDMEAN, S, D)` per sea point; the first routine ported. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| INSNL1 | "Preprocessing for nonlinear interactions (weights)" `(v)`, `w3snl1md.F90:483-786` | Builds the quadruplet address tables (`IP11…IM42`, `IC11…IC82`), weights (`AWG1..8`, `SWG1..8`) and `AF11` ("scaling array f**11", `w3adatmd.F90` `(v)`) once per grid. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| W3SNLGQM | Snl by the Gaussian Quadrature Method of Lavrenov (2001), adapted from TOMAWAC `(v)` | The `IQTPE <= 0` branch at the same call site; not replaced by the port. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| W3SNL2 / W3SNL3 / W3SNL4 / W3SNL5 | interface to exact interactions / multiple DIA for arbitrary depths / TSA / GKE (`CalcQRSNL`) `(v)` | The other Snl modules, out of scope. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| INSNL3 / EXPAND / EXPND2 | "Initialization for generalized multiple DIA routine"; W3SNL3's internal routines that "Expand spectrum" to "simplify indirect addressing" `(v)` (`w3snl3md.F90:644`, `:717`, `:788` at `03adda91`) | INSNL3 builds the quadruplet tables W3SNL3 reads per point. | [kokkos/port_report/W3SNL3_KOKKOS.md](../kokkos/port_report/W3SNL3_KOKKOS.md) |
| W3SRCEMD / W3SRCE | "Source term integration routine" `(v)`, `w3srcemd.F90:190` | The per-point driver that sums Sin + Snl + Sds + …, sub-steps dynamically and applies the limiter; the profile's top routine and the OpenACC target of Ikuyajolu et al. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| W3SRC0MD / W3SPR0 | "Mean wave parameter computation for case without input and dissipation" / "Calculate mean wave parameters." `(v)` `WW3-noaa/model/src/w3src0md.F90:15,81` at `03adda91` | The `ST0` package: no input and no whitecapping, only the mean energy, frequency and wavenumber (`EMEAN`, `FMEAN`, `WNMEAN`) and `AMAX` that `W3SRCE` needs for the other terms. | [kokkos/port_report/W3SPR0_KOKKOS.md](../kokkos/port_report/W3SPR0_KOKKOS.md) |
| W3SRC1MD: W3SPR1 / W3SIN1 / W3SDS1 | "Bundle WAM cycle 3 input and dissipation source terms with their defining parameters": mean parameters "(WAM-3)" / "Calculate diagonal of input source (actual source term put together in W3SRCE)" / "Calculate whitecapping source term and diagonal term of derivative" `(v)` `WW3-noaa/model/src/w3src1md.F90:15,87,255,432` at `03adda91` | The `ST1` package: input after Snyder et al. (1981) with u* from Wu's drag law, whitecapping after Komen, Hasselmann and Hasselmann (1984), doi:10.1175/1520-0485(1984)014<1271:OTEOAF>2.0.CO;2 `(v) Crossref, 2026-10-16`; the manual's `eqs/ST1.tex` cites both `(v)`. Upstream in `switch_USACE_1`. | [kokkos/port_report/W3SPR1_KOKKOS.md](../kokkos/port_report/W3SPR1_KOKKOS.md), [kokkos/port_report/W3SIN1_KOKKOS.md](../kokkos/port_report/W3SIN1_KOKKOS.md), [kokkos/port_report/W3SDS1_KOKKOS.md](../kokkos/port_report/W3SDS1_KOKKOS.md) |
| W3SRC2MD: W3SPR2 / W3SIN2 / W3SDS2 | "Tolman and Chalikov (1996) input and dissipation source terms": mean parameters "for the use in the source term routines (Tolman and Chalikov)" / "Calculate input source term" / "Calculate whitecapping source term and diagonal term of derivative" `(v)` `WW3-noaa/model/src/w3src2md.F90:16,125,308,582` at `03adda91` | The `ST2` package, doi:10.1175/1520-0485(1996)026<2497:STIATG>2.0.CO;2 `(v) Crossref, 2026-10-16`; NCEP's operational set `switch_NCEP_st2` pairs it with `STAB2` and `FLX3`. `W3SIN2` also returns `FPI`. | [kokkos/port_report/W3SPR2_KOKKOS.md](../kokkos/port_report/W3SPR2_KOKKOS.md), [kokkos/port_report/W3SIN2_KOKKOS.md](../kokkos/port_report/W3SIN2_KOKKOS.md), [kokkos/port_report/W3SDS2_KOKKOS.md](../kokkos/port_report/W3SDS2_KOKKOS.md) |
| INPTAB / W3BETA / BETATB | "Generate an interpolation table for the air-sea interaction parameter of Chalikov and Belevich (1993)" / "Calculate wind-wave interaction parameter beta", a function internal to `INPTAB` / the table itself, "Interpolation table" `(v)` `WW3-noaa/model/src/w3src2md.F90:847,1081,99,53` at `03adda91` | `BETATB(-NRSIGA:NRSIGA+1,NRDRAG+1)` over the nondimensional apparent frequency and the drag coefficient, interpolated bilinearly by `W3SIN2` (`:471-474`). Built once per process: `W3IOGR` calls `INPTAB` on the first `mod_def.ww3` read only (`FLINP`, `w3iogrmd.F90:1493`). Chalikov and Belevich (1993), doi:10.1007/BF00705377 `(v) Crossref, 2026-10-16`. | [kokkos/port_report/INPTAB_KOKKOS.md](../kokkos/port_report/INPTAB_KOKKOS.md), [kokkos/port_report/W3BETA_KOKKOS.md](../kokkos/port_report/W3BETA_KOKKOS.md) |
| W3SRC3MD: W3SPR3 / W3SIN3 / W3SDS3 | "The 'WAM4+' source terms based on P.A.E.M. Janssen's work, with extensions by him and by J.-R. Bidlot": mean parameters / "Calculate diagonal and input source term for WAM4+ approach" / "Calculate whitecapping source term and diagonal term of derivative" `(v)` `WW3-noaa/model/src/w3src3md.F90:30,134,384,1253` at `03adda91` | The `ST3` package; its input is the quasi-linear theory of Janssen (1991), doi:10.1175/1520-0485(1991)021<1631:QLTOWW>2.0.CO;2 `(v) Crossref, 2026-10-16`. `w3src4md.F90` has table routines of the same names (next rows). | [kokkos/port_report/W3SPR3_KOKKOS.md](../kokkos/port_report/W3SPR3_KOKKOS.md), [kokkos/port_report/W3SIN3_KOKKOS.md](../kokkos/port_report/W3SIN3_KOKKOS.md), [kokkos/port_report/W3SDS3_KOKKOS.md](../kokkos/port_report/W3SDS3_KOKKOS.md) |
| INSIN3 / TABU_STRESS / TABU_TAUHF / TAUT / TAUHFT (ST3) | "Initialization for source term routine", which calls the other two / "To generate the friction velocity table, TAUT(TAUW,U10)=SQRT(TAU)" / "Tabulation of the high-frequency wave-supported stress" `(v)` `WW3-noaa/model/src/w3src3md.F90:726,822,958` at `03adda91`; the tables `TAUT(0:ITAUMAX,0:JUMAX)` and `TAUHFT(0:IUSTAR,0:IALPHA)` at `:97,99` | ST3's versions, fixed-size module arrays filled when `W3IOGR` calls `INSIN3` (`w3iogrmd.F90:1532`). `w3src4md.F90` has routines of the same names, `TABU_STRESS` (`:1290`), `TABU_TAUHF` (`:1427`) and `TABU_TAUHF2` (`:1598`), with an allocatable `TAUT` (`:95`), so the ST3 reports carry the module in their name. | [kokkos/port_report/INSIN3_KOKKOS.md](../kokkos/port_report/INSIN3_KOKKOS.md), [kokkos/port_report/W3SRC3MD_TABU_STRESS_KOKKOS.md](../kokkos/port_report/W3SRC3MD_TABU_STRESS_KOKKOS.md), [kokkos/port_report/W3SRC3MD_TABU_TAUHF_KOKKOS.md](../kokkos/port_report/W3SRC3MD_TABU_TAUHF_KOKKOS.md); ST4's: [kokkos/port_report/TABU_STRESS_KOKKOS.md](../kokkos/port_report/TABU_STRESS_KOKKOS.md), [kokkos/port_report/TABU_TAUHF_KOKKOS.md](../kokkos/port_report/TABU_TAUHF_KOKKOS.md) |
| CALC_USTAR (ST3) | "Compute friction velocity based on wind speed U10", "based on Quasi-linear theory" `(v)` `WW3-noaa/model/src/w3src3md.F90:1135` at `03adda91` | Looks u* up in ST3's `TAUT`; ST4's `CALC_USTAR` (`w3src4md.F90:1849`) has the same name and arguments and is a different routine. | [kokkos/port_report/W3SRC3MD_CALC_USTAR_KOKKOS.md](../kokkos/port_report/W3SRC3MD_CALC_USTAR_KOKKOS.md); ST4's: [kokkos/port_report/CALC_USTAR_KOKKOS.md](../kokkos/port_report/CALC_USTAR_KOKKOS.md) |
| W3SRC4MD: W3SPR4 / W3SIN4 / W3SDS4 | "SHOM/Ifremer source terms" after Janssen and Ardhuin et al. (2009, 2010): mean parameters / "diagonal and input source term for WAM4+ approach" / "wave dissipation source term" `(v)` | The `ST4` package, the next port candidate. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| W3SRC6MD: W3SPR6 / W3SIN6 / W3SDS6 | observation-based input after Donelan et al. (2006) and dissipation after Babanin et al. (2010), Rogers et al. (2012) `(v)`; "Calculate mean wave parameters" / "Observation-based source term for wind input" / "for dissipation" `(v)` `WW3-noaa/model/src/w3src6md.F90:27,129,298,566` at `03adda91` | The `ST6` package (BYDRZ); as implemented in WW3 by Zieger et al. (2015), doi:10.1016/j.ocemod.2015.07.014; Donelan et al. (2006) doi:10.1175/JPO2933.1, Babanin et al. (2010) doi:10.1175/2009JPO4370.1, Rogers et al. (2012) doi:10.1175/JTECH-D-11-00092.1 `(v) Crossref, 2026-10-16`. | [kokkos/port_report/W3SPR6_KOKKOS.md](../kokkos/port_report/W3SPR6_KOKKOS.md), [kokkos/port_report/W3SDS6_KOKKOS.md](../kokkos/port_report/W3SDS6_KOKKOS.md) |
| LFACTOR / TAU_WAVE_ATMOS / TAUWINDS | private routines of `W3SRC6MD` called by `W3SIN6`: "Numerical approximation for the reduction factor LFACTOR(f) to reduce energy in the high-frequency part of the resolved part of the spectrum to meet the constraint on total stress (TAU)" / "Calculated the stress for the negative part of the input term, that is the stress from the waves to the atmosphere" / "Wind stress (tau) computation from wind-momentum-input", τ = g ρ_w ∫ Sin(f)/C(f) df `(v)` `WW3-noaa/model/src/w3src6md.F90:805,1157,1440` at `03adda91` | `LFACTOR` and `TAU_WAVE_ATMOS` extend the resolved spectrum to 10 Hz (`NK10Hz`) before integrating; `LFACTOR` reduces Sin(f) by `L(f)` until the total stress meets the constraint `TAU <= TAU_TOT`, `TAU_TOT = DAIR*USTAR**2`. | [kokkos/port_report/LFACTOR_KOKKOS.md](../kokkos/port_report/LFACTOR_KOKKOS.md), [kokkos/port_report/TAU_WAVE_ATMOS_KOKKOS.md](../kokkos/port_report/TAU_WAVE_ATMOS_KOKKOS.md), [kokkos/port_report/TAUWINDS_KOKKOS.md](../kokkos/port_report/TAUWINDS_KOKKOS.md) |
| IRANGE / RRANGE | "Generate a sequence of linear-spaced integer numbers" / the same, returning `REAL` (its header says "integer" too) `(v)` `WW3-noaa/model/src/w3src6md.F90:1342,1387`, `w3swldmd.F90:456` at `03adda91` | Index helpers: `IRANGE(1,NSPEC,NTH)` gives `IKN`, `RRANGE(1,NK10Hz,1)` gives `IK10Hz`. `W3SRC6MD` and `W3SWLDMD` each have a private `IRANGE`, hence the reports `W3SRC6MD_IRANGE` and `W3SWLDMD_IRANGE`. | [kokkos/port_report/W3SRC6MD_IRANGE_KOKKOS.md](../kokkos/port_report/W3SRC6MD_IRANGE_KOKKOS.md), [kokkos/port_report/W3SWLDMD_IRANGE_KOKKOS.md](../kokkos/port_report/W3SWLDMD_IRANGE_KOKKOS.md), [kokkos/port_report/RRANGE_KOKKOS.md](../kokkos/port_report/RRANGE_KOKKOS.md) |
| IKN | index vector `IRANGE(1,NSPEC,NTH)`, "such that e.g. SIG(1:NK) = SIG2(IKN)" `(v)` `WW3-noaa/model/src/w3src6md.F90:104,450-451` at `03adda91` | `ALLOCATABLE, SAVE`, allocated on the first call and never again: a module variable of `W3SRC6MD`, `THREADPRIVATE` under `OMPG`/`OMPH` (`:107`), and a local of each of `W3SWL4` and `W3SWL6` (`w3swldmd.F90:180,359`) without that attribute, the data race of `W3SWL6` under `OMPG` in [AGENTS.md](../AGENTS.md). A grid with another `NK` stops in `EXTCDE(2)`. | [kokkos/port_report/W3SWL6_KOKKOS.md](../kokkos/port_report/W3SWL6_KOKKOS.md) |
| NK10Hz / IK10Hz / SIG10Hz / DSII10Hz | the number of frequencies that extends the grid "up to f=10Hz" (`FRQMAX = 10.`), `NK10Hz = MAX(NK, CEILING(ALOG(FRQMAX/(SIG(1)/TPI))/ALOG(XFR))+1)`, and the module arrays of the extended grid: index, σ and band width `(v)` `WW3-noaa/model/src/w3src6md.F90:927,952-953,105` at `03adda91` | `NK10Hz` is recomputed per call in `LFACTOR` and `TAU_WAVE_ATMOS`; the three arrays are `SAVE` and `THREADPRIVATE`, filled from the first call's `SIG` and `DSII` and kept, so WW3 builds them once per process and thread, not per grid. | [kokkos/port_report/LFACTOR_KOKKOS.md](../kokkos/port_report/LFACTOR_KOKKOS.md), [kokkos/port_report/TAU_WAVE_ATMOS_KOKKOS.md](../kokkos/port_report/TAU_WAVE_ATMOS_KOKKOS.md) |
| W3SWLDMD (SWL): W3SWL4 / W3SWL6 | "Source term module for swell dissipation based on different physics that can be independently selected form the input and whitecapping dissipation terms" / `W3SWL4`'s header says only "FIXME" / "Turbulent dissipation of narrow-banded swell as described in Babanin (2011, Section 7.5)" `(v)` `WW3-noaa/model/src/w3swldmd.F90:18,93,264` at `03adda91` | No switch of its own: `ST6` builds it (`model/src/cmake/switches.json:258`). `W3SRCE` calls `W3SWL6` when `SWL6S6` (`w3srcemd.F90:1330-1334`); nothing in `model/src` calls `W3SWL4`, which switches between a turbulent and a laminar damping on an orbital Reynolds number. Babanin (2011), doi:10.1017/CBO9780511736162 `(v) Crossref, 2026-10-16`. | [kokkos/port_report/W3SWL4_KOKKOS.md](../kokkos/port_report/W3SWL4_KOKKOS.md), [kokkos/port_report/W3SWL6_KOKKOS.md](../kokkos/port_report/W3SWL6_KOKKOS.md) |
| SWL6S6 / SWL6B1 / SWL6CSTB1 | `W3GDATMD` fields of `W3SWL6`, set by `ww3_grid` from the namelist `&SWL6 SWLB1, CSTB1`: `SWL6S6 = SWLB1 > 0` turns the term on, `SWL6B1 = SWLB1` is the coefficient B1, `SWL6CSTB1` makes B1 "(constant)" or "(steepness dependent)" `(v)` `WW3-noaa/model/src/w3gdatmd.F90:919-922`, `w3gridmd.F90:1067,2328-2335` at `03adda91` | `W3SWL4` reads `SWL6B1` as its `FE`. | [kokkos/port_report/W3SWL6_KOKKOS.md](../kokkos/port_report/W3SWL6_KOKKOS.md) |
| W3SLN1, W3SBT1, W3SDB1, W3STR1, W3SIC1…5, W3REF1 | linear input / JONSWAP bottom friction / Battjes–Janssen breaking / LTA triads / ice source terms / shoreline reflection (`W3REF1MD`, whose routine is `W3SREF`) `(v)` module headers | The remaining per-point source-term routines, "trivial once `W3SRCE` exists" in the ranked list. | [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| W3SBT4 / INSBT4 / TABU_ERF, W3SIS1, WAVNU_LOCAL, WAVNU3 | "SHOWEX bottom friction with movable bed effects" and its tables / "Spectral reflection due to ice" / wavenumber and group velocity "from the improved Eckard's formula by Beji (2003)" `(v)` `WW3-noaa/model/src/w3sbt4md.F90:340`, `w3sis1md.F90:74`, `w3dispmd.F90:456` | Small routines of the switches `BT4`, `IS1` and of `W3DISPMD`, in Batch B of the NOAA translation plan. | [docs/NOAA_OPS_KOKKOS_PLAN_202610.md](NOAA_OPS_KOKKOS_PLAN_202610.md) |
| INFLD / SIG2WN / WND2SAT / TAIL_ID / TAILTYPE | `W3FLD1MD`'s "Initialization for w3fld1 (also used by w3fld2)" / the wavenumber from σ and depth with the full dispersion relation "if tanh(kh)<0.99, otherwise uses deep-water approximation", by Newton iteration / the "level of saturation spectrum to produce equivalent Cd as in wnd2z0m (for neutral 10m wind) tuned for method of Reichl et al. 2014" / `W3GDATMD`'s choice of tail level / the `&FLD1` and `&FLD2` namelist variable that sets it `(v)` `WW3-noaa/model/src/w3fld1md.F90:781,1174,1377`, `w3fld2md.F90:592`, `w3gdatmd.F90:1274`, `w3gridmd.F90:965-968,3227` at `03adda91` | The `FLD1`/`FLD2` stress packages. `TAIL_ID` 0 keeps the tail at the constant `TAIL_LEV`, 1 takes it from `WND2SAT` (`w3fld1md.F90:270-274`); `W3FLD2MD` has its own copy of `WND2SAT`. | [kokkos/port_report/INFLD_KOKKOS.md](../kokkos/port_report/INFLD_KOKKOS.md), [kokkos/port_report/SIG2WN_KOKKOS.md](../kokkos/port_report/SIG2WN_KOKKOS.md), [kokkos/port_report/W3FLD1MD_WND2SAT_KOKKOS.md](../kokkos/port_report/W3FLD1MD_WND2SAT_KOKKOS.md) |
| W3FLD2 / APPENDTAIL / CALC_FPI / HSTOT | the "Wind stress vector calculation from wave spectrum and n-meter wind speed vector" of `W3FLD2MD` (Donelan et al. 2012) / the routine of `W3FLD1MD` that attaches the saturation tail to its extended spectrum / `W3SRCE`'s equivalent peak frequency of the wind input / the significant wave height `4*sqrt(sum E dσ/cg)` of the last sub-step `(v)` `WW3-noaa/model/src/w3fld2md.F90:65`, `w3fld1md.F90:878`, `w3srcemd.F90:2428,1816-1847` at `03adda91` | The `FLD2` branch of `W3SRCE` (`w3srcemd.F90:2278-2301`): when `U10ABS` > 10 m/s and `HSTOT` > 0.5 m it replaces `USTAR`, `USTDIR` and `CHARN` by `W3FLD2`'s; otherwise `CHARN` = `FLDALPHA`. 11.8 % of the self time of the `ww3_ufs1.1` 5 degree case ([docs/log/2026-10-19-gfs-wave-switch.md](log/2026-10-19-gfs-wave-switch.md)); in the batched Kokkos `W3SRCE` since 2026-10-19. | [kokkos/port_report/W3FLD2_KOKKOS.md](../kokkos/port_report/W3FLD2_KOKKOS.md), [kokkos/port_report/APPENDTAIL_KOKKOS.md](../kokkos/port_report/APPENDTAIL_KOKKOS.md) |
| Df1f2theta / W3ADDIG | "the coupling coefficient between waves of frequencies f1 and f2 and an angle theta", "for the surface elevation variance", "See Okihiro et al. 1992" / the routine that computes "the second order spectrum, in particular for infragravity waves", with the "2nd order coupling coefficient (Biesel 1952, Hasselmann 1962)" `(v)` `WW3-noaa/model/src/w3gig1md.F90:60,146` at `03adda91` | The `IG1` module. `W3ADDIG` calls `Df1f2theta` (`:283`) and is called by `W3REF1` (`w3ref1md.F90:384`), `ww3_outp` and `ww3_ounp`. | [kokkos/port_report/DF1F2THETA_KOKKOS.md](../kokkos/port_report/DF1F2THETA_KOKKOS.md) |
| QFunc / VpFunc / VmFunc / UFunc / TFunc / ASymSmatTimVec | private functions of `W3GKEMD` (`GKE`, `NL5`): q = ω²/g, "q in K94 & J09" / "the second-order coefficient V^{(+)}_{1, 2, 3} of J09, which corresponds to U^{(3)}_{0, 1, 2} of K94" / V^{(-)}, U^{(1)} of K94 / "the intermediate quantity (i.e., U_{1, 2, 3, 4} in J09 ...) for the third-order coefficient" / that coefficient, `T_{1, 2, 3, 4}` / "the dot product of an antisymmetric CSR sparse matrix and a vector X", or of a symmetric one when `Symb = 1` `(v)` `WW3-noaa/model/src/w3gkemd.F90:58-59,148,234,275,319,358,400,983` at `03adda91` | K94 is Krasitskii (1994), *JFM* 272; J09 is Janssen (2009), *JFM* 637. `TFunc` calls the other four; `ASymSmatTimVec` is called at `:1872`. | [kokkos/port_report/QFUNC_KOKKOS.md](../kokkos/port_report/QFUNC_KOKKOS.md), [kokkos/port_report/UFUNC_KOKKOS.md](../kokkos/port_report/UFUNC_KOKKOS.md), [kokkos/port_report/ASYMSMATTIMVEC_KOKKOS.md](../kokkos/port_report/ASYMSMATTIMVEC_KOKKOS.md) |
| CSINH / CCOSH / CALC_ND | "Complex hyperbolic sin (sinh)" / "Complex hyperbolic cos (cosh)" of `W3SBT8MD`, the `BT8` "dissipation by viscous fluid mud using Dalrymple and Liu (1978)" / a routine of `W3SBT9MD` (`BT9`, fluid mud after Ng, 2000) whose header says only "NA": with kh = `KWAVE*H_WDEPTH`, it returns `ND = 2kh/SINH(2kh)*(0.5/H_WDEPTH - KWAVE/FAC3)`, `FAC3 = 2F/(1+F**2)`, `F = SND2/kh` `(v)` `WW3-noaa/model/src/w3sbt8md.F90:96,504,523`, `w3sbt9md.F90:571-590` at `03adda91` | `W3SBT8` calls the two complex functions (`w3sbt8md.F90:337-348`); `W3SBT9` calls `CALC_ND` for the rigid-bottom wave, `K_ROCK` and `ND_ROCK` (`w3sbt9md.F90:307`). | [kokkos/port_report/CSINH_KOKKOS.md](../kokkos/port_report/CSINH_KOKKOS.md), [kokkos/port_report/CCOSH_KOKKOS.md](../kokkos/port_report/CCOSH_KOKKOS.md), [kokkos/port_report/CALC_ND_KOKKOS.md](../kokkos/port_report/CALC_ND_KOKKOS.md) |
| DELTA / CGINIC3_CHENG / SMOOTH_K / IC3TABLE_CHENG / IC3PRECALC_CHENG | `W3SIC3MD` (`IC3`) helpers: "bin withs for any discretized function" / the group velocity "in ic3 model" by finite differences / the smoothing of the ice wavenumbers k_r, k_i "by linear interpolation", removing k_r in the mode-switch zone / "a table of wave nubmer, attenuation and group velocity for all ice thickness in deep water situation" / one column of that table `(v)` `WW3-noaa/model/src/w3sic3md.F90:1732,2420,2497,1962,2047` at `03adda91` | `W3WAVE` calls `IC3TABLE_CHENG` (`w3wavemd.F90:998`); `DELTA` is called only by `W3IC3WNCG_V1` (`w3sic3md.F90:827`), and its header says it "does not get used in update by S. Cheng". | [kokkos/port_report/IC3TABLE_CHENG_KOKKOS.md](../kokkos/port_report/IC3TABLE_CHENG_KOKKOS.md), [kokkos/port_report/SMOOTH_K_KOKKOS.md](../kokkos/port_report/SMOOTH_K_KOKKOS.md), [kokkos/port_report/DELTA_KOKKOS.md](../kokkos/port_report/DELTA_KOKKOS.md) |
| F_ZHAO_V1 / FUNC0_ZHAO / FUNC1_ZHAO / F_ZHAO_CHENG / DRFUN_DBLE_CHENG / DRFUN_QUAD_CHENG | the complex dispersion functions whose roots `IC3` seeks: `F_ZHAO_V1` returns `FUNC0_ZHAO` when `JUDGE` is 0, else `FUNC1_ZHAO` / `FUNC0_ZHAO`, "the difference between the left and right side of the dispersion relation", σ² − g·k·tanh(k·d) for open water, "called by the Muller method" / `FUNC1_ZHAO`, the ice-covered residual, whose purpose reads "<text here>" / `F_ZHAO_CHENG` returns `DRFUN_DBLE_CHENG` when `JUDGE > 0` and `DRFUN_QUAD_CHENG` when it is 0 `(v)` `WW3-noaa/model/src/w3sic3md.F90:1279,1372,1465,2713,2812,2967` at `03adda91` | Translated: `F_ZHAO_V1`, `FUNC0_ZHAO` and `F_ZHAO_CHENG`; `FUNC1_ZHAO` and the two `DRFUN` functions stay in Fortran. | [kokkos/port_report/F_ZHAO_V1_KOKKOS.md](../kokkos/port_report/F_ZHAO_V1_KOKKOS.md), [kokkos/port_report/FUNC0_ZHAO_KOKKOS.md](../kokkos/port_report/FUNC0_ZHAO_KOKKOS.md), [kokkos/port_report/F_ZHAO_CHENG_KOKKOS.md](../kokkos/port_report/F_ZHAO_CHENG_KOKKOS.md) |
| CMPLX_SINH / CMPLX_COSH / CMPLX_TANH2 / NR_CORR / KDPC | `W3SIC5MD` (`IC5`): "Custom written sinh function for complex inputs", because "for a number of compilers, the built-in function sinh, cosh and tanh do not support the complex inputs" / "Hand written cosh function for complex inputs" / "An alternate version of tanh to avoid overflow error", (1 − exp(−2x))/(1 + exp(−2x)) / "the corrected term in the Newton-Raphson root-finding method (Must use double precision)" / the kind of a double-precision complex, `KIND((1.0D0, 1.0D0))` `(v)` `WW3-noaa/model/src/w3sic5md.F90:1940,2050,2160,1602,143` at `03adda91` | `NR_CORR` calls the three functions (`:1735-1743`); each evaluates `EXP` of a `COMPLEX(8)`, which gfortran turns into calls of glibc's `cexp`. | [kokkos/port_report/CMPLX_SINH_KOKKOS.md](../kokkos/port_report/CMPLX_SINH_KOKKOS.md), [kokkos/port_report/CMPLX_COSH_KOKKOS.md](../kokkos/port_report/CMPLX_COSH_KOKKOS.md), [kokkos/port_report/CMPLX_TANH2_KOKKOS.md](../kokkos/port_report/CMPLX_TANH2_KOKKOS.md) |
| W3RPWNICE / FINDROOTS_NR / FUNCD_FVAL / FUNCD_FDERIV / IS2DISP | `W3SIS2MD` (`IS2`), all four with the header "NA": the wavenumber, damping and group velocity under a continuous ice sheet from the Robinson and Palmer (1990) dispersion relation, per frequency / the Newton-Raphson iteration for its complex root, `X = X0 - FVAL/FDERIV` / the residual `C5*k**5 + C1*k - ALP`, with `C5` the flexural rigidity over ρg, `C1 = 1 - ALP*DRAFT - iγ` and `ALP = σ²/g` / its derivative `5*C5*k**4 + C1` / the `&SIS2` namelist flag for that dispersion, `.FALSE.` by default `(v)` `WW3-noaa/model/src/w3sis2md.F90:1098-1187,1204-1301,1420,1523`, `w3gridmd.F90:1139-1140,2852,5456-5457` at `03adda91` | `W3SIS2` calls `W3RPWNICE` when `IS2DISP` is set (`w3sis2md.F90:868-869`), which calls `FINDROOTS_NR` twice per frequency, without and with the artificial viscosity `VISC_RP`. `FINDROOTS_NR` stops when `ABS(DX) <= 1E-9` and `ABS(FVAL) <= 1`, or after 299 steps; its "ROOT NOT CONVERGED" stop is unreachable, because the loop ends at `J = 300` and the test is `J > 300`. | [kokkos/port_report/W3RPWNICE_KOKKOS.md](../kokkos/port_report/W3RPWNICE_KOKKOS.md), [kokkos/port_report/FINDROOTS_NR_KOKKOS.md](../kokkos/port_report/FINDROOTS_NR_KOKKOS.md), [kokkos/port_report/FUNCD_FVAL_KOKKOS.md](../kokkos/port_report/FUNCD_FVAL_KOKKOS.md) |
| GAULEG / INSNLGQM | Gauss-Legendre abscissas and weights for `NPOIN` points, by Newton iteration from `COS(PI*(I-0.25)/(NPOIN+0.5))` to `EPS = 3.D-14` / "Preprocessing for nonlinear interactions (Xnl)" in the GQM form of `NL1` `(v)` `WW3-noaa/model/src/w3snl1md.F90:1310-1330,1502` at `03adda91` | `INSNLGQM` calls `GAULEG` once (`:1834`). | [kokkos/port_report/GAULEG_KOKKOS.md](../kokkos/port_report/GAULEG_KOKKOS.md) |
| wkfnc / cgfnc / INSNL4 / shloxr | `W3SNL4MD` (`NL4`, TSA): "the Wavenumber k (rad/m) as function of frequency 'f' (Hz) and depth 'dep' (m)", "Using what looks like a 'Pade approximation' of an inversion of the linear wave dispersion relation" / "the Group velocity Cg (m/s) as function of frequency 'f' (Hz), depth 'dep' (m) and phase speed 'cvel' (m/s)" / the routine that "reads look-up tables (generated by gridsetr) if file exists otherwise it must generate" them / a routine of the locus computation `(v)` `WW3-noaa/model/src/w3snl4md.F90:5286,5396,218,2006` at `03adda91` | `INSNL4` calls both functions (`:474-532`); `shloxr` calls `wkfnc` (`:2187`). | [kokkos/port_report/WKFNC_KOKKOS.md](../kokkos/port_report/WKFNC_KOKKOS.md), [kokkos/port_report/CGFNC_KOKKOS.md](../kokkos/port_report/CGFNC_KOKKOS.md) |
| HasNaN | "Check if the 2D array `ARR2D` contains NaN" `(v)` `WW3-noaa/model/src/w3snl5md.F90:884` at `03adda91` | `.TRUE.` unless every element lies within ±`HUGE`, so an infinity counts too (`:907-909`); called at `:389`. | [kokkos/port_report/HASNAN_KOKKOS.md](../kokkos/port_report/HASNAN_KOKKOS.md) |
| W3SNLS / EXPAND (W3SNLS) | "High-frequeny filter based on the nonlinear interactions for an uresolved quadruplet" / its contained routine that does "Expand spectrum to simplify indirect addressing" `(v)` `WW3-noaa/model/src/w3snlsmd.F90:131,597` at `03adda91` | The `NLS` smoother. Not `W3SNL3`'s `EXPAND`, which has the same name and purpose. | [kokkos/port_report/W3SNLSMD_EXPAND_KOKKOS.md](../kokkos/port_report/W3SNLSMD_EXPAND_KOKKOS.md) |
| SIGN_VSD_SEMI_IMPLICIT_WW3 / SIGN_VSD_PATANKAR_WW3 / optionCall / LSLOC | `W3SRCEMD`'s "Put source term in matrix same as done always" / "Put source term in matrix Patankar style (experimental)" / `W3GDATMD`'s selector, `optionCall = 3`, "take care all other options are basically wrong" / `W3PARALL`'s `LOGICAL, PARAMETER :: LSLOC = .true.` `(v)` `WW3-noaa/model/src/w3srcemd.F90:2559,2647`, `w3gdatmd.F90:1113`, `w3parall.F90:89` at `03adda91` | `W3SRCE` calls them only inside `IF (.not. LSLOC)` (`w3srcemd.F90:1717-1724`), so at the pin neither runs. | [kokkos/port_report/SIGN_VSD_SEMI_IMPLICIT_WW3_KOKKOS.md](../kokkos/port_report/SIGN_VSD_SEMI_IMPLICIT_WW3_KOKKOS.md), [kokkos/port_report/SIGN_VSD_PATANKAR_WW3_KOKKOS.md](../kokkos/port_report/SIGN_VSD_PATANKAR_WW3_KOKKOS.md) |
| UOST_SETGRID / UOST_SRCTRMCOMPUTE / UOST_SOURCETERM / SRCTRM / UOST_SOURCETERM_SETGRID / UOST_SOURCETERM_COMPUTE / COMPUTE_REDUCTION_PSI | `W3UOSTMD` (`UOST`): "Sets the current grid in the sourceterm object" / the public entry that calls `SRCTRM%COMPUTE` / the derived type, with the direction cosines, `GAMMAUP`, `GAMMADOWN` and the grid pointers / its "global singleton" / the method "to set the actual spatial and spectral grid" / the method for the "Computation of the source term" / "a reduction psi ... as a function of the wave age" `(v)` `WW3-noaa/model/src/w3uostmd.F90:231,298-343,75-93,96,606,1056,688` at `03adda91` | `W3INIT` and `W3WAVE` call `UOST_SETGRID` (`w3initmd.F90:545`, `w3wavemd.F90:700`); `W3SRCE` calls `UOST_SRCTRMCOMPUTE` (`w3srcemd.F90:1361`). | [kokkos/port_report/UOST_SRCTRMCOMPUTE_KOKKOS.md](../kokkos/port_report/UOST_SRCTRMCOMPUTE_KOKKOS.md), [kokkos/port_report/UOST_SOURCETERM_COMPUTE_KOKKOS.md](../kokkos/port_report/UOST_SOURCETERM_COMPUTE_KOKKOS.md), [kokkos/port_report/COMPUTE_REDUCTION_PSI_KOKKOS.md](../kokkos/port_report/COMPUTE_REDUCTION_PSI_KOKKOS.md) |
| RWPS / GLWU | the NWS Regional Wave Prediction System / NCEP's Great Lakes Wave Unstructured model, named by WW3's switch files `switch_NWS_rwps` and `switch_NCEP_glwu` `(v)` `WW3-noaa/model/bin/` ⚠ (the expansions are not written in those files) | Operational NOAA configurations whose switches (`PDLIB`, `IC4`, `REF1`, `TR1`; `NL3`) go beyond the lab switch. | [docs/NOAA_OPS_KOKKOS_PLAN_202610.md](NOAA_OPS_KOKKOS_PLAN_202610.md) |
| W3FLX2MD / W3FLX2 | "Flux/stress computations according Tolman and Chalikov (1996)" `(v)` | The `FLX2` friction-velocity routine, `ST2`'s companion. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| W3FLX1MD / W3FLX1 | "Flux/stress computations according to Wu (1980)" `(v)` `WW3-noaa/model/src/w3flx1md.F90:21,88` at `03adda91` | `CD = 0.001*(0.8+0.065*U10)`, then z0 and u* from it (`:186-188`); stops in `EXTCDE(1)` unless the wind is at 10 m. doi:10.1175/1520-0485(1980)010<0727:WSCOSS>2.0.CO;2 is Wu's 1980 paper `(v) Crossref, 2026-10-16`; that it is the one the header means is ⚠ (the header names no journal, and the manual's `eqs/ST1.tex` cites Wu 1982). Upstream with `ST1` in `switch_USACE_1`. | [kokkos/port_report/W3FLX1_KOKKOS.md](../kokkos/port_report/W3FLX1_KOKKOS.md) |
| W3FLX3MD / W3FLX3 | "FLux/stress computations according Tolman and Chalikov (1996). Cap on flux added compared to W3FLX2" `(v)` `WW3-noaa/model/src/w3flx3md.F90:23,95` at `03adda91` | The drag iteration of `W3FLX2`, then a cap: `MIN(CD_MAX, CD)` when `CAP_ID` is 0, `CD_MAX*TANH(CD/CD_MAX)` otherwise (`:232-235`). The stress of `switch_NCEP_st2`. | [kokkos/port_report/W3FLX3_KOKKOS.md](../kokkos/port_report/W3FLX3_KOKKOS.md) |
| W3FLX4MD / W3FLX4 | "Flux/stress computations according to Hwang (JTECH, 2011)", "J Atmos Ocean Tech 28(3) 436-443" `(v)` `WW3-noaa/model/src/w3flx4md.F90:27,105` at `03adda91` | `CD = FLX4A0*(8.058+0.967*U10-0.016*U10**2)*1E-4`, with u* held at `2.026*SQRT(FLX4A0)` m/s from U10 = 50.33 m/s up (`:210-215`). doi:10.1175/2010JTECHO812.1 `(v) Crossref, 2026-10-16`, volume, issue and pages as the header cites them. Upstream with `ST6` in `switch_NRL3`. | [kokkos/port_report/W3FLX4_KOKKOS.md](../kokkos/port_report/W3FLX4_KOKKOS.md) |
| W3FLX5MD / W3FLX5 | "Unified process to obtain friction velocity and drag when stresses are an input (from atmospheric model)" `(v)` `WW3-noaa/model/src/w3flx5md.F90:28,118` at `03adda91` | u*, z0, CD and the Charnock parameter from the atmospheric stress `TAUA` and the air density `RHOAIR`, for coupled runs. | [kokkos/port_report/W3FLX5_KOKKOS.md](../kokkos/port_report/W3FLX5_KOKKOS.md) |
| NITTIN / CINXSI / CD_MAX / CAP_ID / FLX4A0 | `W3GDATMD`'s flux parameters (structure `SFLP`): "Number of itterations for drag calc." / "Constant in parametric description" / "Cap on Cd." / "Type of cap used." / "Scaling value in parametric description" `(v)` `WW3-noaa/model/src/w3gdatmd.F90:348-356` at `03adda91` | The first two for `FLX2` and `FLX3`, the next two for `FLX3`, the last for `FLX4`; read from `mod_def.ww3` (`w3iogrmd.F90:1420,1434`); `FLX4A0` is the namelist's `CDFAC` (`w3gridmd.F90:1668`). | [kokkos/port_report/W3FLX2_KOKKOS.md](../kokkos/port_report/W3FLX2_KOKKOS.md), [kokkos/port_report/W3FLX3_KOKKOS.md](../kokkos/port_report/W3FLX3_KOKKOS.md), [kokkos/port_report/W3FLX4_KOKKOS.md](../kokkos/port_report/W3FLX4_KOKKOS.md) |
| EWN1 / DSIE / N1MAX | `W3DISPMD`'s dispersion table: "Wavenumber array" / "SI step" / "Actual maximum position in array" `(v)` `WW3-noaa/model/src/w3dispmd.F90:37-40,78-79` at `03adda91` | Filled by `DISTAB` (`:652-659`); `W3FLX2` and `W3FLX3` interpolate the peak wavenumber from it (`w3flx2md.F90:196-200`). | [kokkos/port_report/W3FLX2_KOKKOS.md](../kokkos/port_report/W3FLX2_KOKKOS.md), [kokkos/port_report/W3FLX3_KOKKOS.md](../kokkos/port_report/W3FLX3_KOKKOS.md) |
| FTE / FTF / FTWN | "Factor in tail integration energy" / "Id. frequency" / "Id. wavenumber" `(v)` `WW3-noaa/model/src/w3gdatmd.F90:266-268` at `03adda91` | Set by `ww3_grid` from the last bin, `FTE = 0.25*SIG(NK)*DTH*SIG(NK)`, `FTF = 0.20*DTH*SIG(NK)`, `FTWN = 0.20*SQRT(GRAV)*DTH*SIG(NK)` (`w3gridmd.F90:3509-3511`): the parametric tail beyond `NK` that the mean-parameter routines add, as in `EMEAN = SUM(EB) + (EB(NK)/DDEN(NK))*FTE` (`w3swldmd.F90:207`). | [kokkos/port_report/W3SPR1_KOKKOS.md](../kokkos/port_report/W3SPR1_KOKKOS.md), [kokkos/port_report/W3SWL4_KOKKOS.md](../kokkos/port_report/W3SWL4_KOKKOS.md) |
| FPI | "Input 'peak' frequency" `(v)` `WW3-noaa/model/src/w3src2md.F90:300,341` at `03adda91` | Returned by `W3SIN2` as `M0/M1`, moments of the positive wind input, or `XFR*SIG(NK)` when there is none (`:493-506`); `W3SPR2` makes it nondimensional, `FPISTR = MAX(0.008, FPI*UST/GRAV)` (`:280`), and `W3SDS2` reads it. | [kokkos/port_report/W3SIN2_KOKKOS.md](../kokkos/port_report/W3SIN2_KOKKOS.md), [kokkos/port_report/W3SPR2_KOKKOS.md](../kokkos/port_report/W3SPR2_KOKKOS.md), [kokkos/port_report/W3SDS2_KOKKOS.md](../kokkos/port_report/W3SDS2_KOKKOS.md) |
| W3PRO1MD / W3PRO2MD / W3PRO3MD | "first order propagation scheme" module (`PR1`) / "third order propagation scheme" modules (`PR2` / `PR3`) `(v)` `WW3-noaa/model/src/w3pro1md.F90:61`, `w3pro2md.F90:65` | Hold `W3XYP1`/`W3KTP1`, `W3XYP2`/`W3KTP2` and `W3XYP3`/`W3KTP3`. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| W3XYP1 / W3XYP2 / W3XYP3 | "Propagation in physical space for a given spectral component" `(v)` `WW3-noaa/model/src/w3pro1md.F90:328` | Spatial advection per spectral bin, the memory-bound bucket. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| W3MAP3 / W3MAPT | "Generate 'map' arrays for the ULTIMATE QUICKEST scheme" / the same "to combine GSE alleviation with obstructions" `(v)` `WW3-noaa/model/src/w3pro3md.F90:139,527` | The index maps `W3XYP3` and `W3KTP3` read, rebuilt by `W3WAVE` around `W3UTRN` when the sea mask or the obstructions change (`w3wavemd.F90:1463-1467`). | [docs/W3WAVE_SUPPORT_KOKKOS_PLAN_202610.md](W3WAVE_SUPPORT_KOKKOS_PLAN_202610.md) |
| W3MAP1 / W3MAP2 | "Generate 'map' arrays for the first order upstream scheme" / the same "for the ULTIMATE QUICKEST scheme" `(v)` `WW3-noaa/model/src/w3pro1md.F90:107,126`, `w3pro2md.F90:135,153` | The maps `W3XYP1`/`W3KTP1` (`FACVX`, `FACVY`, `IS0`, `IS2`) and `W3XYP2`/`W3KTP2` (`MAPTH2`, `MAPWN2`) read; not translated, so a shim copies them from the Fortran. | [kokkos/port_report/W3XYP1_KOKKOS.md](../kokkos/port_report/W3XYP1_KOKKOS.md), [kokkos/port_report/W3KTP2_KOKKOS.md](../kokkos/port_report/W3KTP2_KOKKOS.md) |
| W3XYPUG | "Propagation in physical space for a given spectral component" on an unstructured grid, explicit, without `PDLIB` `(v)` `WW3-noaa/model/src/w3profsmd.F90:69` | Calls `SETDEPTH`, then one of `W3XYPFSN2`, `W3XYPFSPSI2`, `W3XYPFSFCT2`, `W3XYPFSNIMP`; called from `w3wavemd.F90:1970,1973`. | [kokkos/port_report/W3XYPUG_KOKKOS.md](../kokkos/port_report/W3XYPUG_KOKKOS.md) |
| W3XYPFSN2 | `W3PROFSMD`'s explicit N-scheme (fluctuation splitting) for one spectral component on an unstructured grid without `PDLIB`: flux Jacobians per triangle, `ITER(IK,ITH)` sub-steps from the CFL condition, boundary values under `FLBPI` `(v)` `WW3/model/src/w3profsmd.F90:470-727`, read 2026-10-18 | Selected by `W3XYPUG` when `FSN` is true (`EXPFSN` in the grid namelist, as `ww3_tp2.6`); on Kokkos inside the batched `W3XYPUG` kernel (issue #196). | [kokkos/port_report/W3XYPFSN2_KOKKOS.md](../kokkos/port_report/W3XYPFSN2_KOKKOS.md) |
| W3KTP1 / W3KTP2 / W3KTP3 | "Propagation in spectral space" `(v)` `WW3-noaa/model/src/w3pro1md.F90:917` | Refraction and frequency shift per point over (θ, k). | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| W3UQCKMD / W3QCK1 / W3QCK2 / W3QCK3 (W3UQCK*) | "Portable ULTIMATE QUICKEST schemes": 1-D propagation on a regular grid / with variable spacing / with cell transparencies `(v)` | The `UQ` sweeps called by `W3XYP*`. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| W3WAVEMD / W3WAVE | "Run WAVEWATCH III for a given time interval" `(v)`, `w3wavemd.F90:229` | The main time loop: forcing update → propagation → source terms → output; slices `CG(1:NK,ISEA)` into `W3SRCE`. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| W3GATH / W3SCAT | "Gather spectral bin information into a propagation field array" / "Scatter data back to spectral storage after propagation" `(v)` | The MPI transposes between the point and spectral decompositions; the communication bucket of the profile. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| W3INITMD / W3INIT | "Initialize WAVEWATCH III" `(v)`, `w3initmd.F90:163` | Where the Kokkos runtime and DIA tables would be set up (after `W3IOGR('READ')` at line 735). | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| W3DIMW / W3DIMI | "Initialize an individual data grid at the proper dimensions" `(v)` `w3wdatmd.F90:342`, `w3idatmd.F90:434` | Allocate the wave state (`VA`, `WLV`, ...) and the input fields of model `IMOD`; hooks of the Kokkos `W3INIT`. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| W3IOPP | "Preprocessing of point output" `(v)` `w3iopomd.F90:242` | Locates the output points in the grid and sets `NOPTS`, `PTLOC`, `PTNME`; a hook of the Kokkos `W3INIT`. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| ITRACE | "(Re-) initialization for module version of STRACE" `(v)` `w3servmd.F90:96` | Sets the unit and count of the subroutine trace; a hook of the Kokkos `W3INIT`. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| WWDATE / WWTIME | "Get date from machine dependent routine" / "Get time from machine dependent routine" `(v)` `w3servmd.F90:681`, `:750` | The wall-clock date and time in the log header (format 900 of `W3INIT`). | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| SPATIAL_GRID / NVECTRI / COORDMAX | "Calculates triangle areas and reorders the triangles to have them oriented counterclockwise" / "Calculate cell tools: inward normal, angles and length of edges" / "Calculate first point and last point coordinates, and minimum and maximum edge length" `(v)` `w3triamd.F90:872`, `:984`, `:1227` | Unstructured-mesh geometry `W3INIT` builds after `W3IOGR` when `GTYPE = UNGTYPE`; hooks of the Kokkos `W3INIT`. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| W3FLGRDUPDT | "Updates the flags for output parameters based on the mod_def file" `(v)` `w3iogomd.F90:179` | Switches off the output fields whose frequency bounds `mod_def` does not set; called by `W3INIT` at `w3initmd.F90:780`. | [kokkos/port_report/W3FLGRDUPDT_KOKKOS.md](../kokkos/port_report/W3FLGRDUPDT_KOKKOS.md) |
| SET_UP_NSEAL_NSEALM | "Setup NSEAL, NSEALM in context of PDLIB" `(v)` `w3parall.F90:1030` | The local and maximum local sea-point counts; under `SHRD` both are `NSEA`. | [kokkos/port_report/SET_UP_NSEAL_NSEALM_KOKKOS.md](../kokkos/port_report/SET_UP_NSEAL_NSEALM_KOKKOS.md) |
| IAPPRO | "Processor numbers for propagation calc." `(v)` `w3adatmd.F90:280` | Set to 1 for every spectral bin by `W3INIT` (`w3initmd.F90:871`); the MPI sweeps that distribute it are under `W3_DIST`. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| NTPROC / NAPLOG / NAPERR / IOSTYP | "Number of processors", "Proc. dealing with log output", "Proc. dealing with error output", "Output data server type" `(v)` `w3odatmd.F90:101`, `:104`, `:106`, `:71` | `W3INIT` sets the counts to 1 under `SHRD` (`w3initmd.F90:562-565`); log lines are written only when `IAPROC = NAPLOG`. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| TOFRST / TONEXT / TOLAST / DTOUT | "Times for first output", "Times for next output", "Times for last output", "Output intervals" `(v)` `w3odatmd.F90:116-118`, `:123` | Integer dates and intervals per output type, which `W3INIT` builds from `ODAT` (`w3initmd.F90:1066-1246`). | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| TSTOUT / LPDLIB | "Flag for generation of test files" (a `.FALSE.` PARAMETER) / "Logical for using the PDLIB library" `(v)` `constants.F90:57`, `:102` | With `TSTOUT` false the test-file block of `W3INIT` is dead code; `W3INIT` sets `LPDLIB` false unless `W3_PDLIB` is compiled. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| CRITOS / FRACOS | `W3INIT`'s PARAMETER 15. and local: the percentage of processes reserved for output `(v)` `w3initmd.F90:129`, `:505`, `:622` | Warning 8002 when more than 15 % of the processes do output; 0 under `SHRD`. | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| MAPTST | `W3INIT`'s local copy of `MAPSTA`, then its dry-point flag map `(v)` `w3initmd.F90:501`, `:795-796`, `:1285` | Merges the restart `MAPSTA` with the grid's (`:1009-1016`) and carries the dry flag into `MAPST2` (`:1368`). | [kokkos/port_report/W3INIT_KOKKOS.md](../kokkos/port_report/W3INIT_KOKKOS.md) |
| W3MPII | "Perform initializations for MPI version of model. Data transpose only" `(v)` | MPI set-up in `w3initmd.F90`. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| MPIBUF / NSPLOC / GSTORE / SSTORE | the number of component buffers of the MPI exchange (`MPIBUF = 6`, `w3adatmd.F90:379`), the components this rank owns, and the gather and scatter buffers `GSTORE(NAPROC*NSEALM,MPIBUF)`, `SSTORE` of `W3MPIP` `(v)` `w3initmd.F90:1994-1996`, `:2036-2037` at `WW3@96892c95` | Why the Fortran's exchange moves one component at a time. `SSTORE` is not cleared between components (ADR-0020). | [docs/plans/2026-11-01-002-mpi-kokkos-plan.md](plans/2026-11-01-002-mpi-kokkos-plan.md) |
| W3MPIO | "Prepare MPI persistent communication needed for WAVEWATCH I/O routines" `(v)` `w3initmd.F90:2033-2034`, `:2045` at `03adda91` | Called only by `W3INIT` under `W3_MPI` (`w3initmd.F90:1561`); under `SHRD` it compiles to an empty subroutine, which is what the port reproduces. | [kokkos/port_report/W3MPIO_KOKKOS.md](../kokkos/port_report/W3MPIO_KOKKOS.md) |
| W3IOGRMD / W3IOGR | "Reading and writing of the model definition file" `(v)` | Reads `mod_def.ww3`; also calls `INSNL1` (`w3iogrmd.F90:1802`). | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| W3IOGOMD / W3OUTG / W3IOGO | "Gridded output of mean wave parameters": fill output arrays / read-write `out_grd.ww3` `(v)` | Integral parameters (`Hs`, `Tp`, …) from the spectrum; ranked #8 for the port. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| W3FLDTOIJ | "Returns the group/field (I/J) indices for a named output field" `(v)` `WW3-noaa/model/src/w3iogomd.F90:753,764-1188` at `03adda91` (C. Bunney) | Maps a namelist output name (`HS`, `DIR`, ...) to `FLG2D(I,J)`; called by `W3FLGRDFLAG`, `W3READFLGRD` and `w3ounfmetamd`. Only the first 6 characters count; `U1` and `U2` both give (10, 1). | [kokkos/port_report/W3FLDTOIJ_KOKKOS.md](../kokkos/port_report/W3FLDTOIJ_KOKKOS.md) |
| US3DF / USSPF | "freq. indices for 3D output" of the 3-D Stokes drift (`US3DF(3)`) and the Stokes drift partitions (`USSPF(2)`) of a grid `(v)` `WW3-noaa/model/src/w3gdatmd.F90:715,2311-2312` at `03adda91` | `W3FLDTOIJ` accepts the output names `USF` and `USP` only when `US3DF(1)` or `USSPF(1)` is at least 1. | [kokkos/port_report/W3FLDTOIJ_KOKKOS.md](../kokkos/port_report/W3FLDTOIJ_KOKKOS.md) |
| OFILES / IPASS1 / WRITE1 / FNMGRD | "Output in one or several files" / "Pass counter for file management, renamed to IPASS in routine" / "Write flag for file management, renamed to WRITE in routine" `(v)` `w3odatmd.F90:137`, `:145-148`; `FNMGRD`, the "GLOBAL PATH FOR USER DEFINED OUTPUT" of the gridded file `(v)` `w3odatmd.F90:339-340` | `OFILES(1)` = 1 makes `W3IOGO` write one `<YYYYMMDD.HHMMSS>.out_grd.<ext>` and a `log.` file per output time; `IPASS1` and `WRITE1` decide when it opens its unit and whether it writes or reads. `W3NOUT` sets `IPASS1` to 0 and leaves `WRITE1` undefined (`w3odatmd.F90:704`). | [kokkos/port_report/W3IOGO_KOKKOS.md](../kokkos/port_report/W3IOGO_KOKKOS.md) |
| INXOUT / NDSOG / IOTST / IDSTR / VEROGR | `W3IOGO`'s "Test string for read/write", "File unit number", "Test indictor for reading" (0 fields read, -1 past end of file) `(v)` `w3iogomd.F90:2450-2455`, and the "Gridded output file ID string" and "version number" `(v)` `w3iogomd.F90:93-94`, `'WAVEWATCH III GRID OUTPUT FILE'` and `'2019-10-04'` `(v)` `:160-162` | The arguments and the header strings of `out_grd.ww3`. | [kokkos/port_report/W3IOGO_KOKKOS.md](../kokkos/port_report/W3IOGO_KOKKOS.md) |
| MAPTMP / AUX1 / AUX2 / TIMETAG | `W3IOGO`'s locals: the packed map `MAPSTA + 8*MAPST2`, the two Cartesian components of a vector field, and the `YYYYMMDD.HHMMSS` string of `TIME` `(v)` `w3iogomd.F90:2563`, `:2573-2577`, `:2833`, `:2734` | `MAPTMP` is written with `IX` fastest, the transpose of its storage; `AUX1`/`AUX2` have the `NSEA` of the grid selected before the call. | [kokkos/port_report/W3IOGO_KOKKOS.md](../kokkos/port_report/W3IOGO_KOKKOS.md) |
| AFTER_ENDFILE / IOSTAT 5001 | libgfortran's state of a sequential unit after a READ met the end of the file, and the IOSTAT of the next READ on it (LIBERROR_OPTION_CONFLICT, [kokkos/port_report/W3FLDG_KOKKOS.md](../kokkos/port_report/W3FLDG_KOKKOS.md)); 5001 measured with gfortran 16.2 and WW3's flags, cleared by a REWIND `(v)` [kokkos/port_report/W3IOGO_KOKKOS.md](../kokkos/port_report/W3IOGO_KOKKOS.md) | A reader that calls `W3IOGO` again after `IOTST = -1` stops with exit 43; the port keeps the state in `W3IogoUnit`. | [kokkos/port_report/W3IOGO_KOKKOS.md](../kokkos/port_report/W3IOGO_KOKKOS.md) |
| W3IOPOMD / W3IOPO, W3IORSMD / W3IORS, W3IOBCMD / W3IOBC, W3IOTRMD / W3IOTR | point output / restart files / boundary conditions / track output read-write `(v)` | The I/O bucket (`w3io*`) of the profile. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| OFILES / FNMPNT | "Output in one or several files" `(v)` `w3odatmd.F90:137`; `FNMPNT`, `CHARACTER(LEN=256)`, default `'./'` (no header entry, `:341`) | `OFILES(2) = 1` makes `W3IOPO` write one `<YYYYMMDD>.<HHMMSS>.out_pnt.<ext>` per output time instead of one `out_pnt.<ext>`; `FNMPNT`, when not blank, replaces `FNMPRE` as the directory of the point output files. | [kokkos/port_report/W3IOPO_KOKKOS.md](../kokkos/port_report/W3IOPO_KOKKOS.md) |
| IPASS2 / IOTST | `IPASS2`, the pass counter of `OUTPTS(IMOD)%OUT2` that `W3IOPO` uses as `IPASS` (`w3iopomd.F90:2216`); `IOTST` "Test indictor for reading" `(v)` `w3iopomd.F90:2165-2167` | `W3IOPO` writes the header and point table when `IPASS2` is 1; `IOTST = -1` tells `ww3_outp` that the file has no further time. | [kokkos/port_report/W3IOPO_KOKKOS.md](../kokkos/port_report/W3IOPO_KOKKOS.md) |
| W3DMO2 | "Initialize an individual data storage for point output" `(v)` `w3odatmd.F90:984` | Allocates the point-output arrays of `OUTPTS(IMOD)%OUT2` with `NPT` points and sets `NOPTS = NPT`; a hook of the Kokkos `W3IOPP`. | [kokkos/port_report/W3IOPP_KOKKOS.md](../kokkos/port_report/W3IOPP_KOKKOS.md) |
| W3GRMP / GSU (T_GSU) | "Compute bilinear remapping for target point (xtin,ytin) from source grid associated with the input grid search utility object (GSU)"; `T_GSU` "Grid-search-utility type (opaque)" `(v)` `w3gsrumd.F90:2443-2444`, `:169` | Returns the four corner indices and weights of the cell holding a point; `W3IOPP` calls the `REAL(4)` specific `W3GRMP_R4`; a hook of the Kokkos `W3IOPP`. | [kokkos/port_report/W3IOPP_KOKKOS.md](../kokkos/port_report/W3IOPP_KOKKOS.md) |
| IS_IN_UNGRID | "Determine whether a point is inside or outside an unstructured grid, and returns index of triangle and interpolation weights" `(v)` `w3triamd.F90:1600-1601` | The unstructured-grid analogue of `W3GRMP`; a hook of the Kokkos `W3IOPP`. | [kokkos/port_report/W3IOPP_KOKKOS.md](../kokkos/port_report/W3IOPP_KOKKOS.md) |
| NOPTS / PTLOC / IPTINT / PTIFAC / PTNME / GRDID | "Number of output points" / "Output locations" / "(I,J)-indices of enclosing cell corner points" / "Interpolation weights" / "Name of output locations" / "Originating grid ID" `(v)` `w3odatmd.F90:166-190` | Fields of `OUTPTS(IMOD)%OUT2` that `W3IOPP` fills: `PTLOC(2,NPT)`, `IPTINT(2,4,NPT)`, `PTIFAC(4,NPT)`; `NOPTS` counts the accepted points. | [kokkos/port_report/W3IOPP_KOKKOS.md](../kokkos/port_report/W3IOPP_KOKKOS.md) |
| pnt_wght.<ext>.nc / out.pnt_wght.<ext>.nc | NetCDF point weight file, read and written by `W3IOPP` on an unstructured grid `(v)` `w3iopomd.F90:460-470`, `:638` | `W3IOPP` reads `PTLOC`, `PTNME`, `IPTINT`, `PTIFAC` from `pnt_wght.<ext>.nc` when it exists and otherwise writes them to `out.pnt_wght.<ext>.nc` (`IPTINT` stored as `NF90_FLOAT`); other grid types never use it. | [kokkos/port_report/W3IOPP_KOKKOS.md](../kokkos/port_report/W3IOPP_KOKKOS.md) |
| W3NESTUG / W3GFPT | "UGTYPE nesting initialization" / "Find point in grid, associated with the input grid-search-utility object (GSU), that is closest to the target point (xtin,ytin)" `(v)` `w3triamd.F90:2160`, `w3gsrumd.F90:1981-1982` | How `W3IOBC` maps each input boundary point of `nest.ww3` to a sea point (`ISBPI`): `W3NESTUG` on an unstructured grid, `W3GFPT` (through `W3GFPT_R4`, `DCIN=0.1`) otherwise; hooks of the Kokkos `W3IOBC`. | [kokkos/port_report/W3IOBC_KOKKOS.md](../kokkos/port_report/W3IOBC_KOKKOS.md) |
| W3CSPC | "Convert a set of spectra to a new spectral grid" `(v)` `w3cspcmd.F90:119`, `:143` | Called by `W3IOBC` when the spectral grid of `nest.ww3` differs from the model's (`SPCONV`); a hook of the Kokkos `W3IOBC`. | [kokkos/port_report/W3IOBC_KOKKOS.md](../kokkos/port_report/W3IOBC_KOKKOS.md) |
| NBI / NBI2 / NBO / NBO2 / NFBPO | "Number of input bound. points" / "Number of output bound. pts. per file" / "Number of files for output bound. data" `(v)` `w3odatmd.F90:232-236`, declared at `:411-412`; `NBI2` and `NBO2` have no description there: they count spectra, `NBI2` read with each time record of `nest.ww3` (`w3iobcmd.F90:564`), `NBO2` per output file (`:608`) | `NBO(0:9)` and `NBO2(0:9)` are cumulative over the files; a `nest<N>.ww3` header counts points with `NBO`, its time records count spectra with `NBO2`. | [kokkos/port_report/W3IOBC_KOKKOS.md](../kokkos/port_report/W3IOBC_KOKKOS.md) |
| IPBPI / ISBPI / RDBPI / XBPI / YBPI (and IPBPO, ISBPO, RDBPO, XBPO, YBPO) | "Interpolation data input b.p." / "Sea point counters for input b.p." / "Interpolation factors input b.p." / "Location of input boundary points"; the `O` arrays "Id. for output b.p." `(v)` `w3odatmd.F90:238-250` | Read from or written to the point record of the nest files by `W3IOBC`; the weights come from `ww3_grid`. | [kokkos/port_report/W3IOBC_KOKKOS.md](../kokkos/port_report/W3IOBC_KOKKOS.md) |
| ABPI0 / ABPIN / ABPOS | "Storage of spectra from which to interpolate b.d." / "Temporarily storage for output b.d." `(v)` `w3odatmd.F90:245-248` | `ABPI0(NSPEC,0:NBI2)` and `ABPIN` hold the input spectra of the previous and the current time record, filled by `W3IOBC` and interpolated in time by `W3UBPT`; `ABPOS(NSPEC,0:NBO2(NFBPO))` holds the output spectra `VA*SIG2/CG` before `W3IOBC` writes them. | [kokkos/port_report/W3IOBC_KOKKOS.md](../kokkos/port_report/W3IOBC_KOKKOS.md) |
| FILER / FILEW / FILED / SPCONV / FLBPI / NAPBPT | "Read/write flags for file management" / "Flag for change of spec. res." / "Flag for input of boundary data" / "Proc. dealing with boundary output" `(v)` `w3odatmd.F90:251-254`, `:111` | `FILER`, `FILEW`, `FILED` start `.TRUE.` (`:734-736`) and mark the first 'READ', 'WRITE' or 'DUMP' call of `W3IOBC`, which opens the file; `W3IOBC` clears `FLBPI` at the end of `nest.ww3`. | [kokkos/port_report/W3IOBC_KOKKOS.md](../kokkos/port_report/W3IOBC_KOKKOS.md) |
| nest1.ww3 .. nest9.ww3 | boundary output files, "nest1.FILEXT through nest9.FILEXT for up to 9 output files" `(v)` `w3iobcmd.F90:88-89` | Written by `W3IOBC('WRITE')` from `ww3_shel`, one per output file of `ww3_grid`, in the same format as `nest.ww3`. | [kokkos/port_report/W3IOBC_KOKKOS.md](../kokkos/port_report/W3IOBC_KOKKOS.md) |
| LRECL / NSIZE (W3IORS) | the record length in bytes of `restart.<ext>`, `MAX(4*NSPEC, 84)`, and the values per record, `LRECL/4` `(v)` `WW3-noaa/model/src/w3iorsmd.F90:459-462` at `03adda91` | `W3IORS` writes a stream file in fixed records of `LRECL` bytes at `POS = 1 + LRECL*(NREC-1)`; the 84-byte floor does not count the 800 bytes of `FLOGRR` in the header. | [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| RSTYPE | "Integer identifyng restart type" `(v)` `w3gdatmd.F90:148`; values 0 cold, 1 fetch-limited (WIND, FTCH), 2 full, 3 writing, 4 calm `(v)` `w3iorsmd.F90:578-586`, `:546`, `:610` | Set by `W3IORS` from the file's TYPE, or 4 when the file to read does not open (`LN1`); `W3INIT` acts on it. | [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| OARST / FLOGRR | `OARST`: "Add fields needed for OASIS coupling in restart" `(v)` `w3iorsmd.F90:68-69`; `FLOGRR`: "FLags for optional coupling restart (2D)" `(v)` `w3odatmd.F90:153` | `OARST` (set to `ANY(FLOGR)` by `ww3_shel.F90:1944`) makes a full restart carry the output fields that `FLOGRR(NOGRP,NGRPP)` selects, after the FPIS records and without `POS=`. | [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| NAPRST / IOSTYP / IFILE4 | "Proc. dealing with restart output" / "Output data server type" / "File number for output files" `(v)` `w3odatmd.F90:110`, `:71`, `:217` | `W3IORS` opens and writes the header only on NAPRST when `IOSTYP > 0`; `IFILE4 > 0` names the file `restartNNN.<ext>`. | [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| FPIS / USTDIR / ASF | "Input peak frequencies" / "Friction velocity direction" / "Stability correction factor" `(v)` `w3wdatmd.F90:89`, `:87-88` | Per-point fields of a full restart; a cold start sets `FPIS = DUMFPI` (`SIG(NK)` from `W3INIT`, `w3initmd.F90:978`) and `ASF = 1` (`w3iorsmd.F90:1482-1483`). | [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| W3DIMW | "Set dimensions of arrays" `(v)` `w3wdatmd.F90:100` (the `W3WDATMD` arrays `VA`, `WLV`, `ICE`, `UST`, ..., `w3wdatmd.F90:491`, `:561-573`) | Called by `W3IORS` when `.NOT.DINIT` (`w3iorsmd.F90:449-455`); a hook of the port. | [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| W3PARTMD / W3PART | "Spectral partitioning according to the watershed method" / "Interface to watershed partitioning routines" `(v)` | The wind-sea/swell partition behind `PHS`, `PTP`, `PDIR`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| PTSORT / PTNGHB / PT_FLD / PTMEAN | the routines W3PART calls: "sorts the image data in ascending order", "computes the nearest neighbors for each grid" point, "does incremental flooding of the image", "Compute mean parameters per partition" `(v)` (`w3partmd.F90` headers at `03adda91`) | The watershed algorithm's pieces; each is translated in its own header `kokkos/src/ww_kokkos/part_*.hpp`. | [kokkos/port_report/PT_FLD_KOKKOS.md](../kokkos/port_report/PT_FLD_KOKKOS.md) |
| PTMETH / PTFCUT / IHMAX / HSPMIN / WSMULT | W3ODATMD's partitioning settings: the method, 1 to 5, read from the namelist; the cutoff frequency of methods 4 and 5; "Number of discrete spectral levels"; "Minimum significant height per part."; "Multiplier for wind sea boundary." `(v)` (`w3partmd.F90:197-209`, `w3odatmd.F90:265-269`) | Per output set; `ww3_grid` sets `IHMAX = MAX(50, IHM)` and `HSPMIN = MAX(0.0001, HSPM)` (`w3gridmd.F90:3140-3141`). | [kokkos/port_report/W3PART_KOKKOS.md](../kokkos/port_report/W3PART_KOKKOS.md) |
| W3UPDTMD (W3UPDT*): W3UWND / W3UCUR / W3ULEV / W3UICE / W3UINI / W3UTRN | "Bundles all input updating routines": interpolate wind / current / water level / ice map / fetch-limited initial field / cell transparencies `(v)` | Forcing interpolation, cheap but the trigger of host→device copies. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| W3DZXY | "Calculate derivatives of a field" `(v)` `WW3-noaa/model/src/w3updtmd.F90:3225` | Gradients of a sea-point field on the rectilinear grid by centred differences, mapped by the grid metrics; in `w3updtmd.F90`, called by `W3WAVE`. | [docs/W3WAVE_SUPPORT_KOKKOS_PLAN_202610.md](W3WAVE_SUPPORT_KOKKOS_PLAN_202610.md) |
| W3GDATMD | "Define data structures to set up wave model grids and aliases to use individual grids transparently" `(v)` | Grid data: `NK`, `NTH`, `NSPEC`, `XFR`, `SIG(0:NK+1)`, `DTH`, the DIA constants `LAM`, `SNLC1`, `KDCON`, `KDMN`, `SNLS1..3`, `FACHFE`, `IQTPE`; the largest source of hidden global state. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| IMOD / IGRID | grid index: the argument of `W3INIT` and `W3SETG`, and `W3GDATMD`'s "Selected spatial grid, init. at -1" `(v)` `w3gdatmd.F90:119`, set by `W3SETG` (`:2278`) | `ww3_multi` runs several grids in one process; the Kokkos shim keeps one DIA context per grid, built at `W3INIT` with `IMOD` and selected at `W3SRCE` with `IGRID`. | [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) |
| W3NMOD / W3DIMS / W3SETG | "Set up the number of grids to be used" / "Initialize an individual spatial grid at the proper dimensions" / "Select one of the WAVEWATCH III grids / models" `(v)` `w3gdatmd.F90` | The pointer-swap idiom that retargets module-level `SIG`, `NK`, … per grid (`IMOD`). | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| GRIDS / SGRDS / MPARS / NGRIDS / NAUXGR | `W3GDATMD`'s per-model arrays of `GRID`, `SGRD` and `MPAR`, the "Number of grids, initialized at -1" and the "Auxiliary grids" count `(v)` `w3gdatmd.F90:116-118`, `:1091-1093` | Allocated `NLOW:NGRIDS` by `W3NMOD` with `NAUXGR = -NLOW` (`:1543-1547`), so models run from `-NAUXGR` to `NGRIDS` and 0 or negative numbers are auxiliary grids. | [kokkos/port_report/W3SETG_KOKKOS.md](../kokkos/port_report/W3SETG_KOKKOS.md) |
| ISGRD / IPARS | "Selected spectral grid, init. at -1" / "Selected num. and ph. pars, init. at -1" `(v)` `w3gdatmd.F90:120-121` | Set to `IMOD` with `IGRID` by `W3SETG` (`:2278-2280`), the only writer at the pin; the models the unconditional `SGRDS` and `MPARS` aliases name. | [kokkos/port_report/W3SETG_KOKKOS.md](../kokkos/port_report/W3SETG_KOKKOS.md) |
| GINIT / SINIT / PINIT | "Flag identifying grid initialization" (`GRID`, `SGRD`) / "Flag identifying initialization" (`MPAR`) `(v)` `w3gdatmd.F90:230`, `:287`, `:296` | Set `.FALSE.` by `W3NMOD` (`:1554-1557`), `.TRUE.` by `W3DIMX` (`:1816`) and `W3DIMS` (`:2108`); `W3SETG` re-points `MAPSTA` .. `GSU` only under `GINIT` (`:2434`) and `MAPWN` .. `DDEN2` only under `SINIT` (`:2518`). | [kokkos/port_report/W3SETG_KOKKOS.md](../kokkos/port_report/W3SETG_KOKKOS.md) |
| I10 | Fortran integer edit descriptor, width 10 `(v)` `w3gdatmd.F90:2884-2886` | Right-justified in ten characters; a value that needs more (e.g. -2147483647) prints ten asterisks, which `w3setg_message()` reproduces (checked against gfortran 16.2 output, 2026-10-16). | [kokkos/port_report/W3SETG_KOKKOS.md](../kokkos/port_report/W3SETG_KOKKOS.md) |
| W3ADATMD | "Define data structures to set up wave model auxiliary data for several models simultaneously" `(v)` | Holds `CG(0:NK+1,0:NSEA)`, `WN`, and the DIA tables `IP11..AF11`. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| W3NAUX / W3DIMA / W3SETA / W3DMNL | number of grids / dimension an auxiliary grid / select a grid / "Initialize an individual data grid at the proper dimensions (DIA)" `(v)` `w3adatmd.F90` | `W3DMNL` is the allocation `INSNL1` section 6 calls; `snl1_ref.F90` replaces it with the `ALLOCATE` it performs. | [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) |
| W3WDATMD (W3NDAT / W3SETW) | "wave model dynamic data": the spectra `VA` and `TIME` `(v)` | The model state proper. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| W3ODATMD (W3NOUT / W3SETO) | data structures for model output, including the unit numbers `NDSE`/`NDSO` `(v)` | Where `PATCH.md` imports `NDSE` from. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| W3IDATMD | "wave model input data for several models" `(v)` | Forcing input arrays. | — |
| CONSTANTS / constants.F90 | "Define some much-used constants for global use (all defined as PARAMETER)" `(v)` | `GRAV`, `PI`, `TPI`, `TPIINV`, `DWAT`, `DAIR`, `RADIUS`, … all default `REAL`. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| W3SERVMD / EXTCDE / STRACE | service routines: "Perform a program stop with an exit code" / "Keep track of entered subroutines" `(v)` | `EXTCDE(1)` is the abort the patched caller must issue on a shim error; `STRACE` is the `S`-switch tracer. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| STME21 | "Converts time to more readable string" `(v)` `WW3-noaa/model/src/w3timemd.F90:676` at `03adda91` | Called by `LFACTOR` (`w3src6md.F90:1047`) and, under `W3_T6`, by `W3SDS6` (`:757`), for a warning and test output only, so the port drops it. | [kokkos/port_report/LFACTOR_KOKKOS.md](../kokkos/port_report/LFACTOR_KOKKOS.md), [kokkos/port_report/W3SDS6_KOKKOS.md](../kokkos/port_report/W3SDS6_KOKKOS.md) |
| W3DISPMD / DISTAB / WAVNU1 / WAVNU2 / WAVNU3 | dispersion-relation routines: fill interpolation tables / "wavenumber and group velocity from the interpolation array" / "calculation of wavenumber K from a given angular frequency W and waterdepth H" by Newton on W² = g·k·tanh(k·h) / "from the improved Eckard's formula by Beji (2003)" `(v)` | How WW3 gets `WN` and `CG` from σ and depth. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| W3PROFSMD / w3profsmd_pdlib.F90 | "Propagation schemes for unstructured grids using fluctuation splitting" / its PDLIB, implicit version `(v)` | Unstructured propagation, deferred. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| PDLIB_W3XYPFSN2 / PDLIB_W3XYPFSPSI2 / PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK / CALCARRAY_JACOBI_VEC / APPLY_BOUNDARY_CONDITION_VA | routines of `w3profsmd_pdlib.F90` (gprof's module `pdlib_w3profsmd`): explicit N and PSI fluctuation-splitting advection / the implicit block Gauss-Seidel solver / the assembly of its sparse system / the open-boundary spectra `(v)` source read 2026-10-16, `WW3-noaa/model/src/w3profsmd_pdlib.F90:868,1202,5463,3531,5037` | The unstructured-grid propagation of NOAA's PDLIB configurations, batch A of the NOAA translation plan. | [docs/NOAA_OPS_KOKKOS_PLAN_202610.md](NOAA_OPS_KOKKOS_PLAN_202610.md) |
| PROP_REFRACTION_PR3 / PROP_FREQ_SHIFT_M2 / PROP_FREQ_SHIFT | routines of `W3PARALL` (`w3parall.F90`): refraction velocity in direction / frequency-shift velocity, method 2 / method 1, per node of an unstructured grid `(v)` source read 2026-10-16, `WW3-noaa/model/src/w3parall.F90:447,754,604` | Feed the spectral part of the PDLIB implicit scheme's matrix. | [docs/NOAA_OPS_KOKKOS_PLAN_202610.md](NOAA_OPS_KOKKOS_PLAN_202610.md) |
| SPARSKIT | Y. Saad's Fortran toolkit for sparse matrices; `W3PROFSMD` carries its MATVEC module ("Matrix-vector Mulitiplications and Triang. Solves"), its iterative solvers and its ILU preconditioners `(v)` `WW3-noaa/model/src/w3profsmd.F90:2825-2853,3907` at `03adda91` | One path is live: `W3XYPFSNIMP` factors its matrix with `ILU0` and solves it with `RUNRC` driving `BCGSTAB` (`:1220,1239`); most other routines of the copy have no caller in WW3. | [kokkos/port_report/RUNRC_KOKKOS.md](../kokkos/port_report/RUNRC_KOKKOS.md), [kokkos/port_report/AMUX_KOKKOS.md](../kokkos/port_report/AMUX_KOKKOS.md) |
| CSR / CSC / MSR / MSC / ELL / DIA format / JAD / VBR | SPARSKIT's sparse storage formats, as its MATVEC header names them: "Compressed Sparse Row", "Comp. Sparse Column", "Modified Sparse Row", "Modified Sparse Column", "Ellpack/Itpack", "Diagonal", "Jagged Diagonal", "variable block row" `(v)` `WW3-noaa/model/src/w3profsmd.F90:2833-2852,3214` at `03adda91` | CSR holds the values, their column indices and the row starts; the modified forms hold the diagonal apart, at the head of the arrays. The DIA format is a storage scheme, unrelated to the Discrete Interaction Approximation of `NL1`. | [kokkos/port_report/AMUXD_KOKKOS.md](../kokkos/port_report/AMUXD_KOKKOS.md), [kokkos/port_report/LDSOL_KOKKOS.md](../kokkos/port_report/LDSOL_KOKKOS.md) |
| AMUX / AMUXMS / ATMUX / ATMUXR / AMUXE / AMUXD / AMUXJ / VBRMV | SPARSKIT's matrix-vector products: "A times a vector" in CSR / in MSR / "Transp(A) times a vector" in CSR / the same for a rectangular A / A times a vector in ELL / in DIA / in JAD / "Sparse matrix-full vector product, in VBR format" `(v)` `WW3-noaa/model/src/w3profsmd.F90:2856,2903,2946,2996,3046,3095,3148,3203` at `03adda91` | All in `REAL*8`. `RUNRC` applies `AMUX` and `ATMUX` when the solver asks for them (`:3858,3861`) and `PGMRES` calls `AMUX`; the other six have no caller in WW3. | [kokkos/port_report/AMUX_KOKKOS.md](../kokkos/port_report/AMUX_KOKKOS.md), [kokkos/port_report/VBRMV_KOKKOS.md](../kokkos/port_report/VBRMV_KOKKOS.md) |
| LSOL / LDSOL / LSOLC / LDSOLC / LDSOLL / USOL / UDSOL / USOLC / UDSOLC | SPARSKIT's triangular solves: unit lower in CSR / lower in MSR / unit lower in CSC / lower in MSC / lower in MSR "with level scheduling" / unit upper in CSR / upper in MSR / unit upper in CSC / upper in MSC `(v)` `WW3-noaa/model/src/w3profsmd.F90:2844-2852,3258,3302,3346,3391,3439,3492,3536,3581,3626` at `03adda91` | The non-unit forms read a diagonal stored already inverted (`:3302`). None of the nine has a caller in WW3. | [kokkos/port_report/LSOL_KOKKOS.md](../kokkos/port_report/LSOL_KOKKOS.md), [kokkos/port_report/UDSOLC_KOKKOS.md](../kokkos/port_report/UDSOLC_KOKKOS.md) |
| ILU0 / ILUT / QSPLIT / LUSOL / LUTSOL | incomplete LU factorisation without fill-in, ILU(0) ⚠ (the routine has no header) / "incomplete LU factorization with dual truncation mechanism", a fill limit `lfil` and a drop threshold `droptol` / "a quick-sort split of a real array" by absolute value, used by `ILUT` / the forward and backward solve with the ILU factors / the same with their transposes `(v)` `WW3-noaa/model/src/w3profsmd.F90:4241,3897,3738,3673,3701` at `03adda91` | `W3XYPFSNIMP` calls `ILU0` (`:1220`) and `RUNRC` applies `LUSOL` and `LUTSOL` as the preconditioner (`:3864,3867`); `ILUT`, and with it `QSPLIT`, has no caller. | [kokkos/port_report/ILU0_KOKKOS.md](../kokkos/port_report/ILU0_KOKKOS.md), [kokkos/port_report/LUSOL_KOKKOS.md](../kokkos/port_report/LUSOL_KOKKOS.md), [kokkos/port_report/QSPLIT_KOKKOS.md](../kokkos/port_report/QSPLIT_KOKKOS.md) |
| BCGSTAB / RUNRC / BISINIT / BRKDN / STOPBIS / TIDYCG | "Bi Conjugate Gradient stabilized (BCGSTAB)" in reverse communication / the driver that runs a solver and performs the products and preconditioning steps it requests / "some common initializations for the iterative solvers" / "test whether alpha is zero or an abnormal number" / "function for determining the stopping criteria" / "Some common operations required before terminating the CG routines" `(v)` `WW3-noaa/model/src/w3profsmd.F90:2049,2054,3801,2630,2594,2503,2560` at `03adda91` | The linear solve of the implicit N scheme on an unstructured grid; `BCGSTAB` (`:2049-2370`) calls the four helpers. | [kokkos/port_report/RUNRC_KOKKOS.md](../kokkos/port_report/RUNRC_KOKKOS.md), [kokkos/port_report/BRKDN_KOKKOS.md](../kokkos/port_report/BRKDN_KOKKOS.md), [kokkos/port_report/TIDYCG_KOKKOS.md](../kokkos/port_report/TIDYCG_KOKKOS.md) |
| DDOT / DAXPY / DNRM2 / DLASSQ / PGMRES | BLAS and LAPACK kernels in `DOUBLE PRECISION`: "forms the dot product of two vectors" / "constant times a vector plus a vector", both "jack dongarra, linpack, 3/11/78" / "returns the euclidean norm of a vector" / a "LAPACK auxiliary routine (version 3.1)" for "the sum of squares" / SPARSKIT's preconditioned GMRES ⚠ (no header) `(v)` `WW3-noaa/model/src/w3profsmd.F90:4684,4712,4568,4638,4304` at `03adda91` | `DDOT` is called by `BCGSTAB`, `STOPBIS` and `MGSRO`; `DAXPY` and `DNRM2` only by `PGMRES`, which has no caller; nothing calls `DLASSQ`. | [kokkos/port_report/DDOT_KOKKOS.md](../kokkos/port_report/DDOT_KOKKOS.md), [kokkos/port_report/DNRM2_KOKKOS.md](../kokkos/port_report/DNRM2_KOKKOS.md), [kokkos/port_report/DLASSQ_KOKKOS.md](../kokkos/port_report/DLASSQ_KOKKOS.md) |
| GIVENS / IMPLU / UPPDIR | SPARSKIT solver helpers: "generates a Givens' rotation c, s" taking (x, y) to (sqrt(x**2 + y**2), 0) / "performs implicitly one step of the lu factorization of a banded hessenberg matrix" / "updates the conjugate directions p given the upper part of the banded upper triangular matrix u" `(v)` `WW3-noaa/model/src/w3profsmd.F90:2461,2372,2418` at `03adda91` | No caller in WW3. | [kokkos/port_report/GIVENS_KOKKOS.md](../kokkos/port_report/GIVENS_KOKKOS.md), [kokkos/port_report/IMPLU_KOKKOS.md](../kokkos/port_report/IMPLU_KOKKOS.md), [kokkos/port_report/UPPDIR_KOKKOS.md](../kokkos/port_report/UPPDIR_KOKKOS.md) |
| W3XYPFSNIMP / FSNIMP / IMPFSN | the implicit N fluctuation-splitting scheme of `W3PROFSMD` / its `W3GDATMD` flag / the `ww3_grid` variable of the `&UNST` namelist that sets it, `FSNIMP = IMPFSN` `(v)` `WW3-noaa/model/src/w3profsmd.F90:988,257-258`, `w3gdatmd.F90:1042`, `w3gridmd.F90:934,3725` at `03adda91` | The only caller of the SPARSKIT solve; under `PDLIB` the flag stops the run ("no function has been programmed yet", `w3profsmd_pdlib.F90:836-837`). | [kokkos/port_report/RUNRC_KOKKOS.md](../kokkos/port_report/RUNRC_KOKKOS.md) |
| SETDEPTH / IOBDP | `W3PROFSMD`'s routine that sets `IOBDP = 1`, then 0 at every node where the depth `DW` is below `DMIN + 1E-5` / `W3GDATMD`'s `INTEGER*1` wet/dry flag per node of an unstructured grid `(v)` `WW3-noaa/model/src/w3profsmd.F90:1601-1678`, `w3gdatmd.F90:775` at `03adda91` | Called by `W3XYPUG` (`w3profsmd.F90:202`). | [kokkos/port_report/SETDEPTH_KOKKOS.md](../kokkos/port_report/SETDEPTH_KOKKOS.md) |
| W3KRTN / SMCkUNO2 / SMCGtCrfr / CTMAX | SMC spectral propagation of one sea point: "Refraction and great-circle turning by spectral rotation" / the refraction shift of the spectrum in wavenumber by the UNO2 scheme / "Calculate great circle turning (GCT) and refraction" as a rotation in direction / `W3GDATMD`'s "Maximum CFL number for depth refr." `(v)` `WW3-noaa/model/src/w3psmcmd.F90:973,2821,2717`, `w3gdatmd.F90:191,670` at `03adda91` | `W3KRTN` calls `SMCkUNO2` when `FLCK` and `SMCGtCrfr` when `FLCTH`, swapping their order on odd and even steps (`w3psmcmd.F90:1250-1266`), and caps the current-induced rotation at `CTMAX` (`:1171-1175`). | [kokkos/port_report/SMCKUNO2_KOKKOS.md](../kokkos/port_report/SMCKUNO2_KOKKOS.md), [kokkos/port_report/SMCGTCRFR_KOKKOS.md](../kokkos/port_report/SMCGTCRFR_KOKKOS.md) |
| SMCxUNO2r / SMCyUNO2r / NRLv / IJKUFc / IJKVFc / IJKCel3 / CLATS / CLATF | "Calculate mid-flux values for x dimension" / "for y dimension" by the UNO2 scheme, the variants `W3PSMC` calls on a grid of one resolution level / "Number of refined levels for SMC grid" / the U-face and V-face arrays / `IJKCel(3,:)`, "duplicated for better performance" / cos(lat) at sea points / cos(lat) on V-faces `(v)` `WW3-noaa/model/src/w3psmcmd.F90:1551,1661,486-493,586`, `w3gdatmd.F90:163,657-664,684,690`, `w3iogrmd.F90:1051` at `03adda91` | The x and y sweeps of the SMC advection when `NRLv = 1` and `FUNO3` is off. | [kokkos/port_report/SMCXUNO2R_KOKKOS.md](../kokkos/port_report/SMCXUNO2R_KOKKOS.md), [kokkos/port_report/SMCYUNO2R_KOKKOS.md](../kokkos/port_report/SMCYUNO2R_KOKKOS.md) |
| W3S2XY_SMC / W3S2XY_SMCRG / W3S2XY_SMCRG_DIR / W3S2XY_SMCNN / W3S2XY_SMCNN_INT / MAPSTA_SMC / CALC_INTERP | SMC output on a regular grid: "Dispatches to regridding subroutine based on SMCOTYPE" / "Regrid SMC data onto a regular grid" by area weighting / the same through u/v components for a direction / "Fill regular grid using nearest SMC point data" / the same, "and interpolate" with local gradients / "Calculates a new MAPSTA using SMC grid cell averaging" / "the interpolation indices and weights for regridding an SMC grid to an arbitrary regular grid" `(v)` `WW3-noaa/model/src/w3smcomd.F90:816,359,438,711,762,518,622` at `03adda91` | `ww3_ounf` calls `MAPSTA_SMC` and `W3S2XY_SMC` (`ww3_ounf.F90:1170,1277`); `CALC_INTERP`, which calls `W3LLTOEQ` under `RTD` (`w3smcomd.F90:666`), has no caller. | [kokkos/port_report/W3S2XY_SMC_KOKKOS.md](../kokkos/port_report/W3S2XY_SMC_KOKKOS.md), [kokkos/port_report/MAPSTA_SMC_KOKKOS.md](../kokkos/port_report/MAPSTA_SMC_KOKKOS.md), [kokkos/port_report/CALC_INTERP_KOKKOS.md](../kokkos/port_report/CALC_INTERP_KOKKOS.md) |
| SMCOTYPE / COV / MAPSMC / SMCMASK / SMCIDX / NOVAL / NNIDX | `W3SMCOMD`'s output variables: "Type of SMC output: 1=seapoint grid of SMC cells; 2=regridding to regular grid; 3=interpolation to arbtrary grid; 4=nearest neighbour interpolation to arbitrary grid" / "Wet fraction (coverage) of cell" / "Regridded MAPSTA" / "Mask for type 1 output" / "Indices of SMC cells within output grid domain" / "Fill value for seapoints with no value" / "Nearest neighbour SMC point to regular grid" `(v)` `WW3-noaa/model/src/w3smcomd.F90:87-90,98-101,110,113` at `03adda91` | The state the routines above share. | [kokkos/port_report/W3S2XY_SMCRG_KOKKOS.md](../kokkos/port_report/W3S2XY_SMCRG_KOKKOS.md) |
| W3LLTOEQ / SMCGradn | "Calculates latitude and longitude on equatorial latitude-longitude (eq) grid used in regional models" / "Evaluate local gradient for sea points" of an SMC field `(v)` `WW3-noaa/model/src/w3servmd.F90:1415`, `w3psmcmd.F90:2341` at `03adda91` | Not translated; named by the SMC output port reports. | [kokkos/port_report/CALC_INTERP_KOKKOS.md](../kokkos/port_report/CALC_INTERP_KOKKOS.md), [kokkos/port_report/W3S2XY_SMCNN_INT_KOKKOS.md](../kokkos/port_report/W3S2XY_SMCNN_INT_KOKKOS.md) |
| ASTR / SETVUF_FAST / VUF / TIDE_SET_INDICES / TIDE_PREDICT / TIDE_PREDICT_ONLY | `W3TIDEMD`'s tidal routines: "five ephermides of the sun and moon" (mean longitudes of the sun, solar perigee, moon and lunar perigee, the negative longitude of the mean ascending node) "and their rates of change" / V, u, f "at time hr for all constituents" / V, u, f of one constituent / the constituent index tables `TIDE_INDEX2`, `TIDE_INDEXJ`, `TIDE_INDEXJK` / the series rebuilt from analysed amplitudes and phases with `VUF`'s nodal corrections, with residuals, their RMS and standard deviation / the same series without data or residuals `(v)` `WW3-noaa/model/src/w3tidemd.F90:910,531,1706,494,2513,2571` at `03adda91` | `ASTR` is called by `W3UPDTMD` (`w3updtmd.F90:368,2271`) and `TIDE_SET_INDICES` by `W3FLDSMD` (`w3fldsmd.F90:881`); `TIDE_PREDICT` and `TIDE_PREDICT_ONLY` have no caller in `model/src`. | [kokkos/port_report/ASTR_KOKKOS.md](../kokkos/port_report/ASTR_KOKKOS.md), [kokkos/port_report/TIDE_PREDICT_KOKKOS.md](../kokkos/port_report/TIDE_PREDICT_KOKKOS.md), [kokkos/port_report/TIDE_SET_INDICES_KOKKOS.md](../kokkos/port_report/TIDE_SET_INDICES_KOKKOS.md) |
| CALDATT / DPYTHAG / DSVBKSB | `W3TIDEMD`'s numerical helpers: Julian day number to day, month and year ("See numerical recipes 2nd ed. The order of month and day have been swapped!") / sqrt(a**2 + b**2) in double precision ⚠ (Numerical Recipes' `pythag` by its form; the source does not say) / SVD back-substitution, "(C) Copr. 1986-92 Numerical Recipes Software" `(v)` `WW3-noaa/model/src/w3tidemd.F90:1284,976,994-995` at `03adda91` | Called by `TIDE_WRITE_RESULTS` (`:163-164`), `DSVDCMP` (`:1175`) and `SVD` (`:1415`), for the least-squares tidal analysis. | [kokkos/port_report/CALDATT_KOKKOS.md](../kokkos/port_report/CALDATT_KOKKOS.md), [kokkos/port_report/DPYTHAG_KOKKOS.md](../kokkos/port_report/DPYTHAG_KOKKOS.md), [kokkos/port_report/DSVBKSB_KOKKOS.md](../kokkos/port_report/DSVBKSB_KOKKOS.md) |
| SECONDHH / VMIN_D / VPLUS_D | "Computation of second order harmonics and relevant tables for the altimeter corrections" (P.A.E.M. Janssen) / its two contained functions, which give the "nonlinear transfer coefficient for three wave interactions of deep-water waves in the ideal case of no current. (cf.Zakharov)" for the difference and the sum interaction `(v)` `WW3-noaa/model/src/w3iogomd.F90:4622,4777,4820` at `03adda91` | Called by `SKEWNESS` (`:4944`). `VPLUS_D`'s purpose text says "gravity-capillary waves" where its title says deep-water waves. | [kokkos/port_report/VMIN_D_KOKKOS.md](../kokkos/port_report/VMIN_D_KOKKOS.md), [kokkos/port_report/VPLUS_D_KOKKOS.md](../kokkos/port_report/VPLUS_D_KOKKOS.md) |
| W3PARALL / W3TRIAMD / W3GSRUMD / W3CSPCMD / W3FLDSMD / W3TIMEMD | parallel routines for the implicit solver / unstructured grid reader / grid search & regrid utilities / spectral-grid conversion / forcing field I/O / time utilities `(v)` | Supporting modules named in the H100 plan's repository map. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| W3GSUC / GSU_CREATE / T_GSU | "Create grid-search-utility object" `(v)` `w3gsrumd.F90:179`, the generic interface `:417-422` over four wrappers that call the internal `GSU_CREATE` (`:7354-7849`); `T_GSU` is the opaque handle `:325-328` | Builds the bucket-search object of a logically rectangular grid (closure, `LCLO`, `L360`, bounding box, `NBY` x `NBX` cell lists); `W3IOGR` reaches it for every structured grid through `W3GNTX` (`w3gdatmd.F90:3017`). Ported as `gsru_gsu_create.hpp`. | [kokkos/port_report/GSU_CREATE_KOKKOS.md](../kokkos/port_report/GSU_CREATE_KOKKOS.md) |
| W3NNSC / T_NNS | "Create nearest-neighbor-search object" `(v)` `w3gsrumd.F90:200`, `:6819-6879`; `T_NNS` `:366-373` | The index deltas of the `(2*NLVL+1)**2` neighbours, ring by ring; `GSU_CREATE` calls it twice (`:7482`/`:7484`, `:7829`). Not translated: a hook of the `GSU_CREATE` port. | [kokkos/port_report/GSU_CREATE_KOKKOS.md](../kokkos/port_report/GSU_CREATE_KOKKOS.md) |
| ICLO / ICLO_NONE / ICLO_GRDI / ICLO_GRDJ / ICLO_TRDL / ICLO_TRPL | the index-closure codes of `W3GSRUMD`, -1, 2, 3, 6, 8 `(v)` `w3gsrumd.F90:314-319` | `MOD(ICLO,2) = 0` closes the i index, `MOD(ICLO,3) = 0` the j index, `ICLO_TRPL` folds the row above `UBY` onto `UBX+LBX-i` (`:7529-7536`). `W3GNTX` passes the grid's `ICLOSE`. | [kokkos/port_report/GSU_CREATE_KOKKOS.md](../kokkos/port_report/GSU_CREATE_KOKKOS.md) |
| LCLO / L360 | "flag indicating longitudinal periodicity" / "flag indicating longitude range: T = [0:360], F = [-180:180]" `(v)` `w3gsrumd.F90:337-341` | `LCLO` is true for a spherical grid with any closure or with a cell crossing the 180 degree branch cut; it then forces the search domain to `[0,360]`. `L360` is `XMIN >= 0` after that (`:7608`). | [kokkos/port_report/GSU_CREATE_KOKKOS.md](../kokkos/port_report/GSU_CREATE_KOKKOS.md) |
| wm*md.F90 (WMESMFMD, WMSCRPMD, …) | `ww3_multi` counterparts: ESMF interface module, SCRIP remapping, … `(v)` | Dropped from the port's scope. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md) |
| VA, VS/VD, SPEC, VSNL/VDNL, CG1, WNMEAN, DEPTH, ISEA/JSEA, IMOD | storage array for spectra / source and diagonal / the point's spectrum inside `W3SRCE` / DIA outputs / `CG(1:NK,ISEA)` / mean wavenumber / depth / global and local sea-point index / grid number `(v)` `w3wdatmd.F90`, [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) | The variable names that appear in the patch hunks. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| regtests/ | WW3's 62 regression cases (`ww3_tp1.*`, `ww3_tp2.*`, `ww3_ts*`, `ww3_tc*`, `ww3_tic*`, `ww3_ta*`, `mww3_test_*`, `ww3_ufs*`) `(v)` [examples/README.md](../examples/README.md), `WW3/regtests/` | The best example collection there is; each has an `info` file and `input/`. | [examples/README.md](../examples/README.md) |
| ww3_tp1.1 | "one-dimensional propagation, full global propagation along the equator" `(v)` `WW3/regtests/ww3_tp1.1/info` | The ~30 s sanity regtest `just rt` runs by default; no source terms. | [README.md](../README.md) |
| ww3_tp2.2 | "two-dimensional propagation, propagation over half the globe" `(v)` | The standard "did my build work" test. | [examples/README.md](../examples/README.md) |
| ww3_tp2.5 | "two-dimensional propagation, Arctic region on polar stereographic grid" `(v)` | Named in `AGENTS_KOKKOS` as an L2 candidate family (`ww3_tp2.x`). | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| ww3_tp2.7 / ww3_tp2.17 | unstructured grid with reflection / unstructured grid, card-deck vs domain decomposition, explicit vs implicit `(v)` | The unstructured and open-boundary references. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md), [course/05-nesting.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/05-nesting.md) |
| ww3_ts1 | "source term integration in homogeneous conditions (1-point model)" `(v)` | The smallest regtest that exercises `W3SNL1`; the default of `just l2`. | [kokkos/tests/L2_replay.sh](../kokkos/tests/L2_replay.sh) |
| ww3_tc1 | "365_day and 360_day calendar" test with minimal homogeneous forcing `(v)` | Its `ww3_shel.nml` is the minimal example worth reading. | [examples/README.md](../examples/README.md) |
| ww3_ufs1.1 | "1deg global structured" UFS configuration `(v)` | The profiling target in `AGENTS_KOKKOS` §1.6. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| mww3_test_01…09 | multi-grid (`ww3_multi`) tests, e.g. "expanded status map (wetting and drying)" `(v)` | Reference material for two-way nesting. | [course/05-nesting.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/05-nesting.md) |
| regtests/unittests | five I/O unit-test programs run via CTest (since 2023) `(v)` `WW3/regtests/unittests/` | The only unit tests WW3 has. | [pubs/proposal/pt/05-justification.md](../pubs/proposal/pt/05-justification.md) |
| matrix.base | generator of the regression-matrix run script from a list of options `(v)` `WW3/regtests/bin/matrix.base` | Lists `rstrt_b4b`, `nth_b4b`, `npl_b4b` among its options. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| matrix.comp | "Compare output of matrix for two model versions" file by file with `cmp`/`diff` `(v)` `WW3/regtests/bin/matrix.comp` | Sorts cases into identical / non-identical; no tolerance anywhere. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| test.comp | "Compares output of two runs to check b4b reproducibility (i.e. for mpi, thread, restart) with the same version of the code" `(v)` `WW3/regtests/bin/test.comp` | The per-test comparator behind the `*_b4b` variants. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| rstrt_b4b / nth_b4b / npl_b4b | "Restart Reproducibility" / "Thread Reproducibility" / "MPI task Reproducibility" `(v)` `WW3/regtests/bin/matrix.base` | Matrix variants that run a case twice (restarted, different thread count, different rank count) and demand identical output. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| b4b | bit-for-bit `(v)` `WW3/regtests/bin/test.comp` | The reproducibility criterion of steps 1–2 of the ladder; "bit-identical" in the historical L1 column of `PORT_STATUS.md` means the same thing. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| develop / 7.14 | WW3's development branch and the version string of the pinned `WW3/` submodule `(v)` [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) | Where real work happens; the 6.07.1 release tarball is from 2019. "7.14" names no single source: `VERSION` reads 7.14 at NOAA-EMC/WW3 `3eb8161` (2023-06-08) and at `03adda91` (2026-10-05), and on every ref of `metocean/WW3` `(v)` read 2026-10-29. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| W3DIMX / W3DIMUG | "Initialize an individual spatial grid at the proper dimensions" `(v)` `w3gdatmd.F90:1585`, `:3123` | Allocate the spatial arrays of a grid (`MAPSTA`, `XGRD`, ...) and of an unstructured mesh (`TRIGP`, `IEN`, ...); hooks of the Kokkos `W3IOGR`. | [kokkos/port_report/W3IOGR_KOKKOS.md](../kokkos/port_report/W3IOGR_KOKKOS.md) |
| W3DMO5 | "Initialize an individual data storage for boundary data" `(v)` `w3odatmd.F90:1339` | Allocates the boundary-point arrays of output type 5; a hook of the Kokkos `W3IOGR`. | [kokkos/port_report/W3IOGR_KOKKOS.md](../kokkos/port_report/W3IOGR_KOKKOS.md) |
| W3GNTX | "Construct required spatial grid quantities for curvilinear grids" `(v)` `w3gdatmd.F90:2895` | Grid derivatives and metrics from `XGRD`/`YGRD`; a hook of the Kokkos `W3IOGR`. | [kokkos/port_report/W3IOGR_KOKKOS.md](../kokkos/port_report/W3IOGR_KOKKOS.md) |
| W3SETW / W3SETI / W3XETA | "Select one of the WAVEWATCH III grids / models" `(v)` `w3wdatmd.F90:654`, `w3idatmd.F90:820`; W3XETA "Reduced version of W3SETA" `(v)` `w3adatmd.F90:3112` | The `W3SETG` pointer swap for the wave and input modules, and a reduced `W3SETA`. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md), [kokkos/port_report/W3DIMA_KOKKOS.md](../kokkos/port_report/W3DIMA_KOKKOS.md) |
| WADAT / FL_ALL / D_ONLY / NSEALM | `W3ADATMD`'s per-model derived type, its "all arrays allocated" flag, `W3DIMA`'s data-only argument, and the largest number of sea points stored on one process `(v)` `w3adatmd.F90:384-570`, `:847` | `FL_ALL` is stored before `W3SETA` selects the model, a WW3 quirk the port keeps. | [kokkos/port_report/W3DIMA_KOKKOS.md](../kokkos/port_report/W3DIMA_KOKKOS.md) |
| SGRD / MPAR / SRCP | `W3GDATMD`'s spectral-grid type, per-model parameter type and its source-term parameter component `(v)` `w3gdatmd.F90:795-804`, `:1069-1087`, `:879-924` | The spectral arrays `W3DIMS` allocates, and the ST4 tables (`IKTAB`, `DCKI`, `QBI`, `SATINDICES`, `SATWEIGHTS`, `CUMULW`) sized by `NKHS`, `NKD`, `NDTAB` and `SDSNTH`. | [kokkos/port_report/W3DIMS_KOKKOS.md](../kokkos/port_report/W3DIMS_KOKKOS.md) |
| EXTIOF / EXTOPN | "Perform a program stop with an exit code when there are errors reading or writing a file" / "... opening a file" `(v)` `w3servmd.F90:822`, `:974` | WW3's I/O error exits, which call `EXTCDE`; the Kokkos translations return the exit code instead of stopping. | [kokkos/port_report/W3IOGR_KOKKOS.md](../kokkos/port_report/W3IOGR_KOKKOS.md), [kokkos/port_report/W3DIMS_KOKKOS.md](../kokkos/port_report/W3DIMS_KOKKOS.md) |
| DSEC21 / TICK21 | "Calculate the time difference in seconds between two times" / "Updates time information" `(v)` `w3timemd.F90:330`, `:83` | WW3's integer-date (`YYYYMMDD`, `HHMMSS`) arithmetic; hooks of the Kokkos `W3WAVE`. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md) |
| PRINT_MEMCHECK | "Write memory statistics if requested" `(v)` `w3servmd.F90:2501` | Memory log at a tagged point; a hook of the Kokkos `W3WAVE`. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md) |
| W3UTAU / W3URHO / W3UIC1 | "Interpolate atmosphere momentum fields to the given time", "Interpolate air density field to the given time", "Update ice thickness in the wave model" `(v)` `w3updtmd.F90:835`, `:2626`, `:1555` | Forcing updates in `W3WAVE` not translated yet; hooks of the Kokkos `W3WAVE`. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md) |
| W3UBPT | "Update spectra at the active boundary points" `(v)` `w3updtmd.F90:1329` | Hooks of the Kokkos `W3WAVE`. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md) |
| W3IOPE / W3IOSF / W3CPRT | "Extract point output data and store in output COMMONs", "Write partitioned spectral data to file", "Partitioning of spectra into fields for all grid points that are locally stored" `(v)` `w3iopomd.F90:873`, `w3iosfmd.F90:360`, `:109` | The output and boundary I/O `W3WAVE` calls; hooks of the Kokkos `W3WAVE`. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md) |
| ICPRT / DTPRT / FINSIZ | `W3ODATMD`'s partition table: `ICPRT(JSEA,1)` the number of partitions plus one of point `JSEA` (0 when skipped), `ICPRT(JSEA,2)` its first column of `DTPRT(DIMP,FINSIZ)`, which holds `XP(1:15,0:NP)` of every point one after the other; built by `W3CPRT`, read by `W3OUTG` section 6 and `W3IOSF` `(v)` `w3iosfmd.F90:221-326` | A few values per point and partition, against `NTH*NK` of the spectrum. | [kokkos/port_report/W3CPRT_KOKKOS.md](../kokkos/port_report/W3CPRT_KOKKOS.md) |
| MAPFS | the sea-point index of a grid point, `MAPFS(IY,IX)`; "Some array start at 0 because MAPFS(IY,IX)=0 for missing points" `(v)` `w3gdatmd.F90:1723`, `:1735` | `0` on land, so `W3IOPE` reads element 0 of the `(0:NSEA)` arrays for a land corner, with weight 0. | [kokkos/port_report/W3IOPE_KOKKOS.md](../kokkos/port_report/W3IOPE_KOKKOS.md) |
| LPDLIB | "Logical for using the PDLIB library" `(v)` `constants.F90:102` | A run-time flag, `.FALSE.` unless WW3 was built with `PDLIB` (`w3initmd.F90:642-645`); `W3IOPE` interpolates `ICEFO` with a different sum under it. | [kokkos/port_report/W3IOPE_KOKKOS.md](../kokkos/port_report/W3IOPE_KOKKOS.md) |
| SPPNT | "Point output buffer" `(v)` `w3adatmd.F90:306`, allocated `SPPNT(NTH,NK,4)` `:1451` | The four corner spectra `W3IOPE` copies from `A` (as `SP`) before interpolating them. | [kokkos/port_report/W3IOPE_KOKKOS.md](../kokkos/port_report/W3IOPE_KOKKOS.md) |
| IL / IW / II | "Number of land points in interpolation box for output point", "Id. water", "Id. ice" `(v)` `w3odatmd.F90:169-172` | Fields of `OUTPTS(IMOD)%OUT2` that `W3IOPE` counts from `MAPSTA` of the four corners. | [kokkos/port_report/W3IOPE_KOKKOS.md](../kokkos/port_report/W3IOPE_KOKKOS.md) |
| DPO / WAO / WDO / ASO / CAO / CDO / ICEO / ICEHO / ICEFO / SPCO | "Interpolated depths", "... wind speeds", "... wind directions", "... air-sea temp. diff.", "... current speeds", "... current directions", "... ice concentration", "... ice thickness", "... ice floe", "Output spectra" `(v)` `w3odatmd.F90:176-188` | Fields of `OUTPTS(IMOD)%OUT2` that `W3IOPE` fills at each output time; `SPCO(NSPEC,NPT)` is F(f,θ). | [kokkos/port_report/W3IOPE_KOKKOS.md](../kokkos/port_report/W3IOPE_KOKKOS.md) |
| W3CFLUG / UG_GRADIENTS | "Computes the max CFL number for output purposes" / "Calculate gradients at a point via its connection" `(v)` `w3profsmd.F90:274`, `w3triamd.F90:2021` | Unstructured-grid callees of `W3WAVE`; hooks. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md) |
| CALC_U3STOKES / CALC_WBT / SECONDHH | Stokes drift output parameters, "Estimate the dominant wave breaking probability b_T" (Babanin et al., 2001), "Computation of second order harmonics" `(v)` `w3iogomd.F90:4112`, `:4367`, `:4622` | Callees of `W3OUTG`; hooks or caller inputs of the Kokkos `W3OUTG`. `CALC_WBT` is not `CALC_WBTv2`. | [kokkos/port_report/W3OUTG_KOKKOS.md](../kokkos/port_report/W3OUTG_KOKKOS.md) |
| FLOLOC / FLPART | `W3OUTG`'s local output flags and the partitioned-output argument `(v)` `w3iogomd.F90:1201-2380` | Select which output groups `W3OUTG` computes. | [kokkos/port_report/W3OUTG_KOKKOS.md](../kokkos/port_report/W3OUTG_KOKKOS.md) |
| STEXU / STEYU / STEDU | Space-time extremes: the space and time extents and the duration of the window `(v)` `w3iogomd.F90:1694-1931` | Inputs to the space-time extreme wave heights in `W3OUTG`. | [kokkos/port_report/W3OUTG_KOKKOS.md](../kokkos/port_report/W3OUTG_KOKKOS.md) |
| GTYPE | grid type: `RLGTYPE` 1 rectilinear, `CLGTYPE` 2 curvilinear, `UNGTYPE` 3 unstructured, `SMCTYPE` 4 SMC `(v)` `w3gdatmd.F90:627` | Selects the grid branch in `W3IOGR` and `W3WAVE`. | [kokkos/port_report/W3IOGR_KOKKOS.md](../kokkos/port_report/W3IOGR_KOKKOS.md) |
| MAPST2 / MAPWN | "Second grid status map" / "Spectral maps" (MAPxx) `(v)` `w3gdatmd.F90:176`, `:262` | `W3ULEV` rebuilds `MAPST2` when points fall dry or wet, through its local `MAPDRY`. | [kokkos/port_report/W3ULEV_KOKKOS.md](../kokkos/port_report/W3ULEV_KOKKOS.md) |
| DSIP / FACHFA | "Frequency bandwidths (prop.) (rad)" / "Factor for tail" (FACHFx) `(v)` `w3gdatmd.F90:282`, `:273` | The band widths and the tail factor of the spectrum `W3ULEV` re-interpolates in wavenumber. | [kokkos/port_report/W3ULEV_KOKKOS.md](../kokkos/port_report/W3ULEV_KOKKOS.md) |
| TLEV / TLN | "Valid time for water levels" / "Time for water level field" `(v)` `w3wdatmd.F90:73`, `w3idatmd.F90:61` | The water-level times `W3ULEV` advances. | [kokkos/port_report/W3ULEV_KOKKOS.md](../kokkos/port_report/W3ULEV_KOKKOS.md) |
| KDMAX / RDKMIN | "Deep water cut-off for kd" and the band-width fraction the lowest wavenumber change must exceed `(v)` `w3updtmd.F90:2106`, `:2136`, values `4.` and `0.05` at `:2207` | `W3ULEV` updates a point's wavenumber grid only when both thresholds are passed. | [kokkos/port_report/W3ULEV_KOKKOS.md](../kokkos/port_report/W3ULEV_KOKKOS.md) |
| GET_JSEA_IBELONG | "Set belongings of jsea in context of pdlib" `(v)` `w3parall.F90:1265` | Maps a global sea point to the local index and whether this process owns it; already translated, called by the Kokkos `W3ULEV`. | [kokkos/port_report/W3ULEV_KOKKOS.md](../kokkos/port_report/W3ULEV_KOKKOS.md) |
| PDLIB_FIELD_VEC / DO_OUTPUT_EXCHANGES / GET_ARRAY_SIZE | "Provides parallel I/O in context of PDLIB" / "Do communication for PDLIB output" / "Estimate arrays size for communication" `(v)` `pdlib_field_vec.F90:20`, `:784`, `:53` | The PDLIB gather of the output fields of each process's nodes onto the output process, and the size of its exchange buffer. | [kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md](../kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md), [kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md](../kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md) |
| W3XDMA / AINIT2 | "Version of W3DIMX for extended ouput arrays only" and the `WADAT` flag it sets `(v)` `w3adatmd.F90:1522`, `:1537`, `:568`, set at `:2375` | Allocates the `X*` output arrays `DO_OUTPUT_EXCHANGES` gathers into; a hook of its port. | [kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md](../kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md) |
| NAPFLD / FLOUT / NRQGO | "Proc. dealing with raw field output" / "Output flags" / "Number of MPI handles W3IOGO" `(v)` `w3odatmd.F90:107`, `:124`, `:149` | Which process receives the gridded output, and when. | [kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md](../kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md) |
| FLOGRD / FLOGR2 / FLGRDALL | "FLags for output fields" / "FLags for coupling fields" `(v)` `w3odatmd.F90:151-152`; `FLGRDALL` is their `.OR.`, a local `(v)` `pdlib_field_vec.F90:107` | Select which fields are exchanged and counted. | [kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md](../kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md) |
| NOGRP / NGRPP / NOEXTR | "Number of output field groups" / "Max numb of parameters per output group" / "Number of extra (user available)" fields `(v)` `w3odatmd.F90:72-76` | The extents of the output flag arrays (10, 20 and 2). | [kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md](../kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md) |
| E3DF / P2MSF | "freq. indices for 3D output" `(v)` `w3gdatmd.F90:715` | The frequency ranges of the 3-D spectral output fields and of `P2SMS`. | [kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md](../kokkos/port_report/GET_ARRAY_SIZE_KOKKOS.md) |
| INIT_GET_ISEA | "Set ISEA for all schemes" `(v)` `w3parall.F90:1396` | The local-to-global sea index; already translated, called by the Kokkos `DO_OUTPUT_EXCHANGES`. | [kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md](../kokkos/port_report/DO_OUTPUT_EXCHANGES_KOKKOS.md) |
| BLOCK_SOLVER_INIT | "Initialization of the block solver" `(v)` `w3profsmd_pdlib.F90:6752`, `:6766` | Builds the neighbour lists of the PDLIB block-implicit solver and, under `FSTOTALIMP` with `B_JGS_USE_JACOBI`, calls `JACOBI_INIT`. | [kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md](../kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md) |
| POS_TRICK / ListISPprevDir / ListISPnextDir / ListISPprevFreq / ListISPnextFreq | `INTEGER POS_TRICK(3,2)`, the other two corners of a triangle, and the `W3PARALL` lists of each spectral component's neighbours in direction and frequency `(v)` `w3profsmd_pdlib.F90:129`, `w3parall.F90:86-87` | Allocated by `BLOCK_SOLVER_INIT`; nothing frees the lists, so a second call ends in `PDLIB_ABORT(8)`. | [kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md](../kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md) |
| FSTOTALIMP / B_JGS_USE_JACOBI | the fully implicit unstructured scheme flag (namelist `IMPTOTAL`) and the Jacobi choice of the block solver (namelist `JGS_USE_JACOBI`) `(v)` `w3gdatmd.F90:1043`, `:1056` | Select the solver set-up `BLOCK_SOLVER_INIT` does. | [kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md](../kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md) |
| PDLIB_ABORT | `SUBROUTINE PDLIB_ABORT(istat)`, which prints `istat` and calls `yowerr`'s `abort`, ending in `STOP` `(v)` `PDLIB/yowfunction.F90:47-53`, `PDLIB/yowerr.F90:159` | The PDLIB ports return its `istat` as their exit code. | [kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md](../kokkos/port_report/BLOCK_SOLVER_INIT_KOKKOS.md) |
| DEALLOCATE_PDLIB_GLOBAL | releases 19 unstructured-grid arrays of `GRIDS(IMOD)` `(v)` `w3profsmd_pdlib.F90:7345`, `:7415-7437`; its header's "Init jacobi solver" (`:7359`) is copied from the next routine and does not describe it | Called once by `W3INIT`; the port returns exit 2, as gfortran does, at the first unallocated array. | [kokkos/port_report/DEALLOCATE_PDLIB_GLOBAL_KOKKOS.md](../kokkos/port_report/DEALLOCATE_PDLIB_GLOBAL_KOKKOS.md) |
| GUGINIT / AREA_SI | the `GRID` flag that the unstructured-grid arrays are allocated, and "Define optimized connection arrays (points and triangles) for spatial propagation schemes" `(v)` `w3gdatmd.F90:710`, `w3triamd.F90:1315`, `:1330` | `DEALLOCATE_PDLIB_GLOBAL` leaves `GUGINIT` set; `AREA_SI` re-allocates `JAA`, `IAA` and `POSI`. | [kokkos/port_report/DEALLOCATE_PDLIB_GLOBAL_KOKKOS.md](../kokkos/port_report/DEALLOCATE_PDLIB_GLOBAL_KOKKOS.md) |
| JACOBI_INIT | "Init jacobi solver" `(v)` `w3profsmd_pdlib.F90:7515`, `:7529` | Allocates the Jacobi solver's arrays; called by `BLOCK_SOLVER_INIT`; the port returns `PDLIB_ABORT`'s istat (9 to 12). | [kokkos/port_report/JACOBI_INIT_KOKKOS.md](../kokkos/port_report/JACOBI_INIT_KOKKOS.md) |
| ASPAR_JAC / B_JAC / CAD_THE / CAS_SIG / CWNB_SIG_M2 / U_JAC / ASPAR_DIAG_ALL | the `REAL, ALLOCATABLE` work arrays of the PDLIB Jacobi solver `(v)` `w3profsmd_pdlib.F90:114-117` | Allocated by `JACOBI_INIT`; `ASPAR_DIAG_ALL` only when `IMEM = 2`. | [kokkos/port_report/JACOBI_INIT_KOKKOS.md](../kokkos/port_report/JACOBI_INIT_KOKKOS.md) |
| FreqShiftMethod / IMEM | `INTEGER :: FreqShiftMethod = 2` and `INTEGER, PARAMETER :: IMEM = 1` `(v)` `w3profsmd_pdlib.F90:125`, `w3parall.F90:90` | Select which Jacobi arrays `JACOBI_INIT` allocates; with `IMEM = 1` gfortran removes the `ASPAR_DIAG_ALL` branch. | [kokkos/port_report/JACOBI_INIT_KOKKOS.md](../kokkos/port_report/JACOBI_INIT_KOKKOS.md) |
| PDLIB_NNZ / B_JGS_BLOCK_GAUSS_SEIDEL | the PDLIB matrix's non-zero count, and the block Gauss-Seidel choice of the solver (namelist `JGS_BLOCK_GAUSS_SEIDEL`) `(v)` `PDLIB/yownodepool.F90:90`, `w3gdatmd.F90:1057` | Extents and conditions of `JACOBI_INIT`'s allocations. | [kokkos/port_report/JACOBI_INIT_KOKKOS.md](../kokkos/port_report/JACOBI_INIT_KOKKOS.md) |
| PDLIB_IOBP_INIT | builds each process's boundary flags from the global ones `(v)` `w3profsmd_pdlib.F90:514-624`; its header's "Init mapsta part for pdlib" is copied from `PDLIB_MAPSTA_INIT` and does not describe it | Called by `W3INIT` (`w3initmd.F90:923`); the port returns `PDLIB_ABORT`'s istat (7, 8, 9) or gfortran's exit 2. | [kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md) |
| IOBP / IOBPD / IOBPA (and their `_LOC` copies) | `INTEGER*2` boundary-node type and the `INTEGER*1` per-direction and active-boundary flags, global and per local PDLIB node `(v)` `w3gdatmd.F90:774-775`, `:759-762` | The unstructured-grid boundary flags `PDLIB_IOBP_INIT` copies to the local nodes. | [kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md) |
| IOBDP_LOC | `INTEGER*1` wet/dry depth flag per local PDLIB node `(v)` `w3gdatmd.F90:761` | The per-process copy of `IOBDP`. | [kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md) |
| npa / iplg | the number of local plus ghost nodes of a process and the local-to-global node map `(v)` `PDLIB/yownodepool.F90:99`, `:116` | PDLIB's decomposition, read by every per-process loop. | [kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md) |
| SET_IOBPA_PDLIB | sets `IOBPA_LOC` at active boundary nodes `(v)` `w3profsmd_pdlib.F90:6978-7061`; its header's "Set depth pointer" is copied from `SET_IOBDP_PDLIB` | Called at the end of `PDLIB_IOBP_INIT` and again by `W3INIT` (`w3initmd.F90:924`); a hook of the port. | [kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_IOBP_INIT_KOKKOS.md), [kokkos/port_report/SET_IOBPA_PDLIB_KOKKOS.md](../kokkos/port_report/SET_IOBPA_PDLIB_KOKKOS.md) |
| PDLIB_INIT | "Init pdlib part" `(v)` `w3profsmd_pdlib.F90:143-399` | Calls the PDLIB library to decompose the unstructured mesh, then builds the per-process sea-point maps; the port returns `PDLIB_ABORT`'s istat or a code for gfortran's stops. | [kokkos/port_report/PDLIB_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_INIT_KOKKOS.md) |
| PDLIB_NSEAL / PDLIB_NSEALM / JX_TO_JSEA / ISEA_TO_JSEA | the local and largest local sea-point counts of PDLIB and its node-to-sea-point maps `(v)` `w3parall.F90:82-83` | Built by `PDLIB_INIT`. | [kokkos/port_report/PDLIB_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_INIT_KOKKOS.md) |
| COFRM4 / IS0_pdlib / FSGEOADVECT | `REAL COFRM4(:)`, `INTEGER IS0_pdlib(:)` and the geographic-advection flag of `W3PROFSMD_PDLIB` `(v)` `w3profsmd_pdlib.F90:118`, `:124`, `:126` | `PDLIB_INIT` computes `COFRM4` as `COEF4*GRAV/(SIG/TPI)**4` and the `IS0_pdlib` stride table. | [kokkos/port_report/PDLIB_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_INIT_KOKKOS.md) |
| initFromGridDim / ComputeListNP_ListNPA_ListIPLG | the PDLIB library's mesh decomposition entry and its node-list builder `(v)` `PDLIB/yowpdlibmain.F90:65`, `PDLIB/yowfunction.F90:198` | Under `switch_PDLIB` the partition is SCOTCH's ParMETIS interface (`PDLIB/yowpdlibmain.F90:679`); hooks of the port. | [kokkos/port_report/PDLIB_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_INIT_KOKKOS.md) |
| SET_IOBDP_PDLIB | "Set depth pointer" `(v)` `w3profsmd_pdlib.F90:6890`: sets `IOBDP_LOC` to 1 at local nodes whose depth `DW` reaches `DMIN` plus `10E-6`, compared in double | Called by `W3INIT` (`w3initmd.F90:1456-1460`) and `W3ULEV` (`w3updtmd.F90:2579-2581`); it indexes `DW` by global node, which assumes every mesh node is a sea point. | [kokkos/port_report/SET_IOBDP_PDLIB_KOKKOS.md](../kokkos/port_report/SET_IOBDP_PDLIB_KOKKOS.md) |
| PDLIB_W3XYPUG_BLOCK_IMPLICIT | the driver of PDLIB's block-implicit propagation `(v)` `w3profsmd_pdlib.F90:2742-2813` | Calls `PDLIB_JACOBI_GAUSS_SEIDEL_BLOCK` under `B_JGS_USE_JACOBI`, otherwise writes a message and stops; `W3WAVE` passes it `FACX` twice (`w3wavemd.F90:1922`). | [kokkos/port_report/PDLIB_W3XYPUG_BLOCK_IMPLICIT_KOKKOS.md](../kokkos/port_report/PDLIB_W3XYPUG_BLOCK_IMPLICIT_KOKKOS.md) |
| PDLIB_MAPSTA_INIT | "Init mapsta part for pdlib" `(v)` `w3profsmd_pdlib.F90:401-512` | Builds each process's status map `MAPSTA_LOC` and the list `INDEX_MAP` of its nodes with `MAPSTA < 1`; called by `W3INIT` (`w3initmd.F90:1127`); the port returns `PDLIB_ABORT`'s istat (5, 6). | [kokkos/port_report/PDLIB_MAPSTA_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_MAPSTA_INIT_KOKKOS.md) |
| MAPSTA_LOC / INDEX_MAP / NBND_MAP / MAPSTA_HACK | the per-process copy of `MAPSTA(1,:)`, the local indices of its nodes with `MAPSTA < 1`, their count, and the switch that would use them `(v)` `w3gdatmd.F90:756-758`, `w3profsmd_pdlib.F90:113` | `MAPSTA_HACK` is `.FALSE.` and never assigned, so only `NBND_MAP` is read at the pin: it sizes `AC_MAP` in `PDLIB_W3XYPUG` (`:731`). | [kokkos/port_report/PDLIB_MAPSTA_INIT_KOKKOS.md](../kokkos/port_report/PDLIB_MAPSTA_INIT_KOKKOS.md) |
| WADATS / NADATA / IADATA | "Array of data structures" / "Number of models in array dim." / "Selected model for output, init. at -1" `(v)` `w3adatmd.F90:87`, `:81`, `:82` | `W3NAUX` allocates `WADATS(NGRIDS)` and sets `NADATA`; `W3SETA` sets `IADATA`. | [kokkos/port_report/W3NAUX_KOKKOS.md](../kokkos/port_report/W3NAUX_KOKKOS.md) |
| ITIME / IPASS / IDLAST / ITSTEP / FLCOLD / FLIWND | "Discrete time step counter", "Pass counter for log file", "Last day ID for log file", a step counter (no header entry, declared `:566`), "Flag for 'cold start' of model", "Flag for initialization of model based on wind" `(v)` `w3adatmd.F90:310-317` | Per-model scalars of `WADAT` that `W3NAUX` sets to 0 and `.FALSE.`. | [kokkos/port_report/W3NAUX_KOKKOS.md](../kokkos/port_report/W3NAUX_KOKKOS.md) |
| NLINIT / NSPECX / IPnn / IMnn / ICnn | "Flag for initialization", "Auxiliary spectral counter" (NSPECX-Y) and the "Spectral address for Snl" tables `(v)` `w3adatmd.F90:276`, `:268`, `:269-271` | The `W3_NL1` block of `WADAT` that `W3DMNL` allocates (with `AF11`) and `W3NAUX` clears; one `NLINIT` per model in the port, `WadatNl1::nlinit`. | [kokkos/port_report/W3DMNL_KOKKOS.md](../kokkos/port_report/W3DMNL_KOKKOS.md) |
| W3FLDH | "Update homogeneous input fields for the WAVEWATCH III generic shell" `(v)` `w3fldsmd.F90:2149-2504`, `:2169-2170` | Takes the next value of field J from the homogeneous lists `ww3_shel` read (`THO`, `HA`, `HD`, `HS`) and fills the whole field with it; called 14 times by `ww3_shel` (`:2134-2425`). | [kokkos/port_report/W3FLDH_KOKKOS.md](../kokkos/port_report/W3FLDH_KOKKOS.md) |
| AINIT / AINIT2 / INFLAGS1 | "Flag for array initialization" (`AINIT(2)`) and "Array consolidating the above six" input flags `(v)` `w3adatmd.F90:318`, `w3idatmd.F90:99` | The conditions under which `W3SETA` re-points its alias groups. | [kokkos/port_report/W3SETA_KOKKOS.md](../kokkos/port_report/W3SETA_KOKKOS.md) |
| NAPROC / UNDEF | "Number of processors for computation" / "Value for undefined parameters in gridded output fields" `(v)` `w3odatmd.F90:102`, `:82-83` | `W3XDMA` sizes the full-grid X arrays as `NSEALM*NAPROC` and fills most with `UNDEF`. | [kokkos/port_report/W3XDMA_KOKKOS.md](../kokkos/port_report/W3XDMA_KOKKOS.md) |
| OUTFLAGS / NXXX / X* arrays | `W3XDMA`'s `LOGICAL OUTFLAGS(NOGRP,NGRPP)` argument, its local full-grid size `NSEALM*NAPROC`, and the 93 full-grid output copies of `WADAT` (`XHS` ... `XUSERO`) `(v)` `w3adatmd.F90:1555`, `:1560`, `:1596`, `:414-497` | Allocated by `W3XDMA`, gathered into by `DO_OUTPUT_EXCHANGES`, named by `W3XETA`'s aliases; `XUSERO`'s shape follows `OUTFLAGS(10,2)` alone, a WW3 defect kept as written. | [kokkos/port_report/W3XDMA_KOKKOS.md](../kokkos/port_report/W3XDMA_KOKKOS.md) |
| WMWAVE / WMIOHG / WMIOEG | "Run multi-grid version of WAVEWATCH III" / "Gather internal high-to-low data for a given model" / "Gather internal same-rank data for a given model" `(v)` `model/src/wmwavemd.F90:85`, `wminiomd.F90:1714`, `:2814` | `ww3_multi`'s driver and two of its exchanges between grids; the exchanges write a grid's `VA` on the host between its `W3WAVE` calls; with the resident `VA` they store the columns they wrote into the device copy (`kokkos/src/fortran_iface/PATCH.md`, section 26). | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |
| WMIOBS / WMIOHS / WMIOES / W3MPIP | "Stage internal boundary data in the data structure BPSTGE" / "Stage internal high-to-low data in the data structure HGSTGE" / "Stage internal same-rank data in the data structure EQSTGE" / "Prepare MPI persistent communication needed for WAVEWATCH I/O routines" `(v)` `WW3-noaa/model/src/wminiomd.F90:121`, `:1402`, `:2516`, `w3initmd.F90:5412` at `03adda91` | The sending side of `ww3_multi`'s exchanges, which read a grid's `VA` on the host between its `W3WAVE` calls, and the set-up of the MPI requests that send point-output spectra from `VA`; with the resident `VA` each reads its columns back first (`kokkos/src/fortran_iface/PATCH.md`, section 26). | [docs/log/2026-10-18-ww3-multi-resident-va.md](log/2026-10-18-ww3-multi-resident-va.md) |
| W3FLDG / W3FLDO | "Update input fields in the WAVEWATCH III generic shell from a WAVEWATCH III shell data file or write from preprocessor" / "Open and prepare WAVEWATCH III field files as used by the generic shell and the field preprocessor" `(v)` `w3fldsmd.F90:964-965`, `:116-117` | `W3FLDG` reads or writes one time record and the field records of `wind.ww3`, `level.ww3`, `current.ww3` and the others, gfortran unformatted big-endian; `W3FLDO` opens the unit and writes or checks its 40-byte header record (file id, field id, grid dimensions, filler, tide flag). | [kokkos/port_report/W3FLDG_KOKKOS.md](../kokkos/port_report/W3FLDG_KOKKOS.md), [kokkos/port_report/W3FLDO_KOKKOS.md](../kokkos/port_report/W3FLDO_KOKKOS.md) |
| `MAPSF` / `MAPFS` | the maps between the sea point counter and the grid: `mapsf(isea,1..3)` = `ix`, `iy`, `ixy`; `mapfs(iy,ix)` = `isea`, 0 on land `(v)` the manual, 6.5.1 | Only sea points store a spectrum, so every loop over the grid goes through one of them. | [docs/ww3-manual/grids.md](ww3-manual/grids.md) |
| W3CSPC | "Convert a set of spectra to a new spectral grid" `(v)` `w3cspcmd.F90:88`, the routine `:143-603` at `WW3@96892c95` | A conservative redistribution of each input bin's energy over the bins of another frequency/direction grid, with the interpolation tables kept between calls; translated host-only in batch 4. | [kokkos/port_report/W3CSPC_KOKKOS.md](../kokkos/port_report/W3CSPC_KOKKOS.md) |
| W3GFCL / W3GFCL_R8 | "Find grid cell that encloses target point (bucket search)" `(v)` `w3gsrumd.F90:183`; the R8 body `:1369-1669` | Looks the point up in the buckets `GSU_CREATE` built, then tests the candidate cells with `W3CKCL` (and `W3NNSC` neighbours when asked); translated host-only in batch 4. | [kokkos/port_report/W3GFCL_R8_KOKKOS.md](../kokkos/port_report/W3GFCL_R8_KOKKOS.md) |
| W3CKCL / W3DIST | "Check if point lies within grid cell" / "Compute distance between two points" `(v)` `w3gsrumd.F90:189`, `:194` | The cell test and the great-circle or Cartesian distance `W3GFCL` calls; translated in the same header as `W3GFCL_R8`. | [kokkos/port_report/W3GFCL_R8_KOKKOS.md](../kokkos/port_report/W3GFCL_R8_KOKKOS.md) |
| W3CGDM / W3CGDM_R4 | "Compute curvilinear grid derivatives and metric" `(v)` `w3gsrumd.F90:190`; the R4 body `:4014-4363` | Finite-difference derivatives of the grid coordinates and the metric terms of a curvilinear grid, with weights from `GET_FDW3`/`W3FDWT` and stencils from `DXYDP`/`DXYDQ` (`:4183-4259`); translated host-only in batch 4, `DXYDP`/`DXYDQ` left as hooks. | [kokkos/port_report/W3CGDM_R4_KOKKOS.md](../kokkos/port_report/W3CGDM_R4_KOKKOS.md) |
| W3FDWT / GET_FDW3 | "Compute finite-difference weights" `(v)` `w3gsrumd.F90:199`; `GET_FDW3` is the internal routine `:9582` that tabulates them for `W3CGDM` | Finite-difference weights of order `NFD`; translated with `W3CGDM_R4`. | [kokkos/port_report/W3CGDM_R4_KOKKOS.md](../kokkos/port_report/W3CGDM_R4_KOKKOS.md) |
| DXYDP / DXYDQ | the derivatives of X and Y along the P and Q grid indices, internal routines of `W3GSRUMD` `(v)` `w3gsrumd.F90:8410`, `:8693` | Called by `W3CGDM` (`:4214`, `:4230`); not translated, a hook of the C++ `W3CGDM_R4`. | [kokkos/port_report/W3CGDM_R4_KOKKOS.md](../kokkos/port_report/W3CGDM_R4_KOKKOS.md) |
| W3UBPT | "Update spectra at the active boundary points" `(v)` `w3updtmd.F90:1321`, the routine `:1329-1545` | Interpolates `ABPI0`/`ABPIN` (and `BBPI0`/`BBPIN`) in time and writes `VA = CG/SIG2 * spectrum` at the boundary points; translated in batch 4. | [kokkos/port_report/W3UBPT_KOKKOS.md](../kokkos/port_report/W3UBPT_KOKKOS.md) |
| BBPI0 / BBPIN | "idem, secondary storage" (of `ABPI0`/`ABPIN`) `(v)` `w3odatmd.F90:247` | The second pair of boundary-spectrum records `W3UBPT` swaps in time. | [kokkos/port_report/W3UBPT_KOKKOS.md](../kokkos/port_report/W3UBPT_KOKKOS.md) |
| FICE0 / FICEN | "Cut-off ice conc. for ice coverage" `(v)` `w3gdatmd.F90:192` | `W3UICE` compares the ice concentration with `FICEN` to mark ice-covered points and zero their spectrum. | [kokkos/port_report/W3UICE_KOKKOS.md](../kokkos/port_report/W3UICE_KOKKOS.md) |
| AALPHA | "Minimum value of charnock parameter" `(v)` `w3gdatmd.F90:397` | `W3UICE` resets the Charnock parameter of an ice point to it under ST4. | [kokkos/port_report/W3UICE_KOKKOS.md](../kokkos/port_report/W3UICE_KOKKOS.md) |
| W3ACTURN | "Rotates wave spectrum anticlockwise by angle alpha" `(v)` `w3servmd.F90:1309-1312` | Called by `W3UBPT` under `RTD` (`w3updtmd.F90:1496-1506`), which `switch_lab_shrd` does not compile; not translated. | [kokkos/port_report/W3UBPT_KOKKOS.md](../kokkos/port_report/W3UBPT_KOKKOS.md) |
| INIT_GET_JSEA_ISPROC | "Set JSEA for all schemes" `(v)` `w3parall.F90:1152` | Maps a global sea point to its local index and owning rank; the round-robin split the `W3UICE` translation assumes. | [kokkos/port_report/W3UICE_KOKKOS.md](../kokkos/port_report/W3UICE_KOKKOS.md) |
| W3UNO2MD / W3UNO2 / W3UNO2R / W3UNO2S | "UNO2 scheme for irregular grid" / "reduced to regular grid" / "regular grid with subgrid obstruction" `(v)` `WW3/model/src/w3uno2md.F90:102,472,836` | The 1-D second-order UNO2 propagation sweeps `W3XYP2` and `W3KTP2` call for the `PR2` scheme with the `UNO` switch: face flux `FLA` (3rd-order central scheme with a limiter, 1st order next to a boundary), then `Q = MAX(0., Q + flux difference)`. | [kokkos/port_report/W3UNO2_KOKKOS.md](../kokkos/port_report/W3UNO2_KOKKOS.md) |
| MAPBOU / MAPACT (W3UNO2 arguments) | "Map with boundary information (see W3MAP2)" / "List of active grid points" `(v)` `WW3/model/src/w3uno2md.F90:93,123` | The point lists a UNO2 sweep runs over: centre points, then points with a boundary above, then below (`NB0`, `NB1`, `NB2`). `W3XYP2` passes `MAPX2`/`MAPY2` and `MAPAXY`. | [kokkos/port_report/W3UNO2_KOKKOS.md](../kokkos/port_report/W3UNO2_KOKKOS.md) |
| FLA / CFLL (W3UNO2 locals and arguments) | flux at the cell face `FLA(IXY)` between `IXY` and `IXY+INC` / Courant number at the face `CFLL` ⚠ (inferred from `w3uno2md.F90:294`, `:649`; the source gives no expansion) | `FLA = CFL*QB`, `Q` is advanced by `FLA(IXY-INC)-FLA(IXY)`. | [kokkos/port_report/W3UNO2_KOKKOS.md](../kokkos/port_report/W3UNO2_KOKKOS.md) |
| W3SIC2 | sea-ice source term `IC2` (Liu et al. 1991; the turbulent boundary layer mix after Stopa et al. 2016 ⚠ references not fetched while writing) `(v)` the routine `w3sic2md.F90:120-513` at `WW3@96892c95` | Ice dissipation `S = D*A` from the Liu attenuation or the `PTURB`/`PVISC` mix; translated host-only in batch 4. | [kokkos/port_report/W3SIC2_KOKKOS.md](../kokkos/port_report/W3SIC2_KOKKOS.md) |
| W3SIC3 | sea-ice source term `IC3`, viscoelastic ice (Wang and Shen 2010 ⚠ not fetched while writing) `(v)` the routine `w3sic3md.F90:96-654` | Ice dissipation from the Cheng or `V1` wavenumber plus a thick-ice turbulent and viscous term; translated host-only in batch 4. | [kokkos/port_report/W3SIC3_KOKKOS.md](../kokkos/port_report/W3SIC3_KOKKOS.md) |
| WN_PRECALC_CHENG / W3IC3WNCG_V1 | the complex wavenumber of Cheng's ice model by a Muller root search, continued over frequency and ice thickness / the ice wavenumber, attenuation and group velocity per frequency with the `V1` dispersion relation `(v)` `w3sic3md.F90:2164-2417`, `:657-836` | Both feed `W3SIC3` (`:549` calls `W3IC3WNCG_V1`); translated in batch 4, with three defects of the batch 3 Muller and Cheng headers fixed by the batch 4 review. | [kokkos/port_report/WN_PRECALC_CHENG_KOKKOS.md](../kokkos/port_report/WN_PRECALC_CHENG_KOKKOS.md), [kokkos/port_report/W3IC3WNCG_CHENG_KOKKOS.md](../kokkos/port_report/W3IC3WNCG_CHENG_KOKKOS.md) |
| PTURB / PVISC | the weights of the turbulent and viscous ice dissipation, `PTURB = 0.5 + SMOOTH`, `PVISC = 0.5 - SMOOTH` `(v)` `w3sic2md.F90:327`, `:452-453`; `w3sic3md.F90:384`, `:593-608` | The blend `W3SIC2` and `W3SIC3` apply to the thick-ice dissipation terms. | [kokkos/port_report/W3SIC2_KOKKOS.md](../kokkos/port_report/W3SIC2_KOKKOS.md), [kokkos/port_report/W3SIC3_KOKKOS.md](../kokkos/port_report/W3SIC3_KOKKOS.md) |
| W3SIS2 / INSIS2 | the `IS2` source term of ice scattering and floe break-up (Williams et al. 2013 ⚠ not fetched while writing) / its initialisation `(v)` `w3sis2md.F90:652-1086`, `:103` | `INSIS2` fills the attenuation tables `SIS2ALPHAS`, the mean floe diameters `ICEDAVETAB` and the scattering matrix eigen-decomposition once per grid; `W3SIS2` gives `S` and `D` of one point and the new floe size. Both translated in batch 4. | [kokkos/port_report/W3SIS2_KOKKOS.md](../kokkos/port_report/W3SIS2_KOKKOS.md), [kokkos/port_report/INSIS2_KOKKOS.md](../kokkos/port_report/INSIS2_KOKKOS.md) |
| DIAGONALIZE | the Jacobi eigen-solver of a real symmetric matrix, Numerical Recipes style `(v)` `w3servmd.F90:2308`; callers `w3sis2md.F90:604`, `w3sbs1md.F90:655` | Called by `INSIS2` and by `INSBS1(2)`; translated in batch 4. | [kokkos/port_report/DIAGONALIZE_KOKKOS.md](../kokkos/port_report/DIAGONALIZE_KOKKOS.md) |
| NKIG | the number of infragravity frequencies, `NKIG = IGPARS(5)` `(v)` `w3gig1md.F90:253` | The outer loop bound of `W3ADDIG`, which batch 4 translated. | [kokkos/port_report/W3ADDIG_KOKKOS.md](../kokkos/port_report/W3ADDIG_KOKKOS.md) |
| W3SBS1 / INSBS1 | the bottom scattering source term `BS1`, Ardhuin and Herbers (2000) without a current, Magne and Ardhuin (2007) with one ⚠ references not fetched while writing / its initialisation `(v)` `w3sbs1md.F90:112-462`, `:473` | `INSBS1(1)` reads `bottomspectrum.inp`, `INSBS1(2)` builds the scattering matrices; `W3SBS1` gives `S`, `D`, `TAUSCX`, `TAUSCY` of one point. Translated in batch 4; `INSBS1` stays on the host. | [kokkos/port_report/W3SBS1_KOKKOS.md](../kokkos/port_report/W3SBS1_KOKKOS.md) |
| BOTSPEC / SCATMATV / SCATMATD / SCATMATA | the bottom elevation spectrum on a (kx, ky) grid / the scattering matrices of `W3SBS1`: eigenvectors, eigenvalues and the original matrix `(v)` `w3sbs1md.F90:79`, `:81-83` | Filled by `INSBS1`; `SCATMATV` and `SCATMATD` give the no-current scattering at `:289-295`. | [kokkos/port_report/W3SBS1_KOKKOS.md](../kokkos/port_report/W3SBS1_KOKKOS.md) |
| W3SBT8 / W3SBT9 | bottom dissipation by a viscous fluid-mud layer: Dalrymple and Liu (1978) thin model / Ng (2000) ⚠ references not fetched while writing `(v)` `w3sbt8md.F90:111-492`, `w3sbt9md.F90:118-406` | Switches `BT8` and `BT9`; both set `D(IS) = -SMUDWD(MAPWN(IS))` and `S = D*AC`, translated in batch 4. | [kokkos/port_report/W3SBT8_KOKKOS.md](../kokkos/port_report/W3SBT8_KOKKOS.md), [kokkos/port_report/W3SBT9_KOKKOS.md](../kokkos/port_report/W3SBT9_KOKKOS.md) |
| SMUDWD / MUDD / MUDT / MUDV | the per-frequency mud damping rate, `2*IMAG(KMUD)*CG_MUD` in `W3SBT8` / the mud density, thickness and kinematic viscosity input fields `(v)` `w3sbt8md.F90:254`, `:470`; `w3idatmd.F90:208` | `SMUDWD` is the work array of both mud routines; the three fields are read at `(IX,IY)` by the host before the kernel. | [kokkos/port_report/W3SBT8_KOKKOS.md](../kokkos/port_report/W3SBT8_KOKKOS.md), [kokkos/port_report/W3SBT9_KOKKOS.md](../kokkos/port_report/W3SBT9_KOKKOS.md) |
| W3FLD1 / TAUNU / DTX / KB | the `FLD1` stress routine of `W3FLD1MD`: "Diagnostic stress vector calculation from wave spectrum, lower atmosphere stability, and wind vector (at some given height)", after Reichl, Hara and Ginis (2014) / the viscous (skin) stress vector `TAUNUX`, `TAUNUY` that the routine iterates / the 5e-5 step of the finite differences of the wind at `ZWND` with which the Newton update of `TAUNU` is computed / the index of the top of the wave boundary layer searched at `:564-569`, a loop with no effect on any output `(v)` `WW3-noaa/model/src/w3fld1md.F90:93-779` at `03adda91`, `w3srcemd.F90:2740` at `96892c95` | The `FLD1` branch of `W3SRCE` (`w3srcemd.F90:2737-2746`): when `U10ABS` > 10 m/s and `HSTOT` > 0.5 m it replaces `USTAR`, `USTDIR`, `Z0` and `CHARN` by `W3FLD1`'s; otherwise `CHARN` = `FLDALPHA`. Translated to `ww::fld1::w3fld1`, not wired. | [kokkos/port_report/W3FLD1_KOKKOS.md](../kokkos/port_report/W3FLD1_KOKKOS.md) |


## HPC and software

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| agentic coding / agentic research | the two subjects of the book this repository compiles into `(v)` [docs/ADRs.md#adr-0003](ADRs.md#adr-0003) | *Agentic coding*: coding agents write and port code under gates a person set (here WW3's regtests, Fortran routine against Kokkos routine, ADR-0010); *agentic research*: agents write plans, evaluations and measurements that carry `(v)`/`⚠` and the command for every number, so they can be held to them. Neither term has a standard definition ⚠; this repo uses them as defined here. | [README.md](../README.md), [docs/WFIPs/WFIP-0002-lab-as-a-book.md](WFIPs/WFIP-0002-lab-as-a-book.md) |
| GitHub Pages / chunkedhtml / MathML | GitHub's static hosting; pandoc's writer that splits a book into one HTML page per chapter; the W3C markup that browsers draw math from without a script `(v)` `pandoc --list-output-formats`, pandoc 3.1.3, 2026-10-08 | The book's website: `scripts/build_html.sh` builds it, `pages.yml` deploys it to h0ffmann.github.io/ww3-gpu. | [pubs/README.md](../pubs/README.md), [docs/ADRs.md#adr-0004](ADRs.md#adr-0004) |
| Leanpub / Markua | the self-publishing platform (free to read when the minimum price is 0; a one-time fee per new book) and its Markdown dialect `(v)` [docs/LEANPUB_202610.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/docs/LEANPUB_202610.md), 2026-10-08 | The book's free edition: `scripts/leanpub_manuscript.py` exports `course/*.md` as Markua into the `leanpub` branch, which the Leanpub book reads in its Git and GitHub writing mode; `leanpub.yml` does it on each merge. | [pubs/README.md](../pubs/README.md), [docs/WFIPs/WFIP-0002-lab-as-a-book.md](WFIPs/WFIP-0002-lab-as-a-book.md) |
| `sharingan` | the skill that ports a skill, workflow or pattern from another repository by URL, vendored from marola-devkit (MIT) `(v)` [.agents/skills/sharingan/SKILL.md](../.agents/skills/sharingan/SKILL.md) | Fetches the unit at a pinned commit, lets the licence decide vendor, adapt or rewrite, maps every upstream concept to a home here (WFIP, ADR, `AGENTS.md`, a skill) and writes the `skills.lock` entry and the `.patch`. Named after the copying eye of the manga *Naruto*. | [AGENTS.md](../AGENTS.md), [CONTRIBUTING.md](../CONTRIBUTING.md) |
| `archify` | a skill that renders a typed JSON description of an architecture, workflow, sequence, dataflow or lifecycle into one standalone HTML page with inline SVG, tt-a1i/archify v3.0.1 (MIT) as the submodule `vendor/archify` `(v)` `vendor/archify/archify/SKILL.md` at `2ab3cae`, read 2026-10-17 | Draws the interactive twins of the repository's Mermaid figures from `docs/archify/*.json`; `scripts/archify.sh` checks it out and renders them. Never a figure on its own. | [docs/archify/README.md](archify/README.md), [AGENTS.md](../AGENTS.md) |
| Context7 / MCP | Upstash's documentation service for coding agents, reached as a Model Context Protocol (MCP) server over HTTP at `mcp.context7.com` (plugin MIT, pinned to `@upstash/context7-mcp@4.1.2`) `(v)` its `plugins/claude/context7/.mcp.json` at that tag, read 2026-10-17 | Returns current, versioned documentation of a library such as Kokkos, CUDA or CMake; a query leaves the machine, so it never carries a secret or unpublished text. | [AGENTS.md](../AGENTS.md), [CONTRIBUTING.md](../CONTRIBUTING.md) |
| ASD-STE100 / STE / `ste` | ASD Simplified Technical English, the controlled-language standard of ASD (the European aerospace and defence industries association), Issue 9 of January 2025, about 53 writing rules and a dictionary of approved words `(v)` ASD news and Wikipedia "Simplified Technical English", 2026-10-17; and the skill that applies it `(v)` [.agents/skills/ste/SKILL.md](../.agents/skills/ste/SKILL.md) | Short sentences (20 words in procedures, 25 in descriptions), one meaning per word, imperative instructions; `ste` applies it to English procedures, runbooks and reports, keeps `(v)`/`⚠`, numbers and technical names, and never touches the proposal or pt-BR text. | [CONTRIBUTING.md](../CONTRIBUTING.md), [.agents/skills/ste/SKILL.md](../.agents/skills/ste/SKILL.md) |
| Spec Kit / `specify` | GitHub's spec-driven development toolkit and its CLI, `specify` 1.1.2 `(v)` [github.com/github/spec-kit](https://github.com/github/spec-kit), 2026-10-08 | `just specify init` generates `.specify/` and the `/speckit-*` skills per clone (not tracked); a spec lives in `specs/<NNN-slug>/spec.md` and is named in its WFIP. | [CONTRIBUTING.md](../CONTRIBUTING.md), [.agents/skills/wfip/SKILL.md](../.agents/skills/wfip/SKILL.md) |
| ai-memory | Long-term memory for coding agents by Fabio Akita, MIT, version 3.0.0 `(v)` [github.com/akitaonrails/ai-memory](https://github.com/akitaonrails/ai-memory), 2026-10-14 | A local server that captures each session through hooks into a wiki of Markdown pages; the pages tagged `publish` are copied into `memory/` by `just memory export`. | [MEMORY.md](../MEMORY.md), [docs/ADRs.md#adr-0009](ADRs.md#adr-0009), [memory/README.md](../memory/README.md) |
| Projects (Claude Code) / Claude Tag | Claude Code's project feature, which coordinates parallel cloud threads with shared instructions, memory and routines, in public beta on Pro and Max only; and Claude in Slack channels, on Team and Enterprise only `(v)` [code.claude.com/docs/en/claude-projects](https://code.claude.com/docs/en/claude-projects), 2026-10-11 | A project belongs to one user and cannot be shared; ADR-0008 says what of it can move to a Team organization. | [docs/ADRs.md#adr-0005](ADRs.md#adr-0005), [docs/ADRs.md#adr-0008](ADRs.md#adr-0008) |
| Vale / `vale-ai-tells` | a prose linter (3.15.2) and its style package of AI-writing tells (v1.37.0) `(v)` [github.com/errata-ai/vale](https://github.com/errata-ai/vale), [github.com/tbhb/vale-ai-tells](https://github.com/tbhb/vale-ai-tells), 2026-10-08 | `just vale` is the CI gate on the English Markdown (the em dash and the never-right tells, `.vale.ini`); `just vale --report` lists the judgement rules (`.vale-report.ini`). | [CONTRIBUTING.md](../CONTRIBUTING.md), [scripts/vale.sh](../scripts/vale.sh) |
| PyO3 / Maturin / `abi3` | Rust bindings for Python / Python distribution build backend / CPython stable application binary interface (v, `python/Cargo.toml`, `python/pyproject.toml`, `maturin build`) | Build a Python extension that launches the WW3-GPU runner. | [python/README.md](../python/README.md) |
| manylinux / `ldd` | Linux wheel compatibility policy (v, `maturin build --help`) / program that lists shared library dependencies (v, Ubuntu fixture in `python/tests/test_bundle_runtime.sh`) | The wheel policy covers the extension. The dependency check covers the separate model programs. | [python/README.md](../python/README.md) |
| MPI | Message Passing Interface `(v)` `WW3/manual/impl/switch.tex` | Distributed-memory parallelism; Open MPI 5.0.10 is pinned, and Fortran owns `MPI_Init`. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| OpenShell | NVIDIA's sandbox for agents, Apache-2.0 `(v)` [docs/EVAL-NOOA_202609.md](EVAL-NOOA_202609.md) | The sandbox NOOA's README recommends; not used here. | [docs/EVAL-NOOA_202609.md](EVAL-NOOA_202609.md) |
| CUDA-aware MPI | an MPI library that accepts device (GPU) buffers in its send and receive calls ⚠ (general knowledge) | What a fast MPI path of the resident spectrum would need, so the exchanges of `W3GATH`/`W3SCAT` need not copy `VA` to the host; out of scope by ADR-0017. | [docs/OPEN_MP_VS_MPI_202610.md](OPEN_MP_VS_MPI_202610.md) |
| halo exchange | the MPI messages that copy the values a rank needs from its neighbours' part of the grid ⚠ (general knowledge) | `PDLIB_exchange1Dreal` is one; the translated `PDLIB` and `W3WAVSET` headers take it as a callable they do not implement. | [docs/OPEN_MP_VS_MPI_202610.md](OPEN_MP_VS_MPI_202610.md) |
| OpenMP | ⚠ Open Multi-Processing (`\omp` = "OpenMP" in `WW3/manual/defs.tex`) | Directive-based threading (`OMPG`/`OMPH`) and one of the Kokkos backends; `OMP_NUM_THREADS`/`OMP_PROC_BIND` must be set explicitly. `OMP_MAX_ACTIVE_LEVELS` is the number of nested parallel regions the runtime allows to be active; the Kokkos DIA called inside `W3WAVE`'s `OMPG` region needs 2 `(v)` [docs/log/2026-10-15-hoff-matrix-omp.md](log/2026-10-15-hoff-matrix-omp.md). | [kokkos/CMakeLists.txt](../kokkos/CMakeLists.txt) |
| OpenACC | ⚠ Open Accelerators directive standard | `!$acc` offload directives, used by Ikuyajolu et al. (2023) on `W3SRCEMD` and by `gpu/00_hello_acc.f90`; the contrast that motivates Kokkos. | [gpu/README.md](../gpu/README.md) |
| CUDA / CUDA Fortran | ⚠ NVIDIA's GPU programming platform | The Kokkos device backend in `#cuda`; CUDA Fortran (`-cuda`, `attributes(global)`) is the `nvfortran` route. | [gpu/README.md](../gpu/README.md) |
| nvcc / nvcc_wrapper | NVIDIA's CUDA C++ compiler and Kokkos' wrapper script that CMake must use as `CMAKE_CXX_COMPILER` `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json) | Compiles the C++ kernels for the GPU; rejects an extended lambda inside a private member function. | [kokkos/README.md](../kokkos/README.md) |
| nvfortran | NVIDIA's Fortran compiler in the free HPC SDK `(v)` [README.md](../README.md) | Does CUDA Fortran, OpenACC, OpenMP target and `do concurrent` offload; used as a CPU stepping stone here. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md), [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| cc89 / sm_89 / compute capability 8.9 | the RTX 4090's (Ada) architecture target, `-gpu=cc89` for `nvfortran` `(v)` [README.md](../README.md), `CMAKE_CUDA_ARCHITECTURES=89` for Kokkos `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json) | `sm_89` is ⚠ nvcc's spelling of the same target (not used in the repo); `cc90` is the H100. | [gpu/README.md](../gpu/README.md) |
| ADA89 / HOPPER90 | `Kokkos_ARCH_ADA89` (RTX 4090) / `HOPPER90` (H100) Kokkos architecture keys `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json) | The pinned CUDA Kokkos is built for ADA89 only; an H100 needs a Kokkos rebuild in `picasso` (`-DKokkos_ARCH_HOPPER90=ON` in place of ADA89), which the preset `cuda-h100-release` checks for. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| H100 / RTX 4090 | NVIDIA data-centre (Hopper) and consumer (Ada) GPUs `(v)` [pubs/proposal/pt/04-scope.md](../pubs/proposal/pt/04-scope.md), [README.md](../README.md) | The proposal's target and the owner's workstation card; the 4090 runs FP64 at 1/64 of FP32. | [bench/README.md](../bench/README.md), [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| PCIe / NVLink | Peripheral Component Interconnect Express, the host-device bus (Gen5: 128 GB/s both directions together, NVIDIA H100 datasheet, Cisco copy, read 2026-10-16 `(v)`) / NVIDIA's GPU-to-GPU interconnect | The host↔device link whose bandwidth bounds every phase-1 port; consumer cards have PCIe only. | [README.md](../README.md), [bench/README.md](../bench/README.md), [docs/CPU_GPU_SPLIT_202610.md](CPU_GPU_SPLIT_202610.md) |
| GH200 / NVLink-C2C | NVIDIA Grace Hopper Superchip: a Grace CPU and a Hopper GPU joined by NVLink-C2C, a "900 gigabytes per second (GB/s) of coherent interface" `(v)` (NVIDIA GH200 page, read 2026-10-16) | A different product from an H100 card in an x86 server, where the CPU and the GPU memories meet over PCIe Gen5. | [docs/CPU_GPU_SPLIT_202610.md](CPU_GPU_SPLIT_202610.md) |
| HBM | High Bandwidth Memory: the GPU's stacked memory, about 2 TB/s on the H100 PCIe and 3.35 TB/s on the SXM `(v)` (NVIDIA H100 datasheet, Cisco copy, read 2026-10-16) | Sets how fast the GPU reads the spectrum, against the PCIe link that moves it between memories. | [docs/CPU_GPU_SPLIT_202610.md](CPU_GPU_SPLIT_202610.md) |
| NVMe | ⚠ Non-Volatile Memory Express (not expanded in the repo) | Fast local storage named among today's lab-machine features. | [pubs/proposal/pt/05-justification.md](../pubs/proposal/pt/05-justification.md) |
| FP32 / FP64 / float32 | single / double precision; WW3's default `REAL` is 4 bytes, `ww::Real` is `float` `(v)` [kokkos/src/ww_kokkos/real.hpp](../kokkos/src/ww_kokkos/real.hpp) | The port keeps `float` state and accumulates in `double`. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| FMA / `-ffp-contract` / `--fmad` | fused multiply-add and the GCC / nvcc flags that control contraction `(v)` [kokkos/README.md](../kokkos/README.md) | One rounding where the Fortran does two; `ww_kokkos` builds with `-ffp-contract=off` and `--fmad=false` for bit parity. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| `--expt-relaxed-constexpr` / nvcc `#20013-D` | nvcc's flag that lets device code call a `constexpr` host function, and the warning it prints without it `(v)` the CUDA build log, [docs/log/2026-10-18-cuda-build-only.md](log/2026-10-18-cuda-build-only.md) | Not set in the lab's CUDA Kokkos; the 48 warnings of 2026-10-18 are the host-only lambdas of the translated, unwired `DO_OUTPUT_EXCHANGES`. | [docs/log/2026-10-18-cuda-build-only.md](log/2026-10-18-cuda-build-only.md) |
| `#pragma GCC novector` | a GCC 14+ pragma that stops the vectoriser on the next loop `(v)` `g++ -fopt-info-vec-all` ("dont-vectorize loop") | Keeps the Fortran's operand order where g++'s vector body swaps an add; nvcc warns `#1675-D` and still passes it to the host g++. | [kokkos/src/ww_kokkos/uost_uost_sourceterm_compute.hpp](../kokkos/src/ww_kokkos/uost_uost_sourceterm_compute.hpp) |
| ULP | ⚠ unit in the last place (not expanded in the repo) | The granularity of float rounding; the budget of a bit-parity test. | [kokkos/src/ww_kokkos/snl1_config.hpp](../kokkos/src/ww_kokkos/snl1_config.hpp) |
| `powi()` / `pow11()` | integer-power helpers that reproduce gfortran's multiplication chain for `x**n` `(v)` [kokkos/README.md](../kokkos/README.md) | Why the port is bit-for-bit rather than "close": `x**n` is not `std::pow`. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| Kokkos | ⚠ the Sandia-led C++ performance-portability library (not expanded; 5.2.0 pinned `(v)` [kokkos/README.md](../kokkos/README.md)) | One kernel source runs on Serial, OpenMP or CUDA backends chosen at build time; the abstraction WW4 proposes too. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| performance portability / backend | one source that runs, and runs well, on different hardware; a *backend* is the programming model one build of that source targets `(v)` [kokkos/kokkos README](https://github.com/kokkos/kokkos), 2026-10-14 | Kokkos' stated purpose; this repository builds the Serial, OpenMP and CUDA backends, one per preset. | [kokkos/README.md](../kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words) |
| HIP / SYCL / HPX | AMD's GPU programming interface / the Khronos C++ standard for heterogeneous devices / a C++ task-parallel runtime, each a Kokkos backend (HPX experimental) `(v)` [Kokkos configuration guide](https://kokkos.org/kokkos-core-wiki/get-started/configuration-guide.html), 2026-10-14; expansions ⚠ | Backends this repository does not build; SYCL was weighed against Kokkos and kept as an escape hatch. | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md), [kokkos/README.md](../kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words) |
| FORTRAN / IBM 704 | ⚠ FORmula TRANslation (Reid's gloss, below); the language IBM released in 1957, whose first compiler was for the IBM 704 `(v)` [IBM history](https://www.ibm.com/history/fortran), 2026-10-14 | The origin of the language WW3 is written in. | [kokkos/README.md](../kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words) |
| Fortran 90 / ISO/IEC 1539:1991 | ⚠ the 1991 ISO Fortran standard (ISO's catalogue page refused the fetch; IBM lists it as ISO/IEC 1539-1:1991 `(v)`); published August 1991 `(v)` Reid, [*The advantages of Fortran 90*](https://numerical.rl.ac.uk/media/reports/rRAL92017.pdf) | Added whole-array statements, modules and dynamic allocation; WW3's `.F90` files are free-form Fortran of this lineage. | [kokkos/README.md](../kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words) |
| SIMD / ICL DAP | ⚠ single instruction, multiple data; the ICL Distributed Array Processor, "a SIMD machine consisting of a 64x64 array of bit processors" `(v)` Reid, [*The advantages of Fortran 90*](https://numerical.rl.ac.uk/media/reports/rRAL92017.pdf), 2026-10-14 | The machine whose experience shaped Fortran 90's array features, per Reid. | [kokkos/README.md](../kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words) |
| coarray | ⚠ Fortran's built-in distributed-memory arrays (Fortran 2008, not checked against the standard) | Named as evidence that modern Fortran has its own parallel features. | [kokkos/README.md](../kokkos/README.md#why-kokkos-not-fortran-90-in-plain-words) |
| i9-14900 | Intel Core i9-14900: 24 cores (8 performance, 16 efficient), 32 threads `(v)` [Intel ARK](https://www.intel.com/content/www/us/en/products/sku/236793/intel-core-i9-processor-14900-36m-cache-up-to-5-80-ghz/specifications.html), 2026-10-14 | The owner's workstation CPU, on which the OpenMP column of `PORT_STATUS.md` was timed with 32 threads. | [bench/results/snl1-i9-14900-rtx4090-2026-09-15.json](../bench/results/snl1-i9-14900-rtx4090-2026-09-15.json) |
| View | `Kokkos::View<T*, Layout, MemorySpace>`, a reference-counted multidimensional array handle with a label `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | The Kokkos equivalent of `REAL, ALLOCATABLE :: A(:,:)`; an *unmanaged* View wraps caller-owned memory. | [kokkos/intro/01_views.cpp](../kokkos/intro/01_views.cpp) |
| DualView | `Kokkos::DualView<T, Layout, Device>`: a device View and its host mirror with a modify/sync protocol, a copy only when the other side was marked `(v)` [docs/WFIPs/WFIP-0005-device-resident-step.md](WFIPs/WFIP-0005-device-resident-step.md) | The protocol the resident `VA` of WFIP-0005 follows; buildable from an existing device and host View. | [docs/WFIPs/WFIP-0005-device-resident-step.md](WFIPs/WFIP-0005-device-resident-step.md) |
| H2D / D2H | host-to-device / device-to-host: a copy across PCIe in that direction ⚠ (general usage) | The two directions of the traffic WFIP-0005 counts per time step; `B_VA = 4 NSPEC (NSEA+1)` bytes is one copy of the spectrum. | [docs/WFIPs/WFIP-0005-device-resident-step.md](WFIPs/WFIP-0005-device-resident-step.md), [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| FLCL | Fortran Language Compatibility Layer, `kokkos/kokkos-fortran-interop`, BSD-3 `(v)` (read at `bf667c2`, 2026-10-17) | Kokkos' own Fortran bridge: `view_from_ndarray` (an unmanaged View, `CudaUVMSpace` under CUDA) and `kokkos_allocate_dualview`; weighed and not chosen in WFIP-0005 §9. | [docs/WFIPs/WFIP-0005-device-resident-step.md](WFIPs/WFIP-0005-device-resident-step.md) |
| LayoutLeft / LayoutRight | column-major (Fortran) / row-major (C) index order as part of the View type `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | `LayoutLeft` at the Fortran boundary; `deep_copy` between layouts is a silent transpose. | [kokkos/intro/04_layouts_and_mirrors.cpp](../kokkos/intro/04_layouts_and_mirrors.cpp) |
| execution space / memory space | where a kernel runs (Serial, OpenMP, CUDA) / where memory lives (`HostSpace`, `CudaSpace`) `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | `DeviceSpace = DefaultExecutionSpace::memory_space` is spelled out on every View. | [kokkos/src/ww_kokkos/snl1_config.hpp](../kokkos/src/ww_kokkos/snl1_config.hpp) |
| mirror / `deep_copy` / `create_mirror_view` | a host View with the same layout as a device View, and the explicit copy between them `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | A no-op on a host backend, a PCIe transfer on CUDA. | [kokkos/intro/01_views.cpp](../kokkos/intro/01_views.cpp) |
| parallel_for / parallel_reduce / parallel_scan | Kokkos' loop, reduction and prefix-sum patterns `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | The equivalents of `DO`, `SUM`/`MAXLOC` and a prefix sum; reductions use reducers such as `Kokkos::MaxLoc`, never atomics. | [kokkos/intro/02_parallel_for.cpp](../kokkos/intro/02_parallel_for.cpp), [kokkos/intro/03_reduce_and_scan.cpp](../kokkos/intro/03_reduce_and_scan.cpp) |
| RangePolicy / MDRangePolicy / TeamPolicy | 1-D, multi-dimensional (`Rank<2>`) and team-of-threads execution policies `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | The DIA uses `TeamPolicy(npts, Kokkos::AUTO)`: one team per sea point. | [kokkos/src/ww_kokkos/snl1_dia.cpp](../kokkos/src/ww_kokkos/snl1_dia.cpp) |
| `Kokkos::single` / points in lanes | `Kokkos::single(Kokkos::PerTeam(team), f)` runs `f` on one thread of the team `(v)` [kokkos/src/ww_kokkos/srce_kernel.hpp](../kokkos/src/ww_kokkos/srce_kernel.hpp); *points in lanes* is a layout where one vector lane holds one sea point, so a statement runs for `W` points at once, each in its own order | The batched `W3SRCE` runs everything but the DIA inside `Kokkos::single`; plan 005 puts `W` points in the lanes of those routines. | [docs/plans/2026-10-18-005-srce-points-in-lanes-plan.md](plans/2026-10-18-005-srce-points-in-lanes-plan.md) |
| scratch / `team_scratch(0)` / `TeamThreadRange` / `team_barrier` | per-team level-0 scratch memory (shared memory on a GPU), the intra-team loop, and the barrier between writing and reading scratch `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | Replaces `W3SNL1`'s ten automatic arrays; ~28 KB for `NK=25, NTH=24`. | [kokkos/intro/05_team_scratch.cpp](../kokkos/intro/05_team_scratch.cpp) |
| fence / `Kokkos::fence()` | wait for all outstanding device work `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | Required before the host reads a result, before a mirror dies, before a timer; not to be sprinkled. | [kokkos/intro/06_interop_bindc.cpp](../kokkos/intro/06_interop_bindc.cpp) |
| KOKKOS_LAMBDA / KOKKOS_INLINE_FUNCTION | the capture-by-value lambda macro and the host+device function annotation `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | What a kernel body may be made of: Views, scalars and inline helpers, no host memory. | [kokkos/src/ww_kokkos/spectrum_fixtures.hpp](../kokkos/src/ww_kokkos/spectrum_fixtures.hpp) |
| ScopeGuard / `Kokkos::initialize` / `finalize` / `push_finalize_hook` | RAII runtime lifetime, once per process; a hook that drops Views before `finalize` `(v)` [kokkos/README.md](../kokkos/README.md) | The shim finalises Kokkos only if it started it. | [kokkos/src/fortran_iface/snl1_shim.cpp](../kokkos/src/fortran_iface/snl1_shim.cpp) |
| `Kokkos_ENABLE_DEBUG_BOUNDS_CHECK` | a Kokkos *build* option, fixed by the pinned derivation `(v)` [kokkos/README.md](../kokkos/README.md) | Cannot be switched on from the presets; sanitizers are the net. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| RAII | ⚠ Resource Acquisition Is Initialization (not expanded in the repo) | The C++ ownership discipline both WW4's `AGENTS.md` and this repo mandate: no raw `new`/`delete`. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| `bind(C)` / ISO_C_BINDING / `extern "C"` | Fortran 2003 C interoperability (`BIND(C, NAME=…)`, `c_int`, `c_float`, `VALUE`) and its C++ side `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md), `model/src/w3kokkosmd.F90` of the `WW3/` fork | The only boundary between WW3 and the kernels: assumed-size arrays, no mangling, nothing throws. | [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) |
| `do concurrent` | Fortran 2008 loop whose iterations are independent, with Fortran 2018 `LOCAL()` locality `(v)` [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) | One source, three targets with `nvfortran -stdpar=gpu`; the standard-Fortran route to parallelism. | [gpu/README.md](../gpu/README.md) |
| `CONTIGUOUS` / `INTENT` / `PURE` / explicit interface | modern-Fortran attributes of the refactoring checklist `(v)` [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) | What makes a routine replaceable by a kernel; `PURE` is blocked on `W3SNL1` by the `W3_T` `WRITE`. | [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) |
| automatic array | a local array sized at run time from module variables, e.g. `UE(1-NTH:NSPECY)` `(v)` [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) | The per-call stack workspace the port moves into team scratch. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `-pg` / gprof | GCC profiling instrumentation and the GNU profiler `(v)` [kokkos/tools/profile/README.md](../kokkos/tools/profile/README.md) | `gprof_table.sh` rebuilds WW3 with `-pg` into `build-pg` and reduces `gprof -b` to a phase table. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| perf | the Linux kernel's sampling profiler (`perf record -g`) `(v)` [kokkos/tools/profile/README.md](../kokkos/tools/profile/README.md) | Not in the pratico shell; `perf_table.sh` exits 3 without it. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| `perf_event_paranoid` | the Linux setting `/proc/sys/kernel/perf_event_paranoid`, which decides what an unprivileged user may sample `(v)` the message `perf stat` printed on the owner's workstation, 2026-10-18 | At 4 (Ubuntu's default there) `perf` refuses every event to a normal user, so the 2026-10-18 profile sampled stacks with gdb instead. | [docs/log/2026-10-18-resident-profile.md](log/2026-10-18-resident-profile.md) |
| gdb stack sampling | the GNU debugger used as a sampling profiler: the program runs as gdb's child, a signal every fixed interval of run time stops it, and `thread apply all bt` records the stack of every thread `(v)` [docs/log/2026-10-18-resident-profile.md](log/2026-10-18-resident-profile.md) | Works where `perf` is refused (a child may be traced under `ptrace_scope` 1); with `-g` it names inlined frames, so a kernel's time splits by `file:line`. Each stop pauses every thread for as long as gdb takes to print, so it gives shares, not times. | [docs/log/2026-10-18-resident-profile.md](log/2026-10-18-resident-profile.md) |
| AVX2 / x86-64-v3 / gather | Intel's 256-bit SIMD extension; the x86-64 micro-architecture level that adds AVX2, FMA and others, which `-march=x86-64-v3` targets ⚠ (general knowledge); a vector load from eight scattered addresses (`vgatherdps`) ⚠ | The C++ port is built for x86-64-v3 (`kokkos/CMakePresets.json`), WW3's Fortran for plain x86-64; the DIA's bins-in-lanes loops load through gathers. | [docs/log/2026-10-18-resident-profile.md](log/2026-10-18-resident-profile.md) |
| `-fmath-errno` / `-fno-math-errno` | GCC options: whether a call such as `sqrtf` must set `errno` on a domain error; g++ defaults to `-fmath-errno`, gfortran to `-fno-math-errno` ⚠ (GCC manual, not read for this row) | With `-fmath-errno` g++ adds a branch to glibc's `sqrtf` for a negative argument beside `sqrtss`; the port reports record it, and item 5.2 of the NOAA record proposes the Fortran's rule for `ww_kokkos`. | [docs/NOAA_PROGRESS_RECORD_202610.md](NOAA_PROGRESS_RECORD_202610.md), [kokkos/port_report/W3SWL6_KOKKOS.md](../kokkos/port_report/W3SWL6_KOKKOS.md) |
| self-hosted runner | a machine of the owner that runs GitHub Actions jobs for this repository, registered with a token that `gh` asks for at run time `(v)` [scripts/runner.sh](../scripts/runner.sh) | Runs only `regtest-selected.yml`, by hand (`workflow_dispatch`); `just runner-register`, `runner-status`, `runner-remove`. | [regtests/README.md](../regtests/README.md) |
| `regtest-selected` | the guardrail: a few entries of WW3's `matrix.base` (`ww3_tp2.15`, `ww3_ts2`) through the regtest driver with the resident preset and the lab switch's source terms, and `ww3_ts1` pair to pair `(v)` [scripts/regtest_selected.sh](../scripts/regtest_selected.sh) | Same verdict as the matrix (`WW3GPU_STRICT`, `test.comp`, `nccmp-tol`); a few hours on the owner's machine, never on GitHub's runners. | [regtests/README.md](../regtests/README.md), [.github/workflows/regtest-selected.yml](../.github/workflows/regtest-selected.yml) |
| DIA halo layout | the host kernel's copy of W3SNL1's work arrays with each frequency row padded by the wrapped neighbouring directions, so that an address `IT(ITH) + (IF(IFR)-1)*NTH` of `INSNL1`'s tables is a row and a fixed shift `(v)` [kokkos/src/ww_kokkos/snl1_team.hpp](../kokkos/src/ww_kokkos/snl1_team.hpp) | Turns the gathers of sections 3 and 4 into contiguous loads with the same values and arithmetic; `make_tables` checks every table entry and keeps the gathers when one does not fit. | [docs/NOAA_PROGRESS_RECORD_202610.md](NOAA_PROGRESS_RECORD_202610.md) |
| wall-clock | elapsed real time, "seconds per forecast hour of `ww3_shel`" `(v)` [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) | The proposal's metric (*tempo de execução*); measured with `SYSTEM_CLOCK`, never `CPU_TIME`. | [bench/README.md](../bench/README.md), [pubs/proposal/pt/03-theme.md](../pubs/proposal/pt/03-theme.md) |
| ASan / UBSan | AddressSanitizer / UndefinedBehaviorSanitizer, `-fsanitize=address,undefined` `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json) | Turned on by the `serial-debug` preset. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| GoogleTest / GTest | Google's C++ test framework, 1.18.0 pinned `(v)` [kokkos/README.md](../kokkos/README.md) | The framework of WW4's tests and of this repo's `L1_test_*` suites of the intro programs and tools; the port has none (ADR-0010). | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md), [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md) |
| L1 / L2 / L3 / L4 | WW4's test levels: unit tests of single functions (`L1_test_*`) / integration tests of modules and interfaces (`L2_test_*`) / functional physics cases / full-model regression `(v)` [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md) | This repo's port had `L1_*` per-kernel tests against captured Fortran until 2026-10-14, when ADR-0010 removed them; its L2 is the WW3 regtest replay (`scripts/ww3-gpu.sh --ww3-gpu --cpu`, `just ww3-gpu-matrix`) `(v)` [kokkos/README.md](../kokkos/README.md); L3/L4 do not exist yet in WW4. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| CTest | CMake's test runner (`ctest --test-dir …`) `(v)` [justfile](../justfile) | Registers every intro program and test suite of `kokkos/`, and, in `regtests/`, one test per entry of WW3's regtest matrix (WFIP-0003); those are WW3's regtests run Fortran against Kokkos, not tests of the port's own (ADR-0010). | [kokkos/README.md](../kokkos/README.md), [regtests/CMakeLists.txt](../regtests/CMakeLists.txt) |
| CMake presets | `CMakePresets.json` configure/build/test presets `serial-debug`, `openmp-release`, `cuda-release`, `cuda-h100-release` (schema 10, CMake ≥ 4.1) `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json) | Choose build type and instrumentation; the backend comes from the shell. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| Ninja | the build generator the presets use `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json) | Also recommended by SWAN's implementation manual. | [course/15-swan.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/15-swan.md) |
| fixed-output derivation | a Nix build whose result is declared by its hash, so a download is checked byte for byte `(v)` [docs/TOOLCHAIN.md](TOOLCHAIN.md) | How picasso's `ww3-regtest-data` fetches NOAA's `ww3_from_ftp` tarball (SHA-256 pinned) for the regtest matrix. | [docs/TOOLCHAIN.md](TOOLCHAIN.md) |
| Nix / flake / devShell / `nix develop` | the reproducible toolchain: a locked nixpkgs revision exposed as development shells `(v)` [docs/TOOLCHAIN.md](TOOLCHAIN.md), [flake.nix](../flake.nix) | `nix develop ./picasso/labs/pratico#ww3` (Serial+OpenMP Kokkos) and `#cuda` (CUDA); the root `flake.nix` builds the PDFs. | [kokkos/README.md](../kokkos/README.md) |
| Docker | a container engine: an image built from a `Dockerfile`, run as an isolated process `(v)` [env/Dockerfile](../env/Dockerfile) | `env/Dockerfile` is an untested CPU-only WW3 image; the Docker smoke rows of `DEV_BENCHMARKS.md` used an apt image instead. | [DEV_BENCHMARKS.md](../DEV_BENCHMARKS.md) |
| pratico | `picasso/labs/pratico`, the pinned WW3 toolchain flake (gfortran 15.3, Open MPI 5.0.10, netCDF, Kokkos, GoogleTest, CMake 4.4.2) `(v)` [docs/TOOLCHAIN.md](TOOLCHAIN.md) | A sparse git submodule; `just ww3` enters its `#ww3` shell. | [justfile](../justfile) |
| publisher | `picasso/labs/publisher`, the pandoc/xelatex toolchain flake for the proposal PDFs `(v)` [flake.nix](../flake.nix) | What `just proposal` and `just pubs` run inside. | [pubs/README.md](../pubs/README.md) |
| just / justfile | the task runner and its recipe file; `just` lists every task `(v)` [README.md](../README.md) | Thin wrappers over `scripts/`; `just rt`, `just build`, `just kokkos-test`, `just l2`, `just profile`, `just nccmp`; `just smoke`, `just smoke-ww3`, `just smoke-ww3-gpu`, `just full-ww3`, `just full-ww3-gpu`, `just coast-ww3`, `just coast-ww3-gpu`, `just smoke-ww4`, `just full-ww4`, `just ww4-parts`, `just profile-case`, `just port-score` (scripts/ww3-gpu.sh, docs/PORT_ASSESSMENT_202610.md); the exception is `just ww3-gpu-matrix`, `just ww3-gpu-matrix-list`, `just ww3-gpu-matrix-fetch` and `just ww3-gpu-matrix-selftest`, which configure and run the CMake/CTest driver in `regtests/`. | [justfile](../justfile) |
| CI | `.github/workflows/ci.yml` `(v)` [README.md](../README.md) | Syntax checks, the Fortran sandbox, markdown link check, the Kokkos serial/OpenMP presets; does not build WW3. | [README.md](../README.md) |
| NetCDF / netCDF-4 / HDF5 | ⚠ Network Common Data Form (not expanded in the repo); netcdf-c 4.10.1, netcdf-fortran 4.4.6, HDF5 1.14.6 pinned `(v)` [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) | The output format of `ww3_ounf`/`ww3_ounp` and the input of `ww3_prnc`; the Fortran bindings (`netcdf.mod`) are compiler-specific. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| nc-config / nf-config | the netCDF-C and netCDF-Fortran configuration scripts; `nc-config --has-nc4` `(v)` `WW3/model/bin/README.md`, `nf-config --prefix` `(v)` [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) | How to find the library when CMake cannot (`NetCDF_ROOT`). | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| ncdump | netCDF's header/data dumper, ships with netcdf-c `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | The zero-dependency way to read output; it never unpacks scaled shorts. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| ncgen / CDL | netCDF's generator, which writes a binary netCDF file from a text description in the network Common data form Description Language, the format `ncdump` prints (the expansion ⚠, not checked against Unidata's manual); ships with netcdf-c, 4.10.1 in the pinned toolchain `(v)` `which ncgen` in `just ww3` | `scripts/coast_case.sh` writes the coast case's forcing and boundary spectra as CDL with awk and turns them into netCDF with `ncgen -k classic`, as WW3's own regtests keep `.cdl` inputs (`WW3/regtests/ww3_tp1.11/input/ww3.Point0_196806_spec.cdl`). | [scripts/coast_case.sh](../scripts/coast_case.sh) |
| `_FillValue` | the netCDF attribute marking never-written cells `(v)` [kokkos/tools/nccmp-tol/README.md](../kokkos/tools/nccmp-tol/README.md) | Cells equal to it (or NaN) are excluded by `nccmp-tol`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| NCO / ncks / ncap2 / ncdiff | the netCDF Operators: subsetting (`ncks -v hs -d time,-1`), arithmetic (`ncap2`), differencing (`ncdiff`) `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md), [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) | In the pinned toolchain (nco 5.3.2) `(v)`; `get_gfs.sh` requires `ncap2`. `just toolchain` does not print it. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| nccmp | the C tool that compares netCDF files bit for bit `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | Not `nccmp-tol`: it knows nothing about tolerances. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| cdo | Climate Data Operators; cdo 2.5.1 in the pinned toolchain `(v)` | `cdo mergetime` is how `get_gfs.sh` concatenates the GRIB forecast hours before `grib_to_netcdf`. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| ecCodes / grib_to_netcdf / grib_copy / grib_ls | ECMWF's GRIB library (2.48.0 pinned) and its command-line tools `(v)` [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md), [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) | GRIB → netCDF for the GFS winds; renames `10u`/`10v` to `u10`/`v10` ⚠. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| GRIB / GRIB2 | ⚠ GRIdded Binary, the WMO meteorological format (not expanded in the repo) | What NOMADS serves; the `NOGRB`/`NCEP2` switches concern GRIB *output*. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| GFS / GEFS | Global Forecast System / Global Ensemble Forecast System, NOAA's deterministic and ensemble global forecasts `(v)` SCN 21-20 and SCN 20-75, <https://www.weather.gov/notification/>, read 2026-10-16 | NOAA's operational 0.25° winds used by example 02; each carries a WW3 wave component (GFS-Wave, GEFS-Wave). | [docs/AWESOME-WW3_202609.md](AWESOME-WW3_202609.md), [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| NOMADS | ⚠ NOAA Operational Model Archive and Distribution System (not expanded in the repo) | Serves GFS GRIB2; `filter_gfs_0p25.pl` subsets it by box and variable. | [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) |
| PNS / SCN / TIN | Public Information Statement / Service Change Notice / Technical Implementation Notice `(v)` <https://www.weather.gov/notification/>, fetched 2026-10-09 | The NWS notices that announce changes: a PNS proposes one and opens comments, an SCN schedules it (usually 30 days ahead); TIN appears only in the 1996–2022 archive. `just noaa-notices` lists the new ones that touch this repository. | [.agents/skills/noaa-notices/SKILL.md](../.agents/skills/noaa-notices/SKILL.md) |
| ERA5 / CDS | ECMWF's reanalysis and the Copernicus Climate Data Store that serves it `(v)` [course/04-forcing.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/04-forcing.md) | The better hindcast product, not used because fetching it needs the Python `cdsapi` client. | [course/08-python.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/08-python.md) |
| GEBCO | ⚠ General Bathymetric Chart of the Oceans (not expanded in the repo) | 15-arc-second global bathymetry, `elevation` negative below sea level, sampled by example 02. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| gridgen / genes_gmd / OceanMesh2D / GMSH / SMS | NOAA-EMC's MATLAB grid and obstruction generator / GMD coefficient fitter / unstructured mesh generators `(v)` [docs/AWESOME-WW3_202609.md](AWESOME-WW3_202609.md) | Grid-preparation tools outside this repo. | [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md), [course/07-physics-choices.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/07-physics-choices.md) |
| pyww3 / WW3-tools / wavespectra / ww3tool / bmi-wavewatch3 / rompy | the Python ecosystem: namelist dataclasses + runner / NOAA's validation toolkit / xarray spectral library / … `(v)` [course/08-python.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/08-python.md) | Known and deliberately not depended on; `WW3-tools` remains the right validation tool. | [course/08-python.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/08-python.md) |
| Ollama / llm / `TRANSLATE_*` | the local model shell (`just ask`, `just pull`) and the translation backend variables `(v)` [justfile](../justfile), [pubs/README.md](../pubs/README.md) | Used only by `scripts/translate_md.py`, never by lab code. | [pubs/README.md](../pubs/README.md) |
| pandoc / xelatex / ABNT / IEEE | the PDF pipeline and its two citation styles (`just book abnt`) `(v)` [justfile](../justfile) | Builds `pubs/` into `pdf/`. | [pubs/README.md](../pubs/README.md) |
| Mermaid | the diagram syntax GitHub renders in Markdown `(v)` [pubs/proposal/mapas-mentais.pt.md](../pubs/proposal/mapas-mentais.pt.md) | The proposal's mind maps and the lesson-13 flowcharts. | [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| SPDX | ⚠ Software Package Data Exchange licence identifiers | `SPDX-License-Identifier: MIT` on the tooling and `LGPL-3.0-or-later` on the translated kernels `(v)` [kokkos/README.md](../kokkos/README.md). | [kokkos/README.md](../kokkos/README.md) |
| LLM / coding agent / Jules / Copilot | large-language-model assistants; WW4's `AGENTS.md` names Jules and Copilot `(v)` [course/14-ww4-and-the-future.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/14-ww4-and-the-future.md) | The typist of lesson 12 and the subject of lesson 13; the FESOM2 port used one under expert direction. | [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| P-cores / E-cores | Intel's performance and efficiency cores on an i9 `(v)` [bench/README.md](../bench/README.md) | Why `--bind-to core --cpu-set 0-15` beats unpinned ranks on a memory-bound model. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| `SYSTEM_CLOCK` / `CPU_TIME` | Fortran intrinsics for wall time / summed CPU time `(v)` [bench/README.md](../bench/README.md) | Use the first; the second sums across threads and makes threading look like a slowdown. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| Amdahl | ⚠ Amdahl's law (not expanded in the repo) | The serial-fraction ceiling that bounds per-member GPU gains and why `ww3_grid` is excluded from timings. | [bench/README.md](../bench/README.md), [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| Unified / Managed Memory | CUDA memory that migrates between host and device implicitly `(v)` [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) | What `-stdpar=gpu` uses and what the agent rules forbid as a way of avoiding transfer design. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| Triton / Triton C / Triton G | OpenAI's Python GPU-kernel language, on its CPU backend (`triton-cpu`) and its NVIDIA GPU backend ⚠ [issue #45](https://github.com/h0ffmann/ww3-gpu/issues/45) | Planned as a second route to the GPU for `W3SDS4`, measured against Fortran and Kokkos. | [README.md](../README.md) |
| NOOA | NVIDIA-labs Object Oriented Agents (`NVIDIA-NeMo/labs-OO-Agents`) `(v)` [PR #25](https://github.com/h0ffmann/ww3-gpu/pull/25) | A Python agent framework evaluated for typed contracts and evidence gates in the port workflow. | [README.md](../README.md) |
| NIM | NVIDIA Inference Microservices, NVIDIA's packaged model-serving containers `(v)` [PR #25](https://github.com/h0ffmann/ww3-gpu/pull/25) | The hosted free tier (build.nvidia.com) and the self-hosted route NOOA's default model uses; a licence applies only in production. | [docs/W3SDS4_TRITON_PLANO_202610.pt.md](W3SDS4_TRITON_PLANO_202610.pt.md) |
| Nsight AI | NVIDIA's AI assistance for CUDA work: a hosted CUDA-docs MCP server, a self-hosted blueprint and an assistant inside Nsight Compute `(v)` [developer.nvidia.com/nsight-ai](https://developer.nvidia.com/nsight-ai) | The measurement weeks of the Triton G arm read the Nsight Compute profile with it. | [docs/W3SDS4_TRITON_PLANO_202610.pt.md](W3SDS4_TRITON_PLANO_202610.pt.md) |
| cuTile / CUDA Tile / TileGym | NVIDIA's tile-based kernel language, its three backends and its example library `(v)` [NVIDIA/TileGym](https://github.com/NVIDIA/TileGym) | A fourth GPU arm only if Triton G stops at its AOT gate; no Hopper support yet, so it runs on the RTX 4090 and not on the H100. | [docs/W3SDS4_TRITON_PLANO_202610.pt.md](W3SDS4_TRITON_PLANO_202610.pt.md) |
| Developer Program / Academic Grant Program / DLI | NVIDIA's free developer account, its faculty-only research grant (H100 hours or RTX PRO GPUs) and its Deep Learning Institute for educators `(v)` [docs/W3SDS4_TRITON_PLANO_202610.pt.md](W3SDS4_TRITON_PLANO_202610.pt.md) | What can be asked for free: the account today, the grant through the advisor when it reopens, teaching material without GPUs. | [docs/W3SDS4_TRITON_PLANO_202610.pt.md](W3SDS4_TRITON_PLANO_202610.pt.md) |
| Antigravity / Consensus / NotebookLM | Google's agent IDE (with its CLI, `agy`, which replaced Gemini CLI for Google AI Pro accounts on 2026-06-18 `(v)` 2026-10-09; it reads `AGENTS.md` and `.agents/skills/`), a peer-reviewed literature search with an MCP server, and Google's notebook over uploaded sources ⚠ [PR #41](https://github.com/h0ffmann/ww3-gpu/pull/41) | Research and agent tooling evaluated next to Claude Code. | [README.md](../README.md) |
| Oh My Pi / omp | Oh My Pi, the coding agent `omp` (can1357/oh-my-pi, MIT), a fork of Mario Zechner's pi `(v)` 2026-11-11, its README at `679691a` | A terminal coding agent that reads the context, skills, commands and MCP servers other harnesses wrote; here it loads `.omp/AGENTS.md`, `.claude/skills`, `.claude/commands`, `.mcp.json` and the hook extension in `.omp/extensions/`. | [CONTRIBUTING.md](../CONTRIBUTING.md) |
| OpenRig / rig / seat / `ww3port` | OpenRig, a control plane for a team of coding agents (`mvschwarz/openrig`, 0.7.7, Apache-2.0): a rig is a team, a seat one agent in a tmux pane; `ww3port` is the claim command WFIP-0007 designs `(v)` piabrota/nix-os `docs/OPENRIG.md` at `72de36b`, 2026-11-11 | The rig `ww3-gpu-port` would run omp seats on piabrota2 that claim rows of `kokkos/PORT_TABLE.tsv` so no routine is worked twice. | [docs/WFIPs/WFIP-0007-openrig-port-factory.md](WFIPs/WFIP-0007-openrig-port-factory.md) |
| Graphify / tree-sitter | a tool that parses a codebase into a queryable graph (`Graphify-Labs/graphify`, PyPI `graphifyy`, Apache-2.0, 0.9.85 tried) and the incremental parser library it uses for code `(v)` [docs/log/2026-10-11-graphify-on-ww3.md](log/2026-10-11-graphify-on-ww3.md), 2026-10-11 | Its code pass makes no model call; on WW3 it gets module `USE` edges right only on preprocessed sources and resolves no call across files, so ADR-0007 uses it to find files, not as evidence. | [docs/ADRs.md#adr-0007](ADRs.md#adr-0007) |
| `ACCESS='STREAM'` | Fortran 2003 stream access: an unformatted file as a byte sequence with no record markers, positioned by `POS=` in bytes from 1 `(v)` gfortran 16.2 program, 2026-10-16 | How `W3IORS` opens `restart.<ext>`; libgfortran does not truncate an existing file on `OPEN` without `STATUS` or after a `WRITE`. | [kokkos/src/ww_kokkos/iors_stream.hpp](../kokkos/src/ww_kokkos/iors_stream.hpp), [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| IOSTAT / `LIBERROR_*` | the Fortran I/O status specifier, and libgfortran's codes for it (`LIBERROR_END` -1, `LIBERROR_BAD_OPTION` 5002, `LIBERROR_BAD_ACTION` 5007; an OS error gives `errno`) `(v)` `gcc/fortran/libgfortran.h`, gcc 16.2.0, and the gfortran program | `EXTIOF` exits with `ERRCODE+1` for IOSTAT > 0 and `ERRCODE` for < 0 on a READ, `ERRCODE` for any nonzero IOSTAT on a WRITE (`w3servmd.F90:895-923`). | [kokkos/src/ww_kokkos/iors_stream.hpp](../kokkos/src/ww_kokkos/iors_stream.hpp), [kokkos/src/ww_kokkos/iogr_unformatted.hpp](../kokkos/src/ww_kokkos/iogr_unformatted.hpp) |
| `FMNMX` | the SASS minimum/maximum instruction of NVIDIA GPUs ⚠ (from `cuobjdump -sass` output, not NVIDIA's documentation) | What `nvcc` makes of `v > 0 ? v : 0` in `iors_va_clamp`; a NaN gives the other operand. | [kokkos/port_report/W3IORS_KOKKOS.md](../kokkos/port_report/W3IORS_KOKKOS.md) |
| libdevice | NVIDIA's device math library, the bitcode that implements `expf`, `logf`, `powf`, `tanhf`, `sincosf` and the other math functions in CUDA device code ⚠ (general knowledge, not read today) | Its results are not glibc's, so a CUDA kernel that calls them may not give the Fortran's bits. Since #178 the kernels `WW_KOKKOS_ALL` runs, and W3OUTG since the routing that followed it, call it only in a CUDA build without `WW_KOKKOS_LIBM`; the other switches' kernels still call it `(v)` [kokkos/src/ww_kokkos/libm_device.hpp](../kokkos/src/ww_kokkos/libm_device.hpp). | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md), [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md), [docs/WFIPs/WFIP-0006-device-libm-bits.md](WFIPs/WFIP-0006-device-libm-bits.md) |
| ifunc / `GLIBC_TUNABLES` | GNU indirect function: a symbol whose implementation glibc picks once, at load time, from the CPU's features; and the environment variable that masks features from that choice (`glibc.cpu.hwcaps=-AVX2,-FMA`) `(v)` glibc 2.44 `sysdeps/x86_64/fpu/multiarch/ifunc-fma.h`, read 2026-10-17 | On x86-64, `expf`, `logf`, `powf`, `sinf`, `cosf`, `sincosf` and `tanh` have an fma build (CPU with FMA and AVX2) and an sse2 build; the Fortran's bits are those of the build the CPU gets. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| CORE-MATH | the INRIA project of correctly rounded libm functions under the MIT licence `(v)` glibc 2.44 `NEWS`, read 2026-10-17 | glibc 2.41 took its `tanhf`, `atan2f`, `log10f`, `acosf`, `asinf` and others, glibc 2.44 its double `tanh`: a device reproduces those bits with any correctly rounded implementation. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| ARM optimized-routines | Arm's library of scalar and vector math routines, "MIT OR Apache-2.0 WITH LLVM-exception" `(v)` its `LICENSE` at `f67e7daa`, read 2026-10-17 | The origin of glibc's `expf`, `logf`, `powf` and `sincosf`; `kokkos/tools/libm_bits/glibc_mathf.hpp` takes the algorithm and tables from it. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| SVML | Intel's Short Vector Math Library, the algorithms behind glibc's x86-64 libmvec (`_ZGVbN4v_expf` and siblings) ⚠ (general knowledge; glibc's `svml_*` file names) | Not the scalar algorithms: libmvec's `expf` and `powf` give other bits, which `W3SDS4` and `W3SPR4` depend on. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| correctly rounded (CR) | a function whose result is the exact value rounded once to the format, the same bits from any correct implementation | The property that makes a host and a device agree without copying an algorithm. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| sm_90 | the H100's (Hopper) architecture target for `nvcc` (`-gencode arch=compute_90,code=sm_90`) `(v)` `nvcc` 12 in the pinned `cuda` shell, 2026-10-17 | `scripts/libm_bits.sh --nvcc` compiles the device check for it and for sm_89. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| DFMA / DMUL / DADD / `rcpps` | the SASS double-precision fused multiply-add, multiply and add of NVIDIA GPUs (from `cuobjdump -sass` output ⚠); x86's approximate packed single reciprocal, specified to a relative error of 1.5 × 2^-12, not to its bits ⚠ (general knowledge) | Counted to show the device code fuses where glibc's fma build does; `rcpps` is why libmvec's `powf` may depend on the CPU vendor. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| stripped library / `.symtab` / debug file (`libc6-dbg`) | an ELF shared object without its full symbol table (`.symtab`), only the exported `.dynsym`; and the separate file, found by the library's build ID under `/usr/lib/debug/.build-id/`, that holds the removed symbols, with its data sections empty (`NOBITS`) `(v)` `readelf -S`, `-s` of Ubuntu 26.04's `libmvec.so.1` and its `libc6-dbg` 2.43 file, 2026-10-18 | Ubuntu ships `libmvec.so.1` stripped, so `gen_tables` does not find `__svml_spow_data` and the CUDA image builds with `WW_KOKKOS_LIBM=OFF`; the Nix glibc 2.44 keeps `.symtab`. | [docs/KOKKOS_LIBM_ON_VS_OFF.md](KOKKOS_LIBM_ON_VS_OFF.md) |
| libquadmath / `__float128` | GCC's IEEE binary128 type and its math library (`tanhq`, `log10q`, `atan2q`) `(v)` g++ 16.2.0 in the pinned `ww3` shell | The reference near a float midpoint in `libm_bits cr`. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md) |
| H100 NVL | an H100 variant with 94 GB of memory per GPU `(v)` RDHPCS Ursa user guide, read 2026-10-16; that it is a PCIe card is general knowledge ⚠ | The GPU of NOAA's Ursa nodes; whether the UFSC node has an NVL, PCIe or SXM H100 is not recorded ⚠. | [docs/H100_OPTIMIZATION_STRATEGY_202610.md](H100_OPTIMIZATION_STRATEGY_202610.md) |
| SYPD | simulated years per (wall-clock) day `(v)` (Koldunov et al. 2026, Fig. 7) | Throughput unit of climate runs; FESOM2-Kokkos reached 1.3 to 3.5 SYPD at 32 GPU nodes. | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |
| A100 / MI250X | NVIDIA's Ampere data-centre GPU, 80 GB on Levante / AMD's GPU of two compute dies, which the runtime sees as two devices `(v)` (Koldunov et al. 2026, §6, §6.3) | The FESOM2 port's development GPU and its AMD target through Kokkos's HIP backend; neither is used here. | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |
| ABI | application binary interface: the calling convention, symbol names and data layout two separately compiled pieces of code agree on ⚠ (general knowledge) | Here, the `bind(C)` entry points of `ww_kokkos_c.hpp` with `REAL(C_FLOAT)` arguments; an 8-byte default `REAL` would need another one `(v)` `model/src/w3kokkosmd.F90:30-31`. | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |
| MPI_ABORT | the MPI call that ends every process of a communicator ⚠ (general knowledge) | What WW3's `EXTCDE` calls on `MPI_COMM_WORLD` for a non-zero exit code, so a failed Kokkos call stops every rank `(v)` `model/src/w3servmd.F90:1200`. | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |
| map_device_id_by | a Kokkos initialization setting that chooses how a process picks its GPU `(v)` `include/impl/Kokkos_InitializationSettings.hpp:33` of Kokkos 5.2.2; its default not read ⚠ | Overridden by the shim, which sets the device id from `WW_KOKKOS_DEVICE_ID`, else the node-local rank, else 0. | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |
| MPI_COMM_SPLIT_TYPE | the MPI-3 call that splits a communicator into subgroups by a hardware key; `MPI_COMM_TYPE_SHARED` groups the ranks that share memory, one node `(v)` read in `model/src/w3initmd.F90:758-771` at `WW3@41dccdfb`, 2026-12-04 | `W3INIT` splits `MPI_COMM_WORLD` with it and reports the node-local rank to `ww_kokkos_local_rank`, so each rank picks its own device without launcher help (PATCH.md section 43). | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `fcheck` | FESOM2's result check: compares global means of a test run against "truth values" in the setup's `setup.yml` `(v)` (FESOM/fesom2 `9271ae92`, `setups/test_pi/setup.yml:58-64`, `.github/workflows/fesom2_main.yml`); the tool is not in that repository, so its tolerance is ⚠ | FESOM2's regression check in CI, which the port paper does not mention. | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |
| PAREN_EXPR | the GIMPLE node gfortran emits for a Fortran parenthesis, which the optimiser may not reassociate `(v)` read in the `-fdump-tree-optimized` of `w3updtmd.F90`, 2026-11-12 | Where the Fortran's parentheses fix an order, the C++ keeps it with the same grouping (or `__builtin_assoc_barrier`). | [kokkos/port_report/W3UBPT_KOKKOS.md](../kokkos/port_report/W3UBPT_KOKKOS.md) |
| `_gfortran_matmul_r8` | libgfortran's matrix product of `REAL(8)` that gfortran calls for `MATMUL` `(v)` read in the `-O3` object of `w3sbs1md.F90`, 2026-11-12 | `W3SBS1` calls `MATMUL` at `w3sbs1md.F90:289-295`; the C++ `matmul_tn` calls this symbol with the Fortran's own descriptors, because its sum order is the library's, not a loop's (host only, needs libgfortran at link, GCC 8 or later descriptor layout ⚠). | [kokkos/port_report/W3SBS1_KOKKOS.md](../kokkos/port_report/W3SBS1_KOKKOS.md) |


## This repository's own names

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| `routing` / `scripts/route.py` / `just route` | the skill and its standard-library tool that answer "where is it" in one bounded call: `term`, `where`, `docs`, `why`, `section` `(v)` [.agents/skills/routing/SKILL.md](../.agents/skills/routing/SKILL.md) | The ww3-gpu adaptation of marola's MIP-0084 and MIP-0085 routing: indexes built from `git ls-files` per call, output capped at 40 lines, a locator and never evidence. | [AGENTS.md](../AGENTS.md#skills-and-agents), [CONTRIBUTING.md](../CONTRIBUTING.md#skills-and-agents) |
| `bench/results/` | result records `(v)` [bench/README.md](../bench/README.md) | One JSON record per measured study (machine, toolchain, commit, parity status, each run's command); `scripts/results.py` generates the tables that quote it and refuses a timing without a passed WW3 regtest replay (`regtest`), or, for a record made before 2026-10-14, the `l1` of its day. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| coast case / `scripts/coast_case.sh` | the third case of `scripts/ww3-gpu.sh` (`smoke`, `full`, `coast`): 80 x 50 Cartesian cells of 5 km with `FLCK` on, hourly currents, water levels and ice concentration through `ww3_prnc`, boundary spectra on the west edge through `ww3_bounc`, and an intertidal strip that dries `(v)` [kokkos/tests/fixtures/coast/](../kokkos/tests/fixtures/coast/) | Exercises the paths `full` and `smoke` never take: `W3QCK2` inside `W3KTP3`, `W3UCUR`, `W3ULEV` with drying, `W3UICE`, `W3UBPT`. Its namelists are in the fixture; the depth, the mask and the forcing are generated by the script. | [bench/README.md](../bench/README.md), [scripts/ww3-gpu.sh](../scripts/ww3-gpu.sh) |
| `docker/Dockerfile` / `just dbuild` / `just drun` / `just d<recipe>` / `WW3GPU_PREBUILT` | the Ubuntu runtime image and its recipes (`scripts/docker.sh`), and the variable that makes `scripts/ww3-gpu.sh` run prebuilt programs `(v)` [docker/Dockerfile](../docker/Dockerfile) | Ubuntu 26.04, no Nix: the build stage compiles Kokkos 5.2.2, the port, `nccmp-tol`, WW3 with and without `KOKKOS`, and WW4; the image keeps the programs, their runtime libraries and the case inputs. CPU only. | [README.md](REPO_GUIDE_202611.md#2--the-docker-image) |
| `docs/log/` | the research log `(v)` [docs/log/README.md](log/README.md) | Dated, append-only entries of what was tried, negative results included. | [AGENTS.md](../AGENTS.md) |
| devcontainer / `agent_env.sh` | Development Container spec (`.devcontainer/devcontainer.json`) and the script it and the `SessionStart` hook run `(v)` [scripts/agent_env.sh](../scripts/agent_env.sh) | Sets a fresh container up for the gates: just, shellcheck, gfortran, PyYAML and `picasso` over https. | [AGENTS.md](../AGENTS.md), [.claude/hooks/session-start.sh](../.claude/hooks/session-start.sh) |
| spike / SPIKE-NNN | a time-boxed investigation that answers a question rather than ships a change `(v)` [.github/ISSUE_TEMPLATE/spike.yml](../.github/ISSUE_TEMPLATE/spike.yml) | An issue whose output is findings and WFIPs to open; SPIKE-001 is #65. | [CONTRIBUTING.md](../CONTRIBUTING.md) |
| WFIP | Wave Forecaster Improvement Proposal `(v)` [docs/WFIPs/TEMPLATE.md](WFIPs/TEMPLATE.md) | This repo's numbered design doc for a non-trivial change, on the shape of marola's MIP, tied to a proposal deliverable (D1–D6) and carrying its definition of done in §7; `scripts/wfip.py` builds the index. | [docs/WFIPs/README.md](WFIPs/README.md), [AGENTS.md](../AGENTS.md) |
| A2A / `para:*` | agent to agent: messages between the Claude projects Marola Agent and Wave Forecaster Agent `(v)` [AGENTS.md](../AGENTS.md#messages-between-claude-projects) | Issues titled `[A2A] …` in `h0ffmann/ww3-gpu` or `marola-dev/marola`; the `para:marola` / `para:wave-forecaster` label names the project whose turn it is to answer. | [AGENTS.md](../AGENTS.md) |
| routine (Claude) | a stored prompt the Claude service fires on a cron schedule or by hand, waking a session of the project that created it, with that project's repositories and memory `(v)` [course/19-two-agents-one-issue-tracker.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/19-two-agents-one-issue-tracker.md) | Each A2A project answers its own `para:*` label from a routine; the prompt lives on the service, not in git. | [course/19-two-agents-one-issue-tracker.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/19-two-agents-one-issue-tracker.md) |
| D1–D6 | the six deliverables of the proposal, one per specific objective `(v)` [docs/WFIPs/README.md](WFIPs/README.md#proposal-deliverables) | The ids a WFIP's **Deliverable** row names; `wfip.py check` rejects any other. | [pubs/proposal/pt/06-objective.md](../pubs/proposal/pt/06-objective.md) |
| resident `VA` / `ww_va_host_read` / `ww_va_host_write` / `ww_va_device` / `WW_KOKKOS_VA_RESIDENT` / `WW_KOKKOS_VA_COUNT` | the device-resident spectrum of WFIP-0005 and its sync protocol: three states (`HOST`, `DEVICE`, `BOTH`), one call before every host statement of `W3WAVE` that reads or writes `VA`, a diagnostic flag that forces the copies on the CPU and a counter that prints the traffic line `(v)` [docs/WFIPs/WFIP-0005-device-resident-step.md](WFIPs/WFIP-0005-device-resident-step.md) §5.2 | Designed, not built: Draft. | [docs/WFIPs/WFIP-0005.tasks.md](WFIPs/WFIP-0005.tasks.md) |
| DoD | definition of done `(v)` [docs/WFIPs/TEMPLATE.md](WFIPs/TEMPLATE.md) | The `- [ ]` checklist of a WFIP's §7, one verifiable outcome with its command per box; the index shows the ticked share. | [docs/WFIPs/README.md](WFIPs/README.md) |
| ww3-gpu (ex ww-lab) | the GitHub repository `h0ffmann/ww3-gpu` `(v)` [README.md](../README.md); the `justfile` header and `flake.nix` still say `ww3-lab` / `ww-lab` `(v)` | This repo: course, examples, switches, the Kokkos port and the proposal, cited as `[@wwlab]` in the proposal. | [pubs/proposal/pt/07-methodology.md](../pubs/proposal/pt/07-methodology.md) |
| `(v)` / `⚠` | "verified against a source I actually fetched" / "I could not verify this; check it before trusting it" `(v)` [README.md](../README.md) | The repo-wide honesty convention, used in this glossary too; confirming a `⚠` is the most useful contribution. | [CONTRIBUTING.md](../CONTRIBUTING.md) |
| the ladder (*escada*) | the proposal's four steps in fixed order: 1 compile options, 2 run configuration, 3 modern Fortran, 4 C++/Kokkos kernels for the GPU `(v)` [pubs/proposal/pt/04-scope.md](../pubs/proposal/pt/04-scope.md) ("Quatro etapas … executadas nesta ordem"), *rungs* in the English proposal `(v)` [pubs/proposal/en/06-objective.md](../pubs/proposal/en/06-objective.md) | Lessons 09–13 follow it; each rung is gated by parity with the one before. | [course/README.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/README.md), [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| etapas 1–4 / steps 1–4 | *Opções de compilação* / *Configuração da execução* / *Refatoração dirigida em Fortran moderno* / *Reescrita de kernels em C++/Kokkos e execução em GPU* `(v)` [pubs/proposal/pt/04-scope.md](../pubs/proposal/pt/04-scope.md) | Step 1–2 are lesson 09, step 3 lesson 10, step 4 lessons 11–13. | [pubs/proposal/pt/08-schedule.md](../pubs/proposal/pt/08-schedule.md) |
| critérios de concordância / agreement criteria (until 2026-09: critérios de paridade, parity gates) | bit-for-bit via WW3's matrix for step 1–2 options that keep the arithmetic (process/thread layout, FP-neutral flags); per-field tolerances for options that change the solution (compiler, FMA, forcing interpolation, time step, outputs) and for steps 3–4, which also need per-routine tests `(v)` [pubs/proposal/pt/07-methodology.md](../pubs/proposal/pt/07-methodology.md); "Agreement criteria and order of the tests" in [pubs/proposal/en/07-methodology.md](../pubs/proposal/en/07-methodology.md) `(v)` | A change that fails the criterion is not merged. | [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) ("The ladder and its gates") |
| comparador por campo / per-field comparator | the netCDF field-by-field comparator with versioned tolerances the proposal builds `(v)` [pubs/proposal/pt/07-methodology.md](../pubs/proposal/pt/07-methodology.md) | Implemented as `nccmp-tol`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| execução de referência congelada / frozen reference run | code revision, switch file, namelists, grid and forcing frozen and documented at the start `(v)` [pubs/proposal/mapas-mentais.pt.md](../pubs/proposal/mapas-mentais.pt.md), [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) | Every number in the course is relative to it. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| escada de residência de dados / data-residency ladder | the four steps by which host↔device copies disappear: 1 copy `VA` in/out per call, 2 `VA` + tables resident, 3 propagation and halos on device, 4 member dimension `(v)` [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) ("The data-residency ladder", from `AGENTS_KOKKOS` §3.4). ⚠ The Portuguese phrase itself does not occur in `pubs/`; the proposal speaks of the state "resident on the device" (*residentes no dispositivo*) | The plan for making the phase-1 copy disappear; step 2 is where the OpenACC port stalled. | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md), [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| validação em escada / validation ladder (FESOM2 recipe) | Fortran → reference C → Kokkos serial (bit-identical to the C) → Kokkos CUDA (statistical comparison), each rung checked against the one below `(v)` [pubs/proposal/pt/07-methodology.md](../pubs/proposal/pt/07-methodology.md), [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) | Collapsed to "bit-identical to the Fortran fixture" for `W3SNL1`; since ADR-0010 the rungs of the Kokkos code are checked only inside WW3's regtests. | [pubs/proposal/mapas-mentais.pt.md](../pubs/proposal/mapas-mentais.pt.md) |
| chave de execução / runtime switch | one binary, two paths, selected by a flag read once at start-up `(v)` [pubs/proposal/pt/07-methodology.md](../pubs/proposal/pt/07-methodology.md), [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) | `WW_KOKKOS_SNL1` → `KOKKOS_SNL1` is the implementation. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| phase 1 / phase 2 (port phases) | the memory contract of a ported routine: phase 1 copies the spectrum host→device and back per call, phase 2 keeps `VA` resident `(v)` [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md); `AGENTS_KOKKOS` §3.6 numbers phases 0–5 `(v)` | Every routine starts at phase 1 because that is what can be validated one call at a time. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| "translate, do not improve" | the phase-1 rule: same expressions, order and float32 arithmetic `(v)` [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md), [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) §1.5 | Any algorithmic change is a separate PR with its own L2 evidence. | [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| definition of done (six items) | kernel with heritage header; `bind(C)` shim + Fortran interface; L1 test with justified tolerances (withdrawn by ADR-0010); L2 replay of the smallest regtest, with the regtest matrix of WFIP-0003; timing line in `PORT_STATUS.md`; property test where physics allows `(v)` [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) §1.5 | What a port PR must contain. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| AGENTS_KOKKOS | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md), "Operating coding agents on a phased WW3 → modern C++ / Kokkos port", written to be dropped in as `AGENTS.md` `(v)` | The rules (§1), ranked port list (§2), interop contract and residency ladder (§3) lessons 11–13 cite by section. | [course/13-bulk-porting-with-agents.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/13-bulk-porting-with-agents.md) |
| KOKKOS_H100_PLAN | [docs/KOKKOS_H100_PLAN_202609.md](KOKKOS_H100_PLAN_202609.md), the single-H100 port plan with the full `model/src` repository map `(v)` | Source of the "239 preprocessor guards in `w3srcemd.F90`" count and the Kokkos-vs-SYCL decision. | [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) |
| ADR-0001 | [docs/ADRs.md#adr-0001](ADRs.md#adr-0001), the decision record on whether the GPU port adopts a proof language `(v)` | No: bit-for-bit claims are settled by exhaustive sweeps, GIMPLE diffs and SMT `QF_FP` queries; it covers the Kokkos, Triton and WeatherNext 3 scenarios. ADRs are indexed in [docs/ADRs.md](ADRs.md). | [docs/BITWISE_PROOF_202610.md](BITWISE_PROOF_202610.md) |
| ADR-0002 | Architecture Decision Record 0002, port order is measured wall time `(v)` [docs/ADRs.md#adr-0002](ADRs.md#adr-0002) | Routines are ported most expensive first, by the committed profile; Accepted. | [AGENTS.md](../AGENTS.md) |
| ADR-0003 | Architecture Decision Record 0003, the repository is a book `(v)` [docs/ADRs.md#adr-0003](ADRs.md#adr-0003) | The repository's public form is a book in progress on agentic coding and agentic research; the lab's rules do not change; Accepted. | [README.md](../README.md) |
| ADR-0004 | Architecture Decision Record 0004, the book's channels `(v)` [docs/ADRs.md#adr-0004](ADRs.md#adr-0004) | GitHub as source and first page, the PDF per release on Zenodo, a free Leanpub edition generated by CI on the `leanpub` branch, a website on GitHub Pages; ends with the measured results of the repositioning PR; Accepted. | [docs/LEANPUB_202610.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/docs/LEANPUB_202610.md) |
| ADR-0005 | Architecture Decision Record 0005, the Claude project's settings in the repository `(v)` [docs/ADRs.md#adr-0005](ADRs.md#adr-0005) | The project's instructions, repositories, session defaults, environment and routines are a dated snapshot in `.claude/project/`; memory, connectors and secrets are not; Accepted. | [.claude/project/README.md](../.claude/project/README.md) |
| ADR-0007 | Architecture Decision Record 0007, Graphify as a WW3 locator `(v)` [docs/ADRs.md#adr-0007](ADRs.md#adr-0007) | Graphify lists the modules a WW3 file uses and the symbols it defines, built offline on sources preprocessed for a named switch at the pin; it finds files to open, while citations come from the file and callers from `grep`; Proposed. | [docs/log/2026-10-11-graphify-on-ww3.md](log/2026-10-11-graphify-on-ww3.md) |
| ADR-0010 | Architecture Decision Record 0010, the Kokkos port validated by WW3's regtests only `(v)` [docs/ADRs.md#adr-0010](ADRs.md#adr-0010) | The port has no tests of its own (no L1 test, GoogleTest or captured fixture of a ported routine); WW3's regtests, Fortran routine against Kokkos routine on the CPU, are its only tests; the owner's rule of 2026-10-14; Accepted. | [AGENTS.md](../AGENTS.md), [docs/log/2026-10-14-kokkos-regtests-only.md](log/2026-10-14-kokkos-regtests-only.md) |
| WFIP-0002 | the WFIP that builds the book `(v)` [docs/WFIPs/WFIP-0002-lab-as-a-book.md](WFIPs/WFIP-0002-lab-as-a-book.md) | Parts and front matter, `scripts/check_listings.py`, the PDF on each release, three new chapters; translated from marola's MIP-0014. | [docs/WFIPs/README.md](WFIPs/README.md) |
| WFIP-0003 | the WFIP that runs the Kokkos DIA through WW3's own regtest harness `(v)` [docs/WFIPs/WFIP-0003-kokkos-regtest-matrix.md](WFIPs/WFIP-0003-kokkos-regtest-matrix.md) | Every serial `NL1` entry of `matrix.base`, run with the Fortran and the Kokkos DIA from one executable and compared by `test.comp` and `nccmp-tol`; Draft. | [docs/ADRs.md#adr-0010](ADRs.md#adr-0010) |
| BITWISE_PROOF | [docs/BITWISE_PROOF_202610.md](BITWISE_PROOF_202610.md), the plan to prove the Fortran → C → C++/Kokkos translation bit for bit, rung by rung, with one page per proof tool under [docs/proof/](proof/README.md) `(v)` | Exhaustive sweeps, GIMPLE diffs and SMT queries now; ESBMC, Alive2 and TLA+ later; interactive provers not for this project ([ADR-0001](ADRs.md#adr-0001)). Its pilot is `proof/snl1_cons/`. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| `proof/` | `snl1_cons/` (section 1 of `W3SNL1`, Fortran against the port on all 2^32 inputs of `KDMEAN`, `run.sh`) and `smt/` (two SMT-LIB queries over IEEE-754 from sections 3 and 4) `(v)` [docs/BITWISE_PROOF_202610.md](BITWISE_PROOF_202610.md) §4 | The runnable half of the proof plan: gfortran and g++ only, no Kokkos. | [docs/proof/README.md](proof/README.md) |
| AWESOME-WW3 | [docs/AWESOME-WW3_202609.md](AWESOME-WW3_202609.md), the curated link list `(v)` | Where every third-party tool named in the course is catalogued. | [README.md](../README.md) |
| `switch_lab_shrd` / `switch_lab_mpi` / `switch_lab_st6` | the lab's serial / `DIST MPI` / `ST6`+`FLX4` switch files `(v)` [switches/README.md](../switches/README.md) | Reasonable defaults assembled from documentation, not copies of upstream files; five of their keys are inert (see [WW3 switches](#ww3-switches)). | [switches/README.md](../switches/README.md) |
| `kokkos/` | the C++/Kokkos half of the lab: one CMake tree, one backend per preset `(v)` [kokkos/README.md](../kokkos/README.md) | `src/ww_kokkos` (kernels), `src/fortran_iface` (shim), `intro/`, `tests/`, `tools/`. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| `ww_kokkos` | the portable kernel library target (kernels + C ABI), built with `-ffp-contract=off` `(v)` [kokkos/CMakeLists.txt](../kokkos/CMakeLists.txt) | What every test, tool and intro program links. | [kokkos/README.md](../kokkos/README.md) |
| `ww_kokkos_f` | the Fortran interface module target (`w3kokkosmd.F90`), built separately because it is meant to be copied into `WW3/model/src` `(v)` [kokkos/README.md](../kokkos/README.md) | Needs `WW_ENABLE_FORTRAN`. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `ww_intro_01` … `ww_intro_06` | the self-checking intro programs, one Kokkos concept each, registered as CTest cases `intro_NN` `(v)` [kokkos/intro/CMakeLists.txt](../kokkos/intro/CMakeLists.txt) | Views, `parallel_for`, reduce/scan, layouts and mirrors, team scratch, `bind(C)` interop. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| `snl1_config.hpp` / `snl1_tables.{hpp,cpp}` / `snl1_dia.{hpp,cpp}` | `ww::snl1::Config` (the `W3GDATMD` inputs), `Tables` + `make_tables()` (= `INSNL1`, host, once per grid), `snl1()` (= `W3SNL1`, device, per call) `(v)` [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) | The DIA port, LGPL-3.0-or-later like its source. | [kokkos/src/ww_kokkos/](../kokkos/src/ww_kokkos/) |
| `"srce.snl1.dia"` | the kernel launch label `(v)` [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) | Maps the profile back to the WW3 routine it replaces (`AGENTS_KOKKOS` §1.3). | [docs/AGENTS_KOKKOS_202609.md](AGENTS_KOKKOS_202609.md) |
| `real.hpp` / `ww::Real` | `float`, WW3's default `REAL` `(v)` [kokkos/src/ww_kokkos/real.hpp](../kokkos/src/ww_kokkos/real.hpp) | The state precision; every literal is `static_cast<Real>`. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| `spectrum_fixtures.hpp` / `ww::jonswap` | the JONSWAP × cos² synthetic spectrum as a `KOKKOS_INLINE_FUNCTION` `(v)` [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) | The JONSWAP sea state on the C++ side, used by the lesson-11 intro programs; the port's L1 tests that also used it were removed (ADR-0010). | [kokkos/src/ww_kokkos/spectrum_fixtures.hpp](../kokkos/src/ww_kokkos/spectrum_fixtures.hpp) |
| `fixture_io.{hpp,cpp}` / `ww::fixture::load()` | the one reader of the binary fixture layout; subtracts one from every 1-based index `(v)` [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) | Used by `ww_bench_snl1` since the port's tests were removed (ADR-0010). | [kokkos/src/ww_kokkos/fixture_io.hpp](../kokkos/src/ww_kokkos/fixture_io.hpp) |
| `ww_kokkos_c.hpp` / `snl1_shim.cpp` / `w3kokkosmd.F90` | the C ABI declarations / their implementation (ownership, lifetime, errors) / the `ISO_C_BINDING` mirror `MODULE W3KOKKOSMD` `(v)` [kokkos/README.md](../kokkos/README.md) | The `bind(C)` boundary; nothing in it can throw. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| W3KOKKOSMD / W3KOKKOS_SETUP / KOKKOS_SNL1 | the Fortran module, its set-up routine, and the `LOGICAL` the inner loop reads `(v)` `model/src/w3kokkosmd.F90` of the `WW3/` fork | Written to be dropped into `WW3/model/src` unchanged. | [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) |
| `ww_kokkos_init` / `ww_kokkos_finalize` / `ww_snl1_init` / `ww_snl1` / `ww_snl1_enabled` / `ww_snl1_last_error` | the six C entry points: start the runtime (idempotent) / release buffers / build tables once per grid / run `W3SNL1` for `npts` points / report the env switch / status of the last call `(v)` [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) | `ww_snl1` is `void` because a Fortran `CALL` cannot read a return value. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `ww_kokkos_local_rank` | the C entry point that takes the node-local rank and size Fortran computed with `MPI_COMM_SPLIT_TYPE`, before `ww_kokkos_init`; an out-of-range pair is reported and ignored `(v)` [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) | Selects the device when `WW_KOKKOS_DEVICE_ID` is unset and caps the Kokkos OpenMP pool at the cores per rank (PATCH.md section 43). | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_OK` … `WW_KOKKOS_ERR_RUNTIME` | the `WwKokkosStatus` codes 0–4: ok / not initialised / bad shape / kernel threw / Kokkos failed `(v)` [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) | What `ww_snl1_last_error()` returns. | [kokkos/README.md](../kokkos/README.md) |
| `WW_KOKKOS_SNL1` | environment variable, `=1` makes `ww_snl1_enabled()` return 1 so the patched `W3SRCE` calls the port `(v)` [kokkos/README.md](../kokkos/README.md) | The runtime switch; `L2_replay.sh` flips it between the two runs. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `WW_KOKKOS_SDS4` / `WW_KOKKOS_SIN4` / `WW_KOKKOS_SPR4` / `WW_KOKKOS_ST4_TABLES` / `WW_KOKKOS_ST4_COUNT` | environment variables of the ST4 port, read once by `ww_st4_enabled()`, all default 0 or unset; `WW_KOKKOS_ST4_TABLES` is opt-in since 2026-10-17, so `WW_KOKKOS_ALL=1` reads the Fortran's tables instead of rebuilding them (`kokkos/src/fortran_iface/part_flags.cpp`) `(v)` [kokkos/src/fortran_iface/st4_shim.cpp](../kokkos/src/fortran_iface/st4_shim.cpp) | One flag per routine (`W3SDS4`, `W3SIN4`, `W3SPR4` with `CALC_USTAR`), so the regtests can switch on one routine at a time; `WW_KOKKOS_ST4_TABLES=1` builds the ST4 tables in C++ instead of copying them from the Fortran; `WW_KOKKOS_ST4_COUNT` prints the spectra each routine computed. Implemented, not regtested (2026-10-15). | [docs/ST4_KOKKOS_PLAN_202610.md](ST4_KOKKOS_PLAN_202610.md) |
| `RPAR` / `IPAR` | real and integer parameter arrays `(v)` [kokkos/src/ww_kokkos/st4_params.hpp](../kokkos/src/ww_kokkos/st4_params.hpp) | The ST4 scalars of WW3's `SRCP` derived type, packed by the Fortran into a `REAL(C_FLOAT)` and an `INTEGER(C_INT)` array, because no derived type crosses the `bind(C)` boundary; each index is a named constant on both sides (`R_*`, `I_*`; the arrays travel separately under `A_*` ids). | [docs/ST4_KOKKOS_PLAN_202610.md](ST4_KOKKOS_PLAN_202610.md) |
| `ww_st4_init` / `ww_st4_set_real` / `ww_st4_set_int` / `ww_st4_commit` / `ww_sds4` / `ww_sin4` / `ww_spr4` / `ww_st4_enabled` / `ww_st4_last_error` | the C entry points of the ST4 port: configure a grid (scalars, then each array with its LBOUND and SHAPE, then commit), run a routine on `npts` points, read a flag, read the last status `(v)` [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) | Status codes 5 (`WW_KOKKOS_ERR_UNSUPPORTED`, `W3_FLX5`) and 6 (`WW_KOKKOS_ERR_TABLE`) extend the SNL1 ones. | [kokkos/port_report/W3SDS4_KOKKOS.md](../kokkos/port_report/W3SDS4_KOKKOS.md) |
| libmvec / `_ZGVbN4vv_powf` | glibc's vector math library: SIMD versions of `powf`, `expf` and others (`_ZGVbN4vv_powf` takes four floats in one SSE register) that gfortran `-O3` calls inside vectorised loops `(v)` [kokkos/src/ww_kokkos/st4_libmvec.hpp](../kokkos/src/ww_kokkos/st4_libmvec.hpp) | Its results differ from scalar libm by up to 3 ULP, so five ST4 loops are bit for bit only when the port calls it with the same grouping of four; no device has it. | [kokkos/port_report/W3SDS4_KOKKOS.md](../kokkos/port_report/W3SDS4_KOKKOS.md) |
| `__powisf2` | libgcc's `float` raised to an `int` power, the call gfortran emits for `x**n` with a variable `INTEGER` `n` (`__builtin_powif`) `(v)` [kokkos/port_report/LFACTOR_KOKKOS.md](../kokkos/port_report/LFACTOR_KOKKOS.md) | Not `powf`: the port calls the same libgcc function on the host and writes its algorithm out for the device; for a small constant `n` at `-O3` gfortran expands the power into multiplications instead. | [kokkos/port_report/INSIN4_KOKKOS.md](../kokkos/port_report/INSIN4_KOKKOS.md), [kokkos/port_report/W3SREF_KOKKOS.md](../kokkos/port_report/W3SREF_KOKKOS.md) |
| `cexp` / `cabs` / `_gfortran_pow_c8_i4` | glibc's complex exponential and complex modulus, and libgfortran's `COMPLEX(8)` raised to an `INTEGER(4)` power: what gfortran calls for `EXP` of a `COMPLEX(8)`, for `ABS` of one, and for `z**n` `(v)` [kokkos/port_report/CMPLX_SINH_KOKKOS.md](../kokkos/port_report/CMPLX_SINH_KOKKOS.md), [kokkos/port_report/FINDROOTS_NR_KOKKOS.md](../kokkos/port_report/FINDROOTS_NR_KOKKOS.md), [kokkos/port_report/FUNCD_FDERIV_KOKKOS.md](../kokkos/port_report/FUNCD_FDERIV_KOKKOS.md) | The pinned glibc's `cabs` jumps to `hypot`; `_gfortran_pow_c8_i4` is binary powering from (1, 0) without `__muldc3`'s NaN recovery. On the host the port reaches the same code: `std::exp` of a complex double lowers to `cexp`, `Kokkos::hypot` to glibc's `hypot`, and a loop repeats `_gfortran_pow_c8_i4`'s products. A GPU has no glibc, so there `cexp` and `hypot` are CUDA's and the bit-for-bit rule is not expected to hold ⚠ (not compiled for CUDA). | [kokkos/port_report/CMPLX_SINH_KOKKOS.md](../kokkos/port_report/CMPLX_SINH_KOKKOS.md), [kokkos/port_report/FINDROOTS_NR_KOKKOS.md](../kokkos/port_report/FINDROOTS_NR_KOKKOS.md) |
| SLP | superword-level parallelism: GCC's vectoriser of straight-line code (`-fopt-info-vec` reports "basic block part vectorized"), as opposed to loop vectorisation `(v)` [kokkos/src/ww_kokkos/snl3_tables.hpp](../kokkos/src/ww_kokkos/snl3_tables.hpp) | In `INSNL3` it computes four `LOG`s with libmvec for the stored indices while keeping scalar `logf` for the exponents of the weights, so the port computes both. | [kokkos/port_report/INSNL3_KOKKOS.md](../kokkos/port_report/INSNL3_KOKKOS.md) |
| `WW_KOKKOS_SRCE` / `WW_KOKKOS_SRCE_COUNT` | environment variables of the W3SRCE port: `=1` makes `ww_srce_enabled()` return 1 so `W3WAVE` calls the Kokkos `W3SRCE`, with every source term it calls; the count prints the spectra integrated at exit, and the batched calls, launches and points `(v)` [kokkos/src/fortran_iface/srce_shim.cpp](../kokkos/src/fortran_iface/srce_shim.cpp) | Default unset, so WW3 runs the Fortran |
| `WW_KOKKOS_SRCE_BATCH_MIB` | environment variable of `ww_srce_batch`: the most MiB its device buffers may hold; a time step with more points runs in chunks, one launch each `(v)` [kokkos/src/fortran_iface/srce_shim.cpp](../kokkos/src/fortran_iface/srce_shim.cpp) | Default 1024 on Serial and OpenMP, 128 on a device, so one launch stays under the display watchdog of a GPU that drives a screen (PATCH.md section 19, an estimate ⚠); a value that is not a positive integer is reported and ignored |
| `WW_KOKKOS_SRCE_TEAM_SIZE` | CUDA-only request for the number of threads in each W3SRCE team, 1 to 1024; `0` or `AUTO` selects `Kokkos::AUTO`; unset or invalid selects 64; host backends ignore it `(v)` [kokkos/src/fortran_iface/srce_shim.cpp](../kokkos/src/fortran_iface/srce_shim.cpp) | Tuning input added 2026-12-05; the logged `AUTO`/32/64/128/256 sweep was run under high host load and is diagnostic only ⚠ [docs/log/2026-12-05-cuda-srce-team-parallel.md](log/2026-12-05-cuda-srce-team-parallel.md); assigning independent work to another team size preserves each bin's arithmetic order `(v)`, [PATCH.md section 19](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_SRCE_STAGED` / input shadow | a diagnostic of `ww_srce_batch_va`, read once: `=1` makes a host backend stage the per-step inputs (`BJSEA`, `BWN1`, `BCG1`, `BPIN`, `BPSC`, `BWC`, `BTB`, `BTI`) into the batch buffers as a device does, skipping an input whose bits equal its *shadow* (the host copy of what the buffer holds, compared with `memcmp`), instead of reading them in place; a wrong skip would show as a stale input in the output. With `WW_KOKKOS_SRCE_COUNT=1` the shim prints the input copies and bytes H2D, the unchanged inputs, and the copies back D2H, projected for a device on a host backend `(v)` [kokkos/src/fortran_iface/srce_shim.cpp](../kokkos/src/fortran_iface/srce_shim.cpp) | Default unset: on Serial and OpenMP the kernel reads and writes the caller's packed arrays in place, with no copy (WFIP-0005 unit 4). | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| resident VA / `ww_va_host_read` / `ww_va_host_write` / `ww_va_device` / `ww_va_report` / `ww_srce_batch_va` | the device copy of the spectrum `VA(NSPEC,0:NSEALM)` that lives for the run (WFIP-0005), with a state per grid saying which copy holds the newer bits (`HOST`, `DEVICE`, `BOTH`); the C calls W3WAVE makes before a host read or write of `VA`, the one a kernel shim makes before reading the device copy, the traffic report, and the batched `W3SRCE` that works in place on the device copy `(v)` [kokkos/src/fortran_iface/resident_c.hpp](../kokkos/src/fortran_iface/resident_c.hpp) | The protocol of `Kokkos::DualView` (modify, sync) over WW3's own array; with no kernel on the device copy no call copies anything. Wrapped by `W3KOKKOS_VA_HOST_READ` / `_WRITE` in `w3kokkos_residentmd.F90` on the fork. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_VA_RESIDENT` / `WW_KOKKOS_VA_COUNT` | diagnostics of the resident VA, ignoring `WW_KOKKOS_ALL`: `=1` makes every host sync call push a host-newer `VA` to the device and copy it back, so a host write without its sync call shows in the output; the count prints the traffic line and the copy counters at exit `(v)` [kokkos/src/fortran_iface/resident_shim.cpp](../kokkos/src/fortran_iface/resident_shim.cpp) | Default unset. On the CPU both copies are `memcpy`, so the bits cannot change. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_VA_CHECK` / `WW_KOKKOS_VA_POISON` | diagnostics of the resident VA, read once, ignoring `WW_KOKKOS_ALL`, which compare or overwrite only the stale copy: `VA_CHECK=1` makes every sync call check what the state claims before it copies (unless `HOST`, the host `VA` still holds the bits of the last sync, so a host write without its `W3KOKKOS_VA_HOST_WRITE` stops the model; with `BOTH`, `d_va` holds them too, so a kernel that wrote `d_va` without marking it does); `VA_POISON=1` fills the host `VA` with a quiet NaN after every kernel write of `d_va`, so a host read without its sync, or a column the partial read misses, puts NaN in the output `(v)` [kokkos/src/fortran_iface/resident_shim.cpp](../kokkos/src/fortran_iface/resident_shim.cpp) | Default unset in the shim; a correct run writes the same bits with either. Since 2026-10-18 `scripts/ww3-gpu.sh` and the regtest matrix set `WW_KOKKOS_VA_POISON=1` in every Kokkos run (a caller's `=0` turns it off) and unset it in the Fortran runs. Added by the mutation audit of 2026-10-17. | [docs/log/2026-10-17-mutation-audit.md](log/2026-10-17-mutation-audit.md) |
| `WW_KOKKOS_SRCE_LANES` | the most sea points per team of the batched `W3SRCE` launch on a host backend, 1 to 8, read once; each point runs the statements it runs alone, the points of a team take turns `(v)` [kokkos/src/fortran_iface/srce_shim.cpp](../kokkos/src/fortran_iface/srce_shim.cpp) | Default 8 (the owner, 2026-10-18), 1 for one point per team; a launch with fewer points than lanes times threads uses 1, and a device always uses 1. The lane layer of plan 005, which `W3SIN4`'s stress scan vectorises across (L2). | [docs/plans/2026-10-18-005-srce-points-in-lanes-plan.md](plans/2026-10-18-005-srce-points-in-lanes-plan.md) |
| `WW_KOKKOS_OUTG_STAGED` | a diagnostic of the outg unit, read once: `=1` makes a host backend take the device's path of `ww_outg_va`, the inputs copied into the shim's own buffers, the fields computed into buffers, and only the fields a host reader needs copied back, so a field the copy-back selection misses keeps its old bits in WW3's array and shows in `out_grd.ww3` `(v)` [kokkos/src/fortran_iface/outg_shim.cpp](../kokkos/src/fortran_iface/outg_shim.cpp) | Default unset: on Serial and OpenMP the kernel writes WW3's arrays in place. | [docs/log/2026-10-17-mutation-audit.md](log/2026-10-17-mutation-audit.md) |
| `WW_KOKKOS_STRICT` | environment variable read once by `ww_kokkos_strict()`: `=1` makes every place where a part asked on Kokkos would run the Fortran stop the model with `EXTCDE` and a `NDSE` line naming the part and the reason: `KOKKOS_PART` under `WW_KOKKOS_ALL=1`, the two `W3SRCE` set-up fallbacks, the per-step `W3SRCE` gate (`W3KOKKOS_SRCE_STEP`), `W3KOKKOS_CPRT`'s two fallbacks and `W3KOKKOS_OUTG`'s call of the Fortran `W3OUTG` for a field its translation leaves to the Fortran (U3 Stokes, skewness, WBT, an unallocated 3-D field). Unset, those places run the Fortran as before and the shim prints one line at exit, `ww_kokkos: calls left on the Fortran (...): SRCE=<n> ...` `(v)` [kokkos/src/fortran_iface/part_flags.cpp](../kokkos/src/fortran_iface/part_flags.cpp) | Default unset. The regtest matrix's Kokkos run sets it when it names its parts (a preset or a part list), not under `WW3GPU_KOKKOS=all`, where a fallback is counted; its Fortran runs unset it, so a pair cannot compare the Fortran with itself unseen. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md), section 24 |
| `WW_KOKKOS_PRESET` / `presets.txt` | environment variable naming a line `PRESET <name> <PART,...>` of `kokkos/src/fortran_iface/presets.txt`: `ww_kokkos_flag` turns its parts on as if each `WW_KOKKOS_<PART>` were `1`; a set `WW_KOKKOS_<PART>` still wins, and `W3INIT` stops on a name the file lacks. `resident` is the only preset (`SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`) `(v)` [kokkos/src/fortran_iface/presets.txt](../kokkos/src/fortran_iface/presets.txt) | The file is the one list: CMake compiles it into the shim, `scripts/ww3-gpu.sh --kokkos resident` and the matrix's `WW3GPU_KOKKOS=resident` read it. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md), section 25 |
| mutation audit / mutant (equivalent, surviving) | a deliberate, minimal breakage of a piece of the port, applied in a scratch tree and never committed, to ask whether the checks that call the piece correct would fail without it: a mutant is *detected* when a check fails, *surviving* when every check passes, and *equivalent* when it cannot change any bit the case computes (it is not a defect the case can show) `(v)` [docs/log/2026-10-17-mutation-audit.md](log/2026-10-17-mutation-audit.md) | First run 2026-10-17, on the CPU. | [docs/log/2026-10-17-mutation-audit.md](log/2026-10-17-mutation-audit.md) |
| `WW_KOKKOS_ALL` / `ww_kokkos_flag` | the master run-time flag of every Kokkos part, and the one C function that resolves each `WW_KOKKOS_<PART>`: a set part flag wins (`1` on, anything else off), an unset one follows `WW_KOKKOS_ALL=1` (on) or stays off `(v)` [kokkos/src/fortran_iface/part_flags.cpp](../kokkos/src/fortran_iface/part_flags.cpp) | "100 %" means every wired part, not all of WW3; under the master a part whose translation does not cover the switch file stays Fortran. `W3INIT` logs one "Kokkos parts" line; `scripts/ww3-gpu.sh --kokkos all\|none\|<PART,...>` sets it. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| W3KOKKOS_UNITSMD / W3KOKKOS_REGISTER / `parts.d` | the Fortran module the fork's CMake generates from every `model/src/w3kokkos_<unit>md.F90` (it `USE`s each unit module and calls each unit's set-up from `W3INIT`), the routine a unit's set-up calls to put a part on the "Kokkos parts" line, and the per-unit files `kokkos/src/fortran_iface/parts.d/<unit>.txt` that `scripts/ww3-gpu.sh` reads its parts from `(v)` h0ffmann/WW3 `ww3-gpu/kokkos-wire-base` | A wiring unit adds files and its own call-site hunks and edits no shared list. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_GATH` / `_SCAT` / `_UWND` / `_UTRN` / `_DZXY` / `_MAP3` / `_MAPT` / `_DISTAB` / `WW_KOKKOS_WAVE_COUNT` | run-time flags of W3WAVE's support routines on Kokkos (`ww_wave_*` in `wave_support_shim.cpp`), default off; the count prints each routine's calls at exit `(v)` [kokkos/src/fortran_iface/wave_support_shim.cpp](../kokkos/src/fortran_iface/wave_support_shim.cpp) | Wired at h0ffmann/WW3 `357f575c`, 2026-10-16. | [docs/W3WAVE_SUPPORT_KOKKOS_PLAN_202610.md](W3WAVE_SUPPORT_KOKKOS_PLAN_202610.md) |
| `WW_KOKKOS_XYP3` / `WW_KOKKOS_KTP3` / `WW_KOKKOS_PROP3_COUNT` / `WW_KOKKOS_PROP3_BATCH_MIB` / `ww_xyp3_batch` / `ww_ktp3_batch` / `ww_xyp3_batch_va` / `ww_ktp3_batch_va` | run-time flags of the prop3 wiring unit (`W3XYP3` for every spectral component of a step in one call, `W3KTP3` for every sea point of one intra-spectral part in one call), opt-in only: `WW_KOKKOS_ALL=1` does not turn them on; the count prints calls, launches, spectra and point calls at exit; the cap bounds the work buffers in MiB (default 1024) `(v)` [kokkos/src/fortran_iface/prop3_shim.cpp](../kokkos/src/fortran_iface/prop3_shim.cpp) | Wired on h0ffmann/WW3 `ww3-gpu/kokkos-prop3`, 2026-10-17; the `_va` forms work on the resident VA (`ww3-gpu/kokkos-prop3dev`, WFIP-0005 unit 3b); run byte-identical on the CPU, not regtested. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_XYP3_TEAM` / `TeamLoops` / `SerialLoops` | flag of `ww_xyp3_batch`: `0`, one work item per spectral component runs the serial body of `W3XYP3`; unset, that on Serial and OpenMP and teams of 128 threads on a device (PATCH.md section 19); `AUTO` or a positive team size N, one Kokkos team per component whose threads split the loops of `W3XYP3` and `W3QCK3` in which every iteration writes its own elements (the per-sea-point loops, the copies, the `W3QCK3` flux and update loops), with a team barrier between loops and the averaging scatter and the boundary update on one thread; `TeamLoops` and `SerialLoops` are the two ways of running those loops (`prop_loops.hpp`). Each element gets the same operations in the same order either way `(v)` [kokkos/src/ww_kokkos/prop_loops.hpp](../kokkos/src/ww_kokkos/prop_loops.hpp) | Added 2026-10-17; byte-identical to the Fortran and to `--ww3-noaa` on the CPU for unset, `0`, `AUTO`, 1, 4 and 16 (full and coast, both lab switches); never run on a GPU. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) section 16 |
| `WW_KOKKOS_OUTG` / `WW_KOKKOS_OUTG_COUNT` / `ww_outg_va` / W3KOKKOS_OUTG | the run-time flag, counter and C entry point of the outg wiring unit (`W3OUTG`'s integrals on the resident VA, WFIP-0005 unit 5), and its Fortran wrapper on the fork; opt-in only: `WW_KOKKOS_ALL=1` does not turn it on; the wrapper calls the Fortran `W3OUTG` when partition, `CALC_U3STOKES`, `SKEWNESS` or `CALC_WBT` fields are requested; the count prints calls, sea points and the fields and bytes copied back at exit `(v)` [kokkos/src/fortran_iface/outg_shim.cpp](../kokkos/src/fortran_iface/outg_shim.cpp) | Wired on h0ffmann/WW3 `ww3-gpu/kokkos-outg`, 2026-10-17; run byte-identical on the CPU, not regtested. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_IOPE` / `ww_va_host_read_cols` / W3KOKKOS_IOPE_READ | the run-time flag, C entry point and Fortran wrapper of the pnt wiring unit (WFIP-0005): before `W3IOPE` (point output) the host copy of the resident `VA` is refreshed only in the columns `W3IOPE` reads, the sea points `MAPFS` gives at the four interpolation corners `IPTINT` of each output point, gathered on the device and copied back; the resident state is not changed, so the other columns stay stale until the next full host read; opt-in only: `WW_KOKKOS_ALL=1` does not turn it on; counted under `WW_KOKKOS_VA_COUNT` (`VA partial host reads`, `... device-to-host copies`, `... columns copied`) `(v)` [kokkos/src/fortran_iface/resident_shim.cpp](../kokkos/src/fortran_iface/resident_shim.cpp) | Wired on h0ffmann/WW3 `ww3-gpu/kokkos-pnt`, 2026-10-17; run byte-identical on the CPU, not regtested. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_UPDV` / `ww_va_device_zero_cols` / W3KOKKOS_UICE | the run-time flag, C entry point and Fortran wrapper of the updv wiring unit (WFIP-0005): at an ice update the Fortran `W3UICE` runs on the host `VA`, the columns it set to 0 are found from the ice bit of `MAPST2` before and after, and the same columns are set to 0 in the resident `VA` on the device, so no `VA` crosses; with `ww_va_host_update` before it; under `WW_KOKKOS_VA_RESIDENT=1` the two copies are compared after each update and a difference stops the model; opt-in only: `WW_KOKKOS_ALL=1` does not turn it on; `W3ULEV` is not covered `(v)` [kokkos/src/fortran_iface/resident_shim.cpp](../kokkos/src/fortran_iface/resident_shim.cpp) | Wired on h0ffmann/WW3 `ww3-gpu/kokkos-pnt`, 2026-10-17; run byte-identical on the CPU, not regtested. | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `WW_KOKKOS_CPRT` / `ww_cprt_va` / `ww_cprt_fetch` / `ww_outg_part` / W3KOKKOS_CPRT | the run-time flag, C entry points and Fortran wrapper of the cprt wiring unit: at an output time with partitioning, `W3CPRT` (the watershed partitioning of every local sea point, `W3PART` per point) runs on the resident `VA` as a Kokkos launch over the points, each point the Fortran's serial code, and only the table `ICPRT` and the used columns of `DTPRT` come back to the host; `ww_outg_part` fills `W3OUTG`'s partition fields (section 6) from that table without `VA`, so a gridded output with partition fields no longer falls back to the Fortran `W3OUTG`; a NaN depth or a spectrum with no peak falls back to the Fortran `W3CPRT` after a host read; opt-in only: `WW_KOKKOS_ALL=1` does not turn it on; `WW_KOKKOS_CPRT_COUNT=1` prints its counters, `WW_KOKKOS_CPRT_CHUNK` the points per launch `(v)` [kokkos/src/fortran_iface/cprt_shim.cpp](../kokkos/src/fortran_iface/cprt_shim.cpp) | Wired on h0ffmann/WW3 `ww3-gpu/u9-cprt`, 2026-10-18; run byte-identical on the CPU. | [kokkos/port_report/W3CPRT_KOKKOS.md](../kokkos/port_report/W3CPRT_KOKKOS.md) |
| `scripts/libm_bits.sh` / `kokkos/tools/libm_bits/` / `ww::libm` | the checker and the host-and-device copies of the libm functions the `W3SRCE` unit calls per sea point (glibc 2.44's `expf`, `logf`, `powf`, `sincosf`, libmvec's `_ZGVbN4v_expf` and `_ZGVbN4vv_powf`, CORE-MATH's `tanhf`, `log10f`, `atan2f`, `coshf`, `sinhf`, and double `exp`, `tanh`), in namespace `ww::libm` `(v)` [scripts/libm_bits.sh](../scripts/libm_bits.sh) header, #177, #178 | `probe` and `fingerprint` name this CPU's glibc build, `all` runs every host check, `--nvcc` compiles the device check, `--device` runs it under the owner only (exit 7 without a typed "yes"). On the host every copy equals glibc on every input checked; on a device it is ⚠ until `--device` runs. | [docs/GPU_LIBM_BITS_202610.md](GPU_LIBM_BITS_202610.md), [docs/WFIPs/WFIP-0006-device-libm-bits.md](WFIPs/WFIP-0006-device-libm-bits.md) |
| `libm_device.hpp` / `ww::dm` / `WW_KOKKOS_LIBM` | the header through which every libm call of the kernels `WW_KOKKOS_ALL` runs goes, its namespace, and the CMake option (CUDA builds only, `ON` by default) that points its device branch at `ww::libm`; the host branch is the Kokkos call the kernel made before, so the CPU build calls glibc as it did `(v)` [kokkos/src/ww_kokkos/libm_device.hpp](../kokkos/src/ww_kokkos/libm_device.hpp), [kokkos/src/ww_kokkos/CMakeLists.txt](../kokkos/src/ww_kokkos/CMakeLists.txt) | WFIP-0006 units 1 to 4 (#178). Overloads for the other argument type are deleted, so a float/double promotion does not compile. `-DWW_KOKKOS_LIBM=OFF` keeps libdevice and ADR-0014's verdict by tolerance. | [docs/WFIPs/WFIP-0006-device-libm-bits.md](WFIPs/WFIP-0006-device-libm-bits.md), [AGENTS.md](../AGENTS.md) |
| `gen_tables` / `ww_libm_tables.hpp` / `WW_LIBM_HOST_FMA` | a host program the CUDA build compiles with the host g++ (nvcc's front end fails on it) and runs at build time; it writes a header with libmvec's `powf` tables read from the loaded `libmvec.so.1`, this host's `rcpps` values, and `WW_LIBM_HOST_FMA`, glibc's fma or sse2 build decided from glibc's own `exp` `(v)` [kokkos/src/ww_kokkos/CMakeLists.txt](../kokkos/src/ww_kokkos/CMakeLists.txt), [kokkos/tools/libm_bits/gen_tables.cpp](../kokkos/tools/libm_bits/gen_tables.cpp) | It follows `GLIBC_TUNABLES`; the run host must be the build host, or have the same glibc build and `rcpps`, which nothing checks at run time ⚠. | [docs/WFIPs/WFIP-0006-device-libm-bits.md](WFIPs/WFIP-0006-device-libm-bits.md) |
| `WW_KOKKOS_TIMERS` / `--timers` / `ww::timers::Region` | a diagnostic environment variable, read once and ignoring `WW_KOKKOS_ALL`: `=1` makes every shim time its regions, named `<part>.<phase>` (`.call` the entry point, `.h2d` the copies to the device, `.kernel` the launch, `.d2h` the copies back; `st4.tables.call` the ST4 table rebuild), fencing the default execution space at each start and stop, and print one line per region at exit `(v)` [kokkos/src/fortran_iface/timers.hpp](../kokkos/src/fortran_iface/timers.hpp) | `scripts/ww3-gpu.sh --ww3-gpu <case> --timers` sets it and prints each region's share of `ww3_shel` and the time outside Kokkos; refused with `--repeat`, because a fenced run is a breakdown, not a timing. Off, a region is one branch (#175). | [scripts/ww3-gpu.sh](../scripts/ww3-gpu.sh), [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) |
| `--kokkos gpu` / `--kokkos resident` / `just perf-ww3-gpu` | the two part-list presets of `scripts/ww3-gpu.sh`: `gpu` is `SRCE` alone (ADR-0013), `resident` is `SRCE,XYP3,KTP3,OUTG,IOPE,UPDV,CPRT`, the parts that keep `VA` on the device (WFIP-0005 units 1 to 5, and `W3CPRT`, PATCH.md section 27); and the recipe that times a case with `--gpu --repeat` `(v)` [scripts/ww3-gpu.sh](../scripts/ww3-gpu.sh) `kokkos_preset`, [justfile](../justfile) | `resident` is not a default: none of its parts is regtested yet (`kokkos/ports.tsv`). With it the full case copies `VA` to the device once and back once, on the CPU (#179); nothing has run on a GPU. `just perf-ww3-gpu` asks the supervising human for "yes". | [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md), [bench/README.md](../bench/README.md) |
| `ww_srce_init` / `ww_srce` / `ww_srce_batch` / `ww_srce_enabled` / `ww_srce_last_error` | the C entry points of the W3SRCE port; `ww_srce_batch` takes every active sea point of a time step in one call (`W3KOKKOS_SRCE_BATCH` on the fork) `(v)` [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) | `ww_srce_init` needs the DIA and ST4 contexts of the same grid |
| GIMPLE | GCC's three-address intermediate representation; `-fdump-tree-optimized` writes it after the optimisations `(v)` [ADR-0011](ADRs.md#adr-0011) | The static-parity argument compares the Fortran's and the C++'s, statement by statement |
| `maxss` / `minss` / `maxps` | the x86 SSE scalar and packed float max/min instructions; `maxss a,b` keeps `b` only when `b > a`, so a NaN or a `+0`/`-0` tie returns `a` `(v)` [kokkos/port_report/W3SRCE_KOKKOS.md](../kokkos/port_report/W3SRCE_KOKKOS.md) | The operand order a Fortran `MAX`/`MIN` gets in the object, which the port copies; GCC may swap it after GIMPLE |
| `fint` | `INT()` of a `REAL` as gfortran's `cvttss2si` gives it: truncation, and INT_MIN for NaN or out of range `(v)` [kokkos/src/ww_kokkos/st4_params.hpp](../kokkos/src/ww_kokkos/st4_params.hpp) | A plain C++ cast is undefined there and CUDA saturates instead. | [kokkos/port_report/W3SIN4_KOKKOS.md](../kokkos/port_report/W3SIN4_KOKKOS.md) |
| `WW_KOKKOS_DEVICE_ID` | environment variable selecting the GPU; when unset, the device id is the node-local rank of `ww_kokkos_local_rank`, else 0. The library links no MPI, so Fortran does the split `(v)` [kokkos/README.md](../kokkos/README.md) | Set per rank by the launcher in an MPI job; without it, one device per node-local rank (PATCH.md section 43). | [kokkos/src/fortran_iface/ww_kokkos_c.hpp](../kokkos/src/fortran_iface/ww_kokkos_c.hpp) |
| `WW_DETERMINISTIC` | CMake option: "force serial reductions for bit-reproducible validation builds" `(v)` [kokkos/CMakeLists.txt](../kokkos/CMakeLists.txt) | On in `serial-debug`; changes nothing for the DIA, which has no reduction. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| `WW_ENABLE_FORTRAN` / `WW_WW3_BUILD_DIR` | build the Fortran module, reference and drivers (default ON) / a configured WW3 build (`libww3.a` + `mod/`) that enables the `ww3_lib` cross-check `(v)` [kokkos/README.md](../kokkos/README.md) | The second is what `just l1-crosscheck` sets. | [kokkos/README.md](../kokkos/README.md) |
| `WW_KOKKOS_BUILD_TESTS` / `WW3GPU_KOKKOS_PREFIX` | CMake option of `kokkos/` (default ON): OFF is the install-only configure, `ww_kokkos` and its package config with Kokkos the one dependency searched, no GoogleTest, NetCDF, tools or Fortran / the variable that makes `scripts/ww3-gpu.sh --ww3-gpu` build WW3 against a `ww_kokkos` package installed elsewhere `(v)` [kokkos/CMakeLists.txt](../kokkos/CMakeLists.txt), [scripts/ww3-gpu.sh](../scripts/ww3-gpu.sh) | The installed `ww_kokkosConfig.cmake` asks for the Kokkos version it was built with `EXACT` and refuses other backends or architecture. | [kokkos/README.md](../kokkos/README.md) |
| `WW_FIXTURE_DIR` / `WW_TEST_ENVIRONMENT` | compile definition pointing tests at `tests/fixtures/` / the CTest environment `OMP_PROC_BIND=false;OMP_NUM_THREADS=2` `(v)` [kokkos/CMakeLists.txt](../kokkos/CMakeLists.txt) | Test plumbing. | [kokkos/tests/CMakeLists.txt](../kokkos/tests/CMakeLists.txt) |
| `serial-debug` / `openmp-release` / `cuda-release` | the three presets: Debug + sanitizers + `WW_DETERMINISTIC` / Release `-O3 -march=x86-64-v3` / Release with `nvcc_wrapper`, arch 89 `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json) | The name says build type, not backend. | [course/11-kokkos-and-modern-cpp.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/11-kokkos-and-modern-cpp.md) |
| `cuda-h100-release` / `WW_KOKKOS_ARCH` | the H100 preset: `cuda-release` with `CMAKE_CUDA_ARCHITECTURES=90` and `WW_KOKKOS_ARCH=HOPPER90`; `WW_KOKKOS_ARCH`, a CMake cache variable of `kokkos/`, names a Kokkos architecture the found Kokkos must have, checked with Kokkos' `kokkos_check` at configure time `(v)` [kokkos/CMakePresets.json](../kokkos/CMakePresets.json), [kokkos/CMakeLists.txt](../kokkos/CMakeLists.txt) | Not the default: the `#cuda` shell's Kokkos is ADA89, so the preset stops at configure there (v, 2026-10-17); `scripts/ww3-gpu.sh --gpu` builds `cuda-release`. | [kokkos/README.md](../kokkos/README.md) |
| `L1_test_intro` / `L1_test_snl1_tables` / `L1_test_snl1_dia` / `L1_test_snl1_shim` / `L1_test_nccmp_tol` | GoogleTest suites: lesson invariants / `make_tables` vs `INSNL1` / `snl1` vs `W3SNL1` / the same through the C ABI plus error paths / the comparator on files it writes `(v)` [kokkos/README.md](../kokkos/README.md), [kokkos/tests/CMakeLists.txt](../kokkos/tests/CMakeLists.txt) | The three `snl1` suites reported 0.0 max relative error on all three presets and were removed on 2026-10-14 (ADR-0010); `L1_test_intro` and `L1_test_nccmp_tol` test no port and stay. | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| `shim_roundtrip` / `shim_driver.F90` | former CTest case: a Fortran program calling `W3KOKKOSMD` → shim → kernel and comparing with `W3SNL1_REF` in the same process `(v)` [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) | The fourth parity test; removed on 2026-10-14 (ADR-0010). | [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) |
| `snl1_ref.F90` / `SNL1_REF` / `W3SNL1_REF` / `INSNL1_REF` / `SETUP_REF` | the standalone verbatim copy of `W3SNL1`/`INSNL1` (module `SNL1_REF`), with `USE` lines replaced by module variables `(v)` [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) | The reference the fixture was captured from; LGPL like its source; removed on 2026-10-14 (ADR-0010), in git history at `f721736`. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `snl1_sea_state.F90` / `SNL1_SEA_STATE` | the deterministic JONSWAP × cos² sea state (10 m/s, 100 km, γ = 3.3) at 1000, 50 and 10 m shared by the generator and the shim driver `(v)` [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) | Kept the two programs from drifting apart; removed with them on 2026-10-14 (ADR-0010). | [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) |
| `gen_snl1_fixture` / `snl1_nk25_nth24.bin` / `snl1-fixtures` | the former generator, the committed 107 892-byte little-endian fixture (`NK=25`, `NTH=24`, 3 points) and the former CMake target that regenerated it `(v)` [kokkos/tests/fixtures/README.md](../kokkos/tests/fixtures/README.md) | Generator and target removed on 2026-10-14 (ADR-0010); the `.bin` stays frozen as the input of `ww_bench_snl1` and `proof/snl1_cons`. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `gen_snl1_ww3lib` / `just l1-crosscheck` | the former cross-check that would have run the real `W3SNL1` from a WW3 `libww3.a` and `cmp`ed the fixtures `(v)` [kokkos/README.md](../kokkos/README.md) | Never run, and removed on 2026-10-14 (ADR-0010). | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `ww_bench_snl1` / `bench_snl1.cpp` | 1 000 sea points, 20 timed calls after 3 warm-ups, through the shim and kernel-only; not a CTest case `(v)` [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) | Source of the 25.88 / 5.95 / 0.75 ms timing row. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `PORT_STATUS.md` | the port ledger: one row per routine with WW3 file:lines, phase, shim, L1 parity (history), L2 replay, Serial/OpenMP/CUDA ms `(v)` [kokkos/PORT_STATUS.md](../kokkos/PORT_STATUS.md) | "A row is only allowed to claim a number that a command in this repository reproduces." | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `PATCH.md` | the hunk-by-hunk recipe for wiring the shim into `w3srcemd.F90`, `w3initmd.F90`, `switches.json` and `model/src/CMakeLists.txt` on a fork branch, not applied here `(v)` [kokkos/src/fortran_iface/PATCH.md](../kokkos/src/fortran_iface/PATCH.md) | Four hunks, real line numbers, three phase-1 limits. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `L2_replay.sh` / `just l2` | runs a prepared regtest twice with `WW_KOKKOS_SNL1=0` and `=1`, `nccmp-tol`s the `ww3_ounf` output and appends the table to `PORT_STATUS.md` `(v)` [kokkos/tests/L2_replay.sh](../kokkos/tests/L2_replay.sh) | Until the fork branch exists both runs are the Fortran path. | [course/12-porting-a-kernel-w3snl1.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/12-porting-a-kernel-w3snl1.md) |
| `regtests/` / `just ww3-gpu-matrix` | the WW3 regtest matrix of WFIP-0003, a CMake/CTest project (`regtests/CMakeLists.txt`, `regtests/cmake/*.cmake`) since 2026-10-15, and its recipes; before, `scripts/hoff_matrix.sh` `(v)` [regtests/CMakeLists.txt](../regtests/CMakeLists.txt) header | One CTest test per `NL1` entry of `matrix.base`, named `NNN:<test>:<switch>` and labelled `entry` and its selection (`serial`, `omp`, `mpi`; `all` is the three, 311 entries at `WW3@6d1bcdfe`); each runs `run_cmake_test` twice on one KOKKOS executable, `WW_KOKKOS_SNL1=0` and `=1`, on the CPU only, and gives the `test.comp` and `nccmp-tol` verdicts; `record:summary` writes `<build>/summary.tsv`; never writes `WW3/`. These are WW3's regtests, not tests of the port's own (ADR-0010). `just ww3-gpu-matrix-list` lists the entries, `just ww3-gpu-matrix-fetch` builds pratico's `ww3-regtest-data`, `just ww3-gpu-matrix-selftest` checks the parsers and the verdict on fixtures. | [AGENTS.md](../AGENTS.md), [docs/WFIPs/WFIP-0003-kokkos-regtest-matrix.md](WFIPs/WFIP-0003-kokkos-regtest-matrix.md) |
| `WW3GPU_SELECTION` / `WW3GPU_WW3` / `WW3GPU_DATA` / `WW3GPU_STRICT` / `WW3GPU_OMP_THREADS` | the configure options of `regtests/` `(v)` [regtests/CMakeLists.txt](../regtests/CMakeLists.txt) | Which entries (`serial`: `NL1`, no `MPI`/`OMPG`/`OMPH`; `omp`: `NL1` with `OMPG` or `OMPH`, no `MPI`; both drop `-p` and `-m`); the WW3 tree, read-only; where WW3's ftp data is extracted; whether a `test.comp` byte difference fails an entry (default `ON`); `OMP_NUM_THREADS` of each run and `matrix.base`'s `$np`. | [docs/WFIPs/WFIP-0003-kokkos-regtest-matrix.md](WFIPs/WFIP-0003-kokkos-regtest-matrix.md) |
| `WW3GPU_PROFILE` / `mpi-resident` | the matrix profile option: `generic`, or `mpi-resident` for the full resident preset, the lab source overlay and the MPI switch and grid guards `(v)` [regtests/CMakeLists.txt](../regtests/CMakeLists.txt) | `mpi-resident` excludes unstructured and tripole grids and fixes the expected selection at 82 entries (the file, lines 31 to 33 and 211 to 213). It is the profile of every resident CUDA MPI entry measured in December 2026. | [docs/log/2026-12-06-resident-cuda-validation.md](log/2026-12-06-resident-cuda-validation.md) |
| `kokkos_spectra` / `ww3_self` / `WW_KOKKOS_SNL1_COUNT` | columns of the matrix's `summary.tsv`, and the variable behind the first `(v)` [regtests/cmake/run_entry.cmake](../regtests/cmake/run_entry.cmake) | `kokkos_spectra`: spectra the Kokkos DIA computed in the entry, which the shim prints at exit under `WW_KOKKOS_SNL1_COUNT=1`; 0 means the entry links the port but never calls it (GQM grids, `ww3_tc1`). `ww3_self`: files two runs of the Fortran write differently (the bit-for-bit rule excuses only these), `-` when not measured. | [AGENTS.md](../AGENTS.md) |
| `port_banner` | the matrix class for a `fort.*` text unit whose every differing line begins `  Kokkos `, which is the port's own banner rather than the model `(v)` [regtests/cmake/selftest.cmake](../regtests/cmake/selftest.cmake) | The lines leave the `test.comp` count, the entry's `.test_comp.banner.log` lists them, and the entry line gains `port_banner=<n>`. A model field, a NetCDF or a restart difference still fails the entry. Accepted 4 December 2026 after a human review. | [docs/log/2026-12-04-port-banner-rule.md](log/2026-12-04-port-banner-rule.md) |
| `nccmp-tol` / `nccmp_tol_lib` / `tolerances.txt` | the per-field netCDF comparator (exit 0/1/2), its static library (`ww::nccmp`), and the versioned tolerance file (`name abs rel`; `hs fp dir dp t0m1`) `(v)` [kokkos/tools/nccmp-tol/README.md](../kokkos/tools/nccmp-tol/README.md) | The *comparador por campo*; `just nccmp REF TEST [TOL]`. | [kokkos/tools/nccmp-tol/tolerances.txt](../kokkos/tools/nccmp-tol/tolerances.txt) |
| `ww_bench_case` | C++ generator of a complete WW3 benchmark case (`--size small|medium|large` or `--nx --ny --nk --nth --hours`, `-o DIR`) with CFL-derived timesteps `(v)` [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) | Replaces `bench/make_bench_case.py`; lives in [kokkos/tools/bench_case/](../kokkos/tools/bench_case/). | [course/08-python.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/08-python.md) |
| `ww_fetch_analyse` | C++ analyser of example 01: `Hs` versus fetch against Kahma & Calkoen (1992) and the PM limit `(v)` [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) | Lives in [kokkos/tools/fetch_analyse/](../kokkos/tools/fetch_analyse/); run by the example's `run.sh`. | [course/06-output.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/06-output.md) |
| `gprof_table.sh` / `perf_table.sh` / `just profile` | phase tables of one regtest run from `gprof` (rebuild with `-pg` into `build-pg`) or `perf record` `(v)` [kokkos/tools/profile/README.md](../kokkos/tools/profile/README.md) | Phase map: `w3srce*` source terms, `w3pro*`/`w3uqck*` propagation, `w3gath`/`w3scat`/`mpi_*` communication, `w3io*` I/O. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| `kokkos/PORT_RANKING.md` / `/port-next` | the ranking of WW3 routines still in Fortran by self time, with each port's regtest record ("Regtested, per port"); the Claude Code command that starts the next port. The line coverage of the port under CTest (`just kokkos-coverage`, `gcov`) was removed on 2026-10-14 with the port's tests (ADR-0010) `(v)` [scripts/port_score.py](../scripts/port_score.py) | Generated by `port_score.py --write` from the committed profile and `kokkos/ports.tsv`; row 1 is the next port (ADR-0002). | [kokkos/README.md](../kokkos/README.md) |
| `bench/` | `bench_ww3_cpu.sh` (real WW3 MPI scaling), `kernel_bench.f90` (WW3-shaped kernel, resident vs copied), `hetero_split.f90` (CPU+GPU split sweep), `run_all.sh` `(v)` [bench/README.md](../bench/README.md) | The i9-vs-4090 measurements and the methodology notes. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| `gpu/` | the `nvfortran` sandbox: `00_hello_acc`, `01_dispersion`, `02_do_concurrent`, `03_precision`, `build_netcdf_nvfortran.sh` `(v)` [gpu/README.md](../gpu/README.md) | The directive contrast of lesson 10. | [course/10-modern-fortran-refactoring.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/10-modern-fortran-refactoring.md) |
| `examples/01-fetch-limited-growth` / `02-regional-real-forcing` | Cartesian box with constant wind and an analytic answer / 0.1° southern-Brazil shelf with GEBCO bathymetry and real winds `(v)` [examples/README.md](../examples/README.md) | Do lesson 02 with example 01 open. | [course/02-anatomy-of-a-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/02-anatomy-of-a-run.md), [course/03-grids.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/03-grids.md) |
| `scripts/` | `01_get_ww3.sh`, `02_build_ww3.sh`, `03_run_regtest.sh`, `04_get_swan.sh`, `build_pdf.sh`, `translate_md.py`, submodule helpers `(v)` [justfile](../justfile) | Where every `just` recipe's logic lives; the two `.py` files are the only Python. | [README.md](../README.md) |
| `just rt` / `just build` / `just regtest` | build with a regtest's own switch and run it / full rebuild with a switch file / rerun a regtest step by step into `work_lab/` `(v)` [justfile](../justfile) | `just rt ww3_tp1.1 PR3_UQ` is the smallest reference run. | [course/09-benchmark-profile-compile-run.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/09-benchmark-profile-compile-run.md) |
| `just worktrees` | `scripts/worktrees.sh`: every git worktree of a clone with its unpushed commits and uncommitted changes; `clean --apply` removes the merged ones `(v)` [justfile](../justfile) | A git worktree is a second working directory sharing one `.git`; the parallel sessions here each use one. | [CONTRIBUTING.md](../CONTRIBUTING.md) |
| `work_lab` / `work_a` / `work_b` / `work_pg` / `work_perf` | run directories under `WW3/regtests/<test>/`: the lab's prepared run, the two L2 replays, the gprof and perf runs `(v)` [kokkos/tests/L2_replay.sh](../kokkos/tests/L2_replay.sh), [kokkos/tools/profile/README.md](../kokkos/tools/profile/README.md) | Never the upstream `work/`. | [docs/TOOLCHAIN.md](TOOLCHAIN.md) |
| `WW3/` submodule / `just src-*` | the `h0ffmann/WW3` fork of NOAA-EMC/WW3 pinned at one revision, with `src-init`, `src-up`, `src-sync`, `src-pr` recipes `(v)` [docs/TOOLCHAIN.md](TOOLCHAIN.md), [justfile](../justfile) | Where the `PATCH.md` fork branch would live; nothing in this repo modifies it. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| `picasso/` submodule / `just submodule-*` | the sparse checkout of `h0ffmann/picasso` (only `labs/pratico`) and its pin-management recipes `(v)` [docs/TOOLCHAIN.md](TOOLCHAIN.md) | `just submodule-init` after a fresh clone. | [course/01-build.md](https://github.com/h0ffmann/ww3-gpu/blob/f9ce3a0/course/01-build.md) |
| `just run` / `--ww3` / `--ww3-noaa` / `--chaceon` / `--case` / `--wind` / `--temp` | the one run command, `scripts/ww3-gpu.sh`, and its options `(v)` [scripts/ww3-gpu.sh](../scripts/ww3-gpu.sh) header | Six runtimes: `--ww3` (MetOcean WW3 `7.14.mos-92e2cf6`, the project reference), `--ww3-gpu --cpu` and `--gpu`, `--chaceon --cpu` and `--gpu`, `--ww4`; `--ww3-noaa` is the pair mode of `--ww3-gpu`. `--case <dir>` runs a directory of namelists on a regular or a triangular grid, `--wind ifs` and `--temp cmems` give it fresh forcing from the caches of `just wind` and `just temp`. | [docs/RUN_COMMAND_202611.md](RUN_COMMAND_202611.md), [README.md](../README.md) |
| `WW3-metocean-7.14/` submodule | MetOcean's WW3, metocean/WW3 at `92e2cf66` (tag `7.14.mos-92e2cf6`, branch `mos-custom`), unchanged `(v)` [.gitmodules](../.gitmodules), `git submodule status WW3-metocean-7.14`. Named `WW3-metocean/` for a few hours on 2026-11-11; the owner asked that the name carry the version | The source `--ww3` builds since 2026-11-11, the reference of `just run` and of `--chaceon`. The fork `WW3/` is not rebased onto it, so it is not yet the pair of `--ww3-gpu` ⚠. | [docs/RUN_COMMAND_202611.md](RUN_COMMAND_202611.md), [VERSIONS.md](../VERSIONS.md) |
| Gmsh / `.msh` | the mesh generator Gmsh and its ASCII mesh format (version 2: `$Nodes`, `$Elements`), which `ww3_grid` reads for `GRID%TYPE = 'UNST'` through `UNST%FILENAME` `(v)` `WW3-metocean-7.14/regtests/ww3_tp2.6/input/ww3_grid.nml`, `limon_ll.msh` | The file of a triangular grid in a `--case` directory; the script reads its nodes for the box of `--wind` and `--temp`. | [docs/RUN_COMMAND_202611.md](RUN_COMMAND_202611.md) |
| `WW3-noaa/` (a submodule until 2026-11-11) / `WW3_BASE` / `scripts/ww3_base.sh` / `just ww3-base` | pure NOAA-EMC/WW3 at the commit the `h0ffmann/WW3` fork branched from, `03adda91`, which `kokkos/src/fortran_iface/WW3_BASE` names. It is no longer a submodule (the owner, 2026-11-11): `scripts/ww3_base.sh export` (`just ww3-base export`) writes the tree from the fork's own history to `WW3-noaa/`, which git ignores, and that tree is the removed submodule's `(v)` `diff -rq`, 2026-11-11. A citation `WW3-noaa/model/src/<file>.F90:<line>`, in this glossary or in a kernel's heritage header, opens after that command `(v)` [scripts/ww3_base.sh](../scripts/ww3_base.sh), [scripts/ww3-gpu.sh](../scripts/ww3-gpu.sh) | The source `--ww3-noaa` builds (`--ww3` until 2026-11-11, which is what a log entry or a plan written before that date means by it), so the pair of `--ww3-gpu --cpu` is WW3 as NOAA ships it; `ww3-gpu.sh` stops (exit 3) when the fork differs from it outside the five files of the KOKKOS patch. | [README.md](../README.md), [VERSIONS.md](../VERSIONS.md) |
| `pubs/` | the preprint, the GTA report and the UFRJ/DEL proposal (`proposal/en/` source, `proposal/pt/` hand-revised reference, `mapas-mentais.pt.md`, `refs.bib`, `template.tex`) `(v)` [pubs/README.md](../pubs/README.md) | PDFs land in `pdf/` on `main`. | [pubs/README.md](../pubs/README.md) |
| course book / the book / *Without Changing the Answer* | the PDF that `scripts/book_prep.py` assembled from the lessons of `course/`; removed with them on 2026-11-11 `(v)` [ADR-0023](ADRs.md#adr-0023) | Named in ADR-0003, ADR-0004, WFIP-0002 and the log entries before 2026-11-11; the last commit with its sources is `f9ce3a0`. | [docs/ADRs.md#adr-0023](ADRs.md#adr-0023) |
| pt-BR / `ww3-site/data/translations/pt-BR.tsv` | Brazilian Portuguese, as a language tag; the table of the website's sentences in it, which moved with the page's code to piabrota/nix-os on 2026-11-11 `(v)` [ADR-0024](ADRs.md#adr-0024) | The front page is written once in English and built a second time at `/pt-BR/`, each sentence looked up by its English in that table; nix-os's build stops when a sentence has no row or a row no sentence. `README.pt-BR.md` is the README's Portuguese mirror. | [docs/ADRs.md#adr-0024](ADRs.md#adr-0024), [README.pt-BR.md](../README.pt-BR.md) |
| Record marker | the 4-byte length gfortran writes before and after each record of a sequential unformatted file ⚠ gfortran manual | `mod_def.ww3` is written that way, big-endian; checked on two files WW3 wrote. | [kokkos/port_report/W3IOGR_KOKKOS.md](../kokkos/port_report/W3IOGR_KOKKOS.md) |
| Hook table (`ww_w3wave_hooks`, `IogrHooks`, `W3OutgHooks`) | this repository's C function-pointer tables `(v)` [kokkos/src/ww_kokkos/wave_w3wave_hooks.hpp](../kokkos/src/ww_kokkos/wave_w3wave_hooks.hpp) | How a translated driver calls the WW3 routines that are not translated; a shim fills it, and an empty hook on the path aborts. | [kokkos/port_report/W3WAVE_KOKKOS.md](../kokkos/port_report/W3WAVE_KOKKOS.md) |
| WithoutInitializing | Kokkos allocation property `(v)` Kokkos 5.2.2 headers | Creates a View without filling it, as a Fortran `ALLOCATE` leaves memory unset. | [kokkos/port_report/W3DIMA_KOKKOS.md](../kokkos/port_report/W3DIMA_KOKKOS.md) |
| W3setaTargets | this repository's record of which model each W3SETA/W3XETA pointer group names (`base`, `ainit`, `x`, `fl_all`, `cur`, `wind`, `taua`, `rhoa`, `iter`, `nlinit`) `(v)`, defined in [kokkos/src/ww_kokkos/adat_wadat.hpp](../kokkos/src/ww_kokkos/adat_wadat.hpp), set by [kokkos/src/ww_kokkos/adat_w3seta.hpp](../kokkos/src/ww_kokkos/adat_w3seta.hpp) | Stands for Fortran pointer association that persists across calls; `IADATA` itself is `Wadats::iadata`. | [kokkos/port_report/W3SETA_KOKKOS.md](../kokkos/port_report/W3SETA_KOKKOS.md), [kokkos/port_report/W3XETA_KOKKOS.md](../kokkos/port_report/W3XETA_KOKKOS.md) |
| FULL / PARTIAL / default (Kokkos modes) | FULL: `WW_KOKKOS_ALL=1`, every wired part on Kokkos where its translation covers the switch file; PARTIAL: `WW_KOKKOS_<PART>=1` for a list of parts, or `WW3GPU_ROUTINES=<R>,...` in the matrix; default: no flag set, every part the Fortran `(v)` `kokkos/src/fortran_iface/PATCH.md` §7 on the wiring branch, `regtests/CMakeLists.txt:19-22` | `scripts/ww3-gpu.sh --kokkos all|none|<PART,...>`; a FULL matrix mode is planned, not implemented; FULL on wired-but-unregtested parts is for development only (ADR-0012). | [docs/ADRs.md#adr-0012](ADRs.md#adr-0012) |
| static parity | the bit-parity argument made without running WW3: the `-O3` GIMPLE and object code of the Fortran routine and of the C++ kernel compared operation by operation `(v)` ADR-0011, "The discipline", item 4 | What a translated routine carries until the regtest matrix judges it; recorded as ⚠ in its port report. | [docs/ADRs.md#adr-0011](ADRs.md#adr-0011), [docs/ADRs.md#adr-0012](ADRs.md#adr-0012) |
| KOKKOS_PART / W3KOKKOS_REPORT | the function of `W3KOKKOSMD` that turns a part's flag and its switch coverage into its `LOGICAL`, stopping when `WW_KOKKOS_<PART>=1` names an uncovered switch file, and the routine that writes the parts line (`K` or `F` per part) `(v)` `model/src/w3kokkosmd.F90:1188-1203`, `:1239-1317` | The one log line that says which parts ran on Kokkos. | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |
| WW3GPU_CUDA_DEVICES | the ordered, comma-separated GPU ordinals or full GPU UUIDs for a single-node CUDA MPI matrix entry; one distinct id per local rank `(v)` `just ww3-gpu-matrix-selftest`, `regtests/cmake/ww3gpu_common.cmake` | The driver uses the order as the device assignment for local ranks and rejects malformed lists, wrong counts, duplicates and conflicting `CUDA_VISIBLE_DEVICES` or `WW_KOKKOS_DEVICE_ID` overrides. | [regtests/CMakeLists.txt](../regtests/CMakeLists.txt), [regtests/cmake/run_entry.cmake](../regtests/cmake/run_entry.cmake) |
| WW3GPU_LAB_SWITCH | a CMake option of the regtest matrix driver: each entry's source-term switches are replaced by `switches/switch_lab_shrd`'s, the rest of the entry kept `(v)` commit `db2c27c`, `regtests/cmake/stage.cmake` | The way the matrix reaches the Kokkos `W3SRCE`, since no `matrix.base` switch passes its gate. | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |
| WW3GPU_MPI_RANKS | the rank count substituted for `$np`, `$nr` and `$npl` in MPI matrix entries `(v)` `regtests/CMakeLists.txt`, `regtests/cmake/ww3gpu_common.cmake` | The matrix's default is 4; it is also the required number of ids in `WW3GPU_CUDA_DEVICES`. | [regtests/CMakeLists.txt](../regtests/CMakeLists.txt), [regtests/cmake/run_entry.cmake](../regtests/cmake/run_entry.cmake) |
| WW_KOKKOS_STRICT / KOKKOS_NML / WW_BUILD_TESTS (proposed) | names proposed on 2026-10-18 for a flag that turns every fallback to the Fortran into a stop, a namelist group for the run-time flags, and a CMake option for an install-only configure of `ww_kokkos`; none exists ⚠ | Next steps of the production gap list. | [docs/PRODUCTION_READINESS_202610.md](PRODUCTION_READINESS_202610.md) |
| twin kernel (FESOM2) | the C original of a kernel, kept beside its Kokkos rewrite and run on the same live state when `FESOM_KK_VERIFY` is set; Serial must match it exactly `(v)` (Koldunov et al. 2026, §4.4) | This repository has no twin: the Fortran routine is the reference, selected by its `WW_KOKKOS_<PART>` flag, and compared only inside WW3's regtests (ADR-0010). | [notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md](../notes/202610170112-fesom2-went-through-c-ww3-goes-straight-to-kokkos.md) |

## Citation and licensing

| Term | Expansion | What it is | Where it appears |
|---|---|---|---|
| DOI / concept DOI | Digital Object Identifier; the concept DOI names every version of a record at once `(v)` [README.md](../README.md#how-to-cite) | `10.5281/zenodo.23221351` resolves to the latest release; each release also gets its own (v0.1.1: `10.5281/zenodo.23233540`; v0.1.0: `10.5281/zenodo.23221352`). | [README.md](../README.md), [CITATION.cff](../CITATION.cff) |
| WW3DG / the WW3 manual | The WAVEWATCH III® Development Group, author of "User manual and system documentation of WAVEWATCH III® version 6.07", Tech. Note 333, NOAA/NWS/NCEP/MMAB, 2019 `(v)` `WW3/manual/README_manual_reference` at `03adda91` | The published PDF is version 6.07 (466 pages, [pubs/proposal/REFERENCES.md](../pubs/proposal/REFERENCES.md)); the LaTeX source in `WW3/manual/` is newer (`\WWver` = 7.14 in `defs.tex`) and differs between pins. | [docs/WW3_MANUAL_DIGEST_SURVEY_202610.md](WW3_MANUAL_DIGEST_SURVEY_202610.md), [pubs/proposal/refs.bib](../pubs/proposal/refs.bib) |
| Zenodo | CERN's open research repository `(v)` [`.zenodo.json`](../.zenodo.json) | Archives every GitHub release of this repo through its webhook and mints the DOIs. | [README.md](../README.md), [`.agents/skills/release`](../.agents/skills/release/SKILL.md) |
| DataCite | the registration agency for Zenodo's DOIs `(v)` [`.agents/skills/release`](../.agents/skills/release/SKILL.md) | Its API shows a new version DOI when zenodo.org is unreachable. | [`.agents/skills/release`](../.agents/skills/release/SKILL.md) |
| ORCID | Open Researcher and Contributor ID `(v)` [CITATION.cff](../CITATION.cff) | The author's persistent researcher identifier, `0009-0009-1056-7661`, carried into every DOI record. | [CITATION.cff](../CITATION.cff), [`.zenodo.json`](../.zenodo.json) |
| codemeta / `codemeta.json` | CodeMeta, a JSON-LD vocabulary for software metadata, version 3.0 `(v)` [codemeta.json](../codemeta.json) (`@context` `https://w3id.org/codemeta/3.0`) | Generated from `CITATION.cff` and `.zenodo.json` by `scripts/codemeta.py` for software indexes; ⚠ that Software Heritage and OpenAIRE read it is from their documentation, not checked here. | [.github/workflows/citation.yml](../.github/workflows/citation.yml), [`.agents/skills/release`](../.agents/skills/release/SKILL.md) |
| CFF / `CITATION.cff` | Citation File Format 1.2.0 `(v)` [CITATION.cff](../CITATION.cff) | Drives GitHub's "Cite this repository" button; validated in CI by `cffconvert`. | [README.md](../README.md), [.github/workflows/citation.yml](../.github/workflows/citation.yml) |
| LGPL-3.0-or-later | GNU Lesser General Public License, version 3 or later `(v)` [README.md](REPO_GUIDE_202611.md#licensing) | WW3's licence, so the kernels translated from it carry it too; the rest of the repo is MIT. | [README.md](../README.md), [kokkos/README.md](../kokkos/README.md) |
| `just release` | `scripts/release.sh`: tag an up-to-date `main` as `vX.Y.Z` (default: the next patch) and push; `weekly-release.yml` runs it every Friday at 09:00 BRT `(v)` [justfile](../justfile) | `release.yml` publishes the GitHub release and Zenodo mints its DOI. | [README.md](../README.md) |
| SWHID | Software Heritage persistent IDentifier `(v)` [swh-save.yml](../.github/workflows/swh-save.yml) | The intrinsic identifier (`swh:1:…`) Software Heritage gives an archived snapshot, release or file; `swh-save.yml` requests a Save Code Now of this repository on each release, and Zenodo shows the SWHID of its own deposit. | [.agents/skills/release/SKILL.md](../.agents/skills/release/SKILL.md) |

## Remissive index

Every term above, alphabetically, with the section it lives in.

- -fmath-errno / -fno-math-errno: [HPC and software](#hpc-and-software)
- `02-regional-real-forcing`: [This repository's own names](#this-repositorys-own-names)
- 7.14: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `ACCESS='STREAM'`: [HPC and software](#hpc-and-software)
- BJA: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- coast case / `scripts/coast_case.sh`: [This repository's own names](#this-repositorys-own-names)
- CUDA-aware MPI: [HPC and software](#hpc-and-software)
- DIA halo layout: [HPC and software](#hpc-and-software)
- DualView: [HPC and software](#hpc-and-software)
- `fcheck`: [HPC and software](#hpc-and-software)
- FLCL: [HPC and software](#hpc-and-software)
- `FMNMX`: [HPC and software](#hpc-and-software)
- H2D / D2H: [HPC and software](#hpc-and-software)
- halo exchange: [HPC and software](#hpc-and-software)
- `LIBERROR_*`: [HPC and software](#hpc-and-software)
- PyO3 / Maturin / `abi3`: [HPC and software](#hpc-and-software)
- manylinux / `ldd`: [HPC and software](#hpc-and-software)
- A100 / MI250X: [HPC and software](#hpc-and-software)
- ABI: [HPC and software](#hpc-and-software)
- A2A / `para:*`: [This repository's own names](#this-repositorys-own-names)
- ABNT: [HPC and software](#hpc-and-software)
- ABPI0 / ABPIN / ABPOS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ADA89: [HPC and software](#hpc-and-software)
- ADA89 / HOPPER90: [HPC and software](#hpc-and-software)
- ADR-0001: [This repository's own names](#this-repositorys-own-names)
- ADR-0002: [This repository's own names](#this-repositorys-own-names)
- ADR-0003: [This repository's own names](#this-repositorys-own-names)
- ADR-0004: [This repository's own names](#this-repositorys-own-names)
- ADR-0005: [This repository's own names](#this-repositorys-own-names)
- ADR-0007: [This repository's own names](#this-repositorys-own-names)
- ADR-0010: [This repository's own names](#this-repositorys-own-names)
- AFTER_ENDFILE / IOSTAT 5001: [HPC and software](#hpc-and-software)
- agentic coding / agentic research: [HPC and software](#hpc-and-software)
- agentic coding: [HPC and software](#hpc-and-software)
- agentic research: [HPC and software](#hpc-and-software)
- AGENTS_KOKKOS: [This repository's own names](#this-repositorys-own-names)
- ai-memory: [HPC and software](#hpc-and-software)
- chaceon: [Models, projects and institutions](#models-projects-and-institutions)
- Copernicus Marine Service / CMEMS: [Models, projects and institutions](#models-projects-and-institutions)
- thetao: [Models, projects and institutions](#models-projects-and-institutions)
- just run: [This repository's own names](#this-repositorys-own-names)
- WW3-metocean-7.14/: [This repository's own names](#this-repositorys-own-names)
- Gmsh / .msh: [This repository's own names](#this-repositorys-own-names)
- AIFS Single Wave: [Models, projects and institutions](#models-projects-and-institutions)
- AINIT / AINIT2 / INFLAGS1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Amdahl: [HPC and software](#hpc-and-software)
- AMUX / AMUXMS / ATMUX / ATMUXR / AMUXE / AMUXD / AMUXJ / VBRMV: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- AMUX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- AMUXD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- AMUXE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- AMUXJ: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- AMUXMS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Antigravity / Consensus / NotebookLM: [HPC and software](#hpc-and-software)
- `archify`: [HPC and software](#hpc-and-software)
- `MAPSF` / `MAPFS`: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLD2 / APPENDTAIL / CALC_FPI / HSTOT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ASan: [HPC and software](#hpc-and-software)
- ASan / UBSan: [HPC and software](#hpc-and-software)
- ASCII: [WW3 switches](#ww3-switches)
- ASD-STE100 / STE / `ste`: [HPC and software](#hpc-and-software)
- ASF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ASPAR_JAC / B_JAC / CAD_THE / CAS_SIG / CWNB_SIG_M2 / U_JAC / ASPAR_DIAG_ALL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ASTR / SETVUF_FAST / VUF / TIDE_SET_INDICES / TIDE_PREDICT / TIDE_PREDICT_ONLY: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ASTR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ASymSmatTimVec: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ATMUX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ATMUXR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- automatic array: [HPC and software](#hpc-and-software)
- AVX2 / x86-64-v3 / gather: [HPC and software](#hpc-and-software)
- AWESOME-WW3: [This repository's own names](#this-repositorys-own-names)
- AWI: [Models, projects and institutions](#models-projects-and-institutions)
- B4B: [WW3 switches](#ww3-switches)
- b4b: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- backend: [HPC and software](#hpc-and-software)
- BCGSTAB / RUNRC / BISINIT / BRKDN / STOPBIS / TIDYCG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- BCGSTAB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `bench/`: [This repository's own names](#this-repositorys-own-names)
- `bench/results/`: [This repository's own names](#this-repositorys-own-names)
- `bench_snl1.cpp`: [This repository's own names](#this-repositorys-own-names)
- BETAMAX: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- BETATB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- BIN2NC: [WW3 switches](#ww3-switches)
- `bind(C)`: [HPC and software](#hpc-and-software)
- `bind(C)` / ISO_C_BINDING / `extern "C"`: [HPC and software](#hpc-and-software)
- BISINIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- BITWISE_PROOF: [This repository's own names](#this-repositorys-own-names)
- BLOCK_SOLVER_INIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- bmi-wavewatch3: [HPC and software](#hpc-and-software)
- BRKDN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- BS0: [WW3 switches](#ww3-switches)
- BS0 / BS1: [WW3 switches](#ww3-switches)
- BS1: [WW3 switches](#ww3-switches)
- BT0: [WW3 switches](#ww3-switches)
- BT0 / BT1 / BT4 / BT8 / BT9: [WW3 switches](#ww3-switches)
- BT1: [WW3 switches](#ww3-switches)
- BT4: [WW3 switches](#ww3-switches)
- BT8: [WW3 switches](#ww3-switches)
- BT9: [WW3 switches](#ww3-switches)
- BYDRZ: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `cabs`: [This repository's own names](#this-repositorys-own-names)
- CALC_INTERP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CALC_ND: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CALC_U3STOKES / CALC_WBT / SECONDHH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CALC_USTAR (ST3): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CALDATT / DPYTHAG / DSVBKSB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CALDATT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CAP_ID: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- card deck: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- cc89: [HPC and software](#hpc-and-software)
- cc89 / sm_89 / compute capability 8.9: [HPC and software](#hpc-and-software)
- CCOSH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CD_MAX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- cdo: [HPC and software](#hpc-and-software)
- CDS: [HPC and software](#hpc-and-software)
- `cexp` / `cabs` / `_gfortran_pow_c8_i4`: [This repository's own names](#this-repositorys-own-names)
- `cexp`: [This repository's own names](#this-repositorys-own-names)
- CFF / `CITATION.cff`: [Citation and licensing](#citation-and-licensing)
- cgfnc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CGINIC3_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CINXSI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CLATF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CLATS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Claude Tag: [HPC and software](#hpc-and-software)
- CMPLX_COSH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CMPLX_SINH / CMPLX_COSH / CMPLX_TANH2 / NR_CORR / KDPC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CMPLX_SINH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CMPLX_TANH2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- coarray: [HPC and software](#hpc-and-software)
- codemeta / `codemeta.json`: [Citation and licensing](#citation-and-licensing)
- CFL: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- CG: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- CG1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CHA: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- chave de execução: [This repository's own names](#this-repositorys-own-names)
- chave de execução / runtime switch: [This repository's own names](#this-repositorys-own-names)
- CI: [HPC and software](#hpc-and-software)
- CMake presets: [HPC and software](#hpc-and-software)
- CNPq: [Models, projects and institutions](#models-projects-and-institutions)
- CNPq / MCTI / Finep: [Models, projects and institutions](#models-projects-and-institutions)
- coding agent: [HPC and software](#hpc-and-software)
- COFRM4 / IS0_pdlib / FSGEOADVECT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- comparador por campo: [This repository's own names](#this-repositorys-own-names)
- comparador por campo / per-field comparator: [This repository's own names](#this-repositorys-own-names)
- compute capability 8.9: [HPC and software](#hpc-and-software)
- COMPUTE_REDUCTION_PSI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CONSTANTS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CONSTANTS / constants.F90: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- constants.F90: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Context7 / MCP: [HPC and software](#hpc-and-software)
- `CONTIGUOUS`: [HPC and software](#hpc-and-software)
- `CONTIGUOUS` / `INTENT` / `PURE` / explicit interface: [HPC and software](#hpc-and-software)
- Copilot: [HPC and software](#hpc-and-software)
- COU: [WW3 switches](#ww3-switches)
- course book: [This repository's own names](#this-repositorys-own-names)
- COV: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `CPU_TIME`: [HPC and software](#hpc-and-software)
- `create_mirror_view`: [HPC and software](#hpc-and-software)
- CRITOS / FRACOS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- critérios de concordância: [This repository's own names](#this-repositorys-own-names)
- critérios de concordância / agreement criteria: [This repository's own names](#this-repositorys-own-names)
- CRT0: [WW3 switches](#ww3-switches)
- CRT0 / CRT1 / CRT2, CRX0 / CRX1 / CRX2: [WW3 switches](#ww3-switches)
- CRT1: [WW3 switches](#ww3-switches)
- CRT2: [WW3 switches](#ww3-switches)
- CRX0: [WW3 switches](#ww3-switches)
- CRX1: [WW3 switches](#ww3-switches)
- CRX2: [WW3 switches](#ww3-switches)
- CSC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CSINH / CCOSH / CALC_ND: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CSINH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CSR / CSC / MSR / MSC / ELL / DIA format / JAD / VBR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CSR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CTest: [HPC and software](#hpc-and-software)
- CTMAX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- CUDA: [HPC and software](#hpc-and-software)
- CUDA / CUDA Fortran: [HPC and software](#hpc-and-software)
- CUDA Fortran: [HPC and software](#hpc-and-software)
- `cuda-h100-release` / `WW_KOKKOS_ARCH`: [This repository's own names](#this-repositorys-own-names)
- `cuda-release`: [This repository's own names](#this-repositorys-own-names)
- current.ww3: [WW3 programs and files](#ww3-programs-and-files)
- cuTile / CUDA Tile / TileGym: [HPC and software](#hpc-and-software)
- CURRLINE: [WW3 programs and files](#ww3-programs-and-files)
- CURV: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- CVMix: [Models, projects and institutions](#models-projects-and-institutions)
- DAXPY: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DDOT / DAXPY / DNRM2 / DLASSQ / PGMRES: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DDOT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DEALLOCATE_PDLIB_GLOBAL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DELTA / CGINIC3_CHENG / SMOOTH_K / IC3TABLE_CHENG / IC3PRECALC_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DELTA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Df1f2theta / W3ADDIG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Df1f2theta: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DIA format: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DKRZ: [Models, projects and institutions](#models-projects-and-institutions)
- DLASSQ: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DNRM2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DPO / WAO / WDO / ASO / CAO / CDO / ICEO / ICEHO / ICEFO / SPCO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DPYTHAG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DRFUN_DBLE_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DRFUN_QUAD_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DSEC21 / TICK21: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DSIP / FACHFA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DSVBKSB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- D (VS: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- data-residency ladder: [This repository's own names](#this-repositorys-own-names)
- DataCite: [Citation and licensing](#citation-and-licensing)
- D1–D6: [This repository's own names](#this-repositorys-own-names)
- DB0: [WW3 switches](#ww3-switches)
- DB0 / DB1: [WW3 switches](#ww3-switches)
- DB1: [WW3 switches](#ww3-switches)
- Developer Program / Academic Grant Program / DLI: [HPC and software](#hpc-and-software)
- `deep_copy`: [HPC and software](#hpc-and-software)
- definition of done (six items): [This repository's own names](#this-repositorys-own-names)
- DEL: [Models, projects and institutions](#models-projects-and-institutions)
- DEPTH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- develop: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- develop / 7.14: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- devShell: [HPC and software](#hpc-and-software)
- devcontainer / `agent_env.sh`: [This repository's own names](#this-repositorys-own-names)
- DIA: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- dir: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- dir, dp (DIR, DP): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- DIST: [WW3 switches](#ww3-switches)
- DISTAB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DMIN: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `do concurrent`: [HPC and software](#hpc-and-software)
- do not improve": [This repository's own names](#this-repositorys-own-names)
- `docker/Dockerfile` / `just dbuild` / `just drun` / `just d<recipe>` / `WW3GPU_PREBUILT`: [This repository's own names](#this-repositorys-own-names)
- DoD: [This repository's own names](#this-repositorys-own-names)
- `docs/log/`: [This repository's own names](#this-repositorys-own-names)
- Docker: [HPC and software](#hpc-and-software)
- DOE: [Models, projects and institutions](#models-projects-and-institutions)
- DOE / E3SM / ORNL / LANL: [Models, projects and institutions](#models-projects-and-institutions)
- DOI / concept DOI: [Citation and licensing](#citation-and-licensing)
- dp (DIR: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- DP): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- DPT: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- DSIE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DSII10Hz: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DSS0: [WW3 switches](#ww3-switches)
- DTH: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- DTKTH: [WW3 programs and files](#ww3-programs-and-files)
- DTMAX: [WW3 programs and files](#ww3-programs-and-files)
- DTMAX / DTXY / DTKTH / DTMIN: [WW3 programs and files](#ww3-programs-and-files)
- DTMIN: [WW3 programs and files](#ww3-programs-and-files)
- DTXY: [WW3 programs and files](#ww3-programs-and-files)
- E-cores: [HPC and software](#hpc-and-software)
- E3DF / P2MSF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- E3SM: [Models, projects and institutions](#models-projects-and-institutions)
- ecCodes: [HPC and software](#hpc-and-software)
- ecCodes / grib_to_netcdf / grib_copy / grib_ls: [HPC and software](#hpc-and-software)
- ECMWF: [Models, projects and institutions](#models-projects-and-institutions)
- ECWAM: [Models, projects and institutions](#models-projects-and-institutions)
- EF: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- efth: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- ELL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- EMC: [Models, projects and institutions](#models-projects-and-institutions)
- ERA5: [HPC and software](#hpc-and-software)
- ERA5 / CDS: [HPC and software](#hpc-and-software)
- escada de residência de dados: [This repository's own names](#this-repositorys-own-names)
- escada de residência de dados / data-residency ladder: [This repository's own names](#this-repositorys-own-names)
- ESMF: [Models, projects and institutions](#models-projects-and-institutions)
- etapas 1–4: [This repository's own names](#this-repositorys-own-names)
- etapas 1–4 / steps 1–4: [This repository's own names](#this-repositorys-own-names)
- EWN1 / DSIE / N1MAX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- EWN1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `examples/01-fetch-limited-growth`: [This repository's own names](#this-repositorys-own-names)
- `examples/01-fetch-limited-growth` / `02-regional-real-forcing`: [This repository's own names](#this-repositorys-own-names)
- execução de referência congelada: [This repository's own names](#this-repositorys-own-names)
- execução de referência congelada / frozen reference run: [This repository's own names](#this-repositorys-own-names)
- execution space: [HPC and software](#hpc-and-software)
- execution space / memory space: [HPC and software](#hpc-and-software)
- EXPAND (W3SNLS): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- explicit interface: [HPC and software](#hpc-and-software)
- EXPAND: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- EXPND2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- EXTCDE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `--expt-relaxed-constexpr` / nvcc `#20013-D`: [HPC and software](#hpc-and-software)
- `extern "C"`: [HPC and software](#hpc-and-software)
- EXTIOF / EXTOPN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- F, E: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- F90: [WW3 switches](#ww3-switches)
- FBI (NL4): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- fence: [HPC and software](#hpc-and-software)
- fence / `Kokkos::fence()`: [HPC and software](#hpc-and-software)
- FESOM2: [Models, projects and institutions](#models-projects-and-institutions)
- fetch: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `-ffp-contract`: [HPC and software](#hpc-and-software)
- FIELD%LIST: [WW3 programs and files](#ww3-programs-and-files)
- FIELD%PARTITION: [WW3 programs and files](#ww3-programs-and-files)
- FIELD%TIMESPLIT: [WW3 programs and files](#ww3-programs-and-files)
- FIELD%TIMESPLIT / FIELD%PARTITION / FIELD%LIST: [WW3 programs and files](#ww3-programs-and-files)
- FIELD%TYPE: [WW3 programs and files](#ww3-programs-and-files)
- `_FillValue`: [HPC and software](#hpc-and-software)
- `finalize`: [HPC and software](#hpc-and-software)
- FILER / FILEW / FILED / SPCONV / FLBPI / NAPBPT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FINDROOTS_NR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Finep: [Models, projects and institutions](#models-projects-and-institutions)
- fixed-output derivation: [HPC and software](#hpc-and-software)
- `fixture_io.{hpp,cpp}`: [This repository's own names](#this-repositorys-own-names)
- `fixture_io.{hpp,cpp}` / `ww::fixture::load()`: [This repository's own names](#this-repositorys-own-names)
- FLAGTR: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- flake: [HPC and software](#hpc-and-software)
- FLD0: [WW3 switches](#ww3-switches)
- FLD0 / FLD1 / FLD2: [WW3 switches](#ww3-switches)
- FLD1: [WW3 switches](#ww3-switches)
- FLD2: [WW3 switches](#ww3-switches)
- float32: [HPC and software](#hpc-and-software)
- FLOGRD / FLOGR2 / FLGRDALL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FLOGRR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FLOLOC / FLPART: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FLX0: [WW3 switches](#ww3-switches)
- FLX0–FLX5: [WW3 switches](#ww3-switches)
- FLX1: [WW3 switches](#ww3-switches)
- FLX2: [WW3 switches](#ww3-switches)
- FLX3: [WW3 switches](#ww3-switches)
- FLX4: [WW3 switches](#ww3-switches)
- FLX4A0: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FLX5: [WW3 switches](#ww3-switches)
- FMA: [HPC and software](#hpc-and-software)
- FMA / `-ffp-contract` / `--fmad`: [HPC and software](#hpc-and-software)
- `--fmad`: [HPC and software](#hpc-and-software)
- Fortran 90: [HPC and software](#hpc-and-software)
- Fortran 90 / ISO/IEC 1539:1991: [HPC and software](#hpc-and-software)
- FORTRAN: [HPC and software](#hpc-and-software)
- FORTRAN / IBM 704: [HPC and software](#hpc-and-software)
- fp (FP): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- FP32: [HPC and software](#hpc-and-software)
- FP32 / FP64 / float32: [HPC and software](#hpc-and-software)
- FP64: [HPC and software](#hpc-and-software)
- FPI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FPIS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FREQ1 (FR1): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- FreqShiftMethod / IMEM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- frozen reference run: [This repository's own names](#this-repositorys-own-names)
- FSNIMP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FSTOTALIMP / B_JGS_USE_JACOBI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FTE / FTF / FTWN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FTE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FTF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FTWN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FULL / PARTIAL / default (Kokkos modes): [This repository's own names](#this-repositorys-own-names)
- FUNC0_ZHAO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FUNC1_ZHAO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FUNCD_FDERIV: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FUNCD_FVAL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- F_ZHAO_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- F_ZHAO_V1 / FUNC0_ZHAO / FUNC1_ZHAO / F_ZHAO_CHENG / DRFUN_DBLE_CHENG / DRFUN_QUAD_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- F_ZHAO_V1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GAULEG / INSNLGQM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GAULEG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `#pragma GCC novector`: [HPC and software](#hpc-and-software)
- gdb stack sampling: [HPC and software](#hpc-and-software)
- GEBCO: [HPC and software](#hpc-and-software)
- GEFS-Wave: [Models, projects and institutions](#models-projects-and-institutions)
- GEFS: [HPC and software](#hpc-and-software)
- `gen_snl1_fixture`: [This repository's own names](#this-repositorys-own-names)
- `gen_snl1_fixture` / `snl1_nk25_nth24.bin` / `snl1-fixtures`: [This repository's own names](#this-repositorys-own-names)
- `gen_snl1_ww3lib`: [This repository's own names](#this-repositorys-own-names)
- `gen_snl1_ww3lib` / `just l1-crosscheck`: [This repository's own names](#this-repositorys-own-names)
- genes_gmd: [HPC and software](#hpc-and-software)
- `_gfortran_pow_c8_i4`: [This repository's own names](#this-repositorys-own-names)
- GET_JSEA_IBELONG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GFS v17: [Models, projects and institutions](#models-projects-and-institutions)
- GFS-Wave: [Models, projects and institutions](#models-projects-and-institutions)
- GFS: [HPC and software](#hpc-and-software)
- GFS / GEFS: [HPC and software](#hpc-and-software)
- GH200: [HPC and software](#hpc-and-software)
- GH200 / NVLink-C2C: [HPC and software](#hpc-and-software)
- GINIT / SINIT / PINIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GitHub Pages / chunkedhtml / MathML: [HPC and software](#hpc-and-software)
- GIVENS / IMPLU / UPPDIR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GIVENS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GKE (NL5): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- GLWU: [Models, projects and institutions](#models-projects-and-institutions)
- GMD (journal): [Models, projects and institutions](#models-projects-and-institutions)
- GMD (NL3): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- GMSH: [HPC and software](#hpc-and-software)
- GoogleTest: [HPC and software](#hpc-and-software)
- GoogleTest / GTest: [HPC and software](#hpc-and-software)
- gprof: [HPC and software](#hpc-and-software)
- `gprof_table.sh`: [This repository's own names](#this-repositorys-own-names)
- `gprof_table.sh` / `perf_table.sh` / `just profile`: [This repository's own names](#this-repositorys-own-names)
- GRIDS / SGRDS / MPARS / NGRIDS / NAUXGR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GTYPE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- GUGINIT / AREA_SI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- H100 NVL: [HPC and software](#hpc-and-software)
- HasNaN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- HIP: [HPC and software](#hpc-and-software)
- HIP / SYCL / HPX: [HPC and software](#hpc-and-software)
- Hook table (`ww_w3wave_hooks`, `IogrHooks`, `W3OutgHooks`): [This repository's own names](#this-repositorys-own-names)
- HPX: [HPC and software](#hpc-and-software)
- I10: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- i9-14900: [HPC and software](#hpc-and-software)
- IAPPRO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IBM 704: [HPC and software](#hpc-and-software)
- IC3PRECALC_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IC3TABLE_CHENG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ICL DAP: [HPC and software](#hpc-and-software)
- ICLO / ICLO_NONE / ICLO_GRDI / ICLO_GRDJ / ICLO_TRDL / ICLO_TRPL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ICPRT / DTPRT / FINSIZ: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IFILE4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IJKCel3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IJKUFc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IJKVFc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IK10Hz: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IKN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IL / IW / II: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ILU0 / ILUT / QSPLIT / LUSOL / LUTSOL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ILU0: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ILUT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IMOD / IGRID: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IMPFSN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IMPLU: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INFLD / SIG2WN / WND2SAT / TAIL_ID / TAILTYPE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INFLD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INIT_GET_ISEA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- initFromGridDim / ComputeListNP_ListNPA_ListIPLG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INPTAB / W3BETA / BETATB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INPTAB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INSIN3 / TABU_STRESS / TABU_TAUHF / TAUT / TAUHFT (ST3): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INSIN3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INSNL4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INSNLGQM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INXOUT / NDSOG / IOTST / IDSTR / VEROGR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IOBDP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IOBDP_LOC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IOBP / IOBPD / IOBPA (and their `_LOC` copies): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IOSTAT: [HPC and software](#hpc-and-software)
- IOSTYP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IPASS2 / IOTST: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IPBPI / ISBPI / RDBPI / XBPI / YBPI (and IPBPO, ISBPO, RDBPO, XBPO, YBPO): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IRANGE / RRANGE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IRANGE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IS2DISP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IS_IN_UNGRID: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ISGRD / IPARS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ISO/IEC 1539:1991: [HPC and software](#hpc-and-software)
- ITIME / IPASS / IDLAST / ITSTEP / FLCOLD / FLIWND: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ITRACE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- JACOBI_INIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- JAD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- KDMAX / RDKMIN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- KDPC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `kokkos/PORT_RANKING.md` / `/port-next`: [This repository's own names](#this-repositorys-own-names)
- `gpu/`: [This repository's own names](#this-repositorys-own-names)
- GQM: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Graphify / tree-sitter: [HPC and software](#hpc-and-software)
- Graphify: [HPC and software](#hpc-and-software)
- GRAV: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- GRIB: [HPC and software](#hpc-and-software)
- GRIB / GRIB2: [HPC and software](#hpc-and-software)
- GRIB2: [HPC and software](#hpc-and-software)
- grib_copy: [HPC and software](#hpc-and-software)
- grib_ls: [HPC and software](#hpc-and-software)
- grib_to_netcdf: [HPC and software](#hpc-and-software)
- gridgen: [HPC and software](#hpc-and-software)
- gridgen / genes_gmd / OceanMesh2D / GMSH / SMS: [HPC and software](#hpc-and-software)
- GSE: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- GTest: [HPC and software](#hpc-and-software)
- H100: [HPC and software](#hpc-and-software)
- H100 / RTX 4090: [HPC and software](#hpc-and-software)
- HBM: [HPC and software](#hpc-and-software)
- HDF5: [HPC and software](#hpc-and-software)
- HOMOG_COUNT: [WW3 programs and files](#ww3-programs-and-files)
- HOMOG_COUNT / HOMOG_INPUT: [WW3 programs and files](#ww3-programs-and-files)
- HOMOG_INPUT: [WW3 programs and files](#ww3-programs-and-files)
- Kokkos::single: [HPC and software](#hpc-and-software)
- LCLO / L360: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LDSOL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LDSOLC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LDSOLL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LFACTOR / TAU_WAVE_ATMOS / TAUWINDS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LFACTOR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- libdevice: [HPC and software](#hpc-and-software)
- `libm_device.hpp` / `ww::dm` / `WW_KOKKOS_LIBM`: [This repository's own names](#this-repositorys-own-names)
- `regtest-selected`: [HPC and software](#hpc-and-software)
- `scripts/libm_bits.sh` / `kokkos/tools/libm_bits/` / `ww::libm`: [This repository's own names](#this-repositorys-own-names)
- `gen_tables` / `ww_libm_tables.hpp` / `WW_LIBM_HOST_FMA`: [This repository's own names](#this-repositorys-own-names)
- libmvec / `_ZGVbN4vv_powf`: [This repository's own names](#this-repositorys-own-names)
- LPDLIB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LRECL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LSLOC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LSOL / LDSOL / LSOLC / LDSOLC / LDSOLL / USOL / UDSOL / USOLC / UDSOLC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LSOL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LSOLC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LUSOL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- LUTSOL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPFS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPSMC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPST2 / MAPWN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPSTA_LOC / INDEX_MAP / NBND_MAP / MAPSTA_HACK: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPSTA_SMC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPTMP / AUX1 / AUX2 / TIMETAG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPTST: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MPIBUF / NSPLOC / GSTORE / SSTORE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MSC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MSR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- N1MAX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NAPFLD / FLOUT / NRQGO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NAPROC / UNDEF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NAPRST: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NBI / NBI2 / NBO / NBO2 / NFBPO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ncgen / CDL: [HPC and software](#hpc-and-software)
- nest1.ww3 .. nest9.ww3: [WW3 programs and files](#ww3-programs-and-files)
- NITTIN / CINXSI / CD_MAX / CAP_ID / FLX4A0: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NITTIN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NK10Hz / IK10Hz / SIG10Hz / DSII10Hz: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NK10Hz: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NLINIT / NSPECX / IPnn / IMnn / ICnn: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NNIDX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NOGRP / NGRPP / NOEXTR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NOPTS / PTLOC / IPTINT / PTIFAC / PTNME / GRDID: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NOVAL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- npa / iplg: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NR_CORR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NRLv: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NSIZE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NTPROC / NAPLOG / NAPERR / IOSTYP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- OARST: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- OFILES / FNMPNT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- OFILES / IPASS1 / WRITE1 / FNMGRD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Oh My Pi / omp: [HPC and software](#hpc-and-software)
- OpenRig / rig / seat / `ww3port`: [HPC and software](#hpc-and-software)
- OpenShell: [HPC and software](#hpc-and-software)
- optionCall: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- OUTFLAGS / NXXX / X* arrays: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_ABORT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_FIELD_VEC / DO_OUTPUT_EXCHANGES / GET_ARRAY_SIZE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_INIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_IOBP_INIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_MAPSTA_INIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_NNZ / B_JGS_BLOCK_GAUSS_SEIDEL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_NSEAL / PDLIB_NSEALM / JX_TO_JSEA / ISEA_TO_JSEA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PDLIB_W3XYPUG_BLOCK_IMPLICIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PGMRES: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `__powisf2`: [This repository's own names](#this-repositorys-own-names)
- pnt_wght.<ext>.nc / out.pnt_wght.<ext>.nc: [WW3 programs and files](#ww3-programs-and-files)
- points in lanes: [HPC and software](#hpc-and-software)
- POS_TRICK / ListISPprevDir / ListISPnextDir / ListISPprevFreq / ListISPnextFreq: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PRINT_MEMCHECK: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- QFunc / VpFunc / VmFunc / UFunc / TFunc / ASymSmatTimVec: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- QFunc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- QSPLIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- RDHPCS / Ursa / Rhea: [Models, projects and institutions](#models-projects-and-institutions)
- Record marker: [This repository's own names](#this-repositorys-own-names)
- resident `VA` / `ww_va_*` / `WW_KOKKOS_VA_*`: [This repository's own names](#this-repositorys-own-names)
- RRANGE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- RSTYPE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- RUNRC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SECONDHH / VMIN_D / VPLUS_D: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SECONDHH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- self-hosted runner: [HPC and software](#hpc-and-software)
- SENA: [Models, projects and institutions](#models-projects-and-institutions)
- SET_IOBDP_PDLIB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SET_IOBPA_PDLIB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SET_UP_NSEAL_NSEALM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SETDEPTH / IOBDP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SETDEPTH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SETVUF_FAST: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SGRD / MPAR / SRCP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- shloxr: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SIG10Hz: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SIG2WN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SIGN_VSD_PATANKAR_WW3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SIGN_VSD_SEMI_IMPLICIT_WW3 / SIGN_VSD_PATANKAR_WW3 / optionCall / LSLOC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SIGN_VSD_SEMI_IMPLICIT_WW3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCGradn: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCGtCrfr: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCIDX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCkUNO2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCMASK: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCOTYPE / COV / MAPSMC / SMCMASK / SMCIDX / NOVAL / NNIDX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCOTYPE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCxUNO2r / SMCyUNO2r / NRLv / IJKUFc / IJKVFc / IJKCel3 / CLATS / CLATF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCxUNO2r: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMCyUNO2r: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMOOTH_K: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SPARSKIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SPATIAL_GRID / NVECTRI / COORDMAX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SPPNT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SRCTRM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- static parity: [This repository's own names](#this-repositorys-own-names)
- STEXU / STEYU / STEDU: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- STME21: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- STOPBIS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- switch_NCEP_st2 / switch_USACE_1 / switch_NRL3: [WW3 switches](#ww3-switches)
- switch_NCEP_st2: [WW3 switches](#ww3-switches)
- switch_NRL3: [WW3 switches](#ww3-switches)
- switch_USACE_1: [WW3 switches](#ww3-switches)
- SWL6B1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SWL6CSTB1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SWL6S6 / SWL6B1 / SWL6CSTB1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SWL6S6: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SYPD: [HPC and software](#hpc-and-software)
- TABU_STRESS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TABU_TAUHF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TAIL_ID: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TAILTYPE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TAUHFT (ST3): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TAUT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TAU_WAVE_ATMOS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TAUWINDS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TFunc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TIDE_PREDICT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TIDE_PREDICT_ONLY: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TIDE_SET_INDICES: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TIDYCG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TLEV / TLN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TOFRST / TONEXT / TOLAST / DTOUT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- TSTOUT / LPDLIB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- twin kernel (FESOM2): [This repository's own names](#this-repositorys-own-names)
- UDSOL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UDSOLC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UFunc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UOST_SETGRID / UOST_SRCTRMCOMPUTE / UOST_SOURCETERM / SRCTRM / UOST_SOURCETERM_SETGRID / UOST_SOURCETERM_COMPUTE / COMPUTE_REDUCTION_PSI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UOST_SETGRID: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UOST_SOURCETERM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UOST_SOURCETERM_COMPUTE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UOST_SOURCETERM_SETGRID: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UOST_SRCTRMCOMPUTE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- UPPDIR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- US3DF / USSPF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- USOL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- USOLC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- USTDIR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VBR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VBRMV: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VmFunc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VMIN_D: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VpFunc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VPLUS_D: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VUF: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3ADDIG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3BETA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3CFLUG / UG_GRADIENTS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3CSPC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DIMW / W3DIMI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DIMW: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DIMX / W3DIMUG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DMO2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DMO5: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLD2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLDG / W3FLDO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLDH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLDTOIJ: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLGRDUPDT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX1MD / W3FLX1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX1MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX3MD / W3FLX3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX3MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX4MD / W3FLX4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX4MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX5: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX5MD / W3FLX5: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX5MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GNTX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GRMP / GSU (T_GSU): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GSUC / GSU_CREATE / T_GSU: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOPE / W3IOSF / W3CPRT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOPP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3KRTN / SMCkUNO2 / SMCGtCrfr / CTMAX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3KRTN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3KTP1 / W3KTP2 / W3KTP3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3KTP1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3LLTOEQ / SMCGradn: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3LLTOEQ: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3MAP1 / W3MAP2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3MAP1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3MAP2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3NESTUG / W3GFPT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3NNSC / T_NNS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PRO1MD / W3PRO2MD / W3PRO3MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PRO1MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3RPWNICE / FINDROOTS_NR / FUNCD_FVAL / FUNCD_FDERIV / IS2DISP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3RPWNICE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3S2XY_SMC / W3S2XY_SMCRG / W3S2XY_SMCRG_DIR / W3S2XY_SMCNN / W3S2XY_SMCNN_INT / MAPSTA_SMC / CALC_INTERP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3S2XY_SMC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3S2XY_SMCNN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3S2XY_SMCNN_INT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3S2XY_SMCRG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3S2XY_SMCRG_DIR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SDS1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SDS2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SDS3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3setaTargets: [This repository's own names](#this-repositorys-own-names)
- W3SETW / W3SETI / W3XETA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIN1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIN2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIN3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIN6: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNLS / EXPAND (W3SNLS): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNLS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SPR0: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SPR1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SPR2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SPR3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SPR6: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC0MD / W3SPR0: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC0MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC1MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC1MD: W3SPR1 / W3SIN1 / W3SDS1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC2MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC2MD: W3SPR2 / W3SIN2 / W3SDS2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC3MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC3MD: W3SPR3 / W3SIN3 / W3SDS3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC6MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC6MD: W3SPR6 / W3SIN6 / W3SDS6: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SWL4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SWL6: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SWLDMD (SWL): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SWLDMD (SWL): W3SWL4 / W3SWL6: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UBPT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UTAU / W3URHO / W3UIC1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XDMA / AINIT2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XYP1 / W3XYP2 / W3XYP3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XYP1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XYPFSNIMP / FSNIMP / IMPFSN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XYPFSNIMP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XYPUG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WADAT / FL_ALL / D_ONLY / NSEALM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WADATS / NADATA / IADATA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WCOSS2: [Models, projects and institutions](#models-projects-and-institutions)
- WithoutInitializing: [This repository's own names](#this-repositorys-own-names)
- wkfnc / cgfnc / INSNL4 / shloxr: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- wkfnc: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WND2SAT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `WW3GPU_CUDA_DEVICES`: [This repository's own names](#this-repositorys-own-names)
- `WW3GPU_MPI_RANKS`: [This repository's own names](#this-repositorys-own-names)
- `WW3GPU_SELECTION` / `WW3GPU_WW3` / `WW3GPU_DATA` / `WW3GPU_STRICT` / `WW3GPU_OMP_THREADS`: [This repository's own names](#this-repositorys-own-names)
- `hoff_matrix.sh`: [This repository's own names](#this-repositorys-own-names)
- HOPPER90: [HPC and software](#hpc-and-software)
- Hs (HS): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- HSPMIN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IC0: [WW3 switches](#ww3-switches)
- IC0–IC5: [WW3 switches](#ww3-switches)
- IC1: [WW3 switches](#ww3-switches)
- IC2: [WW3 switches](#ww3-switches)
- IC3: [WW3 switches](#ww3-switches)
- IC4: [WW3 switches](#ww3-switches)
- IC5: [WW3 switches](#ww3-switches)
- ice.ww3: [WW3 programs and files](#ww3-programs-and-files)
- ICELINE: [WW3 programs and files](#ww3-programs-and-files)
- IDFM: [WW3 programs and files](#ww3-programs-and-files)
- IDLA: [WW3 programs and files](#ww3-programs-and-files)
- IDLA / IDFM: [WW3 programs and files](#ww3-programs-and-files)
- IEEE: [HPC and software](#hpc-and-software)
- IFREMER: [Models, projects and institutions](#models-projects-and-institutions)
- IFREMER / SHOM: [Models, projects and institutions](#models-projects-and-institutions)
- IG1: [WW3 switches](#ww3-switches)
- IHMAX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- IMOD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INBND_COUNT: [WW3 programs and files](#ww3-programs-and-files)
- INBND_COUNT / INBND_POINT: [WW3 programs and files](#ww3-programs-and-files)
- INBND_POINT: [WW3 programs and files](#ww3-programs-and-files)
- .inp: [WW3 programs and files](#ww3-programs-and-files)
- INSNL1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INSNL3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INSNL3 / EXPAND / EXPND2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `INSNL1_REF`: [This repository's own names](#this-repositorys-own-names)
- `INTENT`: [HPC and software](#hpc-and-software)
- IS0: [WW3 switches](#ww3-switches)
- IS0 / IS1 / IS2: [WW3 switches](#ww3-switches)
- IS1: [WW3 switches](#ww3-switches)
- IS2: [WW3 switches](#ww3-switches)
- ISEA/JSEA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ISO_C_BINDING: [HPC and software](#hpc-and-software)
- JONSWAP: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Jules: [HPC and software](#hpc-and-software)
- `just release`: [Citation and licensing](#citation-and-licensing)
- just: [HPC and software](#hpc-and-software)
- just / justfile: [HPC and software](#hpc-and-software)
- `just build`: [This repository's own names](#this-repositorys-own-names)
- `just l1-crosscheck`: [This repository's own names](#this-repositorys-own-names)
- `just ww3-gpu-matrix`: [This repository's own names](#this-repositorys-own-names)
- `just ww3-gpu-matrix-fetch` / `-list` / `-selftest`: [This repository's own names](#this-repositorys-own-names)
- `just l2`: [This repository's own names](#this-repositorys-own-names)
- `just profile`: [This repository's own names](#this-repositorys-own-names)
- `just regtest`: [This repository's own names](#this-repositorys-own-names)
- `just rt`: [This repository's own names](#this-repositorys-own-names)
- `just rt` / `just build` / `just regtest`: [This repository's own names](#this-repositorys-own-names)
- `just src-*`: [This repository's own names](#this-repositorys-own-names)
- `just submodule-*`: [This repository's own names](#this-repositorys-own-names)
- justfile: [HPC and software](#hpc-and-software)
- k (WN): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Kahma & Calkoen (K&C92): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- KDMEAN: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Kokkos: [HPC and software](#hpc-and-software)
- KOKKOS (proposed): [WW3 switches](#ww3-switches)
- `kokkos/`: [This repository's own names](#this-repositorys-own-names)
- `Kokkos::fence()`: [HPC and software](#hpc-and-software)
- `Kokkos::initialize`: [HPC and software](#hpc-and-software)
- `Kokkos_ENABLE_DEBUG_BOUNDS_CHECK`: [HPC and software](#hpc-and-software)
- KOKKOS_H100_PLAN: [This repository's own names](#this-repositorys-own-names)
- KOKKOS_INLINE_FUNCTION: [HPC and software](#hpc-and-software)
- KOKKOS_LAMBDA: [HPC and software](#hpc-and-software)
- KOKKOS_LAMBDA / KOKKOS_INLINE_FUNCTION: [HPC and software](#hpc-and-software)
- KOKKOS_SNL1: [This repository's own names](#this-repositorys-own-names)
- KOKKOS_NML (proposed): [This repository's own names](#this-repositorys-own-names)
- KOKKOS_PART / W3KOKKOS_REPORT: [This repository's own names](#this-repositorys-own-names)
- `kokkos_spectra` / `ww3_self` / `WW_KOKKOS_SNL1_COUNT`: [This repository's own names](#this-repositorys-own-names)
- `--kokkos gpu` / `--kokkos resident` / `just perf-ww3-gpu`: [This repository's own names](#this-repositorys-own-names)
- Leanpub / Markua: [HPC and software](#hpc-and-software)
- L1: [HPC and software](#hpc-and-software)
- L1 / L2 / L3 / L4: [HPC and software](#hpc-and-software)
- `L1_test_intro`: [This repository's own names](#this-repositorys-own-names)
- `L1_test_intro` / `L1_test_snl1_tables` / `L1_test_snl1_dia` / `L1_test_snl1_shim` / `L1_test_nccmp_tol`: [This repository's own names](#this-repositorys-own-names)
- `L1_test_nccmp_tol`: [This repository's own names](#this-repositorys-own-names)
- `L1_test_snl1_dia`: [This repository's own names](#this-repositorys-own-names)
- `L1_test_snl1_shim`: [This repository's own names](#this-repositorys-own-names)
- `L1_test_snl1_tables`: [This repository's own names](#this-repositorys-own-names)
- L2: [HPC and software](#hpc-and-software)
- `L2_replay.sh`: [This repository's own names](#this-repositorys-own-names)
- `L2_replay.sh` / `just l2`: [This repository's own names](#this-repositorys-own-names)
- L3: [HPC and software](#hpc-and-software)
- L4: [HPC and software](#hpc-and-software)
- LabECO: [Models, projects and institutions](#models-projects-and-institutions)
- MetOcean Solutions / MOS: [Models, projects and institutions](#models-projects-and-institutions)
- ondaseventos: [Models, projects and institutions](#models-projects-and-institutions)
- WW3DG / the WW3 manual: [Citation and licensing](#citation-and-licensing)
- LANL: [Models, projects and institutions](#models-projects-and-institutions)
- LayoutLeft: [HPC and software](#hpc-and-software)
- LayoutLeft / LayoutRight: [HPC and software](#hpc-and-software)
- LayoutRight: [HPC and software](#hpc-and-software)
- level.ww3: [WW3 programs and files](#ww3-programs-and-files)
- LGPL-3.0-or-later: [Citation and licensing](#citation-and-licensing)
- llm: [HPC and software](#hpc-and-software)
- LLM: [HPC and software](#hpc-and-software)
- LLM / coding agent / Jules / Copilot: [HPC and software](#hpc-and-software)
- LN0: [WW3 switches](#ww3-switches)
- LN0 / LN1 / SEED: [WW3 switches](#ww3-switches)
- LN1: [WW3 switches](#ww3-switches)
- log.ww3: [WW3 programs and files](#ww3-programs-and-files)
- LOSUFBA: [Models, projects and institutions](#models-projects-and-institutions)
- LRB4: [WW3 switches](#ww3-switches)
- LTA: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Managed Memory: [HPC and software](#hpc-and-software)
- map_device_id_by: [HPC and software](#hpc-and-software)
- mapsta.ww3: [WW3 programs and files](#ww3-programs-and-files)
- marola: [Models, projects and institutions](#models-projects-and-institutions)
- mask.ww3: [WW3 programs and files](#ww3-programs-and-files)
- mask.ww3 / mapsta.ww3: [WW3 programs and files](#ww3-programs-and-files)
- matrix.base: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- matrix.comp: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MCTI: [Models, projects and institutions](#models-projects-and-institutions)
- MDRangePolicy: [HPC and software](#hpc-and-software)
- MEMCHECK: [WW3 switches](#ww3-switches)
- memory space: [HPC and software](#hpc-and-software)
- Mermaid: [HPC and software](#hpc-and-software)
- METIS: [WW3 switches](#ww3-switches)
- METIS / SCOTCH: [WW3 switches](#ww3-switches)
- MGG: [WW3 switches](#ww3-switches)
- MGP: [WW3 switches](#ww3-switches)
- MGP / MGW (MGWIND) / MGG: [WW3 switches](#ww3-switches)
- MGW (MGWIND): [WW3 switches](#ww3-switches)
- mirror: [HPC and software](#hpc-and-software)
- mirror / `deep_copy` / `create_mirror_view`: [HPC and software](#hpc-and-software)
- MIZ: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- MLIM: [WW3 switches](#ww3-switches)
- mod_def.ww3: [WW3 programs and files](#ww3-programs-and-files)
- MPI: [WW3 switches](#ww3-switches)
- MPI: [HPC and software](#hpc-and-software)
- MPI_ABORT: [HPC and software](#hpc-and-software)
- MPI_COMM_SPLIT_TYPE: [HPC and software](#hpc-and-software)
- MPIBDI: [WW3 switches](#ww3-switches)
- MPIT: [WW3 switches](#ww3-switches)
- MPRF: [WW3 switches](#ww3-switches)
- MPRF / MEMCHECK / SETUP / BIN2NC / ASCII: [WW3 switches](#ww3-switches)
- mww3_test_01…09: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- N: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- namelists.nml: [WW3 programs and files](#ww3-programs-and-files)
- nc-config: [HPC and software](#hpc-and-software)
- nc-config / nf-config: [HPC and software](#hpc-and-software)
- NC4: [WW3 switches](#ww3-switches)
- ncap2: [HPC and software](#hpc-and-software)
- nccmp: [HPC and software](#hpc-and-software)
- `nccmp-tol`: [This repository's own names](#this-repositorys-own-names)
- `nccmp-tol` / `nccmp_tol_lib` / `tolerances.txt`: [This repository's own names](#this-repositorys-own-names)
- `nccmp_tol_lib`: [This repository's own names](#this-repositorys-own-names)
- ncdiff: [HPC and software](#hpc-and-software)
- ncdump: [HPC and software](#hpc-and-software)
- NCEP: [Models, projects and institutions](#models-projects-and-institutions)
- NCEP2: [WW3 switches](#ww3-switches)
- ncks: [HPC and software](#hpc-and-software)
- NCO: [WW3 switches](#ww3-switches)
- NCO: [HPC and software](#hpc-and-software)
- NCO / ncks / ncap2 / ncdiff: [HPC and software](#hpc-and-software)
- NCO (NCEP): [Models, projects and institutions](#models-projects-and-institutions)
- nest.ww3: [WW3 programs and files](#ww3-programs-and-files)
- NetCDF: [HPC and software](#hpc-and-software)
- NetCDF / netCDF-4 / HDF5: [HPC and software](#hpc-and-software)
- netCDF-4: [HPC and software](#hpc-and-software)
- nf-config: [HPC and software](#hpc-and-software)
- NFGRIDS: [WW3 programs and files](#ww3-programs-and-files)
- NFGRIDS / WINDLINE / ICELINE / CURRLINE / UNIPOINTS / WW3GRIDLINE: [WW3 programs and files](#ww3-programs-and-files)
- Ninja: [HPC and software](#hpc-and-software)
- Nix: [HPC and software](#hpc-and-software)
- Nix / flake / devShell / `nix develop`: [HPC and software](#hpc-and-software)
- `nix develop`: [HPC and software](#hpc-and-software)
- NK: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- NK, NTH, NSPEC: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- NL0: [WW3 switches](#ww3-switches)
- NL0–NL5: [WW3 switches](#ww3-switches)
- NL1: [WW3 switches](#ww3-switches)
- NL2: [WW3 switches](#ww3-switches)
- NL3: [WW3 switches](#ww3-switches)
- NL4: [WW3 switches](#ww3-switches)
- NL5: [WW3 switches](#ww3-switches)
- NLS: [WW3 switches](#ww3-switches)
- .nml: [WW3 programs and files](#ww3-programs-and-files)
- .nml / .inp: [WW3 programs and files](#ww3-programs-and-files)
- NNT: [WW3 switches](#ww3-switches)
- NOAA: [Models, projects and institutions](#models-projects-and-institutions)
- NOGRB: [WW3 switches](#ww3-switches)
- NOMADS: [HPC and software](#hpc-and-software)
- NONE: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- NIM: [HPC and software](#hpc-and-software)
- Nsight AI: [HPC and software](#hpc-and-software)
- NOOA: [HPC and software](#hpc-and-software)
- NOPA: [WW3 switches](#ww3-switches)
- NOSWLL): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- npl_b4b: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NSPEC: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- NTH: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- nth_b4b: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NUOPC: [Models, projects and institutions](#models-projects-and-institutions)
- NUOPC / ESMF: [Models, projects and institutions](#models-projects-and-institutions)
- nvcc: [HPC and software](#hpc-and-software)
- nvcc / nvcc_wrapper: [HPC and software](#hpc-and-software)
- nvcc_wrapper: [HPC and software](#hpc-and-software)
- nvfortran: [HPC and software](#hpc-and-software)
- NVLink: [HPC and software](#hpc-and-software)
- NVLink-C2C: [HPC and software](#hpc-and-software)
- NVMe: [HPC and software](#hpc-and-software)
- NWS: [Models, projects and institutions](#models-projects-and-institutions)
- O0: [WW3 switches](#ww3-switches)
- O0–O16: [WW3 switches](#ww3-switches)
- O1: [WW3 switches](#ww3-switches)
- O10: [WW3 switches](#ww3-switches)
- O11: [WW3 switches](#ww3-switches)
- O12: [WW3 switches](#ww3-switches)
- O13: [WW3 switches](#ww3-switches)
- O14: [WW3 switches](#ww3-switches)
- O15: [WW3 switches](#ww3-switches)
- O16: [WW3 switches](#ww3-switches)
- O2: [WW3 switches](#ww3-switches)
- O3: [WW3 switches](#ww3-switches)
- O4: [WW3 switches](#ww3-switches)
- O5: [WW3 switches](#ww3-switches)
- O6: [WW3 switches](#ww3-switches)
- O7: [WW3 switches](#ww3-switches)
- O8: [WW3 switches](#ww3-switches)
- O9: [WW3 switches](#ww3-switches)
- OASACM: [WW3 switches](#ww3-switches)
- OASICM: [WW3 switches](#ww3-switches)
- OASIS: [Models, projects and institutions](#models-projects-and-institutions)
- OASIS: [WW3 switches](#ww3-switches)
- OASIS / OASACM / OASOCM / OASICM: [WW3 switches](#ww3-switches)
- OASOCM: [WW3 switches](#ww3-switches)
- OceanMesh2D: [HPC and software](#hpc-and-software)
- Ollama: [HPC and software](#hpc-and-software)
- Ollama / llm / `TRANSLATE_*`: [HPC and software](#hpc-and-software)
- Omega: [Models, projects and institutions](#models-projects-and-institutions)
- OMP0: [WW3 switches](#ww3-switches)
- `OMP_MAX_ACTIVE_LEVELS`: [HPC and software](#hpc-and-software)
- OMPG: [WW3 switches](#ww3-switches)
- OMPH: [WW3 switches](#ww3-switches)
- ON 525: [Models, projects and institutions](#models-projects-and-institutions)
- ON 525 / ON 528: [Models, projects and institutions](#models-projects-and-institutions)
- ON 528: [Models, projects and institutions](#models-projects-and-institutions)
- OpenACC: [HPC and software](#hpc-and-software)
- OpenMP: [HPC and software](#hpc-and-software)
- `openmp-release`: [This repository's own names](#this-repositorys-own-names)
- ORCID: [Citation and licensing](#citation-and-licensing)
- ORNL: [Models, projects and institutions](#models-projects-and-institutions)
- out_grd.ww3: [WW3 programs and files](#ww3-programs-and-files)
- out_grd.ww3 / out_pnt.ww3: [WW3 programs and files](#ww3-programs-and-files)
- out_pnt.ww3: [WW3 programs and files](#ww3-programs-and-files)
- P-cores: [HPC and software](#hpc-and-software)
- P-cores / E-cores: [HPC and software](#hpc-and-software)
- pandoc: [HPC and software](#hpc-and-software)
- pandoc / xelatex / ABNT / IEEE: [HPC and software](#hpc-and-software)
- parallel_for: [HPC and software](#hpc-and-software)
- parallel_for / parallel_reduce / parallel_scan: [HPC and software](#hpc-and-software)
- parallel_reduce: [HPC and software](#hpc-and-software)
- parallel_scan: [HPC and software](#hpc-and-software)
- param.scratch: [WW3 programs and files](#ww3-programs-and-files)
- parity gates: [This repository's own names](#this-repositorys-own-names)
- partition (PHS: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- partition (PHS, PTP, PDIR, NOSWLL): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `PATCH.md`: [This repository's own names](#this-repositorys-own-names)
- PCIe: [HPC and software](#hpc-and-software)
- PCIe / NVLink: [HPC and software](#hpc-and-software)
- PDIR: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- PDLIB: [WW3 switches](#ww3-switches)
- per-field comparator: [This repository's own names](#this-repositorys-own-names)
- perf: [HPC and software](#hpc-and-software)
- `perf_event_paranoid`: [HPC and software](#hpc-and-software)
- `perf_table.sh`: [This repository's own names](#this-repositorys-own-names)
- `-pg`: [HPC and software](#hpc-and-software)
- `-pg` / gprof: [HPC and software](#hpc-and-software)
- performance portability: [HPC and software](#hpc-and-software)
- performance portability / backend: [HPC and software](#hpc-and-software)
- phase 1: [This repository's own names](#this-repositorys-own-names)
- phase 1 / phase 2 (port phases): [This repository's own names](#this-repositorys-own-names)
- phase 2 (port phases): [This repository's own names](#this-repositorys-own-names)
- phase-averaged: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- PHS/PTP/PDIR: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- PI: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- PI, TPI, TPIINV: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `picasso/` submodule: [This repository's own names](#this-repositorys-own-names)
- `picasso/` submodule / `just submodule-*`: [This repository's own names](#this-repositorys-own-names)
- PM: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `PORT_STATUS.md`: [This repository's own names](#this-repositorys-own-names)
- `pow11()`: [HPC and software](#hpc-and-software)
- `powi()`: [HPC and software](#hpc-and-software)
- `powi()` / `pow11()`: [HPC and software](#hpc-and-software)
- PNS / SCN / TIN: [HPC and software](#hpc-and-software)
- PNS: [HPC and software](#hpc-and-software)
- PR0: [WW3 switches](#ww3-switches)
- PR0 / PR1 / PR2 / PR3: [WW3 switches](#ww3-switches)
- PR1: [WW3 switches](#ww3-switches)
- PR2: [WW3 switches](#ww3-switches)
- PR3: [WW3 switches](#ww3-switches)
- pratico: [HPC and software](#hpc-and-software)
- Projects (Claude Code): [HPC and software](#hpc-and-software)
- pt-BR: [This repository's own names](#this-repositorys-own-names)
- PT_FLD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PTFCUT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PTMEAN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PTMETH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PTNGHB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PTSORT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PTP: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- publisher: [HPC and software](#hpc-and-software)
- `proof/`: [This repository's own names](#this-repositorys-own-names)
- `pubs/`: [This repository's own names](#this-repositorys-own-names)
- `PURE`: [HPC and software](#hpc-and-software)
- `push_finalize_hook`: [HPC and software](#hpc-and-software)
- pyww3: [HPC and software](#hpc-and-software)
- pyww3 / WW3-tools / wavespectra / ww3tool / bmi-wavewatch3 / rompy: [HPC and software](#hpc-and-software)
- quadruplet: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- RAII: [HPC and software](#hpc-and-software)
- RangePolicy: [HPC and software](#hpc-and-software)
- RangePolicy / MDRangePolicy / TeamPolicy: [HPC and software](#hpc-and-software)
- `real.hpp`: [This repository's own names](#this-repositorys-own-names)
- `real.hpp` / `ww::Real`: [This repository's own names](#this-repositorys-own-names)
- RECT: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- RECT / CURV / UNST: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- REF0: [WW3 switches](#ww3-switches)
- REF0 / REF1: [WW3 switches](#ww3-switches)
- REF1: [WW3 switches](#ww3-switches)
- REFRX: [WW3 switches](#ww3-switches)
- regtests/: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `regtests/` / `just ww3-gpu-matrix` (this repository's driver): [This repository's own names](#this-repositorys-own-names)
- regtests/unittests: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `RPAR` / `IPAR`: [This repository's own names](#this-repositorys-own-names)
- ReNOMO: [Models, projects and institutions](#models-projects-and-institutions)
- restart.ww3: [WW3 programs and files](#ww3-programs-and-files)
- rompy: [HPC and software](#hpc-and-software)
- routine (Claude): [This repository's own names](#this-repositorys-own-names)
- `routing` / `scripts/route.py` / `just route`: [This repository's own names](#this-repositorys-own-names)
- rstrt_b4b: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- rstrt_b4b / nth_b4b / npl_b4b: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- RTD: [WW3 switches](#ww3-switches)
- RTX 4090: [HPC and software](#hpc-and-software)
- runtime switch: [This repository's own names](#this-repositorys-own-names)
- RWND: [WW3 switches](#ww3-switches)
- S, D (VS, VD): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Sbot/Sbt: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SCN: [HPC and software](#hpc-and-software)
- ScopeGuard: [HPC and software](#hpc-and-software)
- ScopeGuard / `Kokkos::initialize` / `finalize` / `push_finalize_hook`: [HPC and software](#hpc-and-software)
- `sharingan`: [HPC and software](#hpc-and-software)
- SIMD: [HPC and software](#hpc-and-software)
- SIMD / ICL DAP: [HPC and software](#hpc-and-software)
- Spec Kit / `specify`: [HPC and software](#hpc-and-software)
- spike / SPIKE-NNN: [This repository's own names](#this-repositorys-own-names)
- SCOTCH: [WW3 switches](#ww3-switches)
- scratch: [HPC and software](#hpc-and-software)
- scratch / `team_scratch(0)` / `TeamThreadRange` / `team_barrier`: [HPC and software](#hpc-and-software)
- SCRIP: [WW3 switches](#ww3-switches)
- SCRIP / SCRIPNC / SCRIPMPI: [WW3 switches](#ww3-switches)
- SCRIPMPI: [WW3 switches](#ww3-switches)
- SCRIPNC: [WW3 switches](#ww3-switches)
- `scripts/`: [This repository's own names](#this-repositorys-own-names)
- Sdb: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Sds: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SEC1: [WW3 switches](#ww3-switches)
- SEC1 / TDYN / DSS0 / XW0 / XW1 / TIDE / REFRX: [WW3 switches](#ww3-switches)
- SEED: [WW3 switches](#ww3-switches)
- `serial-debug`: [This repository's own names](#this-repositorys-own-names)
- `serial-debug` / `openmp-release` / `cuda-release`: [This repository's own names](#this-repositorys-own-names)
- SETUP: [WW3 switches](#ww3-switches)
- `SETUP_REF`: [This repository's own names](#this-repositorys-own-names)
- SF: [WW3 programs and files](#ww3-programs-and-files)
- `shim_driver.F90`: [This repository's own names](#this-repositorys-own-names)
- `shim_roundtrip`: [This repository's own names](#this-repositorys-own-names)
- `shim_roundtrip` / `shim_driver.F90`: [This repository's own names](#this-repositorys-own-names)
- SHOM: [Models, projects and institutions](#models-projects-and-institutions)
- SHOWEX: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SHRD: [WW3 switches](#ww3-switches)
- shuffle: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- shuffle / card deck: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Sice: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SYCL: [HPC and software](#hpc-and-software)
- the book / *Without Changing the Answer*: [This repository's own names](#this-repositorys-own-names)
- TIN: [HPC and software](#hpc-and-software)
- tree-sitter: [HPC and software](#hpc-and-software)
- Triton / Triton C / Triton G: [HPC and software](#hpc-and-software)
- WeatherNext 3: [Models, projects and institutions](#models-projects-and-institutions)
- WFIP-0002: [This repository's own names](#this-repositorys-own-names)
- WFIP-0003: [This repository's own names](#this-repositorys-own-names)
- Without Changing the Answer: [This repository's own names](#this-repositorys-own-names)
- WWDATE / WWTIME: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- Zenodo: [Citation and licensing](#citation-and-licensing)
- `_ZGVbN4vv_powf`: [This repository's own names](#this-repositorys-own-names)
- σ (SIG): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Sin: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Sin, Snl, Sds, Sbot/Sbt, Sdb, Sice, Str, Sln: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Sln: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SLP: [This repository's own names](#this-repositorys-own-names)
- sm_89: [HPC and software](#hpc-and-software)
- SMC: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SMC: [WW3 switches](#ww3-switches)
- SMPL: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SMPL / TRPL / NONE: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SMS: [HPC and software](#hpc-and-software)
- Snl: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `snl1-fixtures`: [This repository's own names](#this-repositorys-own-names)
- `snl1_config.hpp`: [This repository's own names](#this-repositorys-own-names)
- `snl1_config.hpp` / `snl1_tables.{hpp,cpp}` / `snl1_dia.{hpp,cpp}`: [This repository's own names](#this-repositorys-own-names)
- `snl1_dia.{hpp,cpp}`: [This repository's own names](#this-repositorys-own-names)
- `snl1_nk25_nth24.bin`: [This repository's own names](#this-repositorys-own-names)
- `SNL1_REF`: [This repository's own names](#this-repositorys-own-names)
- `snl1_ref.F90`: [This repository's own names](#this-repositorys-own-names)
- `snl1_ref.F90` / `SNL1_REF` / `W3SNL1_REF` / `INSNL1_REF` / `SETUP_REF`: [This repository's own names](#this-repositorys-own-names)
- `SNL1_SEA_STATE`: [This repository's own names](#this-repositorys-own-names)
- `snl1_sea_state.F90`: [This repository's own names](#this-repositorys-own-names)
- `snl1_sea_state.F90` / `SNL1_SEA_STATE`: [This repository's own names](#this-repositorys-own-names)
- `snl1_shim.cpp`: [This repository's own names](#this-repositorys-own-names)
- `snl1_tables.{hpp,cpp}`: [This repository's own names](#this-repositorys-own-names)
- SPDX: [HPC and software](#hpc-and-software)
- SPEC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `spectrum_fixtures.hpp`: [This repository's own names](#this-repositorys-own-names)
- `spectrum_fixtures.hpp` / `ww::jonswap`: [This repository's own names](#this-repositorys-own-names)
- SPR: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- SPR, EF, WND, DPT, USS, TUS, SXY, UST, CHA, PHS/PTP/PDIR: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `"srce.snl1.dia"`: [This repository's own names](#this-repositorys-own-names)
- ST0: [WW3 switches](#ww3-switches)
- ST0–ST6: [WW3 switches](#ww3-switches)
- ST1: [WW3 switches](#ww3-switches)
- ST2: [WW3 switches](#ww3-switches)
- ST3: [WW3 switches](#ww3-switches)
- ST4: [WW3 switches](#ww3-switches)
- ST5: [WW3 switches](#ww3-switches)
- ST6: [WW3 switches](#ww3-switches)
- STAB0: [WW3 switches](#ww3-switches)
- STAB0 / STAB2 / STAB3: [WW3 switches](#ww3-switches)
- STAB2: [WW3 switches](#ww3-switches)
- STAB3: [WW3 switches](#ww3-switches)
- `ste`: [HPC and software](#hpc-and-software)
- steps 1–4: [This repository's own names](#this-repositorys-own-names)
- Str: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- STRACE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SWAN: [Models, projects and institutions](#models-projects-and-institutions)
- SWASH: [Models, projects and institutions](#models-projects-and-institutions)
- switch_default: [WW3 switches](#ww3-switches)
- switch_default, switch_Ifremer2, switch_NCEP_st4: [WW3 switches](#ww3-switches)
- switch_Ifremer2: [WW3 switches](#ww3-switches)
- `switch_lab_mpi`: [This repository's own names](#this-repositorys-own-names)
- `switch_lab_shrd`: [This repository's own names](#this-repositorys-own-names)
- `switch_lab_shrd` / `switch_lab_mpi` / `switch_lab_st6`: [This repository's own names](#this-repositorys-own-names)
- `switch_lab_st6`: [This repository's own names](#this-repositorys-own-names)
- switch_MPI: [WW3 switches](#ww3-switches)
- switch_NCEP_st4: [WW3 switches](#ww3-switches)
- switch_NCEP_st4sbs / switch_NCEP_glwu / switch_NCEP_gwm / switch_NWS_rwps: [WW3 switches](#ww3-switches)
- switch_PR3_UQ: [WW3 switches](#ww3-switches)
- switch_PR3_UQ, switch_MPI: [WW3 switches](#ww3-switches)
- SXY: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `SYSTEM_CLOCK`: [HPC and software](#hpc-and-software)
- `SYSTEM_CLOCK` / `CPU_TIME`: [HPC and software](#hpc-and-software)
- T, T0, T1, S: [WW3 switches](#ww3-switches)
- T0: [WW3 switches](#ww3-switches)
- T01: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- T02: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- T0M1: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- T1: [WW3 switches](#ww3-switches)
- TDYN: [WW3 switches](#ww3-switches)
- `team_barrier`: [HPC and software](#hpc-and-software)
- `team_scratch(0)`: [HPC and software](#hpc-and-software)
- TeamPolicy: [HPC and software](#hpc-and-software)
- `TeamThreadRange`: [HPC and software](#hpc-and-software)
- test.comp: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- θ (TH): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- the ladder (*escada*): [This repository's own names](#this-repositorys-own-names)
- TIDE: [WW3 switches](#ww3-switches)
- Tm: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- Tm, T01, T02, T0M1: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `tolerances.txt`: [This repository's own names](#this-repositorys-own-names)
- Tp: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- TPI: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- TPIINV: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- TR0: [WW3 switches](#ww3-switches)
- TR0 / TR1: [WW3 switches](#ww3-switches)
- TR1: [WW3 switches](#ww3-switches)
- "translate: [This repository's own names](#this-repositorys-own-names)
- "translate, do not improve": [This repository's own names](#this-repositorys-own-names)
- `TRANSLATE_*`: [HPC and software](#hpc-and-software)
- TRKNC: [WW3 switches](#ww3-switches)
- TRPL: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- TSA: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- TSA / FBI (NL4): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- TUS: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- UBSan: [HPC and software](#hpc-and-software)
- UFBA: [Models, projects and institutions](#models-projects-and-institutions)
- UFRJ: [Models, projects and institutions](#models-projects-and-institutions)
- UFS: [Models, projects and institutions](#models-projects-and-institutions)
- UFSC: [Models, projects and institutions](#models-projects-and-institutions)
- UGOBCFILE: [WW3 programs and files](#ww3-programs-and-files)
- ULP: [HPC and software](#hpc-and-software)
- Unified: [HPC and software](#hpc-and-software)
- Unified / Managed Memory: [HPC and software](#hpc-and-software)
- UNIPOINTS: [WW3 programs and files](#ww3-programs-and-files)
- UNO: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- UNO: [WW3 switches](#ww3-switches)
- UNST: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- UOST: [WW3 switches](#ww3-switches)
- UQ: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- UQ: [WW3 switches](#ww3-switches)
- UQ / UNO: [WW3 switches](#ww3-switches)
- USS: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- UST: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- `(v)`: [This repository's own names](#this-repositorys-own-names)
- `(v)` / `⚠`: [This repository's own names](#this-repositorys-own-names)
- Vale / `vale-ai-tells`: [HPC and software](#hpc-and-software)
- VA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VA, VS/VD, SPEC, VSNL/VDNL, CG1, WNMEAN, DEPTH, ISEA/JSEA, IMOD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- validação em escada: [This repository's own names](#this-repositorys-own-names)
- validação em escada / validation ladder (FESOM2 recipe): [This repository's own names](#this-repositorys-own-names)
- validation ladder (FESOM2 recipe): [This repository's own names](#this-repositorys-own-names)
- VD): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- View: [HPC and software](#hpc-and-software)
- VS/VD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- VSNL/VDNL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3ADATMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3CSPCMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DIMA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DIMS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DISPMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DISPMD / DISTAB / WAVNU1 / WAVNU2 / WAVNU3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DMNL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3DZXY: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLDSMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX2MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLX2MD / W3FLX2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GATH: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GATH / W3SCAT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GDATMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GSRUMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IDATMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3INIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3INITMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3INITMD / W3INIT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOBC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOBCMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOGO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOGOMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOGOMD / W3OUTG / W3IOGO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOGR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOGRMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOGRMD / W3IOGR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOPO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOPOMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOPOMD / W3IOPO, W3IORSMD / W3IORS, W3IOBCMD / W3IOBC, W3IOTRMD / W3IOTR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IORS: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IORSMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOTR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3IOTRMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3KOKKOS_SETUP: [This repository's own names](#this-repositorys-own-names)
- W3KOKKOSMD: [This repository's own names](#this-repositorys-own-names)
- W3KOKKOSMD / W3KOKKOS_SETUP / KOKKOS_SNL1: [This repository's own names](#this-repositorys-own-names)
- W3KOKKOS_REGISTER: [This repository's own names](#this-repositorys-own-names)
- W3KOKKOS_UNITSMD: [This repository's own names](#this-repositorys-own-names)
- W3KOKKOS_UNITSMD / W3KOKKOS_REGISTER / `parts.d`: [This repository's own names](#this-repositorys-own-names)
- `w3kokkosmd.F90`: [This repository's own names](#this-repositorys-own-names)
- W3KTP2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3KTP3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3MPII: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3MPIO: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3NAUX: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3NAUX / W3DIMA / W3SETA / W3DMNL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3NMOD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3NMOD / W3DIMS / W3SETG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3ODATMD (W3NOUT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3ODATMD (W3NOUT / W3SETO): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3OUTG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PARALL: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PARALL / W3TRIAMD / W3GSRUMD / W3CSPCMD / W3FLDSMD / W3TIMEMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PART: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PARTMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PARTMD / W3PART: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PRO2MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PRO3MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PROFSMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3PROFSMD / w3profsmd_pdlib.F90: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- w3profsmd_pdlib.F90: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3QCK1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3QCK2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3QCK3 (W3UQCK*): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3REF1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SBT1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SCAT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SDB1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SDS4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SDS6: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SERVMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SERVMD / EXTCDE / STRACE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SETA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SETG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SETO): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SETW): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIC1…5: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIN4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SLN1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SLN1, W3SBT1, W3SDB1, W3STR1, W3SIC1…5, W3REF1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNL1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `W3SNL1_REF`: [This repository's own names](#this-repositorys-own-names)
- W3SNL1MD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNL1MD / w3snl1md.F90: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- w3snl1md.F90: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNL2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNL2 / W3SNL3 / W3SNL4 / W3SNL5: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNL3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNL4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNL5: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SNLGQM: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC4MD: W3SPR4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRC4MD: W3SPR4 / W3SIN4 / W3SDS4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRCE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRCEMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SRCEMD / W3SRCE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3STR1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3TIMEMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3TRIAMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UCUR: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UICE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UINI: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3ULEV: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UPDTMD (W3UPDT*): W3UWND: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UPDTMD (W3UPDT*): W3UWND / W3UCUR / W3ULEV / W3UICE / W3UINI / W3UTRN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UQCKMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UQCKMD / W3QCK1 / W3QCK2 / W3QCK3 (W3UQCK*): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UTRN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3WAVE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3WAVEMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3WAVEMD / W3WAVE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3WDATMD (W3NDAT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3WDATMD (W3NDAT / W3SETW): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XYP2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3XYP3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- wall-clock: [HPC and software](#hpc-and-software)
- WAM: [Models, projects and institutions](#models-projects-and-institutions)
- WAM4+: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- WAM6-GPU: [Models, projects and institutions](#models-projects-and-institutions)
- wavespectra: [HPC and software](#hpc-and-software)
- WAVNU1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WAVNU2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WAVNU3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WCOR: [WW3 switches](#ww3-switches)
- wind.ww3: [WW3 programs and files](#ww3-programs-and-files)
- wind.ww3, current.ww3, ice.ww3, level.ww3: [WW3 programs and files](#ww3-programs-and-files)
- WINDLINE: [WW3 programs and files](#ww3-programs-and-files)
- wm*md.F90 (WMESMFMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- wm*md.F90 (WMESMFMD, WMSCRPMD, …): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WMSCRPMD: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WMIOBS / WMIOHS / WMIOES / W3MPIP: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WMWAVE / WMIOHG / WMIOEG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WW3GPU_LAB_SWITCH: [This repository's own names](#this-repositorys-own-names)
- WW_KOKKOS_STRICT / WW_BUILD_TESTS (proposed): [This repository's own names](#this-repositorys-own-names)
- WND: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- WNMEAN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WNT0: [WW3 switches](#ww3-switches)
- WNT0 / WNT1 / WNT2: [WW3 switches](#ww3-switches)
- WNT1: [WW3 switches](#ww3-switches)
- WNT2: [WW3 switches](#ww3-switches)
- WNX0: [WW3 switches](#ww3-switches)
- WNX0 / WNX1 / WNX2: [WW3 switches](#ww3-switches)
- WNX1: [WW3 switches](#ww3-switches)
- WNX2: [WW3 switches](#ww3-switches)
- `work_a`: [This repository's own names](#this-repositorys-own-names)
- `work_b`: [This repository's own names](#this-repositorys-own-names)
- `work_lab`: [This repository's own names](#this-repositorys-own-names)
- `work_lab` / `work_a` / `work_b` / `work_pg` / `work_perf`: [This repository's own names](#this-repositorys-own-names)
- `work_perf`: [This repository's own names](#this-repositorys-own-names)
- `work_pg`: [This repository's own names](#this-repositorys-own-names)
- WRST: [WW3 switches](#ww3-switches)
- WRT: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- WRT / XNL (NL2): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- WFIP: [This repository's own names](#this-repositorys-own-names)
- WSMULT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WW3: [Models, projects and institutions](#models-projects-and-institutions)
- ww3-gpu (ex ww-lab): [This repository's own names](#this-repositorys-own-names)
- WW3-tools: [HPC and software](#hpc-and-software)
- `WW3/` submodule: [This repository's own names](#this-repositorys-own-names)
- `WW3/` submodule / `just src-*`: [This repository's own names](#this-repositorys-own-names)
- ww3_bounc: [WW3 programs and files](#ww3-programs-and-files)
- ww3_bounc / ww3_bound: [WW3 programs and files](#ww3-programs-and-files)
- ww3_bound: [WW3 programs and files](#ww3-programs-and-files)
- WW3_DATA: [WW3 programs and files](#ww3-programs-and-files)
- WW3_DATA / ww3_from_ftp.sh: [WW3 programs and files](#ww3-programs-and-files)
- ww3_from_ftp.sh: [WW3 programs and files](#ww3-programs-and-files)
- ww3_gint: [WW3 programs and files](#ww3-programs-and-files)
- ww3_grib: [WW3 programs and files](#ww3-programs-and-files)
- ww3_grid: [WW3 programs and files](#ww3-programs-and-files)
- ww3_gspl: [WW3 programs and files](#ww3-programs-and-files)
- ww3_gspl / ww3_grib / ww3_prtide: [WW3 programs and files](#ww3-programs-and-files)
- ww3_multi: [WW3 programs and files](#ww3-programs-and-files)
- ww3_ounf: [WW3 programs and files](#ww3-programs-and-files)
- ww3_ounp: [WW3 programs and files](#ww3-programs-and-files)
- ww3_outf: [WW3 programs and files](#ww3-programs-and-files)
- ww3_outf / ww3_outp: [WW3 programs and files](#ww3-programs-and-files)
- ww3_outp: [WW3 programs and files](#ww3-programs-and-files)
- ww3_prep: [WW3 programs and files](#ww3-programs-and-files)
- ww3_prnc: [WW3 programs and files](#ww3-programs-and-files)
- ww3_prtide: [WW3 programs and files](#ww3-programs-and-files)
- ww3_shel: [WW3 programs and files](#ww3-programs-and-files)
- ww3_strt: [WW3 programs and files](#ww3-programs-and-files)
- ww3_systrk: [WW3 programs and files](#ww3-programs-and-files)
- ww3_tc1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_tp1.1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_tp2.17: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_tp2.2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_tp2.5: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_tp2.7: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_tp2.7 / ww3_tp2.17: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_trck: [WW3 programs and files](#ww3-programs-and-files)
- ww3_trnc: [WW3 programs and files](#ww3-programs-and-files)
- ww3_trnc / ww3_trck: [WW3 programs and files](#ww3-programs-and-files)
- ww3_ts1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_ufs1.1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- ww3_uprstr: [WW3 programs and files](#ww3-programs-and-files)
- WW3GRIDLINE: [WW3 programs and files](#ww3-programs-and-files)
- ww3tool: [HPC and software](#hpc-and-software)
- WW4: [Models, projects and institutions](#models-projects-and-institutions)
- `ww::fixture::load()`: [This repository's own names](#this-repositorys-own-names)
- `ww::jonswap`: [This repository's own names](#this-repositorys-own-names)
- `ww::Real`: [This repository's own names](#this-repositorys-own-names)
- `ww_bench_case`: [This repository's own names](#this-repositorys-own-names)
- `ww_bench_snl1`: [This repository's own names](#this-repositorys-own-names)
- `ww_bench_snl1` / `bench_snl1.cpp`: [This repository's own names](#this-repositorys-own-names)
- `WW_DETERMINISTIC`: [This repository's own names](#this-repositorys-own-names)
- `WW_ENABLE_FORTRAN`: [This repository's own names](#this-repositorys-own-names)
- `WW_ENABLE_FORTRAN` / `WW_WW3_BUILD_DIR`: [This repository's own names](#this-repositorys-own-names)
- `ww_fetch_analyse`: [This repository's own names](#this-repositorys-own-names)
- `WW_FIXTURE_DIR`: [This repository's own names](#this-repositorys-own-names)
- `WW_FIXTURE_DIR` / `WW_TEST_ENVIRONMENT`: [This repository's own names](#this-repositorys-own-names)
- `ww_intro_01`: [This repository's own names](#this-repositorys-own-names)
- `ww_intro_01` … `ww_intro_06`: [This repository's own names](#this-repositorys-own-names)
- `ww_intro_06`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos_c.hpp`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos_c.hpp` / `snl1_shim.cpp` / `w3kokkosmd.F90`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_BUILD_TESTS` / `WW3GPU_KOKKOS_PREFIX`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_CPRT` / `ww_cprt_va` / `ww_cprt_fetch` / `ww_outg_part` / W3KOKKOS_CPRT: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_DEVICE_ID`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_SRCE_LANES`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_SRCE_TEAM_SIZE`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_TIMERS` / `--timers` / `ww::timers::Region`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_ERR_RUNTIME`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos_f`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos_finalize`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos_init`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos_init` / `ww_kokkos_finalize` / `ww_snl1_init` / `ww_snl1` / `ww_snl1_enabled` / `ww_snl1_last_error`: [This repository's own names](#this-repositorys-own-names)
- `ww_kokkos_local_rank`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_OK`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_OK` … `WW_KOKKOS_ERR_RUNTIME`: [This repository's own names](#this-repositorys-own-names)
- `fint`: [This repository's own names](#this-repositorys-own-names)
- libmvec: [This repository's own names](#this-repositorys-own-names)
- ifunc / `GLIBC_TUNABLES`: [HPC and software](#hpc-and-software)
- CORE-MATH: [HPC and software](#hpc-and-software)
- ARM optimized-routines: [HPC and software](#hpc-and-software)
- SVML: [HPC and software](#hpc-and-software)
- correctly rounded (CR): [HPC and software](#hpc-and-software)
- sm_90: [HPC and software](#hpc-and-software)
- stripped library / `.symtab` / debug file (`libc6-dbg`): [HPC and software](#hpc-and-software)
- DFMA / DMUL / DADD / `rcpps`: [HPC and software](#hpc-and-software)
- libquadmath / `__float128`: [HPC and software](#hpc-and-software)
- `ww_st4_init` / `ww_st4_set_real` / `ww_st4_set_int` / `ww_st4_commit` / `ww_sds4` / `ww_sin4` / `ww_spr4` / `ww_st4_enabled` / `ww_st4_last_error`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_SDS4` / `WW_KOKKOS_SIN4` / `WW_KOKKOS_SPR4` / `WW_KOKKOS_ST4_TABLES` / `WW_KOKKOS_ST4_COUNT`: [This repository's own names](#this-repositorys-own-names)
- `WW3-noaa/`, `WW3_BASE`, `scripts/ww3_base.sh`, `just ww3-base`: [This repository's own names](#this-repositorys-own-names)
- `WW_KOKKOS_SNL1`: [This repository's own names](#this-repositorys-own-names)
- `ww_snl1`: [This repository's own names](#this-repositorys-own-names)
- `ww_snl1_enabled`: [This repository's own names](#this-repositorys-own-names)
- `ww_snl1_init`: [This repository's own names](#this-repositorys-own-names)
- `ww_snl1_last_error`: [This repository's own names](#this-repositorys-own-names)
- `WW_TEST_ENVIRONMENT`: [This repository's own names](#this-repositorys-own-names)
- `WW_WW3_BUILD_DIR`: [This repository's own names](#this-repositorys-own-names)
- xelatex: [HPC and software](#hpc-and-software)
- XFR: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- XNL (NL2): [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- XW0: [WW3 switches](#ww3-switches)
- XW1: [WW3 switches](#ww3-switches)
- XX0: [WW3 switches](#ww3-switches)
- ZLIM: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- ZLIM, DMIN: [Wave physics and the spectrum](#wave-physics-and-the-spectrum)
- &DEPTH_NML: [WW3 programs and files](#ww3-programs-and-files)
- &DOMAIN_NML: [WW3 programs and files](#ww3-programs-and-files)
- &DOMAIN_NML, &INPUT_NML, &OUTPUT_TYPE_NML, &OUTPUT_DATE_NML: [WW3 programs and files](#ww3-programs-and-files)
- &GRID_NML: [WW3 programs and files](#ww3-programs-and-files)
- &INPUT_NML: [WW3 programs and files](#ww3-programs-and-files)
- &MASK_NML: [WW3 programs and files](#ww3-programs-and-files)
- &OBST_NML: [WW3 programs and files](#ww3-programs-and-files)
- &OUTPUT_DATE_NML: [WW3 programs and files](#ww3-programs-and-files)
- &OUTPUT_TYPE_NML: [WW3 programs and files](#ww3-programs-and-files)
- &RUN_NML: [WW3 programs and files](#ww3-programs-and-files)
- &SPECTRUM_NML: [WW3 programs and files](#ww3-programs-and-files)
- &SPECTRUM_NML, &RUN_NML, &TIMESTEPS_NML, &GRID_NML, &DEPTH_NML, &MASK_NML, &OBST_NML: [WW3 programs and files](#ww3-programs-and-files)
- &TIMESTEPS_NML: [WW3 programs and files](#ww3-programs-and-files)
- W3CSPC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3GFCL / W3GFCL_R8: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3CKCL / W3DIST: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3CGDM / W3CGDM_R4: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FDWT / GET_FDW3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DXYDP / DXYDQ: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3UBPT: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- BBPI0 / BBPIN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FICE0 / FICEN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- AALPHA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3ACTURN: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- INIT_GET_JSEA_ISPROC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PAREN_EXPR: [HPC and software](#hpc-and-software)
- W3UNO2MD / W3UNO2 / W3UNO2R / W3UNO2S: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- MAPBOU / MAPACT (W3UNO2 arguments): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- FLA / CFLL (W3UNO2 locals and arguments): [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIC2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIC3: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- WN_PRECALC_CHENG / W3IC3WNCG_V1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- PTURB / PVISC: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SIS2 / INSIS2: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- DIAGONALIZE: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- NKIG: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SBS1 / INSBS1: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- BOTSPEC / SCATMATV / SCATMATD / SCATMATA: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3SBT8 / W3SBT9: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- SMUDWD / MUDD / MUDT / MUDV: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- W3FLD1 / TAUNU / DTX / KB: [WW3 modules, routines and regtests](#ww3-modules-routines-and-regtests)
- `_gfortran_matmul_r8`: [HPC and software](#hpc-and-software)

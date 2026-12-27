# WOSS changelog

## v3.0.0

- Added support for 3D Bellhop propagation over an `(x, y, z)` grid with transmitter bearing (`beta`) and receiver bearing (`theta`) axis, running `bellhop3d.exe` 
  (`woss::BellhopModel::BELLHOP_3D` true 3D with horizontal refraction, and `woss::BellhopModel::BELLHOP_N2D` N×2D slices per bearing). 
  The 2D mode (`BELLHOP_2D`) remains the default.
- Added per-location 3D Bellhop geometry to `woss::BellhopCreator` (minimum/maximum bearing, bearing steps, 3D box x/y, y range/steps) and 3D result overloads taking a bearing angle on `woss::Woss` / `woss::ResReader`.
- Added `ArrData3D` and 3D result readers (3D arrivals and shadowgram).
- Properly handled Altimetry and Bathymetry LONG format (depth + Sediment) in non monotonic scenarios
- Fixed multi SSP handling in non monotonic scenarios
- Custom-data databases are now keyed by generator `Coord`, bearing and range (`woss::WossDbManager`), with a `normalizeBearing()` helper and nearest-bearing lookup; 
  `woss::SedimentReqType` adds bottom/top sediment layers. Added support for custom altimetry maps via values. 
- Added Tcl hooks for the 3D Bellhop creator parameters (`woss_phy/tcl_hooks/bellhop-creator-tcl.cpp`).
- Added Tcl bindings for Altimetry (`woss_phy/tcl_hooks/altimetry-definitions-tcl.cpp`) and reworked the Tcl hooks for the custom-data db containers.
- Added new Tcl samples: `samples/test_aloha_no_dbs_cave.tcl` (cave scenario, with the custom SSP files `samples/ssp-cave-inside.txt` and `samples/ssp-cave-outside.txt`) and `samples/test_aloha_with_dbs_3D.tcl` (3D Bellhop scenario).
- Added SSP validity checks: `woss::SSP::isValid()` now requires a non-empty SSP map whose values fall within `SSP_MIN_ALLOWED_VALUE` (1400.0 [m/s]) and `SSP_MAX_ALLOWED_VALUE` (1700.0 [m/s]); `validateSSPMap()` added.
- Fixed handling of negative range coordinates and altimetry in the Bellhop pipeline (`woss::ACToolboxWoss`) and a GEBCO bathymetry database.
- Improved `woss::WossManager`: batch queries over coordinate pairs can be dispatched through an internal `woss::ThreadPool` (lazily created and resized under a mutex); 
  the `ThreadPool` stop flag is now `std::atomic<bool>` for safe shutdown.
- Added Bellhop test harness (`TestBellhopWoss`, `TestBellhopCreator`) and greatly expanded the unit tests (3D modes, transducers, altimetry/sediment, thread pool).
- Build system: CMake fixes, autotools update.
- Added receiver-window averaging configuration to `woss::WossManager`: `setTimeArrAvgFlag`/`setPressureAvgFlag` flags 
  (factory default `false` = point extraction at the queried receiver depth/range; `true` = average over the whole receiver window via the new average APIs).
- Added the average TimeArr API: `woss::Woss::getAvgTimeArr` and `woss::ResReader::readAvgTimeArr`, with `readMapAvgTimeArr` helpers in the ARR readers; the SHD-based average TimeArr is built on top of the box-average Pressure.
- Improved the per-arrival pressure reconstruction from arrival (`.arr`) files: the phase argument is now `2πf·τ_r − φ` (exact inverse of the Bellhop mode-C integration), in both the ASCII and the binary readers (SYNTAX_1/2);
  arrival-derived pressures now agree with shadowgram-derived pressures within ~0.15 dB in 2D and 3D.
- Added a 3D arrival-mode bearing reduction: point `readTimeArr`/`readPressure` now AVERAGE over the bearing slices (coherent sum ÷ Nθ, consistent with the SHD reader)
- The `woss::WossManager`/`woss::WossManagerResDbMT` flag setters (`setDebugFlag`, `setTimeEvolutionActiveFlag`, `setConcurrentThreads`, `setUseThreadPoolFlag`) now return `*this` (chainable).
- Fixed the nearest-cell quantization of the result-reader `getIndex`: off-grid queries now select the true nearest cell (selection boundaries at the interval midpoints).
- Updated the Tcl samples: added the `is_time_arr_avg`/`is_pressure_avg` manager binds to all WossManager-based samples (activated where the receiver grid is non-degenerate)
- Fixed the broadband frequency aggregation in all six `woss::WossManager` single-pair getters (`getWossTimeArr`/`getWossPressure`, base + `WossManagerResDb` + `WossManagerResDbMT`): 
  the simulation/miss path looped while `it == freq_lower_bound(end_frequency)` and never iterated for bands wider than one grid step; 
  it now sums inclusively over `[freq_lower_bound(f0), freq_lower_bound(f1)]` (same shape as the result-DB hit path; when the grid does not reach `f1`, the sum covers every grid frequency from `f0` to the last one)
- Fixed the uninitialized members of the `woss::BellhopWoss` constructors 
  (defaults now: Thorpe attenuation on, ARR syntax `BELLHOP_CREATOR_ARR_FILE_SYNTAX_2`, SHD syntax `BELLHOP_CREATOR_SHD_FILE_SYNTAX_1`, `bellhop_bin_name` = `WOSS_BELLHOP_BIN_NAME` in both constructors)
- Fixed the `woss::Altimetry(double, double)` scalar constructor: parameter order now matches the declaration (range, altimetry), `range_precision` uses `ALTIMETRY_RANGE_PRECISION`, and the map key is wrapped with the same precision as `insertValue`
- Fixed the `woss::SSP` scalar operators (`+=`, `-=`, `*=`, `/=`) corrupting `temperature_map` instead of writing `pressure_map`/`salinity_map`
- Fixed `woss::SSP::truncate` dereferencing `end()` when `max_depth` is deeper than the whole SSP grid (now returns the unchanged clone)
- Fixed the `woss::SSP::g_z` gravity coefficients
- Fixed the inverted division in `woss::operator/( const woss::Sediment&, double )`
- Fixed `woss::BellhopWoss::checkBoundaries` clamping an above-max tx depth
- Added the `checkBoundaries` clamp to the three public `woss::BellhopWoss` 3D theta overloads
- Fixed `woss::Transducer::setOCVPrecision`, `setBeamPrecision`, `setConductancePrecision` and `setTVRPrecision`.
  `woss::Transducer::getValue` and `woss::Transducer::beampattern_replace` (key now uses the normalized angle, like `beampattern_insert`)
- Fixed the `woss::WossDbManager::getCustomBathymetry` miss sentinel: returns `Bathymetry(HUGE_VAL)` instead of `Bathymetry()` (0.0 m sea level)
- Fixed the nearest-bearing resolution of `woss::CustomDataTimeContainer::get( tx, rx, time )`: now uses a two-candidate scan, consistent with the base `woss::CustomDataContainer`
- Fixed the Monte Carlo averaging of `woss::BellhopWoss`: the result getters divided the merged multi-run amplitudes by `total_runs` regardless of the reader family. The ARR readers merge the jittered per-run arrivals as SEPARATE entries 
  (an incoherent merge whose power scales with `total_runs`); the SHD readers merge coherently into one cell, where `/total_runs` (mean field, converging to the true field) is correct. 
  A new mode-dependent private helper `getMcAmplitudeDivisor()` (SHD family: `/total_runs`; ARR family: `/sqrt(total_runs)`) now normalizes all seven result getters. 
  A regression test (`woss-bellhop-test-bin`, `runMonteCarloTests`) covers both the point (`getTimeArr`) and the window-average (`getAvgTimeArr`) paths.
- Added support for the 3D Bellhop altimetry (`.ati`). Covered by the new circularity assertion in `woss-bellhop-test-bin` (`assertAltimetryCircular3D`, 3D protected-function phase).
- Fixed the normalized-SSP depth-grid resolution: `woss::SSP::transform` silently discarded the configured `total_depth_steps` for non-randomizable profiles (sound-speed-only) and always resampled at the source profile's node count, 
  so `normalized_ssp_depth_steps` had no effect on the written Bellhop SSP grids (2D `.env` matrix and 3D `.ssp`). The configured step count is now honored for EVERY profile 
  (the written grid has one equally-spaced depth entry per step); `woss::BellhopWoss::setTransformSSPDepthSteps` clamps values above the new public bound `MAX_TRANSFORM_SSP_DEPTH_STEPS` with a debug warning; 
  unset configs (<= 0) keep the existing disable-transform behavior, unchanged (an already-normalized SSP matrix preserves its original depth nodes; a non-normalized map degrades to a single-profile grid). 
  The test harnesses (`WBT_`/`WBS_` = 61) and the five custom-SSP TCL samples use a realistic 61 (5 m spacing on the [0, 300] worlds), while the two WOA-DB samples disable the transform (-1) to preserve the standard-depth matrices; 
  the global ns-2 Tcl default (`woss_phy/uw-woss-phy-defaults.tcl`) moves from 20 to -1 (disabled), so default runs preserve the original SSP matrix instead of silently resampling speed-only profiles to 20 points; 
  Covered by the extended `woss-unit-test-bin` SSP checks (step count, node-exact copies, interpolation, <= 0 fallback, clamp) and the new `assertSspNormalizedResolution` in both protected phases of `woss-bellhop-test-bin`.
- Added beam-count guards enforcing the new Bellhop field-calculation contract before Bellhop is launched:
  `woss::ACToolboxWoss::isValidThetaSteps()` now requires an odd count >= 3 and
  `normalizeThetaSteps3D()` clamps values below 3 up to 3; the 3D bearing-step defaults moved from 1 to 3
  in both `woss::ACToolboxWoss` constructors and are pre-populated for all locations in `woss::BellhopCreator`;
  `woss::BellhopWoss::checkBeamCounts()` clamps `total_rays == 1` to 2 and rejects the beam/run-type
  combinations forbidden by `woss::BellhopWoss::isForbiddenBeamRunType()` (C/R/S beams with A/a/E runs).
- Added the automatic top boundary-condition rule: whenever a LONG-format altimetry file is written,
  the `.env` OPTIONS1 line carries top BC `'A'` instead of `'V'`, followed by a new top-halfspace record
  (`woss::BellhopWoss::writeTopHalfspaceRecord()`). In 3D the record carries the single top-sediment type
  when the top grid holds exactly one distinct type (`woss::BellhopWoss::selectSingleTopSediment3D()`),
  otherwise the air constants — this makes the underwater-cave scenario (declared sediment ceiling)
  physically real in 3D.
- Extended the automatic top-boundary-condition rule to SHORT-format altimetry: the `.env` top BC is now `'A'`
  (with the top-halfspace record) whenever the top-sediment grid holds exactly one uniform non-air type, in both
  2D and 3D — not only for LONG altimetry — so a SHORT `.ati` over a declared sediment ceiling still carries the
  top geoacoustics. Added `woss::BellhopWoss::selectSingleTopSediment2D()` / `woss::BellhopWoss::singleTopSediment2D()` (the 2D
  counterparts of `woss::BellhopWoss::selectSingleTopSediment3D()`); the 2D record now carries that uniform sediment, not air.
- Added multithreading documentation: new `doc/MULTITHREAD.md` (Bellhop-side OpenMP via `OMP_NUM_THREADS`,
  WOSS-side manager threads, measured speed-ups and oversubscription guidance), referenced from the root
  `README.md`, `doc/README.md` and the doxygen `INPUT`.
- Fixed the water-column SSP corruption caused by a Bellhop defect:
  `woss::BellhopWoss::writeNormalizedSSP()` / `woss::BellhopWoss::writeNormalizedSSP3D()` now write the inline `.env`
  SSP records with all six columns (`z c 0.0 1.0 0.0 0.0`), making the written water column
  identical to the vacuum-top behaviour on every Bellhop release.
- Fixed the SHD shadowgram reader range-unit: `woss::ShdData_v1::getPressureIndex`. The legacy SYNTAX_0 path is untouched.
- Fixed ARR reader grid precision: `woss::ArrData`/`woss::ArrData3D` store `rx_ranges` and `theta`
  as float64; `getIndex(double, double*, int)` overloads added.
- Added regression tests: synthetic SHD v1 index test and an end-to-end fine-grid SHD phase
  (incoherent TL, 60-range grid) in `woss-bellhop-test`.

## v2.1.0

- Added support for `cmake` build system. `autotools` files are kept for retrocompatibility but they will be removed in the future.
- Fixed issue with woss::Time class and DST times
- refactored containers class with c++17 syntax
- fixed g++16 warnings
- Added new unit tests that cover the whole framework

## v2.0.1

- Added support for the user to provide Bellhop's executable name, thus enabling support for `bellhopcxx` , `bellhopcuda` programs. 
- Fixed issue with woss::WossTest framework
- Added new unit tests that cover the whole framework
- Fixed minor issues with foundation classes

## v2.0.0

- Complete refactoring of the WOSS framework
- memory handling with std::unique_ptr and std::shared_ptr
- modern C++ idioms and syntax update
- support of C++17 is mandatory
- multi-thread support default enabled and handled with std::thread
- improved tests and samples
- added support for commandline simulation run

## v1.14.0 

- Added support for Bellhop "LL" bathymetry, i.e with multiple geoacoustic parameters
- refactored woss::WossManager
- improved tests and examples

## v1.13.0

- Added support for SSP NetCDF4 databases generated from WOA2023 dataset
- added bellhop autotools test unit
- improved the WossTest framework
- woss::ResReader fixed importing of bellhop's SPL and arrivals from binary mode
- woss::WossDbManager - added support for importing bathymetry, SSP and sediment from a string
- woss::WossManager - added API to erase all WOSS instances

## v1.12.6

- fixed gcc-13 warnings
- TCL examples updated to GEBCO 2023
- removed warning in woss::BellhopWoss
- changed URL of main WOSS website

## v1.12.5 

- Minor fixes to ns-Miracle classes

## v1.12.4 

- Added support for GEBCO 2022
- Fixed TCL samples
- Refactor of function member's static variables in order to guarantee re-entrancy
- Fixed bug with WossDbManager
- Added TCL debug capabilities to Altimetry classes
- Refactored usage of streams' precision throughout the whole framework

## v1.12.3 

- New geographical to cartesian conversion model, based on spherical, GRS80 and WGS84 models

## v1.12.2 

- Fixed issue with SSP::truncate c++11 syntax

## v1.12.1

- Fixed issue with autotools distribution.
- Added SSP truncate option to both woss::SSP and woss::BellhopWoss (thanks to Randall Plate).
- Improved woss::CoordZ::getCoordZFromCartesianCoords() function (thanks to Randall Plate).

## v1.12.0

- Added support for DECK41V2 databases in NetCDF4 format with revised data format.
- Added support for GEBCO 2020 database.
- Added support for autotools tests, installation procedure has been updated.
- Fix for woss::BellhopWoss SSP max depth

## v1.11.0

- Added support for SSP NetCDF4 databases generated from WOA2018 and WOA2001 dataset.
- Fix for woss::BellhopWoss ray angles env file write operation.
- Added support for Bellhop latest shade file reader syntax.

## v1.10.0

- Added support for SSP NetCDF4 databases generated from WOA2013 dataset.
- Fix for Bellhop quad SSP scenario

## v1.9.0

- added support for NetCDF4 and HDF5, which is required in order to open_
  the latest GEBCO 2019 database.
- a new bellhop arr file syntax option has been introduced in order to be aligned
  Acoustic Toolbox >= 31 March 2019.
- BE ADVISED THAT factory value is using the latest syntax
  (i.e. acoustic toolbox >= 31 March 2019)
- Credits to Randall Plate for helping with the implementation.
- WossDb GEBCO has been refactored in order to support 2D netcdf format.
- Bug fixes and improvements in woss::ACToolboxWoss and woss::BellhopWoss

## v1.8.0

- new UTM CSV Database model added
- WossChannel minor fixes

## v1.7.0

- bug fixing in WossManager
- new feature in WossChannelModule

## v1.6.2

- bug fix in box depth and box range for ns2 tcl hooks

## v1.6.1 

- license changed

## v1.6.0 

- bug fix in volumetrical attenuation computations
- new APIs introduced

## v1.5.1 

- gcc-6 warning removal

## v1.5.0 

- memory leak fixed (thanks to Raúl Sáez Cañete)
- new bathymetry write mode introduced (thanks to Randall Plate)
- new attenuation complex tap calculation introduced:
travel time phase is now properly used
- a bellhop arr file syntax option has been introduced, in order to make WOSS work with both
acoustic tool box >= 16 Aug 2016 and previous versions.
BE ADVISED THAT factory value is using the latest syntax (i.e. acoustic toolbox >= 16 Aug 2016)

## v1.4.0

- minor bug fixes

## v1.3.9

- minor bug fixes
- syntax now compliant with C++11 standard

## v1.3.8

- minor bug fixes
- license changed to GPLv2

## v1.3.7

- warnings system revised. 
- tcl warnings removed
- bug fixes (thanks to Raúl Sáez Cañete)

## v1.3.6

- warnings removal and minor bug fixes

## v1.3.5

- minor bug fixes
- UwmStd lib has been moved to NS-Miracle for a better compatibility with DESERT framework.

## v1.3.4

- minor bug fixes

## v1.3.3 

- minor bug fixes

## v1.3.2

- minor bug fixes

## v1.3.1 

- TCL dependencies moved to WossPhy library

## v1.3.0 

- WossChannelModule : channel_eq_time_, channel_symbol_time_ and channel_eq_threshold_db_ introduced, channel_time_resolution_ removed;
- the channel now coherently sums all taps at channel_symbol_resolution_ 
- from channel_eq_snr_threshold_db_ the attenuation threshold is calculated
- the first tap that has txloss <= channel_eq_att_threshold_db is found
- then all taps after the above tap + channel_equalization_time_ are incoherently summed
if channel_equalization_time_ == 0 no eq is done
if channel_equalization_time_ < 0 then all taps are incoherently summed 
- all taps after channel_equalization_time_ are left untouched
- Altimetry concept introduced.
- Altimetry time evolution introduced.
- Woss, WossManager, WossCreator: time evolution concept introduced.
- WossDbManager: custom SSP with time evolution introduced.
- WOSS can now be installed: with/without NS-Miracle, with/without NetCDF, with/without pthread

## v1.2.0

- woss::RandomGenerator : bug fixed.
- woss::WossManagerResDbMT : some bugs fixed in thread allocation.
- woss::ACToolboxWoss : bug fixed.
- woss::ResTimeArrBinDb, woss::ResTimeArrBinDbCreator, woss::ResPressureBinDb, woss::ResPressureBinDbCreator :
       classes for storing computed results in a binary file.
- ChannelEstimator, ChannelEstimatorPlugin : now works with MAC address instead of IP address to permit power control at MAC level.
       this now requires that only the MLL ARP table has to be filled instead of routing tables and ARP tables.
       Space sampling capability added.
- woss::Transducer : transducer definitions added.
- woss::TransducerHandler : transducer handler definitions added.
- woss::BellhopWoss : added beam pattern capabilities.
- woss::BellhopCreator : added custom transducer capabilities.
- woss::Location : default comparison_distance value changed, added support for dinamic vertical beam pattern orientation.
- WossPosition, WossWpPosition : added support for dynamic vertical beam pattern orientation.
- UnderwaterMPhyBpsk : some tcl variables renamed. PLEASE SEE SOURCE CODE AND EXAMPLES FOR MORE INFO
- UwMPhyBpskTransducer, WossMPhyBpsk : added support for woss::Transducer, to properly simulate SPL and energy consumption.
- added transducer descriptions of BTech, ITC, ITT, RESON.
- new tcl sample added. 
- old samples: now channel estimation properly works
- doxygen basic samples page removed, all the comments are inline within the tcl files.

## v1.1.0 

- databases : data from WOA2009 has been released; these files are fully compatible with the 2005 version.
- woss::CustomDataContainer : bugs fixed.
- woss::Location : class for positioning added. 
- WossPosition : WOSS now expect a WossPosition as Miracle Position class, see updated tcl examples for usage.
- WossWpPosition : class has been reworked. 
- woss::WossCreatorContainer: class has been added.
- woss::WossCreator, woss::BellhopCreator : interfaces expanded, they now handles custom values. 
for woss::Location objects. In this way transmitter movement is properly handled. 
- woss::ACToolboxWoss : bugs fixed.
- woss::BellhopWoss : bugs fixed.
- woss::TimeReference, woss::TimeReferenceTcl : classes for providing WOSS a time reference.
- woss::RandomGenerator, woss::RandomGeneratorTcl: classes for providing WOSS a random numbers generators.
- WossRandomGenerator, WossRandomGeneratorTcl : hooks for NS2 random generators.
- woss::DefHandler : now can set and return a time reference and a random generator objects.
- woss::SSP : class has been updated to work with woss::RandomGenerator.

## v1.0.1 

- woss::Coord, woss::CoordZ : latitude, longitude and depth are now double value (instead of woss::PDouble)
- woss::ResPressureTxtDb, woss::ResTimeArrTxtDb : added a space_sampling feature
- woss::WossDbManager : the managing of custom environmental data has been reworked, check doxygen documentation
       and test_aloha_no_dbs.tcl
- WossCbrModule : new class added

## v1.0.0

- initial release version

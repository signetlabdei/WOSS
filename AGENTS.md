# AGENTS.md

This file provides guidance to AI agents when working with code in this repository.

## Project Overview
- WOSS (World Ocean Simulation System) v3.0.0: C++17 acoustic channel framework integrating Bellhop ray-tracing.
- Layout: `woss/` (libWOSS: `woss_def/`, `woss_db/`, controllers, creators, DbCreator programs); `woss_phy/` (libWOSSPhy: ns-2/ns-miracle Tcl glue); `tests/` (4 self-test binaries); `samples/` (Tcl/SSP samples); `doc/` (doxygen).
- Two build systems coexist: CMake (go-forward, CMake >= 3.13, C++17) and autotools (deprecated but still supported/maintained reference). Both must stay functional.

## Build System
### CMake (go-forward)
Generic commands (INSTALL.md):
```bash
cmake -B ./build -DNETCDF4_PATH=<netcdf4_install_path> \
  -DNSALLINONE_PATH=<ns2-allinone_path> -DNSMIRACLE_PATH=<nsmiracle_path>
cmake --build ./build -j$(nproc)
ctest --test-dir ./build --output-on-failure
cmake --install ./build
```
- Options: `NETCDF_PATH` and `NETCDF4_PATH` are mutually exclusive (FATAL_ERROR if both found); `NSALLINONE_PATH` + `NSMIRACLE_PATH` enable `woss_phy`; `WOSS_ENABLE_MULTITHREAD` default ON; `CMAKE_BUILD_TYPE` default RelWithDebInfo (asserts active except Release).
- Flags: C++17, `-Wall -Werror`, `-ffp-contract=off` (GNU/Clang; mandatory for zero-tolerance coordinate comparison).
- Targets: `WOSS`, `WOSSPhy` (when ns-miracle enabled), 4 test binaries.
- Defines: `WOSS_MULTITHREAD`, `WOSS_NETCDF_SUPPORT`, `WOSS_NETCDF4_SUPPORT`, `WOSS_NS_MIRACLE_SUPPORT`.

### Autotools (deprecated, reference)
```bash
./autogen.sh
./configure --with-ns-allinone=<ns2-allinone_path> --with-nsmiracle=<nsmiracle_path> \
  [--with-netcdf=<path> | --with-netcdf4=<path>]
make
make check
make install
```
- Editing `configure.ac` requires regenerating committed `configure` (`./autogen.sh` or `autoconf`).
- Dual-maintenance MUST: register new sources in the relevant `CMakeLists.txt` AND `Makefile.am`.

## Architecture
- `WossController` (composition root, singleton `SWossController`): wires DB creators, `WossCreator`, `WossDbManager`, `WossManager`, `TransducerHandler`; `initialize()` creates DBs and cross-links.
- Manager chain: `WossManager -> WossManagerResDb -> WossManagerResDbMT -> WossManagerSimple<WMResDb>`; DB-first compute-on-miss, pair-level MT (max 32 threads, `WOSS_MULTITHREAD`), no eviction in `WossManagerSimple`, space sampling default 0.0 (non-transitive when > 0).
- Bellhop pipeline: `BellhopCreator` (factory) -> `BellhopWoss : ACToolboxWoss : WossResReader : Woss`; `initialize()` writes `.env/.bty/.ati/.ssp/.sbp`, `run()` executes Bellhop, readers parse `.arr`/`.shd`; modes `BELLHOP_2D` (default), `BELLHOP_3D`, `BELLHOP_N2D`.
- `WossDbManager` (singleton): exclusive gateway; custom-data containers checked first, then DB; custom data keyed by (generator Coord, bearing [rad], range [m][, time]).
- `woss_def/`: `Coord`/`CoordZ`, `Time`/`SimTime`, `Pressure`/`TimeArr` (`PDouble` keys), `SSP`/`Sediment`/`Altimetry`, `Transducer`/`TransducerHandler`, `Singleton`/`DefHandler`/`ThreadPool`.
- `woss_phy/`: ns-miracle Tcl glue (23 `tcl_hooks` bridge classes; embedded defaults from `uw-woss-phy-defaults.tcl` -> generated `woss-phy-embeddedtcl.cc`; never edit the generated `.cc`).

## Coding Conventions (apply to NEW code; never reformat existing code as a side effect)
- Files kebab-case `.h`/`.cpp` same stem; classes PascalCase; methods camelCase; members/locals snake_case with no `m_` prefix; `namespace woss`.
- Header: GPL v2 banner + Doxygen (`@file`, `@author`, `\brief`, units in `[...]`); guard `FILENAME_H` closed `#endif /* FILENAME_H */`; includes std then project; public interface then protected data members grouped first; every class/method/member documented.
- Setters chainable (return `ClassName&`, `return *this;`); getters `const`; every data member initialized in every constructor initializer list in declaration order; `static constexpr inline` constants in `.cpp`; `nullptr` only; no `throw` (sentinel `HUGE_VAL`/`isValid()`/`assert`/`exit(1)`); debug logging `if (debug) std::cout << "Class::method() ..."`; no tabs.
- Build: C++17, clean under `-Wall -Werror`; new sources in both build systems; optional code behind existing macros.
- Tests: no external framework; methods of test classes in `tests/`; `woss_add_test_executable` in `tests/CMakeLists.txt`.

## Testing
- CMake: `ctest --test-dir ./build --output-on-failure` runs `unit_test`, `coord_definitions_test`, `bellhop_test`, `bellhop_script`.
- Autotools legacy: `make check` runs the same 4 programs.
- Binaries: `woss-unit-test-bin`, `woss-coord-definitions-test-bin`, `woss-bellhop-test-bin`, `woss-bellhop-script-bin`.
- Harness: `WossTest` template method (`config -> init -> doRun`; hooks `doConfig`/`doInit`/`doRun`); assertions throw `WossException` via `WOSS_EXCEPTION`/`WOSS_EXCEPTION_INFO`; fail-fast, exit code `126 + err_type`.
- Bellhop tests can run without ocean NetCDF DBs via custom pipe-delimited env strings (`setCustomBathymetry/Sediment/SSP/AltimetryVal`); white-box exposure via `TestBellhopWoss`/`TestBellhopCreator`.
- CLI channel simulation: `woss-bellhop-script-bin` (2D syntax; 3D syntax selected by literal `3D` first arg) - see `tests/README.md`.

## Pitfalls / Invariants
- Runtime binaries: `bellhop.exe` (2D) and `bellhop3d.exe` (3D/N2D) must be on `$PATH`; WOSS forces `bellhop3d.exe` in 3D/N2D regardless of configured bin name.
- 3D writer codes: bathymetry method `R` (or `C`), altimetry type `RL`/`RS`; 2D codes (`D`/`LL`) abort in 3D with `exit(1)`.
- N2D: Bellhop replaces `beta` with `theta`; configured `beta_tx` is ignored (WOSS writes `theta_rx` into the `beta` section).
- 3D altimetry long format `RL` is a no-op for the TOP boundary; top BC comes from `.env` (bottom `.bty` provinces carry geoacoustics).
- `woss_phy` Tcl surface frozen (class names, bind names, command names); edit `uw-woss-phy-defaults.tcl`, rebuild (generated `.cc` regenerated).
- `-ffp-contract=off` mandatory (zero-tolerance coordinate comparison; FMA contraction breaks exact lookups).
- Bellhop Fortran sources: installed Acoustic Toolbox tree (`Bellhop/` and `misc/` subdirectories; binaries `bellhop.exe`/`bellhop3d.exe` in its `bin/` dir on `$PATH`). Bellhop is Fortran.

## Key Files / Docs
- `README.md`, `INSTALL.md`, `CHANGELOG.md`, `tests/README.md`, `doc/` (doxygen).
- `CMakeLists.txt` (root + `woss/`, `woss_phy/`, `tests/`, `samples/`, `doc/`), `Makefile.am`, `configure.ac`, `m4/*.m4`.
- `woss/woss-controller.{h,cpp}`, `woss/woss-manager.{h,cpp}`, `woss/woss-manager-simple.h`, `woss/bellhop-woss.{h,cpp}`, `woss/ac-toolbox-woss.{h,cpp}`, `woss/woss_db/woss-db-manager.{h,cpp}`.
- `tests/CMakeLists.txt`, `tests/woss-test.{h,cpp}`, `tests/test-bellhop-woss.h`, `tests/test-bellhop-creator.{h,cpp}`.
- `samples/` (Tcl + SSP samples).

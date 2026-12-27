# Test framework

WOSS has the ability of running self tests in order to verify its features on the installed system.

The class woss::WossTest is the base class that allow the user to define new tests, while taking care of creating all the required objects and their configuration.

Tests are compiled and run with the CMake build: the four test programs are built as targets (`woss-unit-test-bin`, `woss-coord-definitions-test-bin`, `woss-bellhop-test-bin`, `woss-bellhop-script-bin`; binaries are placed in the build-tree `tests/` directory) and are executed with `ctest --test-dir build --output-on-failure`. The ctest names are `unit_test`, `coord_definitions_test`, `bellhop_test` and `bellhop_script` (`tests/CMakeLists.txt`).

The autotools build is kept only for retrocompatibility and is marked for removal: the tests can also be compiled and run with the legacy syntax `make check`.

## How the test platform works

### Execution lifecycle

Every test program is built on the `woss::WossTest` base class. Its `run()` method drives
a fixed sequence, so a derived test only implements three hooks:

1. `doConfig()` -- configuration phase: set the test parameters through the fluent API (see below).
2. `doInit()` -- initialization hook: called *before* the base class wires the WOSS framework
   (`WossController`, `WossDbManager`, `WossManager`, ...), so custom environmental data can be
   injected into the `woss_db_manager` member here.
3. `doRun()` -- the test body: the actual verification logic.

After `doRun()` returns normally, the base class prints the recorded timing summary (see
*Timing measurements* below).

### Configuration (fluent API)

`WossTest` exposes about 100 chainable `setXxx()` methods (each returns `WossTest&`), grouped
by subsystem: test-harness debug flags, result databases, sediment/SSP/bathymetry NetCDF
databases, Bellhop channel-simulator parameters (rays, angles, box, mode, work dir, ...),
`WossManager` options (threads, thread pool, receiver-window averaging, ...) and
debug flags of the individual WOSS subsystems. Setters only store values; everything is
pushed into the owned framework objects during the initialization phase.

### Assertions and failures

The test suite uses no external test framework: a failed check throws a `WossException`
through the `WOSS_EXCEPTION(err_type)` or `WOSS_EXCEPTION_INFO(err_type, info)` macros,
which capture the file, line and function of the failure. Tests are fail-fast: the first
thrown exception aborts the whole test program, is caught once in `WossTest::run()`,
printed, and the process exits with code `126 + error_type`, so `ctest` reports the
failure and the exit code encodes the error kind (the legacy `make check` behaves the
same way).

### Running without the ocean databases

The Bellhop tests can run without the multi-GB NetCDF databases (GEBCO bathymetry,
DECK 41 sediment, WOA SSP): custom environmental data can be injected as pipe-delimited
strings into the `woss_db_manager` member during `doInit()` (`setCustomBathymetry(...)`,
`setCustomSediment(...)`, `setCustomSSP(...)`, `setCustomAltimetryVal(...)`).
`woss-bellhop-test-bin` uses this mechanism to build a built-in synthetic scenario when
no database path is configured, which is also the mode used in CI and lightweight
installs.

### Writing a new test

Derive from `woss::WossTest`, implement the three hooks, and add a `main()` that
constructs and runs the test:

```cpp
#include "woss-test.h"

#include <memory>

using namespace std;
using namespace woss;

class MyTest : public WossTest {

  public:

  MyTest() : WossTest() {}

  virtual ~MyTest() override = default;

  private:

  virtual void doConfig() override {
    setWossTestDebug( true );
  }

  virtual void doInit() override {
    // optional: inject custom environmental data into woss_db_manager
  }

  virtual void doRun() override {
    // test logic here; on failure throw, e.g.:
    // WOSS_EXCEPTION_INFO( WossErrorType::WOSS_ERROR_INVALID_PARAM, "failure description" );
  }

};

int main( int argc, char* argv [] ) {
  auto my_test = make_unique<MyTest>();

  my_test->run();

  return 0;
}
```

To have the new test built and executed by the suite, register it in `tests/CMakeLists.txt`
following the existing entries, with
`woss_add_test_executable(<target>-bin <ctest_name> <source>.cpp)`. All test binaries share
the common sources `woss-test.cpp` and `test-bellhop-creator.cpp`. (The legacy autotools
registration in `tests/Makefile.am` is kept only for retrocompatibility and is marked for
removal.)

### Timing measurements

Derived tests can measure blocks of code with the `WossTest::TimingScope` RAII helper or
the `WOSS_TEST_TIMING_SCOPE()` macro (the measurement is labeled with the enclosing
function name); `run()` prints the full timing summary at the end of every test run.

## Command line acoustic channel simulation

WOSS can also be run via bash cmdline or scripts. The woss script binary generates 2D and 3D acoustic channel simulations, with a disjoint command line syntax introduced by the `3D` token (see *3D command line syntax* below).

The first thing to do is to build the script with the CMake build: build the
`woss-bellhop-script-bin` target; the binary is in the build-tree `tests/` directory.

The legacy autotools syntax `make check` (kept only for retrocompatibility, marked for
removal) also builds the executable `woss-bellhop-script-bin`, in the `tests/.lib` sub
directory.

The executable binary accepts the following command line syntax:

`woss-bellhop-script-bin <debug_level> <seed> <db_path> <bathy_db_file_path> <ssp_db_file_path> <res_path> <tx_lat> <tx_lon> <tx_depth> <rx_lat> <rx_lon> <rx_depth> <frequency> <custom_bathy> <custom_sedim> <custom_ssp>`

Where:
- `<debug_level>`: mandatory. Enable test debug prints. Allowed values, 0 (disabled) or > 0 (test debug enabled) or > 10 (main woss debug enabled) or > 100 (all woss debug enabled)
- `<seed>`: mandatory. The seed of the random generator used by the simulation. Same seed will get same results.
- `<db_path>`: mandatory. The path to the WOSS Dbs.
- `<bathy_db_file_path>`: mandatory. Sub path of the bathymetry NetCDF db file.
- `<ssp_db_file_path>`: mandatory. Sub path of the SSP NetCDF db file.
- `<res_path>`: mandatory. The path where the channel results will be stored.
- `<tx_lat>`: mandatory. Transmitter latitude, in decimal degrees.
- `<tx_lon>`: mandatory. Transmitter longitude, in decimal degrees.
- `<tx_depth>`: mandatory. Transmitter depth, in meters.
- `<rx_lat>`: mandatory. Receiver latitude, in decimal degrees.
- `<rx_lon>`: mandatory. Receiver longitude, in decimal degrees.
- `<rx_depth>`: mandatory. Receiver depth, in meters.
- `<frequency>`: mandatory. Channel frequency, in Hz.
- `<custom_bathy>`: optional. Custom bathymetry that will be used by the channel simulation.  
  String syntax: `"tot_ranges|range1[m]|depth1[m]|....|rangeN[m]|depthN[m]"`  
  Use `"#"` to skip this input parameter and go to the next ones.  
  If the parameter is not present, the bathymetry from the GEBCO Db will be used instead.
- `<custom_sedim>`: optional. Custom sediment that will be used by the channel simulation.  
  String syntax: `"SedimName|vel_comp[m/s]|vel_shear[m/s]|dens[g/cm3]|atten_comp[db/wavelength]|atten_shear[db/wavelength]|bottom depth[m]"`  
  Use `"#"` to skip this input parameter and go to the next ones.  
  If the parameter is not present, the sediment from DECK 41 Db will be used instead.
- `<custom_ssp>`
  String syntax: `"tot_depths|depth1[m]|speed1[m/s]|...|depthN[m]|speedN[m/s]"`
  Use `"#"` to skip this input parameter.  
  If the parameter is not present, the SSP from WOA Db will be used instead.

### Syntax examples:

- `./woss-bellhop-script-bin 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500`
- `./woss-bellhop-script-bin 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "5|0|100|300|200|400|500|600|550|800|760"`
- `./woss-bellhop-script-bin 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0"`
- `./woss-bellhop-script-bin 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "5|0|100|300|200|400|500|600|550|800|760" "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0" "12|0|1508.42|10|1508.02|20|1507.71|30|1507.53|50|1507.03|75|1507.56|100|1508.08|125|1508.49|150|1508.91|200|1509.75|250|1510.58|300|1511.42"`

### 3D command line syntax:

From WOSS 3.0.0 the tool also runs full 3D Bellhop channel simulations (model `BELLHOP_3D`;
the `bellhop3d.exe` executable is selected automatically). The 3D syntax is disjoint from
the 2D one: it is selected by the literal token `3D` as the first argument. If the first
argument is not `3D`, the 2D syntax above applies unchanged.

The executable accepts the following command line syntax:

`woss-bellhop-script-bin 3D <debug_level> <seed> <db_path> <bathy_db_file_path> <ssp_db_file_path> <res_path> <tx_lat> <tx_lon> <tx_depth> <rx_lat> <rx_lon> <rx_depth> <frequency> <custom_bathy> <custom_sedim> <custom_ssp> <custom_altim> <y_range_3d> <y_steps_3d> <box_x_3d> <box_y_3d> <min_theta_rx> <max_theta_rx> <theta_steps_rx> <min_beta_tx> <max_beta_tx> <beta_steps_tx> <custom_top_sedim>`

Where:
- The `3D` token and the first 13 parameters are the same mandatory parameters of the 2D
  syntax (`<debug_level>` ... `<frequency>`), with the same meaning.
- `<custom_bathy>`, `<custom_sedim>`, `<custom_ssp>`: optional, same string syntaxes and
  same `"#"`-skip convention as the 2D syntax.
- `<custom_altim>`: optional. Custom altimetry (3D mode).
  String syntax: `"tot_ranges|range1[m]|value1[m]|...|rangeN[m]|valueN[m]"`
  (same pair layout as the custom bathymetry line).
  Use `"#"` to skip this input parameter.
  If the parameter is not present and a database path is given, the altimetry data from the
  WOSS databases is used; the `.ati` side file is written only when altimetry data is valid.
- `<custom_top_sedim>`: optional. Custom top sediment (3D mode).
  String syntax: same as `<custom_sedim>`
  (`"SedimName|vel_comp[m/s]|vel_shear[m/s]|dens[g/cm3]|atten_comp[db/wavelength]|atten_shear[db/wavelength]|bottom depth[m]"`).
  Use `"#"` to skip this input parameter; it is optional in every mode. It is injected as
  a TOP-request-type custom sediment and, together with `<custom_altim>`, engages the long
  altimetry type `RL` (see Fixed 3D parameters below).
- `<y_range_3d>`: optional. 3D environmental data-grid y extent [m]. `-1` = automatic.
  Default: `-1`.
- `<y_steps_3d>`: optional. 3D environmental data-grid y number of steps. Default: `15`.
- `<box_x_3d>`: optional. 3D box x extent [m]. `-1` = automatic (1.1 * tx-rx great circle
  distance). Default: `-1`.
- `<box_y_3d>`: optional. 3D box y extent [m]. `-1` = automatic (y_range_3d/2). Default: `-1`.
- `<min_theta_rx>`, `<max_theta_rx>`, `<theta_steps_rx>`: optional. Receiver take-off angle
  fan minimum/maximum [deg] and number of steps. Defaults: `-2`, `2`, `3`.
- `<min_beta_tx>`, `<max_beta_tx>`, `<beta_steps_tx>`: optional. Transmitter bearing fan
  minimum/maximum [deg] and number of steps. Defaults: `-2`, `2`, `3`.
- Every optional parameter can be skipped with `"#"`, keeping its default value; to provide
  a later optional parameter, the preceding ones must be present (use `"#"` as placeholder).
- If all four custom strings are given, the database path is ignored (same rule as 2D).
- In 3D mode without databases (empty `<db_path>`), ALL FOUR custom strings
  (`<custom_bathy>`, `<custom_sedim>`, `<custom_ssp>`, `<custom_altim>`) are required.

Fixed 3D parameters (not configurable from the command line): Bellhop model `BELLHOP_3D`,
bathymetry type `LL` and method `R`, altimetry type `RS` (short format) -- automatically
switching to `RL` (long format) when BOTH `<custom_altim>` and `<custom_top_sedim>` are
provided, 2000 rays, launch angles -75/75 deg, and the same three-run output chain as 2D
(ASCII TimeArr, binary TimeArr, SHD pressure), with the results written under the
`3D_arr_asc/`, `3D_arr_bin/` and `3D_press_shd/` subdirectories of `<res_path>`.
Note: the script supports both RS and RL, but 3D bellhop does not yet support top
sediment -- with RL engaged the long-format data is written but not yet used by bellhop, so
`RS` is the usable default.

### 3D syntax examples:

- `./woss-bellhop-script-bin 3D 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500`
- `./woss-bellhop-script-bin 3D 1 1 "" /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "5|0|100|300|200|400|500|600|550|800|760" "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0" "12|0|1508.42|10|1508.02|20|1507.71|30|1507.53|50|1507.03|75|1507.56|100|1508.08|125|1508.49|150|1508.91|200|1509.75|250|1510.58|300|1511.42" "4|0|10|500|20|1000|30|1500|40"`
- `./woss-bellhop-script-bin 3D 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "#" "#" "4|0|10|500|20|1000|30|1500|40" -1 15 -1 -1 -2 2 3 -2 2 3`
- `./woss-bellhop-script-bin 3D 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "#" "#" "4|0|10|500|20|1000|30|1500|40" -1 15 -1 -1 -2 2 3 -2 2 3 "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0"`

  The last example engages the LONG altimetry type (`RL`): both `<custom_altim>` and
  `<custom_top_sedim>` are provided.

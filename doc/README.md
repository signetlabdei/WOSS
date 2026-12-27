# World Ocean Simulation System (WOSS)

***Author: Federico Guerra - `WOSS@guerra-tlc.com`***

***Version: 3.0.0***

This document provides a short technical description of the *World Ocean Simulation System* (WOSS) library 
and of its optional integration into _Multi InteRfAce Cross Layer Extension_ (NS-Miracle) and _ns-3_.
 
## Library overview
 
The WOSS library aims to model a channel power delay or frequency attenuation profiles 
according to a more accurate representation of propagation phenomena as described by the laws of acoustical physics [3]. 

WOSS is a *multi-threaded* framework that permits the integration of any existing underwater channel simulator that expects environmental data as input 
and provides as output a channel realization represented using the channel profiles just mentioned.
 
Currently WOSS integrates the Bellhop ray-tracing program or any of its equivalent forks [4], while the NS-Miracle integration library retains the previously mentioned formula for the noise power. 

WOSS supports **2D, simplified 3D (N2D) and full 3D** Bellhop propagation over a full `(x, y, z)` grid with a transmitter bearing (`beta`) and a receiver bearing (`theta`) axis. 

The 2D mode remains the default, choose N2D or 3D when the environment is complex and the lateral propagation component is non-negligible due to environment geometry (SSP, reflections etc.).

Bellhop calculations are performed across the whole bandwidth with custom resolution, 
while noise calculations are performed at the geometric average of the highest and the lowest frequencies of the band being used, as pointed in [5]. 

To calculate the solution of the propagation equations between a transmitter and a receiver, Bellhop requires the knowledge of the _Sound Speed Profile (SSP)_ which is the propagation speed of sound considered as a function of water depth. 
Different profiles lead to potentially very different propagation effects, including surface sound channels, deep sound channels, convergence zones, shadow zones, and so on (see [3]). The _Bathymetric Profile (BP)_ and the type of _Bottom Sediments (BS)_ are required to model acoustic power losses due to bottom reflections.
Optional _Altimetric Profile (AP)_ and _Top Sediments (TS)_ are supported and allow the user to properly simulate rough sea, underwater caves etc...

In this respect, WOSS offers a technology independent database API and a number of classes to manipulate SSP, BP, AP, BS and TS data. 
 
For the SSP, it employs a custom implementation of the World Ocean Database [7]-[12], a collection of SSPs calculated with the `TEOS-10` [6] exact formula based on the depth, temperature and salinity data measured during a number of experiments around the world; 
the measurements are divided by location and day or season of the year when the measurement was performed (recall that sound propagation is affected by water temperature, which in turn undergoes seasonal changes, especially in the superficial layer).
 
The bathymetry data have been taken from the General Bathymetric Chart of the Oceans [13], a public database offering samples of the depth of the sea bottom with an angular spacing of 30 seconds of arc. 
 
The type of bottom sediments is provided by a geo-acoustic analysis of the National Geophysical Data Center's Deck41 data-base [14].

The AP can be optionally configured with custom values, or random generated sea waves (Bretschneider model), while the TS data can be configured via dedicated APIs.
Due to a bellhop limitation, the TS data is used by the raytracer only in 2D runs, while in 3D the data is properly written but not used by it.

Finally the user can configure the framework with real transducer models in order to customize the transmitter _Source Beam Pattern (SBP)_. 
 
Thanks to this automation the user only has to specify the location in the world and the time where the simulation should take place. This is done by setting the simulated date and the wanted latitude and longitude of every node involved. The simulator automatically handles the rest. 
 
In more detail, the simulator picks the location (i.e., latitude, longitude and depth) of the transmitter and the receiver and queries the database manager for samples of bottom and top sediments, measured SSPs (for simplicity, the SSP can also be assumed to be constant, on average, throughout the network area) and for bathymetry and altimetry data along the path. 
Full customization of bottom and top sediment, bathymetry, altimetry and SSP data is also possible if more accurate data is available. 
 
The power delay profile obtained with Bellhop can be used to model multiple receptions: in detail the user can choose to coherently combine the complex channel gains with a custom resolution time window and obtain one or more complex channel taps.
 
WOSS supports time evolution for a better representation of the channel variability: usually SSP can vary over the span of hours, while wave altimetry follow a stochastic model.
WOSS allows the customer to properly configure a time evolution period, in order to properly recompute the acoustic channel with a different SSP and a new random altimetry.
 
Furthermore it supports *command line execution* in order to generate channel simulation results that can be further analyzed via scripting automation.
See the Command Line Channel Simulation section below.

WOSS is written in modern C++ and support for C++17 is mandatory. Its build system uses `cmake`. `autotools` files are kept for retrocompatibility and they will be removed in the future.

### Examples

#### Open sea - 2D

Figs. 1.1 and 1.2 show the coherent sum of all channel taps, obtained with WOSS for a 2D example scenario. 

![Bellhop 2D Open sea in July](imgs/bellhop_2D_shd_jul.png "Fig. 1.1")

**Fig. 1.1** represents the attenuation incurred by an acoustic wave at 4 kHz transmitted in July, offshore the Pianosa island, Tyrrhenian Sea, with the transmitter located at 42.59N, 10.125E, 68 m depth and a receiver 7.5 km away positioned on the sea floor.
The figure shows that the signal reaches the bottom right corner surface, bearing sufficient power to allow correct reception. 

---

![Bellhop 2D Open sea in March](imgs/bellhop_2D_shd_mar.png "Fig. 1.2")

In contrast, **Fig. 1.2** shows the same scenario in March: in this case, the average temperature of the water is lower, changing the way the sound is refracted and reflected by the sea bottom.
 Here, any acoustic receiver deployed may be unable to acquire the transmitted signal.

---

#### Underwater Cave to open sea - 2D and 3D

**Fig. 1.3** and **Fig. 1.4** show an advanced scenario, where the transmitter is at the bottom of an undersea cave and the receiver is outside the cave at open sea.
The run was properly configured with Bottom and Top sediments, batimetry and altimetry.
There are two SSPs, one inside the cave, the other related to the open sea.

![Bellhop 2D - underwater cave to open sea](imgs/bellhop_2D_shd.png "Fig. 1.3")

---

**Fig. 1.4** represents the SSPs used by the simulation.

![Bellhop 2D - underwater cave to open sea SSPs](imgs/bellhop_2D_ssp.png "Fig. 1.4")

---

The propagation for the same 20.5 kHz acoustic wave changes in 3D.
As already pointed out, bellhop doesn't yet support top sediment in 3D, so the top half of the cave is made of water in this scenario.

**Fig 1.5** shows the receiver attenuation at surface level, over the whole bearing sweep (-40° to 40°).

![Bellhop 3D - underwater cave to open sea attenuation](imgs/bellhop_3D_shd.png "Fig. 1.5")

---

While **Fig. 1.6**, **Fig. 1.7**, **Fig. 1.8** show the attenuation 3D field with different views.

![Bellhop 3D - underwater cave to open sea iso](imgs/bellhop_3D_shd3d_iso.png "Fig. 1.6")

---

![Bellhop 3D - underwater cave to open sea solid](imgs/bellhop_3D_shd3d_solid.png "Fig. 1.7")

---

![Bellhop 3D - underwater cave to open sea solid views](imgs/bellhop_3D_shd3d_solid_views.png "Fig. 1.8")

---

#### Underwater cave II - 2D and 3D

**Fig. 1.9** show an additional advanced scenario, where the transmitter is at the top of the first chamber of an undersea cave and the receiver is at the bottom of the second chamber.
The run was properly configured with a single Bottom and Top sediment, batimetry and altimetry.
There is only one SSP for the whole simulation.
The frequency used is 4 kHz.

![Bellhop 2D - underwater cave](imgs/uwc_bellhop_2D_shd.png "Fig. 1.9")

---

**Fig. 1.10**, **Fig. 1.11**, **Fig. 1.12**, **Fig. 1.13** show the altimetry and batimetry in 3D, and where the 2D simulation plane is located

![Bellhop 3D - underwater cave altimetry](imgs/uwc_bellhop_3D_ati.png "Fig. 1.10")

---

![Bellhop 3D - underwater cave altimetry 2](imgs/uwc_bellhop_3D_ati_2.png "Fig. 1.11")

---

![Bellhop 3D - underwater cave bathymetry](imgs/uwc_bellhop_3D_bty.png "Fig. 1.12")

---

![Bellhop 3D - underwater cave bathymetry 2](imgs/uwc_bellhop_3D_bty_2.png "Fig. 1.13")

---

**Fig. 1.14**, **Fig. 1.15**, **Fig. 1.16** and **Fig. 1.17** show the attenuation 3D field with different views.

![Bellhop 3D - underwater cave attenuation field](imgs/uwc_bellhop_3D_shd.png "Fig. 1.14")

---

![Bellhop 3D - underwater cave attenuation iso](imgs/uwc_bellhop_3D_shd3d_iso.png "Fig. 1.15")

---

![Bellhop 3D - underwater cave attenuation solid](imgs/uwc_bellhop_3D_shd3d_solid.png "Fig. 1.16")

---

![Bellhop 3D - underwater cave attenuation solid views](imgs/uwc_bellhop_3D_shd3d_solid_views.png "Fig. 1.17")

---

## Technical Overview
 
In this section, a short technical overview of the WOSS library and its _API_ is provided.

### The Foundation Classes
 
WOSS foundation is a complete set of classes for:
- _geographical coordinates_ (`woss::Coord` , `woss::CoordZ`): measured in decimal degrees, this classes offers methods for distance, bearing, and marsden square calculations and other mathematical formulas;
- _date time_ (`woss::Time`): date time arithmetics;
- _simulation time reference_ (`woss::TimeReference`): importing a simulation time reference from the external network simulator;
- _random number generation_ (`woss::RandomGenerator`): importing a custom random generator from an external network simulator or library;
- _sound speed profile_ (`woss::SSP`): sound speed calculations and manipulations with equations taken from the scientific literature;
- _surficial sediment_ (`woss::Sediment`): geoacoustic sediment parameter definitions and manipulations;
- _channel power delay profile_ (`woss::TimeArr`): profile sampling, averaging etc.
- _pressure_ (`woss::Pressure`): arithmetic and conversion operators;
- _transducer_ (`woss::Transducer`): accurate power consumption calculations and beam pattern capabilities of real transducers;
- _altimetry_ (`woss::Altimetry`): a base class that should be used for implementing and simulating different sea surface wave spectra.
- a _definitions handler_ class for "plugging-in" at run-time any class that inherits from the ones described above (`woss::DefHandler`). 
- _test suite_ (`woss::WossTest`): a base class that should be used for writing tests of specific WOSS framework APIs. 

### The Database APIs

The `woss::WossDb` API separates database technology implementation (SQL, NetCDF, textual…) 
from data type implementation, permitting maximum code modularity and re-usability.

Data types are defined with `woss::WossBathymetryDb`, `woss::WossSedimentDb`, `woss::WossSSPDb`.
 
The `woss::WossDbCreator` API provides interface for creation and initialization of WossDb objects, providing the user a ready-made database instance.

Custom defined bathymetry, SSP and sediment databases are accessed through the `woss::WossDbManager` API, to provide a further refinement of data (eg. averaging, arithmetics…).
 
The `woss::WossResPressDb` and `woss::WossResTimeArrDb` classes provide the possibility to store and retrieve channel simulation results in any user defined fashion.
 
### The Channel Simulator APIs

 The `woss::Woss` API has the task of integrating a channel simulator. It gives interface for:
- setting up the environment from databases or from custom data;
- configuring, running and reading results of any channel simulator;
- averaging and giving output results over any number of runs and frequencies;
- optionally reading channel simulator's results (`woss::ResReader`, `woss::WossResReader`).

The `woss::WossCreator` API provides interface for creation and initialization of `woss::Woss` objects, relieving the user from this task.

The `woss::WossManager` API has the logic to control and manipulate and create `woss::Woss` objects. 
 It offers the abilities to:
- carefully create and utilize Woss objects to minimize CPU load;
- plan a strategy for time-varying and/or multi-frequency channel simulations;
- use on-the-fly custom bathymetry, sediment or SSP data for any tx-rx pair;
- configure the extraction semantics of `woss::TimeArr`/`woss::Pressure` queries: point values at the queried receiver depth/range (factory default) or receiver-window-averaged values (`setTimeArrAvgFlag`/`setPressureAvgFlag`).

Finally the `woss::WossController` API has the task of inter-connecting all major APIs involved.

### 3D Bellhop propagation

The classic 2D mode computes the propagation inside the single vertical plane containing the transmitter and the receiver (a range–depth grid). 
The 3D support adds the receiver **bearing** axis θ around the transmitter: WOSS evaluates the channel for a fan of bearings over an `(x, y, z)` grid. 
True 3D mode accounts for horizontal refraction (rays bend out of the vertical plane); N×2D mode traces N independent 2D slices — one per bearing — and is cheaper, but neglects horizontal refraction. 
Typical uses are azimuth-dependent shadow zones, off-axis links and harbor/cave scenarios with lateral structure.

| Mode | Enum (`woss::BellhopModel`) | Executable | Grid | Physics |
|------|-----------------------------|------------|------|---------|
| 2D (default) | `BELLHOP_2D` (0) | `bellhop.exe` | (r, z) | vertical TX→RX plane |
| True 3D | `BELLHOP_3D` (1) | `bellhop3d.exe` | (x, y, z) | 3D ray tracing with horizontal refraction |
| N×2D | `BELLHOP_N2D` (2) | `bellhop3d.exe` | (x, y, z) | N×2D per bearing, no horizontal refraction |

The enum is defined in `woss/bellhop-woss.h`. In 3D/N×2D modes the executable name is **forced** by WOSS to `bellhop3d.exe` and cannot be overridden with `setBellhopBinName()`: the directory containing `bellhop3d.exe` must be on the `$PATH`.

#### Configuration API 

The mode is selected with `setBellhopModel(BellhopModel)`. 
The 3D geometry is configured on `woss::BellhopCreator`; each parameter below has a global setter and a per-`(tx, rx)` `CoordZ`-pair setter:

- receiver bearings: `setMinThetaRx3D`, `setMaxThetaRx3D`, `setThetaStepsRx3D`;
- transmitter bearing take-off: `setMinBetaTx3D`, `setMaxBetaTx3D`, `setBetaStepsTx3D`;
- grid: `setBoxX3D`, `setBoxY3D`, `setYRange3D`, `setYSteps3D`.

**Grid parity rule.** The total range steps are normalized to an EVEN count and the Y steps, theta steps and beta steps to an ODD count (`ACToolboxWoss::normalizeYSteps3D`, `ACToolboxWoss::normalizeThetaSteps3D`, 
with a warning printed when the normalization kicks in), so that the transmitter position (range 0, y 0) lands exactly on a grid point.

#### Results

3D arrivals are stored in `woss::ArrData3D` (`woss/ac-toolbox-arr-asc-reader.h`) and read back through the bearing-θ overloads of the result readers (`woss/res-reader.h`: `TimeArr` by range/depths/θ, `Pressure` by range/depths/θ, average `Pressure` over an rx range-depth box plus θ); shadowgram (`.shd`) reading is supported in 3D as well.

A complete Tcl scenario is shipped at `samples/test_aloha_with_dbs_3D.tcl`; the 3D creator parameters are exposed to Tcl in `woss_phy/tcl_hooks/bellhop-creator-tcl.cpp`.

### WOSS block diagram

![Woss block diagram](imgs/woss_db_diagram.png "WOSS block diagram")

### Current capabilities

The current version provides:
- interface implementation for the Bellhop ray tracing program [4], (woss::BellhopWoss, woss::BellhopCreator);
- interface implementation and custom NetCDF db of monthly averaged SSPs, 
calculated with the `TEOS-10` exact formula [6] based on the temperature, salinity and depth data taken from the World Ocean Atlas database of 2001 [7], 2005 [8], 2009 [9], 2013 [10], 2018 [11] and 2023 [12] (`woss::SspWoa2005Db`, `woss::SspWoa2005DbCreator`);
- interface implementation for the GEBCO NetCDF bathymetry databases (all versions: 1D, 2D, 2008, 2014, 2019, 2020, 2021, 2022, 2023, 2024, 2025, 2026) [13], (`woss::BathyGebcoDb`, `woss::BathyGebcoDbCreator`);
- interface implementation and custom NetCDF data analysis taken from the DECK41 database, for bottom sediments composition [14], (`woss::SedimDeck41Db`, `woss::SedimDeck41DbCreator`, `woss::SedimDeck41CoordDb`, `woss::SedimDeck41MarsdenDb`, `woss::SedimDeck41MarsdenOneDb`);
- A _multi-threaded_ version that allows the parallel execution of multiple channel simulators (`woss::WossManagerResDbMT`);
- a database of real acoustic transducers made from publicly available datasheets;
- an implementation of the Bretschneider sea surface wave spectrum for altimetry simulations;
- support for time evolution, to account for channel variability.
- support for receiver-window averaging of woss::WossManager TimeArr/Pressure queries (point extraction by default).
- support for unit testing integrated with both build systems (CMake via `ctest`, autotools via `make check`).
- support for modern C++17 syntax, idioms and features, like multithread with `std::async` or `woss::ThreadPool`, smart pointers etc
- 3D Bellhop propagation (true 3D and N×2D modes) with per-location bearing parameters, `ArrData3D` 3D arrivals and shadowgram readers;
- bearing-aware custom-data databases keyed by generator `Coord`, bearing and range (`woss::WossDbManager`).

See [Core description](../../woss/woss/README.md) for further info on the framework core classes.

See [Databases description](../woss/woss_db/README.md) for further info on custom database,
[Transducers](../woss/woss_def/README.md) for further info on transducers, 
[Altimetry](../woss/woss_def/README.md) for further info on altimetry models, 
[Time evolution](../woss/woss_def/README.md) for further info on time evolution modeling.

See also [WOSS Definition classes](../woss/woss_def/README.md) for the definitions-class reference: geometry and location, time and random generators, pressure, time arrival, sound speed profile, sediments, definition handler and validity/sentinel values.

### Command Line Channel Simulation

WOSS ships `woss-bellhop-script-bin`, a command line tool that runs a full 2D acoustic channel simulation with a full 3D acoustic channel simulation as well — environment retrieval from the databases (or from custom data), 
Bellhop execution and result storage — without writing any C++ code. This is ideal for scripting, batch automation and regression checks of an installed WOSS system.

The tool is built by both build systems:

- CMake: build the `woss-bellhop-script-bin` target; the binary is placed in the build-tree `tests/` directory and is registered with ctest under the test name `bellhop_script` (see `tests/CMakeLists.txt`).
- autotools: the binary is built and exercised by `make check` (it lands in the `tests/.lib` sub directory).

The executable accepts the following command line syntax:

```
woss-bellhop-script-bin <debug_level> <seed> <db_path> <bathy_db_file_path> <ssp_db_file_path> <res_path> <tx_lat> <tx_lon> <tx_depth> <rx_lat> <rx_lon> <rx_depth> <frequency> [<custom_bathy>] [<custom_sedim>] [<custom_ssp>]
```

Where:
- `<debug_level>`: mandatory. Enable test debug prints. Allowed values: 0 (disabled), > 0 (test debug enabled), > 10 (main woss debug enabled), > 100 (all woss debug enabled).
- `<seed>`: mandatory. Seed of the random generator used by the simulation; the same seed gives the same results.
- `<db_path>`: mandatory. Path to the WOSS databases root directory.
- `<bathy_db_file_path>`: mandatory. Sub path of the bathymetry NetCDF db file, e.g. `/bathymetry/GEBCO_2026_sub_ice.nc`.
- `<ssp_db_file_path>`: mandatory. Sub path of the SSP NetCDF db file, e.g. `/ssp/WOA2023/WOA2023_SSP_June.nc`.
- `<res_path>`: mandatory. Path where the channel results will be stored.
- `<tx_lat>`, `<tx_lon>`, `<tx_depth>`: mandatory. Transmitter latitude [decimal degrees], longitude [decimal degrees], depth [m].
- `<rx_lat>`, `<rx_lon>`, `<rx_depth>`: mandatory. Receiver latitude [decimal degrees], longitude [decimal degrees], depth [m].
- `<frequency>`: mandatory. Channel frequency [Hz].
- `<custom_bathy>`, `<custom_sedim>`, `<custom_ssp>`: optional custom environmental data overriding the databases (see below).

An example of a complete run (world databases):

```
./woss-bellhop-script-bin 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500
```

Custom environmental data are given as `|`-separated strings:
- bathymetry: `"tot_ranges|range1[m]|depth1[m]|...|rangeN[m]|depthN[m]"`
- sediment: `"SedimName|vel_comp[m/s]|vel_shear[m/s]|dens[g/cm3]|atten_comp[db/wavelength]|atten_shear[db/wavelength]|bottom depth[m]"`
- SSP: `"tot_depths|depth1[m]|speed1[m/s]|...|depthN[m]|speedN[m/s]"`

Use `"#"` to skip an optional parameter; if a parameter is absent, the corresponding value is taken from the GEBCO, DECK41 or WOA databases respectively.

The tool also runs full 3D acoustic channel simulations (Bellhop model `BELLHOP_3D`; the `bellhop3d.exe` executable is selected automatically), with a command line syntax disjoint from the 2D one, introduced by the literal `3D` token:

```
woss-bellhop-script-bin 3D <debug_level> <seed> <db_path> <bathy_db_file_path> <ssp_db_file_path> <res_path> <tx_lat> <tx_lon> <tx_depth> <rx_lat> <rx_lon> <rx_depth> <frequency> [<custom_bathy>] [<custom_sedim>] [<custom_ssp>] [<custom_altim>] [<y_range_3d>] [<y_steps_3d>] [<box_x_3d>] [<box_y_3d>] [<min_theta_rx>] [<max_theta_rx>] [<theta_steps_rx>] [<min_beta_tx>] [<max_beta_tx>] [<beta_steps_tx>] [<custom_top_sedim>]
```

The `3D` token plus the first 13 arguments are the same mandatory parameters of the 2D syntax. The optional tail adds, after the three 2D custom strings, the custom altimetry (`"tot_ranges|range1[m]|value1[m]|...|rangeN[m]|valueN[m]"`, same pair layout as the custom bathymetry), the custom top sediment (same syntax as the custom sediment; optional in every mode; injected as a TOP-request-type sediment) and the ten 3D parameters: data-grid y extent and number of steps (defaults `-1` = automatic and `15`), box x/y extent (defaults `-1` = automatic), receiver take-off angle fan (defaults `-2`, `2`, `3`) and transmitter bearing fan (defaults `-2`, `2`, `3`). Every optional parameter can be skipped with `"#"`, keeping its default value. In 3D mode without databases (empty `<db_path>`), all four custom strings are required; with databases, the 3D simulation additionally uses the fixed Bellhop settings `BELLHOP_3D`, bathymetry type `LL`/method `R` and the automatic altimetry type: `RS` (short) by default, switching to `RL` (long) when BOTH the custom altimetry and the custom top sediment are given — the script supports both RS and RL, but 3D bellhop does not yet support top sediment (with RL engaged the long-format data is written but not yet used by bellhop). If the first argument is not `3D`, the 2D syntax is used unchanged.

Example of a 3D run (world databases, custom altimetry, default 3D grid):

```
./woss-bellhop-script-bin 3D 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "#" "#" "4|0|10|500|20|1000|30|1500|40" -1 15 -1 -1 -2 2 3 -2 2 3
```

Example engaging the LONG altimetry type (`RL`) — both the custom altimetry and the custom top sediment are given (3D bellhop does not yet support top sediment: the long-format data is written but not yet used by bellhop):

```
./woss-bellhop-script-bin 3D 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "#" "#" "4|0|10|500|20|1000|30|1500|40" -1 15 -1 -1 -2 2 3 -2 2 3 "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0"
```

For the full parameter-by-parameter table and further syntax examples see the "Test framework" page (`tests/README.md`).

### ns-3 integration

WOSS has been officially integrated into ns-3's UAN (Underwater Acoustic Network) model.
for more information please refer to the official [woss-ns3 repository](https://github.com/MetalKnight/woss-ns3)

### Multithreading

WOSS runs Bellhop as a child process and can dispatch several coordinate pairs
concurrently, so two independent levels of parallelism interact. See
[`doc/MULTITHREAD.md`](MULTITHREAD.md) for the Bellhop-side OpenMP settings
(`OMP_NUM_THREADS`), the WOSS-side manager threads, the measured speed-ups and
the oversubscription guidance.

### References

 1. R. Urick, _Principles of Underwater Sound_. McGraw-Hill, 1983.
 2. M. Stojanovic, “On the relationship between capacity and distance in an underwater acoustic communication channel,” _ACM Mobile Comput. and Commun. Review_, vol. 11, no. 4, pp. 34–43, 2007.
 3. F. Jensen, W. Kuperman, M. Porter, and H. Schmidt, _Computational Ocean Acoustics_. Springer-Verlag, 2000.
 4. Bellhop programs:
    - Bellhop code, http://oalib.hlsresearch.com/Rays/index.html .
    - A new Bellhop, https://github.com/A-New-BellHope/bellhop .
    - BellhopCXX and BellhopCuda, https://github.com/A-New-BellHope/bellhopcuda .
 5. P. C. Etter, _Underwater acoustic modeling and simulation_. Spon Press, Taylor & Francis group, 2003.
 6. `TEOS-10` source code http://www.TEOS-10.org .
 7. World Ocean Atlas 2001, https://www.nodc.noaa.gov/OC5/WOA01/pr_woa01.html .
 8. World Ocean Atlas 2005, https://www.nodc.noaa.gov/OC5/WOA05/pr_woa05.html .
 9. World Ocean Atlas 2009, https://www.nodc.noaa.gov/OC5/WOA09/pr_woa09.html .
 10. World Ocean Atlas 2013, https://www.nodc.noaa.gov/OC5/woa13/ .
 11. World Ocean Atlas 2018, https://www.nodc.noaa.gov/OC5/woa18/ .
 12. World Ocean Atlas 2023, https://www.nodc.noaa.gov/OC5/woa23/ .
 13. General bathymetric chart of the oceans, http://www.gebco.net .
 14. National geophysical data center, seafloor surficial sediment descriptions, http://www.ngdc.noaa.gov/mgg/geology/deck41.html .

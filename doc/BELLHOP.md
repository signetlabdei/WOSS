# Bellhop in WOSS

This page describes how the Bellhop acoustic propagation model (part of the Acoustics
Toolbox) is driven by WOSS, every Bellhop option exposed through the WOSS API, typical
scenario configurations, and the pitfalls of unsupported or error-prone setups.

## 1. How Bellhop Works

Bellhop is a ray/beam acoustic propagation model. WOSS never asks the user to edit
Bellhop input files by hand: the framework builds them, runs Bellhop as a **child
process**, and parses the results back. The normal flow is:

1. A channel query arrives at a `Woss` instance for a given (transmitter, receiver,
   frequency) triple.
2. `WossManagerResDb` first looks the result up in the results database; on a miss the
   query is forwarded to the simulator.
3. `ACToolboxWoss` queries the environmental databases (bathymetry, sediment, SSP,
   altimetry — or the user-defined custom containers registered in `WossDbManager`)
   and builds the environmental maps for the run.
4. `BellhopWoss` configures the Bellhop parameters, writes the Bellhop input files
   (`.env`, `.bty`, `.ati`, `.ssp`, `.sbp`, ...) into the per-run working directory
   `<work_dir>/woss<id>/freq<f>/time<t>/run<i>/`, and launches `bellhop.exe` or
   `bellhop3d.exe` via `std::system()`.
5. Bellhop writes its results (`.arr` arrivals, `.shd` pressure/shadowgram, `.ray`
   traces); WOSS parses them and stores them in the results database.
6. The user receives the channel as a `TimeArr` (arrival time series) or a `Pressure`
   (coherent/averaged pressure) object through `Woss::getTimeArr()` /
   `Woss::getPressure()` (and their `getAvg...` area-averaged variants).

Because Bellhop inherits the environment of the WOSS process, environment variables
such as `OMP_NUM_THREADS` control the Bellhop-side parallelism — see
[Multithreading](MULTITHREAD.md).

## 2. Bellhop Models and Executables

The propagation model is selected by the WOSS `BellhopModel` enum; the choice picks
both the Bellhop executable and the layout of the generated input files:

| WOSS `BellhopModel` | Executable | Physics | Typical use |
|---------------------|------------|---------|-------------|
| `BELLHOP_2D` (default) | `bellhop.exe` | 2D range-depth propagation in the vertical plane | classic 2D runs |
| `BELLHOP_3D` | `bellhop3d.exe` | true 3D box propagation **with** horizontal refraction | 3D box scenarios |
| `BELLHOP_N2D` | `bellhop3d.exe` | N × 2D radial planes around the TX (horizontal refraction neglected) | fan of 2D runs |

In C++ the model is set on the creator (or directly on the simulator):

```cpp
creator.setBellhopModel( woss::BellhopModel::BELLHOP_3D );
```

In Tcl (ns-miracle) the same setting accepts the strings `2D`, `3D`, `N2D`
(case-insensitive):

```tcl
$woss_creator setBellhopModel "3D"
```

The executables are located through `setBellhopPath()` (directory) and
`setBellhopBinName()` (`bellhop.exe`, or `bellhop3d.exe` for the 3D family; the
alternative names `bellhopcxx` and `bellhopcuda` are also accepted by the 2D binary
slot). Note that inside `bellhop3d.exe` the *physics* (N × 2D vs true 3D) is finally
selected by **position 6** of the quoted ray-options string: WOSS appends `'3'` there
automatically for `BELLHOP_3D` and leaves the string untouched (Bellhop default `'2'`)
for `BELLHOP_N2D`. Users normally never build this string by hand — `setBhMode()` and
`setBeamOptions()` fill it (see below).

## 3. Options Reference

Every row below maps a Bellhop concept to its WOSS configuration entry point. The C++
API column lists the `BellhopCreator` setter (per-(TX,RX)-location configuration
factory; every setter also has an "all locations" overload and, on the creator, a
per-location `CoordZ` overload) — `BellhopWoss` exposes the same names as plain
single-value setters. The Tcl column gives the ns-miracle setting: either a creator
variable (`WOSS/Creator/Bellhop set <name> <value>`) or an object method
(`$woss_creator set<Name> 0 0 <value>`, where `0 0` means "all TX/RX locations").

### 3.1 Run type, beam type and output selection

The Bellhop ray-options string (7 quoted characters) is built by WOSS from
`setBhMode()` (run-type/output character) and `setBeamOptions()` (beam-type and extra
flags):

| Bellhop run-type character (position 1) | Meaning | Output file |
|---|---|---|
| `A` | arrivals, ASCII | `.arr` |
| `a` | arrivals, binary | `.arr` |
| `C` | coherent transmission loss | `.shd` |
| `I` | incoherent transmission loss | `.shd` |
| `S` | semi-coherent transmission loss | `.shd` |
| `R` | ray trace only | `.ray` |
| `E` | eigenrays | `.ray` |

WOSS supports the `A`, `a`, `C`, `I`, `S` characters through `setBhMode()`.

| Bellhop beam-type character (position 2) | Meaning |
|---|---|
| `G` (default) / `g` | geometric hat beams (Cartesian / ray-centered) |
| `B` / `b` | geometric Gaussian beams (Cartesian / ray-centered) |
| `S` | simple Gaussian beams |
| `C` / `R` | Cervény Gaussian beams (Cartesian / ray-centered) |

The beam-type character encodes two independent choices.

**Beam family** — how much of the beam's finite-width physics enters the amplitude
computation (accuracy vs cost):

- **Geometric hat (`G`/`g`)** — the simplest and fastest treatment (the default): each
  beam is a ray tube with a simple "hat"-shaped width profile fixed to a fraction of
  the local water depth; no beam-width or phase evolution is propagated along the ray.
- **Geometric Gaussian (`B`/`b`)** — the same geometric approach, but each beam's
  cross-section is weighted by a smooth Gaussian (bell-curve) profile instead of the
  simple hat: a more realistic amplitude distribution at slightly higher cost.
- **Simple Gaussian (`S`)** — a Gaussian beam method with a simplified beam-width
  treatment; it computes ONLY the coherent field (no individual arrivals/eigenrays).
- **Cervény (paraxial) Gaussian (`C`/`R`)** — the full Gaussian beam method: the
  beam's complex width-and-phase parameter is propagated along the ray (with image
  beams), the most rigorous coherent-field treatment — it stays valid where simple
  ray/beam weighting breaks down (e.g. at caustics and shadow boundaries) — and the
  most expensive; it computes ONLY the field.

**Coordinate system** — the frame in which the beam is represented: upper-case `G`,
`B`, `C` use fixed **Cartesian** axes; lower-case `g`, `b` and the Cervény `R` use **ray-centered**
coordinates (a local frame that follows the ray). `S` has no coordinate variant.

Two validation constraints involve the beam type:

- **Paraxial (`C`/`R`) and simple Gaussian (`S`) beams cannot be combined with the
  eigenray (`E`) or arrival (`A`/`a`) run types** — the release validates the
  environment strictly and aborts the run instead of degrading silently.
- **Ray-centered, Cerveny and Cartesian geometric beams require equally spaced
  receiver ranges** — a non-equally-spaced grid is rejected.

Set with `setBeamOptions()` (e.g. `"B"` in the samples). Position 3 of the string may
be `'*'`, which makes Bellhop read the source beam-pattern file `.sbp` — WOSS writes
that file automatically when a valid `Transducer` is configured (see §3.6).

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Run-type / output character | arrivals vs TL vs ray trace | `setBhMode( const std::string& )` | `$woss_creator setBellhopMode <tx> <rx> "A"` |
| Beam options string | beam type + extra flags | `setBeamOptions( const std::string& )` | `$woss_creator setBeamOptions 0 0 "B"` |

### 3.2 Resolution and grid

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Range steps | number of range steps of the (r,z) / box grid | `setTotalRangeSteps( int )` | `WOSS/Creator/Bellhop set total_range_steps` (default 1) |
| SSP depth precision | SSP depth quantization precision | `setSspDepthPrecision( double )` | `WOSS/Creator/Bellhop set ssp_depth_precision` (default 1e-6) |
| SSP depth steps | number of SSP depth nodes | `setSspDepthSteps( int )` | — |
| Normalized SSP depth steps | equally-spaced depth nodes of the normalized SSP grid; `<= 0` disables the transform (profiles keep their original nodes); clamped to 10000 | `setTransformSSPDepthSteps( int )` | `WOSS/Creator/Bellhop set normalized_ssp_depth_steps` (default -1) |

### 3.3 Computational box

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Box range | 2D box range extent [m] | `setBoxRange( double )` | `WOSS/Creator/Bellhop set box_range` (default -3000) |
| Box depth | 2D box depth extent [m] | `setBoxDepth( double )` | `WOSS/Creator/Bellhop set box_depth` (default -3000) |
| Box x extent (3D) | x extent of the 3D box [m]; `-1` = automatic | `setBoxX3D( double )` | `WOSS/Creator/Bellhop set box_x_3d` / `setBoxX3D 0 0 -1.0` |
| Box y extent (3D) | y extent of the 3D box [m]; `-1` = automatic (beam-spread driven, see §5) | `setBoxY3D( double )` | `WOSS/Creator/Bellhop set box_y_3d` / `setBoxY3D 0 0 -1.0` |
| Y range (3D) | y-axis extent of the SSP/grid [m]; `<= 0` = automatic | `setYRange3D( double )` | `WOSS/Creator/Bellhop set y_range_3d` / `setYRange3D 0 0 <m>` |
| Y steps (3D) | number of y grid steps | `setYSteps3D( int )` | `WOSS/Creator/Bellhop set y_steps_3d` (default 15) / `setYSteps3D 0 0 <n>` |

WOSS stores the 3D box extents in meters; Bellhop's `.env` BOX X/Y records are in km and WOSS converts them when writing.

**Negative extents mean "automatic".** The `-3000` default of `box_range`/`box_depth`
is the `BELLHOP_NOT_SET` sentinel (the C++ constructor and the Tcl defaults use the
same value); it is treated as *invalid*, i.e. "not set by the user".
`BellhopWoss::initBox()` then sizes the box automatically from the environmental data:

- `box_depth` → the deepest relevant boundary (the minimum of the maximum bathymetry
  depth and the maximum normalized SSP depth) **plus 10%**;
- `box_range` → the farthest receiver range **plus 10%**;
- the same `< 0` = automatic rule covers the 3D extents: negative `box_x_3d` → the
  farthest receiver range plus 10%, negative `box_y_3d` → `y_range_3d / 2` (the `-1`
  defaults above are just negative sentinels).

Set a positive value to override the automatic sizing.

### 3.4 Launch (elevation) angles and beam pattern

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Min/max elevation angle | ray launch angle range [deg] | `setMinAngle( double )` / `setMaxAngle( double )` | `WOSS/Creator/Bellhop set min_angle` / `max_angle` (defaults -90 / 90) |
| Custom angles per location | per-(TX,RX) elevation fan | `setAngles( const CustomAngles& )` | `$woss_creator setCustomAngles <position> 0 <min> <max>` |
| Beam pattern parameters | directional source pattern applied to the `.sbp` file | `setBeamPatternParam( double init_bearing, double vert_rot = 0.0, double horiz_rot = 0.0, double mult = 1.0, double add = 0.0 )` | via `WOSS/Definitions/TransducerHandler` |

**3D limitation — the beam pattern is elevation-only (a Bellhop engine limitation,
not a WOSS one).** In 3D runs Bellhop reads a single `.sbp` table per simulation and
interpolates the launch amplitude from the take-off **elevation** only
(`SourceAmplitude()`, `bellhop3D.f90`) — the azimuth (`beta`) never indexes the
pattern. The same `.sbp` is therefore applied to **every** beta beam: a true
azimuth-dependent transducer 3D field is not possible (yet). WOSS writes the
transducer pattern faithfully into that single-table `.sbp` format — the missing
capability is in the Bellhop/Acoustics Toolbox engine (its 3D amplitude interpolation
and the single-table `.sbp` format it consumes), not in the WOSS integration layer;
`woss::Transducer` simply mirrors that format with single-angle-indexed pattern maps.

### 3.5 3D bearing fans (theta and beta)

A 3D run carries two independent bearing sets: the **receiver** bearings `theta` (the
azimuth axis the receiver grid is sampled on, [deg]) and the **source** bearing
take-off angles `beta` (the azimuthal fan of beams launched from the TX, [deg]).

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Min/max receiver bearing | theta fan [deg] | `setMinThetaRx3D( double )` / `setMaxThetaRx3D( double )` | `WOSS/Creator/Bellhop set min_theta_rx_3d` / `max_theta_rx_3d` (defaults -10 / 10) / `setMinThetaRx3D 0 0 <deg>` |
| Receiver bearing steps | number of theta lines | `setThetaStepsRx3D( int )` | `WOSS/Creator/Bellhop set theta_steps_rx_3d` (default 3) / `setThetaStepsRx3D 0 0 <n>` |
| Min/max source bearing take-off | beta fan [deg] | `setMinBetaTx3D( double )` / `setMaxBetaTx3D( double )` | `WOSS/Creator/Bellhop set min_beta_tx_3d` / `max_beta_tx_3d` (defaults -10 / 10) / `setMinBetaTx3D 0 0 <deg>` |
| Source bearing steps | number of beta beams | `setBetaStepsTx3D( int )` | `WOSS/Creator/Bellhop set beta_steps_3d` (default 3) / `setBetaStepsTx3D 0 0 <n>` |

The `*Steps` setters normalize the count through `ACToolboxWoss::normalizeThetaSteps3D()`
so the beam set stays symmetric about the line of sight and never degenerates below
three angles; a warning is printed when the requested value is snapped (see §5).
In `BELLHOP_N2D` mode Bellhop forces `beta = theta` internally: the configured
`beta_tx` fan is **ignored** (WOSS writes the `theta_rx` values into the beta section
and prints an INFO line when the two differ) — see §5.

**In layman terms — the standard scenario, and what the two fans really do:**

- **Standard scenario.** Both fans are symmetric about the line of sight (0° = the
  TX→RX direction) — WOSS snaps the step counts to odd values ≥ 3, so a symmetric
  min/max fan stays centered exactly on the line of sight — and typically narrow:
  the layer defaults are `theta_rx [-10°, +10°]` with 3 steps and `beta_tx [-10°,
  +10°]` with 3 steps. You do NOT need to keep the two fans identical: in true 3D
  (`BELLHOP_3D`) they are completely independent — the shipped 3D sample uses
  symmetric, equal fans (`theta_rx [-10°, +10°]` and `beta_tx [-10°, +10°]`, 3 steps
  each), but nothing forces them to match. The only hard coupling is in `N2D` mode,
  where Bellhop forces `beta = theta` and the `beta_tx` setting is ignored.
- **What happens if the fans differ (true 3D).** No error is raised — but the two
  fans play different physical roles: `beta_tx` decides WHERE beams are launched
  (where the emitted energy goes), `theta_rx` decides WHERE results are sampled
  (the receiver bearings). Each beam only energizes receivers inside its angular
  window, so a receiver bearing that no launched beam covers gets (nearly) no field;
  conversely, beams launched at bearings with no receivers are pure runtime cost.
  The automatic y-box always covers the WIDEST of the two fans (bearing contributions
  are sized up to a 60° cap), so a wider fan enlarges the box and the SSP grid.
- **When different fans are recommended.** A documented use case is a WIDE source
  fan + NARROW receiver fan: launch full emission coverage but sample only the
  corridor near the line of sight. This is the right choice when you only care about
  the down-range corridor but want the emission complete (or expect refraction to
  steer energy into the corridor from off-axis launches). The reverse (narrow
  `beta_tx`, wide `theta_rx`) is legal but rarely useful: receivers outside the
  launch coverage would read (nearly) zero field, unless strong horizontal
  refraction is expected to carry energy from the narrow emission sector out to
  wide bearings. Two more scenarios where the fans intentionally differ:
  - **Off-axis transceiver.** When the transmitter is not pointed exactly at the
    receiver (e.g. a directional platform with a boresight offset), set `beta_tx`
    to the actual launch sector: the fan is a plain linear spacing from
    `min_beta_tx_3d` to `max_beta_tx_3d`, so it need NOT be symmetric about the
    line of sight (only the step count is snapped) — and place `theta_rx` where the
    receiver actually is.
  - **Isolating a ray family.** Restricting the launch fan to a single azimuthal
    sector lets you study the impact of only those rays (e.g. off-axis / non-direct,
    refracted paths) on the receiver corridor: keep `theta_rx` over the corridor and
    launch `beta_tx` only in the sector of interest — remembering the coverage rule
    above (a receiver no launched beam covers reads (nearly) zero field).

### 3.6 Transmitters (sources) and transducers

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Total transmitters | number of source depths | `setTotalTransmitters( int )` | `WOSS/Creator/Bellhop set total_transmitters` (default 1) |
| TX depth offsets | min/max depth offsets of the source fan [m] | `setTxMinDepthOffset( double )` / `setTxMaxDepthOffset( double )` | `WOSS/Creator/Bellhop set tx_min_depth_offset` / `tx_max_depth_offset` |
| TX x/y offsets (3D) | horizontal extent of the source region [m] | `setTxMinXOffset` / `setTxMaxXOffset` / `setTxMinYOffset` / `setTxMaxYOffset` | `WOSS/Creator/Bellhop set tx_min_x_offset` etc. |
| Custom transducer | directional source pattern (writes `.sbp`) | `setCustomTransducer( const CustomTransducer& )` (creator) / `setTransducer( std::unique_ptr<Transducer> )` (simulator) | via `WOSS/Definitions/TransducerHandler` |

### 3.7 Receivers

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Total receiver depths | number of RX depths | `setRxTotalDepths( int )` | `WOSS/Creator/Bellhop set total_rx_depths` (default 1) |
| Total receiver ranges | number of RX ranges | `setRxTotalRanges( int )` | `WOSS/Creator/Bellhop set total_rx_ranges` (default 1) |
| RX depth offsets | min/max depth offsets of the receiver grid [m] | `setRxMinDepthOffset( double )` / `setRxMaxDepthOffset( double )` | `WOSS/Creator/Bellhop set rx_min_depth_offset` / `rx_max_depth_offset` |
| RX range offsets | min/max range offsets of the receiver grid [m] | `setRxMinRangeOffset( double )` / `setRxMaxRangeOffset( double )` | `WOSS/Creator/Bellhop set rx_min_range_offset` / `rx_max_range_offset` |

### 3.8 Number of rays

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Total rays | number of rays/beams to launch per run; `0` (and any value `<= 0` — the `BELLHOP_NOT_SET` sentinel) means **automatic**: WOSS leaves the value untouched and Bellhop uses its own default beam fan | `setRaysNumber( int )` | `WOSS/Creator/Bellhop set total_rays` (default 0 = automatic) |

The value is validated and clamped at `initialize()` time (the `checkBeamCounts()`
step: `<= 0` is left untouched as "automatic"; `1` is clamped to 2 — Bellhop needs at
least two distinct beam angles for field runs; the step also rejects forbidden
beam/run-type combinations); see §5.

### 3.9 Bottom environment: bathymetry, altimetry, sediment

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Bathymetry type | `.bty` representation: `"L"` (long, with geoacoustics), `"S"` (slope), `"D"` (discrete) | `setBathymetryType( const std::string& )` | `$woss_creator setBathymetryType 0 0 "LL"` |
| Bathymetry method | writing method: `"S"` (slope) / `"D"` (discrete) in 2D, `"R"` (regular grid) in 3D | `setBathymetryMethod( const std::string& )` | `$woss_creator setBathymetryMethod 0 0 "D"` (2D) / `"R"` (3D) |
| Altimetry type | `.ati` type code. 2D: 1st char `'L'` (linear) / `'C'` (curvilinear); 3D: `'R'` (regular) / `'C'` (curvilinear); 2nd char `'S'` (short, default) / `'L'` (long: per-range top-sediment geoacoustics). Invalid codes abort the writer | `setAltimetryType( const std::string& )` | `$woss_creator setAltimetryType 0 0 "L"` (2D) / `"RL"` (3D) |
| Sediment (custom) | user-defined bottom sediment for all computations | `WossDbManager::setCustomSediment( ... )` | `$db_manager setCustomSediment "Test Sedim" 1560 200 1.5 0.9 0.8 1.0` |
| Sediment DB | e.g. DECK41 NetCDF sediment | `WossController::setSedimentDbCreator( db )` | `$woss_controller setSedimentDbCreator $db_sedim` |
| Altimetry (custom) | sea-surface height model (`Flat`, `Bretschneider`, ...) | `WossDbManager::setCustomAltimetry( altimetry )` | `$db_manager setCustomAltimetry $cust_altimetry` |
| Bathymetry DB | e.g. GEBCO NetCDF bathymetry | `WossController::setBathymetryDbCreator( db )` | `$woss_controller setBathymetryDbCreator $db_bathy` |
| Bathymetry (custom) | user-defined bathymetry line/polygon | `WossDbManager::setCustomBathymetry( ... )` | `$db_manager setCustomBathymetry <lat> <long> <depth> <n> <r1 d1 ...>` |

### 3.10 Sound speed profile (SSP)

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Custom SSP | user-provided SSP file for all computations | `WossDbManager::setCustomSSP( <key>, <file> )` | `$db_manager setCustomSSP 0 "./ssp-test.txt"` |
| SSP database | e.g. WOA NetCDF monthly-average profiles | `WossController::setSSPDbCreator( db )` | `$woss_controller setSSPDbCreator $db_ssp` |
| Normalization | equally-spaced normalized depth grid (see §3.2) | `setTransformSSPDepthSteps`, `setSspDepthPrecision` | `WOSS/Creator/Bellhop set normalized_ssp_depth_steps` etc. |

### 3.11 Attenuation

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Thorpe attenuation | use the Thorpe absorption model (enabled by default) | `setThorpeAttFlag( bool )` | no direct binding — Tcl runs use the C++ constructor default: **true** |

Thorpe absorption is on by default in both layers (`BellhopCreator` and `BellhopWoss`
constructors initialize `use_thorpe_att(true)`); disable it in C++ with
`setThorpeAttFlag( false )`. There is no Tcl variable for it.

### 3.12 Result file syntax

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Arrivals syntax | `.arr` layout generation: `BELLHOP_CREATOR_ARR_FILE_SYNTAX_0` (pre-31-Aug-2016, without imaginary time delay), `..._SYNTAX_1` (post-31-Aug-2016, with imaginary time delay), `..._SYNTAX_2` (post-31-Mar-2019, different header syntax) | `setBellhopArrSyntax( BellhopArrSyntax )` | `WOSS/Creator/Bellhop set bellhop_arr_syntax` (default 2) |
| SHD syntax | `.shd` layout generation: `BELLHOP_CREATOR_SHD_FILE_SYNTAX_0` or `..._SYNTAX_1` | `setBellhopShdSyntax( BellhopShdSyntax )` | `WOSS/Creator/Bellhop set bellhop_shd_syntax` (default 1) |

### 3.13 Executable selection

| Option | Meaning | WOSS C++ API | Tcl |
|---|---|---|---|
| Bellhop path | directory containing the Bellhop binaries (`""` = search PATH) | `setBellhopPath( const std::string& )` | `$woss_creator setBellhopPath ""` |
| Bellhop binary name | `bellhop.exe`, `bellhopcxx`, `bellhopcuda` (2D); `bellhop3d.exe` is selected automatically for the 3D family | `setBellhopBinName( const std::string& )` | `$woss_creator setBellhopBinName "bellhop.exe"` |
| Model | `BELLHOP_2D` / `BELLHOP_3D` / `BELLHOP_N2D` (see §2) | `setBellhopModel( BellhopModel )` | `$woss_creator setBellhopModel "2D"` / `"3D"` / `"N2D"` |
## 4. Typical Scenarios

Each recipe lists the key Bellhop parameters and the WOSS configuration. The Tcl
snippets use the values of the shipped samples in `samples/` (see `samples/` for
complete runnable Tcl scripts). The C++ snippets are written for the **WossTest
framework** — the fluent `doConfig()` / `doInit()` API used by the WOSS self-tests:
see the [Test framework](../tests/README.md) page for further info. The fluent
setters mirror the `BellhopCreator`/`BellhopWoss` names one-to-one
(`setWossBellhopModel()` → `setBellhopModel()`), and custom environmental data is
injected through the `woss_db_manager` member inside `doInit()`. The `-190.0`
"all-bearings" sentinel key used below is the one the tests define as
`WBT_CAVE_ALL_BEARINGS`.

### 4.1 Incoherent 2D arrivals (TimeArr result)

Goal: arrival time series from an incoherent 2D run.
Key parameters: run type `A`/`a` (arrivals), beam options, 2D model.

```cpp
creator.setBellhopModel( woss::BellhopModel::BELLHOP_2D )
       .setBhMode( "A" )
       .setBeamOptions( "B" )
       .setTotalRangeSteps( 3000 )
       .setRaysNumber( 0 );          // 0 = Bellhop default beam count
```

```tcl
$woss_creator setBellhopMode 0 0 "A"
$woss_creator setBeamOptions 0 0 "B"
$woss_creator setBellhopModel "2D"
WOSS/Creator/Bellhop set total_range_steps 3000.0
WOSS/Creator/Bellhop set total_rays        0.0
```

Query the result with `Woss::getTimeArr()` (or `getAvgTimeArr()` for an area average).

### 4.2 Coherent 2D transmission loss / pressure (.shd, Pressure result)

Goal: coherent pressure field (interference included).
Key parameters: run type `C` (coherent TL, writes `.shd`), SHD syntax.

```cpp
creator.setBellhopModel( woss::BellhopModel::BELLHOP_2D )
       .setBhMode( "C" )
       .setBellhopShdSyntax( woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1 );
```

```tcl
$woss_creator setBellhopMode 0 0 "C"
WOSS/Creator/Bellhop set bellhop_shd_syntax 1
```

Query with `Woss::getPressure()` (point) or `getAvgPressure()` (area average).
`"I"` (incoherent) and `"S"` (semi-coherent) work the same way but write
incoherent/semi-coherent TL instead of the coherent field.

### 4.3 2D with flat vs. variable bathymetry

Goal: bottom at a constant depth, or following a bathymetry profile.
Key parameters: bathymetry type/method, custom bathymetry or GEBCO DB.

C++ (WossTest framework):

```cpp
// doConfig(): bathymetry from a GEBCO NetCDF database + writer options
setWossBellhopModel( woss::BellhopModel::BELLHOP_2D );
setWossBellhopBathyType( "LL" );
setWossBellhopBathyMethod( "D" );              // 2D: discrete; 3D: "R"
setBathyDbFilePath( db_path + "bathymetry/GEBCO_2026_sub_ice.nc" );
setBathyDbGebcoFormat( GEBCO_BATHY_TYPE::GEBCO_2D_15_SECONDS_BATHY_TYPE );

// doInit(): or a custom bottom without any database — a bathymetry line
// "N|r1|d1|r2|d2|..." keyed at the TX position, valid for all bearings:
woss_db_manager->setCustomBathymetry(
    "4|0.0|100.0|500.0|200.0|1500.0|200.0|2500.0|100.0", tx_coordz, -190.0 );
```

Flat bottom (no DB): the bottom depth comes from the SSP/box configuration; in Tcl
samples the bottom is set through a custom bathymetry line:

```tcl
$db_manager setCustomBathymetry $opt(start_lat) $opt(start_long) -500.0 \
    4 0.0 100.0 500.0 200.0 1500.0 200.0 2500.0 100.0
```

Variable bathymetry from a database (3D sample):

```tcl
set db_bathy [new "WOSS/Creator/Database/NetCDF/Bathymetry/GEBCO"]
$db_bathy setDbPathName "${opt(db_path_gebco)}/bathymetry/GEBCO_2026_sub_ice.nc"
$db_bathy use2DFifteenSecondsPrecision
$woss_controller setBathymetryDbCreator $db_bathy
$woss_creator setBathymetryType  0 0 "LL"
$woss_creator setBathymetryMethod 0 0 "D"     # 2D: discrete; 3D: "R"
```

### 4.4 Sediment: single type vs. spatial map

C++ (WossTest framework) — single type in `doInit()`, spatial map in `doConfig()`:

```cpp
// doInit(): a single sediment type for all computations (object-based definitions:
// SedimentClay / SedimentHardBottom / SedimentAir):
woss_db_manager->setCustomSediment( SedimentClay(), tx_coordz, -190.0, range,
                                    SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );

// doConfig(): spatially varying sediment from the DECK41 NetCDF databases
setSedimDeck41DbType( DECK41DbType::DECK41_DB_V2_TYPE );
setSedimDbCoordFilePath(      db_path + "seafloor_sediment/DECK41_V2_coordinates.nc" );
setSedimDbMarsdenFilePath(    db_path + "seafloor_sediment/DECK41_V2_marsden_square.nc" );
setSedimDbMarsdenOneFilePath( db_path + "seafloor_sediment/DECK41_V2_marsden_one_degree.nc" );
```

Single sediment type for all computations (custom container):

```tcl
$db_manager setCustomSediment "Test Sedim" 1560 200 1.5 0.9 0.8 1.0
```

Spatially varying sediment from a database (DECK41 in the 3D sample):

```tcl
set db_sedim [new "WOSS/Creator/Database/NetCDF/Sediment/DECK41"]
$db_sedim setDeck41DbTypeV2
$db_sedim setUpDeck41CoordinatesDb ".../DECK41_V2_coordinates.nc"
$db_sedim setUpDeck41MarsdenDb     ".../DECK41_V2_marsden_square.nc"
$woss_controller setSedimentDbCreator $db_sedim
```

### 4.5 Altimetry-driven sea surface

Goal: rough (or flat) sea surface instead of a flat one.

C++ (WossTest framework):

```cpp
// doConfig(): writer options for the altimetry data
setWossBellhopAltimType( "L" );        // 2D long format; 3D uses "RL"

// doInit(): custom sea state — "range altimetry" pairs string (the syntax is the
// one importCustomAltimetry() documents), keyed at the TX position:
woss_db_manager->setCustomAltimetryVal( altimetry_string, tx_coordz, -190.0 );
// or an Altimetry object (e.g. AltimBretschneider for a developed sea state):
woss_db_manager->setCustomAltimetry( AltimBretschneider(), tx_coordz, -190.0, range );
```

```tcl
set cust_altimetry [new "WOSS/Definitions/Altimetry/Bretschneider"]
WOSS/Definitions/Altimetry/Bretschneider set characteristic_height 1.5
WOSS/Definitions/Altimetry/Bretschneider set average_period        3.0
$db_manager setCustomAltimetry $cust_altimetry
$woss_creator setAltimetryType 0 0 "L"      # 2D long format; 3D uses "RL"
```

`WOSS/Definitions/Altimetry/Flat` (depth 0.0) gives a flat surface — the default in
the no-DB samples.

### 4.6 Custom SSP (file-based and normalized)

Goal: use a user SSP file instead of a database profile; optionally resample it onto
an equally-spaced normalized depth grid.

C++ (WossTest framework):

```cpp
// doConfig(): SSP precision, normalized grid + WOA database profile
setWossSspDepthPrecision( 1.0e-8 );
setWossNormalizedSspDepthSteps( 61 );   // > 0 enables the transform; -1 disables it
setSspDbFilePath( db_path + "/ssp/WOA2023/WOA2023_SSP_June.nc" );

// doInit(): or a custom SSP string keyed at the TX position:
woss_db_manager->setCustomSSP( ssp_string, tx_coordz, -190.0, range );
```

```tcl
$db_manager setCustomSSP 0 "./ssp-test.txt"
WOSS/Creator/Bellhop set ssp_depth_precision        1.0e-8
WOSS/Creator/Bellhop set normalized_ssp_depth_steps 61    # > 0 enables the transform
```

With `normalized_ssp_depth_steps -1` (default) the transform is disabled: profiles
keep their original depth nodes (truncated to the water column) — the right choice
for WOA database profiles that share a standard depth matrix.
### 4.7 True 3D box run

Goal: full 3D propagation over an (x, y, z) box with a receiver bearing fan.
Key parameters: model `3D`, box extents, theta/beta fans, y grid. Values from
`samples/test_aloha_with_dbs_3D.tcl` (mode `3D`):

```cpp
creator.setBellhopModel( woss::BellhopModel::BELLHOP_3D )
       .setBoxX3D( -1.0 )            // -1 = automatic
       .setBoxY3D( -1.0 )            // -1 = automatic (beam-spread driven)
       .setYRange3D( -1.0 )          // -1 = automatic sizing
       .setYSteps3D( 5 )
       .setMinThetaRx3D( -10.0 ).setMaxThetaRx3D( 10.0 ).setThetaStepsRx3D( 3 )
       .setMinBetaTx3D( -10.0 ).setMaxBetaTx3D( 10.0 ).setBetaStepsTx3D( 3 );
```

```tcl
$woss_creator setBellhopModel    "3D"
$woss_creator setBathymetryMethod 0 0 "R"
$woss_creator setAltimetryType    0 0 "RL"
$woss_creator setMinThetaRx3D 0 0 -10
$woss_creator setMaxThetaRx3D 0 0  10
$woss_creator setThetaStepsRx3D 0 0 3
$woss_creator setMinBetaTx3D   0 0 -10
$woss_creator setMaxBetaTx3D   0 0  10
$woss_creator setBetaStepsTx3D 0 0 3
$woss_creator setBoxX3D        0 0 -1.0
$woss_creator setBoxY3D        0 0 -1.0
$woss_creator setYRange3D      0 0 -1.0
$woss_creator setYSteps3D      0 0 5
```

Results are sampled per receiver bearing: use the 3D overloads
`getTimeArr( freq, tx_depth, theta, rx_depth, rx_range )` /
`getPressure( ... theta ... )`; the 2D-signature point reads average over the bearing
slices in 3D mode.

### 4.8 N × 2D fan of radial 2D runs

Goal: replicate 2D slices along a bearing fan (cheap approximation, no horizontal
refraction). Set the model to `N2D`:

```cpp
creator.setBellhopModel( woss::BellhopModel::BELLHOP_N2D );
```

```tcl
$woss_creator setBellhopModel "N2D"
```

Bellhop forces `beta = theta`: configure the **receiver** bearing fan (`theta_rx`) —
the source fan (`beta_tx`) is ignored (an INFO line is printed when they differ).

### 4.9 Multiple transmitters and receiver grids

Goal: several source depths and a receiver grid around each link.

```cpp
creator.setTotalTransmitters( 1 )        // > 1 spreads sources over the depth offsets
       .setTxMinDepthOffset( 0.0 ).setTxMaxDepthOffset( 0.0 )
       .setRxTotalDepths( 2 ).setRxTotalRanges( 2 )
       .setRxMinDepthOffset( -0.1 ).setRxMaxDepthOffset( 0.1 )
       .setRxMinRangeOffset( -0.1 ).setRxMaxRangeOffset( 0.1 );
```

```tcl
WOSS/Creator/Bellhop set total_transmitters  1
WOSS/Creator/Bellhop set total_rx_depths     2
WOSS/Creator/Bellhop set total_rx_ranges     2
WOSS/Creator/Bellhop set rx_min_depth_offset -0.1
WOSS/Creator/Bellhop set rx_max_depth_offset  0.1
WOSS/Creator/Bellhop set rx_min_range_offset -0.1
WOSS/Creator/Bellhop set rx_max_range_offset  0.1
```

### 4.10 Controlling the number of rays (accuracy vs cost)

`total_rays` sets how many rays/beams Bellhop launches. The samples leave it at `0`
(Bellhop default). Raising it increases the angular resolution of the field at a
direct runtime cost; the value is clamped/validated by WOSS at initialize time.

C++ (WossTest framework):

```cpp
// doConfig(): ray count + elevation fan
setWossTotalRays( 0 );          // 0 = Bellhop default (samples value)
setWossMinAngle( -180.0 );      // full fan (no-DB sample)
setWossMaxAngle(  180.0 );
```

```tcl
WOSS/Creator/Bellhop set total_rays 0.0     # samples default
```

Elevation coverage is set separately through the launch-angle fan:

```tcl
WOSS/Creator/Bellhop set min_angle -180.0   # full fan (no-DB sample)
WOSS/Creator/Bellhop set max_angle  180.0
```

or per location with `$woss_creator setCustomAngles <position> 0 <min> <max>`.

### 4.11 Directional source via transducer / beam pattern

Goal: launch a directional source instead of an omnidirectional one. Configure a
`Transducer` (C++ `setTransducer()` / creator `setCustomTransducer()`); WOSS writes the
`.sbp` beam-pattern file and Bellhop reads it when position 3 of the ray-options string
is `'*'`. Pattern steering/rotation is set through
`setBeamPatternParam( init_bearing, vert_rot, horiz_rot, mult, add )` and the
`WOSS/Definitions/TransducerHandler` Tcl class.

C++ (direct API — the WossTest fluent harness does not wrap transducer configuration):

```cpp
// creator side (per-(TX,RX) configuration):
creator.setCustomTransducer( custom_transducer );
// simulator side:
simulator.setTransducer( transducer );
simulator.setBeamPatternParam( init_bearing, vert_rot, horiz_rot, mult, add );
```

**3D limitation (a Bellhop engine limitation, not a WOSS one):** in 3D runs Bellhop
interpolates the launch amplitude from the single `.sbp` table using the take-off
**elevation** only — the same pattern is applied to every `beta` beam, so a true
azimuth-dependent (3D) transducer field is not possible (yet); WOSS writes the
pattern faithfully into the format Bellhop consumes — see `woss::Transducer` and §3.4.
## 5. Unsupported Configurations and Pitfalls

- **The mode is not a `.env` parameter.** 2D vs 3D is chosen by the executable
  (`bellhop.exe` vs `bellhop3d.exe`, i.e. the WOSS `BellhopModel`), and the `.env`
  layout changes accordingly (2D: `Sz` only, `NRz NRr Nalpha`; 3D: `Sx,Sy,Sz`,
  `NRz NRr Ntheta theta(...)`, `Nbeta beta(...)`, `Box%x Box%y Box%z` deltas).
  A wrong executable for the generated `.env` aborts the run.
- **N × 2D vs true 3D inside `bellhop3d.exe`** is selected by position 6 of the
  quoted ray-options string: `'3'` = true 3D (horizontal refraction), `'2'` (also the
  Bellhop default when blank) = N × 2D. WOSS manages this automatically from
  `setBellhopModel()`; do not hand-craft the string to override it.
- **`.bty` has entirely different 2D and 3D layouts** despite the same extension
  (2D: one (range, depth) profile; 3D: an (x, y, depth) grid). The generator and the
  model must agree — `setBathymetryMethod()` `"D"`/`"S"` (2D) vs `"R"` (3D).
- **Bearing arrays must be written count-on-one-record, values-on-one-record.** In the
  `.env`, `Ntheta`/`Nbeta` go on their own record and ALL values on ONE record.
  One-value-per-record layouts make Bellhop read `-999.9` sentinels and abort with
  "Receiver bearings are not monotonically increasing". WOSS writes the canonical
  layout; this matters only if you hand-edit generated files.
- **In N × 2D the source fan `beta_tx` is ignored**: Bellhop replaces the beam
  take-off angles with the receiver bearings `theta`. Configure `theta_rx`; WOSS
  prints an INFO line when a different `beta_tx` was configured. In true 3D the two
  fans are fully independent.
- **Step counts are normalized, not rejected**: theta/beta/y step counts are snapped
  to keep the fan symmetric about the line of sight and at least 3 angles
  (`normalizeThetaSteps3D` / `normalizeYSteps3D`); a warning is printed when the
  requested value changes. Plan grids accordingly.
- **3D y-box sizing is beam-spread driven**: with automatic sizing (`y_range_3d <= 0`,
  `box_*_3d = -1`), WOSS computes the required y extent from the widest bearing of
  either fan (bearing magnitudes capped at 60° for the tan-based sizing), applies a
  1.2 safety margin and a floor (`max(0.01 × D, 100 m)`); a user-set y-range below the
  required minimum is grown (with a warning), never shrunk. A too-small y box makes
  Bellhop abort with "ray is outside the box where the ocean soundspeed is defined".
- **Strict `.env` validation**: the current release validates the environment file
  strictly and aborts with an error instead of degrading silently (e.g. non-monotonic
  bearing grids, invalid top/bottom boundary option strings, ray counts outside the
  supported range). Fix the configuration rather than working around the abort.
- **The 3D top boundary ignores altimetry/geoacoustic long-format data**: the top
  boundary condition always comes from the `.env` top-BC record; the `'L'` long format
  of the top `.ati` record is recognized but its geoacoustic columns are a no-op for
  the TOP boundary (the BOTTOM `.bty` provinces do support spatially varying
  geoacoustics in 3D).
- **WOSS writes six-column SSP records**: Bellhop's `ReadSSP`
  requests six items per SSP record but only fills them from a `/`-terminated short record; the
  four trailing items then keep whatever the top-halfspace `'A'` record read left in the shared
  saved `sspmodbell` variables — a top record with non-zero `alphaI` would apply its absorption
  over the whole water column (and its `rho` the water density). WOSS therefore writes the inline
  `.env` SSP records as `z c 0.0 1.0 0.0 0.0 /` (water defaults), which Bellhop reads identically
  on every release.
- **Beam-shift reliability**: when the beam-shift option is active, Bellhop writes
  warnings (never fatals) to the `.prt` where the shift is known to be inaccurate:
  elastic bottoms with non-negligible shear, fewer than 4 trapped modes, or bottom
  loss below 0.1 dB/wavelength with fewer than 20 modes.
- **`.arr` amplitudes already include corrections**: a cylindrical-spreading factor
  (1/sqrt(r)) is applied before writing (with r = 0 handled specially), and arrivals
  whose delay/phase are within 0.05 radians are merged into a single arrival. Do not
  apply those corrections again downstream.
- **Arrivals vs TL run types are not interchangeable**: `A`/`a` write `.arr`
  (arrival lists); `C`/`I`/`S` write `.shd` (pressure/TL fields). Requesting the
  wrong result type for the configured run type yields empty/invalid results.
- **Building Bellhop from source**: always build with a clean object tree and
  `-O2` — a gfortran `-O3` build miscompiles some full-3D TL runs (`C`/`I`/`S` at
  ray-options position 6 = `'3'`), aborting with "Invalid Run Type" or segfaulting
  while arrivals runs still complete. Do not trust prebuilt binary trees. For the
  Acoustic Toolbox download and the `-O2` build recommendation see the
  [Installation](../INSTALL.md) page.

## 6. Multithreading

Two independent levels of parallelism interact: WOSS may run several channel queries
concurrently (`WossManagerResDbMT`), while Bellhop itself uses OpenMP (`OMP_NUM_THREADS`,
default = all logical cores, inherited by the Bellhop child process) — but **only for the run
types whose output does not depend on the beam order**: transmission-loss runs (`C`/`I`/`S`,
`.shd`) in both executables, plus N×2D arrivals and full-3D eigenray runs in `bellhop3d`.
Arrivals (`A`/`a`, full 3D) and ray-trace (`R`) runs stay **single-threaded by design** — so the
standard WOSS TimeArr path over a 3D box is one CPU per Bellhop job, and its scaling lever is the
WOSS-side manager concurrency. Oversizing both levels leads to thread oversubscription.

See [Multithreading in WOSS](MULTITHREAD.md) for the full description (run-type gating table,
measured numbers) and the oversubscription caveat.

## 7. See Also

- [WOSS main page](../doc/README.md)
- [Multithreading in WOSS](MULTITHREAD.md)
- [Test framework](../tests/README.md) — the WossTest C++ framework (fluent
  `doConfig()`/`doInit()` API) used by the self-tests; working C++ Bellhop
  configurations live in `tests/woss-bellhop-test.cpp`
- [Installation](../INSTALL.md)
- [Changelog](../CHANGELOG.md)
- Runnable Tcl samples: `samples/test_aloha_no_dbs.tcl` (2D, no DBs),
  `samples/test_aloha_with_dbs_3D.tcl` (2D/3D with environmental DBs)
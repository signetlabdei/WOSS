# WOSS Core Library
<a name="core-description"></a>

This page documents the WOSS core-library chain: `WossController` (composition root), `WossCreator` (simulator factory), the `WossManager` family (query entry point, caching, result DB, parallelism), `Woss` (per-link simulator contract) and the result-reader family (`ResReader`).

## Overview — the component chain

```
WossController (composition root — wires every component, initialize())
  |-- WossDbManager  <- installed from the DB creators (environmental + result databases)
  |-- WossCreator (e.g. BellhopCreator) -- creates --> Woss objects per (tx, rx, frequency band)
  |-- WossManager (query entry: getWossPressure / getWossTimeArr)
  |     +-- Woss cache (WossManagerSimple) + result DB (WossManagerResDb) + threads (MT)
  +-- TransducerHandler

Woss -- runs the simulator --> result files -- parsed by --> ResReader family (ArrAsc / ArrBin / Shd)
```

Query flow:

```
getWossTimeArr / getWossPressure(tx, rx, f0, f1, time)
  -> result-DB hit?  -- yes --> return the cached result
  -> miss --> get/create Woss (cache) --> timeEvolve? --> run() --> readers parse
            --> insert into result DB --> return
```

Component roles:
- `WossController`: composition root / singleton — creates and wires every component (`initialize()`).
- `WossCreator`: factory — builds a `Woss` object per (tx, rx, frequency band).
- `WossManager`: query entry point — serves `getWossPressure`/`getWossTimeArr`, caches simulators, consults/writes the result DB, parallelizes.
- `Woss`: the per-link channel simulator — fetches the environment, runs the simulator, extracts results.
- `ResReader` family: parses the simulator result files into `TimeArr`/`Pressure`.
- `WossDbManager`: environmental/result data gateway (see the [databases page](woss_db/README.md)).
- `TransducerHandler`: named transducer registry (see the [definitions page](woss_def/README.md)).

## WossController

`woss::WossController` is the composition root: a singleton (`woss::SWossController::instance()`) holding shared pointers to every primary component. It wires everything and brings the library up via `initialize()`.

| Component | Required? | Role |
|---|---|---|
| Bathymetry DB creator | optional | produces the bathymetry database |
| Sediment DB creator | optional | produces the sediment database |
| SSP DB creator | optional | produces the SSP database |
| Pressure-result DB creator | optional | produces the pressure-result database |
| TimeArr-result DB creator | optional | produces the time-arrival result database |
| `woss::WossCreator` | required | simulator factory |
| `woss::WossDbManager` | required | environmental/result data gateway |
| `woss::WossManager` | required | query entry point |
| `woss::TransducerHandler` | required | transducer registry |

Fluent setters: `setBathymetryDbCreator`, `setSedimentDbCreator`, `setSSPDbCreator`, `setPressureDbCreator`, `setTimeArrDbCreator`, `setWossCreator`, `setWossDbManager`, `setWossManager`, `setTransducerHandler`, `setDebug` — each returns `*this`. The getters assert that `initialize()` has run.

`initialize()` is idempotent. It creates the databases from the registered creators and installs them into the `WossDbManager`; cross-wires creator ↔ database manager ↔ transducer handler ↔ manager; a DB-aware manager receives the result DB.

Tcl side: the `WOSS/Controller` class (see the [woss_phy page](../woss_phy/README.md)).

Variable lifecycle:
- Databases are created by the controller (from the creators) and owned by the `WossDbManager`.
- `Woss` objects are owned by the manager's cache.
- Computed results are inserted into the result databases.
- Transducer data is owned by the ns-miracle Tcl object table.

## WossCreator

`woss::WossCreator` is the factory for `Woss` objects: `createWoss(tx, rx, start_frequency, end_frequency)` [Hz]. The concrete creator (`woss::BellhopCreator`) builds the Bellhop simulator with the per-link configuration.

Per-location configuration (each setter has a per-(tx, rx) and an all-locations overload — `ALL_LOCATIONS` is the global default, held in the `WossCreatorContainer` maps): `setFrequencyStep`, `setEvolutionTimeQuantum`, `setTotalRuns`, `setSimTime`, `setWrkDirPath`, `setCleanWorkDir`; debug flags `setDebug`/`setWossDebug`. `setWossDbManager`/`setTransducerHandler` are wired by the controller during `initialize()`.

The `woss::BellhopCreator` 3D geometry parameters are documented in [doc/BELLHOP.md](../doc/BELLHOP.md).

## WossManager

`woss::WossManager` is the query entry point. Queries: `getWossPressure`/`getWossTimeArr` — single-pair (`CoordZ` tx/rx, start/end frequency [Hz], `Time`) pure virtual + `double time_value` overloads + `CoordZPairVect` vector overloads. Frequency-band rule: `f0 == f1` → single frequency; otherwise the result sums over the Woss frequency grid across [f0, f1]. Window-averaging flags: `setTimeArrAvgFlag`/`setPressureAvgFlag` (default = point extraction at the queried receiver depth/range). Also: `setTimeEvolutionActiveFlag`, `setDebugFlag`, `setWossCreator`; `getWoss`/`eraseActiveWoss`/`reset`/`timeEvolve`.

### WossManagerResDb — DB-first caching

`woss::WossManagerResDb` queries the result DB before touching a simulator; on miss: simulate → `insertTimeArr`/`insertPressure` → return. Result caching is opt-in via the manager type (a plain `WossManager` never touches result DBs); not-valid sentinels force the simulation path when no DB is configured.

### WossManagerResDbMT — parallelism

`woss::WossManagerResDbMT` parallelizes at the pair level (never inside a single simulation). Hard cap `MAX_TOTAL_THREADS = 32`; `setConcurrentThreads(n)`: 0 → max, else min(max, n). Execution modes: `std::async` waves (default) vs persistent `ThreadPool` (`setUseThreadPoolFlag(true)`). Oversubscription guidance: see [doc/MULTITHREAD.md](../doc/MULTITHREAD.md).

### WossManagerSimple — the Woss cache

`woss::WossManagerSimple<WMResDb>` (template extension, default `WossManagerResDb`) adds the per-(tx, rx) Woss cache: `getWoss` returns the cached simulator or creates one via the creator. `setSpaceSampling(radius [m])`: positions within the radius of a cached transmitter reuse the same Woss (memory control in mobility scenarios). NO eviction policy — extend the class for memory management (per its own class docs). `eraseActiveWoss`/`reset`/`timeEvolve` propagate to the cached Woss objects.

## Woss — the simulator contract

`woss::Woss` is the per-(tx, rx, frequency-band) channel simulator.

Lifecycle: `initialize()` (fetches the environment from the `WossDbManager`), `run()` (executes the simulator), `timeEvolve(const Time&)` (returns "has to run": quantum < 0 disabled → run only if never run; 0 → re-run on every time change; > 0 → re-run when |Δt| ≥ quantum; on re-run `initialize()` re-fetches the environment and evolves the altimetry), `isValid()`.

Result extraction: `getPressure`/`getTimeArr` (point reads at (tx_depth, rx_depth, rx_range)) + `getAvgPressure`/`getAvgTimeArr` (receiver-window averages) + 3D θ overloads (point reads at a bearing); explicit Pressure ⇄ TimeArr conversions.

Configuration (fluent): `setTxCoordZ`/`setRxCoordZ`, `setFrequencies(FreqSet)`, `setTotalRuns`, `setStartTime`/`setEndTime`, `setEvolutionTimeQuantum`, `setWorkDirPath`, `setCleanWorkDir`, `setWossDbManager`, `setDebug`; `isRunning()`.

Work directory: per-run simulator file tree under `work_dir_path`; the clean flag removes it after the run. Simulation internals (environmental profiles, Bellhop execution, file writing/parsing) are documented in [doc/BELLHOP.md](../doc/BELLHOP.md).

## Result readers

The `woss::ResReader` abstract interface reads simulator result files: `readPressure`/`readTimeArr`/`readAvgPressure`/`readAvgTimeArr` (2D signatures) + θ overloads (3D point reads); averages over the receiver range-depth box.

| Reader | Format |
|---|---|
| `woss::ArrAscResReader` | ASCII `.arr` |
| `woss::ArrBinResReader` | binary `.arr` |
| `woss::ShdResReader` | binary `.shd` |

3D semantics: 2D-signature point reads AVERAGE over the bearing slices; per-θ overloads are point reads at a bearing. SHD carries no time-delay information → `readTimeArr` constructs a single-tap TimeArr converted from a Pressure; `readAvgTimeArr` is built on the box-average Pressure. Queries snap to the nearest grid cell. The `.arr` syntax variants (SYNTAX_0/1/2) are handled transparently.

## End-to-end example

Startup and wiring — create the components, then wire them through the controller:

```cpp
auto woss_creator = std::make_shared<woss::BellhopCreator>();
auto db_manager   = std::make_shared<woss::WossDbManager>();
auto manager      = std::make_shared<woss::WossManagerSimple<woss::WossManagerResDb>>();
auto transducers  = std::make_shared<woss::TransducerHandler>();

woss::SWossController::instance()
    .setWossDbManager(db_manager)
    .setWossCreator(woss_creator)
    .setWossManager(manager)
    .setTransducerHandler(transducers)
    // optional: environmental and result DB creators
    // .setSSPDbCreator(ssp_creator)
    .initialize();
```

Query the manager:

```cpp
woss::CoordZ tx(42.59, 10.125, 60.0);   // lat [dec degrees], lon [dec degrees], depth [m]
woss::CoordZ rx(42.60, 10.135, 5.0);
woss::Time  t(15, 6, 2026, 10, 30, 0);  // simulation time

auto time_arr = manager->getWossTimeArr(tx, rx, 1500.0, 1500.0, t);  // unique_ptr<TimeArr>
auto pressure = manager->getWossPressure(tx, rx, 1500.0, 1500.0, t); // unique_ptr<Pressure>
// For many pairs, use the CoordZPairVect vector overload instead.
```

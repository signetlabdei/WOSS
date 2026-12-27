# WOSS Definition classes
<a name="definition-classes"></a>

The `woss_def` component defines the value types and containers used throughout WOSS: spatial coordinates and locations, time and random generators, signal and channel-impulse-response types (`Pressure`, `TimeArr`), environmental-data types (`SSP`, `Sediment`), the definition-handler prototype registry and the transducer registry. The complete API reference lives in the doxygen headers of this directory; this page gives the user-level overview of each class family. 

## Geometry and location

`woss::Coord` is a surface coordinate: latitude/longitude [dec degrees]. A default-constructed coordinate is invalid (`COORD_NOT_SET_VALUE = -2000.0`); `isValid()` checks that the latitude lies within ±90 [dec degrees] and the longitude within ±180 [dec degrees]. `setLatitude`/`setLongitude` refresh the Marsden-square bookkeeping automatically; the Marsden getters are `getMarsdenSquare()`, `getMarsdenOneDegreeSquare()`, `getMarsdenCoord()`.

The distance/bearing library (great-circle geometry on the mean Earth radius `EARTH_RADIUS = 6371000.0 [m]`; `EARTH_SEMIMAJOR_AXIS = 6378137.0 [m]`):

| Method | Unit | Behaviour |
|---|---|---|
| `getInitialBearing(destination)` / `getFinalBearing(destination)` | [rad] | initial/final great-circle bearing |
| `getGreatCircleDistance(destination, depth = 0)` | [m] | great-circle distance (haversine) |
| `getCoordFromBearing(destination, bearing, distance, depth)` | [m] | coordinate at the given bearing/distance from `destination` |

UTM helpers: `isValidUtmZoneChar(c)` (C..X excluding I/O) and `getCoordFromUtmWgs84(easting, northing, utm_zone_number, utm_zone_char)` [m] — an invalid zone char logs a warning and execution continues.

`woss::CoordZ` inherits `Coord` and adds `depth` [m]: `isValid()` = Coord valid && depth ≥ 0 (`COORDZ_MIN_DEPTH = 0.0`); `getCartDistance(coords, type = COORDZ_SPHERE)` [m] and `getCartX`/`getCartY`/`getCartZ(type)` [m] support the spheroid models `COORDZ_SPHERE` (default), `COORDZ_GRS80`, `COORDZ_WGS84`.

`woss::Location` is a `CoordZ` plus vertical/horizontal orientation [dec degrees], a bearing and an equivalence comparison distance (default `LOCATION_COMPARISON_DISTANCE = 0.0 [m]`). It is the position-of-a-moving-entity wrapper carrying the transducer orientation (the ns-2 `WossPosition`/`WossWpPosition` classes build on it — see the Transducers section below). `isValid()` delegates to the stored CoordZ; `isEquivalentTo(coordz)` returns true when the cartesian distance is ≤ the comparison distance (false for invalid input); setters: `setLocation`, `setLatitude`, `setLongitude`, `setDepth`, `setVerticalOrientation`, `setHorizontalOrientation`. Behaviour note: `setDepth(depth)` stores `std::abs(depth)` — negative depths are folded to positive.

`woss::UtmWgs84` holds a UTM zone (int) + easting/northing [m]: `isValid()`, `getZone()`, `getEasting()`, `getNorthing()`, static `getUtmWgs84FromCoord(coords)`.

`woss::CoordComparator` is the map-ordering functor used by the framework: exact ordering, or distance-based equivalence when a space sampling is configured.

```cpp
woss::CoordZ tx(42.59, 10.125, 60.0);   // lat [dec degrees], lon [dec degrees], depth [m]
woss::CoordZ rx(42.60, 10.135, 5.0);
if (tx.isValid() && rx.isValid()) {
    double distance = tx.getGreatCircleDistance(rx);        // [m]
    double bearing  = tx.getInitialBearing(rx);             // [rad]
}
woss::Location loc(tx);
loc.setVerticalOrientation(0.0);       // [dec degrees]
loc.setHorizontalOrientation(90.0);     // [dec degrees]
```

## Time and random generators

`woss::Time` is a calendar date-time value. The default constructor yields the current wall-clock time; the parameterised constructor is `Time(day, month, year, hours = 0, mins = 0, seconds = 1)` with day 1-31, month 1-12, year ≥ 1900 (all range-asserted). The setters `setMonth`/`setDay`/`setYear`/`setHours`/`setMinutes`/`setSeconds` are chainable (each returns `*this`) and range-asserted; `setMonth` takes a 1-based month. Getters: `getMonth`/`getDay`/`getHours`/`getYear`/`getMinutes`/`getSeconds`. Behaviour note (basis asymmetry): `getMonth()` returns the 0-based month (0-11) and `getYear()` returns the years since 1900, while the constructor and the setters take a 1-based month and a 1900-based year. `isValid()` ⇔ the epoch seconds differ from `TIME_NOT_SET_VALUE` (`LONG_MIN`); conversion to `time_t` (epoch seconds [s]) is provided; `Time ± time_t` → Time and `Time - Time` → [s]; the full comparison-operator set is available; stream output uses the `asctime` format.

`woss::SimTime` is a struct pair `start_time`/`end_time` (both `Time`) describing a simulation window; the constructor defaults both to `Time()`.

`woss::TimeReference` is the abstract simulation-clock interface: pure virtual `getTimeReference()` [s] + `clone()`. Concrete implementations import the host network simulator's clock (ns-2/ns-3); implementations are registered through the definition handler (see the Definition handler section below).

`woss::RandomGenerator` is the seeded pseudo-random source powering the `SSP`/`Altimetry` randomization features: `RandomGenerator(int seed = 0)`; `initialize()` seeds the generator once; `isValid()` ⇔ initialized; `getRand()` → [0,1]; `getRandInt()`. Behaviour note: calling the getters on an uninitialized generator logs an error and terminates the process — initialize before use. The underlying stream is global: instances share one sequence, so a given seed yields reproducible results across the library; the generator is not thread-safe.

```cpp
woss::Time t(15, 6, 2026, 10, 30, 0);  // day, month (1-based), year, hours, mins, seconds
t.setHours(11);                        // chainable setter
int month = t.getMonth();              // 0-based basis: 5 = June

woss::RandomGenerator rng(1);          // seed
rng.initialize();                      // seeds once — required before the getters
double u = rng.getRand();              // [0, 1]
```

## Pressure and TimeArr

`woss::Pressure` is a complex attenuated acoustic pressure (`std::complex<double>`); the value is adimensional — it is interpreted together with the transmitted pressure. Constructors: `(real = 0.0, imag = 0.0)`, `(const std::complex<double>&)` and `explicit (const TimeArr&)` = coherent sum of all taps (or the not-valid sentinel when the source is invalid). `isValid()` ⇔ value ≠ not-valid sentinel `(HUGE_VAL, HUGE_VAL)` (built by `createNotValid()`). Accessors: `real()`, `imag()`, `abs()`, `phase()` [rad], `sqrt()`, `clear()`. `getTxLossDb()` [dB re µPa] = −20·log10(abs), with sentinel guards (a static overload taking a raw complex value is available too). `checkAttenuation(distance [m], frequency [Hz])`: when abs > 1 it replaces the value with the Thorpe-absorption amplitude at the same phase. The full arithmetic + comparison operator set is available; stream output prints the value and the transmission loss [dB]. Mutual explicit conversions with `TimeArr`: a `Pressure` sums a `TimeArr`'s taps; a `TimeArr` stores a `Pressure` under one delay.

`woss::TimeArr` is the channel power-delay profile: an ordered map from quantized delays [s] to complex pressures (`TimeArrMap`; keys are quantized through the library's precision-aware double, default `TIMEARR_CUSTOM_DELAY_PRECISION = 1.0e-7 [s]`).

| Method | Behaviour |
|---|---|
| `insertValue(delay [s], Pressure)` | REPLACES any existing tap at that delay |
| `sumValue(delay [s], Pressure)` | ACCUMULATES onto any existing tap at that delay |
| `findValue(delay)` / `eraseValue(delay)` | lookup / removal by delay key |
| `coherentSumSample(time_delay [s])` / `incoherentSumSample(time_delay [s])` | re-bin the taps into windows of the given size |
| `crop(time_start [s], time_end [s])` | returns the taps within [start, end) |
| `setDelayPrecision(precision)` | re-quantizes every key (on a collision the last value wins) |
| `getMaxDelayValue()` / `getMinDelayValue()` [s] | extreme delays (require a non-empty profile) |
| `at(int)` | bounds-checked access |

`explicit TimeArr(const Pressure&, delay = TIMEARR_PRESSURE_CONVERSION_DELAY)` builds a single-tap profile (default delay key `-INT_MAX`). Conversion to `std::complex<double>` = coherent sum of all taps. Validity: false when the profile is empty OR when the tap keyed 0.0 is the not-valid sentinel. `size()`, `empty()`, `clear()` and the standard iterators are available.

```cpp
woss::TimeArr ta;                                     // channel power-delay profile
ta.insertValue(0.0,    woss::Pressure(1.0, 0.0));     // delay [s]; replaces the tap at that delay
ta.insertValue(1.0e-6, woss::Pressure(0.5, 0.0));
auto windowed = ta.coherentSumSample(1.0e-6);         // taps re-binned into 1.0e-6 [s] windows
woss::Pressure p(ta);                                 // coherent sum of all taps
double tx_loss = p.getTxLossDb();                     // [dB re µPa]
```

## Sound speed profile (SSP)

`woss::SSP` is a sound-speed profile [m/s] indexed by depth [m], plus auxiliary temperature/salinity/pressure maps (required by the transform/randomize features). The sound-speed equation of state is `SSPEqType`: `SSP_EQ_TEOS_10_EXACT` (default), `SSP_EQ_TEOS_10`, `SSP_EQ_CHEN_MILLERO`. Validity: a non-empty profile whose sound-speed minimum is ≥ 1400.0 [m/s] and maximum ≤ 1700.0 [m/s] (`SSP_MIN_ALLOWED_VALUE`/`SSP_MAX_ALLOWED_VALUE`).

Operations: `transform(coordinates, new_min_depth = -HUGE_VAL, ...)`; `truncate(max_depth [m])` (returns a not-valid SSP when the profile cannot be truncated); `randomize(ratio)` / `fullRandomize(ratio)` (perturb via the registered `RandomGenerator`; `isRandomizable()` requires the temperature/salinity/pressure maps); `import(std::istream&)` / `write(std::ostream&)`; `setDepthPrecision(precision)`; bounds-checked `at(int)`; `create(...)`/`clone()` factories. Behaviour note: the map-based constructors SWAP the caller's maps into the instance (the caller's map is left empty) and validate the result.

```cpp
woss::SSP ssp;
std::ifstream in("profile.txt");
ssp.import(in);                              // reads the profile from the stream
if (ssp.isValid()) {                         // non-empty && within [1400, 1700] [m/s]
    auto truncated = ssp.truncate(1000.0);   // new SSP keeping depths ≤ 1000.0 [m]
}
```

## Sediments

`woss::Sediment` is the geo-acoustic characterisation: a type name plus its parameters — compressional wave velocity vel_c [m/s], shear wave velocity vel_s [m/s], density [g/cm3], compressional attenuation att_c [db/wavelength], shear attenuation att_s [db/wavelength], bottom depth [m]. A default-constructed sediment carries `SEDIMENT_NOT_SET_VALUE` (−10000.0) in its numeric members; parameter accessors (`getVelocityC()`, `getDensity()`, ...); `create(...)`/`clone()` factories.

The concrete subclasses (verified values):

| Class | Type string | vel_c [m/s] | vel_s [m/s] | density [g/cm3] | att_c [db/wavelength] | att_s [db/wavelength] |
|---|---|---|---|---|---|---|
| `SedimentGravel` | "GRAVEL" | 1800.0 | 180.0 | 2.0 | 0.6 | 1.5 |
| `SedimentSand` | "SAND" | 1650.0 | 110.0 | 1.9 | 0.8 | 2.5 |
| `SedimentSilt` | "SILT" | 1575.0 | 80.0 | 1.7 | 1.0 | 1.5 |
| `SedimentClay` | "CLAY" | 1510.0 | 95.0 | 1.51 | 0.17 | 1.0 |
| `SedimentOoze` | "OOZE" | 1560.0 | 95.0 | 1.6 | 0.2 | 0 |
| `SedimentMud` | "MUD" | 1540.0 | 70.0 | 1.6 | 0.8 | 1.3 |
| `SedimentRocks` | "CHALK" | 2400.0 | 1000.0 | 2.2 | 0.1 | 0.2 |
| `SedimentOrganic` | "ORGANIC" | 0 | 0 | 0 | 0 | 0 |
| `SedimentNodules` | "LIMESTONE" | 3000.0 | 1500.0 | 2.4 | 0.1 | 0.2 |
| `SedimentHardBottom` | "HARD_BOTTOM" | 5250.0 | 2500.0 | 3.5 | 0.1 | 0.2 |
| `SedimentAir` | "AIR" | 343.0 | 0.0 | 0.0012 | 0.0 | 0.0 |
| `SedimentIceSeaWater` | "ICE_SEA_WATER" | 3500.0 | 1750.0 | 0.9 | 0.25 | 0.7 |
| `SedimentIceFreshWater` | "ICE_FRESH_WATER" | 3840.0 | 1800.0 | 0.917 | 0.1 | 0.2 |

Divergence notes: `SedimentRocks` carries the type string "CHALK"; `SedimentNodules` carries "LIMESTONE"; `SedimentOrganic` is an all-zero placeholder. Several subclasses take a bottom-depth constructor argument and refine the shear velocity for depth.

`woss::SedimentReqType` distinguishes bottom vs sea-surface (top) sediment requests consumed by the database manager: `SEDIMENT_REQ_TYPE_BOTTOM` (0, default) / `SEDIMENT_REQ_TYPE_TOP` (1). The DECK41 lithology → class mapping lives in the "DECK41 geoacoustic parameters" section of the [databases page](../woss_db/README.md).

```cpp
woss::SedimentClay clay;                 // default "CLAY" geo-acoustic parameters
double vel_c   = clay.getVelocityC();    // [m/s]
double density = clay.getDensity();      // [g/cm3]
```

## Altimetry models
<a name="altimetry-models"></a>

WOSS allows the user to create and simulate sea wave models. The altimetry framework supports time evolution.

### Flat Model

The basic model is the Flat Altimetry model: it represents a flat sea surface. 

### Bretschneider Model

The Bretschneider Altimetry class implements the Bretschneider (ITTC two parameters) wave spectrum _[1]_.

Its input parameters are:
- _characteristic wave height [m] - ***H*** -_
- _wave period [s] - ***T*** -_

Additional parameters are:
- _range [m]_
- _range steps_
- _scenario depth [m]_

The latter are automatically set by the WOSS framework.

#### Examples:

![Example of a Bretschneider spectrum with T=1 and H=1](../../doc/imgs/altimetry_bret_T1.png "Example of a Bretschneider spectrum with T=1 and H=1")

### References:

1. G. J. Komen et al.,  _Dynamics and modeling of ocean waves._ Cambridge University Press, 1994.


## Time evolution modeling
<a name="time-evolution-modeling"></a>

Time evolution is supported by the following object/classes:
- woss::Woss - controls its evolution by querying a new SSP for the new time evolution quantum and by asking its woss::Altimetry to evolve.
- woss::Altimetry - performs an evolution of its mathematical model.
- woss::AltimBretschneider - generates a new realization of its statistical process.

Each class supports an independent time evolution quantum, measured in seconds, and the enabling/disabling of the feature, for the maximum flexibility.

The framework controls the time evolution through the following classes:
- woss::WossManager - the class now supports queries for a specific woss::Time object or for a specific number of seconds after the start of the simulation (woss::SimTime).
- woss::WossController - for each pair of tx-rx woss::Location the user can set a different woss::SimTime object. 
- woss::WossDbManager, woss::WossDb - all databases now supports queries for a specific woss::Time object
- woss::CustomDataTimeContainer - A new template for custom db data has been introduced to properly support time evolution. 
This is best used for time dependent custom SSP data, as each returned value is a linear interpolation of the SSP related to the two closest Time values.

For a clarifying example please check out the related tcl file in ***./samples/*** directory.


## Definition handler

`woss::DefHandler` / `woss::SDefHandler` is the prototype registry: one prototype object per definition hierarchy. It lets users plug custom derived classes in at run time without touching framework code (the "plugging-in" capability referenced by the main page).

The nine registered hierarchies: SSP, Sediment, TimeArr, Pressure, RandomGenerator, TimeReference, Transducer, Location, Altimetry.

API:
- Setters `setSSP`/`setSediment`/`setTimeArr`/`setPressure`/`setRandGenerator`/`setTimeReference`/`setTransducer`/`setLocation`/`setAltimetry(std::unique_ptr<...>)` — ownership of the prototype is transferred into the registry.
- Variadic factories `createSSP`/`createSediment`/`createTimeArr`/`createPressure`/`createTransducer`/`createAltimetry`/`createLocation(args...)` — build an instance of the registered prototype with the given constructor arguments.
- Array factories `createPressureArray`/`createTimeArrArray`.
- Delegating accessors `getRand()`/`getRandInt()`/`getTimeReference()`.

Behaviour note: the factories require a registered prototype (an unregistered use is a programmer error, asserted in debug builds); registration happens during framework initialisation (controller wiring) in all shipped configurations.

Accessor: `woss::SDefHandler::instance()` — the library-wide singleton (`Singleton<DefHandler>` typedef).

```cpp
woss::SDefHandler::instance().setAltimetry(std::make_unique<MyAltimetry>());
auto a = woss::SDefHandler::instance().createAltimetry();   // instance of the registered prototype
```

## Validity and sentinel values

Sentinel constants (user-facing subset):

| Constant | Value | Meaning |
|---|---|---|
| `COORD_NOT_SET_VALUE` | −2000.0 | default lat/lon → `Coord::isValid()` false |
| `TIME_NOT_SET_VALUE` | `LONG_MIN` | `Time::isValid()` false |
| `SEDIMENT_NOT_SET_VALUE` | −10000.0 | numeric members of a default `Sediment` |
| `TRANSDUCER_NOT_SET` | −1000 | default transducer field |
| `SSP_MIN_ALLOWED_VALUE` / `SSP_MAX_ALLOWED_VALUE` | 1400.0 / 1700.0 [m/s] | `SSP::isValid()` bounds |
| `TIMEARR_CUSTOM_DELAY_PRECISION` | 1.0e-7 [s] | default delay-key quantization |
| `TIMEARR_PRESSURE_CONVERSION_DELAY` | −`INT_MAX` [s] | delay key of a `TimeArr` built from a bare `Pressure` |
| Pressure not-valid sentinel | (`HUGE_VAL`, `HUGE_VAL`) | `Pressure::isValid()` false |
| TimeArr not-valid sentinel | tap keyed 0.0 = (`HUGE_VAL`, `HUGE_VAL`) | `TimeArr::isValid()` false |

Per-class validity rules:
- `Coord`: lat/lon within ±90/±180 [dec degrees].
- `CoordZ`: Coord valid && depth ≥ 0 [m].
- `Location`: delegates to the stored CoordZ.
- `Time`: epoch seconds ≠ sentinel.
- `Pressure`: value ≠ not-valid sentinel.
- `TimeArr`: non-empty && tap keyed 0.0 ≠ not-valid sentinel.
- `SSP`: non-empty && min/max within [1400, 1700] [m/s].
- `Altimetry`: non-empty altimetry map.
- `TransducerHandler::getValue`: returns an invalid `Transducer` for unknown names.

# Underwater Acoustic Transducers
<a name="underwater-acoustic-transducers"></a>

> **DISCLAIMER**  
> Federico Guerra and SIGNET lab do not endorse or recommend
> the use of any of the transducer listed below. \n
> The copyright and property of each transducer design is retained by the respective owners. \n
> The specifications of each transducer have been inferred from
> the transducer data sheets courtesy of the respective owners. \n
> The list below is to be taken as a best-effort list, meaning that data has been
> taken from publicly available documents, at the programmer's
> discretion. \n
> This list is NOT final and will undergo continuous changes, 
> aimed at providing support for an increasing number of transducers in WOSS. \n
> If you would like any specific, not currently
> supported transducer to be included in WOSS, please feel free to
> contribute by sending transducer data (in the format mentioned below)
> to WOSS@guerra-tlc.com.

## Technical description

WOSS accurately simulates power consumption, Sound Pressure Level (SPL) output,
and vertical beam pattern of real acoustic transducers. 

Transducers can be imported into simulation, and their beam pattern can be rotated or modified with an additive and a multiplicative constant to better suit the user needs.

Furthermore, woss::Location, WossPosition and WossWpPosition support simulation of dynamic orientation of the associated transducer to better simulate how AUV movements impact on transmission.

See woss::Location, WossPosition, WossWpPosition

Finally UwMPhyBpskTransducer and WossMPhyBpsk now supports array of transducers to permit spectral optimizations with realistic power computations and ray attenuation.

See Example with waypoints 

## Transducer file format (ASCII and binary)

The format of transducer .txt or .dat file can be changed by the user (extending the woss::Transducer class) and is the following (`format`, comments are inline and in _italics_):

`BT-25UF` _transducer's type name_  
`25000.0 10000.0 ` _resonance frequency, -3dB bandwidth around the resonance frequency_  
`338 0.1` _max input power [W], duty cycle in (0,1]_    
`1.0 1.0 1.0 1.0 ` _TVR precision [hz], OCV precision [hz], conductance precision [hz], beam pattern precision [dec degrees]_  
`5 ` _total number of TVR values_  
`10000.0   120 ` _frequency [hz], TVR [dB re uPa/V @ 1m]_  
`23000.0   140 `  
`25000.0   140 `  
`38000.0   136 `  
`50000.0   135 `  
`4 ` _total number of OCV values_  
`10000.0   -197 ` _frequency [hz], OCV [dB re V/uPa]_  
`20000.0   -190 `  
`23000.0   -190 `  
`50000.0   -212 `  
`6 ` _total number of conductance values_  
`10000.0   10 ` _frequency [hz], conductance [uS]_  
`13000.0   180 `  
`23000.0   940 `  
`30000.0   410 `  
`40000.0   390 `  
`50000.0   590 `  
`14 ` _total number of angles in the vertical/horiz beam pattern_  
`-180  0 ` _angle between [-180, 180] in decimal degrees, [dB]_  
`-150 -1 ` _if the transducer has conical or != toroidal symmetry_  
`-120 -5 ` _the rotation axis has to lie on angle = 0 axis_  
`-105 -14 `  
`-75 -14 `  
`-60 -5 `  
`-30 -1 `  
`  0  0 `  
` 30 -2 `  
` 60 -4 `  
` 90 -5 `  
`120 -4 `  
`150 -2 `  
`180  0 `  

## Transducer handler

`woss::TransducerHandler` is the named registry: type name → imported `Transducer` (the ASCII/binary file format is documented in the preceding section).

| Method | Return | Behaviour |
|---|---|---|
| `importValueAscii(type_name, file_name)` / `importValueBinary(type_name, file_name)` | bool | parse the file and register it under the type name |
| `getValue(name)` | `std::unique_ptr<Transducer>` | an INVALID instance (`isValid()` false) for unknown names |
| `writeValueAscii(type_name, file_name)` / `writeValueBinary(type_name, file_name)` | bool | export a registered transducer |

Tcl side: the `WOSS/Definitions/TransducerHandler` class (see the [woss_phy page](../../woss_phy/README.md)); shipped usage example: [samples/test_aloha_no_dbs_waypoints.tcl](../../samples/test_aloha_no_dbs_waypoints.tcl) imports "ITC-3001".

```cpp
woss::TransducerHandler handler;
handler.importValueAscii("ITC-3001", "<path>/transducers/ITC/ITC-ITC-3001-17.5kHz.txt");
auto known   = handler.getValue("ITC-3001");    // valid instance
auto unknown = handler.getValue("UNKNOWN");     // invalid instance (isValid() false)
```

## Transducer's list

These are the currently available transducers in WOSS (in alphabetical order).

## BTech Acoustics, LLC

### BT-1RCL @ 28 kHz

#### Datasheet:

<a href="http://acomms.whoi.edu/documents/211001-SPC%20WH-BT-1%20Datasheet.pdf">Datasheet</a>

#### SPL:

![BTech BT-1RCL SPL](../../doc/imgs/bezier_BT_1RCL.png "BTech BT-1RCL SPL")

#### Vertical beam pattern:

![BTech BT-1RCL @ 20 kHz](../../doc/imgs/BTech_BT_1RCL_20kHz.png "BTech BT-1RCL @ 20 kHz")

![BTech BT-1RCL @ 25 kHz](../../doc/imgs/BTech_BT_1RCL_25kHz.png "BTech BT-1RCL @ 25 kHz")

![BTech BT-1RCL @ 30 kHz](../../doc/imgs/BTech_BT_1RCL_30kHz.png "BTech BT-1RCL @ 30 kHz")

### BT-2RCL @ 28 kHz

#### Datasheet:

<a href="http://acomms.whoi.edu/documents/211001-SPC%20WH-BT-1%20Datasheet.pdf">Datasheet</a>

#### SPL:

![BTech BT-2RCL SPL](../../doc/imgs/bezier_BT_2RCL.png "BTech BT-2RCL SPL")

#### Vertical beam pattern:

![BTech BT-2RCL @ 20 kHz](../../doc/imgs/BTech_BT_2RCL_20kHz.png "BTech BT-2RCL @ 20 kHz")

![BTech BT-2RCL @ 25 kHz](../../doc/imgs/BTech_BT_2RCL_25kHz.png "BTech BT-2RCL @ 25 kHz")

![BTech BT-2RCL @ 30 kHz](../../doc/imgs/BTech_BT_2RCL_30kHz.png "BTech BT-2RCL @ 30 kHz")


### BT-25UF @ 25 kHz

#### Datasheet:

<a href="http://acomms.whoi.edu/documents/211006-SPC%20BT25-UF%2025kHz%20Feed%20Through%20Transducer.pdf">Datasheet</a>

#### SPL:

![BTech BT-25UF SPL](../../doc/imgs/bezier_BT_25UF.png "BTech BT-25UF SPL")

#### Vertical beam pattern:

![BTech BT-25UF @ 20 kHz](../../doc/imgs/BTech_BT_25UF_20kHz.png "BTech BT-25UF @ 20 kHz")

![BTech BT-25UF @ 25 kHz](../../doc/imgs/BTech_BT_25UF_25kHz.png "BTech BT-25UF @ 25 kHz")

![BTech BT-25UF @ 30 kHz](../../doc/imgs/BTech_BT_25UF_30kHz.png "BTech BT-25UF @ 30 kHz")

## ITC

### ITC-2003 @ 5,9.5 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/2003.pdf">Datasheet</a>

#### SPL:

![ITC ITC-2003 SPL](../../doc/imgs/bezier_ITC_2003.png "ITC ITC-2003 SPL")

#### Vertical beam pattern:

![ITC ITC-2003 @ 5 kHz](../../doc/imgs/ITC_ITC_2003_5kHz.png "ITC ITC-2003 @ 5 kHz")


### ITC-2010 @ 1,2.5 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/2010.pdf">Datasheet</a>

#### SPL:

![ITC ITC-2010 SPL](../../doc/imgs/bezier_ITC_2010.png "ITC ITC-2010 SPL")

#### Vertical beam pattern:

![ITC ITC-2010 @ 2 kHz](../../doc/imgs/ITC_ITC_2010_2kHz.png "ITC ITC-2010 @ 2 kHz")


### ITC-2015 @ 1.8,2.8 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/2015.pdf">Datasheet</a>

#### SPL:

![ITC ITC-2015 SPL](../../doc/imgs/bezier_ITC_2015.png "ITC ITC-2015 SPL")

#### Vertical beam pattern:

![ITC ITC-2015 @ 2 kHz](../../doc/imgs/ITC_ITC_2015_2kHz.png "ITC ITC-2015 @ 2 kHz")


### ITC-2044 @ 8,14 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/2044.pdf">Datasheet</a>

#### SPL:

![ITC ITC-2044 SPL](../../doc/imgs/bezier_ITC_2044.png "ITC ITC-2044 SPL")

#### Vertical beam pattern:

![ITC ITC-2044 @ 10 kHz](../../doc/imgs/ITC_ITC_2044_10kHz.png "ITC ITC-2044 @ 10 kHz")


### ITC-2062 @ .44,1.4 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/2062.pdf">Datasheet</a>

#### SPL:

![ITC ITC-2062 SPL](../../doc/imgs/bezier_ITC_2062.png "ITC ITC-2062 SPL")

#### Vertical beam pattern:

![ITC ITC-2062 @ 0.44 kHz](../../doc/imgs/ITC_ITC_2062_0.44kHz.png "ITC ITC-2062 @ 0.44 kHz")


### ITC-3001 @ 17.5 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/3001.pdf">Datasheet</a>

#### SPL:

![ITC ITC-3001 SPL](../../doc/imgs/bezier_ITC_3001.png "ITC ITC-3001 SPL")

#### Vertical beam pattern:

![ITC ITC-3001 @ 17.5 kHz](../../doc/imgs/ITC_ITC_3001_17.5kHz.png "ITC ITC-3001 @ 17.5 kHz")


### ITC-3013 @ 12.5 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/3013.pdf">Datasheet</a>

#### SPL:

![ITC ITC-3013 SPL](../../doc/imgs/bezier_ITC_3013.png "ITC ITC-3013 SPL")

#### Vertical beam pattern:

![ITC ITC-3013 @ 10 kHz](../../doc/imgs/ITC_ITC_3013_10kHz.png "ITC ITC-3013 @ 10 kHz")


### ITC-3148 @ 12.5 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/3148.pdf">Datasheet</a>

#### SPL:

![ITC ITC-3148 SPL](../../doc/imgs/bezier_ITC_3148.png "ITC ITC-3148 SPL")

#### Vertical beam pattern:

![ITC ITC-3148 @ 8 kHz](../../doc/imgs/ITC_ITC_3148_8kHz.png "ITC ITC-3148 @ 8 kHz")


### ITC-3167 @ 11 kHz

#### Datasheet:

<a href="http://www.itc-transducers.com/pdf/3167.pdf">Datasheet</a>

#### SPL:

![ITC ITC-3167 SPL](../../doc/imgs/bezier_ITC_3167.png "ITC ITC-3167 SPL")

#### Vertical beam pattern:

![ITC ITC-3167 @ 10 kHz](../../doc/imgs/ITC_ITC_3167_10kHz.png "ITC ITC-3167 @ 10 kHz")

## ITT

### SB31CT @ 10 kHz

#### Datasheet:

<a href="http://uss.es.itt.com/as/docs/Acoustic%20Tranducer%20Model%20SB31CT%20-%20Deep%20Submergence%20General%20Purpose%20Transducer.pdf">Datasheet</a>

#### SPL:

![ITT SB31CT SPL](../../doc/imgs/bezier_ITT_SB31CT.png "ITT SB31CT SPL")

#### Vertical beam pattern:

![ITT SB31CT @ 10 kHz](../../doc/imgs/ITT_SB31CT_10kHz.png "ITT SB31CT @ 10 kHz")

## Neptune Sonar Limited

***NOTE:*** vertical beam patterns inferred from datasheets generic description. 
All Neptune transducers report only one value of conductance, SPL calculations could be inaccurate

### T54 @ 13 kHz

#### Datasheet:

<a href="http://www.neptune-sonar.co.uk/t54.asp">Datasheet</a>

#### SPL:

![Neptune T54 SPL](../../doc/imgs/bezier_Neptune_T54.png "Neptune T54 SPL")

#### Vertical beam pattern:

![Neptune T54 @ 13 kHz](../../doc/imgs/Neptune_T54_13kHz.png "Neptune T54 @ 13 kHz")

### T186 @ 17 kHz

#### Datasheet:

<a href="http://www.neptune-sonar.co.uk/t816.asp">Datasheet</a>

#### SPL:

![Neptune T186 SPL](../../doc/imgs/bezier_Neptune_T186.png "Neptune T186 SPL")

#### Vertical beam pattern:

![Neptune T186 @ 17 kHz](../../doc/imgs/Neptune_T186_17kHz.png "Neptune T186 @ 17 kHz")


### T204 @ 54 kHz

#### Datasheet:

<a href="http://www.neptune-sonar.co.uk/t204.asp">Datasheet</a>

#### SPL:

![Neptune T204 SPL](../../doc/imgs/bezier_Neptune_T204.png "Neptune T204 SPL")

#### Vertical beam pattern:

![Neptune T204 @ 54 kHz](../../doc/imgs/Neptune_T204_54kHz.png "Neptune T204 @ 54 kHz")


### T216 @ 58 kHz

#### Datasheet:

<a href="http://www.neptune-sonar.co.uk/t216.asp">Datasheet</a>

#### SPL:

![Neptune T216 SPL](../../doc/imgs/bezier_Neptune_T216.png "Neptune T216 SPL")

#### Vertical beam pattern:

![Neptune T216 @ 58 kHz](../../doc/imgs/Neptune_T216_58kHz.png "Neptune T216 @ 58 kHz")


### T217 @ 25 kHz

#### Datasheet:

<a href="http://www.neptune-sonar.co.uk/t217.asp">Datasheet</a>

#### SPL:

![Neptune T217 SPL](../../doc/imgs/bezier_Neptune_T217.png "Neptune T217 SPL")

#### Vertical beam pattern:

![Neptune T217 @ 25 kHz](../../doc/imgs/Neptune_T217_25kHz.png "Neptune T217 @ 25 kHz")

### T218 @ 22 kHz

#### Datasheet:

<a href="http://www.neptune-sonar.co.uk/t218.asp">Datasheet</a>

#### SPL:

![Neptune T218 SPL](../../doc/imgs/bezier_Neptune_T218.png "Neptune T218 SPL")

#### Vertical beam pattern:

![Neptune T218 @ 22 kHz](../../doc/imgs/Neptune_T218_22kHz.png "Neptune T218 @ 22 kHz")


## RESON


### TC1026 @ 36 kHz

#### Datasheet:

<a href="http://www.reson.com/%5Cgraphics%5Cdesign%5CSpec%20sheets%5CTransducers/TC1026.pdf">Datasheet</a>

#### SPL:

![RESON TC1026 SPL](../../doc/imgs/bezier_RESON_TC1026.png "RESON TC1026 SPL")

#### Vertical beam pattern:

![RESON TC1026 @ 36 kHz](../../doc/imgs/RESON_TC1026_36kHz.png "RESON TC1026 @ 36 kHz")

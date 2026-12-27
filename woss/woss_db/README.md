# WOSS Databases description
<a name="databases-description"></a>
 
## Database architecture and access

`woss::WossDbManager` is the exclusive gateway to every environmental and result value: all queries go through it. It owns one database per behaviour interface — bathymetry, sediment, SSP, result TimeArr, result Pressure — installed via the fluent setters `setBathymetryDb`, `setSedimentDb`, `setSSPDb`, `setResTimeArrDb`, `setResPressureDb` (the controller installs them from their creators during `initialize()` — see the [main documentation page](../../doc/README.md)).

Storage technology is separated from data behaviour: a concrete database combines one technology class with one behaviour interface, and callers dispatch through the behaviour interface, agnostic to storage.

| Technology class | Storage |
|---|---|
| `woss::WossNetcdfDb` | NetCDF binary |
| `woss::WossTextualDb` | file-based, parsed at bring-up (ASCII text; the binary result DBs extend the textual ones) |

The five behaviour interfaces — `woss::WossBathymetryDb`, `woss::WossSedimentDb`, `woss::WossSSPDb`, `woss::WossResTimeArrDb`, `woss::WossResPressDb` — define what quantity is stored, independently of how it is stored (e.g. `woss::BathyGebcoDb` = NetCDF technology + bathymetry behaviour).

Access policy: every environmental getter checks the custom-data containers first, then falls back to the owned database; a custom miss returns a not-valid sentinel (empty `Sediment`/`SSP`, default `Bathymetry`). Results are write-through only: `insertTimeArr`/`insertPressure` store into the result databases (no custom override for results).

Lifecycle: databases are brought up in two phases by their creators (`openConnection()` then `finalizeConnection()`) and closed via the manager's `closeAllConnections()` at teardown.

The value types (`Sediment`, `SSP`, `Altimetry`, `TimeArr`, `Pressure`) are documented in the [definitions page](../woss_def/README.md); the Tcl wiring that installs the databases is documented in the [woss_phy page](../../woss_phy/README.md).

## GEBCO bathymetric NetCDF Database
 
Please refer to official GEBCO documentation for further info on this NetCDF file.
Supported datasets: 1D and 2D grids, years 2008, 2014, 2019, 2020, 2021, 2022, 2023, 2024, 2025, 2026.
Land points (positive raw grid values) are reported by the database query as the not-valid sentinel `HUGE_VAL` [m] — callers should treat them as "no bathymetry available".
see woss::BathyGebcoDb, woss::BathyGebcoDbCreator
 
## UTM CSV bathymetry database

`woss::BathyUtmCsvDb` is an ASCII/CSV bathymetry alternative to the NetCDF GEBCO database, for local/regional UTM-projected grids: the whole grid loads into memory. Technology `woss::WossTextualDb`, behaviour `woss::WossBathymetryDb`.

Query path: a `Coord` (lat/lon [dec degrees]) maps to UTM easting/northing indices → depth [m]. The land-approximation flag can clamp land points to the sea surface.

Configuration:

| Method | Unit | Behaviour |
|---|---|---|
| `setCSVSeparator(char)` | — | CSV separator character |
| `setDbSpacing(double)` | [m] | grid resolution |
| `setDbTotalValues(int nnorth, int neast)` | — | grid point counts |
| `setDbRangeEasting(double start, double end)` / `setDbRangeNorthing(double start, double end)` | [m] | easting/northing range |
| `setLandApproximationFlag(bool)` | — | clamp land points to the sea surface |

Creator: `woss::BathyUtmCsvDbCreator` (see the "Database creators" section below).

## World Ocean Atlas 2005 and 2009 SSP Databases
 
These databases contain monthly, seasonal and annual average of sound speed profiles, calculated with the TEOS-10 exact formula, and based on the depth, temperature and salinity provided by the World Ocean Atlas.
The available resolution is 1° x 1°. Data are provided at _standard depths_: 
 
<b>0, 10m, 20m, 30m, 50m, 75m, 100m, 125m, 150m, 200m, 250m, 300m, 400m, 500m, 600m, 700m, 800m,
900m, 1000m, 1100m, 1200m, 1300m, 1400m, 1500m, 1750m, 2000m, 2500m, 3000m,
3500m, 4000m, 4500m, 5000m, 5500m</b>

The NetCDF files have been generated with NetCDF classic and are compatible with NetCDF4 library.
Each NetCDF file has the following dimensions:
- _latitude_: 180 values, from 89.5° to -89.5°
- _longitude_: 360 values, from -179.5° to 179.5° 
- _depth_: 33 values (standard depths).

Each NetCDF file has the following variables description:
- _float ssp(latitude, longitude, depth)_;  
  ssp:units = "m/s";
- _float latitude(latitude)_;  
    latitude:units = "decimal degrees";
- _float longitude(longitude)_;  
    longitude:units = "decimal degrees";
- _short depth(depth)_;  
    depth:units = "m";

see `woss::SSP`, `woss::SspWoa2005Db`, `woss::SspWoa2005DbCreator`

## World Ocean Atlas 2001, 2013, 2018 and 2023 SSP Databases

These databases contain monthly, seasonal and annual average of sound speed profiles, calculated with the TEOS-10 exact formula, and based on the depth, temperature and salinity provided by the World Ocean Atlas.
 
The available resolution is 0.25° x 0.25°. Data are provided at _standard depths_:

<b>0, 10m, 20m, 30m, 50m, 75m, 100m, 125m, 150m, 200m, 250m, 300m, 400m, 500m, 600m, 700m, 800m,
900m, 1000m, 1100m, 1200m, 1300m, 1400m, 1500m, 1750m, 2000m, 2500m, 3000m,
3500m, 4000m, 4500m, 5000m, 5500m</b>

The databases require NetCDF4 + HDF5 support.
Each NetCDF4 file has the following dimensions: 
- _latitude_: 720 values, from -89.875° to 89.875°
- _longitude_: 1440 values, from -179.875° to 179.875° 
- _depth_: 33 values (standard depths).

Each NetCDF4 file has the following variables description:
- _float ssp(latitude, longitude, depth)_;  
  ssp:units = "m/s";
- _float latitude(latitude)_  
  latitude:units = "decimal degrees";
- _float longitude(longitude)_;  
  longitude:units = "decimal degrees";
- _short depth(depth)_;  
  depth:units = "m" ;

see `woss::SSP`, `woss::SspWoa2005Db`, `woss::SspWoa2005DbCreator`

## DECK41 Sediment NetCDF Database

The DECK41 collection contains surficial sediment descriptions for over 36,000 seafloor samples worldwide.
Data include collecting source, ship, cruise, sample id, latitude/longitude, date of collection, water depth, 
sampling device, dominant lithology, secondary lithology, and a brief description of the surficial sediment at the location.

The NetCDF files provided indexes the dominant and secondary lithology for geoacoustical purposes.  
These values are represented by an unsigned integer number between 0 and 11:
0. Coarser than sand
1. Sand
2. Silt
3. Clay
4. Ooze
5. Mud
6. Rocks, Rocks fragment
7. Organic material (shell, peat, wood, coral, etc.)
8. Nodules, slab or concretions (manganese, phosphate, iron, glauconite)
9. Hard bottom 
11. NO_VALUE

These values are collected in three different databases, and they come in different database format versions.
see `woss::Sediment`, `woss::SedimDeck41Db`, `woss::SedimDeck41DbCreator`

## DECK41 NetCDF database

This database contains all the valid DECK41 coordinates, quantized as per data formats below.
see `woss::SedimDeck41CoordDb`

### V1 Data Format

This database has a NetCDF legacy format, with resolution of 0.016° x 0.016°, with a single index dimension covering:
- _latitude_: 10801 values, from 90.0° to -90.0°
- _longitude_: 21601 values, from -180° to 180.0° 
- _spacing_: 0.0166666666666667°
- _total indexes_ (xysize) 233312401

This NetCDF file has the following variables description:
- _byte seafloor_main_type(xysize)_;  
   seafloor_main_type:units = "DECK 41 type";  
   seafloor_main_type:valid_min = 0;  
   seafloor_main_type:valid_max = 9;
- _byte seafloor_secondary_type(xysize)_;  
   seafloor_secondary_type:units = "DECK 41 type";  
   seafloor_secondary_type:valid_min = 0 ;  
   seafloor_secondary_type:valid_max = 9 ;

### V2 Data Format

This database has a NetCDF4 format, with resolution of 0.016° x 0.016°, with the following dimensions:
- _latitude_: 10800 values, from -89.9833333333333333° to 89.9833333333333333°
- _longitude_: 21600 values, from -179.9833333333333333° to 179.9833333333333333°

The _spacing_ is 0.0166666666666667°

This NetCDF file has the following variables description:
- _byte seafloor_main_type(latitude, longitude)_;  
   seafloor_main_type:units = "DECK 41 type";  
   seafloor_main_type:valid_min = 0 ;  
   seafloor_main_type:valid_max = 9 ;
- _byte seafloor_secondary_type(latitude, longitude);  
   seafloor_secondary_type:units = "DECK 41 type";  
   seafloor_secondary_type:valid_min = 0;  
   seafloor_secondary_type:valid_max = 9;

## DECK41 marsden square NetCDF database

![Marsden Square map](../../doc/imgs/msq10d.gif "Marsden Square map")

This database covers all marsden squares. Lithology data of a marsden square are 
a representative set of all original data for that particular square.
see `woss::SedimDeck41MarsdenDb`

### V1 Data Format

The database is in NetCDF legacy format. It has a single dimension:
- _marsden_square_: 937 values

This NetCDF file has the following variables description:
- _byte seafloor_main_type(marsden_square)_;  
   seafloor_main_type:units = "DECK 41 type";  
   seafloor_main_type:valid_min = 0;  
   seafloor_main_type:valid_max = 9;
- _byte seafloor_secondary_type(marsden_square)_;  
   seafloor_secondary_type:units = "DECK 41 type";  
   seafloor_secondary_type:valid_min = 0;  
   seafloor_secondary_type:valid_max = 9;

### V2 Data Format

The database is in NetCDF4 format. It has a single dimension:
- _marsden_square_: 936 values

This NetCDF file has the following variables description:
- _byte seafloor_main_type(marsden_square)_;  
  seafloor_main_type:units = "DECK 41 type";  
  seafloor_main_type:valid_min = 0;  
  seafloor_main_type:valid_max = 9;
- _byte seafloor_secondary_type(marsden_square)_;  
  seafloor_secondary_type:units = "DECK 41 type";  
  seafloor_secondary_type:valid_min = 0;  
  seafloor_secondary_type:valid_max = 9; 

## DECK41 marsden coordinates NetCDF database

![Marsden One Degree Squares](../../doc/imgs/msqsub.gif "Marsden One Degree Squares")

This database covers all marsden coordinates squares (marsden square, marsden one degree square).
Lithology data of a marsden coordinates square are a representative set of all original data 
for that particular set of marsden coordinates.

See `woss::SedimDeck41MarsdenOneDb`

### V1 Data Format

The database is in NetCDF legacy data format. It has two dimensions:
- _marsden_square_: 937 values
- _marsden_one_degree_: 100 values

The database has the following variables description:
- _byte seafloor_main_type(marsden_square, marsden_one_degree)_;  
   seafloor_main_type:units = "DECK 41 type";  
   seafloor_main_type:valid_min = 0;  
   seafloor_main_type:valid_max = 9;
- _byte seafloor_secondary_type(marsden_square, marsden_one_degree)_;  
  seafloor_secondary_type:units = "DECK 41 type";  
  seafloor_secondary_type:valid_min = 0;  
  seafloor_secondary_type:valid_max = 9;

### V2 Data Format

The database is in NetCDF4 data format. It has two dimensions:
- _marsden_square_: 936 values
- _marsden_one_degree_: 100 values

The database has the following variables description:
- _byte seafloor_main_type(marsden_square, marsden_one_degree)_;  
  seafloor_main_type:units = "DECK 41 type";  
  seafloor_main_type:valid_min = 0;  
  seafloor_main_type:valid_max = 9;
- _byte seafloor_secondary_type(marsden_square, marsden_one_degree)_;  
  seafloor_secondary_type:units = "DECK 41 type";  
  seafloor_secondary_type:valid_min = 0;  
  seafloor_secondary_type:valid_max = 9;

## DECK41 Sediment selection logic

woss::SedimDeck41Db uses all three NetCDF databases for its Sediment query process:
- it queries the `woss::SedimDeck41CoordDb` first with provided coordinates; 
- if a suitable result is not found, then it continues the search in `woss::SedimDeck41MarsdenOneDb`, e.g. in the corresponding marsden one degree square associated with given coordinates;
- if even this step fails, it finally searches `woss::SedimDeck41MarsdenDb` for the marsden square associated.

See `woss::SedimDeck41Db`, `woss::Deck41TypeTests`

## Result databases

The result databases store and retrieve computed channel-simulation results (arrivals `TimeArr` and `Pressure`).

| Class | Storage | Behaviour | Note |
|---|---|---|---|
| `woss::ResTimeArrTxtDb` | ASCII text | `woss::WossResTimeArrDb` | |
| `woss::ResPressureTxtDb` | ASCII text | `woss::WossResPressDb` | |
| `woss::ResTimeArrBinDb` | binary | `woss::WossResTimeArrDb` | subclass of the textual arrivals DB — same in-memory machinery, only the serialization differs |
| `woss::ResPressureBinDb` | binary | `woss::WossResPressDb` | subclass of the textual pressure DB — same pattern |

Data model: nested maps tx → rx → frequency → time → `TimeArr`/`Pressure`; cached results are shared across nearby positions (the manager's space-sampling comparator is reused). API: `getValue(tx, rx, frequency, time)` / `insertValue(tx, rx, frequency, time, value)` per behaviour interface.

Text file layouts — coordinates [dec degrees], depths/ranges [m], frequency [Hz]:

```
arrivals: tx lat, tx lon, tx depth, rx lat, rx lon, rx depth, frequency, total taps, delay_i, real_i, imag_i ...
pressure: tx lat, tx lon, tx depth, rx lat, rx lon, rx depth, frequency, real, imag
```

Write-back behaviour: on `closeConnection()` the in-memory map is written back to disk only if it grew since load. The `TimeArr`/`Pressure` types are documented in the [definitions page](../woss_def/README.md).

## Database creators

Databases are not constructed directly by callers: each concrete DB has a creator (factory) abstracting construction + initialization.

Base API (`woss::WossDbCreator`):

| Method | Behaviour |
|---|---|
| `createWossDb()` | builds and returns a fully initialized DB (caller owns it) |
| `initializeDb(WossDb&)` | standard two-phase bring-up: sets the debug flag, then `openConnection()` + `finalizeConnection()` |
| `clone()` | copies the creator |
| `setDbPathName` / `getDbPathName`, `setWossDebug` | fluent configuration |

Two-phase bring-up: NetCDF DBs create their variable handles in `finalizeConnection()`; textual DBs parse/import the file there.

| Creator | Produces |
|---|---|
| `woss::BathyGebcoDbCreator` | `woss::BathyGebcoDb` |
| `woss::BathyUtmCsvDbCreator` | `woss::BathyUtmCsvDb` |
| `woss::SedimDeck41DbCreator` | `woss::SedimDeck41Db` |
| `woss::SspWoa2005DbCreator` | `woss::SspWoa2005Db` |
| `woss::ResTimeArrTxtDbCreator` | `woss::ResTimeArrTxtDb` |
| `woss::ResPressureTxtDbCreator` | `woss::ResPressureTxtDb` |
| `woss::ResTimeArrBinDbCreator` | `woss::ResTimeArrBinDb` |
| `woss::ResPressureBinDbCreator` | `woss::ResPressureBinDb` |

Wiring: `woss::WossController::initialize()` creates the DBs from the creators registered on the controller and installs them into `woss::WossDbManager` (see the [main documentation page](../../doc/README.md)).

## Custom data overrides (bearing-aware keys)

Besides the world databases, woss::WossDbManager accepts user-defined environmental data (bathymetry, sediment, SSP, altimetry) that OVERRIDE the database values inside user-defined regions. 
The custom containers are keyed by a triple (generator `Coord`, bearing, range) — and for SSP also by `Time` — instead of coordinates alone, so custom data works consistently in the 3D Bellhop pipeline, where the same link can be queried at different receiver bearings.

Technical details:
- containers: `ccbathy_map`, `ccsediment_map_bottom`, `ccsediment_map_top`, `ccssp_map`, `ccaltimetry_map`, `ccaltimetry_values_map` (`woss-db-manager.h`);
- bearing lookup: `woss::WossDbManager::normalizeBearing(bearing, all_medium_keys)` (`woss-db-manager.h`) normalizes the query bearing and selects the nearest stored bearing;
- sediment layers: `woss::SedimentReqType` distinguishes `SEDIMENT_REQ_TYPE_BOTTOM` (default) and `SEDIMENT_REQ_TYPE_TOP` (`woss_def/sediment-definitions.h`), stored in the two separate containers;
- custom altimetry can also be supplied as raw values (`ccaltimetry_values_map`);
- when a custom value exists for the queried key it is used, otherwise the database value is returned (`getSSP`, `getSediment`, `getBathymetry`, `getAltimetry` — see the class Doxygen of `woss-db-manager.h`).
- wildcard/all-keys semantics: `DB_CDATA_ALL_OUTER_KEYS` (generator), `DB_CDATA_ALL_MEDIUM_KEYS` (bearing), `DB_CDATA_ALL_INNER_KEYS` (range), `DB_CDATA_ALL_TIME_KEYS` (SSP time) match every query; a wildcard-range entry answers every query of its (tx, bearing) group when the group has NO explicit range key (match-all, not a fallback — explicit keys win).
- SSP time interpolation: `woss::CustomDataTimeContainer` linearly blends the two bracketing stored time samples (periodic wrap-around), so a few snapshots represent a time-evolving region.
- importers: `importCustomBathymetry(filename, tx, bearing[, range])` reads "range depth" pairs [m]; `importCustomSSP(filename, time, tx, bearing[, range])` reads SSP files whose first column is a range token: `*` = all-ranges sentinel, a numeric token = literal range key [m], any other token aborts the import.
- string parsers (pipe `|`-delimited, for Tcl/script bindings): `setCustomBathymetry(string)` = `totalRanges|range1|depth1|...`; `setCustomSediment(string)` = `type|vel_c|vel_s|dens|att_c|att_s`; `setCustomSSP(string)` = `totalDepths|depth1|ssp1|...`; `setCustomAltimetryVal(string)` altimetry line. The same syntaxes feed the `woss-bellhop-script-bin` CLI (see the [test framework page](../../tests/README.md)).
- getter variants: `getAltimetry(tx, rx)` (object map), `getAltimetry(tx, rx, range_steps)` (scalar circle-symmetry profile over the signed range vector), `getAltimetryValue(tx, rx)` (scalar, nearest range key; miss → `HUGE_VAL`), `getAverageSSP(tx, rx, time_start, time_end, max_time_values, precision)` (average of up to `max_time_values` samples spanning [start, end)).
- bearing normalization range: bearings normalize to [0, 2π) [rad]; lookup is nearest-bearing.

## DECK41 geoacoustic parameters

A thorough analysis has been done and is still in process to correctly provide geoacoustical parameters for DECK41 lithology data. 
The available categories are: 
- Coarser than sand - `woss::SedimentGravel`
- Sand - `woss::SedimentSand`
- Silt - `woss::SedimentSilt`
- Clay - `woss::SedimentClay`
- Ooze - `woss::SedimentOoze`
- Mud - `woss::SedimentMud`
- Rocks, Rocks fragment - `woss::SedimentRocks`
- Organic material (shell, peat, wood, coral, etc.) - `woss::SedimentOrganic`
- Nodules, slab or concretions (manganese, phosphate, iron, glauconite) - `woss::SedimentNodules`
- Hard bottom - `woss::SedimentHardBottom`

See `woss::Sediment`


### Geoacoustical references

This is a short list of references for the geoacoustical parameter analysis:
- L. D. Hampton, “Acoustic Properties of Sediments,” _J. Acoust. Soc. Am._, vol. 42, 
  pp. 882-890, year 1967. 
- E. L. Hamilton, “Sound velocity-density relations in sea-floor sediments and rocks,” 
  _J. Acoust. Soc. Am._, vol. 63, no. 2, pp. 366-377, year 1978. 
- E. L. Hamilton, “Geoacoustic modeling of the sea floor,” 
 _J. Acoust. Soc. Am._, vol. 68, no. 5, pp. 1313-1340, year 1980. 
- P. Milholland, M. H. Manghnani, S. O. Schlanger and G. H. Sutton, 
  “Geoacoustic modeling of deep-sea carbonate sediments,” _J. Acoust. Soc. Am._, 
   vol. 68, no. 5, pp. 1351-1360, year 1980.
- F. A. Bowles, “A Geoacoustic Model for Fine-Grained, Unconsolidated Calcareous 
  Sediments (ARSRP Natural Laboratory),” _Naval Research Lab Stennis Space Center MS_, 
  pp. 58, year 1994. 
- F. A. Bowles, “Observations on attenuation and shear-wave velocity in fine-grained, marine sediments,” 
 _J. Acoust. Soc. Am._, vol. 101, no. 6, pp. 3385-3397, year 1997.
- M. Siderius and  J.-P. Hermand, “Yellow Shark Spring 1995: Inversion results from sparse broadband 
  acoustic measurements over a highly range-dependent soft clay layer,” 
  _J. Acoust. Soc. Am._, vol. 106, no. 2, pp. 637-651, year 1999.


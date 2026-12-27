# WOSS Phy — ns-miracle integration for WOSS

`libWOSSPhy` connects the [WOSS](../doc/README.md) (World Ocean Simulation System)
acoustic propagation library to ns-miracle / ns-2 simulations. It exposes WOSS
results — computed by the Bellhop engine through the WOSS manager chain — as ordinary
ns-miracle modules, so underwater node scripts can obtain realistic channel
impulse responses, propagation gains and interference from the actual ocean
environment (bathymetry, SSP, sediments, sea state) without touching WOSS internals.

## What this library provides

- **WOSS-powered multipath channel**: `WossChannelModule` fans a packet out over the
  Bellhop arrival vector (one copy per path tap) to every reachable receiver.
- **Single-frequency propagation**: `WossMPropagation` computes the gain of a
  monofrequency packet from the WOSS pressure result.
- **BPSK with transducer-aware power control**: `WossMPhyBpsk` adapts the transmit
  SPL to the estimated channel (target-PER formula, transducer limits, margins).
- **Channel estimation**: `ChannelEstimator` + `ChEstimatorPlugIn` exchange channel
  estimates between nodes through synchronous cross-layer messages.
- **WOSS-aware positioning and mobility**: `WossPosition` (geographic coordinates
  with fuzzy equivalence) and `WossWpPosition` (waypoint tracks with loops, speeds
  and waiting times).
- **CBR statistics**: `WossCbrModule` records first/last reception times.
- **Packet header**: `PacketHeader/WOSS` (attenuation, frequency, processed flag).
- **Configuration plumbing**: Tcl bridge classes for the WOSS controller, database
  manager, managers, Bellhop creator, environment/result database creators and
  value prototypes (see table below).

## Integration

Load the library after the ns-miracle/uwm stack and after `libWOSS` (the load order
used by the examples):

```tcl
load libMiracle.so
load libmiraclecbr.so
load libmphy.so
load libmmac.so
load libMiracleBasicMovement.so
load libMiracleIp.so
load libMiracleIpRouting.so
load libmiracleport.so
load libmll.so
load libUwmStd.so
load libWOSS.so
load libWOSSPhy.so
```

At load time the library registers its Tcl classes, its packet headers and applies
its built-in default configuration (see "Configuration" below). Build a simulation
the usual ns-miracle way: create the WOSS environment (database creators,
`WOSS/Controller`, `WOSS/Manager/Simple`), then attach `WOSS/Module/Channel` or
`WOSS/MPropagation` to your nodes and point them at the manager
(`$channel setWossManager $woss_manager`).

## Tcl classes

| Tcl class | Purpose |
|-----------|---------|
| `WOSS/Module/Channel` | multipath channel module (fan-out over WOSS arrival vectors) |
| `WOSS/MPropagation` | monofrequency propagation gain from WOSS pressure |
| `WOSS/Module/MPhy/BPSK` | BPSK modulation with channel-estimation-based SPL control |
| `Module/MPhy/BPSK/Underwater/Transducer` | BPSK with transducer-based energy accounting |
| `WOSS/ChannelEstimator` | per-(tx,rx) channel estimation with averaging |
| `WOSS/PlugIn/ChannelEstimator` | node-bus plugin exposing the estimator to cross-layer messages |
| `WOSS/Position` | WOSS geographic position (latitude/longitude/depth) |
| `WOSS/Position/WayPoint` | waypoint mobility (tracks, loops, speeds, waits) |
| `WOSS/Module/CBR` | CBR with first/last reception time tracking |
| `WOSS/Definitions/RandomGenerator/NS2` | ns-2 RNG prototype for WOSS |
| `WOSS/Definitions/TimeReference/NS2` | simulation-clock time reference for WOSS |
| `WOSS/Controller` | composition root: wires creators, manager, databases |
| `WOSS/Manager/Simple` | WOSS manager (result cache + simulation on miss) |
| `WOSS/Utilities` | coordinate and unit-conversion helpers (distances, bearings, UTM, months) |
| `WOSS/Manager/Simple/MultiThread` | multi-threaded manager variant (when built with multithread support) |
| `WOSS/Creator/Bellhop` | Bellhop simulation configuration (geometry, rays, box, 3D parameters) |
| `WOSS/Database/Manager` | environmental/result database manager, custom data injection |
| `WOSS/Definitions/Handler` | factory for value prototypes (pressure, TimeArr, sediment, SSP, …) |
| `WOSS/Definitions/Pressure` | pressure prototype |
| `WOSS/Definitions/TimeArr` | time-of-arrival vector prototype |
| `WOSS/Definitions/Time` | simulation time prototype |
| `WOSS/Definitions/Sediment` | sediment prototype |
| `WOSS/Definitions/SSP` | sound-speed-profile prototype |
| `WOSS/Definitions/Transducer` | transducer prototype |
| `WOSS/Definitions/TransducerHandler` | transducer library (import/export ascii/binary) |
| `WOSS/Definitions/Altimetry/Flat` | flat sea-state prototype |
| `WOSS/Definitions/Altimetry/Bretschneider` | Bretschneider sea-state prototype |
| `WOSS/Definitions/Altimetry/Parametric` | parametric (user-inserted) sea-state prototype |
| `WOSS/Definitions/RandomGenerator/C` | C RNG prototype for WOSS |
| `WOSS/Creator/Database/NetCDF/Bathymetry/GEBCO` | GEBCO NetCDF bathymetry creator |
| `WOSS/Creator/Database/NetCDF/Sediment/DECK41` | DECK41 NetCDF sediment creator |
| `WOSS/Creator/Database/NetCDF/SSP/WOA2005/MonthlyAverage` | WOA2005 NetCDF SSP creator |
| `WOSS/Creator/Database/NetCDF/SSP/WOA2013/MonthlyAverage` | WOA2013 NetCDF SSP creator |
| `WOSS/Creator/Database/Textual/Bathymetry/UMT_CSV` | UTM CSV bathymetry creator |
| `WOSS/Creator/Database/Textual/Results/Pressure` | textual pressure results database creator |
| `WOSS/Creator/Database/Textual/Results/TimeArr` | textual arrival results database creator |
| `WOSS/Creator/Database/Binary/Results/Pressure` | binary pressure results database creator |
| `WOSS/Creator/Database/Binary/Results/TimeArr` | binary arrival results database creator |
| `PacketHeader/WOSS` | packet header: attenuation, frequency, processed flag |

Some classes are only available when the library is built with the corresponding
support (NetCDF database creators require NETCDF support; the multi-threaded manager
requires multithread support).

## Configuration

Class-level defaults ship inside the library and are applied automatically at load
time; the complete list lives in `uw-woss-phy-defaults.tcl` in this directory.
Override per class before creating objects, or per instance afterwards:

```tcl
# class-level (affects every instance created afterwards)
WOSS/Module/Channel set channel_max_distance_ 5000
WOSS/Creator/Bellhop set bellhop_arr_syntax 2

# instance-level
$channel set channel_max_distance_ 2500
$channel setWossManager $woss_manager
```

Working end-to-end examples are in [`../samples/`](../samples/README.md) (for instance
`test_aloha_hamburg_port_bathy.tcl`, which uses the channel module, the estimator,
the propagation model and WOSS positions together, and
`test_aloha_no_dbs_waypoints.tcl`, which adds waypoint mobility).

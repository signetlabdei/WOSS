![WOSS — World Ocean Simulation System](doc/imgs/woss_readme_banner.png)

# World Ocean Simulation System (WOSS)

***Author: Federico Guerra - `WOSS@guerra-tlc.com`***

***Version: 3.0.0***

WOSS models underwater acoustic channel power-delay and frequency-attenuation profiles from real
ocean data — sound speed profiles from the World Ocean Atlas (TEOS-10), bathymetry from GEBCO and
sediments from DECK41 — by driving the Bellhop ray-tracing program. It is a C++17, multi-threaded
framework supporting 2D, N×2D and full 3D propagation.

## Highlights

- Bellhop 2D, true 3D and N×2D propagation with transmitter/receiver bearing fans.
- WOA sound speed profile databases (TEOS-10 exact formula).
- GEBCO bathymetry (all versions 2008-2026).
- DECK41 sediments.
- Custom-data overrides keyed by generator, bearing and range.
- Multi-threaded `WossManager` with optional `ThreadPool` execution.
- Real transducer beam patterns.
- Bretschneider sea-surface altimetry with time evolution.
- `woss-bellhop-script-bin`: command-line 2D and 3D channel simulation without C++.
- CMake (go-forward) and autotools (legacy) build systems.
- Self-test suite: 4 binaries via ctest / make check.

## Examples

![Bellhop 2D transmission loss, July, Pianosa](doc/imgs/bellhop_2D_shd_jul.png "Fig. 1.1")

*2D transmission loss field, July scenario (Pianosa).*

---

![Bellhop 2D transmission loss, March, Pianosa](doc/imgs/bellhop_2D_shd_mar.png "Fig. 1.2")

*2D transmission loss field, March scenario with shadow zone.*

---

![Underwater cave scenario, 2D](doc/imgs/uwc_bellhop_2D_shd.png)

*Underwater cave scenario, 2D transmission loss.*

---

![Underwater cave scenario, 3D views](doc/imgs/uwc_bellhop_3D_shd3d_solid_views.png)

*Underwater cave scenario, 3D transmission loss views.*

---

Full gallery and physics description in [doc/README.md](doc/README.md).

## Quick start

See [INSTALL.md](INSTALL.md) for the full installation instructions (CMake build with NetCDF4 + HDF5 support, autotools build, and the self-test suite).

The recommended external libraries (Acoustic Toolbox, HDF5, NetCDF4) can be downloaded from https://woss.dei.unipd.it/#libraries and the provided ocean databases from https://woss.dei.unipd.it/#source-files.

One-line 2D channel simulation after installation (syntax and options in
[tests/README.md](tests/README.md)):

```
./woss-bellhop-script-bin 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500
```

One-line full 3D channel simulation with the same databases (requires the `bellhop3d.exe`
binary on `$PATH`; 3D options, defaults and output layout in
[tests/README.md](tests/README.md)):

```
./woss-bellhop-script-bin 3D 1 1 /home/user/ns/ocean_database/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500
```

## Repository layout

| Path | Role |
|------|------|
| `woss/` | libWOSS: core library (controllers, creators, databases, definitions) |
| `woss_phy/` | libWOSSPhy: ns-miracle Tcl glue |
| `tests/` | self-test binaries (ctest / make check) |
| `samples/` | Tcl / SSP simulation samples |
| `doc/` | doxygen pages and documentation images |
| `INSTALL.md` | installation instructions |
| `CHANGELOG.md` | version history |

## Documentation

- [doc/README.md](doc/README.md) — full technical documentation (doxygen mainpage)
- [doc/BELLHOP.md](doc/BELLHOP.md) — Bellhop integration details
- [doc/MULTITHREAD.md](doc/MULTITHREAD.md) — multithreading guide
- [woss/README.md](woss/README.md) — WOSS core library
- [woss/woss_db/README.md](woss/woss_db/README.md) — databases
- [woss/woss_def/README.md](woss/woss_def/README.md) — definitions classes
- [woss_phy/README.md](woss_phy/README.md) — ns-miracle integration
- [tests/README.md](tests/README.md) — test framework and CLI tool
- [samples/README.md](samples/README.md) — simulation samples
- Website: https://woss.dei.unipd.it

## ns-3 integration

WOSS is integrated into the ns-3 UAN module: see https://github.com/MetalKnight/woss-ns3

---

WOSS is released under the GPL v2 license: see [LICENSE.md](LICENSE.md).
Copyright terms: see [COPYRIGHT.md](COPYRIGHT.md).

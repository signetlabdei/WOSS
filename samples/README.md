# ns-miracle samples

This directory contains the WOSS ns-miracle simulation samples: underwater ALOHA/BPSK
network scenarios whose acoustic channel is computed by WOSS on top of the Bellhop ray-tracing
model. Every sample wires the full WOSS framework (`WossController` → `WossManager` →
`BellhopCreator` → Bellhop → result readers) into an ns-2 simulation with CBR traffic, except
`test_aloha_uwm.tcl`, which exercises the UWM-standard BPSK physical layer and loads WOSS only
for its positioning/utility classes (it does **not** simulate a WOSS channel).

## Prerequisites

- ns-2.34 with the nsmiracle/Miracle modules (`ns` on `PATH`).
- WOSS installed: `libWOSS.so`, `libWOSSPhy.so` and the Bellhop binaries
  (`bellhop.exe`, `bellhop3d.exe`) reachable from the simulation.
- Optionally, the NetCDF ocean databases (`WOSS-dbs`: DECK41 sediments, WOA SSPs, GEBCO
  bathymetry) for the database-driven samples — see each sample's section below.

## Running a sample

From this directory:

```bash
ns <script>.tcl
```

A successful run ends by printing the per-flow CBR statistics (packets created/received,
throughput, normalized throughput, delay, packet error rate) for every node pair, then
`done in N seconds!`. Side artifacts:

- WOSS working directories under `/tmp/woss/<sample-name>/` (one `woss<id>/freq<...>/run<...>/`
  tree per link/frequency, holding the Bellhop `.env`/`.bty`/`.ati`/`.ssp`/`.sbp` inputs and the
  `.arr`/`.shd` outputs). The underwater-cave sample keeps them (`woss_clean_workdir 0`).
- A results database file (`*_res_arr.dat`, or `.txt` in the DB samples) in the current directory.
- An ns-2 trace file `/tmp/<argv0>.tr` (redirectable to `/dev/null` in the script header).

## Adapting a sample

The samples share one option vocabulary (`opt(...)` at the top of each script):

- **Position / topology** — `opt(start_lat)` / `opt(start_long)` move the scenario origin;
  `opt(nn)` sets the number of communication nodes; the samples with a sink also expose
  `opt(sink_depth)` and the sink launch-angle limits. The cave samples anchor their worlds on a
  reference point (`opt(cave_ref_lat/long)`, `opt(uc_ref_lat/uc_ref_long)`).
- **Traffic** — `opt(pktsize)` (bytes), `opt(cbr_period)` (seconds), `opt(stoptime)` (seconds),
  `opt(rep_num)` (random-generator seed/substream index).
- **Physical layer** — `opt(freq)` (carrier; the underwater-cave sample derives it from
  `opt(uc_freq)`), `opt(bw)` (spectral-mask bandwidth, Hz) and `opt(bitrate)` (bps). Constraints
  to respect when tuning them:
  - the interference model requires the packet airtime `8·pktsize/bitrate` to stay below the
    sample's `opt(maxinterval_)` (10 s in the ALOHA samples, 500 s in the DB samples), otherwise
    the run aborts;
  - the bitrate conventions differ per sample: `bitrate = bw/2` in the underwater-cave sample
    (the uwm/mphy standard relation), `bitrate = 0.96·bw` in the 11.5/17.5 kHz samples and
    `bitrate = bw/3` in the DB samples — keep the sample's convention unless you re-check the
    airtime bound above;
  - the spectral mask (`freq ± bw/2`) also sets the frequency Bellhop runs at: the ns-2 channel
    path derives the Bellhop center as the geometric mean of the mask edges
    (`sqrt(mask_lo·mask_hi)`);
  - the BPSK module caps the estimated transmit SPL at `MaxTxSPL_dB_` (190 dB); a link whose
    estimated SPL exceeds the cap delivers no packets (watch for the `WARNING estimated SPL`
    message).
- **Launch fan** — `opt(node_min_angle)` / `opt(node_max_angle)` (degrees from horizontal;
  negative = upward). The cave samples use the full reciprocal −89..+89 fan.
- **2D vs 3D** — the cave, underwater-cave and `with_dbs_3D` samples expose `opt(mode)`
  (`"2D"` = radial slice / 2D physics, `"3D"` = full volume / true 3D physics) and switch the
  Bellhop model, altimetry/bathymetry formats and bearing fans accordingly; the remaining samples
  are 2D-only (`setBellhopModel "2D"` hard-coded). The 3D options are the receiver bearing fan
  (`opt(min_theta_rx_3d)`/`opt(max_theta_rx_3d)`/`opt(theta_steps_rx_3d)`), the source bearing
  take-off fan (`opt(min_beta_tx_3d)`/`opt(max_beta_tx_3d)`/`opt(beta_steps_3d)`), the y-grid
  (`opt(uc_y_steps_3d)` / `y_steps_3d`) and the automatic boxes (`opt(box_x_3d)`/`opt(box_y_3d)`/
  `opt(y_range_3d)` = -1 → auto-sized).
- **Environment** — two families:
  - *database samples* (`with_dbs`, `with_dbs_3D`, `hamburg_port_bathy`, `waypoints`): set
    `opt(db_path)` (and `opt(db_path_gebco)` where present) — the shipped placeholder
    `insert_db_path_here` makes the script exit with "You have to set the database path first.";
    uncomment the shipped real path or insert your own `WOSS-dbs` installation.
  - *no-database samples*: the environment is injected with `setCustomSediment` /
    `setCustomSSP` / `setCustomBathymetry` / `setCustomAltimetry` calls plus the `ssp-*.txt`
    data files listed below — no installation needed.

## Samples

### test_aloha_hamburg_port_bathy.tcl

Single communication node plus a sink, 2D, 11500 Hz carrier (bw 5000, bitrate 4800). Real-port
scenario: the environment comes from the NetCDF databases (DECK41_V2 sediments, WOA2018 SSP,
GEBCO bathymetry) with a custom Hamburg-port SSP profile overlaid on top. **Database required**
(the script exits on the placeholder path). Data file: `ssp-custom-hamb-port.txt`.

### test_aloha_no_dbs.tcl

The reference sample: 4 nodes plus a sink, 2D, 11500 Hz (bw 5000, bitrate 4800), fully custom
environment (uniform "Test Sedim" sediment, flat altimetry, SSP from `ssp-test.txt`, an explicit
bathymetry profile line) — no databases, no installation beyond WOSS itself. Best starting point
when building a new scenario from scratch. Data file: `ssp-test.txt`.

### test_aloha_no_dbs_cave.tcl

4 nodes plus a sink (the sink sits in open sea), default **3D** — `opt(mode)` switches to `"2D"`
(1D radial slice). 11500 Hz (bw 5000, bitrate 4800), custom circle-symmetric cave world at the
cave origin: a cave with a rim shelf, inside/outside sound-speed profiles keyed off the rim, cave
floor/ceiling profiles. Exercises the long-format altimetry top-boundary path over a cave world.
Data files: `ssp-cave-inside.txt`, `ssp-cave-outside.txt`.

### test_aloha_no_dbs_underwater_cave.tcl

2 nodes in a sealed two-chamber underwater cave (no sink; bidirectional CBR), default **3D** —
`opt(mode)` switches to `"2D"`. Carrier 25 kHz (bw 8000, bitrate 4000; `bitrate = bw/2`, mask
21000–29000 Hz → Bellhop center ≈ 24.7 kHz), full reciprocal −89..+89 launch fan. The world
(`buildUnderwaterCaveWorldMap`, all radii measured from `P1`): an upper room (elliptical dome
ceiling, elliptical bowl floor) dropping immediately at 200 m into a lower chamber (elliptical
bowl floor, ramping ceiling), deterministic sinusoidal roughness, SAND bottom and CHALK/rock
ceiling at every range key — a uniform non-air top sediment, so WOSS writes the short-format
altimetry with the automatic top boundary condition `'A'` plus the CHALK half-space record. A
single uniform SSP (`ssp-underwater-cave.txt`) fills the sealed cave. The node radii snap to the
world grid keys; node1 sits near the room-1 ceiling, node2 at mid-chamber depth in chamber 2.
Tuning the scenario means editing the `uc_*` options (geometry, node radii, carrier, sediment
geoacoustics) — the PHY constraints above apply to `uc_freq`/`bw`/`bitrate`.
Data file: `ssp-underwater-cave.txt`.

### test_aloha_no_dbs_waypoints.tcl

4 nodes, **no sink**, 2D, 17500 Hz (bw 5000, bitrate 4800). Demonstrates node mobility: the
nodes follow waypoints (MiracleBasicMovement). The environment is custom (sediment/altimetry/SSP
from `ssp-test.txt`), but `opt(db_path)` is still required — it is used only for the transducer
directivity file (ITC-3001, 17.5 kHz, matching the carrier); the script exits on the placeholder
path. Data file: `ssp-test.txt`.

### test_aloha_no_dbs_with_time_evolution.tcl

4 nodes plus a sink, 2D, 11500 Hz (bw 5000, bitrate 4800), custom environment with **time
evolution** enabled: three SSP profiles are installed at different times and the Bellhop creator
runs with `evolution_time_quantum` 2400 s (Bretschneider altimetry evolution quantum 100), so the
channel is re-simulated as the environment evolves over the simulation. Data files:
`ssp-test.txt`, `ssp-test_2.txt`, `ssp-test_3.txt`.

### test_aloha_uwm.tcl

4 nodes plus a sink, 11500 Hz (bw 5000, bitrate 4800). **Not a WOSS-channel sample**: it uses the
UWM-standard BPSK physical layer (`Module/MPhy/BPSK/Underwater`) and loads the WOSS libraries only
for `WOSS/Position` and the WOSS utilities — there is no `WossController`/`WossManager`/Bellhop
channel. Use it as a reference for the UWM PHY integration; use the other samples for WOSS
channel simulation. No environment or database files.

### test_aloha_with_dbs.tcl

4 nodes plus a sink, 2D, 5000 Hz (bw 600, bitrate 200 = bw/3; `maxinterval_` 500 s). The
database-driven companion of `test_aloha_no_dbs.tcl`: DECK41_V2 sediments, WOA SSP and GEBCO
bathymetry from the NetCDF databases; results are written to a text file. **Database required**
(the script exits on the placeholder path).

### test_aloha_with_dbs_3D.tcl

4 nodes plus a sink, default **3D** (`opt(mode)` switches the Bellhop model and the
altimetry/bathymetry formats accordingly), 5000 Hz (bw 600, bitrate 200 = bw/3). Same database
requirement as `test_aloha_with_dbs.tcl`.

## Data files

| File | Used by | Content |
|---|---|---|
| `ssp-test.txt` | no_dbs, waypoints, time_evolution | base custom sound-speed profile |
| `ssp-test_2.txt` | time_evolution | later-time profile |
| `ssp-test_3.txt` | time_evolution | later-time profile |
| `ssp-custom-hamb-port.txt` | hamburg_port_bathy | Hamburg-port SSP overlay |
| `ssp-cave-inside.txt` | no_dbs_cave | inside-the-cave profile (range line over the cave radii) |
| `ssp-cave-outside.txt` | no_dbs_cave | outside-the-cave profile (rim → sink) |
| `ssp-underwater-cave.txt` | no_dbs_underwater_cave | single uniform profile filling the sealed cave |
    data files listed below — no installation needed.
# Multithreading in WOSS

This page describes how threads are used when WOSS runs Bellhop, and how the
two independent levels of parallelism interact.

## 1. Bellhop-side OpenMP

Since the December-2026 Acoustics Toolbox release, Bellhop has OpenMP parallelism — but 
**only for the run types whose output does not depend on the beam order**.
Arrivals, eigenray and ray-trace files are written in beam order for reproducibility, so those
runs trace on a single thread by design. WOSS launches Bellhop as a **child process**
(`BellhopWoss::run()` builds a `cd <workdir> && <path>bellhop.exe bellhop` command and hands it
to `std::system()`), so the child **inherits the environment of the WOSS process**.

| Executable | Run type | OpenMP? | Parallel unit |
|---|---|---|---|
| `bellhop.exe` (2D) | TL `C`/`I`/`S` (`.shd`) | yes | elevation beam fan |
| `bellhop.exe` (2D) | arrivals `A`/`a`, eigenray `E`, ray trace `R` | no (serial) | — |
| `bellhop3d.exe` | full-3D TL `C`/`I`/`S` (ray-options position 6 = `'3'`) | yes | azimuth (field slices added in order) |
| `bellhop3d.exe` | N×2D arrivals `A`/`a` (position 6 = `'2'`) | yes | per-azimuth radial (own arrival slice) |
| `bellhop3d.exe` | full-3D eigenray `E` (position 6 = `'3'`) | yes | azimuth (ray file written in turn) |
| `bellhop3d.exe` | full-3D arrivals `A`/`a` (position 6 = `'3'`), any ray trace `R` | no (serial) | — |

Consequences for WOSS users:

- The standard TimeArr path (`BellhopModel` `BELLHOP_3D` + mode `"A"`) runs Bellhop on **one
  CPU**; its scaling lever is the WOSS-side manager concurrency (section 2). N×2D arrivals and
  every TL (`.shd`) mode do use OpenMP.
- The parallel unit is inside one Bellhop job (the beam/azimuth loop), not the WOSS query loop.
- The number of threads is controlled by the standard `OMP_NUM_THREADS` environment variable.
- **Default: all logical cores.** On a unix machine
  `omp_get_max_threads()` matches `nproc`.
- If a custom value is required, set it in the environment **before** launching the simulator; there is no
  WOSS-side API for it.

```sh
export OMP_NUM_THREADS=8
```

## 2. WOSS-side multithreading

`woss::WossManagerResDbMT` offers two flavours:

- **wave mode** (`setUseThreadPoolFlag(false)`): one `std::async` task per
  coordinate pair;
- **persistent pool mode** (`setUseThreadPoolFlag(true)`): a reusable
  `woss::ThreadPool`.

Both are bounded by `woss::WossManager::MAX_TOTAL_THREADS` (**32**) and provide
**pair-level parallelism only** — different (tx, rx, frequency) pairs run
concurrently; a single pair is never split across threads.

## 3. Interaction and oversubscription

The total number of runnable threads is roughly:

```
manager concurrent threads  x  OMP threads per Bellhop job
```

Because each concurrent pair spawns its own Bellhop child process, the product
can exceed the core count. On a 32-core box, 8 concurrent jobs with the default
`OMP_NUM_THREADS` give 8 x 32 = **256** threads. For serial run types (full-3D arrivals,
ray traces) each child uses one CPU regardless of `OMP_NUM_THREADS`, so there the product is
effectively `concurrent jobs x 1`; the oversubscription risk above applies to TL, N×2D-arrivals
and eigenray jobs.

**Guidance: keep the product at or below the number of logical cores.** For
example, 8 concurrent jobs are comfortable with `OMP_NUM_THREADS=4`.

## 4. Measured numbers

Measured on a 32-core unix machine:

| Scenario | Configuration | Wall time |
|---|---|---|
| `munk3d` 3D field run (single job) | `OMP_NUM_THREADS=1` | 13 s |
| | `OMP_NUM_THREADS=2` | 7 s |
| | `OMP_NUM_THREADS=4` | 4 s |
| | `OMP_NUM_THREADS=8` | 2 s |
| | default (32) | 1 s |
| 8 concurrent jobs | `OMP_NUM_THREADS=1` | 19 s |
| | `OMP_NUM_THREADS=4` | 7 s |

Run-type gating measured on a 32-core machine (2000-ray cave world, 25 kHz carrier;
`user/real` CPU-time ratio — ~1 means one busy core, larger values mean several threads active):

| Variant | Run type | user | real | Ratio |
|---|---|---|---|---|
| 2D arrivals | `'AB'` | 0.077 s | 0.078 s | 1.0 (serial) |
| 2D coherent TL | `'CB'` | 0.706 s | 0.037 s | 19× |
| 3D full-3D arrivals | `'AB   3'` | 0.592 s | 0.597 s | 1.0 (serial) |
| 3D full-3D TL | `'CB   3'` | 1.492 s | 0.262 s | 5.7× (5 azimuths) |
| 3D N×2D arrivals | `'AB   2'` | 1.616 s | 0.382 s | 4.2× (5 radials) |

2D jobs at WOSS scale are too small for OpenMP to matter: the beam fan does not
occupy enough work to amortise the thread startup.

## 5. Caveat

Nested multithreading is **not coordinated by WOSS**. There is no automatic
capping of `OMP_NUM_THREADS` from the manager's concurrency level, so the user
is responsible for keeping the product above within the core count. Automatic
coordination is future work.
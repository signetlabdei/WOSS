/* WOSS - World Ocean Simulation System -
 * 
 * Copyright (C) 2024 2025 2027 Federico Guerra
 * and regents of the SIGNET lab, University of Padova
 *
 * Author: Federico Guerra - WOSS@guerra-tlc.com
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */ 


/**
 * @file   woss-bellhop-test.cpp
 * @author Federico Guerra
 * 
 * @brief 
 *
 * 
 */


#include <iostream>
#include <vector>
#include <sstream>
#include <fstream>
#include <cmath>
#include <algorithm>
#include "woss-test.h"
#include "test-bellhop-woss.h"

// Cross-mode (ARR-derived vs SHD-derived) TL agreement tolerance [dB].
static constexpr inline double WBT_CROSS_MODE_TOL_DB = (1.0);

// Tolerance [dB] on the |TL - TL| consistency checks between two result derivations
// of the same run (binary-vs-ASCII, TimeArr-vs-Pressure, avg-flag combinations).
static constexpr inline double WBT_TL_DIFF_TOL_DB = (1.0);
// Strict tolerance for exactly-reproducible comparisons (checkClose(), theta-reduction consistency).
static constexpr inline double WBT_EXACT_TOL = (1.0e-9);

// Monte-Carlo averaging regression (runMonteCarloTests): max |level difference| [dB]
// between the N=1 reference and the multi-run results (N=2, plus the N=5
// N-generality spot check) on the same link, on BOTH result
// paths (point getTimeArr and Avg getAvgTimeArr). The pre-fix /total_runs divisor
// on the ARR path biases the N-run level by +10*log10(N) (3.01 dB at N=2, 6.99 dB at N=5).
static constexpr inline double WBT_MC_TOL_DB = (1.0);

// Seed of the fresh RandomGenerator injected before each MC sub-run (reproducibility).
static constexpr inline int WBT_MC_SEED = (0);

// ---- Scenario link geometry (doConfig tx/rx); the cave-scenario reference constants below alias these ----
// tx (== cave origin P0).
static constexpr inline double WBT_SCENARIO_TX_LAT = (42.59);    // [deg]
static constexpr inline double WBT_SCENARIO_TX_LONG = (10.125);  // [deg]
static constexpr inline double WBT_SCENARIO_TX_DEPTH = (80.0);   // [m]
// rx ("sink").
static constexpr inline double WBT_SCENARIO_RX_LAT = (42.59);    // [deg]
static constexpr inline double WBT_SCENARIO_RX_LONG = (10.1615); // [deg]
static constexpr inline double WBT_SCENARIO_RX_DEPTH = (1.0);    // [m]

// ---- Cave-scenario constants (doInit / setupCaveWorld); values identical to the former doInit() locals ----
// Cave origin P0 (== tx lat/long); aliases of the scenario constants (single source of truth).
static constexpr inline double WBT_CAVE_REF_LAT = (WBT_SCENARIO_TX_LAT);
static constexpr inline double WBT_CAVE_REF_LONG = (WBT_SCENARIO_TX_LONG);
// Link geometry (open-sea rx = "sink").
// tx depth [m]; MUST be < WBT_CAVE_FLOOR_CENTER_DEPTH.
static constexpr inline double WBT_CAVE_TX_DEPTH = (WBT_SCENARIO_TX_DEPTH);
static constexpr inline double WBT_CAVE_RX_DEPTH = (WBT_SCENARIO_RX_DEPTH);
static constexpr inline double WBT_CAVE_RX_LONG = (WBT_SCENARIO_RX_LONG);
// Cave shape.
// Grid: WBT_CAVE_N_STEPS+1 points over [-WBT_CAVE_MAX_REQ,+WBT_CAVE_MAX_REQ].
static constexpr inline int WBT_CAVE_N_STEPS = (15);
// Rim radius [m] (cave entrance).
static constexpr inline double WBT_CAVE_RADIUS = (450.0);
// Flat rim extent [m].
static constexpr inline double WBT_CAVE_RIM_SHELF_WIDTH = (5.0);
// Map half-extent [m].
static constexpr inline double WBT_CAVE_MAX_REQ = (900.0);
// Floor profile [m] (depth, >= 0).
// At |r| = WBT_CAVE_MAX_REQ (open sea).
static constexpr inline double WBT_CAVE_BATHY_OPEN_START_DEPTH = (300.0);
// At |r| = WBT_CAVE_RADIUS (rim).
static constexpr inline double WBT_CAVE_BATHY_OPEN_END_DEPTH = (50.0);
// At r = 0 (interior floor).
static constexpr inline double WBT_CAVE_FLOOR_CENTER_DEPTH = (100.0);
// Ceiling profile [m] (altitude; 0.0 = sea surface).
// At |r| = WBT_CAVE_RADIUS.
static constexpr inline double WBT_CAVE_CEILING_RIM_DEPTH = (10.0);
// At r = 0 (interior ceiling).
static constexpr inline double WBT_CAVE_CEILING_CENTER_DEPTH = (7.5);
// Optional radial roughness [m] (0.0 disables it).
static constexpr inline double WBT_CAVE_ROUGHNESS_AMP = (0.0);
static constexpr inline double WBT_CAVE_ROUGHNESS_WL1 = (0.0);
static constexpr inline double WBT_CAVE_ROUGHNESS_WL2 = (0.0);
static constexpr inline double WBT_CAVE_ROUGHNESS_PHASE = (0.0);
// SSP placement.
// Inside cave.
static constexpr inline double WBT_CAVE_SSP_INSIDE_RANGE = (0.0);
// All-bearings sentinel.
static constexpr inline double WBT_CAVE_ALL_BEARINGS = (-190.0);
// Outside-SSP placement fraction along rim->sink (0.25 = 1/4).
static constexpr inline double WBT_CAVE_SSP_OUTSIDE_FRACTION = (0.25);
// Number of inside-profile samples along [0, WBT_CAVE_RADIUS].
static constexpr inline int WBT_CAVE_SSP_INSIDE_SAMPLES = (4);
// SSP profiles [m/s], syntax tot_values|depth|ssp|... (kept distinct, as today).
static constexpr inline const char* WBT_CAVE_SSP_INSIDE_STRING = (
    "19|0.0|1515.00|5.0|1508.00|10.0|1498.00|15.0|1489.00|20.0|1484.00|30.0|1481.00|50.0|1479.80|75.0|1480.20"
    "|100.0|1480.60|150.0|1481.40|200.0|1482.20|250.0|1483.00|300.0|1483.80|400.0|1485.40|500.0|1487.00|600.0"
    "|1488.60|700.0|1490.20|850.0|1492.60|1000.0|1495.00");
static constexpr inline const char* WBT_CAVE_SSP_OUTSIDE_STRING = (
    "19|0.0|1525.00|5.0|1527.50|10.0|1528.00|15.0|1525.00|20.0|1518.00|30.0|1505.00|50.0|1492.00|75.0|1486.00"
    "|100.0|1483.00|150.0|1481.00|200.0|1480.00|250.0|1479.50|300.0|1479.50|400.0|1481.10|500.0|1482.70|600.0"
    "|1484.30|700.0|1485.90|850.0|1488.30|1000.0|1490.70");

// .ati far-field/spread thresholds (assertAltimetryCircular3D, assertAltimetryRadial2D).
// Far-field radius [m]: the circle-symmetry map is exactly 0.0 for query radii >= 840 m
// (midpoint of the last two stored radial keys 780/900; caveCeilingValue(900) = 0.0) and the
// written value is the map at the nearest strip key, whose half-spacing is <= D_max/total_range_steps
// ~ 145 m for the cave geometry; 1300 m also covers the extended-boundary coordinate scaling.
static constexpr inline double WBT_ATI_FAR_FIELD_ZERO_RADIUS = ( 1300.0 );
// Center-column spread [m]: the emitted .ati center column must vary across y-rows by more than
// this (the corridor bug made it constant: every row equal to the transmitter-radius value).
static constexpr inline double WBT_ATI_CORRIDOR_MIN_SPREAD = ( 1.0 );

// Off-center generator phase (runOffCenter3DTests / runOffCenter2DTests): tx/rx offsets from the cave origin P0
// along bearing 0.0 [m]. The map generator stays at P0; only the link moves (tx 300 m
// off-center, rx 800 m -> collinear D = 500 m link spanning cave interior + open sea).
static constexpr inline double WBT_OFFCENTER_TX_OFFSET = ( 300.0 );
static constexpr inline double WBT_OFFCENTER_RX_OFFSET = ( 800.0 );

// Cave SSP profile surface values [m/s] (assertSspValues3D / assertSspValues2D): first depth-value pair of
// WBT_CAVE_SSP_INSIDE_STRING (1515.00) / WBT_CAVE_SSP_OUTSIDE_STRING (1525.00).
static constexpr inline double WBT_SSP_INSIDE_SURFACE = ( 1515.0 );
static constexpr inline double WBT_SSP_OUTSIDE_SURFACE = ( 1525.0 );
// Ambiguity band [m] around the model boundary (assertSspValues3D / assertSspValues2D): columns whose generator
// distance falls within this of the nearest-key selection boundary are counted as ambiguous and
// not failed (geodesy-replication tolerance; exact ties have measure zero).
static constexpr inline double WBT_SSP_BOUNDARY_BAND = ( 1.0 );
// Tolerance [m] for the off-center .ati/.bty generator-distance value checks
// (assertOffCenterGrids3D / assertOffCenterGrids2D): the cave-world radial bathymetry/altimetry maps are stored
// through 6-significant-digit strings (ostringstream default precision in
// setupCaveAltimetry/setupCaveBathymetry, re-parsed with atof), so the stored values carry
// ~1e-6 m (ceiling <= 10 m) to ~5e-4 m (depth <= 300 m) quantization; 1e-3 m absorbs it
// while the D2 defect signature is meter-scale.
static constexpr inline double WBT_GRID_VALUE_TOL = ( 1.0e-3 );

// Expected geoacoustic token tuples of the 2D long-format .ati/.bty lines, in the
// getStringValues() column order (alphaR betaR rho alphaI betaI): the SedimentHardBottom /
// SedimentAir / SedimentClay factory values stored by setupCaveSediment (pinned here so the
// assertions fail if the cave-world geoacoustics or the writer tokens ever drift).
static constexpr inline double WBT_SEDIM_HARD_BOTTOM[5] = { 5250.0, 2500.0, 3.5, 0.1, 0.2 };
static constexpr inline double WBT_SEDIM_AIR[5] = { 343.0, 0.0, 0.0012, 0.0, 0.0 };
static constexpr inline double WBT_SEDIM_CLAY[5] = { 1510.0, 95.0, 1.51, 0.17, 1.0 };

// ---- MT batch pair-vector data (doConfig coordz_pair_vector) ----
// Number of batch pairs.
static constexpr inline int WBT_PAIR_COUNT = (8);
// Batch-phase tx (depth 1.0 [m], NOT the scenario tx depth).
static constexpr inline double WBT_PAIR_TX_LAT = (42.59);    // [deg]
static constexpr inline double WBT_PAIR_TX_LONG = (10.125);  // [deg]
static constexpr inline double WBT_PAIR_TX_DEPTH = (1.0);    // [m]
// The WBT_PAIR_COUNT batch rx points, index-aligned with each other.
static constexpr inline double WBT_PAIR_RX_LONG[WBT_PAIR_COUNT] = { 10.1615, 10.1613, 10.1612, 10.1621, 10.1710, 10.1501, 10.1601, 10.1644 };
static constexpr inline double WBT_PAIR_RX_DEPTH[WBT_PAIR_COUNT] = { 50.0, 40.0, 22.0, 33.0, 44.0, 30.0, 40.0, 50.0 };

// ---- doConfig() simulation settings ----
static constexpr inline int WBT_CFG_RANDOM_SEED = (1);
static constexpr inline int WBT_CFG_SIM_DAY = (1);
static constexpr inline int WBT_CFG_SIM_MONTH = (8);
static constexpr inline int WBT_CFG_SIM_YEAR = (2025);
static constexpr inline double WBT_CFG_EVOLUTION_QUANTUM = (-1.0);
static constexpr inline int WBT_CFG_TOTAL_RUNS = (1);
static constexpr inline double WBT_CFG_FREQUENCY_STEP = (0.0);            // [Hz]
static constexpr inline double WBT_CFG_TOTAL_RANGE_STEPS = (30.0);
static constexpr inline double WBT_CFG_TX_MIN_DEPTH_OFFSET = (0.0);       // [m]
static constexpr inline double WBT_CFG_TX_MAX_DEPTH_OFFSET = (0.0);       // [m]
static constexpr inline int WBT_CFG_TOTAL_TRANSMITTERS = (1);
static constexpr inline int WBT_CFG_TOTAL_RX_DEPTHS = (2);
static constexpr inline double WBT_CFG_RX_MIN_DEPTH_OFFSET = (-0.1);      // [m]
static constexpr inline double WBT_CFG_RX_MAX_DEPTH_OFFSET = (0.1);       // [m]
static constexpr inline int WBT_CFG_TOTAL_RX_RANGES = (2);
static constexpr inline double WBT_CFG_RX_MIN_RANGE_OFFSET = (-0.1);      // [m]
static constexpr inline double WBT_CFG_RX_MAX_RANGE_OFFSET = (0.1);       // [m]
static constexpr inline int WBT_CFG_TOTAL_RAYS = (2000);                  // use 0 for a thorough run
static constexpr inline double WBT_CFG_MIN_ANGLE = (-75.0);               // [deg]
static constexpr inline int WBT_CFG_MAX_ANGLE = (0);                      // [deg]
static constexpr inline double WBT_CFG_SSP_DEPTH_PRECISION = (1.0E-8);    // [m]
// Equally-spaced depth points of the normalized SSP grid written to Bellhop (one entry per
// step; see BellhopWoss::setTransformSSPDepthSteps): 61 on the cave world's [0, 300] range
// = 5 m spacing, node-exact for the 19-node cave profiles (in-range nodes are multiples of 5 m).
static constexpr inline int WBT_CFG_NORMALIZED_SSP_DEPTH_STEPS = (61);
static constexpr inline double WBT_CFG_Y_RANGE_3D = (-1.0);   // [m], -1 automatic
static constexpr inline int WBT_CFG_Y_STEPS_3D = (15);
static constexpr inline double WBT_CFG_BOX_X_3D = (-1.0);     // [m], -1 => automatic: 1.1 * (tx-rx great circle distance)
static constexpr inline double WBT_CFG_BOX_Y_3D = (-1.0);     // [m], automatic: y_range/2
static constexpr inline double WBT_CFG_BOX_RANGE = (-3000.0); // [m]
static constexpr inline double WBT_CFG_BOX_DEPTH = (-3000.0); // [m]
static constexpr inline double WBT_CFG_MIN_THETA_RX_3D = (-40.0); // [deg]
static constexpr inline double WBT_CFG_MAX_THETA_RX_3D = (40.0);   // [deg]
static constexpr inline int WBT_CFG_THETA_STEPS_RX_3D = (3);
static constexpr inline double WBT_CFG_MIN_BETA_TX_3D = (-40.0); // [deg]
static constexpr inline double WBT_CFG_MAX_BETA_TX_3D = (40.0);   // [deg]
static constexpr inline int WBT_CFG_BETA_STEPS_TX_3D = (3);
static constexpr inline int WBT_CFG_MANAGER_THREADS = (0);          // 0 = auto
static constexpr inline double WBT_CFG_MANAGER_SPACE_SAMPLING = (0.0);

// ---- Frequency sweep (doConfig frequencies_vector): WBT_FREQ_COUNT points starting at
// WBT_FREQ_START_HZ with step WBT_FREQ_STEP_HZ ----
static constexpr inline int WBT_FREQ_COUNT = (5);
static constexpr inline double WBT_FREQ_START_HZ = (500.0);   // [Hz]
static constexpr inline double WBT_FREQ_STEP_HZ = (5000.0);   // [Hz]

// ---- Assertion probe offsets (assertCheckBoundaries2D): deliberately out-of-range inputs ----
static constexpr inline double WBT_PROBE_FREQ_OFFSET = (1000.0);    // [Hz]
static constexpr inline double WBT_PROBE_TX_DEPTH_OFFSET = (50.0);  // [m]
static constexpr inline double WBT_PROBE_RX_DEPTH_OFFSET = (1.0);   // [m]
static constexpr inline double WBT_PROBE_RANGE_OFFSET = (10.0);     // [m]
// ---- BUG-9 off-grid 3D query: added to the last grid frequency (runSingleTests3D) ----
static constexpr inline double WBT_OFFGRID_FREQ_OFFSET = (100.0);  // [Hz] added to the last grid frequency for the BUG-9 off-grid 3D query
// ---- computeRequiredYRange3D() probe arguments (assertMapsAndInit2D) ----
static constexpr inline double WBT_YRANGE_PROBE_DIST = (4000.0);        // [m]
static constexpr inline double WBT_YRANGE_PROBE_FLAT_ANGLES = (0.0);    // [deg]
static constexpr inline double WBT_YRANGE_PROBE_BEAM_ANGLES = (2.0);    // [deg]

// ---- Underwater two-chamber cave scenario (runUnderwaterCaveTests) ----
// World origin P1 (distinct from the cave P0 so the two worlds coexist via
// nearest-generator resolution; EXPLORE addendum 1).
static constexpr inline double WUC_P1_LAT = (42.60);     // [deg]
static constexpr inline double WUC_P1_LONG = (10.135);   // [deg]
static constexpr inline double WUC_P1_DEPTH = (50.0);    // [m] generator CoordZ depth (horizontal-only resolution)
// Map extent / resolution (radial lines span [-WUC_MAX_REQ, +WUC_MAX_REQ] over WUC_N_STEPS+1 keys).
static constexpr inline double WUC_MAX_REQ = (600.0);    // [m]
static constexpr inline int WUC_N_STEPS = (64);          // count (WUC_N_STEPS+1 keys)
// Room 1 (upper): spans a in [0, WUC_ROOM1_WIDTH], centre at WUC_ROOM1_WIDTH/2.
static constexpr inline double WUC_ROOM1_WIDTH = (200.0);        // [m] horizontal width
static constexpr inline double WUC_ROOM1_CEIL_CENTER = (10.0);   // [m] ceiling depth at centre
static constexpr inline double WUC_ROOM1_FLOOR_CENTER = (110.0); // [m] floor depth at centre (extent 100 m)
static constexpr inline double WUC_ROOM1_CEIL_EDGE = (30.0);     // [m] ceiling depth at the room edges
static constexpr inline double WUC_ROOM1_FLOOR_EDGE = (60.0);    // [m] floor depth at the room edges
// Right-end drop + ceiling continuation + diagonal ramp.
static constexpr inline double WUC_CH2_FLOOR_EDGE = (160.0);     // [m] chamber-2 floor edge depth (immediate-drop target)
static constexpr inline double WUC_CEIL_CONTINUATION = (20.0);   // [m] flat ceiling continuation past the drop
static constexpr inline double WUC_CH2_CEIL_END = (110.0);       // [m] ceiling at the chamber-2 far end (ramp end)
// Chamber 2 (lower): spans a in [WUC_ROOM1_WIDTH, WUC_ROOM1_WIDTH + WUC_CH2_WIDTH], centre at the midpoint.
static constexpr inline double WUC_CH2_WIDTH = (300.0);          // [m] horizontal width
static constexpr inline double WUC_CH2_FLOOR_CENTER = (210.0);   // [m] floor depth at the chamber-2 centre
// Deterministic sinusoidal roughness (the existing cave idiom).
static constexpr inline double WUC_ROUGH_AMP = (1.5);    // [m]
static constexpr inline double WUC_ROUGH_WL1 = (120.0);  // [m]
static constexpr inline double WUC_ROUGH_WL2 = (45.0);   // [m]
static constexpr inline double WUC_ROUGH_PHASE = (0.7);  // [rad]
// Nodes (radii snap to the nearest world grid keys under the default geometry: 1200/64 = 18.75 m).
static constexpr inline double WUC_LINK_BEARING = (0.0);      // [deg] link bearing from P1 (compass: 0 = N)
static constexpr inline double WUC_TX_RADIUS = (93.75);       // [m] node1 radius (nearest key to the room-1 centre)
static constexpr inline double WUC_RX_RADIUS = (356.25);      // [m] node2 radius (nearest key to the chamber-2 centre)
// Reciprocal launch fan [signed deg from horizontal; positive = down]: the SAME full
// -89..89 fan as the ns-2 sample's per-node generic fan. The acoustic channel is
// reciprocal, so the run must excite the full path set; the previous aimed fan
// (0..75 down, toward the inter-chamber opening) excluded the steep-upward dome-bounce
// rays and made the channel non-reciprocal (forward clean vs reverse multipath-rich —
// Bellhop fan scan + verification in the uw-cave-tcl session report).
static constexpr inline double WUC_TX_MIN_ANGLE = (-89.0);   // [deg] launch fan min (up)
static constexpr inline double WUC_TX_MAX_ANGLE = (89.0);    // [deg] launch fan max (down)
// Simulation. 25 kHz carrier (standard short-range UAC band for a few-hundred-metre link;
// Bellhop scan: direct-path decay ~1.9 dB at this frequency over the 262.5 m link span).
static constexpr inline double WUC_FREQ_HZ = (25000.0);      // [Hz]
// Fine-grid SHD phase constants (runFineGridShdTests): incoherent-TL run on a 60-range grid
// spanning D±1 km around the P0 cave link, to expose the ShdData_v1 range-unit bug.
static constexpr inline double WFG_FREQ_HZ = (10500.0);          // [Hz]
static constexpr inline double WFG_RANGE_OFFSET = (1000.0);      // [m] rx range offsets around D
static constexpr inline int WFG_RX_RANGES = (60);                // receiver range cells
static constexpr inline int WFG_RAYS = (2000);                   // launched rays
static constexpr inline double WFG_MIN_TL_DIFF_DB = (1.0);       // [dB] min cell-separation evidence
static constexpr inline const char* WFG_SSP_STRING = (
    "4|0.0|1500.00|100.0|1500.00|200.0|1500.00|300.0|1500.00");   // uniform SSP [m]|[m/s]
static constexpr inline const char* WFG_BATHY_STRING = (
    "2|0.0|300.0|2000.0|300.0");                                    // flat 300 m bathymetry [m]|[m]
static constexpr inline const char* WFG_ALTI_STRING = (
    "2|0.0|0.0|2000.0|0.0");                                        // flat 0 m sea surface [m]|[m]
static constexpr inline const char* WUC_SSP_STRING = (
    "19|0.0|1515.00|5.0|1508.00|10.0|1498.00|15.0|1489.00|20.0|1484.00|30.0|1481.00|50.0|1479.80|75.0|1480.20"
    "|100.0|1480.60|150.0|1481.40|200.0|1482.20|250.0|1483.00|300.0|1483.80|400.0|1485.40|500.0|1487.00|600.0"
    "|1488.60|700.0|1490.20|850.0|1492.60|1000.0|1495.00");

// ---- SSP six-column leak A/B regression (runSspLeakAbTests) ----
// Generator P_AB of the minimal two-node world: > 4 km from the cave worlds P0/P1, so the
// nearest-generator resolution keeps the two worlds separate.
static constexpr inline double WLA_P_LAT = ( 42.62 );        // [deg] generator latitude
static constexpr inline double WLA_P_LONG = ( 10.15 );       // [deg] generator longitude
static constexpr inline double WLA_P_DEPTH = ( 50.0 );       // [m] generator CoordZ depth (horizontal-only resolution)
static constexpr inline double WLA_NODE_DEPTH = ( 70.0 );    // [m] tx and rx node depth
static constexpr inline double WLA_LINK_M = ( 50.0 );        // [m] tx-rx distance (rx due north of tx)
static constexpr inline double WLA_WATER_DEPTH = ( 100.0 );  // [m] flat bathymetry depth
static constexpr inline double WLA_FREQ_HZ = ( 22000.0 );    // [Hz] single frequency of both sub-runs
static constexpr inline double WLA_TOL_DB = ( 1.0 );         // [dB] direct-arrival A/B level tolerance
static constexpr inline const char* WLA_SSP_STRING = ( "2|0.0|1500.0|100.0|1500.0" );   // isovelocity 2-point profile
static constexpr inline const char* WLA_BATHY_STRING = ( "2|0.0|100.0|1000.0|100.0" );  // flat 100 m line

using namespace std;
using namespace woss;

class WossBellhopTest : public WossTest {

  public:
  
  WossBellhopTest();
  
  virtual ~WossBellhopTest() override = default;

  void setTxCoordZVector(vector<CoordZ>& tx) { 
    tx_coordz_vector.clear(); tx_coordz_vector = tx; }

  void setRxCoordZVector(vector<CoordZ>& rx) { 
    rx_coordz_vector.clear(); rx_coordz_vector = rx; }

  private:

  virtual void doConfig() override;

  virtual void doInit() override;

  virtual void doRun() override;

  virtual void testProtectedFunctions2D();

  virtual void testProtectedFunctions3D();

  /**
   * Runs the Monte-Carlo averaging regression phase: fully-initialized Woss
   * instances (N=1 reference vs N=2 vs the N=5 N-generality spot check) on the
   * same link in mode "a" (binary ARR reader family), compared through the
   * incoherent level of the point-path getTimeArr and of the full-window
   * getAvgTimeArr (the window factor cancels between the sub-runs). The
   * RandomGenerator is re-seeded before each sub-run so the SSP perturbation
   * stream is reproducible independent of the earlier phases. Gated by
   * skip_mc_tests (it executes Bellhop).
   **/
  virtual void runMonteCarloTests();

  /**
   * Incoherent level [dB] of a TimeArr: -10*log10 of the sum of |pressure|^2
   * over all its entries
   * @param time_arr a valid TimeArr
   * @return incoherent level [dB]
   **/
  double mcIncoherentLevelDb( const TimeArr& time_arr ) const;

  /**
   * Runs the off-center generator regression phase: creates a 3D TestBellhopWoss whose
   * transmitter is offset from the cave origin P0 (the map generator) and asserts the
   * written .ati/.bty grids resolve every cell at its TRUE generator distance (the D2
   * guard; fails with the tx-radius strip pipeline). Gated by skip_offcenter_tests_3D.
   * Does not execute Bellhop (createWoss() -> initialize() writes the files).
   **/
  virtual void runOffCenter3DTests();

  /**
   * Asserts the off-center 3D .ati/.bty grids: every cell value equals the cave map at the
   * nearest stored radial key to the cell's TRUE generator (P0) distance, and every province
   * matches the same quantization. Grid coordinates are parsed from the files (km -> m);
   * boundary rows/columns duplicate the nearest kept point, so their effective coordinates
   * are the adjacent kept ones. The cell geographic positions replicate initCoordZGrid3D()'s
   * tangent-plane mapping (bearing = tx.getInitialBearing(rx), theta = atan2(y, x),
   * r = sqrt(x^2 + y^2); the tx cell maps to tx itself).
   * @param tbh the initialized TestBellhopWoss (off-center link)
   * @param tx_off the off-center transmitter
   * @param rx_off the off-center receiver
   **/
  void assertOffCenterGrids3D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx_off, const CoordZ& rx_off );

  /**
   * Asserts the 3D .ssp 'H'-format grid values: every column's written surface sound speed
   * (iz=0 row) equals the cave SSP model — inside profile (1515.0 [m/s]) for generator
   * distances below the nearest-key selection boundary, outside profile (1525.0 [m/s]) above
   * it. The boundary is the midpoint between the inside key (WBT_CAVE_RADIUS) and the outside
   * key (WBT_CAVE_RADIUS + WBT_CAVE_SSP_OUTSIDE_FRACTION * (D_scenario - WBT_CAVE_RADIUS)),
   * both resolved at the cell's TRUE generator (P0) distance — the same nearest-key
   * quantization the production initSSPMap3D uses per grid point. Both profiles must be
   * present (a single profile means TX-centered resolution — the D3 signature). Used by BOTH
   * scenarios: the centered protected 3D phase and the off-center phase.
   * @param tbh the initialized TestBellhopWoss
   * @param tx the link transmitter (tangent-plane mapping origin)
   * @param rx the link receiver (bearing reference)
   * @param prefix the phase message prefix ("protected-3d" / "offcenter-3d")
   **/
  void assertSspValues3D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx, const CoordZ& rx, const std::string& prefix );

  /**
   * Asserts the normalized SSP grids carry the configured depth resolution: every profile of
   * the active normalized map (3D map in 3D mode, 2D map otherwise) has exactly
   * WBT_CFG_NORMALIZED_SSP_DEPTH_STEPS equally-spaced depth points over
   * [0.0, WBT_CAVE_BATHY_OPEN_START_DEPTH] (the cave-world min SSP/altimetry depth and the
   * max-bathymetry clamp), and the distinctive shallow source samples are preserved
   * node-exact (5 m -> 1508.0 inside / 1527.5 outside; 10 m -> 1498.0 / 1528.0) — the
   * regression guard of the honored total_depth_steps (the pre-fix 19-node grid had no
   * 5/10 m nodes at all).
   * @param tbh the initialized TestBellhopWoss (cave world)
   * @param prefix the phase message prefix ("protected-2d" / "protected-3d")
   **/
  void assertSspNormalizedResolution( const std::shared_ptr<TestBellhopWoss>& tbh, const std::string& prefix );

  /**
   * Nearest stored cave radial key (the WBT_CAVE_N_STEPS + 1 signed keys
   * -WBT_CAVE_MAX_REQ + i * 2*WBT_CAVE_MAX_REQ/WBT_CAVE_N_STEPS) to a non-negative query
   * radius [m]; ties resolve to the larger absolute key (the container's lower_bound tie
   * behavior)
   * @param g query radius from the generator [m]
   * @return the nearest key absolute value [m]
   **/
  double nearestCaveKey( double g ) const;

  /**
   * Runs the off-center generator regression phase (2D mirror of runOffCenter3DTests):
   * creates a 2D TestBellhopWoss whose transmitter is offset from the cave origin P0 (the
   * map generator) and asserts the written .ati/.bty lines and the .ssp columns resolve
   * every position at its TRUE generator distance (the D2 guard; the tx-radius strip
   * pipeline distorts the field geometrically). Gated by skip_offcenter_tests_2D.
   * Does not execute Bellhop (createWoss() -> initialize() writes the files).
   **/
  virtual void runOffCenter2DTests();

  /**
   * Asserts the off-center 2D .ati/.bty lines: every line value equals the cave map at
   * the nearest stored radial key to the line position's TRUE generator (P0) distance, and
   * every sediment token tuple matches the same quantization. The line geographic positions
   * replicate the 1D slice of the tangent-plane mapping (bearing = tx.getInitialBearing(rx),
   * signed offset along it: r >= 0 toward rx, r < 0 behind tx; the r == 0.0 line maps to tx
   * itself). Line ranges must be strictly increasing.
   * @param tbh the initialized TestBellhopWoss (off-center link)
   * @param tx_off the off-center transmitter
   * @param rx_off the off-center receiver
   **/
  void assertOffCenterGrids2D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx_off, const CoordZ& rx_off );

  /**
   * Asserts the 2D .ssp 'Q'-format surface values: the first matrix row (iz=0, the surface)
   * of every column must carry the inside profile (1515.0 [m/s]) below the nearest-key
   * selection boundary and the outside profile (1525.0 [m/s]) above it, both resolved at the
   * column position's TRUE generator (P0) distance. The first/last columns are the box-range
   * duplicates of the first/last normalized-map profiles, so they are classified at their
   * effective (adjacent kept) ranges. Both profiles must be present (a single profile is the
   * TX-centered resolution signature — D3). Used by BOTH scenarios: the centered protected 2D
   * phase and the off-center phase.
   * @param tbh the initialized TestBellhopWoss
   * @param tx the link transmitter (tangent-plane mapping origin)
   * @param rx the link receiver (bearing reference)
   * @param prefix the phase message prefix ("protected-2d" / "offcenter-2d")
   **/
  void assertSspValues2D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx, const CoordZ& rx, const std::string& prefix );

  /**
   * Asserts the centered 2D .ati lines against the cave radial model (the 2D analog of
   * assertAltimetryCircular3D + assertAltimetryProvinceConsistency3D): every line value
   * equals the ceiling map at the nearest stored radial key to the line's generator distance,
   * every top-sediment token tuple matches the ceiling-zero quantization (HARD_BOTTOM where
   * the ceiling is non-zero, AIR where it vanishes), lines at or beyond
   * WBT_ATI_FAR_FIELD_ZERO_RADIUS are exactly 0.0, both sediment families appear, and the
   * value spread exceeds WBT_ATI_CORRIDOR_MIN_SPREAD (the flat-profile signature).
   * @param tbh the initialized TestBellhopWoss (centered cave-world link)
   **/
  void assertAltimetryRadial2D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Runs the 2D single-link cross-mode tests: modes "A"/"a"/"C" over all tx/rx/frequency combinations, with the 1.0 dB TxLossDb cross-checks
   * @param curr_woss_manager the active woss manager
   **/
  void runSingleTests2D( std::shared_ptr<WossManager>& curr_woss_manager );

  /**
   * Broadband aggregation regression phase (BUG-1): runs Bellhop once per (tx, rx) pair in mode "A"
   * and verifies that the manager's single-pair broadband query getWossTimeArr(tx, rx, f_first, f_last)
   * equals the sum of the per-grid-frequency single queries over [f_first, f_last]. Gated by
   * skip_single_tests_2D (it executes Bellhop).
   * @param curr_woss_manager the active woss manager
   **/
  void runBroadbandTests2D( std::shared_ptr<WossManager>& curr_woss_manager );

  /**
   * Compares the broadband single-pair TimeArr against the sum of single-frequency TimeArrs over
   * every grid frequency in [f_first, f_last] (f_first/f_last = frequencies_vector front/back).
   * The broadband query MUST be issued first: it populates the result DB and runs the Woss, so the
   * single queries afterwards are served from the cache. Comparison: tap counts equal and, per tap
   * in sorted delay order, delay/real/imag within WBT_EXACT_TOL via checkClose().
   * @param curr_woss_manager the active woss manager (already configured by the caller)
   * @param tx_coordz transmitter position
   * @param rx_coordz receiver position
   **/
  void checkBroadbandVsSingles( std::shared_ptr<WossManager>& curr_woss_manager, const CoordZ& tx_coordz, const CoordZ& rx_coordz );

  /**
   * Runs the receiver-window averaging-flag combination tests ((true,true) TimeArr-vs-Pressure consistency and avg-domain cross-mode parity) on the first pair/frequency
   * @param curr_woss_manager the active woss manager
   **/
  void runAvgFlagsTests( std::shared_ptr<WossManager>& curr_woss_manager );

  /**
   * Runs the 2D multi-threaded tests: vector API under the std::async and woss::ThreadPool models, plus the informational MT timing comparison
   * @param curr_woss_manager the active woss manager
   **/
  void runMT2DTests( std::shared_ptr<WossManager>& curr_woss_manager );

  /**
   * Runs the 3D single-link cross-mode tests (bellhop3D chain, theta-reduction consistency check included)
   * @param curr_woss_manager the active woss manager
   **/
  void runSingleTests3D( std::shared_ptr<WossManager>& curr_woss_manager );

  /**
   * Runs the 3D multi-threaded exercise of the vector API under both MT models (2 pairs, mode "A")
   * @param curr_woss_manager the active woss manager
   **/
  void runMT3DTests( std::shared_ptr<WossManager>& curr_woss_manager );

  /**
   * Finds the index of the first line containing a substring; throws WOSS_ERROR_BAD_FORMAT if absent
   * @param lines the file lines to search
   * @param substr the substring to look for
   * @param prefix the phase message prefix ("protected-2d" or "protected-3d")
   * @return the index of the first matching line
   **/
  std::size_t findLineIndex( const std::vector<std::string>& lines, const std::string& substr, const std::string& prefix );

  /**
   * Parses the first count whitespace-separated tokens of a line as doubles; throws WOSS_ERROR_BAD_FORMAT on failure
   * @param line the input line
   * @param count the number of tokens to parse
   * @param prefix the phase message prefix ("protected-2d" or "protected-3d")
   * @param ctx the message context describing the parsed line
   * @return the parsed values
   **/
  std::vector<double> tokensDoubles( const std::string& line, std::size_t count, const std::string& prefix, const std::string& ctx );

  /**
   * Parses ALL whitespace-separated tokens of a line as doubles; a non-numeric leftover token throws WOSS_ERROR_BAD_FORMAT
   * @param line the input line
   * @param prefix the phase message prefix ("protected-2d" or "protected-3d")
   * @param ctx the message context describing the parsed line
   * @return the parsed values
   **/
  std::vector<double> parseLineDoubles( const std::string& line, const std::string& prefix, const std::string& ctx );

  /**
   * Parses the leading whitespace-separated token of a line as an integer; throws WOSS_ERROR_BAD_FORMAT on failure
   * @param line the input line
   * @param prefix the phase message prefix ("protected-2d" or "protected-3d")
   * @param ctx the message context describing the parsed line
   * @return the parsed integer
   **/
  std::size_t parseInt( const std::string& line, const std::string& prefix, const std::string& ctx );

  /**
   * Absolute comparison with 1e-9 tolerance; throws WOSS_ERROR_OUT_OF_RANGE_PARAM on mismatch
   * @param actual the measured value
   * @param expected the expected value
   * @param prefix the phase message prefix ("protected-2d" or "protected-3d")
   * @param ctx the message context describing the compared value
   **/
  void checkClose( double actual, double expected, const std::string& prefix, const std::string& ctx );

  /**
   * Asserts the file exists and is non-empty; throws WOSS_ERROR_IO_ERROR otherwise
   * @param path the file path
   * @param prefix the phase message prefix ("protected-2d" or "protected-3d")
   * @param ctx the message context describing the file
   **/
  void checkNonemptyFile( const std::string& path, const std::string& prefix, const std::string& ctx );

  /**
   * Reads all the lines of a file; throws WOSS_ERROR_IO_ERROR if the file cannot be opened
   * @param path the file path
   * @return the file lines
   **/
  std::vector<std::string> readFileLines( const std::string& path );

  /**
   * Sets up the initialized (but not run) TestBellhopWoss for the 2D protected phase: re-configures the shared creator, fetches the active woss and downcasts it
   * @return the TestBellhopWoss of the initialized (but not run) woss
   **/
  std::shared_ptr<TestBellhopWoss> setupProtectedTest2D();

  /**
   * Exercises the checkBoundaries() clamp cases (freq/tx/rx window edges) against the production clamp rules
   * @param tbh the initialized TestBellhopWoss
   * @param freq the test frequency [Hz]
   * @param tx the transmitter coordinate/depth
   * @param rx the receiver coordinate/depth
   * @param D the tx-rx great-circle distance [m]
   **/
  void assertCheckBoundaries2D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq, const CoordZ& tx, const CoordZ& rx, double D );

  /**
   * Runs the production writer sequence (2D variants) on an open env stream
   * @param tbh the initialized TestBellhopWoss
   * @param freq the test frequency [Hz]
   **/
  void writeCfgFiles2D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq );

  /**
   * Asserts the env-file content (frequency, media, sources, receivers, ranges, ray options, angles, box, beam block)
   * @param tbh the initialized TestBellhopWoss
   * @param freq the test frequency [Hz]
   * @param tx the transmitter coordinate/depth
   * @param rx the receiver coordinate/depth
   * @param D the tx-rx great-circle distance [m]
   * @param env_lines the env-file lines
   **/
  void assertEnvContent2D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq, const CoordZ& tx, const CoordZ& rx, double D, const std::vector<std::string>& env_lines );

  /**
   * Asserts the side files, the SSP/sediment/altimetry maps, the re-entrant init steps and the static grid-value coverage
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertMapsAndInit2D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Asserts the Fortran syntax compliance (quote balance, SSP profile block, sediment line, '/' record terminators)
   * @param tbh the initialized TestBellhopWoss
   * @param env_lines the env-file lines
   **/
  void assertFortranSyntax2D( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines );

  /**
   * Asserts the Dec-2026 auto top-BC rule on a written .env: the OPTIONS1 line carries the top
   * boundary condition 'A' when the altimetry is valid AND long-format (2nd character 'L'), 'V'
   * otherwise; a top-halfspace record line sits between OPTIONS1 and NMESH exactly when the BC is
   * 'A', with the Bellhop TopBot token order "0.0 alphaR betaR rho alphaI betaI".
   * @param tbh the initialized TestBellhopWoss
   * @param env_lines the env-file lines
   * @param prefix the phase message prefix ("protected-2d" or "protected-3d")
   **/
  void assertTopHalfspaceRule( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines, const std::string& prefix );

  /**
   * Exercises the Dec-2026 beam-count contract on an initialized 2D woss: total_rays == 1 is
   * clamped to 2 (field runs need >= 2 distinct beam angles) while the <= 0 "automatic" sentinel
   * is left untouched. The forbidden beam/run-type combinations are covered by the unit test of
   * the predicate (their exit(1) path is never run in-process). Gated by skip_beam_count_tests.
   **/
  void testCheckBeamCounts();

  /**
   * Exercises the Dec-2026 auto top-BC rule on the 2D writer sequence: a LONG altimetry type
   * ("LL") writes the OPTIONS1 top BC 'A' followed by the air top-halfspace record, while a
   * SHORT type ("LS") writes 'V' and no record at all. Gated by skip_auto_topbc_tests.
   **/
  void testAutoTopBCRule();

  /**
   * Asserts the 2D .ssp matrix schema (conditional on more than one normalized profile)
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertSspMatrixSchema2D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Asserts the 2D .bty schema (quoted type line, value count, count lines)
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertBathySchema2D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Sets up the initialized (but not run) TestBellhopWoss for the 3D protected phase: re-configures the shared creator, fetches the active woss and downcasts it
   * @return the TestBellhopWoss of the initialized (but not run) woss
   **/
  std::shared_ptr<TestBellhopWoss> setupProtectedTest3D();

  /**
   * Re-invokes the 3D offset/grid computations (checkXyOffsets, reduced grids, initCoordZGrid3D) — reaching the next step IS the assertion
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertOffsetsAndGrids3D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Runs the production writer sequence (3D variants) on an open env stream
   * @param tbh the initialized TestBellhopWoss
   * @param freq the test frequency [Hz]
   **/
  void writeCfgFiles3D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq );

  /**
   * Asserts the 3D env-file content (SOURCE X/Y, receiver bearings, ray options run-type flag, take-off angles, 3D box, bottom type)
   * @param tbh the initialized TestBellhopWoss
   * @param env_lines the env-file lines
   **/
  void assertEnvContent3D( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines );

  /**
   * Asserts the 3D side-file headers (.bty type/nx_ext, conditional .ati, .ssp non-empty)
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertSideFiles3D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Asserts the 3D normalized SSP map and the static grid-value coverage (computeRequiredYRange3D)
   * @param tbh the initialized TestBellhopWoss
   * @param D the tx-rx great-circle distance [m]
   **/
  void assertSspMapAndGrids3D( const std::shared_ptr<TestBellhopWoss>& tbh, double D );

  /**
   * Asserts the 3D Fortran syntax compliance (quote balance, SSP profile block, '/' record terminators)
   * @param tbh the initialized TestBellhopWoss
   * @param env_lines the env-file lines
   **/
  void assertFortranSyntax3D( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines );

  /**
   * Asserts the 3D .bty full schema (type code, nx/ny headers, depth matrix, province-index grid, per-province geoacoustics)
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertBathySchema3D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Asserts the 3D .ssp H-format schema (conditional on more than one 3D normalized profile)
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertSspMatrixSchema3D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Asserts the 3D .ati schema (conditional on altimetry validity, mirroring the production conditional write)
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertAltimetrySchema3D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Asserts the 3D .ati grid values are the circular map's per-row intersections (anti-corridor):
   * far-field cells flat 0.0, interior ceiling present, center column varying along y
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertAltimetryCircular3D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Asserts the 3D .ati province grid is consistent with the written ceiling values:
   * every cell with ceiling != 0.0 carries the cave-ceiling (HARD_BOTTOM) province, every
   * cell with ceiling == 0.0 the AIR province (province identities resolved from the
   * per-province geoacoustic lines, numbering-independent)
   * @param tbh the initialized TestBellhopWoss
   **/
  void assertAltimetryProvinceConsistency3D( const std::shared_ptr<TestBellhopWoss>& tbh );

  /**
   * Sets up the cave scenario world map in the woss db manager
   * (two SSPs at the cave origin, radial bathymetry/altimetry lines, per-range sediment)
   **/
  void setupCaveWorld();

  /**
   * Stores the two cave SSP profiles (inside + outside) at the cave origin / all-bearings sentinel
   * @param tx_coordz cave origin (transmitter) coordinate/depth
   **/
  void setupCaveSsp( const CoordZ& tx_coordz );

  /**
   * Cave radial bathymetry profile [m] (depth, >= 0), pure function of the radial distance
   * @param a radial distance |r| from the cave origin [m]
   * @return bathymetry depth [m] at radius a
   **/
  double caveBathyValue( double a ) const;

  /**
   * Cave radial ceiling profile [m] (altitude; 0.0 = sea surface), pure function of the radial distance
   * @param a radial distance |r| from the cave origin [m]
   * @return ceiling altitude [m] at radius a
   **/
  double caveCeilingValue( double a ) const;

  /**
   * Stores the single radial bathymetry line at the cave origin / all-bearings sentinel
   * @param tx_coordz cave origin (transmitter) coordinate/depth
   **/
  void setupCaveBathymetry( const CoordZ& tx_coordz );

  /**
   * Stores the single value-based radial altimetry line at the cave origin / all-bearings sentinel
   * @param tx_coordz cave origin (transmitter) coordinate/depth
   **/
  void setupCaveAltimetry( const CoordZ& tx_coordz );

  /**
   * Stores the per-range radial sediment (hard bottom inside the cave, clay/air outside) at the cave origin / all-bearings sentinel
   * @param tx_coordz cave origin (transmitter) coordinate/depth
   **/
  void setupCaveSediment( const CoordZ& tx_coordz );

  /**
   * Runs the underwater two-chamber cave phase: installs the two-chamber cave world at P1
   * (alongside the circle-symmetric cave at P0 — no erase, nearest-generator resolution keeps
   * them separate), runs one 3D Bellhop link (mode "A") from node1 in room 1 to node2 in
   * chamber 2 (each 1 m above its floor) and asserts the Dec-2026 single-sediment top-BC 'A'
   * path end-to-end. Gated by skip_underwater_cave_tests (it executes Bellhop). Runs after all
   * single/MT/off-center phases; the fine-grid SHD phase runs after it.
   **/
  virtual void runUnderwaterCaveTests();

  /**
   * @brief Synthetic index-level regression test for the SHD SYNTAX_1 range indexing.
   *
   * Fills a woss::ShdData_v1 with a known 3-cell meter grid ({1000, 2000, 3000} [m]) and
   * asserts woss::ShdData_v1::getPressureIndex() selects the queried cell (it collapsed to
   * cell 0 before the unit fix). Also asserts the woss::ArrData::getTimeArrIndex() convention
   * (same meter grid, undivided query) as a regression guard in the correct direction.
   * Executes no Bellhop. Gated by skip_shd_v1_index_tests.
   */
  virtual void testShdV1RangeIndexing();

  /**
   * @brief End-to-end fine-grid SHD phase (mode "I", 60 receiver ranges over D±1 km).
   *
   * Runs one Bellhop incoherent-TL job on the P0 cave world and asserts the point queries at
   * D-1000 [m] and D+1000 [m] resolve to DIFFERENT grid cells (with the range-unit bug both
   * clamp to cell 0 and return identical TLs). Executes Bellhop. Runs LAST in doRun().
   */
  virtual void runFineGridShdTests();

  /**
   * A/B regression for the Bellhop top-halfspace-record state leak: 
   * a minimal two-node world with a uniform non-air top sediment (CHALK,
   * alphaI = 0.1 dB/wavelength) runs Bellhop twice per mode (2D and 3D, total_runs = 1, no
   * Monte Carlo) — run A keeps the top sediment (top BC 'A' + record), run B erases it (top
   * BC 'V', no record) — and asserts the direct (minimum-delay) arrival reconstructed level
   * agrees within WLA_TOL_DB, pinning the six-column SSP records that neutralize the leak.
   * Gated by skip_ssp_leak_ab_tests. Runs BEFORE the underwater-cave phase.
   **/
  virtual void runSspLeakAbTests();

  /**
   * Stores the single uniform SSP profile at P1 / all-bearings / range 0.
   * @param p1_coordz the P1 generator coordinate/depth
   **/
  void setupUnderwaterCaveSsp( const CoordZ& p1_coordz );

  /**
   * Stores the two-chamber radial bathymetry line at P1 / all-bearings.
   * @param p1_coordz the P1 generator coordinate/depth
   **/
  void setupUnderwaterCaveBathymetry( const CoordZ& p1_coordz );

  /**
   * Stores the two-chamber radial altimetry line at P1 / all-bearings.
   * @param p1_coordz the P1 generator coordinate/depth
   **/
  void setupUnderwaterCaveAltimetry( const CoordZ& p1_coordz );

  /**
   * Stores the uniform two-chamber sediment (SAND bottom, ROCKS/CHALK top) at every range key
   * of P1 / all-bearings, so the 3D top grid is uniform and the single-sediment top-BC 'A'
   * record path is exercised.
   * @param p1_coordz the P1 generator coordinate/depth
   **/
  void setupUnderwaterCaveSediment( const CoordZ& p1_coordz );

  /**
   * Deterministic sinusoidal floor/ceiling roughness [m] at distance a [m] from P1 (the
   * existing cave roughness idiom).
   * @param a distance from P1 [m] (a >= 0)
   * @return roughness [m]
   **/
  double underwaterCaveRoughness( double a ) const;

  /**
   * Two-chamber floor depth profile [m] at distance a [m] from P1: room-1 elliptical bowl
   * (a in [0, WUC_ROOM1_WIDTH]), an immediate drop at WUC_ROOM1_WIDTH to the chamber-2
   * elliptical bowl (a in [WUC_ROOM1_WIDTH, WUC_ROOM1_WIDTH + WUC_CH2_WIDTH]), flat
   * continuation beyond; plus roughness.
   * @param a distance from P1 [m] (a >= 0)
   * @return floor depth [m]
   **/
  double underwaterCaveBathyValue( double a ) const;

  /**
   * Two-chamber ceiling altitude profile [m] at distance a [m] from P1: room-1 elliptical dome
   * (a in [0, WUC_ROOM1_WIDTH]), a flat continuation (WUC_CEIL_CONTINUATION) then a diagonal
   * ramp to WUC_CH2_CEIL_END at the chamber-2 far end (a = WUC_ROOM1_WIDTH + WUC_CH2_WIDTH),
   * flat beyond; plus roughness.
   * @param a distance from P1 [m] (a >= 0)
   * @return ceiling depth [m]
   **/
  double underwaterCaveCeilingValue( double a ) const;

  /**
   * Asserts the 3D long-format .bty carries exactly one bottom province whose geoacoustics
   * equal the SAND sediment (the uniform two-chamber bottom).
   * @param tbh the initialized TestBellhopWoss (two-chamber link)
   **/
  void assertUnderwaterCaveBathyProvinces( const std::shared_ptr<TestBellhopWoss>& tbh );

  vector<CoordZ> tx_coordz_vector;

  vector<CoordZ> rx_coordz_vector;

  CoordZPairVect coordz_pair_vector;

  vector<double> frequencies_vector;

  string db_path;

  string res_path;

  bool skip_single_tests_2D;

  bool skip_single_tests_3D;

  bool skip_mt_tests_2D;

  bool skip_mt_tests_3D;

  bool skip_avg_flags_tests;

  bool skip_protected_tests_2D;

  bool skip_protected_tests_3D;

  bool skip_mc_tests;

  bool skip_offcenter_tests_3D;

  bool skip_offcenter_tests_2D;

  bool skip_beam_count_tests;

  bool skip_auto_topbc_tests;

  bool skip_underwater_cave_tests;

  bool skip_ssp_leak_ab_tests;

  bool skip_fine_grid_shd_tests;

  bool skip_shd_v1_index_tests;

};

WossBellhopTest::WossBellhopTest()
: WossTest(),
  tx_coordz_vector(),
  rx_coordz_vector(),
  coordz_pair_vector(),
  frequencies_vector(),
  db_path(),
  res_path("./bh_test_out/"),
  skip_single_tests_2D(false),
  skip_single_tests_3D(false),
  skip_mt_tests_2D(false),
  skip_mt_tests_3D(false),
  skip_avg_flags_tests(false),
  skip_protected_tests_2D(false),
  skip_protected_tests_3D(false),
  skip_mc_tests(false),
  skip_offcenter_tests_3D(false),
  skip_offcenter_tests_2D(false),
  skip_beam_count_tests(false),
  skip_auto_topbc_tests(false),
  skip_underwater_cave_tests(false),
  skip_ssp_leak_ab_tests(false),
  skip_fine_grid_shd_tests(false),
  skip_shd_v1_index_tests(false)
{

}

void WossBellhopTest::doConfig() {
  setWossTestDebug(true);

  setWossRandomGenStream(WBT_CFG_RANDOM_SEED);

  setResDbCreatorDebug(false);
  setResDbDebug(false);
  setResDbUseBinary(false);
  setResDbUseTimeArr(false);
  setResDbUsePressure(false);
  setResDbFilePath(res_path);
  setResDbFileName("bh_test.bin");

  setWossDbManagerDebug(false);

  //db_path = "";

#if defined (WOSS_NETCDF_SUPPORT)
  if (db_path != "") {
    setSedimDeck41DbType(DECK41DbType::DECK41_DB_V2_TYPE);
    setSedimDbCoordFilePath(db_path + "/seafloor_sediment/DECK41_V2_coordinates.nc");
    setSedimDbMarsdenFilePath(db_path + "seafloor_sediment/DECK41_V2_marsden_square.nc");
    setSedimDbMarsdenOneFilePath(db_path + "seafloor_sediment/DECK41_V2_marsden_one_degree.nc");

    setSspDbFilePath(db_path + "/ssp/WOA2023/WOA2023_SSP_June.nc");
#if defined (WOSS_NETCDF4_SUPPORT)
    setSspWoaDbType(WOADbType::WOA_DB_TYPE_2013);
#endif // defined (WOSS_NETCDF4_SUPPORT)
    setBathyDbFilePath(db_path + "bathymetry/GEBCO_2026_sub_ice.nc");
    setBathyDbGebcoFormat(GEBCO_BATHY_TYPE::GEBCO_2D_15_SECONDS_BATHY_TYPE);
  }
#endif // defined (WOSS_NETCDF_SUPPORT)

  //setWossBellhopPath();
  setWossBellhopBinName(BellhopWoss::WOSS_BELLHOP_BIN_NAME);
  //setWossBellhopBinName(BellhopWoss::WOSS_BELLHOPCXX_BIN_NAME);
  //setWossBellhopBinName(BellhopWoss::WOSS_BELLHOPCUDA_BIN_PATH);
  setWossCreatorDebug(false);
  setWossWorkDirPath(res_path);
  setWossClearWorkDir(false);
  setWossDebug(false);
  setWossSimTime(SimTime(Time(WBT_CFG_SIM_DAY, WBT_CFG_SIM_MONTH, WBT_CFG_SIM_YEAR), Time(WBT_CFG_SIM_DAY, WBT_CFG_SIM_MONTH, WBT_CFG_SIM_YEAR)));
  setWossEvolutionTimeQuantum(WBT_CFG_EVOLUTION_QUANTUM);
  setWossTotalRuns(WBT_CFG_TOTAL_RUNS);
  setWossFrequencyStep(WBT_CFG_FREQUENCY_STEP);
  setWossTotalRangeSteps(WBT_CFG_TOTAL_RANGE_STEPS);
  setWossTxMinDepthOffset(WBT_CFG_TX_MIN_DEPTH_OFFSET);
  setWossTxMaxDepthOffset(WBT_CFG_TX_MAX_DEPTH_OFFSET);
  setWossTotalTransmitters(WBT_CFG_TOTAL_TRANSMITTERS);
  setWossTotalRxDepths(WBT_CFG_TOTAL_RX_DEPTHS);
  setWossRxMinDepthOffset(WBT_CFG_RX_MIN_DEPTH_OFFSET);
  setWossRxMaxDepthOffset(WBT_CFG_RX_MAX_DEPTH_OFFSET);
  setWossTotalRxRanges(WBT_CFG_TOTAL_RX_RANGES);
  setWossRxMinRangeOffset(WBT_CFG_RX_MIN_RANGE_OFFSET);
  setWossRxMaxRangeOffset(WBT_CFG_RX_MAX_RANGE_OFFSET);
  setWossTotalRays(WBT_CFG_TOTAL_RAYS);
  setWossMinAngle(WBT_CFG_MIN_ANGLE);
  setWossMaxAngle(WBT_CFG_MAX_ANGLE);
  setWossUseThorpeAtt(true);
  setWossSspDepthPrecision(WBT_CFG_SSP_DEPTH_PRECISION);
  setWossNormalizedSspDepthSteps(WBT_CFG_NORMALIZED_SSP_DEPTH_STEPS);
  setWossBellhopMode("a");
  setWossBellhopBeamOptions("B");
  setWossBellhopBathyType("LL");
  setWossBellhopBathyMethod("D");
  setWossBellhopAltimType("L");
  setWossBellhopArraySyntax(BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2);
  setWossBellhopShdSyntax(BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1);
  setWossYRange3D(WBT_CFG_Y_RANGE_3D);
  setWossYSteps3D(WBT_CFG_Y_STEPS_3D);
  setWossBoxX3D(WBT_CFG_BOX_X_3D);
  setWossBoxY3D(WBT_CFG_BOX_Y_3D);
  setWossBoxRange(WBT_CFG_BOX_RANGE);
  setWossBoxDepth(WBT_CFG_BOX_DEPTH);
  setWossMinThetaRx3D(WBT_CFG_MIN_THETA_RX_3D);
  setWossMaxThetaRx3D(WBT_CFG_MAX_THETA_RX_3D);
  setWossThetaStepsRx3D(WBT_CFG_THETA_STEPS_RX_3D);
  setWossMinBetaTx3D(WBT_CFG_MIN_BETA_TX_3D);
  setWossMaxBetaTx3D(WBT_CFG_MAX_BETA_TX_3D);
  setWossBetaStepsTx3D(WBT_CFG_BETA_STEPS_TX_3D);
  setWossManagerDebug(false);
  setWossManagerTimeEvoActive(false);
  setWossManagerThreads(WBT_CFG_MANAGER_THREADS);
  setWossManagerSpaceSampling(WBT_CFG_MANAGER_SPACE_SAMPLING);
  setWossManagerUseThreadPool(false);
  setWossManagerUseMultiThread(true);
  setWossManagerTimeArrAvg(false);
  setWossManagerPressureAvg(false);

  tx_coordz_vector.emplace_back(CoordZ(WBT_SCENARIO_TX_LAT, WBT_SCENARIO_TX_LONG, WBT_SCENARIO_TX_DEPTH));
  rx_coordz_vector.emplace_back(CoordZ(WBT_SCENARIO_RX_LAT, WBT_SCENARIO_RX_LONG, WBT_SCENARIO_RX_DEPTH));

  coordz_pair_vector.clear();
  for (int i = 0; i < WBT_PAIR_COUNT; ++i)
  {
    coordz_pair_vector.push_back(make_pair<CoordZ, CoordZ>(CoordZ(WBT_PAIR_TX_LAT, WBT_PAIR_TX_LONG, WBT_PAIR_TX_DEPTH),
                                                           CoordZ(WBT_PAIR_TX_LAT, WBT_PAIR_RX_LONG[i], WBT_PAIR_RX_DEPTH[i])));
  }

  for (int i = 0; i < WBT_FREQ_COUNT; ++i)
  {
    frequencies_vector.emplace_back(WBT_FREQ_START_HZ + i*WBT_FREQ_STEP_HZ);
  }

  skip_single_tests_2D = false;
  skip_single_tests_3D = false;
  skip_mt_tests_2D = false;
  skip_mt_tests_3D = false;
  skip_avg_flags_tests = false;
  skip_protected_tests_2D = false;
  skip_protected_tests_3D = false;
  skip_mc_tests = false;
  skip_offcenter_tests_3D = false;
  skip_offcenter_tests_2D = false;
  skip_beam_count_tests = false;
  skip_auto_topbc_tests = false;
  skip_underwater_cave_tests = false;
  skip_ssp_leak_ab_tests = false;
  skip_fine_grid_shd_tests = false;
  skip_shd_v1_index_tests = false;
}

void WossBellhopTest::doInit() {
  if (db_path == "") {
    // Cave scenario: a single cave-centered, circle-symmetric world map stored once at the
    // cave origin P0 (== tx) with the all-bearings sentinel bearing -190.0. The per-corridor
    // bathymetry/sediment/altimetry is replaced by radial lines keyed at P0.

    setupCaveWorld();
  }
}

void WossBellhopTest::setupCaveWorld() {
  const CoordZ tx_coordz( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG, WBT_CAVE_TX_DEPTH );

  setupCaveSsp( tx_coordz );

  setupCaveBathymetry( tx_coordz );

  setupCaveAltimetry( tx_coordz );

  setupCaveSediment( tx_coordz );
}

void WossBellhopTest::setupCaveSsp( const CoordZ& tx_coordz ) {
  // ---- SSP placement ----
  const CoordZ rx_coordz( WBT_CAVE_REF_LAT, WBT_CAVE_RX_LONG, WBT_CAVE_RX_DEPTH );
  const double D = tx_coordz.getGreatCircleDistance( rx_coordz );   // sink distance [m]
  const double ssp_outside_range = WBT_CAVE_RADIUS + WBT_CAVE_SSP_OUTSIDE_FRACTION * ( D - WBT_CAVE_RADIUS );         // outside, 1/4 rim->sink

  // ---- Step 2: two SSPs stored at P0 / all-bearings (inside + outside) ----
  // The inside profile is stored as a range LINE over [WBT_CAVE_SSP_INSIDE_RANGE, WBT_CAVE_RADIUS] so the
  // nearest-range selection boundary sits at midpoint(WBT_CAVE_RADIUS, ssp_outside_range) and the
  // cave interior is fully covered by the inside profile. Identical profiles at multiple ranges
  // are non-lossily deduplicated downstream (ssp_pos_index_3D keeps per-position resolution).
  for (int i = 0; i < WBT_CAVE_SSP_INSIDE_SAMPLES; ++i) {
    const double r = WBT_CAVE_SSP_INSIDE_RANGE
                   + ( WBT_CAVE_RADIUS - WBT_CAVE_SSP_INSIDE_RANGE ) * i / ( WBT_CAVE_SSP_INSIDE_SAMPLES - 1 );
    woss_db_manager->setCustomSSP( WBT_CAVE_SSP_INSIDE_STRING, tx_coordz, WBT_CAVE_ALL_BEARINGS, r );  // inside cave
  }
  woss_db_manager->setCustomSSP( WBT_CAVE_SSP_OUTSIDE_STRING, tx_coordz, WBT_CAVE_ALL_BEARINGS, ssp_outside_range );  // outside, 1/4 rim->sink
}

double WossBellhopTest::caveBathyValue( double a ) const {
  // Radial profile helper (pure function of a = |r|, a in [0, WBT_CAVE_MAX_REQ]): bathymetry [m].
  double rough = 0.0;
  if ( WBT_CAVE_ROUGHNESS_AMP != 0.0 ) {
    rough = WBT_CAVE_ROUGHNESS_AMP * std::sin( 2.0 * M_PI * a / WBT_CAVE_ROUGHNESS_WL1 )
          + 0.5 * WBT_CAVE_ROUGHNESS_AMP * std::sin( 2.0 * M_PI * a / WBT_CAVE_ROUGHNESS_WL2 + WBT_CAVE_ROUGHNESS_PHASE );
  }
  if ( a >= WBT_CAVE_MAX_REQ )
    return WBT_CAVE_BATHY_OPEN_START_DEPTH + rough;
  else if ( a >= WBT_CAVE_RADIUS )
    return WBT_CAVE_BATHY_OPEN_END_DEPTH + ( WBT_CAVE_BATHY_OPEN_START_DEPTH - WBT_CAVE_BATHY_OPEN_END_DEPTH )
             * ( a - WBT_CAVE_RADIUS ) / ( WBT_CAVE_MAX_REQ - WBT_CAVE_RADIUS ) + rough;
  else if ( a >= WBT_CAVE_RADIUS - WBT_CAVE_RIM_SHELF_WIDTH )
    return WBT_CAVE_BATHY_OPEN_END_DEPTH + rough;                                    // rim shelf, flat
  else
    return WBT_CAVE_BATHY_OPEN_END_DEPTH + ( WBT_CAVE_FLOOR_CENTER_DEPTH - WBT_CAVE_BATHY_OPEN_END_DEPTH )
             * ( ( WBT_CAVE_RADIUS - WBT_CAVE_RIM_SHELF_WIDTH - a ) / ( WBT_CAVE_RADIUS - WBT_CAVE_RIM_SHELF_WIDTH ) ) + rough;
}

double WossBellhopTest::caveCeilingValue( double a ) const {
  // Radial profile helper (pure function of a = |r|, a in [0, WBT_CAVE_MAX_REQ]): ceiling altitude [m].
  double rough = 0.0;
  if ( WBT_CAVE_ROUGHNESS_AMP != 0.0 ) {
    rough = WBT_CAVE_ROUGHNESS_AMP * std::sin( 2.0 * M_PI * a / WBT_CAVE_ROUGHNESS_WL1 )
          + 0.5 * WBT_CAVE_ROUGHNESS_AMP * std::sin( 2.0 * M_PI * a / WBT_CAVE_ROUGHNESS_WL2 + WBT_CAVE_ROUGHNESS_PHASE );
  }
  if ( a >= WBT_CAVE_MAX_REQ )
    return rough;
  else if ( a >= WBT_CAVE_RADIUS )
    return WBT_CAVE_CEILING_RIM_DEPTH + ( 0.0 - WBT_CAVE_CEILING_RIM_DEPTH )
             * ( a - WBT_CAVE_RADIUS ) / ( WBT_CAVE_MAX_REQ - WBT_CAVE_RADIUS ) + rough;
  else if ( a >= WBT_CAVE_RADIUS - WBT_CAVE_RIM_SHELF_WIDTH )
    return WBT_CAVE_CEILING_RIM_DEPTH + rough;                                       // flat
  else
    return WBT_CAVE_CEILING_RIM_DEPTH + ( WBT_CAVE_CEILING_CENTER_DEPTH - WBT_CAVE_CEILING_RIM_DEPTH )
             * ( ( WBT_CAVE_RADIUS - WBT_CAVE_RIM_SHELF_WIDTH - a ) / ( WBT_CAVE_RADIUS - WBT_CAVE_RIM_SHELF_WIDTH ) ) + rough;
}

void WossBellhopTest::setupCaveBathymetry( const CoordZ& tx_coordz ) {
  // ---- Step 5: single radial bathymetry line (depth >= 0) at P0 / all-bearings ----
  std::ostringstream bathy_oss;
  bathy_oss << ( WBT_CAVE_N_STEPS + 1 );
  for ( int i = 0; i <= WBT_CAVE_N_STEPS; ++i ) {
    const double r = -WBT_CAVE_MAX_REQ + ( 2.0 * WBT_CAVE_MAX_REQ / WBT_CAVE_N_STEPS ) * i;
    bathy_oss << "|" << r << "|" << caveBathyValue( std::abs( r ) );
  }
  woss_db_manager->setCustomBathymetry( bathy_oss.str(), tx_coordz, WBT_CAVE_ALL_BEARINGS );
}

void WossBellhopTest::setupCaveAltimetry( const CoordZ& tx_coordz ) {
  // ---- Step 6: single value-based radial altimetry line at P0 / all-bearings ----
  std::ostringstream alt_oss;
  alt_oss << ( WBT_CAVE_N_STEPS + 1 );
  for ( int i = 0; i <= WBT_CAVE_N_STEPS; ++i ) {
    const double r = -WBT_CAVE_MAX_REQ + ( 2.0 * WBT_CAVE_MAX_REQ / WBT_CAVE_N_STEPS ) * i;
    alt_oss << "|" << r << "|" << caveCeilingValue( std::abs( r ) );
  }
  woss_db_manager->setCustomAltimetryVal( alt_oss.str(), tx_coordz, WBT_CAVE_ALL_BEARINGS );
}

void WossBellhopTest::setupCaveSediment( const CoordZ& tx_coordz ) {
  // ---- Step 7: per-range radial sediment at P0 / all-bearings ----
  for ( int i = 0; i <= WBT_CAVE_N_STEPS; ++i ) {
    const double r = -WBT_CAVE_MAX_REQ + ( 2.0 * WBT_CAVE_MAX_REQ / WBT_CAVE_N_STEPS ) * i;
    const double a = std::abs( r );
    if ( a <= WBT_CAVE_RADIUS ) {
      woss_db_manager->setCustomSediment( SedimentHardBottom(), tx_coordz, WBT_CAVE_ALL_BEARINGS, r, SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );
      woss_db_manager->setCustomSediment( SedimentHardBottom(), tx_coordz, WBT_CAVE_ALL_BEARINGS, r, SedimentReqType::SEDIMENT_REQ_TYPE_TOP );
    } else {
      woss_db_manager->setCustomSediment( SedimentClay(),      tx_coordz, WBT_CAVE_ALL_BEARINGS, r, SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );
      // Top sediment follows the ceiling profile (D1 fix): cave-ceiling rock wherever the
      // ceiling is non-zero (roof-slope keys 540/660/780), open-sea AIR where it vanishes
      // (key 900) — the top-sediment nearest-key boundary (840 m) then coincides with the
      // ceiling zero-boundary, so the written province grid is consistent with the ceiling
      // values by construction (ceiling != 0 <=> HARD_BOTTOM province).
      if ( caveCeilingValue( a ) != 0.0 ) {
        woss_db_manager->setCustomSediment( SedimentHardBottom(), tx_coordz, WBT_CAVE_ALL_BEARINGS, r, SedimentReqType::SEDIMENT_REQ_TYPE_TOP );
      } else {
        woss_db_manager->setCustomSediment( SedimentAir(),        tx_coordz, WBT_CAVE_ALL_BEARINGS, r, SedimentReqType::SEDIMENT_REQ_TYPE_TOP );
      }
    }
  }
}


double WossBellhopTest::underwaterCaveRoughness( double a ) const {
  return WUC_ROUGH_AMP * ( std::sin( 2.0 * M_PI * a / WUC_ROUGH_WL1 ) + 0.5 * std::sin( 2.0 * M_PI * a / WUC_ROUGH_WL2 + WUC_ROUGH_PHASE ) );
}


double WossBellhopTest::underwaterCaveBathyValue( double a ) const {
  const double room1_half = WUC_ROOM1_WIDTH / 2.0;
  const double room1_centre = room1_half;
  const double ch2_start = WUC_ROOM1_WIDTH;
  const double ch2_half = WUC_CH2_WIDTH / 2.0;
  const double ch2_centre = WUC_ROOM1_WIDTH + ch2_half;
  const double ch2_end = WUC_ROOM1_WIDTH + WUC_CH2_WIDTH;

  // Elliptical shape factors (0 at the interval ends, 1 at the centre); clamped against the
  // floating-point negative-under-sqrt at the endpoints.
  const double s1 = std::sqrt( std::max( 0.0, 1.0 - std::pow( ( a - room1_centre ) / room1_half, 2.0 ) ) );
  const double s2 = std::sqrt( std::max( 0.0, 1.0 - std::pow( ( a - ch2_centre ) / ch2_half, 2.0 ) ) );

  double floor_depth = 0.0;

  if ( a >= ch2_end ) {
    floor_depth = WUC_CH2_FLOOR_EDGE;                                                    // flat continuation beyond chamber 2
  } else if ( a >= ch2_start ) {
    floor_depth = WUC_CH2_FLOOR_EDGE + ( WUC_CH2_FLOOR_CENTER - WUC_CH2_FLOOR_EDGE ) * s2;  // chamber-2 elliptical bowl
  } else {
    floor_depth = WUC_ROOM1_FLOOR_EDGE + ( WUC_ROOM1_FLOOR_CENTER - WUC_ROOM1_FLOOR_EDGE ) * s1;  // room-1 elliptical bowl
  }

  return floor_depth + underwaterCaveRoughness( a );
}


double WossBellhopTest::underwaterCaveCeilingValue( double a ) const {
  const double room1_half = WUC_ROOM1_WIDTH / 2.0;
  const double room1_centre = room1_half;
  const double ch2_start = WUC_ROOM1_WIDTH;
  const double ch2_end = WUC_ROOM1_WIDTH + WUC_CH2_WIDTH;
  const double ramp_start = WUC_ROOM1_WIDTH + WUC_CEIL_CONTINUATION;
  const double ramp_span = WUC_CH2_WIDTH - WUC_CEIL_CONTINUATION;

  const double s1 = std::sqrt( std::max( 0.0, 1.0 - std::pow( ( a - room1_centre ) / room1_half, 2.0 ) ) );

  double ceiling = 0.0;

  if ( a >= ch2_end ) {
    ceiling = WUC_CH2_CEIL_END;                                                           // flat continuation beyond chamber 2
  } else if ( a >= ramp_start ) {
    ceiling = WUC_ROOM1_CEIL_EDGE + ( WUC_CH2_CEIL_END - WUC_ROOM1_CEIL_EDGE ) * ( a - ramp_start ) / ramp_span;  // diagonal ramp
  } else if ( a >= ch2_start ) {
    ceiling = WUC_ROOM1_CEIL_EDGE;                                                        // flat continuation past the drop
  } else {
    ceiling = WUC_ROOM1_CEIL_EDGE - ( WUC_ROOM1_CEIL_EDGE - WUC_ROOM1_CEIL_CENTER ) * s1; // room-1 elliptical dome
  }

  return ceiling + underwaterCaveRoughness( a );
}


void WossBellhopTest::setupUnderwaterCaveSsp( const CoordZ& p1_coordz ) {
  // Single uniform profile for the whole cave: range key 0.0 is the only key, so it resolves
  // every query (one profile -> inline 'C' .env profile, no .ssp file).
  woss_db_manager->setCustomSSP( WUC_SSP_STRING, p1_coordz, WBT_CAVE_ALL_BEARINGS, 0.0 );
}


void WossBellhopTest::setupUnderwaterCaveBathymetry( const CoordZ& p1_coordz ) {
  // ---- Two-chamber radial bathymetry line at P1 / all-bearings (circle-symmetric f(|r|)) ----
  std::ostringstream bathy_oss;
  bathy_oss << ( WUC_N_STEPS + 1 );
  for ( int i = 0; i <= WUC_N_STEPS; ++i ) {
    const double r = -WUC_MAX_REQ + ( 2.0 * WUC_MAX_REQ / WUC_N_STEPS ) * i;
    bathy_oss << "|" << r << "|" << underwaterCaveBathyValue( std::abs( r ) );
  }
  woss_db_manager->setCustomBathymetry( bathy_oss.str(), p1_coordz, WBT_CAVE_ALL_BEARINGS );
}


void WossBellhopTest::setupUnderwaterCaveAltimetry( const CoordZ& p1_coordz ) {
  // ---- Two-chamber radial altimetry line at P1 / all-bearings (circle-symmetric f(|r|)) ----
  std::ostringstream alt_oss;
  alt_oss << ( WUC_N_STEPS + 1 );
  for ( int i = 0; i <= WUC_N_STEPS; ++i ) {
    const double r = -WUC_MAX_REQ + ( 2.0 * WUC_MAX_REQ / WUC_N_STEPS ) * i;
    alt_oss << "|" << r << "|" << underwaterCaveCeilingValue( std::abs( r ) );
  }
  woss_db_manager->setCustomAltimetryVal( alt_oss.str(), p1_coordz, WBT_CAVE_ALL_BEARINGS );
}


void WossBellhopTest::setupUnderwaterCaveSediment( const CoordZ& p1_coordz ) {
  // ---- Uniform two-chamber sediment: SAND bottom + ROCKS/CHALK top at every range key ----
  // (no conditional: the 3D bottom grid is one SAND province and the 3D top grid is one CHALK
  // type, so the single-sediment top-BC 'A' record path is exercised).
  for ( int i = 0; i <= WUC_N_STEPS; ++i ) {
    const double r = -WUC_MAX_REQ + ( 2.0 * WUC_MAX_REQ / WUC_N_STEPS ) * i;
    woss_db_manager->setCustomSediment( SedimentSand(),  p1_coordz, WBT_CAVE_ALL_BEARINGS, r, SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );
    woss_db_manager->setCustomSediment( SedimentRocks(), p1_coordz, WBT_CAVE_ALL_BEARINGS, r, SedimentReqType::SEDIMENT_REQ_TYPE_TOP );
  }
}


void WossBellhopTest::runUnderwaterCaveTests() {
  WOSS_TEST_TIMING_SCOPE()
  auto curr_woss_manager = woss_controller->getWossManager();

  if ( curr_woss_manager == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  // 1. Install the two-chamber cave world at P1 (alongside P0 — no erase; nearest-generator
  //    resolution keeps the two worlds separate).
  const CoordZ p1_coordz( WUC_P1_LAT, WUC_P1_LONG, WUC_P1_DEPTH );

  setupUnderwaterCaveSsp( p1_coordz );
  setupUnderwaterCaveBathymetry( p1_coordz );
  setupUnderwaterCaveAltimetry( p1_coordz );
  setupUnderwaterCaveSediment( p1_coordz );

  // 2. Node positions along the link bearing from P1 — tx node below ceiling, rx nodes at mid-chamber depth (halfway
  //    between the local ceiling and the resolved seafloor). Radii snap to grid keys.
  const double bearing_rad = WUC_LINK_BEARING * M_PI / 180.0;
  const Coord tx_h = Coord::getCoordFromBearing( p1_coordz, bearing_rad, WUC_TX_RADIUS );
  const double tx_depth = ( underwaterCaveCeilingValue( WUC_TX_RADIUS ) * 0.8 + underwaterCaveBathyValue( WUC_TX_RADIUS ) * 0.2 );
  const CoordZ tx_coordz( tx_h, tx_depth );
  const Coord rx_h = Coord::getCoordFromBearing( p1_coordz, bearing_rad, WUC_RX_RADIUS );
  const double rx_depth = ( underwaterCaveCeilingValue( WUC_RX_RADIUS ) + underwaterCaveBathyValue( WUC_RX_RADIUS ) ) / 2.0;
  const CoordZ rx_coordz( rx_h, rx_depth );

  // Reciprocal launch fan for this link: the same full -89..89 deg fan. Stored per (tx, rx) pair on
  // the creator and applied to the BellhopWoss it builds; it persists across both sub-runs (the
  // manager reset does not touch the creator's ccangles_map).
  bellhop_creator->setAngles( CustomAngles( WUC_TX_MIN_ANGLE, WUC_TX_MAX_ANGLE ), tx_coordz, rx_coordz );

  // 3. 2D sub-run: short altimetry "L" over the uniform CHALK top must still get .env top BC 'A'
  //    + the CHALK halfspace record (the woss-ati single-sediment top-BC rule).
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "underwater_cave_2D/");
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_2D);
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("D");
  bellhop_creator->setAltimetryType("L");

  auto time_arr_2D = curr_woss_manager->getWossTimeArr( tx_coordz, rx_coordz, WUC_FREQ_HZ, WUC_FREQ_HZ );

  if ( time_arr_2D == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if ( time_arr_2D->isConvertedFromPressure() == true ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
  }

  auto tbh_2D = std::dynamic_pointer_cast<TestBellhopWoss>( curr_woss_manager->getActiveWoss( tx_coordz, rx_coordz, WUC_FREQ_HZ, WUC_FREQ_HZ ) );

  if ( tbh_2D == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  assertTopHalfspaceRule( tbh_2D, readFileLines( tbh_2D->getBellhopEnvFilePath() ), "underwater-cave-2d" );

  // 4. 3D sub-run: short altimetry "RS" — same single-sediment 'A' + CHALK record rule.
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "underwater_cave_3D/");
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_3D);
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("R");
  bellhop_creator->setAltimetryType("RS");

  auto time_arr_3D = curr_woss_manager->getWossTimeArr( tx_coordz, rx_coordz, WUC_FREQ_HZ, WUC_FREQ_HZ );

  if ( time_arr_3D == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if ( time_arr_3D->isConvertedFromPressure() == true ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
  }

  auto tbh_3D = std::dynamic_pointer_cast<TestBellhopWoss>( curr_woss_manager->getActiveWoss( tx_coordz, rx_coordz, WUC_FREQ_HZ, WUC_FREQ_HZ ) );

  if ( tbh_3D == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  assertTopHalfspaceRule( tbh_3D, readFileLines( tbh_3D->getBellhopEnvFilePath() ), "underwater-cave-3d" );

  // 5. Pin the uniform 3D top grid: exactly one distinct type, and it is CHALK (SedimentRocks).
  const Sediment* top = BellhopWoss::selectSingleTopSediment3D( tbh_3D->getSedimentGrid3DTop() );

  if ( top == nullptr ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "underwater-cave-3d: the 3D top sediment grid is not uniform (the single-sediment 'A' path was not exercised)");
  }

  if ( top->getType() != SedimentRocks().getType() ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "underwater-cave-3d: the single top sediment type is not CHALK");
  }

  // 6. .bty (3D): exactly one bottom province, geoacoustics == SAND.
  assertUnderwaterCaveBathyProvinces( tbh_3D );

  // 7. Node water-column containment (each node strictly between its local ceiling and floor).
  if ( underwaterCaveCeilingValue( WUC_TX_RADIUS ) >= tx_coordz.getDepth() || tx_coordz.getDepth() >= underwaterCaveBathyValue( WUC_TX_RADIUS ) ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "underwater-cave: node1 is not inside the room-1 water column");
  }

  if ( underwaterCaveCeilingValue( WUC_RX_RADIUS ) >= rx_coordz.getDepth() || rx_coordz.getDepth() >= underwaterCaveBathyValue( WUC_RX_RADIUS ) ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "underwater-cave: node2 is not inside the chamber-2 water column");
  }

  if ( debug ) {
    cout << "underwater-cave: D = " << tx_coordz.getGreatCircleDistance( rx_coordz )
         << " m; node1 depth = " << tx_coordz.getDepth() << " m; node2 depth = " << rx_coordz.getDepth() << " m" << endl;
  }
}


void WossBellhopTest::assertUnderwaterCaveBathyProvinces( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 3D long-format .bty: type 'RL', exactly one bottom province, geoacoustics == SAND.
  std::vector<std::string> bty_lines = readFileLines( tbh->getBathymetryFilePath() );

  if ( bty_lines.size() < 5 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::string& type_line = bty_lines[0];
  const std::size_t first_ns = type_line.find_first_not_of( " \t" );
  const std::size_t last_ns = type_line.find_last_not_of( " \t\r" );
  const std::string trimmed_type = ( first_ns == std::string::npos ) ? std::string() : type_line.substr( first_ns, last_ns - first_ns + 1 );

  if ( trimmed_type != "RL" ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "underwater-cave: bathymetry type line is not 'RL'");
  }

  [[maybe_unused]] const std::size_t nx = parseInt( bty_lines[1], "underwater-cave", ".bty nx header" );
  const std::size_t ny = parseInt( bty_lines[3], "underwater-cave", ".bty ny header" );

  if ( bty_lines.size() < 5 + 2 * ny + 1 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "underwater-cave: bathymetry file truncated before the province count");
  }

  const std::size_t num_provinces = parseInt( bty_lines[5 + 2 * ny], "underwater-cave", ".bty province count" );

  if ( num_provinces != 1 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( "underwater-cave: expected exactly one bottom province (uniform SAND), got " + std::to_string( num_provinces ) ).c_str() );
  }

  const std::vector<double> tokens = tokensDoubles( bty_lines[6 + 2 * ny], 5, "underwater-cave", ".bty province geoacoustics" );

  // Expected geoacoustics: the SedimentSand class values directly (single source of truth).
  const SedimentSand sand;
  const std::vector<double> expected = tokensDoubles( sand.getStringValues(), 5, "underwater-cave", "SedimentSand values" );

  for ( std::size_t k = 0; k < 5; ++k ) {
    checkClose( tokens[k], expected[k], "underwater-cave", "SAND province geoacoustic token " + std::to_string( k ) );
  }
}


void WossBellhopTest::runSspLeakAbTests() {
  WOSS_TEST_TIMING_SCOPE()

  if (debug)
    cout << "Test: SSP six-column leak A/B regression..." << endl;

  auto curr_woss_manager = woss_controller->getWossManager();

  if (curr_woss_manager == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  // Minimal two-node world at P_AB (> 4 km from the cave worlds P0/P1: the nearest-generator
  // resolution keeps the two worlds separate). Flat isovelocity water column, uniform SAND
  // bottom and uniform CHALK top (alphaI = 0.1 dB/wavelength: the Bellhop top-halfspace record
  // leak trigger). No altimetry is installed: run A reaches top BC 'A' through the uniform
  // non-air top, run B (top sediment erased) through the vacuum top.
  const CoordZ p_ab( WLA_P_LAT, WLA_P_LONG, WLA_P_DEPTH );
  const CoordZ tx_coordz( WLA_P_LAT, WLA_P_LONG, WLA_NODE_DEPTH );
  const Coord rx_h = Coord::getCoordFromBearing( p_ab, 0.0, WLA_LINK_M );   // due north
  const CoordZ rx_coordz( rx_h, WLA_NODE_DEPTH );

  const std::vector<std::pair<BellhopModel, const char*>> modes = {
    std::make_pair( BellhopModel::BELLHOP_2D, "2D" ),
    std::make_pair( BellhopModel::BELLHOP_3D, "3D" )
  };

  for ( const auto& mode_entry : modes ) {
    const BellhopModel mode = mode_entry.first;
    const std::string mode_tag = mode_entry.second;
    const bool is_2d = ( mode == BellhopModel::BELLHOP_2D );

    // Minimal two-node world at P_AB (> 4 km from the cave worlds P0/P1: the nearest-generator
    // resolution keeps the two worlds separate). Flat isovelocity water column, uniform SAND
    // bottom and uniform CHALK top (alphaI = 0.1 dB/wavelength: the Bellhop top-halfspace record
    // leak trigger). No altimetry is installed: run A reaches top BC 'A' through the uniform
    // non-air top, run B (top sediment erased) through the vacuum top. Installed per mode
    // iteration and torn down at its end: no custom-data state leaks between the 2D and 3D runs.
    if (woss_db_manager->setCustomSSP( WLA_SSP_STRING, p_ab, WBT_CAVE_ALL_BEARINGS, 0.0 ) == false
        || woss_db_manager->setCustomBathymetry( WLA_BATHY_STRING, p_ab, WBT_CAVE_ALL_BEARINGS ) == false
        || woss_db_manager->setCustomSediment( SedimentSand(), p_ab, WBT_CAVE_ALL_BEARINGS, 0.0,
                                               SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM ) == false
        || woss_db_manager->setCustomSediment( SedimentRocks(), p_ab, WBT_CAVE_ALL_BEARINGS, 0.0,
                                               SedimentReqType::SEDIMENT_REQ_TYPE_TOP ) == false) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    // ---- Run A: uniform CHALK top -> top BC 'A' + record (alphaI = 0.1 pinned inside) ----
    curr_woss_manager->reset();

    bellhop_creator->setBhMode( "A" );
    bellhop_creator->setWrkDirPath( res_path + "ssp_leak_ab_" + mode_tag + "_a/" );
    bellhop_creator->setBellhopModel( mode );
    bellhop_creator->setBathymetryType( "LL" );
    bellhop_creator->setBathymetryMethod( ( is_2d == true ) ? "D" : "R" );
    bellhop_creator->setAltimetryType( ( is_2d == true ) ? "LS" : "RS" );
    bellhop_creator->setTotalRuns( 1 );   // no Monte Carlo

    auto time_arr_a = curr_woss_manager->getWossTimeArr( tx_coordz, rx_coordz, WLA_FREQ_HZ, WLA_FREQ_HZ );

    if (time_arr_a == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    if (time_arr_a->isConvertedFromPressure() == true) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    auto tbh_a = std::dynamic_pointer_cast<TestBellhopWoss>( curr_woss_manager->getActiveWoss( tx_coordz, rx_coordz, WLA_FREQ_HZ, WLA_FREQ_HZ ) );

    if (tbh_a == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
    }

    assertTopHalfspaceRule( tbh_a, readFileLines( tbh_a->getBellhopEnvFilePath() ), "leak-ab-" + mode_tag + "-a" );

    // Scenario pin: the top grid is uniform and the record carries the CHALK geoacoustics
    // (alphaI = 0.1 dB/wavelength) — the leak trigger must be present in run A.
    const Sediment* single_top_a = ( is_2d == true )
      ? BellhopWoss::selectSingleTopSediment2D( tbh_a->getSedimentGridTop() )
      : BellhopWoss::selectSingleTopSediment3D( tbh_a->getSedimentGrid3DTop() );

    if (single_top_a == nullptr) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( "leak-ab-" + mode_tag + ": the top sediment grid is not uniform (the 'A'+record path was not exercised)" ).c_str() );
    }

    if (single_top_a->getType() != SedimentRocks().getType()) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( "leak-ab-" + mode_tag + ": the single top sediment type is not CHALK (got " + single_top_a->getType() + ")" ).c_str() );
    }

    {
      const std::vector<std::string> env_lines_a = readFileLines( tbh_a->getBellhopEnvFilePath() );
      const std::string chalk_values = SedimentRocks().getStringValues();
      bool record_found = false;

      for ( const auto& line : env_lines_a ) {
        if ( line.find( "! TOP HALFSPACE" ) != std::string::npos ) {
          record_found = true;

          if ( line.find( chalk_values ) == std::string::npos ) {
            WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( "leak-ab-" + mode_tag + ": the top-halfspace record does not carry the CHALK geoacoustics" ).c_str() );
          }
        }
      }

      if (record_found == false) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( "leak-ab-" + mode_tag + ": no top-halfspace record found in the .env" ).c_str() );
      }
    }
    // ---- Run B: top sediment erased -> top BC 'V', no record ----
    woss_db_manager->eraseCustomSediment( p_ab, WBT_CAVE_ALL_BEARINGS, 0.0, SedimentReqType::SEDIMENT_REQ_TYPE_TOP );

    curr_woss_manager->reset();

    bellhop_creator->setBhMode( "A" );
    bellhop_creator->setWrkDirPath( res_path + "ssp_leak_ab_" + mode_tag + "_b/" );
    bellhop_creator->setBellhopModel( mode );
    bellhop_creator->setBathymetryType( "LL" );
    bellhop_creator->setBathymetryMethod( ( is_2d == true ) ? "D" : "R" );
    bellhop_creator->setAltimetryType( ( is_2d == true ) ? "LS" : "RS" );
    bellhop_creator->setTotalRuns( 1 );

    auto time_arr_b = curr_woss_manager->getWossTimeArr( tx_coordz, rx_coordz, WLA_FREQ_HZ, WLA_FREQ_HZ );

    if (time_arr_b == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    if (time_arr_b->isConvertedFromPressure() == true) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    auto tbh_b = std::dynamic_pointer_cast<TestBellhopWoss>( curr_woss_manager->getActiveWoss( tx_coordz, rx_coordz, WLA_FREQ_HZ, WLA_FREQ_HZ ) );

    if (tbh_b == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
    }

    assertTopHalfspaceRule( tbh_b, readFileLines( tbh_b->getBellhopEnvFilePath() ), "leak-ab-" + mode_tag + "-b" );

    // ---- Physics: the direct (minimum-delay) arrival level must agree within WLA_TOL_DB ----
    auto it_a = time_arr_a->begin();
    auto it_b = time_arr_b->begin();

    if (it_a == time_arr_a->end() || it_b == time_arr_b->end()) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( "leak-ab-" + mode_tag + ": empty TimeArr" ).c_str() );
    }

    const double amp_a = std::abs( it_a->second );
    const double amp_b = std::abs( it_b->second );

    if (amp_a <= 0.0 || amp_b <= 0.0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( "leak-ab-" + mode_tag + ": non-positive direct-arrival amplitude (A = " + std::to_string( amp_a ) + ", B = " + std::to_string( amp_b ) + ")" ).c_str() );
    }

    const double att_a = -20.0 * std::log10( amp_a );
    const double att_b = -20.0 * std::log10( amp_b );

    if (std::abs( att_a - att_b ) > WLA_TOL_DB) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          ( "leak-ab-" + mode_tag + ": direct-arrival level A('A'+CHALK record) = " + std::to_string( att_a )
                            + " dB vs B('V') = " + std::to_string( att_b ) + " dB differ by " + std::to_string( std::abs( att_a - att_b ) )
                            + " dB > " + std::to_string( WLA_TOL_DB ) + " - water-column SSP corruption (Bellhop top-halfspace record leak not neutralized)" ).c_str() );
    }

    if (debug)
      cout << "leak-ab " << mode_tag << ": direct delay = " << it_a->first << " s; level A = " << att_a << " dB; level B = " << att_b << " dB" << endl;

    // Teardown: erase every custom-data key installed at P_AB for this mode (no residue for
    // later phases and no state leak into the next mode iteration).
    woss_db_manager->eraseCustomSediment( p_ab, WBT_CAVE_ALL_BEARINGS, 0.0, SedimentReqType::SEDIMENT_REQ_TYPE_TOP );
    woss_db_manager->eraseCustomSediment( p_ab, WBT_CAVE_ALL_BEARINGS, 0.0, SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );
    woss_db_manager->eraseCustomSSP( p_ab, WBT_CAVE_ALL_BEARINGS, 0.0 );
    woss_db_manager->eraseCustomBathymetry( p_ab, WBT_CAVE_ALL_BEARINGS );
  }

  if (debug)
    cout << "SSP six-column leak A/B Tests Passed." << endl;
}


void WossBellhopTest::doRun() {
  WOSS_TEST_TIMING_SCOPE()
  auto curr_woss_manager = woss_controller->getWossManager();

  if (curr_woss_manager == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  if ( skip_single_tests_2D == false ) {
    runBroadbandTests2D( curr_woss_manager );
  }

  if ( skip_single_tests_2D == false ) {
    runSingleTests2D( curr_woss_manager );
  }

  if ( skip_avg_flags_tests == false ) {
    runAvgFlagsTests( curr_woss_manager );
  }

  if ( skip_mt_tests_2D == false ) {
    runMT2DTests( curr_woss_manager );
  }

  if ( skip_single_tests_3D == false ) {
    runSingleTests3D( curr_woss_manager );
  }

  if ( skip_mt_tests_3D == false ) {
    runMT3DTests( curr_woss_manager );
  }

  if ( skip_protected_tests_2D == false ) {
    testProtectedFunctions2D();
  }

  if ( skip_protected_tests_3D == false ) {
    testProtectedFunctions3D();
  }

  if ( skip_beam_count_tests == false ) {
    testCheckBeamCounts();
  }

  if ( skip_shd_v1_index_tests == false ) {
    testShdV1RangeIndexing();
  }

  if ( skip_auto_topbc_tests == false ) {
    testAutoTopBCRule();
  }

  if ( skip_ssp_leak_ab_tests == false ) {
    runSspLeakAbTests();
  }

  if ( skip_mc_tests == false ) {
    runMonteCarloTests();
  }

  if ( skip_offcenter_tests_3D == false ) {
    runOffCenter3DTests();
  }

  if ( skip_offcenter_tests_2D == false ) {
    runOffCenter2DTests();
  }

  if ( skip_underwater_cave_tests == false ) {
    runUnderwaterCaveTests();
  }

  if ( skip_fine_grid_shd_tests == false ) {
    runFineGridShdTests();
  }
}


void WossBellhopTest::runSingleTests2D( std::shared_ptr<WossManager>& curr_woss_manager ) {
  for (auto& tx_coordz : tx_coordz_vector) {
    for (auto& rx_coordz : rx_coordz_vector) {
      for (auto& freq : frequencies_vector) {
        if (debug) {
          cout << endl << endl;
          cout << "tx coordz = " << tx_coordz << endl;
          cout << "rx coordz = " << rx_coordz << endl;
          cout << "freq = " << freq << endl;
        }
        
        // we need to erase the current woss in order to run it again with different setting
        curr_woss_manager->reset();
        bellhop_creator->setBhMode("A");
        bellhop_creator->setWrkDirPath(res_path + "arr_asc/");
        // 2D tests with long altimetry if available
        bellhop_creator->setAltimetryType("LL");
        
        auto curr_time_arr_asc = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, freq, freq);
        
        if (curr_time_arr_asc == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (curr_time_arr_asc->isConvertedFromPressure() == true) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
        }

        auto press_temp_asc = SDefHandler::instance().createPressure( *curr_time_arr_asc );

        if (press_temp_asc == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        // we need to erase the current woss in order to run it again with Pressure setting
        curr_woss_manager->reset();
        bellhop_creator->setBhMode("a");
        bellhop_creator->setWrkDirPath(res_path + "arr_bin/");

        auto curr_time_arr_bin = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, freq, freq);
        
        if (curr_time_arr_bin == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (curr_time_arr_bin->isConvertedFromPressure() == true) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
        }

        auto press_temp_bin = SDefHandler::instance().createPressure( *curr_time_arr_bin );

        if (press_temp_bin == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        double diff = abs(press_temp_bin->getTxLossDb() - press_temp_asc->getTxLossDb());

        if (debug) {
          cout << "abs press diff = " << diff << endl;
        }

        if (diff > WBT_TL_DIFF_TOL_DB) {
          stringstream ss;
          ss << "abs press diff(" << diff << ")";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
        }

        // we need to erase the current woss in order to run it again with Pressure setting
        curr_woss_manager->reset();
        bellhop_creator->setBhMode("C");
        bellhop_creator->setWrkDirPath(res_path + "press_shd/");

        auto curr_time_arr_press = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, freq, freq);
        
        if (curr_time_arr_press == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (curr_time_arr_press->isConvertedFromPressure() == false) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
        }

        auto press_temp_shd = SDefHandler::instance().createPressure( *curr_time_arr_press );

        if (press_temp_shd == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        auto curr_pressure = curr_woss_manager->getWossPressure(tx_coordz, rx_coordz, freq, freq);

        if (curr_pressure == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (debug) {
          cout << endl;
          cout << "curr_time_arr_asc = " << (*curr_time_arr_asc) << endl;
          cout << "curr_time_arr_bin = " << (*curr_time_arr_bin) << endl;
          cout << "time_arr_asc TL = " << (*press_temp_asc) << endl;
          cout << "time_arr_bin TL = " << (*press_temp_bin) << endl;
          cout << "curr_time_arr_press = " << (*curr_time_arr_press) << endl;
          cout << "curr_pressure = " << (*curr_pressure) << endl;
        }

        diff = abs(press_temp_shd->getTxLossDb() - curr_pressure->getTxLossDb());

        if (debug) {
          cout << "abs press shd diff = " << diff << endl;
        }
        
        if ( diff > WBT_TL_DIFF_TOL_DB) {
          stringstream ss;
          ss << "abs press diff(" << diff << ")";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
        }

        // Cross-mode parity (point domain): ARR-derived pressure vs SHD-derived pressure, same .env
        double cross_diff_asc = abs(press_temp_asc->getTxLossDb() - press_temp_shd->getTxLossDb());
        double cross_diff_bin = abs(press_temp_bin->getTxLossDb() - press_temp_shd->getTxLossDb());

        if (debug) {
          cout << "cross-mode diff asc = " << cross_diff_asc << "; bin = " << cross_diff_bin << endl;
        }

        if (cross_diff_asc > WBT_CROSS_MODE_TOL_DB || cross_diff_bin > WBT_CROSS_MODE_TOL_DB) {
          stringstream ss;
          ss << "cross-mode diff asc(" << cross_diff_asc << ") bin(" << cross_diff_bin << ")";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
        }
      }
    }
  }
}


void WossBellhopTest::runBroadbandTests2D( std::shared_ptr<WossManager>& curr_woss_manager ) {
  WOSS_TEST_TIMING_SCOPE()

  for (auto& tx_coordz : tx_coordz_vector) {
    for (auto& rx_coordz : rx_coordz_vector) {
      if (debug) {
        cout << endl << endl;
        cout << "broadband: tx coordz = " << tx_coordz << endl;
        cout << "broadband: rx coordz = " << rx_coordz << endl;
        cout << "broadband: freq band = [" << frequencies_vector.front() << ", " << frequencies_vector.back() << "] Hz" << endl;
      }

      // we need to erase the current woss in order to run it again with different setting
      curr_woss_manager->reset();
      bellhop_creator->setBhMode("A");
      bellhop_creator->setWrkDirPath(res_path + "arr_asc_broadband/");
      // 2D tests with long altimetry if available
      bellhop_creator->setAltimetryType("LL");

      checkBroadbandVsSingles( curr_woss_manager, tx_coordz, rx_coordz );
    }
  }
}


void WossBellhopTest::checkBroadbandVsSingles( std::shared_ptr<WossManager>& curr_woss_manager, const CoordZ& tx_coordz, const CoordZ& rx_coordz ) {
  const double f_first = frequencies_vector.front();
  const double f_last = frequencies_vector.back();

  // The broadband query MUST be issued first: it populates the result DB and runs the Woss,
  // so the single-frequency queries below are served from the cache.
  auto bb = curr_woss_manager->getWossTimeArr( tx_coordz, rx_coordz, f_first, f_last );

  if (bb == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (bb->isValid() == false) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
  }

  if (bb->isConvertedFromPressure() == true) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
  }

  // Reference: the sum of the single-frequency queries over every grid frequency in the band
  auto curr_woss = curr_woss_manager->getActiveWoss( tx_coordz, rx_coordz, f_first, f_last );

  if (curr_woss == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  auto ref = SDefHandler::instance().createTimeArr();

  if (ref == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  for (const auto& freq : curr_woss->getFrequencies()) {
    if (freq < f_first || freq > f_last) {
      continue;
    }

    auto single = curr_woss_manager->getWossTimeArr( tx_coordz, rx_coordz, freq, freq );

    if (single == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    if (single->isValid() == false) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    *ref += *single;
  }

  if ((int) ref->size() != bb->size()) {
    stringstream ss;
    ss << "broadband tap count mismatch: broadband = " << bb->size() << "; sum of singles = " << ref->size();
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, ss.str().c_str());
  }

  // Per-tap comparison in sorted delay order (both maps are PDouble-keyed, ascending)
  auto it_bb = bb->begin();
  auto it_ref = ref->begin();

  for ( ; it_bb != bb->end() && it_ref != ref->end(); ++it_bb, ++it_ref) {
    checkClose( (double) it_bb->first, (double) it_ref->first, "broadband-2d", "broadband tap delay" );
    checkClose( it_bb->second.real(), it_ref->second.real(), "broadband-2d", "broadband tap real" );
    checkClose( it_bb->second.imag(), it_ref->second.imag(), "broadband-2d", "broadband tap imag" );
  }

  if (debug) {
    cout << "broadband-2d: taps = " << bb->size() << "; broadband = " << *bb << endl;
  }
}


void WossBellhopTest::runAvgFlagsTests( std::shared_ptr<WossManager>& curr_woss_manager ) {
  // -------------------------------------------------------------------------
  // Receiver-window averaging flag combinations (first pair, first frequency):
  // (true,true) must make TimeArr-derived and Pressure results consistent, and
  // cross-mode parity (ARR avg-domain vs SHD avg-domain) must hold.
  // -------------------------------------------------------------------------
  const CoordZ& tx_avg = tx_coordz_vector[0];
  const CoordZ& rx_avg = rx_coordz_vector[0];
  const double avg_freq = *frequencies_vector.begin();

  curr_woss_manager->setTimeArrAvgFlag(true);
  curr_woss_manager->setPressureAvgFlag(true);

  // (true, true) with the SHD reader: averaged TimeArr vs averaged Pressure
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("C");
  bellhop_creator->setWrkDirPath(res_path + "avg_flags_C/");

  auto ta_avg = curr_woss_manager->getWossTimeArr(tx_avg, rx_avg, avg_freq, avg_freq);
  auto pr_avg = curr_woss_manager->getWossPressure(tx_avg, rx_avg, avg_freq, avg_freq);

  if (ta_avg == nullptr || pr_avg == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  auto press_from_ta_avg = SDefHandler::instance().createPressure(*ta_avg);

  if (press_from_ta_avg == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  double diff_avg = abs(press_from_ta_avg->getTxLossDb() - pr_avg->getTxLossDb());

  if (debug) {
    cout << "avg-flags (C) TimeArr-vs-Pressure diff = " << diff_avg << endl;
  }

  if (diff_avg > WBT_TL_DIFF_TOL_DB) {
    stringstream ss;
    ss << "avg-flags (C) diff(" << diff_avg << ")";
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
  }

  // (true, *) with the ARR reader: averaged ARR TimeArr vs averaged SHD Pressure (cross-mode, avg domain)
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "avg_flags_A/");

  auto ta_avg_arr = curr_woss_manager->getWossTimeArr(tx_avg, rx_avg, avg_freq, avg_freq);

  if (ta_avg_arr == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  auto press_avg_arr = SDefHandler::instance().createPressure(*ta_avg_arr);

  if (press_avg_arr == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  curr_woss_manager->reset();
  bellhop_creator->setBhMode("C");
  bellhop_creator->setWrkDirPath(res_path + "avg_flags_C2/");

  auto pr_avg_shd = curr_woss_manager->getWossPressure(tx_avg, rx_avg, avg_freq, avg_freq);

  if (pr_avg_shd == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  double diff_avg_cross = abs(press_avg_arr->getTxLossDb() - pr_avg_shd->getTxLossDb());

  if (debug) {
    cout << "avg-flags cross-mode (A avg vs C avg) diff = " << diff_avg_cross << endl;
  }

  if (diff_avg_cross > WBT_CROSS_MODE_TOL_DB) {
    stringstream ss;
    ss << "avg-flags cross-mode diff(" << diff_avg_cross << ")";
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
  }

  // restore factory flags for the following passes
  curr_woss_manager->setTimeArrAvgFlag(false);
  curr_woss_manager->setPressureAvgFlag(false);
  curr_woss_manager->reset();
 }


void WossBellhopTest::runMT2DTests( std::shared_ptr<WossManager>& curr_woss_manager ) {
  if (debug) {
    cout << endl << endl;
    cout << "coordz_pair_vector size = " << coordz_pair_vector.size() << endl;
    cout << "freq = " << *frequencies_vector.begin() << endl;
  }

  // 2D tests with short altimetry if available
  bellhop_creator->setAltimetryType("L");

  // we need to erase the current woss in order to run it again with different setting
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "arr_asc_MT/");

  // Broadband regression on the MT manager (the same object curr_wm_MT is cast to below):
  // exercises the WossManagerResDbMT single-pair loop site.
  checkBroadbandVsSingles( curr_woss_manager, tx_coordz_vector.front(), rx_coordz_vector.front() );

  auto curr_time_arr_asc_vect = curr_woss_manager->getWossTimeArr(coordz_pair_vector, *frequencies_vector.begin(), *frequencies_vector.begin());
  
  if (curr_time_arr_asc_vect.empty()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  // we need to erase the current woss in order to run it again with Pressure setting
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("a");
  bellhop_creator->setWrkDirPath(res_path + "arr_bin_MT/");

  auto curr_time_arr_bin_vect = curr_woss_manager->getWossTimeArr(coordz_pair_vector, *frequencies_vector.begin(), *frequencies_vector.begin());
  
  if (curr_time_arr_bin_vect.empty()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  // we need to erase the current woss in order to run it again with Pressure setting
  curr_woss_manager->reset();
  
  // run MT pressure with woss::ThreadPool
  WossManagerResDbMT* curr_wm_MT = dynamic_cast<WossManagerResDbMT*>(curr_woss_manager.get());
  if (curr_wm_MT == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
  }

  curr_wm_MT->setUseThreadPoolFlag(true);

  bellhop_creator->setBhMode("C");
  bellhop_creator->setWrkDirPath(res_path + "press_shd_MT/");

  auto curr_pressure_vect = curr_woss_manager->getWossPressure(coordz_pair_vector, *frequencies_vector.begin(), *frequencies_vector.begin());

  if (curr_pressure_vect.empty()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  // MT TimeArr with woss::ThreadPool (pool model for the TimeArr API)
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "arr_asc_MT_pool/");

  auto curr_time_arr_pool_vect = curr_woss_manager->getWossTimeArr(coordz_pair_vector, *frequencies_vector.begin(), *frequencies_vector.begin());

  if (curr_time_arr_pool_vect.empty()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (curr_time_arr_pool_vect.size() != coordz_pair_vector.size()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM);
  }

  curr_wm_MT->setUseThreadPoolFlag(false);

  // MT pressure with std::async (async model for the pressure API)
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("C");
  bellhop_creator->setWrkDirPath(res_path + "press_shd_MT_async/");

  auto curr_pressure_async_vect = curr_woss_manager->getWossPressure(coordz_pair_vector, *frequencies_vector.begin(), *frequencies_vector.begin());

  if (curr_pressure_async_vect.empty()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (curr_pressure_async_vect.size() != coordz_pair_vector.size()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM);
  }

  auto it = curr_time_arr_asc_vect.cbegin();
  auto it2 = curr_time_arr_bin_vect.cbegin();

  for ( ; it != curr_time_arr_asc_vect.cend() && it2 != curr_time_arr_bin_vect.cend(); ++it, ++it2) {
    auto press_temp_asc = SDefHandler::instance().createPressure( **it );
    auto press_temp_bin = SDefHandler::instance().createPressure( **it2 );

    if (press_temp_asc == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    if (press_temp_bin == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    if ( abs(press_temp_bin->getTxLossDb() - press_temp_asc->getTxLossDb()) > WBT_TL_DIFF_TOL_DB) {
      stringstream ss;
      ss << "abs press diff(" << abs(press_temp_bin->getTxLossDb() - press_temp_asc->getTxLossDb()) << ")";
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
    }
  }

  if (debug) {
    cout << endl;
    cout << "curr_time_arr_asc_vect = " << curr_time_arr_asc_vect.size() << endl;
    cout << "curr_time_arr_bin_vect = " << curr_time_arr_asc_vect.size() << endl;
    cout << "curr_pressure_vect = " << curr_pressure_vect.size() << endl;
  }

  // -------------------------------------------------------------------------
  // MT model timing comparison (informational): the same workload (8 pairs,
  // mode "A", 1 frequency) runs once under the std::async model and once
  // under the woss::ThreadPool model; each model gets one unmeasured warm-up
  // run followed by one measured run (WossTest::TimingScope). No
  // WOSS_EXCEPTION is raised on the timing comparison itself.
  // -------------------------------------------------------------------------
  {
    double timing_freq = *frequencies_vector.begin();

    // warm-up run, std::async model (unmeasured)
    curr_woss_manager->reset();
    bellhop_creator->setBhMode("A");
    bellhop_creator->setWrkDirPath(res_path + "timing_warmup_async/");

    auto timing_warmup_async = curr_woss_manager->getWossTimeArr(coordz_pair_vector, timing_freq, timing_freq);

    if (timing_warmup_async.empty()) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    // measured run, std::async model
    curr_woss_manager->reset();
    bellhop_creator->setBhMode("A");
    bellhop_creator->setWrkDirPath(res_path + "timing_async/");

    {
      WossTest::TimingScope timing_scope(*this, "mt_2D_timing_async");

      auto timing_async_vect = curr_woss_manager->getWossTimeArr(coordz_pair_vector, timing_freq, timing_freq);

      if (timing_async_vect.empty()) {
        WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
      }
    }

    double timing_async_ms = timings_ms.at("mt_2D_timing_async");

    // warm-up run, woss::ThreadPool model (unmeasured)
    curr_wm_MT->setUseThreadPoolFlag(true);

    curr_woss_manager->reset();
    bellhop_creator->setBhMode("A");
    bellhop_creator->setWrkDirPath(res_path + "timing_warmup_pool/");

    auto timing_warmup_pool = curr_woss_manager->getWossTimeArr(coordz_pair_vector, timing_freq, timing_freq);

    if (timing_warmup_pool.empty()) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    // measured run, woss::ThreadPool model
    curr_woss_manager->reset();
    bellhop_creator->setBhMode("A");
    bellhop_creator->setWrkDirPath(res_path + "timing_pool/");

    {
      WossTest::TimingScope timing_scope(*this, "mt_2D_timing_pool");

      auto timing_pool_vect = curr_woss_manager->getWossTimeArr(coordz_pair_vector, timing_freq, timing_freq);

      if (timing_pool_vect.empty()) {
        WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
      }
    }

    curr_wm_MT->setUseThreadPoolFlag(false);

    double timing_pool_ms = timings_ms.at("mt_2D_timing_pool");

    if (debug) {
      cout << "WossBellhopTest MT timing: async = " << timing_async_ms << " ms; pool = " << timing_pool_ms
           << " ms; pool/async ratio = " << (timing_async_ms > 0.0 ? timing_pool_ms / timing_async_ms : -1.0) << endl;
    }
  }
 }


void WossBellhopTest::runSingleTests3D( std::shared_ptr<WossManager>& curr_woss_manager ) {
  // -------------------------------------------------------------------------
  // 3D Bellhop scenario: exercise the whole 3D chain (bellhop3D.exe, xyz grid,
  // theta summation). The 3D configuration was set in doConfig(); here we switch
  // the creator to BELLHOP_3D and retrieve the (theta-summed) TimeArr / Pressure
  // results through the very same 2D manager API, exactly like the MT 2D case
  // above. getWossTimeArr/getWossPressure automatically sum over theta for the
  // 3D scenario and return a single 2D-like result per coordz pair.
  // -------------------------------------------------------------------------
  for (auto& tx_coordz : tx_coordz_vector) {
    for (auto& rx_coordz : rx_coordz_vector) {
      for (auto& freq : frequencies_vector) {
        if (debug) {
          cout << endl << endl;
          cout << "3D: tx coordz = " << tx_coordz << endl;
          cout << "3D: rx coordz = " << rx_coordz << endl;
          cout << "3D: freq = " << freq << endl;
        }
        // we need to erase the current woss in order to run it again with different setting
        curr_woss_manager->reset();
        bellhop_creator->setBhMode("A");
        bellhop_creator->setWrkDirPath(res_path + "3D_arr_asc/");
        bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_3D);
        bellhop_creator->setBathymetryType("LL");
        bellhop_creator->setBathymetryMethod("R");
        // 3D mode requires a valid altimetry_type (first char 'R' regular or 'C' curvilinear,
        // second char 'L' long or 'S' short). The default 2D type "L" is invalid here.
        bellhop_creator->setAltimetryType("RL");

        auto curr_time_arr_asc = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, freq, freq);
        
        if (curr_time_arr_asc == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (curr_time_arr_asc->isConvertedFromPressure() == true) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
        }

        // Strict theta-reduction consistency (3D, mode A): the manager TimeArr (2D signature,
        // flags false) must equal the average of the per-theta TimeArrs (post Option-B fix)
        auto tbh_3D = std::dynamic_pointer_cast<TestBellhopWoss>(curr_woss_manager->getActiveWoss(tx_coordz, rx_coordz, freq, freq));

        if (tbh_3D == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
        }

        // theta fan configured in doConfig (WBT_CFG_MIN_THETA_RX_3D .. WBT_CFG_MAX_THETA_RX_3D
        // in WBT_CFG_THETA_STEPS_RX_3D steps): Bellhop expands the env min/max pair to a
        // linspace (verified against the 3D_arr_asc bellhop.arr header line "3 -2 0 2");
        // rebuild the same fan here for the manual per-theta average.
        double theta_vals_3D[WBT_CFG_THETA_STEPS_RX_3D];
        for ( int itheta = 0; itheta < WBT_CFG_THETA_STEPS_RX_3D; ++itheta ) {
          theta_vals_3D[itheta] = WBT_CFG_MIN_THETA_RX_3D
                                + ( WBT_CFG_MAX_THETA_RX_3D - WBT_CFG_MIN_THETA_RX_3D ) * itheta / ( WBT_CFG_THETA_STEPS_RX_3D - 1 );
        }

        auto manual_avg_3D = SDefHandler::instance().createTimeArr();

        for (int itheta = 0; itheta < WBT_CFG_THETA_STEPS_RX_3D; ++itheta) {
          auto per_theta_3D = tbh_3D->getTimeArr(freq, tx_coordz.getDepth(), theta_vals_3D[itheta], rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance(rx_coordz));

          if (per_theta_3D == nullptr) {
            WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
          }

          *manual_avg_3D += *per_theta_3D;
        }

        *manual_avg_3D /= (double) WBT_CFG_THETA_STEPS_RX_3D;

        auto press_manual_3D = SDefHandler::instance().createPressure(*manual_avg_3D);
        auto press_mgr_3D = SDefHandler::instance().createPressure(*curr_time_arr_asc);

        double theta_diff_3D = abs(press_manual_3D->getTxLossDb() - press_mgr_3D->getTxLossDb());

        if (debug) {
          cout << "3D: theta-reduction diff = " << theta_diff_3D << endl;
        }

        if (theta_diff_3D > WBT_EXACT_TOL) {
          stringstream ss;
          ss << "3D: theta-reduction diff(" << theta_diff_3D << ")";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
        }

        auto press_temp_asc = SDefHandler::instance().createPressure( *curr_time_arr_asc );

        if (press_temp_asc == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        // we need to erase the current woss in order to run it again with Pressure setting
        curr_woss_manager->reset();
        bellhop_creator->setBhMode("a");
        bellhop_creator->setWrkDirPath(res_path + "3D_arr_bin/");

        auto curr_time_arr_bin = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, freq, freq);
        
        if (curr_time_arr_bin == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (curr_time_arr_bin->isConvertedFromPressure() == true) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
        }

        auto press_temp_bin = SDefHandler::instance().createPressure( *curr_time_arr_bin );

        if (press_temp_bin == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        double diff = abs(press_temp_bin->getTxLossDb() - press_temp_asc->getTxLossDb());

        if (debug) {
          cout << "3D: abs press diff = " << diff << endl;
        }

        if (diff > WBT_TL_DIFF_TOL_DB) {
          stringstream ss;
          ss << "3D: abs press diff(" << diff << ")";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
        }

        // we need to erase the current woss in order to run it again with Pressure setting
        curr_woss_manager->reset();
        bellhop_creator->setBhMode("C");
        bellhop_creator->setWrkDirPath(res_path + "3D_press_shd/");

        auto curr_time_arr_press = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, freq, freq);
        
        if (curr_time_arr_press == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (curr_time_arr_press->isConvertedFromPressure() == false) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
        }

        auto press_temp_shd = SDefHandler::instance().createPressure( *curr_time_arr_press );

        if (press_temp_shd == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        auto curr_pressure = curr_woss_manager->getWossPressure(tx_coordz, rx_coordz, freq, freq);

        if (curr_pressure == nullptr) {
          WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
        }

        if (debug) {
          cout << endl;
          cout << "3D: curr_time_arr_asc = " << (*curr_time_arr_asc) << endl;
          cout << "3D: curr_time_arr_bin = " << (*curr_time_arr_bin) << endl;
          cout << "3D: time_arr_asc TL = " << (*press_temp_asc) << endl;
          cout << "3D: time_arr_bin TL = " << (*press_temp_bin) << endl;
          cout << "3D: curr_time_arr_press = " << (*curr_time_arr_press) << endl;
          cout << "3D: press_temp_shd = " << (*press_temp_shd) << endl;
          cout << "3D: curr_pressure = " << (*curr_pressure) << endl;
        }

        diff = abs(press_temp_shd->getTxLossDb() - curr_pressure->getTxLossDb());

        if (debug) {
          cout << "3D: abs press shd diff = " << diff << endl;
        }
        
        if ( diff > WBT_TL_DIFF_TOL_DB) {
          stringstream ss;
          ss << "3D: abs press diff(" << diff << ")";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
        }

        // Cross-mode parity (3D, point domain, theta-averaged on both sides): ARR-derived vs SHD-derived
        double cross_diff_asc_3D = abs(press_temp_asc->getTxLossDb() - press_temp_shd->getTxLossDb());
        double cross_diff_bin_3D = abs(press_temp_bin->getTxLossDb() - press_temp_shd->getTxLossDb());

        if (debug) {
          cout << "3D: cross-mode diff asc = " << cross_diff_asc_3D << "; bin = " << cross_diff_bin_3D << endl;
        }

        if (cross_diff_asc_3D > WBT_CROSS_MODE_TOL_DB || cross_diff_bin_3D > WBT_CROSS_MODE_TOL_DB) {
          stringstream ss;
          ss << "3D: cross-mode diff asc(" << cross_diff_asc_3D << ") bin(" << cross_diff_bin_3D << ")";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, ss.str().c_str());
        }
      }
    }
  }

  // BUG-9 regression: off-grid frequency in the public 3D theta overloads.
  // The offset pushes the query above the grid max, so the new checkBoundaries
  // clamp snaps it back onto the last grid frequency and the reader-map find
  // hits (pre-fix: find(f_offgrid) returned end() -> UB dereference).
  {
    const CoordZ& tx_coordz = tx_coordz_vector.front();
    const CoordZ& rx_coordz = rx_coordz_vector.front();
    const double freq = *frequencies_vector.rbegin();
    const double D = tx_coordz.getGreatCircleDistance( rx_coordz );

    curr_woss_manager->reset();
    bellhop_creator->setBhMode("A");
    bellhop_creator->setWrkDirPath(res_path + "3D_arr_asc/");
    bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_3D);
    bellhop_creator->setBathymetryType("LL");
    bellhop_creator->setBathymetryMethod("R");
    bellhop_creator->setAltimetryType("RL");

    auto time_arr_3D = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, freq, freq);

    if (time_arr_3D == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
    }

    auto tbh_3D = std::dynamic_pointer_cast<TestBellhopWoss>(curr_woss_manager->getActiveWoss(tx_coordz, rx_coordz, freq, freq));

    if (tbh_3D == nullptr) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
    }

    double f_offgrid = freq + WBT_OFFGRID_FREQ_OFFSET;
    double tx_d = tx_coordz.getDepth();
    double rx_d = rx_coordz.getDepth();

    auto press_offgrid = tbh_3D->getPressure(f_offgrid, tx_d, 0.0, rx_d, D);

    if (press_offgrid == nullptr || press_offgrid->isValid() == false) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    auto time_arr_offgrid = tbh_3D->getTimeArr(f_offgrid, tx_d, 0.0, rx_d, D);

    if (time_arr_offgrid == nullptr || time_arr_offgrid->isValid() == false) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    if (debug) {
      cout << "3D: off-grid freq " << f_offgrid << " clamped and served; press TL = " << *press_offgrid << endl;
    }
  }
}


void WossBellhopTest::runMT3DTests( std::shared_ptr<WossManager>& curr_woss_manager ) {
  // -------------------------------------------------------------------------
  // 3D MT scenario: quick multithreaded exercise of the 3D chain through the
  // vector API with both MT models (std::async waves and woss::ThreadPool):
  // 2 coordinate pairs, 1 frequency, mode "A" (TimeArr).
  // -------------------------------------------------------------------------
  WossManagerResDbMT* curr_wm_MT_3D = dynamic_cast<WossManagerResDbMT*>(curr_woss_manager.get());
  if (curr_wm_MT_3D == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
  }

  CoordZPairVect mt_3D_pair_vector = { coordz_pair_vector[0], coordz_pair_vector[1] };

  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_3D);
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("R");
  bellhop_creator->setAltimetryType("RL");

  // std::async model (use_thread_pool == false, as set in doConfig)
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "3D_arr_MT_async/");

  auto curr_time_arr_3D_async = curr_woss_manager->getWossTimeArr(mt_3D_pair_vector, *frequencies_vector.begin(), *frequencies_vector.begin());

  if (curr_time_arr_3D_async.empty() || curr_time_arr_3D_async.size() != mt_3D_pair_vector.size()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  // woss::ThreadPool model
  curr_wm_MT_3D->setUseThreadPoolFlag(true);

  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "3D_arr_MT_pool/");

  auto curr_time_arr_3D_pool = curr_woss_manager->getWossTimeArr(mt_3D_pair_vector, *frequencies_vector.begin(), *frequencies_vector.begin());

  curr_wm_MT_3D->setUseThreadPoolFlag(false);

  if (curr_time_arr_3D_pool.empty() || curr_time_arr_3D_pool.size() != mt_3D_pair_vector.size()) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (debug) {
    cout << "3D MT: async results = " << curr_time_arr_3D_async.size() << endl;
    cout << "3D MT: pool results = " << curr_time_arr_3D_pool.size() << endl;
  }
 }


std::size_t WossBellhopTest::findLineIndex( const std::vector<std::string>& lines, const std::string& substr, const std::string& prefix ) {
  for ( std::size_t i = 0; i < lines.size(); ++i ) {
    if ( lines[i].find( substr ) != std::string::npos )
      return i;
  }
  WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                      ( prefix + ": no line containing '" + substr + "'" ).c_str() );
  return lines.size(); // unreachable: the macro throws
}

std::vector<double> WossBellhopTest::tokensDoubles( const std::string& line, std::size_t count, const std::string& prefix, const std::string& ctx ) {
  std::istringstream iss( line );
  std::vector<double> values;
  for ( std::size_t i = 0; i < count; ++i ) {
    double value = 0.0;
    iss >> value;
    if ( iss.fail() ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          ( prefix + ": cannot parse " + std::to_string( count ) + " token(s) of '" + ctx + "': '" + line + "'" ).c_str() );
    }
    values.push_back( value );
  }
  return values;
}

std::vector<double> WossBellhopTest::parseLineDoubles( const std::string& line, const std::string& prefix, const std::string& ctx ) {
  std::istringstream iss( line );
  std::vector<double> values;
  double value = 0.0;
  while ( iss >> value ) {
    values.push_back( value );
  }
  if ( iss.eof() == false ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        ( prefix + ": non-numeric token in '" + ctx + "': '" + line + "'" ).c_str() );
  }
  return values;
}

std::size_t WossBellhopTest::parseInt( const std::string& line, const std::string& prefix, const std::string& ctx ) {
  std::istringstream iss( line );
  std::size_t value = 0;
  iss >> value;
  if ( iss.fail() ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        ( prefix + ": cannot parse integer of '" + ctx + "': '" + line + "'" ).c_str() );
  }
  return value;
}

void WossBellhopTest::checkClose( double actual, double expected, const std::string& prefix, const std::string& ctx ) {
  if ( std::abs( actual - expected ) > WBT_EXACT_TOL ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                        ( prefix + ": " + ctx + " = " + std::to_string( actual ) + ", expected " + std::to_string( expected ) ).c_str() );
  }
}

void WossBellhopTest::checkNonemptyFile( const std::string& path, const std::string& prefix, const std::string& ctx ) {
  std::ifstream in( path, std::ios::ate );
  if ( in.is_open() == false || in.tellg() <= 0 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR, ( prefix + ": " + ctx + " file missing or empty: " + path ).c_str() );
  }
}

std::vector<std::string> WossBellhopTest::readFileLines( const std::string& path ) {
  std::ifstream in( path );

  if ( in.is_open() == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  std::vector<std::string> lines;
  std::string line;
  while ( std::getline( in, line ) ) {
    lines.push_back( line );
  }
  return lines;
}

void WossBellhopTest::testProtectedFunctions2D() {
  WOSS_TEST_TIMING_SCOPE()

  const double freq = *frequencies_vector.begin();
  const CoordZ& tx = tx_coordz_vector[0];
  const CoordZ& rx = rx_coordz_vector[0];
  const double D = tx.getGreatCircleDistance( rx );

  auto tbh = setupProtectedTest2D();

  assertCheckBoundaries2D( tbh, freq, tx, rx, D );

  writeCfgFiles2D( tbh, freq );

  auto env_lines = readFileLines( tbh->getBellhopEnvFilePath() );

  assertEnvContent2D( tbh, freq, tx, rx, D, env_lines );

  assertMapsAndInit2D( tbh );

  assertFortranSyntax2D( tbh, env_lines );

  assertSspMatrixSchema2D( tbh );

  assertSspNormalizedResolution( tbh, "protected-2d" );

  assertBathySchema2D( tbh );

  assertAltimetryRadial2D( tbh );

  assertSspValues2D( tbh, tx, rx, "protected-2d" );
}


std::shared_ptr<TestBellhopWoss> WossBellhopTest::setupProtectedTest2D() {
  const std::string work_dir = res_path + "protected_2D/";

  // 1. Manager
  auto curr_woss_manager = woss_controller->getWossManager();

  if (curr_woss_manager == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  // 2. Re-configure the shared creator for the 2D protected phase
  //    (doRun leaves it in the 3D MT state)
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(work_dir);
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_2D);
  bellhop_creator->setAltimetryType("LL");
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("D");

  // 3. Initialized (but NOT run) TestBellhopWoss
  auto woss_sh = curr_woss_manager->getActiveWoss( tx_coordz_vector[0], rx_coordz_vector[0], *frequencies_vector.begin(), *frequencies_vector.begin() );

  if (woss_sh == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  // 4. Downcast to the test type
  auto tbh = std::dynamic_pointer_cast<TestBellhopWoss>( woss_sh );

  if (tbh == nullptr) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "protected-2d: getActiveWoss() did not return a TestBellhopWoss");
  }

  // 5. Model check
  if (tbh->getBellhopModel() != BellhopModel::BELLHOP_2D) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  return tbh;
}


void WossBellhopTest::assertCheckBoundaries2D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq, const CoordZ& tx, const CoordZ& rx, double D ) {
  // 6. checkBoundaries: clamp cases (expected values derived from the
  //    production clamp rules; single-frequency set so first == last == freq).
  //    All six parameters are non-const double& references: every argument is
  //    a local lvalue.
  {
    double f = freq - WBT_PROBE_FREQ_OFFSET;
    double tx_d = tx.getDepth();
    double rsd = rx.getDepth();
    double rsr = D;
    double red = rx.getDepth();
    double rer = D;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( f, freq, "protected-2d", "checkBoundaries freq below first" );
  }
  {
    double f = freq + WBT_PROBE_FREQ_OFFSET;
    double tx_d = tx.getDepth();
    double rsd = rx.getDepth();
    double rsr = D;
    double red = rx.getDepth();
    double rer = D;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( f, freq, "protected-2d", "checkBoundaries freq above last" );
  }
  {
    double f = freq;
    double tx_d = tx.getDepth() - WBT_PROBE_TX_DEPTH_OFFSET;
    double rsd = rx.getDepth();
    double rsr = D;
    double red = rx.getDepth();
    double rer = D;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( tx_d, tx.getDepth() + tbh->getTxMinDepthOffset(), "protected-2d", "checkBoundaries tx_depth below min" );
  }
  {
    double f = freq;
    double tx_d = tx.getDepth();
    double rsd = rx.getDepth() - WBT_PROBE_RX_DEPTH_OFFSET;
    double rsr = D;
    double red = rx.getDepth();
    double rer = D;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( rsd, rx.getDepth() + tbh->getRxMinDepthOffset(), "protected-2d", "checkBoundaries rx_start_depth below min" );
  }
  {
    double f = freq;
    double tx_d = tx.getDepth();
    double rsd = rx.getDepth();
    double rsr = D - WBT_PROBE_RANGE_OFFSET;
    double red = rx.getDepth();
    double rer = D;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( rsr, D + tbh->getRxMinRangeOffset(), "protected-2d", "checkBoundaries rx_start_range below min" );
  }
  {
    double f = freq;
    double tx_d = tx.getDepth();
    double rsd = rx.getDepth();
    double rsr = D;
    double red = rx.getDepth() + WBT_PROBE_RX_DEPTH_OFFSET;
    double rer = D;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( red, rx.getDepth() + tbh->getRxMaxDepthOffset(), "protected-2d", "checkBoundaries rx_end_depth above max" );
  }
  {
    double f = freq;
    double tx_d = tx.getDepth();
    double rsd = rx.getDepth();
    double rsr = D;
    double red = rx.getDepth();
    double rer = D + WBT_PROBE_RANGE_OFFSET;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( rer, D + tbh->getRxMaxRangeOffset(), "protected-2d", "checkBoundaries rx_end_range above max" );
  }
  {
    // BUG-8 regression: an above-max tx depth clamps to the MAX offset
    // (pre-fix it clamped to the min offset)
    double f = freq;
    double tx_d = tx.getDepth() + tbh->getTxMaxDepthOffset() + WBT_PROBE_TX_DEPTH_OFFSET;
    double rsd = rx.getDepth();
    double rsr = D;
    double red = rx.getDepth();
    double rer = D;
    tbh->checkBoundaries( f, tx_d, rsd, rsr, red, rer );
    checkClose( tx_d, tx.getDepth() + tbh->getTxMaxDepthOffset(), "protected-2d", "checkBoundaries tx_depth above max" );
  }
}


void WossBellhopTest::writeCfgFiles2D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq ) {
  // 7. Writer sequence on an open env stream: the exact production order of
  //    BellhopWoss::writeCfgFiles, except mkWorkDir/initCfgFiles (performed by
  //    the wrapper) and the conditional beam-pattern writer (transducer state
  //    not pinned by the suite)
  if ( tbh->openCfgStreamForTest( freq, 0 ) == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  tbh->writeBathymetryFile();
  tbh->writeAltimetryFile( 0 );
  tbh->writeHeader( freq, 0 );
  tbh->writeNormalizedSSP( 0 );
  tbh->writeSediment();
  tbh->writeTransmitter();
  tbh->writeReceiver();
  tbh->writeRayOptions();
  tbh->writeBox();
  tbh->writeBeamBlock();

  tbh->closeCfgStreamForTest();
}


void WossBellhopTest::assertEnvContent2D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq, const CoordZ& tx, const CoordZ& rx, double D, const std::vector<std::string>& env_lines ) {
  // 8. Env-file content assertions
  findLineIndex( env_lines, "'BELLHOP - woss id", "protected-2d" );

  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! FREQUENCY [HZ]", "protected-2d" ) ], 1, "protected-2d", "FREQUENCY" )[0], freq, "protected-2d", "env FREQUENCY" );
  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! NMEDIA", "protected-2d" ) ], 1, "protected-2d", "NMEDIA" )[0], 1.0, "protected-2d", "env NMEDIA" );

  {
    const std::string& bottom_line = env_lines[ findLineIndex( env_lines, "! BOTTOM TYPE", "protected-2d" ) ];
    if ( bottom_line.compare( 0, 8, "'A*' 0.0" ) != 0 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: BOTTOM TYPE line does not start with 'A*' 0.0");
    }
  }

  // Dec-2026 auto top-BC rule: OPTIONS1 position 2 + the conditional top-halfspace record
  assertTopHalfspaceRule( tbh, env_lines, "protected-2d" );

  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! NUMBER OF SOURCES", "protected-2d" ) ], 1, "protected-2d", "NUMBER OF SOURCES" )[0], (double) tbh->getTotalTransmitters(), "protected-2d", "env NUMBER OF SOURCES" );
  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "SOURCE'S DEPTH", "protected-2d" ) ], 1, "protected-2d", "SOURCE'S DEPTH" )[0], tx.getDepth() + tbh->getTxMinDepthOffset(), "protected-2d", "env SOURCE'S DEPTH" );

  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! NUMBER OF RX DEPTH(S)", "protected-2d" ) ], 1, "protected-2d", "NUMBER OF RX DEPTH(S)" )[0], (double) tbh->getRxTotalDepths(), "protected-2d", "env NUMBER OF RX DEPTH(S)" );
  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! RX'S DEPTH", "protected-2d" ) ], 1, "protected-2d", "RX'S DEPTH" )[0], rx.getDepth() + tbh->getRxMinDepthOffset(), "protected-2d", "env RX'S DEPTH" );

  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "!NUMBER OF RX RANGE(S)", "protected-2d" ) ], 1, "protected-2d", "NUMBER OF RX RANGE(S)" )[0], (double) tbh->getRxTotalRanges(), "protected-2d", "env NUMBER OF RX RANGE(S)" );

  {
    auto rx_ranges = tokensDoubles( env_lines[ findLineIndex( env_lines, "! RX'S RANGES", "protected-2d" ) ], 2, "protected-2d", "RX'S RANGES" );
    checkClose( rx_ranges[0], (D + tbh->getRxMinRangeOffset()) / 1000.0, "protected-2d", "env RX'S RANGES min" );
    checkClose( rx_ranges[1], (D + tbh->getRxMaxRangeOffset()) / 1000.0, "protected-2d", "env RX'S RANGES max" );
  }

  // ray options: bh mode "A" + beam options "B"; the "'AB" prefix holds both
  // with and without the conditional transducer '*' suffix (2D: no run-type flag)
  if ( env_lines[ findLineIndex( env_lines, "! RAY OPTIONS", "protected-2d" ) ].find( "'AB" ) == std::string::npos ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: RAY OPTIONS line does not contain 'AB");
  }

  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! NUMBER OF RAYS", "protected-2d" ) ], 1, "protected-2d", "NUMBER OF RAYS" )[0], (double) tbh->getRaysNumber(), "protected-2d", "env NUMBER OF RAYS" );

  {
    auto angles = tokensDoubles( env_lines[ findLineIndex( env_lines, "! START, END ANGLES", "protected-2d" ) ], 2, "protected-2d", "START, END ANGLES" );
    checkClose( angles[0], tbh->getMinAngle(), "protected-2d", "env min angle" );
    checkClose( angles[1], tbh->getMaxAngle(), "protected-2d", "env max angle" );
  }

  {
    auto box = tokensDoubles( env_lines[ findLineIndex( env_lines, "! RAY-STEP , BOX DEPTH, BOX RANGE", "protected-2d" ) ], 3, "protected-2d", "BOX" );
    checkClose( box[0], 0.0, "protected-2d", "env ray-step" );
    checkClose( box[1], tbh->getBoxDepth(), "protected-2d", "env BOX DEPTH" );
    checkClose( box[2], tbh->getBoxRange() / 1000.0, "protected-2d", "env BOX RANGE" );
  }

  {
    std::size_t ms_idx = findLineIndex( env_lines, "'MS' 1.0 100.0 0,", "protected-2d" );

    if ( ms_idx + 1 >= env_lines.size() ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    const std::string& next = env_lines[ ms_idx + 1 ];
    const std::size_t first_ns = next.find_first_not_of( " \t" );
    const std::size_t last_ns = next.find_last_not_of( " \t" );
    const std::string trimmed = ( first_ns == std::string::npos ) ? std::string() : next.substr( first_ns, last_ns - first_ns + 1 );

    if ( trimmed != "3 5" ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: beam block second line is not '3 5'");
    }
  }
}


void WossBellhopTest::assertMapsAndInit2D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 9. Side-file assertions (writers that own their destination streams)
  checkNonemptyFile( tbh->getBathymetryFilePath(), "protected-2d", "bathymetry" );
  checkNonemptyFile( tbh->getAltimetryFilePath(), "protected-2d", "altimetry" );
  checkNonemptyFile( tbh->getSspFilePath(), "protected-2d", "ssp" );

  // 10. SSP map / unicity / altimetry assertions
  const auto& ssp_map = tbh->getNormalizedSspMap();

  if ( ssp_map.empty() ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  for ( const auto& entry : ssp_map ) {
    if ( entry.second == nullptr || entry.second->isValid() == false ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
    }
  }

  // checkSSPUnicity() searches the internal ssp_map (original DB profiles),
  // NOT the normalized (transformed) copies: feed it an entry of getSspMap()
  const auto& db_ssp_map = tbh->getSspMap();

  if ( db_ssp_map.empty() ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  const SSP* found_ssp = tbh->checkSSPUnicity( *db_ssp_map.begin()->second );

  if ( found_ssp == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  SedimentMap empty_sedim_map;

  if ( tbh->checkSedimentUnicity( SedimentClay(), empty_sedim_map ) != nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  if ( tbh->isAltimetryValid() == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  // 11. Re-entrant init assertions (each step consumes the previous one's output)
  if ( tbh->initRangeVector() == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  if ( tbh->initCoordZVector() == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  SSPGrid test_ssp_grid;

  if ( tbh->initSSPMap( test_ssp_grid ) == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  if ( test_ssp_grid.empty() ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  // 12. Static grid-value coverage: rangeGridValue() / yGrid3DValue() are
  //     constexpr but defined ONLY in ac-toolbox-woss.cpp (not in the header),
  //     so they cannot be odr-used from this test TU without violating the
  //     zero-production-diff constraint; they are exercised indirectly by the
  //     initRangeVector() / initCoordZVector() re-invocations of step 11.
  //     computeRequiredYRange3D() IS defined in the header: check it directly.
  const double y_range_flat = tbh->computeRequiredYRange3D( WBT_YRANGE_PROBE_DIST, WBT_YRANGE_PROBE_FLAT_ANGLES, WBT_YRANGE_PROBE_FLAT_ANGLES, WBT_YRANGE_PROBE_FLAT_ANGLES, WBT_YRANGE_PROBE_FLAT_ANGLES );
  const double y_range_beam = tbh->computeRequiredYRange3D( WBT_YRANGE_PROBE_DIST, WBT_YRANGE_PROBE_BEAM_ANGLES, WBT_YRANGE_PROBE_BEAM_ANGLES, WBT_YRANGE_PROBE_BEAM_ANGLES, WBT_YRANGE_PROBE_BEAM_ANGLES );

  if ( ( y_range_flat > 0.0 ) == false || ( y_range_beam > y_range_flat ) == false ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "protected-2d: computeRequiredYRange3D positivity/monotonicity failed");
  }
}


void WossBellhopTest::assertTopHalfspaceRule( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines, const std::string& prefix ) {
  const std::string alti_type = tbh->getAltimetryType();
  const bool long_alti = ( tbh->isAltimetryValid()
                           && ( alti_type.length() > 1 )
                           && ( alti_type.at( 1 ) == BellhopWoss::WOSS_ALTIMETRY_TYPE_LONG_SYNTAX ) );

  // Mirror the production top-BC rule: a top-halfspace record is expected when the altimetry is
  // long OR the top grid holds exactly one uniform non-air sediment (a short .ati over a uniform
  // sediment). Air is excluded (vacuum); a mixed/absent top keeps the vacuum BC with no record.
  const Sediment* single_top = ( tbh->is3DMode() == true )
                                ? BellhopWoss::selectSingleTopSediment3D( tbh->getSedimentGrid3DTop() )
                                : BellhopWoss::selectSingleTopSediment2D( tbh->getSedimentGridTop() );
  const SedimentAir air;
  const bool uniform_non_air_top = ( single_top != nullptr && single_top->getType() != air.getType() );
  const bool record_expected = ( long_alti || uniform_non_air_top );

  const std::size_t options_idx = findLineIndex( env_lines, "! OPTIONS1", prefix );
  const std::size_t nmesh_idx = findLineIndex( env_lines, "! NMESH SIGMAS Z(NSSP)", prefix );

  if ( nmesh_idx <= options_idx ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        ( prefix + ": the NMESH line does not follow the OPTIONS1 line" ).c_str() );
  }

  // OPTIONS1 layout: '<' + SSP-type + top BC + 'W' ... — index 2 is the top boundary condition
  const std::string& options_line = env_lines[ options_idx ];

  if ( options_line.length() < 3 || options_line.at( 0 ) != '\'' ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        ( prefix + ": OPTIONS1 line does not start with a quoted token: '" + options_line + "'" ).c_str() );
  }

  const char expected_bc = ( record_expected ? 'A' : 'V' );

  if ( options_line.at( 2 ) != expected_bc ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        ( prefix + ": OPTIONS1 top BC is '" + std::string( 1, options_line.at( 2 ) )
                          + "', expected '" + std::string( 1, expected_bc ) + "'" ).c_str() );
  }

  // Count the top-halfspace records strictly between OPTIONS1 and NMESH
  std::size_t record_count = 0;

  for ( std::size_t i = options_idx + 1; i < nmesh_idx; ++i ) {
    if ( env_lines[i].find( "! TOP HALFSPACE" ) != std::string::npos )
      ++record_count;
  }

  if ( record_expected == false ) {
    // Vacuum top BC (short/absent altimetry over an air/mixed/absent top): no record at all
    if ( record_count != 0 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          ( prefix + ": a top-halfspace record was written although the top BC is vacuum" ).c_str() );
    }
    if ( nmesh_idx != options_idx + 1 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          ( prefix + ": an unexpected line sits between OPTIONS1 and NMESH for a vacuum top BC" ).c_str() );
    }
    return;
  }

  if ( record_count != 1 || nmesh_idx != options_idx + 2 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        ( prefix + ": the expected top BC requires exactly one top-halfspace record between OPTIONS1 and NMESH" ).c_str() );
  }

  // Record token order: 0.0 alphaR betaR rho alphaI betaI (Bellhop TopBot READ order)
  const std::string& record_line = env_lines[ options_idx + 1 ];
  const std::vector<double> values = tokensDoubles( record_line, 6, prefix, "TOP HALFSPACE" );

  checkClose( values[0], 0.0, prefix, "top HS zTemp" );

  // Expected geoacoustics: the single uniform top sediment (2D or 3D); a mixed/absent top falls
  // back to Bellhop's air convention (woss::SedimentAir).
  const Sediment& expected_halfspace = ( single_top != nullptr ) ? *single_top : air;

  std::vector<double> expected_values;
  {
    std::istringstream iss( expected_halfspace.getStringValues() );
    double value = 0.0;
    while ( iss >> value )
      expected_values.push_back( value );
  }

  if ( expected_values.size() != 5 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        ( prefix + ": the expected top-halfspace values do not hold 5 tokens" ).c_str() );
  }

  for ( std::size_t k = 0; k < 5; ++k ) {
    checkClose( values[ k + 1 ], expected_values[k], prefix, "top HS value" );
  }
}


void WossBellhopTest::testCheckBeamCounts() {
  WOSS_TEST_TIMING_SCOPE()

  if (debug)
    cout << "Test: Dec-2026 beam-count contract..." << endl;

  const double freq = *frequencies_vector.begin();
  auto tbh = setupProtectedTest2D();

  // total_rays == 1 is not usable for field calculations: clamped to 2
  tbh->setRaysNumber( 1 );
  tbh->checkBeamCounts();

  if ( tbh->getRaysNumber() != 2 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "checkBeamCounts() should clamp total_rays = 1 to 2");
  }

  // The clamp reaches the written .env
  writeCfgFiles2D( tbh, freq );
  auto env_lines = readFileLines( tbh->getBellhopEnvFilePath() );

  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! NUMBER OF RAYS", "beam-counts" ) ], 1, "beam-counts", "NUMBER OF RAYS" )[0], 2.0, "beam-counts", "env NUMBER OF RAYS after clamp" );

  // The <= 0 "automatic" sentinel means Bellhop decides: left untouched
  const int automatic = -3000;
  tbh->setRaysNumber( automatic );
  tbh->checkBeamCounts();

  if ( tbh->getRaysNumber() != automatic ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "checkBeamCounts() should leave the automatic (<= 0) sentinel untouched");
  }

  // An already-usable count is never modified
  tbh->setRaysNumber( 7 );
  tbh->checkBeamCounts();

  if ( tbh->getRaysNumber() != 7 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "checkBeamCounts() should leave total_rays >= 2 untouched");
  }

  if (debug)
    cout << "Dec-2026 beam-count contract Tests Passed." << endl;
}


void WossBellhopTest::testAutoTopBCRule() {
  WOSS_TEST_TIMING_SCOPE()

  if (debug)
    cout << "Test: Dec-2026 auto top-BC rule..." << endl;

  const double freq = *frequencies_vector.begin();
  auto tbh = setupProtectedTest2D();

  // LONG altimetry ("LL"): OPTIONS1 top BC 'A' + the air top-halfspace record
  tbh->setAltimetryType( "LL" );
  writeCfgFiles2D( tbh, freq );
  assertTopHalfspaceRule( tbh, readFileLines( tbh->getBellhopEnvFilePath() ), "auto-topbc-long" );

  // SHORT altimetry ("LS"): vacuum top BC 'V' and no record at all. This exercises the same
  // 'V' + no-record branch as the "no altimetry" case (altimetry_value has no public setter,
  // and an absent profile reaches the identical long_alti == false decision).
  tbh->setAltimetryType( "LS" );
  writeCfgFiles2D( tbh, freq );
  assertTopHalfspaceRule( tbh, readFileLines( tbh->getBellhopEnvFilePath() ), "auto-topbc-short" );

  if (debug)
    cout << "Dec-2026 auto top-BC rule Tests Passed." << endl;
}


void WossBellhopTest::assertFortranSyntax2D( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines ) {
  // 13a. Fortran syntax-compliance checks on the re-written files
  // (structural schema checks; still Bellhop-free)

  // quote balance: quoted tokens in the DATA part of each env line (before
  // the '!' comment) must be closed. Apostrophes inside comment labels are
  // legitimate Bellhop label text ("SOURCE'S DEPTH", "RX'S RANGES", ...) and
  // are excluded from the count.
  {
    std::size_t quote_count = 0;

    for ( const auto& line : env_lines ) {
      const std::size_t comment_idx = line.find( '!' );
      const std::string data_part = ( comment_idx == std::string::npos ) ? line : line.substr( 0, comment_idx );
      quote_count += (std::size_t) std::count( data_part.begin(), data_part.end(), '\'' );
    }

    if ( ( quote_count % 2 ) != 0 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: unbalanced single quotes in env file data sections");
    }
  }

  // inline SSP profile block: P lines "<depth>  <speed>  0.0  1.0  0.0  0.0  /" after NMESH,
  // all profiles share the same depth grid, sediment section follows
  {
    const std::size_t nmesh_idx = findLineIndex( env_lines, "! NMESH SIGMAS Z(NSSP)", "protected-2d" );
    const std::size_t profile_size = (std::size_t) tbh->getNormalizedSspMap().begin()->second->size();

    for ( const auto& entry : tbh->getNormalizedSspMap() ) {
      if ( (std::size_t) entry.second->size() != profile_size ) {
        WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
      }
    }

    for ( std::size_t k = 1; k <= profile_size; ++k ) {
      if ( nmesh_idx + k >= env_lines.size() ) {
        WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
      }

      const std::string& profile_line = env_lines[ nmesh_idx + k ];

      if ( profile_line.find( '/' ) == std::string::npos ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: SSP profile line missing '/' record terminator");
      }

      const std::vector<double> ssp_tokens = tokensDoubles( profile_line, 6, "protected-2d", "SSP profile line" );

      // the four trailing columns are the explicit water defaults (Bellhop ReadSSP state-leak
      // workaround): betaR = 0.0, rho = 1.0, alphaI = 0.0, betaI = 0.0
      const double expected_trailing[4] = { 0.0, 1.0, 0.0, 0.0 };

      for ( std::size_t c = 0; c < 4; ++c ) {
        if ( ssp_tokens[ 2 + c ] != expected_trailing[c] ) {
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                              ( std::string("protected-2d: SSP profile line column ") + std::to_string( 3 + c )
                                + " is " + std::to_string( ssp_tokens[ 2 + c ] ) + ", expected "
                                + std::to_string( expected_trailing[c] ) ).c_str() );
        }
      }
    }

    if ( nmesh_idx + profile_size + 1 >= env_lines.size()
         || env_lines[ nmesh_idx + profile_size + 1 ].find( "'A*" ) == std::string::npos ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: sediment section does not follow the SSP profile block");
    }
  }

  // sediment value line: '/' terminator + type + geoacoustic values from the map
  {
    const std::size_t sed_idx = findLineIndex( env_lines, "! BOTTOM TYPE", "protected-2d" );

    if ( sed_idx + 1 >= env_lines.size() ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    const std::string& value_line = env_lines[ sed_idx + 1 ];
    const auto& bottom_sed = tbh->getSedimentMapBottom().begin()->second;

    if ( value_line.find( '/' ) == std::string::npos
         || value_line.find( bottom_sed->getType() ) == std::string::npos
         || value_line.find( bottom_sed->getStringValues() ) == std::string::npos ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: sediment value line missing '/' terminator, type or geoacoustic values");
    }
  }

  // '/' record terminators on every asserted value line
  {
    const char* const slash_sections[] = { "SOURCE'S DEPTH", "! RX'S DEPTH", "! RX'S RANGES", "! START, END ANGLES" };

    for ( const char* const section : slash_sections ) {
      if ( env_lines[ findLineIndex( env_lines, section, "protected-2d" ) ].find( '/' ) == std::string::npos ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                            ( std::string("protected-2d: value line of '") + section + "' missing '/' record terminator" ).c_str() );
      }
    }
  }
}


void WossBellhopTest::assertSspMatrixSchema2D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 13b. .ssp matrix schema (conditional: written only when more than one
  //      normalized profile exists): N = map.size() + 2 columns, P rows
  if ( tbh->getNormalizedSspMap().size() > 1 ) {
    std::vector<std::string> ssp_lines = readFileLines( tbh->getSspFilePath() );

    const std::size_t nssp = tbh->getNormalizedSspMap().size() + 2;
    const std::size_t profile_size = (std::size_t) tbh->getNormalizedSspMap().begin()->second->size();

    if ( ssp_lines.size() != 2 + profile_size ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: .ssp line count does not match 2 + profile size");
    }

    {
      std::istringstream iss( ssp_lines[0] );
      std::size_t nssp_file = 0;
      iss >> nssp_file;
      if ( iss.fail() || nssp_file != nssp ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: .ssp NSSP count mismatch");
      }
    }

    if ( parseLineDoubles( ssp_lines[1], "protected-2d", ".ssp ranges line" ).size() != nssp ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: .ssp ranges line token count mismatch");
    }

    for ( std::size_t k = 2; k < ssp_lines.size(); ++k ) {
      if ( parseLineDoubles( ssp_lines[k], "protected-2d", ".ssp matrix line" ).size() != nssp ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: .ssp matrix line token count mismatch");
      }
    }
  }
}


void WossBellhopTest::assertBathySchema2D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 13c. 2D .bty schema: quoted type line, value count, count lines >= 2 tokens
  {
    std::vector<std::string> bty_lines = readFileLines( tbh->getBathymetryFilePath() );

    if ( bty_lines.size() < 2 ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
    }

    const std::string& type_line = bty_lines[0];
    const std::size_t first_ns = type_line.find_first_not_of( " \t" );
    const std::size_t last_ns = type_line.find_last_not_of( " \t\r" );
    const std::string trimmed_type = ( first_ns == std::string::npos ) ? std::string() : type_line.substr( first_ns, last_ns - first_ns + 1 );

    if ( trimmed_type != "'LL'" ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: bathymetry type line is not 'LL'");
    }

    std::size_t written_values = 0;
    {
      std::istringstream iss( bty_lines[1] );
      iss >> written_values;
      if ( iss.fail() || written_values < 1 ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: bathymetry value count missing or less than 1");
      }
    }

    if ( bty_lines.size() != 2 + written_values ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: bathymetry line count does not match the header count");
    }

    for ( std::size_t k = 2; k < bty_lines.size(); ++k ) {
      if ( parseLineDoubles( bty_lines[k], "protected-2d", ".bty value line" ).size() < 2 ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: bathymetry value line has fewer than 2 tokens");
      }
    }
  }
}


void WossBellhopTest::testProtectedFunctions3D() {
  WOSS_TEST_TIMING_SCOPE()

  const double freq = *frequencies_vector.begin();
  const CoordZ& tx = tx_coordz_vector[0];
  const CoordZ& rx = rx_coordz_vector[0];
  const double D = tx.getGreatCircleDistance( rx );

  auto tbh = setupProtectedTest3D();

  assertOffsetsAndGrids3D( tbh );

  writeCfgFiles3D( tbh, freq );

  auto env_lines = readFileLines( tbh->getBellhopEnvFilePath() );

  assertEnvContent3D( tbh, env_lines );

  assertSideFiles3D( tbh );

  assertSspMapAndGrids3D( tbh, D );

  assertFortranSyntax3D( tbh, env_lines );

  assertBathySchema3D( tbh );

  assertSspMatrixSchema3D( tbh );

  assertSspNormalizedResolution( tbh, "protected-3d" );

  assertAltimetrySchema3D( tbh );

  assertAltimetryCircular3D( tbh );

  assertAltimetryProvinceConsistency3D( tbh );

  assertSspValues3D( tbh, tx, rx, "protected-3d" );
}


std::shared_ptr<TestBellhopWoss> WossBellhopTest::setupProtectedTest3D() {
  const std::string work_dir = res_path + "protected_3D/";

  // 1. Manager
  auto curr_woss_manager = woss_controller->getWossManager();

  if (curr_woss_manager == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  // 2. Re-configure the shared creator for the 3D protected phase
  curr_woss_manager->reset();
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(work_dir);
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_3D);
  bellhop_creator->setAltimetryType("RL");
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("R");

  // 3. Initialized (but NOT run) TestBellhopWoss
  auto woss_sh = curr_woss_manager->getActiveWoss( tx_coordz_vector[0], rx_coordz_vector[0], *frequencies_vector.begin(), *frequencies_vector.begin() );

  if (woss_sh == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  // 4. Downcast to the test type
  auto tbh = std::dynamic_pointer_cast<TestBellhopWoss>( woss_sh );

  if (tbh == nullptr) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "protected-3d: getActiveWoss() did not return a TestBellhopWoss");
  }

  // 5. Mode check
  if (tbh->is3DMode() == false) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  return tbh;
}


void WossBellhopTest::assertOffsetsAndGrids3D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 6. checkXyOffsets: the doConfig() offsets (0.0 km) are in box, so the call
  //    must return (the function std::exit(1)s on out-of-box offsets): reaching
  //    step 7 IS the assertion. Same for the reduced-grid recomputations,
  //    already run once by initialize(): idempotent re-invocation.
  tbh->checkXyOffsets();
  tbh->computeReducedBathyGrid3D();
  tbh->computeReducedSSPGrid3D();

  // initCoordZGrid3D re-invocation: exercises yGrid3DValue() indirectly (that
  // constexpr function is defined only in ac-toolbox-woss.cpp and cannot be
  // odr-used from this test TU; see also the note in testProtectedFunctions2D)
  if ( tbh->initCoordZGrid3D() == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }
}


void WossBellhopTest::writeCfgFiles3D( const std::shared_ptr<TestBellhopWoss>& tbh, double freq ) {
  // 7. Writer sequence, production order (3D variants)
  if ( tbh->openCfgStreamForTest( freq, 0 ) == false ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  tbh->writeBathymetryFile3D();
  tbh->writeAltimetryFile3D( 0 );
  tbh->writeHeader( freq, 0 );
  tbh->writeNormalizedSSP3D( 0 );
  tbh->writeSediment();
  tbh->writeTransmitter();
  tbh->writeReceiver();
  tbh->writeRayOptions();
  tbh->writeBox();

  tbh->closeCfgStreamForTest();
}


void WossBellhopTest::assertEnvContent3D( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines ) {
  // 8. Env-file content assertions
  // Dec-2026 auto top-BC rule: OPTIONS1 position 2 + the conditional top-halfspace record
  assertTopHalfspaceRule( tbh, env_lines, "protected-3d" );

  // 3D-only SOURCE X section: count line + single value line at tx_min_x_offset = 0.0
  // (the value prints as "0": ostream default format trims trailing zeros —
  //  parse it as a double instead of substring-matching "0.0")
  {
    std::size_t sx_idx = findLineIndex( env_lines, "! SOURCE X COORDINATES", "protected-3d" );
    checkClose( tokensDoubles( env_lines[ sx_idx ], 1, "protected-3d", "SOURCE X COORDINATES" )[0], (double) tbh->getTotalTransmitters(), "protected-3d", "env SOURCE X count" );

    if ( sx_idx + 1 >= env_lines.size() ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    checkClose( tokensDoubles( env_lines[ sx_idx + 1 ], 1, "protected-3d", "SOURCE X value" )[0], 0.0, "protected-3d", "env SOURCE X value" );
  }

  // 3D-only SOURCE Y section
  {
    std::size_t sy_idx = findLineIndex( env_lines, "! SOURCE Y COORDINATES", "protected-3d" );
    checkClose( tokensDoubles( env_lines[ sy_idx ], 1, "protected-3d", "SOURCE Y COORDINATES" )[0], (double) tbh->getTotalTransmitters(), "protected-3d", "env SOURCE Y count" );

    if ( sy_idx + 1 >= env_lines.size() ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    checkClose( tokensDoubles( env_lines[ sy_idx + 1 ], 1, "protected-3d", "SOURCE Y value" )[0], 0.0, "protected-3d", "env SOURCE Y value" );
  }

  checkClose( tokensDoubles( env_lines[ findLineIndex( env_lines, "! NUMBER OF RX DEPTH(S)", "protected-3d" ) ], 1, "protected-3d", "NUMBER OF RX DEPTH(S)" )[0], (double) tbh->getRxTotalDepths(), "protected-3d", "env NUMBER OF RX DEPTH(S)" );

  // 3D-only receiver bearing section: structural (two numeric tokens on the values line)
  {
    std::size_t th_idx = findLineIndex( env_lines, "! NUMBER OF RECEIVER BEARING ANGLES", "protected-3d" );

    if ( th_idx + 1 >= env_lines.size() ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }

    auto theta_values = tokensDoubles( env_lines[ th_idx + 1 ], 2, "protected-3d", "RECEIVER BEARING ANGLES" );

    if ( theta_values.size() != 2 ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
    }
  }

  // RAY OPTIONS: the BELLHOP_3D run-type flag '3' is appended by writeRayOptions
  // as the last character of the quoted token
  {
    const std::string& ray_line = env_lines[ findLineIndex( env_lines, "! RAY OPTIONS", "protected-3d" ) ];
    const std::size_t first_q = ray_line.find( '\'' );
    const std::size_t last_q = ray_line.rfind( '\'' );

    if ( first_q == std::string::npos || last_q == std::string::npos || last_q <= first_q ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: RAY OPTIONS line has no quoted token");
    }

    const std::string quoted = ray_line.substr( first_q + 1, last_q - first_q - 1 );

    if ( quoted.empty() || quoted.back() != '3' ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: RAY OPTIONS quoted token does not end with the '3' run-type flag");
    }
  }

  // 3D-only bearing take-off section presence
  findLineIndex( env_lines, "! NUMBER OF BEARING TAKE-OFF ANGLES", "protected-3d" );

  {
    auto box = tokensDoubles( env_lines[ findLineIndex( env_lines, "! RAY-STEP, BOX X, BOX Y, BOX DEPTH", "protected-3d" ) ], 4, "protected-3d", "3D BOX" );
    checkClose( box[0], 0.0, "protected-3d", "env ray-step" );
    checkClose( box[1], tbh->getBoxX3D() / 1000.0, "protected-3d", "env BOX X" );
    checkClose( box[2], tbh->getBoxY3D() / 1000.0, "protected-3d", "env BOX Y" );
    checkClose( box[3], tbh->getBoxDepth(), "protected-3d", "env BOX DEPTH" );
  }

  {
    const std::string& bottom_line = env_lines[ findLineIndex( env_lines, "! BOTTOM TYPE", "protected-3d" ) ];
    if ( bottom_line.compare( 0, 8, "'A*' 0.0" ) != 0 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: BOTTOM TYPE line does not start with 'A*' 0.0");
    }
  }
}


void WossBellhopTest::assertSideFiles3D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 9. Side-file assertions
  {
    // .bty 3D header: line 1 = type code ('R' method + 'L' long syntax = "RL"),
    // line 2 = nx_ext integer (reduced x count + 2 extrapolated boundaries >= 4)
    std::ifstream bty_in( tbh->getBathymetryFilePath() );

    if ( bty_in.is_open() == false ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
    }

    std::string type_line;
    std::getline( bty_in, type_line );
    std::string nx_line;
    std::getline( bty_in, nx_line );

    const std::size_t first_ns = type_line.find_first_not_of( " \t" );
    const std::size_t last_ns = type_line.find_last_not_of( " \t\r" );
    const std::string trimmed_type = ( first_ns == std::string::npos ) ? std::string() : type_line.substr( first_ns, last_ns - first_ns + 1 );

    if ( trimmed_type != "RL" ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry type line is not 'RL'");
    }

    int nx_ext = 0;
    {
      std::istringstream iss( nx_line );
      iss >> nx_ext;
      if ( iss.fail() || nx_ext < 4 ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry nx_ext header missing or < 4");
      }
    }
  }

  // .ati 3D is written conditionally by production (only when the altimetry is
  // valid): mirror that contract — assert non-empty iff isAltimetryValid()
  if ( tbh->isAltimetryValid() ) {
    checkNonemptyFile( tbh->getAltimetryFilePath(), "protected-3d", "altimetry-3d" );
  }

  checkNonemptyFile( tbh->getSspFilePath(), "protected-3d", "ssp-3d" );
}


void WossBellhopTest::assertSspMapAndGrids3D( const std::shared_ptr<TestBellhopWoss>& tbh, double D ) {
  // 10. 3D normalized SSP map assertions
  const auto& ssp_map_3D = tbh->getNormalizedSspMap3D();

  if ( ssp_map_3D.empty() ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  for ( const auto& entry : ssp_map_3D ) {
    if ( entry.second == nullptr || entry.second->isValid() == false ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
    }
  }

  // 11. Static grid-value coverage: yGrid3DValue() is constexpr but defined
  //     ONLY in ac-toolbox-woss.cpp (not in the header), so it cannot be
  //     odr-used from this test TU without violating the zero-production-diff
  //     constraint; it is exercised indirectly by the initCoordZGrid3D()
  //     re-invocation of step 6. computeRequiredYRange3D() IS defined in the
  //     header: check it directly (self-consistent, no private grid state).
  const double y_range = tbh->computeRequiredYRange3D( D, WBT_CFG_MIN_THETA_RX_3D, WBT_CFG_MAX_THETA_RX_3D, WBT_CFG_MIN_BETA_TX_3D, WBT_CFG_MAX_BETA_TX_3D );

  if ( ( y_range > 0.0 ) == false ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "protected-3d: computeRequiredYRange3D returned a non-positive y-range");
  }
}


void WossBellhopTest::assertFortranSyntax3D( const std::shared_ptr<TestBellhopWoss>& tbh, const std::vector<std::string>& env_lines ) {
  // 12a. Fortran syntax-compliance checks on the re-written files

  // quote balance: quoted tokens in the DATA part of each env line (before
  // the '!' comment) must be closed. Apostrophes inside comment labels are
  // legitimate Bellhop label text ("SOURCE'S DEPTH", "RX'S RANGES", ...) and
  // are excluded from the count.
  {
    std::size_t quote_count = 0;

    for ( const auto& line : env_lines ) {
      const std::size_t comment_idx = line.find( '!' );
      const std::string data_part = ( comment_idx == std::string::npos ) ? line : line.substr( 0, comment_idx );
      quote_count += (std::size_t) std::count( data_part.begin(), data_part.end(), '\'' );
    }

    if ( ( quote_count % 2 ) != 0 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: unbalanced single quotes in env file data sections");
    }
  }

  // inline SSP profile block: P lines "<depth>  <speed>  0.0  1.0  0.0  0.0  /" after NMESH,
  // all 3D profiles share the same depth grid, sediment section follows
  {
    const std::size_t nmesh_idx = findLineIndex( env_lines, "! NMESH SIGMAS Z(NSSP)", "protected-3d" );
    const std::size_t profile_size = (std::size_t) tbh->getNormalizedSspMap3D().begin()->second->size();

    for ( const auto& entry : tbh->getNormalizedSspMap3D() ) {
      if ( (std::size_t) entry.second->size() != profile_size ) {
        WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
      }
    }

    for ( std::size_t k = 1; k <= profile_size; ++k ) {
      if ( nmesh_idx + k >= env_lines.size() ) {
        WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
      }

      const std::string& profile_line = env_lines[ nmesh_idx + k ];

      if ( profile_line.find( '/' ) == std::string::npos ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: SSP profile line missing '/' record terminator");
      }

      const std::vector<double> ssp_tokens = tokensDoubles( profile_line, 6, "protected-3d", "SSP profile line" );

      // the four trailing columns are the explicit water defaults: 
      // betaR = 0.0, rho = 1.0, alphaI = 0.0, betaI = 0.0
      const double expected_trailing[4] = { 0.0, 1.0, 0.0, 0.0 };

      for ( std::size_t c = 0; c < 4; ++c ) {
        if ( ssp_tokens[ 2 + c ] != expected_trailing[c] ) {
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                              ( std::string("protected-3d: SSP profile line column ") + std::to_string( 3 + c )
                                + " is " + std::to_string( ssp_tokens[ 2 + c ] ) + ", expected "
                                + std::to_string( expected_trailing[c] ) ).c_str() );
        }
      }
    }

    if ( nmesh_idx + profile_size + 1 >= env_lines.size()
         || env_lines[ nmesh_idx + profile_size + 1 ].find( "'A*" ) == std::string::npos ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: sediment section does not follow the SSP profile block");
    }
  }

  // '/' record terminators on every asserted value line
  {
    const char* const slash_sections[] = { "SOURCE'S DEPTH", "! RX'S DEPTH", "! RX'S RANGES", "! RECEIVER BEARING ANGLES", "! BEARING TAKE-OFF ANGLES" };

    for ( const char* const section : slash_sections ) {
      if ( env_lines[ findLineIndex( env_lines, section, "protected-3d" ) ].find( '/' ) == std::string::npos ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                            ( std::string("protected-3d: value line of '") + section + "' missing '/' record terminator" ).c_str() );
      }
    }
  }
}


void WossBellhopTest::assertBathySchema3D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 12b. 3D .bty full schema: type code, nx/ny headers, depth matrix,
  //      province-index grid, province count, per-province geoacoustics
  {
    std::vector<std::string> bty_lines = readFileLines( tbh->getBathymetryFilePath() );

    if ( bty_lines.size() < 5 ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
    }

    const std::string& type_line = bty_lines[0];
    const std::size_t first_ns = type_line.find_first_not_of( " \t" );
    const std::size_t last_ns = type_line.find_last_not_of( " \t\r" );
    const std::string trimmed_type = ( first_ns == std::string::npos ) ? std::string() : type_line.substr( first_ns, last_ns - first_ns + 1 );

    if ( trimmed_type != "RL" ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry type line is not 'RL'");
    }

    const std::size_t nx = parseInt( bty_lines[1], "protected-3d", ".bty nx header" );
    const std::size_t ny = parseInt( bty_lines[3], "protected-3d", ".bty ny header" );

    if ( nx < 4 || ny < 4 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry nx/ny header less than 4");
    }

    if ( parseLineDoubles( bty_lines[2], "protected-3d", ".bty x line" ).size() != nx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry x line token count mismatch");
    }

    if ( parseLineDoubles( bty_lines[4], "protected-3d", ".bty y line" ).size() != ny ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry y line token count mismatch");
    }

    // depth matrix (ny lines) + province-index grid (ny lines), nx tokens each
    if ( bty_lines.size() < 5 + 2 * ny + 1 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry file truncated before the province count");
    }

    for ( std::size_t k = 0; k < 2 * ny; ++k ) {
      if ( parseLineDoubles( bty_lines[5 + k], "protected-3d", ".bty matrix line" ).size() != nx ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry matrix line token count mismatch");
      }
    }

    const std::size_t num_provinces = parseInt( bty_lines[5 + 2 * ny], "protected-3d", ".bty province count" );

    if ( num_provinces < 1 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry province count less than 1");
    }

    // province indices must lie in [1, num_provinces] or the Fortran reader ERROUTs
    for ( std::size_t k = 0; k < ny; ++k ) {
      auto province_line = parseLineDoubles( bty_lines[5 + ny + k], "protected-3d", ".bty province line" );

      for ( const double prov : province_line ) {
        if ( prov < 1.0 || prov > (double) num_provinces ) {
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: province index out of [1, num_provinces]");
        }
      }
    }

    if ( bty_lines.size() != 6 + 2 * ny + num_provinces ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: bathymetry line count does not match the schema");
    }

    for ( std::size_t k = 6 + 2 * ny; k < bty_lines.size(); ++k ) {
      const std::size_t f_ns = bty_lines[k].find_first_not_of( " \t\r" );

      if ( f_ns == std::string::npos ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: empty per-province geoacoustic line");
      }
    }
  }
}


void WossBellhopTest::assertSspMatrixSchema3D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 12c. 3D .ssp H-format schema (conditional: more than one 3D normalized
  //      profile): nx/ny/nz headers + nz*ny rows of nx values
  if ( tbh->getNormalizedSspMap3D().size() > 1 ) {
    std::vector<std::string> ssp_lines = readFileLines( tbh->getSspFilePath() );

    if ( ssp_lines.size() < 6 ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
    }

    const std::size_t profile_size = (std::size_t) tbh->getNormalizedSspMap3D().begin()->second->size();
    const std::size_t nx = parseInt( ssp_lines[0], "protected-3d", ".ssp nx header" );
    const std::size_t ny = parseInt( ssp_lines[2], "protected-3d", ".ssp ny header" );
    const std::size_t nz = parseInt( ssp_lines[4], "protected-3d", ".ssp nz header" );

    if ( nx < 4 || ny < 4 || nz < 1 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: .ssp nx/ny/nz header out of range");
    }

    if ( nz != profile_size ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: .ssp nz header does not match the profile size");
    }

    if ( parseLineDoubles( ssp_lines[1], "protected-3d", ".ssp x line" ).size() != nx
         || parseLineDoubles( ssp_lines[3], "protected-3d", ".ssp y line" ).size() != ny
         || parseLineDoubles( ssp_lines[5], "protected-3d", ".ssp z line" ).size() != nz ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: .ssp coordinate line token count mismatch");
    }

    if ( ssp_lines.size() != 6 + nz * ny ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: .ssp line count does not match 6 + nz*ny");
    }

    for ( std::size_t k = 6; k < ssp_lines.size(); ++k ) {
      if ( parseLineDoubles( ssp_lines[k], "protected-3d", ".ssp matrix line" ).size() != nx ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: .ssp matrix line token count mismatch");
      }
    }
  }
}


void WossBellhopTest::assertAltimetrySchema3D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // 12d. 3D .ati schema (conditional on altimetry validity, mirroring the
  //      production conditional write): type code, nx/ny headers, ny rows x nx
  if ( tbh->isAltimetryValid() ) {
    std::vector<std::string> ati_lines = readFileLines( tbh->getAltimetryFilePath() );

    if ( ati_lines.size() < 5 ) {
      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
    }

    const std::string& type_line = ati_lines[0];
    const std::size_t first_ns = type_line.find_first_not_of( " \t" );
    const std::size_t last_ns = type_line.find_last_not_of( " \t\r" );
    const std::string trimmed_type = ( first_ns == std::string::npos ) ? std::string() : type_line.substr( first_ns, last_ns - first_ns + 1 );

    if ( trimmed_type != "RL" && trimmed_type != "RS" ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry type line is not 'RL' or 'RS'");
    }

    const std::size_t nx = parseInt( ati_lines[1], "protected-3d", ".ati nx header" );
    const std::size_t ny = parseInt( ati_lines[3], "protected-3d", ".ati ny header" );

    if ( nx < 4 || ny < 4 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry nx/ny header less than 4");
    }

    if ( parseLineDoubles( ati_lines[2], "protected-3d", ".ati x line" ).size() != nx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry x line token count mismatch");
    }

    if ( parseLineDoubles( ati_lines[4], "protected-3d", ".ati y line" ).size() != ny ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry y line token count mismatch");
    }

    // altimetry matrix: ny lines of nx values
    if ( ati_lines.size() < 5 + ny ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry file truncated before the matrix end");
    }

    for ( std::size_t k = 0; k < ny; ++k ) {
      if ( parseLineDoubles( ati_lines[5 + k], "protected-3d", ".ati matrix line" ).size() != nx ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry matrix line token count mismatch");
      }
    }

    std::size_t expected_total = 5 + ny;

    // long format ('RL'): top-sediment province grid + count + geoacoustics
    if ( trimmed_type == "RL" ) {
      if ( ati_lines.size() < 5 + 2 * ny + 1 ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry file truncated before the province count");
      }

      for ( std::size_t k = 0; k < ny; ++k ) {
        if ( parseLineDoubles( ati_lines[5 + ny + k], "protected-3d", ".ati province line" ).size() != nx ) {
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry province line token count mismatch");
        }
      }

      const std::size_t num_provinces = parseInt( ati_lines[5 + 2 * ny], "protected-3d", ".ati province count" );

      if ( num_provinces < 1 ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry province count less than 1");
      }

      for ( std::size_t k = 0; k < ny; ++k ) {
        auto province_line = parseLineDoubles( ati_lines[5 + ny + k], "protected-3d", ".ati province line" );

        for ( const double prov : province_line ) {
          if ( prov < 1.0 || prov > (double) num_provinces ) {
            WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry province index out of [1, num_provinces]");
          }
        }
      }

      for ( std::size_t k = 6 + 2 * ny; k < ati_lines.size(); ++k ) {
        const std::size_t f_ns = ati_lines[k].find_first_not_of( " \t\r" );

        if ( f_ns == std::string::npos ) {
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: empty per-province geoacoustic line");
        }
      }

      expected_total = 6 + 2 * ny + num_provinces;
    }

    if ( ati_lines.size() != expected_total ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry line count does not match the schema");
    }
  }
}


void WossBellhopTest::assertAltimetryCircular3D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // Anti-corridor check of the 3D .ati grid (conditional on altimetry
  // validity, mirroring the production conditional write and the schema
  // assertion): the circle-symmetry map must be written as its exact
  // per-row intersections, not collapsed onto the transmitter-radius profile.
  if ( tbh->isAltimetryValid() == false ) {
    return;
  }

  std::vector<std::string> ati_lines = readFileLines( tbh->getAltimetryFilePath() );

  if ( ati_lines.size() < 5 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::size_t nx = parseInt( ati_lines[1], "protected-3d", ".ati nx header" );
  const std::size_t ny = parseInt( ati_lines[3], "protected-3d", ".ati ny header" );
  std::vector<double> xg_km = parseLineDoubles( ati_lines[2], "protected-3d", ".ati x line" );
  std::vector<double> yg_km = parseLineDoubles( ati_lines[4], "protected-3d", ".ati y line" );

  if ( xg_km.size() != nx || yg_km.size() != ny || ati_lines.size() < 5 + ny ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry circularity input parse mismatch");
  }

  // convert the km grid coordinates to meters
  std::vector<double> xg( nx );
  std::vector<double> yg( ny );

  for ( std::size_t i = 0; i < nx; ++i ) {
    xg[i] = xg_km[i] * 1000.0;
  }

  for ( std::size_t k = 0; k < ny; ++k ) {
    yg[k] = yg_km[k] * 1000.0;
  }

  // center column: the one whose x-grid coordinate is closest to zero
  std::size_t i0 = 0;

  for ( std::size_t i = 1; i < nx; ++i ) {
    if ( std::abs( xg[i] ) < std::abs( xg[i0] ) ) {
      i0 = i;
    }
  }

  std::size_t far_cells = 0;
  double min_d = HUGE_VAL;
  double min_d_val = 0.0;
  double cc_min = HUGE_VAL;
  double cc_max = -HUGE_VAL;

  for ( std::size_t k = 0; k < ny; ++k ) {
    std::vector<double> row = parseLineDoubles( ati_lines[5 + k], "protected-3d", ".ati matrix line" );

    if ( row.size() != nx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry circularity matrix line mismatch");
    }

    for ( std::size_t i = 0; i < nx; ++i ) {
      const double d = std::sqrt( xg[i] * xg[i] + yg[k] * yg[k] );

      // A1: far-field cells flat 0.0 (the circle-symmetry map is exactly 0.0 there)
      if ( d >= WBT_ATI_FAR_FIELD_ZERO_RADIUS ) {
        ++far_cells;

        if ( row[i] != 0.0 ) {
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: far-field altimetry cell not flat 0.0 (corridor signature)");
        }
      }

      // A2 tracking: value of the cell with the smallest radius
      if ( d < min_d ) {
        min_d = d;
        min_d_val = row[i];
      }

      // A3 tracking: center-column values across the y-rows
      if ( i == i0 ) {
        cc_min = std::min( cc_min, row[i] );
        cc_max = std::max( cc_max, row[i] );
      }
    }
  }

  if ( far_cells == 0 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: no far-field altimetry cell (degenerate geometry)");
  }

  // A2: interior ceiling present within the cave band
  if ( min_d_val < WBT_CAVE_CEILING_CENTER_DEPTH || min_d_val > WBT_CAVE_CEILING_RIM_DEPTH ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: interior ceiling cell outside the cave band");
  }

  // A3: anti-corridor — the center column must vary along y
  if ( cc_max - cc_min <= WBT_ATI_CORRIDOR_MIN_SPREAD ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: center column constant along y (corridor signature)");
  }
}


void WossBellhopTest::assertAltimetryProvinceConsistency3D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // Province/ceiling consistency of the 3D .ati grid (conditional on altimetry
  // validity, mirroring the production conditional write): every cell with
  // ceiling != 0.0 carries the cave-ceiling (HARD_BOTTOM) province, every cell
  // with ceiling == 0.0 the AIR province. Province identities are resolved from
  // the per-province geoacoustic lines (numbering-independent).
  if ( tbh->isAltimetryValid() == false ) {
    return;
  }

  std::vector<std::string> ati_lines = readFileLines( tbh->getAltimetryFilePath() );

  if ( ati_lines.size() < 5 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::string& type_line = ati_lines[0];
  const std::size_t first_ns = type_line.find_first_not_of( " \t" );
  const std::size_t last_ns = type_line.find_last_not_of( " \t\r" );
  const std::string trimmed_type = ( first_ns == std::string::npos ) ? std::string() : type_line.substr( first_ns, last_ns - first_ns + 1 );

  // Short format: no province block, nothing to check.
  if ( trimmed_type != "RL" ) {
    return;
  }

  const std::size_t nx = parseInt( ati_lines[1], "protected-3d", ".ati nx header" );
  const std::size_t ny = parseInt( ati_lines[3], "protected-3d", ".ati ny header" );

  if ( ati_lines.size() < 5 + 2 * ny + 1 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry file truncated before the province count");
  }

  const std::size_t num_provinces = parseInt( ati_lines[5 + 2 * ny], "protected-3d", ".ati province count" );

  int air_idx = 0;
  int hard_idx = 0;

  for ( std::size_t p = 0; p < num_provinces; ++p ) {
    const std::vector<double> geo = parseLineDoubles( ati_lines[6 + 2 * ny + p], "protected-3d", ".ati province geoacoustic line" );

    if ( geo.size() < 5 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry province geoacoustic line has fewer than 5 tokens");
    }

    // AIR: rho = 0.0012 [g/cm^3]; HARD_BOTTOM: alphaR = 5250 [m/s].
    if ( geo[2] < 0.01 ) {
      air_idx = static_cast<int>( p + 1 );
    }

    if ( geo[0] > 3000.0 ) {
      hard_idx = static_cast<int>( p + 1 );
    }
  }

  if ( air_idx == 0 || hard_idx == 0 || air_idx == hard_idx ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry provinces do not contain exactly one AIR and one HARD_BOTTOM province");
  }

  for ( std::size_t k = 0; k < ny; ++k ) {
    const std::vector<double> row = parseLineDoubles( ati_lines[5 + k], "protected-3d", ".ati matrix line" );
    const std::vector<double> prov = parseLineDoubles( ati_lines[5 + ny + k], "protected-3d", ".ati province line" );

    if ( row.size() != nx || prov.size() != nx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry province consistency line mismatch");
    }

    for ( std::size_t i = 0; i < nx; ++i ) {
      const int expected = ( row[i] != 0.0 ) ? hard_idx : air_idx;

      if ( prov[i] != static_cast<double>( expected ) ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-3d: altimetry province inconsistent with the ceiling value (map mismatch signature)");
      }
    }
  }
}


double WossBellhopTest::mcIncoherentLevelDb( const TimeArr& time_arr ) const {
  double sum_power = 0.0;

  for ( auto it = time_arr.begin(); it != time_arr.end(); ++it ) {
    double amp = std::abs( it->second );
    sum_power += amp * amp;
  }

  if ( sum_power <= 0.0 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "mc: incoherent power sum is non-positive");
  }

  return -10.0 * std::log10( sum_power );
}


void WossBellhopTest::runMonteCarloTests() {
  // Restore the canonical 2D ARR configuration on the shared creator: the protected
  // 3D phase leaves it in the 3D state (mode "A", BELLHOP_3D, "RL"/"LL"/"R").
  bellhop_creator->setBhMode("a");
  bellhop_creator->setWrkDirPath(res_path + "mc_runs/");
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_2D);
  bellhop_creator->setAltimetryType("L");
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("D");

  const CoordZ& tx = tx_coordz_vector[0];
  const CoordZ& rx = rx_coordz_vector[0];
  const double freq = frequencies_vector[0];
  const double dist = tx.getGreatCircleDistance(rx);

  // --- N=1 reference sub-run (run 0 uses the EXACT SSP: no randomize consumption) ---
  auto gen_n1 = std::make_unique<RandomGenerator>(WBT_MC_SEED);
  gen_n1->initialize();
  SDefHandler::instance().setRandGenerator(std::move(gen_n1));

  bellhop_creator->setTotalRuns(1);
  auto woss_n1 = bellhop_creator->createWoss(tx, rx, freq, freq);

  if (woss_n1 == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (woss_n1->run() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=1 Bellhop run failed");
  }

  auto ta_n1 = woss_n1->getTimeArr(freq, tx.getDepth(), rx.getDepth(), dist);

  if (ta_n1 == nullptr || ta_n1->isValid() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=1 TimeArr is not valid");
  }

  auto avg_n1 = woss_n1->getAvgTimeArr(freq, tx.getDepth());

  if (avg_n1 == nullptr || avg_n1->isValid() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=1 avg TimeArr is not valid");
  }

  double level_n1 = mcIncoherentLevelDb(*ta_n1);
  double avg_level_n1 = mcIncoherentLevelDb(*avg_n1);

  // --- N=2 sub-run (fresh seed stream: the perturbation is reproducible independent
  //     of the earlier phases; run 1 randomizes the SSP from this stream) ---
  auto gen_n2 = std::make_unique<RandomGenerator>(WBT_MC_SEED);
  gen_n2->initialize();
  SDefHandler::instance().setRandGenerator(std::move(gen_n2));

  bellhop_creator->setTotalRuns(2);
  auto woss_n2 = bellhop_creator->createWoss(tx, rx, freq, freq);

  if (woss_n2 == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (woss_n2->run() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=2 Bellhop run failed");
  }

  auto ta_n2 = woss_n2->getTimeArr(freq, tx.getDepth(), rx.getDepth(), dist);

  if (ta_n2 == nullptr || ta_n2->isValid() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=2 TimeArr is not valid");
  }

  auto avg_n2 = woss_n2->getAvgTimeArr(freq, tx.getDepth());

  if (avg_n2 == nullptr || avg_n2->isValid() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=2 avg TimeArr is not valid");
  }

  double level_n2 = mcIncoherentLevelDb(*ta_n2);
  double avg_level_n2 = mcIncoherentLevelDb(*avg_n2);

  // --- N=5 sub-run (N-generality spot check: every run > 0 draws a fresh SSP
  //     perturbation from this stream, so runs 1..4 are independent samples;
  //     the sqrt(total_runs) divisor must keep the merged level consistent with
  //     the N=1 reference for ANY N, not only N=2) ---
  auto gen_n5 = std::make_unique<RandomGenerator>(WBT_MC_SEED);
  gen_n5->initialize();
  SDefHandler::instance().setRandGenerator(std::move(gen_n5));

  bellhop_creator->setTotalRuns(5);
  auto woss_n5 = bellhop_creator->createWoss(tx, rx, freq, freq);

  if (woss_n5 == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (woss_n5->run() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=5 Bellhop run failed");
  }

  auto ta_n5 = woss_n5->getTimeArr(freq, tx.getDepth(), rx.getDepth(), dist);

  if (ta_n5 == nullptr || ta_n5->isValid() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=5 TimeArr is not valid");
  }

  auto avg_n5 = woss_n5->getAvgTimeArr(freq, tx.getDepth());

  if (avg_n5 == nullptr || avg_n5->isValid() == false) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "mc: the N=5 avg TimeArr is not valid");
  }

  double level_n5 = mcIncoherentLevelDb(*ta_n5);
  double avg_level_n5 = mcIncoherentLevelDb(*avg_n5);

  double diff = std::abs(level_n2 - level_n1);
  double avg_diff = std::abs(avg_level_n2 - avg_level_n1);
  double diff_n5 = std::abs(level_n5 - level_n1);
  double avg_diff_n5 = std::abs(avg_level_n5 - avg_level_n1);

  if (debug) {
    cout << "mc: point path level N=1 = " << level_n1 << " dB; N=2 = " << level_n2 << " dB; |diff| = " << diff << " dB" << endl;
    cout << "mc: avg path level N=1 = " << avg_level_n1 << " dB; N=2 = " << avg_level_n2 << " dB; |diff| = " << avg_diff << " dB" << endl;
    cout << "mc: point path level N=1 = " << level_n1 << " dB; N=5 = " << level_n5 << " dB; |diff| = " << diff_n5 << " dB" << endl;
    cout << "mc: avg path level N=1 = " << avg_level_n1 << " dB; N=5 = " << avg_level_n5 << " dB; |diff| = " << avg_diff_n5 << " dB" << endl;
  }

  if (diff > WBT_MC_TOL_DB) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "mc: N=1 vs N=2 incoherent level difference exceeds the tolerance");
  }

  if (avg_diff > WBT_MC_TOL_DB) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "mc: N=1 vs N=2 avg TimeArr incoherent level difference exceeds the tolerance");
  }

  if (diff_n5 > WBT_MC_TOL_DB) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "mc: N=1 vs N=5 incoherent level difference exceeds the tolerance");
  }

  if (avg_diff_n5 > WBT_MC_TOL_DB) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM, "mc: N=1 vs N=5 avg TimeArr incoherent level difference exceeds the tolerance");
  }
}


void WossBellhopTest::runOffCenter3DTests() {
  WOSS_TEST_TIMING_SCOPE()

  // Restore the 3D protected-phase configuration on the shared creator: the MC phase
  // leaves it in the canonical 2D ARR state.
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "offcenter_3D/");
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_3D);
  bellhop_creator->setAltimetryType("RL");
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("R");
  bellhop_creator->setTotalRuns(1);

  const double freq = frequencies_vector[0];

  // Geometry (collinear: P0 at 0, tx at 300 m, rx at 800 m along bearing 0.0): the map
  // generator stays at P0; only the link moves off-center.
  const Coord p0( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG );
  const CoordZ tx_off( Coord::getCoordFromBearing( p0, 0.0, WBT_OFFCENTER_TX_OFFSET ), WBT_SCENARIO_TX_DEPTH );
  const CoordZ rx_off( Coord::getCoordFromBearing( p0, 0.0, WBT_OFFCENTER_RX_OFFSET ), WBT_SCENARIO_RX_DEPTH );

  // createWoss() -> initialize() writes the configuration files; Bellhop is NEVER executed.
  auto woss_u = bellhop_creator->createWoss( tx_off, rx_off, freq, freq );

  if (woss_u == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  auto tbh = std::dynamic_pointer_cast<TestBellhopWoss>( std::shared_ptr<Woss>( std::move( woss_u ) ) );

  if (tbh == nullptr) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: createWoss() did not return a TestBellhopWoss");
  }

  if (tbh->is3DMode() == false) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  assertOffCenterGrids3D( tbh, tx_off, rx_off );

  assertSspValues3D( tbh, tx_off, rx_off, "offcenter-3d" );
}


void WossBellhopTest::assertOffCenterGrids3D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx_off, const CoordZ& rx_off ) {
  // Off-center D2 guard: the transmitter is offset from the map generator P0, so every
  // written cell must equal the cave map at the nearest stored radial key to the cell's
  // TRUE generator distance (the tx-radius strip pipeline distorts the field geometrically).
  const double bearing_test = tx_off.getInitialBearing( rx_off );
  const Coord p0( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG );

  // ---- .ati grid ----
  std::vector<std::string> ati_lines = readFileLines( tbh->getAltimetryFilePath() );

  if ( ati_lines.size() < 5 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::string& ati_type_line = ati_lines[0];
  const std::size_t ati_first_ns = ati_type_line.find_first_not_of( " \t" );
  const std::size_t ati_last_ns = ati_type_line.find_last_not_of( " \t\r" );
  const std::string ati_trimmed_type = ( ati_first_ns == std::string::npos ) ? std::string() : ati_type_line.substr( ati_first_ns, ati_last_ns - ati_first_ns + 1 );

  if ( ati_trimmed_type != "RL" ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: altimetry file is not the long format");
  }

  const std::size_t nx = parseInt( ati_lines[1], "offcenter-3d", ".ati nx header" );
  const std::size_t ny = parseInt( ati_lines[3], "offcenter-3d", ".ati ny header" );
  const std::vector<double> xg_km = parseLineDoubles( ati_lines[2], "offcenter-3d", ".ati x line" );
  const std::vector<double> yg_km = parseLineDoubles( ati_lines[4], "offcenter-3d", ".ati y line" );

  // convert the km grid coordinates to meters
  std::vector<double> xg( nx );
  std::vector<double> yg( ny );

  for ( std::size_t i = 0; i < nx; ++i ) {
    xg[i] = xg_km[i] * 1000.0;
  }

  for ( std::size_t k = 0; k < ny; ++k ) {
    yg[k] = yg_km[k] * 1000.0;
  }

  if ( xg.size() != nx || yg.size() != ny || ati_lines.size() < 5 + 2 * ny + 1 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: altimetry input parse mismatch");
  }

  const std::size_t num_provinces = parseInt( ati_lines[5 + 2 * ny], "offcenter-3d", ".ati province count" );

  int air_idx = 0;
  int hard_idx = 0;

  for ( std::size_t p = 0; p < num_provinces; ++p ) {
    const std::vector<double> geo = parseLineDoubles( ati_lines[6 + 2 * ny + p], "offcenter-3d", ".ati province geoacoustic line" );

    if ( geo.size() < 5 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: altimetry province geoacoustic line has fewer than 5 tokens");
    }

    // AIR: rho = 0.0012 [g/cm^3]; HARD_BOTTOM: alphaR = 5250 [m/s].
    if ( geo[2] < 0.01 ) {
      air_idx = static_cast<int>( p + 1 );
    }

    if ( geo[0] > 3000.0 ) {
      hard_idx = static_cast<int>( p + 1 );
    }
  }

  if ( air_idx == 0 || hard_idx == 0 || air_idx == hard_idx ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: altimetry provinces do not contain exactly one AIR and one HARD_BOTTOM province");
  }

  // Effective-coordinate mapping: the extended-boundary rows/columns duplicate the nearest
  // kept point, so their effective coordinates are the adjacent kept ones (nx, ny >= 4 per
  // the schema assertion).
  std::vector<double> x_eff( nx );
  std::vector<double> y_eff( ny );

  for ( std::size_t i = 0; i < nx; ++i ) {
    x_eff[i] = ( i == 0 ) ? xg[1] : ( i == nx - 1 ? xg[nx - 2] : xg[i] );
  }

  for ( std::size_t k = 0; k < ny; ++k ) {
    y_eff[k] = ( k == 0 ) ? yg[1] : ( k == ny - 1 ? yg[ny - 2] : yg[k] );
  }

  for ( std::size_t k = 0; k < ny; ++k ) {
    const std::vector<double> row = parseLineDoubles( ati_lines[5 + k], "offcenter-3d", ".ati matrix line" );

    if ( row.size() != nx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: altimetry matrix line mismatch");
    }

    const std::vector<double> prov = parseLineDoubles( ati_lines[5 + ny + k], "offcenter-3d", ".ati province line" );

    if ( prov.size() != nx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: altimetry matrix line mismatch");
    }

    for ( std::size_t i = 0; i < nx; ++i ) {
      // Replicate initCoordZGrid3D()'s tangent-plane mapping (the tx cell maps to tx itself).
      const CoordZ coord = ( x_eff[i] == 0.0 && y_eff[k] == 0.0 )
        ? CoordZ( tx_off )
        : CoordZ( Coord::getCoordFromBearing( tx_off, bearing_test + std::atan2( y_eff[k], x_eff[i] ), std::sqrt( x_eff[i] * x_eff[i] + y_eff[k] * y_eff[k] ) ) );

      const double g = p0.getGreatCircleDistance( coord );
      const double k_near = nearestCaveKey( g );
      const double exp_ceiling = caveCeilingValue( k_near );

      // WBT_GRID_VALUE_TOL: the stored map value went through the 6-digit setup string.
      if ( std::abs( row[i] - exp_ceiling ) > WBT_GRID_VALUE_TOL ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                            ( "offcenter-3d: altimetry cell generator-distance value = " + std::to_string( row[i] ) + ", expected " + std::to_string( exp_ceiling ) ).c_str() );
      }

      const int exp_prov = ( exp_ceiling != 0.0 ) ? hard_idx : air_idx;

      if ( prov[i] != static_cast<double>( exp_prov ) ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: altimetry province inconsistent with the generator-distance ceiling value");
      }
    }
  }

  // ---- .bty grid ----
  std::vector<std::string> bty_lines = readFileLines( tbh->getBathymetryFilePath() );

  if ( bty_lines.size() < 5 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::string& bty_type_line = bty_lines[0];
  const std::size_t bty_first_ns = bty_type_line.find_first_not_of( " \t" );
  const std::size_t bty_last_ns = bty_type_line.find_last_not_of( " \t\r" );
  const std::string bty_trimmed_type = ( bty_first_ns == std::string::npos ) ? std::string() : bty_type_line.substr( bty_first_ns, bty_last_ns - bty_first_ns + 1 );

  if ( bty_trimmed_type != "RL" ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: bathymetry file is not the long format");
  }

  const std::size_t bnx = parseInt( bty_lines[1], "offcenter-3d", ".bty nx header" );
  const std::size_t bny = parseInt( bty_lines[3], "offcenter-3d", ".bty ny header" );
  const std::vector<double> bxg_km = parseLineDoubles( bty_lines[2], "offcenter-3d", ".bty x line" );
  const std::vector<double> byg_km = parseLineDoubles( bty_lines[4], "offcenter-3d", ".bty y line" );

  // convert the km grid coordinates to meters
  std::vector<double> bxg( bnx );
  std::vector<double> byg( bny );

  for ( std::size_t i = 0; i < bnx; ++i ) {
    bxg[i] = bxg_km[i] * 1000.0;
  }

  for ( std::size_t k = 0; k < bny; ++k ) {
    byg[k] = byg_km[k] * 1000.0;
  }

  if ( bxg.size() != bnx || byg.size() != bny || bty_lines.size() < 5 + 2 * bny + 1 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: bathymetry file truncated before the province count");
  }

  const std::size_t bnum_provinces = parseInt( bty_lines[5 + 2 * bny], "offcenter-3d", ".bty province count" );

  int bhard_idx = 0;
  int clay_idx = 0;

  for ( std::size_t p = 0; p < bnum_provinces; ++p ) {
    const std::vector<double> geo = parseLineDoubles( bty_lines[6 + 2 * bny + p], "offcenter-3d", ".bty province geoacoustic line" );

    if ( geo.size() < 5 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: bathymetry province geoacoustic line has fewer than 5 tokens");
    }

    // HARD_BOTTOM: alphaR = 5250 [m/s]; CLAY: alphaR = 800 [m/s].
    if ( geo[0] > 3000.0 ) {
      bhard_idx = static_cast<int>( p + 1 );
    }

    if ( geo[0] < 2000.0 ) {
      clay_idx = static_cast<int>( p + 1 );
    }
  }

  if ( bhard_idx == 0 || clay_idx == 0 || bhard_idx == clay_idx ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: bathymetry provinces do not contain exactly one HARD_BOTTOM and one CLAY province");
  }

  std::vector<double> bx_eff( bnx );
  std::vector<double> by_eff( bny );

  for ( std::size_t i = 0; i < bnx; ++i ) {
    bx_eff[i] = ( i == 0 ) ? bxg[1] : ( i == bnx - 1 ? bxg[bnx - 2] : bxg[i] );
  }

  for ( std::size_t k = 0; k < bny; ++k ) {
    by_eff[k] = ( k == 0 ) ? byg[1] : ( k == bny - 1 ? byg[bny - 2] : byg[k] );
  }

  for ( std::size_t k = 0; k < bny; ++k ) {
    const std::vector<double> depth = parseLineDoubles( bty_lines[5 + k], "offcenter-3d", ".bty matrix line" );

    if ( depth.size() != bnx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: bathymetry matrix line mismatch");
    }

    const std::vector<double> prov = parseLineDoubles( bty_lines[5 + bny + k], "offcenter-3d", ".bty province line" );

    if ( prov.size() != bnx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: bathymetry matrix line mismatch");
    }

    for ( std::size_t i = 0; i < bnx; ++i ) {
      const CoordZ coord = ( bx_eff[i] == 0.0 && by_eff[k] == 0.0 )
        ? CoordZ( tx_off )
        : CoordZ( Coord::getCoordFromBearing( tx_off, bearing_test + std::atan2( by_eff[k], bx_eff[i] ), std::sqrt( bx_eff[i] * bx_eff[i] + by_eff[k] * by_eff[k] ) ) );

      const double g = p0.getGreatCircleDistance( coord );
      const double k_near = nearestCaveKey( g );
      const double exp_depth = caveBathyValue( k_near );

      // WBT_GRID_VALUE_TOL: the stored map value went through the 6-digit setup string.
      if ( std::abs( depth[i] - exp_depth ) > WBT_GRID_VALUE_TOL ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                            ( "offcenter-3d: bathymetry cell generator-distance value = " + std::to_string( depth[i] ) + ", expected " + std::to_string( exp_depth ) ).c_str() );
      }

      // Bottom switch unchanged at cave_radius -> nearest-key boundary 480 m.
      const int exp_bottom_prov = ( k_near <= WBT_CAVE_RADIUS ) ? bhard_idx : clay_idx;

      if ( prov[i] != static_cast<double>( exp_bottom_prov ) ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-3d: bathymetry province inconsistent with the generator-distance depth value");
      }
    }
  }
}


double WossBellhopTest::nearestCaveKey( double g ) const {
  double best = WBT_CAVE_MAX_REQ;
  double best_dist = HUGE_VAL;

  for ( int i = 0; i <= WBT_CAVE_N_STEPS; ++i ) {
    const double r = -WBT_CAVE_MAX_REQ + ( 2.0 * WBT_CAVE_MAX_REQ / WBT_CAVE_N_STEPS ) * i;
    const double a = std::abs( r );
    const double dist = std::abs( g - a );

    if ( dist < best_dist || ( dist == best_dist && a > best ) ) {
      best_dist = dist;
      best = a;
    }
  }

  return best;
}


void WossBellhopTest::assertSspValues3D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx, const CoordZ& rx, const std::string& prefix ) {
  // SSP surface-value check vs the cave model: the iz=0 row of every column must carry the
  // inside profile (1515.0 [m/s]) below the nearest-key selection boundary and the outside
  // profile (1525.0 [m/s]) above it, both resolved at the cell's TRUE generator (P0)
  // distance. Both profiles must be present (a single profile is the TX-centered
  // resolution signature — D3).
  const double d_scenario = tx_coordz_vector[0].getGreatCircleDistance( rx_coordz_vector[0] );
  const double ssp_outside_range = WBT_CAVE_RADIUS + WBT_CAVE_SSP_OUTSIDE_FRACTION * ( d_scenario - WBT_CAVE_RADIUS );
  const double ssp_boundary = ( WBT_CAVE_RADIUS + ssp_outside_range ) / 2.0;

  std::vector<std::string> ssp_lines = readFileLines( tbh->getSspFilePath() );

  if ( ssp_lines.size() < 6 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::size_t nx = parseInt( ssp_lines[0], prefix, ".ssp nx header" );
  std::vector<double> xg = parseLineDoubles( ssp_lines[1], prefix, ".ssp x line" );
  const std::size_t ny = parseInt( ssp_lines[2], prefix, ".ssp ny header" );
  std::vector<double> yg = parseLineDoubles( ssp_lines[3], prefix, ".ssp y line" );
  const std::size_t nz = parseInt( ssp_lines[4], prefix, ".ssp nz header" );
  const std::vector<double> zg = parseLineDoubles( ssp_lines[5], prefix, ".ssp z line" );

  // convert the km grid coordinates to meters
  for ( std::size_t i = 0; i < xg.size(); ++i ) {
    xg[i] = xg[i] * 1000.0;
  }

  for ( std::size_t i = 0; i < yg.size(); ++i ) {
    yg[i] = yg[i] * 1000.0;
  }

  if ( xg.size() != nx || yg.size() != ny || zg.size() != nz || ssp_lines.size() < 6 + nz * ny ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, (prefix + ": ssp input parse mismatch").c_str());
  }

  const double bearing = tx.getInitialBearing( rx );
  const Coord p0( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG );

  // Effective-coordinate mapping (as in assertOffCenterGrids3D): the extended-boundary
  // rows/columns duplicate the nearest kept point's values, so their effective coordinates
  // are the adjacent kept ones. Required when a duplicated cell lies across the SSP switch
  // boundary (the off-center reduced grid clusters columns/rows near the switch).
  std::vector<double> x_eff( nx );
  std::vector<double> y_eff( ny );

  for ( std::size_t i = 0; i < nx; ++i ) {
    x_eff[i] = ( i == 0 ) ? xg[1] : ( i == nx - 1 ? xg[nx - 2] : xg[i] );
  }

  for ( std::size_t i = 0; i < ny; ++i ) {
    y_eff[i] = ( i == 0 ) ? yg[1] : ( i == ny - 1 ? yg[ny - 2] : yg[i] );
  }

  std::size_t inside_count = 0;
  std::size_t outside_count = 0;

  // iz outer, iy inner -> the iz=0 surface rows are file lines 6 .. 6+ny-1.
  for ( std::size_t iy = 0; iy < ny; ++iy ) {
    const std::vector<double> surf = parseLineDoubles( ssp_lines[6 + iy], prefix, ".ssp surface line" );

    if ( surf.size() != nx ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, (prefix + ": ssp surface line mismatch").c_str());
    }

    for ( std::size_t ix = 0; ix < nx; ++ix ) {
      // Replicate the cell coordinate exactly as assertOffCenterGrids3D (tx-cell special
      // case included), at the effective coordinates.
      const CoordZ coord = ( x_eff[ix] == 0.0 && y_eff[iy] == 0.0 )
        ? CoordZ( tx )
        : CoordZ( Coord::getCoordFromBearing( tx, bearing + std::atan2( y_eff[iy], x_eff[ix] ), std::sqrt( x_eff[ix] * x_eff[ix] + y_eff[iy] * y_eff[iy] ) ) );

      const double g = p0.getGreatCircleDistance( coord );

      // Columns within the ambiguity band of the selection boundary are not failed.
      if ( std::abs( g - ssp_boundary ) < WBT_SSP_BOUNDARY_BAND ) {
        continue;
      }

      const double expected = ( g < ssp_boundary ) ? WBT_SSP_INSIDE_SURFACE : WBT_SSP_OUTSIDE_SURFACE;
      checkClose( surf[ix], expected, prefix, "ssp surface value vs generator-distance model" );

      if ( g < ssp_boundary ) {
        ++inside_count;
      } else {
        ++outside_count;
      }
    }
  }

  if ( inside_count == 0 || outside_count == 0 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, (prefix + ": ssp grid resolved a single profile (expected the cave inside+outside split — TX-centered resolution signature)").c_str());
  }
}


void WossBellhopTest::assertSspNormalizedResolution( const std::shared_ptr<TestBellhopWoss>& tbh, const std::string& prefix ) {
  // Expected grid: WBT_CFG_NORMALIZED_SSP_DEPTH_STEPS equally-spaced points over
  // [0, WBT_CAVE_BATHY_OPEN_START_DEPTH] (5 m spacing on the cave world's [0, 300] range).
  const int n_expected = WBT_CFG_NORMALIZED_SSP_DEPTH_STEPS;
  const double min_depth = 0.0;
  const double max_depth = WBT_CAVE_BATHY_OPEN_START_DEPTH;
  const double spacing = ( max_depth - min_depth ) / ( n_expected - 1 );

  bool has_inside = false;
  bool has_outside = false;

  auto check_profile = [ & ]( const std::unique_ptr<SSP>& ssp ) {
    if ( ssp->size() != n_expected ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": normalized SSP profile depth count != the configured steps (total_depth_steps not honored)" ).c_str() );
    }

    std::size_t i = 0;
    for ( auto it = ssp->begin(); it != ssp->end(); ++it ) {
      if ( std::abs( (double)it->first.getValue() - ( min_depth + i * spacing ) ) > WBT_EXACT_TOL ) {
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": normalized SSP depth grid not equally spaced from 0 to the bathymetry clamp" ).c_str() );
      }
      ++i;
    }

    const auto v5 = ssp->findValue( 5.0 );
    const auto v10 = ssp->findValue( 10.0 );

    if ( v5 == ssp->end() || v10 == ssp->end() ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": normalized SSP grid misses the 5/10 m source nodes" ).c_str() );
    }

    if ( std::abs( v5->second - 1508.0 ) <= WBT_EXACT_TOL ) {
      has_inside = true;
    } else if ( std::abs( v5->second - 1527.5 ) <= WBT_EXACT_TOL ) {
      has_outside = true;
    } else {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": normalized SSP shallow sample not node-exact (smoothing signature)" ).c_str() );
    }

    if ( std::abs( v10->second - 1498.0 ) > WBT_EXACT_TOL && std::abs( v10->second - 1528.0 ) > WBT_EXACT_TOL ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": normalized SSP shallow sample not node-exact (smoothing signature)" ).c_str() );
    }
  };

  if ( tbh->is3DMode() == true ) {
    const auto& ssp_map_3D = tbh->getNormalizedSspMap3D();

    if ( ssp_map_3D.empty() == true ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE, ( prefix + ": normalized SSP map is empty" ).c_str() );
    }

    for ( const auto& entry : ssp_map_3D ) {
      check_profile( entry.second );
    }
  } else {
    const auto& ssp_map_2D = tbh->getNormalizedSspMap();

    if ( ssp_map_2D.empty() == true ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE, ( prefix + ": normalized SSP map is empty" ).c_str() );
    }

    for ( const auto& entry : ssp_map_2D ) {
      check_profile( entry.second );
    }
  }

  if ( has_inside == false || has_outside == false ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": normalized SSP map does not hold both cave profiles node-exact" ).c_str() );
  }
}


void WossBellhopTest::runOffCenter2DTests() {
  WOSS_TEST_TIMING_SCOPE()

  // Restore the 2D protected-phase configuration on the shared creator: the off-center 3D
  // phase leaves it in the 3D state.
  bellhop_creator->setBhMode("A");
  bellhop_creator->setWrkDirPath(res_path + "offcenter_2D/");
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_2D);
  bellhop_creator->setAltimetryType("LL");
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("D");
  bellhop_creator->setTotalRuns(1);

  const double freq = frequencies_vector[0];

  // Geometry (collinear: P0 at 0, tx at 300 m, rx at 800 m along bearing 0.0): the map
  // generator stays at P0; only the link moves off-center.
  const Coord p0( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG );
  const CoordZ tx_off( Coord::getCoordFromBearing( p0, 0.0, WBT_OFFCENTER_TX_OFFSET ), WBT_SCENARIO_TX_DEPTH );
  const CoordZ rx_off( Coord::getCoordFromBearing( p0, 0.0, WBT_OFFCENTER_RX_OFFSET ), WBT_SCENARIO_RX_DEPTH );

  // createWoss() -> initialize() writes the configuration files; Bellhop is NEVER executed.
  auto woss_u = bellhop_creator->createWoss( tx_off, rx_off, freq, freq );

  if (woss_u == nullptr) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  auto tbh = std::dynamic_pointer_cast<TestBellhopWoss>( std::shared_ptr<Woss>( std::move( woss_u ) ) );

  if (tbh == nullptr) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: createWoss() did not return a TestBellhopWoss");
  }

  if (tbh->is3DMode() == true) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_WRONG_STATE);
  }

  assertOffCenterGrids2D( tbh, tx_off, rx_off );

  assertSspValues2D( tbh, tx_off, rx_off, "offcenter-2d" );
}


void WossBellhopTest::assertOffCenterGrids2D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx_off, const CoordZ& rx_off ) {
  // Off-center D2 guard (2D line form): the transmitter is offset from the map generator P0, so
  // every written line must equal the cave map at the nearest stored radial key to the line
  // position's TRUE generator distance (the tx-radius strip pipeline distorts the field
  // geometrically). The line geographic positions replicate the 1D slice of the tangent-plane
  // mapping (bearing = tx.getInitialBearing(rx), signed offset along it; the r == 0.0 line maps
  // to tx itself). The .ati/.bty lines are all real grid points, so NO effective-coordinate
  // substitution applies here (unlike the 3D grids and the assertSspValues2D box columns).
  const double bearing_test = tx_off.getInitialBearing( rx_off );
  const Coord p0( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG );

  // ---- .ati lines ----
  std::vector<std::string> ati_lines = readFileLines( tbh->getAltimetryFilePath() );

  if ( ati_lines.size() < 3 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::string& ati_type_line = ati_lines[0];
  const std::size_t ati_first_ns = ati_type_line.find_first_not_of( " \t" );
  const std::size_t ati_last_ns = ati_type_line.find_last_not_of( " \t\r" );
  const std::string ati_trimmed_type = ( ati_first_ns == std::string::npos ) ? std::string() : ati_type_line.substr( ati_first_ns, ati_last_ns - ati_first_ns + 1 );

  if ( ati_trimmed_type != "'LL'" ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: altimetry file is not the long format");
  }

  const std::size_t count = parseInt( ati_lines[1], "offcenter-2d", ".ati line count" );

  if ( ati_lines.size() < 2 + count ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: altimetry input parse mismatch");
  }

  double prev_r_m = 0.0;

  for ( std::size_t k = 0; k < count; ++k ) {
    const std::vector<double> tokens = parseLineDoubles( ati_lines[2 + k], "offcenter-2d", ".ati line" );

    if ( tokens.size() != 7 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: altimetry line token count mismatch");
    }

    const double r_m = tokens[0] * 1000.0;
    const double alt = tokens[1];

    if ( k > 0 && r_m <= prev_r_m ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: altimetry ranges are not strictly increasing");
    }

    prev_r_m = r_m;

    // 1D slice of the tangent-plane mapping (the tx line maps to tx itself).
    const CoordZ coord = ( r_m == 0.0 )
      ? CoordZ( tx_off )
      : CoordZ( Coord::getCoordFromBearing( tx_off, bearing_test + std::atan2( 0.0, r_m ), std::fabs( r_m ) ) );

    const double g = p0.getGreatCircleDistance( coord );
    const double k_near = nearestCaveKey( g );
    const double exp_alt = caveCeilingValue( k_near );

    // WBT_GRID_VALUE_TOL: the stored map value went through the 6-digit setup string.
    if ( std::abs( alt - exp_alt ) > WBT_GRID_VALUE_TOL ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                          ( "offcenter-2d: altimetry line generator-distance value = " + std::to_string( alt ) + ", expected " + std::to_string( exp_alt ) ).c_str() );
    }

    // Top sediment follows the ceiling-zero quantization (the D1 switch at the 840 m
    // nearest-key boundary): HARD_BOTTOM where the ceiling is non-zero, AIR where it vanishes.
    const double* exp_sed = ( exp_alt != 0.0 ) ? WBT_SEDIM_HARD_BOTTOM : WBT_SEDIM_AIR;

    for ( int t = 0; t < 5; ++t ) {
      checkClose( tokens[2 + t], exp_sed[t], "offcenter-2d", "ati top-sediment token " + std::to_string( t ) + " vs the cave model" );
    }
  }

  // ---- .bty lines ----
  std::vector<std::string> bty_lines = readFileLines( tbh->getBathymetryFilePath() );

  if ( bty_lines.size() < 3 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::string& bty_type_line = bty_lines[0];
  const std::size_t bty_first_ns = bty_type_line.find_first_not_of( " \t" );
  const std::size_t bty_last_ns = bty_type_line.find_last_not_of( " \t\r" );
  const std::string bty_trimmed_type = ( bty_first_ns == std::string::npos ) ? std::string() : bty_type_line.substr( bty_first_ns, bty_last_ns - bty_first_ns + 1 );

  if ( bty_trimmed_type != "'LL'" ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: bathymetry file is not the long format");
  }

  const std::size_t bcount = parseInt( bty_lines[1], "offcenter-2d", ".bty line count" );

  if ( bty_lines.size() < 2 + bcount ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: bathymetry input parse mismatch");
  }

  double prev_b_r_m = 0.0;

  for ( std::size_t k = 0; k < bcount; ++k ) {
    const std::vector<double> tokens = parseLineDoubles( bty_lines[2 + k], "offcenter-2d", ".bty line" );

    if ( tokens.size() != 7 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: bathymetry line token count mismatch");
    }

    const double r_m = tokens[0] * 1000.0;
    const double dep = tokens[1];

    if ( k > 0 && r_m <= prev_b_r_m ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "offcenter-2d: bathymetry ranges are not strictly increasing");
    }

    prev_b_r_m = r_m;

    const CoordZ coord = ( r_m == 0.0 )
      ? CoordZ( tx_off )
      : CoordZ( Coord::getCoordFromBearing( tx_off, bearing_test + std::atan2( 0.0, r_m ), std::fabs( r_m ) ) );

    const double g = p0.getGreatCircleDistance( coord );
    const double k_near = nearestCaveKey( g );
    const double exp_dep = caveBathyValue( k_near );

    // WBT_GRID_VALUE_TOL: the stored map value went through the 6-digit setup string.
    if ( std::abs( dep - exp_dep ) > WBT_GRID_VALUE_TOL ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                          ( "offcenter-2d: bathymetry line generator-distance value = " + std::to_string( dep ) + ", expected " + std::to_string( exp_dep ) ).c_str() );
    }

    // Bottom switch unchanged at cave_radius -> nearest-key boundary 480 m.
    const double* exp_sed = ( k_near <= WBT_CAVE_RADIUS ) ? WBT_SEDIM_HARD_BOTTOM : WBT_SEDIM_CLAY;

    for ( int t = 0; t < 5; ++t ) {
      checkClose( tokens[2 + t], exp_sed[t], "offcenter-2d", "bty bottom-sediment token " + std::to_string( t ) + " vs the cave model" );
    }
  }
}


void WossBellhopTest::assertSspValues2D( const std::shared_ptr<TestBellhopWoss>& tbh, const CoordZ& tx, const CoordZ& rx, const std::string& prefix ) {
  // SSP surface-value check vs the cave model ('Q' format): the first matrix row (iz=0, the
  // surface) of every column must carry the inside profile (1515.0 [m/s]) below the nearest-key
  // selection boundary and the outside profile (1525.0 [m/s]) above it, both resolved at the
  // column position's TRUE generator (P0) distance. The first/last columns are the box-range
  // duplicates of the first/last normalized-map profiles ("Bellhop does NOT extrapolate SSP"),
  // so they are classified at their effective (adjacent kept) ranges. Both profiles must be
  // present (a single profile is the TX-centered resolution signature — D3).
  const double d_scenario = tx_coordz_vector[0].getGreatCircleDistance( rx_coordz_vector[0] );
  const double ssp_outside_range = WBT_CAVE_RADIUS + WBT_CAVE_SSP_OUTSIDE_FRACTION * ( d_scenario - WBT_CAVE_RADIUS );
  const double ssp_boundary = ( WBT_CAVE_RADIUS + ssp_outside_range ) / 2.0;

  checkNonemptyFile( tbh->getSspFilePath(), prefix, ".ssp" );

  std::vector<std::string> ssp_lines = readFileLines( tbh->getSspFilePath() );

  if ( ssp_lines.size() < 2 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::size_t nr = parseInt( ssp_lines[0], prefix, ".ssp Nr header" );
  std::vector<double> ranges = parseLineDoubles( ssp_lines[1], prefix, ".ssp range line" );

  if ( ranges.size() != nr ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": ssp range line mismatch" ).c_str());
  }

  if ( nr < 4 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": ssp column count < 4 (the normalized map must hold more than one profile)" ).c_str());
  }

  if ( nr != tbh->getNormalizedSspMap().size() + 2 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": ssp column count != normalized map size + 2" ).c_str());
  }

  if ( ssp_lines.size() < 2 + WBT_CFG_NORMALIZED_SSP_DEPTH_STEPS ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": ssp input parse mismatch" ).c_str());
  }

  const std::vector<double> surf = parseLineDoubles( ssp_lines[2], prefix, ".ssp surface line" );

  if ( surf.size() != nr ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": ssp surface line mismatch" ).c_str());
  }

  const double bearing = tx.getInitialBearing( rx );
  const Coord p0( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG );

  // Effective ranges [m]: the box-range columns (0 and Nr-1) duplicate the first/last kept
  // profiles, so they are classified at the adjacent kept key's position (the 1D analog of the
  // 3D x_eff/y_eff mapping; Nr >= 4 guarantees the adjacent columns exist).
  std::vector<double> r_eff( nr );

  for ( std::size_t j = 0; j < nr; ++j ) {
    r_eff[j] = ranges[j] * 1000.0;
  }

  r_eff[0] = ranges[1] * 1000.0;
  r_eff[nr - 1] = ranges[nr - 2] * 1000.0;

  std::size_t inside_count = 0;
  std::size_t outside_count = 0;

  for ( std::size_t j = 0; j < nr; ++j ) {
    // 1D slice of the tangent-plane mapping (the tx column maps to tx itself).
    const CoordZ coord = ( r_eff[j] == 0.0 )
      ? CoordZ( tx )
      : CoordZ( Coord::getCoordFromBearing( tx, bearing + std::atan2( 0.0, r_eff[j] ), std::fabs( r_eff[j] ) ) );

    const double g = p0.getGreatCircleDistance( coord );

    // Columns within the ambiguity band of the selection boundary are not failed.
    if ( std::abs( g - ssp_boundary ) < WBT_SSP_BOUNDARY_BAND ) {
      continue;
    }

    const double expected = ( g < ssp_boundary ) ? WBT_SSP_INSIDE_SURFACE : WBT_SSP_OUTSIDE_SURFACE;
    checkClose( surf[j], expected, prefix, "ssp surface value vs generator-distance model" );

    if ( g < ssp_boundary ) {
      ++inside_count;
    } else {
      ++outside_count;
    }
  }

  if ( inside_count == 0 || outside_count == 0 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, ( prefix + ": ssp file resolved a single profile (expected the cave inside+outside split — TX-centered resolution signature)" ).c_str());
  }
}


void WossBellhopTest::assertAltimetryRadial2D( const std::shared_ptr<TestBellhopWoss>& tbh ) {
  // Centered 2D .ati check vs the cave radial model (the 2D analog of assertAltimetryCircular3D
  // + assertAltimetryProvinceConsistency3D): every line value equals the ceiling map at the
  // nearest stored radial key to the line's generator distance, the top-sediment tuple follows
  // the ceiling-zero quantization (HARD_BOTTOM where the ceiling is non-zero, AIR where it
  // vanishes), lines at or beyond WBT_ATI_FAR_FIELD_ZERO_RADIUS are exactly 0.0, both sediment
  // families appear, and the value spread exceeds WBT_ATI_CORRIDOR_MIN_SPREAD.
  const CoordZ& tx = tx_coordz_vector[0];
  const CoordZ& rx = rx_coordz_vector[0];
  const double bearing = tx.getInitialBearing( rx );
  const Coord p0( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG );

  std::vector<std::string> ati_lines = readFileLines( tbh->getAltimetryFilePath() );

  if ( ati_lines.size() < 3 ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_IO_ERROR);
  }

  const std::string& ati_type_line = ati_lines[0];
  const std::size_t ati_first_ns = ati_type_line.find_first_not_of( " \t" );
  const std::size_t ati_last_ns = ati_type_line.find_last_not_of( " \t\r" );
  const std::string ati_trimmed_type = ( ati_first_ns == std::string::npos ) ? std::string() : ati_type_line.substr( ati_first_ns, ati_last_ns - ati_first_ns + 1 );

  if ( ati_trimmed_type != "'LL'" ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: altimetry file is not the long format");
  }

  const std::size_t count = parseInt( ati_lines[1], "protected-2d", ".ati line count" );

  if ( ati_lines.size() < 2 + count ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: altimetry input parse mismatch");
  }

  if ( count < 2 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: altimetry line count < 2 (expected a multi-run profile)");
  }

  int hard_count = 0;
  int air_count = 0;
  double min_alt = HUGE_VAL;
  double max_alt = -HUGE_VAL;

  for ( std::size_t k = 0; k < count; ++k ) {
    const std::vector<double> tokens = parseLineDoubles( ati_lines[2 + k], "protected-2d", ".ati line" );

    if ( tokens.size() != 7 ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: altimetry line token count mismatch");
    }

    const double r_m = tokens[0] * 1000.0;
    const double alt = tokens[1];

    // 1D slice of the tangent-plane mapping (the tx line maps to tx itself).
    const CoordZ coord = ( r_m == 0.0 )
      ? CoordZ( tx )
      : CoordZ( Coord::getCoordFromBearing( tx, bearing + std::atan2( 0.0, r_m ), std::fabs( r_m ) ) );

    const double g = p0.getGreatCircleDistance( coord );
    const double k_near = nearestCaveKey( g );
    const double exp_alt = caveCeilingValue( k_near );

    // WBT_GRID_VALUE_TOL: the stored map value went through the 6-digit setup string.
    if ( std::abs( alt - exp_alt ) > WBT_GRID_VALUE_TOL ) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                          ( "protected-2d: altimetry line generator-distance value = " + std::to_string( alt ) + ", expected " + std::to_string( exp_alt ) ).c_str() );
    }

    if ( g >= WBT_ATI_FAR_FIELD_ZERO_RADIUS ) {
      checkClose( alt, 0.0, "protected-2d", "far-field altimetry line must be exactly 0.0 (beyond the map edge)" );
    }

    const double* exp_sed = ( exp_alt != 0.0 ) ? WBT_SEDIM_HARD_BOTTOM : WBT_SEDIM_AIR;

    if ( exp_alt != 0.0 ) {
      ++hard_count;
    } else {
      ++air_count;
    }

    for ( int t = 0; t < 5; ++t ) {
      checkClose( tokens[2 + t], exp_sed[t], "protected-2d", "ati top-sediment token " + std::to_string( t ) + " vs the ceiling-zero model" );
    }

    if ( alt < min_alt ) {
      min_alt = alt;
    }

    if ( alt > max_alt ) {
      max_alt = alt;
    }
  }

  if ( hard_count == 0 || air_count == 0 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT, "protected-2d: altimetry lines do not contain both the HARD_BOTTOM and the AIR top sediments");
  }

  const double spread = max_alt - min_alt;

  if ( spread <= WBT_ATI_CORRIDOR_MIN_SPREAD ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        ( "protected-2d: altimetry value spread = " + std::to_string( spread ) + ", expected > " + std::to_string( WBT_ATI_CORRIDOR_MIN_SPREAD ) + " (flat-profile signature)" ).c_str() );
  }
}


void WossBellhopTest::testShdV1RangeIndexing() {
  WOSS_TEST_TIMING_SCOPE()

  // Synthetic SYNTAX_1 payload: 1 frequency, 1 bearing, 1 source depth, 2 receiver depths,
  // 3 receiver ranges on a known meter grid. rx_ranges is float64 METERS (REC10 of the
  // current Bellhop); the getPressureIndex query is [m] and must NOT be rescaled.
  ShdData_v1 shd;
  shd.Nfreq = 1;
  shd.Ntheta = 1;
  shd.Nsd = 1;
  shd.Nrd = 2;
  shd.Nrr = 3;
  shd.Nrx_per_range = shd.Nrd;
  shd.frequency = 1000.0;
  shd.frequencies = std::move( std::make_unique<double[]>( 1 ) );
  shd.frequencies[0] = 1000.0;
  shd.theta = std::move( std::make_unique<double[]>( 1 ) );
  shd.theta[0] = 0.0;
  shd.tx_depths = std::move( std::make_unique<float[]>( 1 ) );
  shd.tx_depths[0] = 80.0;
  shd.rx_depths = std::move( std::make_unique<float[]>( 2 ) );
  shd.rx_depths[0] = 10.0;
  shd.rx_depths[1] = 20.0;
  shd.rx_ranges = std::move( std::make_unique<double[]>( 3 ) );
  shd.rx_ranges[0] = 1000.0;
  shd.rx_ranges[1] = 2000.0;
  shd.rx_ranges[2] = 3000.0;

  // Middle cell: rx_depth_index = 1, rx_range_index = 1 -> 1*3 + 1 = 4.
  int idx_mid = shd.getPressureIndex( 1000.0, 80.0, 20.0, 2000.0, 0.0 );
  if ( idx_mid != 4 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                         ( "synthetic shd-v1 index: middle-range query = " + std::to_string( idx_mid )
                           + ", expected 4" ).c_str() );
  }

  // Last cell: rx_depth_index = 1, rx_range_index = 2 -> 1*3 + 2 = 5.
  int idx_last = shd.getPressureIndex( 1000.0, 80.0, 20.0, 3000.0, 0.0 );
  if ( idx_last != 5 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                         ( "synthetic shd-v1 index: last-range query = " + std::to_string( idx_last )
                           + ", expected 5" ).c_str() );
  }

  // First cell control: rx_depth_index = 0, rx_range_index = 0 -> 0.
  int idx_first = shd.getPressureIndex( 1000.0, 80.0, 10.0, 1000.0, 0.0 );
  if ( idx_first != 0 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                         ( "synthetic shd-v1 index: first-range query = " + std::to_string( idx_first )
                           + ", expected 0" ).c_str() );
  }

  // Regression guard in the correct direction: ArrData::getTimeArrIndex uses the SAME meter
  // grid with the query undivided (the convention ShdData_v1 must follow).
  ArrData arr;
  arr.Nsd = 1;
  arr.Nrd = 2;
  arr.Nrr = 3;
  arr.tx_depths = std::move( std::make_unique<float[]>( 1 ) );
  arr.tx_depths[0] = 80.0;
  arr.rx_depths = std::move( std::make_unique<float[]>( 2 ) );
  arr.rx_depths[0] = 10.0;
  arr.rx_depths[1] = 20.0;
  arr.rx_ranges = std::move( std::make_unique<double[]>( 3 ) );
  arr.rx_ranges[0] = 1000.0;
  arr.rx_ranges[1] = 2000.0;
  arr.rx_ranges[2] = 3000.0;

  int arr_idx = arr.getTimeArrIndex( 80.0, 20.0, 2000.0 );
  if ( arr_idx != 4 ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                         ( "arr-data index guard: middle-range query = " + std::to_string( arr_idx )
                           + ", expected 4" ).c_str() );
  }
}


void WossBellhopTest::runFineGridShdTests() {
  WOSS_TEST_TIMING_SCOPE()

  auto curr_woss_manager = woss_controller->getWossManager();

  if ( curr_woss_manager == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  // Self-contained uniform world for this phase: a generator distinct from the cave keys
  // (P0/P1) with a single uniform SSP (inline 'C' profile -> no quad .ssp monotonicity
  // constraint), a flat 300 m bathymetry and a clay bottom.
  const CoordZ tx_coordz( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG + 0.05, WBT_CAVE_TX_DEPTH );
  const CoordZ rx_coordz( WBT_CAVE_REF_LAT, WBT_CAVE_REF_LONG + 0.07, WBT_CAVE_RX_DEPTH );
  const double D = tx_coordz.getGreatCircleDistance( rx_coordz );

  woss_db_manager->setCustomSSP( WFG_SSP_STRING, tx_coordz, WBT_CAVE_ALL_BEARINGS, 0.0 );
  woss_db_manager->setCustomBathymetry( WFG_BATHY_STRING, tx_coordz, WBT_CAVE_ALL_BEARINGS );
  woss_db_manager->setCustomSediment( SedimentClay(), tx_coordz, WBT_CAVE_ALL_BEARINGS, 0.0,
                                      SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM );
  // Flat 0 m sea surface: the harness base Altimetry prototype would otherwise lift the
  // surface above the surface receivers and zero the field.
  woss_db_manager->setCustomAltimetryVal( WFG_ALTI_STRING, tx_coordz, WBT_CAVE_ALL_BEARINGS );

  // Incoherent TL (mode "I") on a fine 60-range grid spanning D±1 km: the range-smooth field
  // makes the cell-separation evidence robust (coherent fringes could mask it).
  bellhop_creator->setBellhopModel(BellhopModel::BELLHOP_2D);
  bellhop_creator->setBathymetryType("LL");
  bellhop_creator->setBathymetryMethod("D");
  bellhop_creator->setAltimetryType("L");
  bellhop_creator->setBhMode("I");
  bellhop_creator->setRxTotalRanges(WFG_RX_RANGES, tx_coordz, rx_coordz);
  bellhop_creator->setRxMinRangeOffset(-WFG_RANGE_OFFSET, tx_coordz, rx_coordz);
  bellhop_creator->setRxMaxRangeOffset(WFG_RANGE_OFFSET, tx_coordz, rx_coordz);
  bellhop_creator->setRaysNumber(WFG_RAYS, tx_coordz, rx_coordz);
  bellhop_creator->setWrkDirPath(res_path + "press_shd_fine/");

  curr_woss_manager->reset();

  auto curr_woss = curr_woss_manager->getActiveWoss( tx_coordz, rx_coordz, WFG_FREQ_HZ, WFG_FREQ_HZ );

  if ( curr_woss == nullptr ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);
  }

  if ( !curr_woss->run() ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_UNKNOWN);
  }

  // Queries placed OUTSIDE the rx grid (D±2 km, grid spans ~D±1 km): after the fix they clamp
  // to the FIRST and LAST grid cells (distinct, real-energy TLs); with the unit bug both clamp
  // to cell 0 and return identical TLs.
  auto p_lo = curr_woss->getPressure( WFG_FREQ_HZ, WBT_CAVE_TX_DEPTH, WBT_CAVE_RX_DEPTH,
                                      D - 2.0 * WFG_RANGE_OFFSET );
  auto p_hi = curr_woss->getPressure( WFG_FREQ_HZ, WBT_CAVE_TX_DEPTH, WBT_CAVE_RX_DEPTH,
                                      D + 2.0 * WFG_RANGE_OFFSET );

  if ( p_lo == nullptr || !p_lo->isValid() || p_hi == nullptr || !p_hi->isValid() ) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_BAD_FORMAT);
  }

  double tl_lo = p_lo->getTxLossDb();
  double tl_hi = p_hi->getTxLossDb();

  // With the range-unit bug both queries clamp to cell 0 -> tl_hi == tl_lo -> RED.
  // After the fix the cells differ (first vs last) -> incoherent-TL spreading difference
  // 10*log10(r_last/r_first) over the grid span -> several dB.
  if ( tl_hi <= tl_lo + WFG_MIN_TL_DIFF_DB ) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                         ( "fine-grid shd: TL(D+2000 m) = " + std::to_string( tl_hi )
                           + " dB is not > TL(D-2000 m) = " + std::to_string( tl_lo )
                           + " dB + " + std::to_string( WFG_MIN_TL_DIFF_DB )
                           + " (cell-separation evidence missing)" ).c_str() );
  }
}


int main(int argc, char* argv [])
{
  auto woss_bh_test = make_unique<WossBellhopTest>();
  woss_bh_test->run();

  return 0;
}

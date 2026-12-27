/* WOSS - World Ocean Simulation System -
 * 
 * Copyright (C) 2025 2027 Federico Guerra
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

/*
 * This source code has been developed under the
 * "NATO OTAN SPS G5884" project.
 */

 
/**
 * @file   woss-bellhop-script.cpp
 * @author Federico Guerra
 * 
 * @brief 
 *
 * WOSS commandline binary for channel tests and scripting,
 * with minimal and simple bellhop configuration.
 * 
 * some syntax examples
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 1 1 /home/&lt;user&gt;/ocean_databases/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 1 1 /home/&lt;user&gt;/ocean_databases/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "5|0|100|300|200|400|500|600|550|800|760"
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 1 1 /home/&lt;user&gt;/ocean_databases/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0"
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 1 1 /home/&lt;user&gt;/ocean_databases/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "5|0|100|300|200|400|500|600|550|800|760" "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0" "12|0|1508.42|10|1508.02|20|1507.71|30|1507.53|50|1507.03|75|1507.56|100|1508.08|125|1508.49|150|1508.91|200|1509.75|250|1510.58|300|1511.42"
 * 
 * 3D syntax examples
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 3D 1 1 /home/&lt;user&gt;/ocean_databases/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 3D 1 1 "" /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "5|0|100|300|200|400|500|600|550|800|760" "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0" "12|0|1508.42|10|1508.02|20|1507.71|30|1507.53|50|1507.03|75|1507.56|100|1508.08|125|1508.49|150|1508.91|200|1509.75|250|1510.58|300|1511.42" "4|0|10|500|20|1000|30|1500|40"
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 3D 1 1 /home/&lt;user&gt;/ocean_databases/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "#" "#" "4|0|10|500|20|1000|30|1500|40" -1 15 -1 -1 -2 2 3 -2 2 3
 * 
 * Long-altimetry example (RL): engages only when BOTH custom altimetry and custom top
 * sediment are provided; 3D bellhop does not yet support top sediment: the long-format
 * data is written but not yet used by bellhop.
 * 
 * /&lt;wossdir&gt;/tests/.libs/woss-bellhop-script-bin 3D 1 1 /home/&lt;user&gt;/ocean_databases/dbs/ /bathymetry/GEBCO_2026_sub_ice.nc /ssp/WOA2023/WOA2023_SSP_June.nc ./bh_script_out/ 42.59 10.125 60 42.59 10.131 2 1500 "#" "#" "#" "4|0|10|500|20|1000|30|1500|40" -1 15 -1 -1 -2 2 3 -2 2 3 "TestSediment|1560.0|200.0|1.5|0.9|0.8|300.0"
 */

#include <iostream>
#include <string>
#include "woss-test.h"

/** 3D cmdline mode token: argv[1] == WBS_MODE_3D_TOKEN selects the 3D syntax */
static constexpr inline const char* WBS_MODE_3D_TOKEN = "3D";

/** default 3D environmental data-grid y extent [m] (-1.0 = automatic) */
static constexpr inline double WBS_DEFAULT_Y_RANGE_3D = -1.0;

/** default 3D environmental data-grid y number of steps */
static constexpr inline int WBS_DEFAULT_Y_STEPS_3D = 15;

/** default 3D box x extent [m] (-1.0 = automatic) */
static constexpr inline double WBS_DEFAULT_BOX_X_3D = -1.0;

/** default 3D box y extent [m] (-1.0 = automatic) */
static constexpr inline double WBS_DEFAULT_BOX_Y_3D = -1.0;

/** default 3D receiver take-off angle fan minimum [deg] */
static constexpr inline double WBS_DEFAULT_MIN_THETA_RX_3D = -2.0;

/** default 3D receiver take-off angle fan maximum [deg] */
static constexpr inline double WBS_DEFAULT_MAX_THETA_RX_3D = 2.0;

/** default 3D receiver take-off angle fan number of steps */
static constexpr inline int WBS_DEFAULT_THETA_STEPS_RX_3D = 3;

/** default 3D transmitter bearing fan minimum [deg] */
static constexpr inline double WBS_DEFAULT_MIN_BETA_TX_3D = -2.0;

/** default 3D transmitter bearing fan maximum [deg] */
static constexpr inline double WBS_DEFAULT_MAX_BETA_TX_3D = 2.0;

/** default 3D transmitter bearing fan number of steps */
static constexpr inline int WBS_DEFAULT_BETA_STEPS_TX_3D = 3;

/** 3D-mode Bellhop bathymetry method flag (interpolated grid) */
static constexpr inline const char* WBS_BATHY_METHOD_3D = "R";

/** 3D-mode Bellhop altimetry type (default): regular grid, short window. The long format
 *  (WBS_ALTIM_TYPE_3D_LONG, "RL") engages only when both custom_altim and custom_top_sedim
 *  are provided; 3D bellhop does not support top sediment yet. */
static constexpr inline const char* WBS_ALTIM_TYPE_3D = "RS";

/** 3D-mode Bellhop altimetry type: regular grid, long window (geoacoustic syntax).
 *  Engaged only when both custom_altim and custom_top_sedim are provided: 3D bellhop does
 *  not yet support top sediment — the long-format data is written but not yet used by
 *  bellhop. */
static constexpr inline const char* WBS_ALTIM_TYPE_3D_LONG = "RL";

/** default sub path of the bathymetry NetCDF db file */
static constexpr inline const char* WBS_DEFAULT_BATHY_DB_FILE_PATH = "/bathymetry/GEBCO_2026_sub_ice.nc";

/** default sub path of the SSP NetCDF db file */
static constexpr inline const char* WBS_DEFAULT_SSP_DB_FILE_PATH = "/ssp/WOA2023/WOA2023_SSP_June.nc";

/** default path where the channel results are written */
static constexpr inline const char* WBS_DEFAULT_RES_PATH = "./bh_script_out/";

/** file name of the result database */
static constexpr inline const char* WBS_RES_DB_FILE_NAME = "bh_test.bin";

/** DECK41 V2 sediment db sub-paths (appended to the db path) */
static constexpr inline const char* WBS_SEDIM_COORD_DB_SUBPATH = "/seafloor_sediment/DECK41_V2_coordinates.nc";

/** DECK41 V2 sediment db sub-path (appended to the db path) */
static constexpr inline const char* WBS_SEDIM_MARSDEN_DB_SUBPATH = "/seafloor_sediment/DECK41_V2_marsden_square.nc";

/** DECK41 V2 sediment db sub-path (appended to the db path) */
static constexpr inline const char* WBS_SEDIM_MARSDEN_ONE_DB_SUBPATH = "/seafloor_sediment/DECK41_V2_marsden_one_degree.nc";

/** debug level thresholds: debug_level > WBS_DEBUG_LEVEL_MAIN enables the main WOSS debug
 *  logs, debug_level > WBS_DEBUG_LEVEL_ALL enables all WOSS debug logs (see debug_level Doxygen) */
static constexpr inline int WBS_DEBUG_LEVEL_MAIN = 10;

/** debug level threshold: all WOSS debug logs (see WBS_DEBUG_LEVEL_MAIN) */
static constexpr inline int WBS_DEBUG_LEVEL_ALL = 100;

/** fixed simulation day (both SimTime bounds) */
static constexpr inline int WBS_SIM_TIME_DAY = 1;

/** fixed simulation month (both SimTime bounds) */
static constexpr inline int WBS_SIM_TIME_MONTH = 8;

/** fixed simulation year (both SimTime bounds) */
static constexpr inline int WBS_SIM_TIME_YEAR = 2018;

/** fixed evolution time quantum [-1.0 = time evolution inactive] */
static constexpr inline double WBS_EVOLUTION_TIME_QUANTUM = -1.0;

/** fixed number of simulation runs */
static constexpr inline int WBS_TOTAL_RUNS = 1;

/** fixed frequency step [Hz] (0.0 = single frequency) */
static constexpr inline double WBS_FREQUENCY_STEP = 0.0;

/** fixed total range steps */
static constexpr inline double WBS_TOTAL_RANGE_STEPS = 50.0;

/** fixed tx/rx depth and range offsets [m] (single tx, single rx depth/range) */
static constexpr inline double WBS_TX_RX_OFFSET = 0.0;

/** fixed number of transmitters */
static constexpr inline int WBS_TOTAL_TRANSMITTERS = 1;

/** fixed number of receiver depths */
static constexpr inline int WBS_TOTAL_RX_DEPTHS = 1;

/** fixed number of receiver ranges */
static constexpr inline int WBS_TOTAL_RX_RANGES = 1;

/** fixed total number of rays */
static constexpr inline double WBS_TOTAL_RAYS = 2000.0;

/** fixed launch angle fan minimum [deg] */
static constexpr inline double WBS_MIN_ANGLE = -75.0;

/** fixed launch angle fan maximum [deg] */
static constexpr inline double WBS_MAX_ANGLE = 75.0;

/** fixed SSP depth precision [m] */
static constexpr inline double WBS_SSP_DEPTH_PRECISION = 1.0E-8;

/** fixed normalized SSP depth steps (equally-spaced grid points; realistic value — see BellhopWoss::MAX_TRANSFORM_SSP_DEPTH_STEPS) */
static constexpr inline double WBS_NORMALIZED_SSP_DEPTH_STEPS = ( 61.0 );

/** fixed box range [m] */
static constexpr inline double WBS_BOX_RANGE = -3000.0;

/** fixed box depth [m] */
static constexpr inline double WBS_BOX_DEPTH = -3000.0;

/** fixed manager concurrent threads (0 = automatic) */
static constexpr inline unsigned int WBS_MANAGER_THREADS = 0;

/** fixed manager space sampling (0.0 = none) */
static constexpr inline double WBS_MANAGER_SPACE_SAMPLING = 0.0;

/** fixed Bellhop mode (result db style) */
static constexpr inline const char* WBS_BELLHOP_MODE = "a";

/** fixed Bellhop beam options */
static constexpr inline const char* WBS_BEAM_OPTIONS = "B";

/** fixed Bellhop bathymetry type */
static constexpr inline const char* WBS_BATHY_TYPE = "LL";

/** 2D-mode Bellhop bathymetry method */
static constexpr inline const char* WBS_BATHY_METHOD_2D = "D";

/** 2D-mode Bellhop altimetry type */
static constexpr inline const char* WBS_ALTIM_TYPE_2D = "LL";

/** doRun sub-run Bellhop modes: ASCII TimeArr, binary TimeArr, SHD pressure */
static constexpr inline const char* WBS_BH_MODE_ARR_ASC = "A";

/** doRun sub-run Bellhop mode: binary TimeArr (see WBS_BH_MODE_ARR_ASC) */
static constexpr inline const char* WBS_BH_MODE_ARR_BIN = "a";

/** doRun sub-run Bellhop mode: SHD pressure (see WBS_BH_MODE_ARR_ASC) */
static constexpr inline const char* WBS_BH_MODE_PRESS_SHD = "C";

/** result work-dir prefix added in 3D mode */
static constexpr inline const char* WBS_DIR_PREFIX_3D = "3D_";

/** result work-dir suffix: ASCII TimeArr run */
static constexpr inline const char* WBS_DIR_ARR_ASC = "arr_asc/";

/** result work-dir suffix: binary TimeArr run */
static constexpr inline const char* WBS_DIR_ARR_BIN = "arr_bin/";

/** result work-dir suffix: SHD pressure run */
static constexpr inline const char* WBS_DIR_PRESS_SHD = "press_shd/";

/** max |TL(bin) - TL(asc)| sub-run consistency tolerance [dB] */
static constexpr inline double WBS_TL_TOLERANCE_DB = 1.0;

/** cmdline token that skips an optional parameter, keeping its default value */
static constexpr inline const char* WBS_SKIP_TOKEN = "#";

/** accepted argc window minimum (inclusive): 2D syntax */
static constexpr inline int WBS_ARGC_2D_MIN = 14;

/** accepted argc window maximum (inclusive): 2D syntax */
static constexpr inline int WBS_ARGC_2D_MAX = 17;

/** accepted argc window minimum (inclusive): 3D syntax */
static constexpr inline int WBS_ARGC_3D_MIN = 15;

/** accepted argc window maximum (inclusive): 3D syntax (tail extended with the
 *  custom_top_sedim slot at argv[29]) */
static constexpr inline int WBS_ARGC_3D_MAX = 30;

/** default channel frequency [Hz] (0.0 = invalid sentinel: not set) */
static constexpr inline double WBS_DEFAULT_FREQUENCY = 0.0;

using namespace std;
using namespace woss;

class WossBellhopScript : public WossTest {

  public:
  
  WossBellhopScript();
  
  virtual ~WossBellhopScript() = default;

  /** debug level
   * 0 = no debug prints
   * > 0 enable test script debug log
   * > 10 enable main woss debug logs
   * > 100 enable all woss debug logs
   */
  int debug_level;

  /** WOSS random simulator seed */
  int stream;

  /** Transmitter coordinates */
  CoordZ tx_coordz;

  /** Receiver coordinates */
  CoordZ rx_coordz;

  /** channel simulation frequency */
  double frequency;

  /** path to the WOSS db directories */
  string db_path;

  /** subpath to the bathymetry NetCDF db */
  string bathy_db_file_path;

  /** subpath to the SSP NetCDF db */
  string ssp_db_file_path;

  /** path where the channel results will be written to */
  string res_path;
  
  /** 
   * string representing a custom SSP.
   * Syntax:
   * "tot_depths|depth1[m]|speed1[m/s]|...|depthN[m]|speedN[m/s]"
   */
  string custom_ssp;
  
  /** 
   * string representing a custom bathymetry line.
   * Syntax:
   * "tot_ranges|range1[m]|depth1[m]|....|rangeN[m]|depthN[m]"
   */
  string custom_bathy;
  
  /** 
   * string representing a custom sediment.
   * Syntax:
   * "SedimName|vel_comp[m/s]|vel_shear[m/s]|dens[g/cm3]|atten_comp[db/wavelength]|atten_shear[db/wavelength]|bottom depth[m]"
   */
  string custom_sedim;

  /**
   * string representing a custom altimetry (3D mode).
   * Syntax (same pair layout as the custom bathymetry line):
   * "tot_ranges|range1[m]|value1[m]|...|rangeN[m]|valueN[m]"
   * Injected via WossDbManager::setCustomAltimetryVal(string).
   */
  string custom_altim;

  /** true when the 3D cmdline syntax was selected (argv[1] == "3D") */
  bool mode_3d;

  /** 3D environmental data-grid y extent [m], -1.0 = automatic */
  double y_range_3d;

  /** 3D environmental data-grid y number of steps */
  int y_steps_3d;

  /** 3D box x extent [m], -1.0 = automatic (1.1 * tx-rx great circle distance) */
  double box_x_3d;

  /** 3D box y extent [m], -1.0 = automatic (y_range_3d/2) */
  double box_y_3d;

  /** 3D receiver take-off angle fan minimum [deg] */
  double min_theta_rx_3d;

  /** 3D receiver take-off angle fan maximum [deg] */
  double max_theta_rx_3d;

  /** 3D receiver take-off angle fan number of steps */
  int theta_steps_rx_3d;

  /** 3D transmitter bearing fan minimum [deg] */
  double min_beta_tx_3d;

  /** 3D transmitter bearing fan maximum [deg] */
  double max_beta_tx_3d;

  /** 3D transmitter bearing fan number of steps */
  int beta_steps_tx_3d;

  /**
   * string representing a custom top sediment (3D mode).
   * Syntax (same as the custom sediment string):
   * "SedimName|vel_comp[m/s]|vel_shear[m/s]|dens[g/cm3]|atten_comp[db/wavelength]|atten_shear[db/wavelength]|bottom depth[m]"
   * Injected via WossDbManager::setCustomSediment(string, ..., SEDIMENT_REQ_TYPE_TOP).
   * When non-empty together with custom_altim, the 3D altimetry type switches "RS" -> "RL"
   * (long format); 3D bellhop does not yet support top sediment: the long-format data is
   * written but not yet used by bellhop.
   */
  string custom_top_sedim;


  private:


  virtual void doConfig() override;

  virtual void doInit() override;

  virtual void doRun() override;

};

WossBellhopScript::WossBellhopScript()
: WossTest(),
  stream(),
  tx_coordz(),
  rx_coordz(),
  frequency(WBS_DEFAULT_FREQUENCY),
  db_path(),
  bathy_db_file_path(WBS_DEFAULT_BATHY_DB_FILE_PATH),
  ssp_db_file_path(WBS_DEFAULT_SSP_DB_FILE_PATH),
  res_path(WBS_DEFAULT_RES_PATH),
  custom_ssp(),
  custom_bathy(),
  custom_sedim(),
  custom_altim(),
  mode_3d(false),
  y_range_3d(WBS_DEFAULT_Y_RANGE_3D),
  y_steps_3d(WBS_DEFAULT_Y_STEPS_3D),
  box_x_3d(WBS_DEFAULT_BOX_X_3D),
  box_y_3d(WBS_DEFAULT_BOX_Y_3D),
  min_theta_rx_3d(WBS_DEFAULT_MIN_THETA_RX_3D),
  max_theta_rx_3d(WBS_DEFAULT_MAX_THETA_RX_3D),
  theta_steps_rx_3d(WBS_DEFAULT_THETA_STEPS_RX_3D),
  min_beta_tx_3d(WBS_DEFAULT_MIN_BETA_TX_3D),
  max_beta_tx_3d(WBS_DEFAULT_MAX_BETA_TX_3D),
  beta_steps_tx_3d(WBS_DEFAULT_BETA_STEPS_TX_3D),
  custom_top_sedim()
{

}

void WossBellhopScript::doConfig() {
  setWossRandomGenStream(stream);

  setResDbCreatorDebug(debug_level > WBS_DEBUG_LEVEL_ALL ? true : false);
  setResDbDebug(debug_level > WBS_DEBUG_LEVEL_ALL ? true : false);
  setResDbUseBinary(false);
  setResDbUseTimeArr(false);
  setResDbUsePressure(false);
  setResDbFilePath(res_path);
  setResDbFileName(WBS_RES_DB_FILE_NAME);

  setWossDbManagerDebug(debug_level > WBS_DEBUG_LEVEL_MAIN ? true : false);

#if defined (WOSS_NETCDF_SUPPORT)
  if (db_path != "") {
#if defined (WOSS_NETCDF4_SUPPORT)
    setSedimDeck41DbType(DECK41DbType::DECK41_DB_V2_TYPE);
#endif // defined (WOSS_NETCDF4_SUPPORT)
    setSedimDbCoordFilePath(db_path + WBS_SEDIM_COORD_DB_SUBPATH);
    setSedimDbMarsdenFilePath(db_path + WBS_SEDIM_MARSDEN_DB_SUBPATH);
    setSedimDbMarsdenOneFilePath(db_path + WBS_SEDIM_MARSDEN_ONE_DB_SUBPATH);

    setSspDbFilePath(db_path + ssp_db_file_path);

#if defined (WOSS_NETCDF4_SUPPORT)
    /// valid for 2001 2013, 2018 and 2023 WOA SSP NetCDF db files
    setSspWoaDbType(WOADbType::WOA_DB_TYPE_2013);
#endif // defined (WOSS_NETCDF4_SUPPORT)

    setBathyDbFilePath(db_path + bathy_db_file_path);

    /// valid for latest GEBCO db files (>= 2021)
    setBathyDbGebcoFormat(GEBCO_BATHY_TYPE::GEBCO_2D_15_SECONDS_BATHY_TYPE);
  }
  else if ((custom_ssp == "") || (custom_sedim == "") || (custom_bathy == "")
           || ((mode_3d == true) && (custom_altim == ""))) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM); 
  }
#else
  if ((custom_ssp == "") || (custom_sedim == "") || (custom_bathy == "")
       || ((mode_3d == true) && (custom_altim == ""))) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM); 
  }
#endif // defined (WOSS_NETCDF_SUPPORT)

  //setWossBellhopPath();
  setWossBellhopBinName(BellhopWoss::WOSS_BELLHOP_BIN_NAME);
  //setWossBellhopBinName(BellhopWoss::WOSS_BELLHOPCXX_BIN_NAME);
  //setWossBellhopBinName(BellhopWoss::WOSS_BELLHOPCUDA_BIN_PATH);
  setWossCreatorDebug(debug_level > WBS_DEBUG_LEVEL_ALL ? true : false);
  setWossWorkDirPath(res_path);
  setWossClearWorkDir(false);
  setWossDebug(debug_level > WBS_DEBUG_LEVEL_MAIN ? true : false);
  setWossSimTime(SimTime(Time(WBS_SIM_TIME_DAY, WBS_SIM_TIME_MONTH, WBS_SIM_TIME_YEAR), Time(WBS_SIM_TIME_DAY, WBS_SIM_TIME_MONTH, WBS_SIM_TIME_YEAR)));
  setWossEvolutionTimeQuantum(WBS_EVOLUTION_TIME_QUANTUM);
  setWossTotalRuns(WBS_TOTAL_RUNS);
  setWossFrequencyStep(WBS_FREQUENCY_STEP);
  setWossTotalRangeSteps(WBS_TOTAL_RANGE_STEPS);
  setWossTxMinDepthOffset(WBS_TX_RX_OFFSET);
  setWossTxMaxDepthOffset(WBS_TX_RX_OFFSET);
  setWossTotalTransmitters(WBS_TOTAL_TRANSMITTERS);
  setWossTotalRxDepths(WBS_TOTAL_RX_DEPTHS);
  setWossRxMinDepthOffset(WBS_TX_RX_OFFSET);
  setWossRxMaxDepthOffset(WBS_TX_RX_OFFSET);
  setWossTotalRxRanges(WBS_TOTAL_RX_RANGES);
  setWossRxMinRangeOffset(WBS_TX_RX_OFFSET);
  setWossRxMaxRangeOffset(WBS_TX_RX_OFFSET);
  setWossTotalRays(WBS_TOTAL_RAYS);
  setWossMinAngle(WBS_MIN_ANGLE);
  setWossMaxAngle(WBS_MAX_ANGLE);
  setWossUseThorpeAtt(true);
  setWossSspDepthPrecision(WBS_SSP_DEPTH_PRECISION);
  setWossNormalizedSspDepthSteps(WBS_NORMALIZED_SSP_DEPTH_STEPS);
  setWossBellhopMode(WBS_BELLHOP_MODE);
  setWossBellhopBeamOptions(WBS_BEAM_OPTIONS);
  setWossBellhopBathyType(WBS_BATHY_TYPE);
  if (mode_3d) {
    setWossBellhopModel(BellhopModel::BELLHOP_3D);
    setWossBellhopBathyMethod(WBS_BATHY_METHOD_3D);
    // long altimetry ("RL") requires a top sediment at every extended-grid point;
    // engage it only when both custom altimetry and custom top sediment are given
    if ((custom_altim != "") && (custom_top_sedim != "")) {
      setWossBellhopAltimType(WBS_ALTIM_TYPE_3D_LONG);
    }
    else {
      setWossBellhopAltimType(WBS_ALTIM_TYPE_3D);
    }
  }
  else {
    setWossBellhopBathyMethod(WBS_BATHY_METHOD_2D);
    setWossBellhopAltimType(WBS_ALTIM_TYPE_2D);
  }
  setWossBellhopArraySyntax(BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2);
  setWossBellhopShdSyntax(BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1);
  setWossYRange3D(y_range_3d);  // 3D environmental data-grid y extent [m], -1 automatic
  setWossYSteps3D(y_steps_3d);       // 3D environmental data-grid y number of steps
  setWossBoxX3D(box_x_3d);      // -1 => automatic: 1.1 * (tx-rx great circle distance)
  setWossBoxY3D(box_y_3d);    // automatic: y_range/2
  setWossBoxRange(WBS_BOX_RANGE);
  setWossBoxDepth(WBS_BOX_DEPTH);
  setWossMinThetaRx3D(min_theta_rx_3d);
  setWossMaxThetaRx3D(max_theta_rx_3d);
  setWossThetaStepsRx3D(theta_steps_rx_3d);
  setWossMinBetaTx3D(min_beta_tx_3d);
  setWossMaxBetaTx3D(max_beta_tx_3d);
  setWossBetaStepsTx3D(beta_steps_tx_3d);

  setWossManagerDebug(debug_level > WBS_DEBUG_LEVEL_MAIN ? true : false);
  setWossManagerTimeEvoActive(false);
  setWossManagerThreads(WBS_MANAGER_THREADS);
  setWossManagerSpaceSampling(WBS_MANAGER_SPACE_SAMPLING);
  setWossManagerUseMultiThread(true);
}

void WossBellhopScript::doInit() {
  if (custom_bathy != "") {
    woss_db_manager->setCustomBathymetry(custom_bathy);
  }
  if (custom_sedim != "") {
    woss_db_manager->setCustomSediment(custom_sedim);
  }
  if (custom_ssp != "") {
    woss_db_manager->setCustomSSP(custom_ssp);
  }
  if (custom_altim != "") {
    woss_db_manager->setCustomAltimetryVal(custom_altim);
  }
  if (custom_top_sedim != "") {
    woss_db_manager->setCustomSediment(custom_top_sedim, WossDbManager::CCSediment::DB_CDATA_ALL_OUTER_KEYS, WossDbManager::CCSediment::DB_CDATA_ALL_MEDIUM_KEYS, WossDbManager::CCSediment::DB_CDATA_ALL_INNER_KEYS, SedimentReqType::SEDIMENT_REQ_TYPE_TOP);
  }

  if ((db_path == "") && (custom_bathy == "") 
       && (custom_sedim == "") && (custom_ssp == "")) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM);
  }

  if (   (tx_coordz.isValid() == false) || (rx_coordz.isValid() == false) 
      || (frequency == WBS_DEFAULT_FREQUENCY))
  {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM);
  }
}


void WossBellhopScript::doRun() {
  auto curr_woss_manager = woss_controller->getWossManager();

  const string dir_prefix = (mode_3d == true) ? WBS_DIR_PREFIX_3D : "";

  if (debug) {
    cout << endl << endl;
    cout << "tx coordz = " << tx_coordz << endl;
    cout << "rx coordz = " << rx_coordz << endl;
    cout << "freq = " << frequency << endl;
    cout << "mode_3d = " << mode_3d << endl;
  }
  // we need to erase the current woss in order to run it again with different setting
  curr_woss_manager->reset();
  bellhop_creator->setBhMode(WBS_BH_MODE_ARR_ASC);
  bellhop_creator->setWrkDirPath(res_path + dir_prefix + WBS_DIR_ARR_ASC);

  auto curr_time_arr_asc = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, frequency, frequency);
  
  if (curr_time_arr_asc == NULL) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  auto press_temp_asc = SDefHandler::instance().createPressure( *curr_time_arr_asc );

  if (press_temp_asc == NULL) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  // we need to erase the current woss in order to run it again with Pressure setting
  curr_woss_manager->reset();
  bellhop_creator->setBhMode(WBS_BH_MODE_ARR_BIN);
  bellhop_creator->setWrkDirPath(res_path + dir_prefix + WBS_DIR_ARR_BIN);

  auto curr_time_arr_bin = curr_woss_manager->getWossTimeArr(tx_coordz, rx_coordz, frequency, frequency);
  
  if (curr_time_arr_bin == NULL) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  auto press_temp_bin = SDefHandler::instance().createPressure( *curr_time_arr_bin );

  if (press_temp_bin == NULL) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if ( abs(press_temp_bin->getTxLossDb() - press_temp_asc->getTxLossDb()) > WBS_TL_TOLERANCE_DB) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM);
  }

  // we need to erase the current woss in order to run it again with Pressure setting
  curr_woss_manager->reset();
  bellhop_creator->setBhMode(WBS_BH_MODE_PRESS_SHD);
  bellhop_creator->setWrkDirPath(res_path + dir_prefix + WBS_DIR_PRESS_SHD);

  auto curr_pressure = curr_woss_manager->getWossPressure(tx_coordz, rx_coordz, frequency, frequency);

  if (curr_pressure == NULL) {
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  if (debug) {
    cout << endl;
    cout << "curr_time_arr_asc = " << (*curr_time_arr_asc) << endl;
    cout << "curr_time_arr_bin = " << (*curr_time_arr_bin) << endl;
    cout << "time_arr_asc TL = " << (*press_temp_asc) << endl;
    cout << "time_arr_bin TL = " << (*press_temp_bin) << endl;
    cout << "curr_pressure = " << (*curr_pressure) << endl;
  }
}


int main(int argc, char* argv []) {
  WossBellhopScript* woss_bh_test = new WossBellhopScript();

  if (woss_bh_test == NULL) {
     WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_MEMORY);
  }

  const bool mode_3d = (argc > 1) && (string(argv[1]) == WBS_MODE_3D_TOKEN);
  woss_bh_test->mode_3d = mode_3d;

  if (mode_3d) {
    if ((argc >= WBS_ARGC_3D_MIN) && (argc <= WBS_ARGC_3D_MAX)) {
      woss_bh_test->debug_level = atoi(argv[2]);

      bool debug = (bool)(woss_bh_test->debug_level);

      woss_bh_test->setWossTestDebug(debug);

      woss_bh_test->stream = atoi(argv[3]);

      woss_bh_test->db_path = argv[4];

      woss_bh_test->bathy_db_file_path = argv[5];

      woss_bh_test->ssp_db_file_path = argv[6];

      woss_bh_test->res_path = argv[7];

      double tx_lat = std::atof(argv[8]);
      double tx_lon = std::atof(argv[9]);
      double tx_dep = std::atof(argv[10]);

      woss_bh_test->tx_coordz = CoordZ(tx_lat, tx_lon, tx_dep);

      double rx_lat = std::atof(argv[11]);
      double rx_lon = std::atof(argv[12]);
      double rx_dep = std::atof(argv[13]);

      woss_bh_test->rx_coordz = CoordZ(rx_lat, rx_lon, rx_dep);

      woss_bh_test->frequency = std::atof(argv[14]);

      if (woss_bh_test->getWossTestDebug() == true) {
        cout << "debug_level = " << woss_bh_test->debug_level <<"; stream = " << woss_bh_test->stream << endl
             << "tx_coordz = " << woss_bh_test->tx_coordz << "; rx_coordz = " 
             << woss_bh_test->rx_coordz << "; freq = " << woss_bh_test->frequency << endl
             << "db_path = " << woss_bh_test->db_path << endl
             << "bathy_db_file_path = " << woss_bh_test->db_path + woss_bh_test->bathy_db_file_path << endl
             << "ssp_db_file_path = " << woss_bh_test->db_path + woss_bh_test->ssp_db_file_path << endl
             << "res_path = " << woss_bh_test->res_path << endl;
        cout << "mode_3d = 3D; y_range_3d = " << woss_bh_test->y_range_3d << "; y_steps_3d = " << woss_bh_test->y_steps_3d
             << "; box_x_3d = " << woss_bh_test->box_x_3d << "; box_y_3d = " << woss_bh_test->box_y_3d << endl
             << "theta_rx = [" << woss_bh_test->min_theta_rx_3d << ", " << woss_bh_test->max_theta_rx_3d << "] steps " << woss_bh_test->theta_steps_rx_3d
             << "; beta_tx = [" << woss_bh_test->min_beta_tx_3d << ", " << woss_bh_test->max_beta_tx_3d << "] steps " << woss_bh_test->beta_steps_tx_3d << endl;
      }

      if (argc > 15) {
        // check input validity, skip with "#" input
        if ((argc > 15) && (std::string(argv[15]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->custom_bathy = argv[15];
        }
        // check input validity, skip with "#" input
        if ((argc > 16) && (std::string(argv[16]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->custom_sedim = argv[16];
        }
        // check input validity, skip with "#" input
        if ((argc > 17) && (std::string(argv[17]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->custom_ssp = argv[17];
        }
        // check input validity, skip with "#" input
        if ((argc > 18) && (std::string(argv[18]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->custom_altim = argv[18];
        }
        // check input validity, skip with "#" input
        if ((argc > 19) && (std::string(argv[19]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->y_range_3d = std::atof(argv[19]);
        }
        // check input validity, skip with "#" input
        if ((argc > 20) && (std::string(argv[20]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->y_steps_3d = atoi(argv[20]);
        }
        // check input validity, skip with "#" input
        if ((argc > 21) && (std::string(argv[21]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->box_x_3d = std::atof(argv[21]);
        }
        // check input validity, skip with "#" input
        if ((argc > 22) && (std::string(argv[22]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->box_y_3d = std::atof(argv[22]);
        }
        // check input validity, skip with "#" input
        if ((argc > 23) && (std::string(argv[23]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->min_theta_rx_3d = std::atof(argv[23]);
        }
        // check input validity, skip with "#" input
        if ((argc > 24) && (std::string(argv[24]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->max_theta_rx_3d = std::atof(argv[24]);
        }
        // check input validity, skip with "#" input
        if ((argc > 25) && (std::string(argv[25]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->theta_steps_rx_3d = atoi(argv[25]);
        }
        // check input validity, skip with "#" input
        if ((argc > 26) && (std::string(argv[26]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->min_beta_tx_3d = std::atof(argv[26]);
        }
        // check input validity, skip with "#" input
        if ((argc > 27) && (std::string(argv[27]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->max_beta_tx_3d = std::atof(argv[27]);
        }
        // check input validity, skip with "#" input
        if ((argc > 28) && (std::string(argv[28]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->beta_steps_tx_3d = atoi(argv[28]);
        }
        // check input validity, skip with "#" input
        if ((argc > 29) && (std::string(argv[29]) != WBS_SKIP_TOKEN)) {
          woss_bh_test->custom_top_sedim = argv[29];
        }

        // if every custom environment data is set, then do not set db path
        if (    (woss_bh_test->custom_bathy != "") 
             && (woss_bh_test->custom_sedim != "") 
             && (woss_bh_test->custom_ssp != "") 
             && (woss_bh_test->custom_altim != "") ) {
          woss_bh_test->db_path = "";
        }

        if (woss_bh_test->getWossTestDebug() == true) {
          cout << "custom_bathy = " << woss_bh_test->custom_bathy << endl
               << "custom_sedim = " << woss_bh_test->custom_sedim << endl
               << "custom_ssp = " << woss_bh_test->custom_ssp << endl
               << "custom_altim = " << woss_bh_test->custom_altim << endl
               << "custom_top_sedim = " << woss_bh_test->custom_top_sedim << endl;
        }
      }

    }
    else {
      cerr << "3D syntax: " << argv[0]
           << " 3D <debug_level> <seed> <db_path> <bathy_db_file_path> <ssp_db_file_path> <res_path>"
           << " <tx_lat> <tx_lon> <tx_depth> <rx_lat> <rx_lon> <rx_depth> <frequency>"
           << " [<custom_bathy>, \"#\" to skip] [<custom_sedim>, \"#\" to skip]"
           << " [<custom_ssp>, \"#\" to skip] [<custom_altim>, \"#\" to skip]"
           << " [<y_range_3d>] [<y_steps_3d>] [<box_x_3d>] [<box_y_3d>]"
           << " [<min_theta_rx>] [<max_theta_rx>] [<theta_steps_rx>]"
           << " [<min_beta_tx>] [<max_beta_tx>] [<beta_steps_tx>] [<custom_top_sedim>]" << endl
           << "<custom_altim> syntax: \"tot_ranges|range1[m]|value1[m]|...|rangeN[m]|valueN[m]\""
           << " (3D mode; required when db_path is empty)" << endl
           << "<custom_top_sedim>: same syntax as <custom_sedim>; with <custom_altim> it engages" << endl
           << " the long altimetry type (RL), but 3D bellhop does not support top sediment yet" << endl;

      // argc == 1 cannot occur in 3D mode (the token check requires argc > 1); kept for uniformity
      if (argc == 1)
      {
        return 0;
      }

      WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM);
    }
  }
  else if ((argc >= WBS_ARGC_2D_MIN) && (argc <= WBS_ARGC_2D_MAX)) {
    woss_bh_test->debug_level = atoi(argv[1]);
  
    bool debug = (bool)(woss_bh_test->debug_level);

    woss_bh_test->setWossTestDebug(debug);
    
    woss_bh_test->stream = atoi(argv[2]);
    
    woss_bh_test->db_path = argv[3];

    woss_bh_test->bathy_db_file_path = argv[4];

    woss_bh_test->ssp_db_file_path = argv[5];

    woss_bh_test->res_path = argv[6];

    double tx_lat = std::atof(argv[7]);
    double tx_lon = std::atof(argv[8]);
    double tx_dep = std::atof(argv[9]);

    woss_bh_test->tx_coordz = CoordZ(tx_lat, tx_lon, tx_dep);

    double rx_lat = std::atof(argv[10]);
    double rx_lon = std::atof(argv[11]);
    double rx_dep = std::atof(argv[12]);

    woss_bh_test->rx_coordz = CoordZ(rx_lat, rx_lon, rx_dep);

    woss_bh_test->frequency = std::atof(argv[13]);

    if (woss_bh_test->getWossTestDebug() == true) {
       cout << "debug_level = " << woss_bh_test->debug_level <<"; stream = " << woss_bh_test->stream << endl
            << "tx_coordz = " << woss_bh_test->tx_coordz << "; rx_coordz = " 
            << woss_bh_test->rx_coordz << "; freq = " << woss_bh_test->frequency << endl
            << "db_path = " << woss_bh_test->db_path << endl
            << "bathy_db_file_path = " << woss_bh_test->db_path + woss_bh_test->bathy_db_file_path << endl
            << "ssp_db_file_path = " << woss_bh_test->db_path + woss_bh_test->ssp_db_file_path << endl
            << "res_path = " << woss_bh_test->res_path << endl;
    }

    if (argc > 14) {
      // check input validity, skip with "#" input
      if ((argc > 14) && (std::string(argv[14]) != WBS_SKIP_TOKEN)) {
        woss_bh_test->custom_bathy = argv[14];
      }
      // check input validity, skip with "#" input
      if ((argc > 15) && (std::string(argv[15]) != WBS_SKIP_TOKEN)) {
        woss_bh_test->custom_sedim = argv[15];
      }
      // check input validity, skip with "#" input
      if ((argc > 16) && (std::string(argv[16]) != WBS_SKIP_TOKEN)) {
        woss_bh_test->custom_ssp = argv[16];
      }

      // if every custom environment data is set, then do not set db path
      if (    (woss_bh_test->custom_bathy != "") 
           && (woss_bh_test->custom_sedim != "") 
           && (woss_bh_test->custom_ssp != "") ) {
        woss_bh_test->db_path = "";
      }

      if (woss_bh_test->getWossTestDebug() == true) {
        cout << "custom_bathy = " << woss_bh_test->custom_bathy << endl
             << "custom_sedim = " << woss_bh_test->custom_sedim << endl
             << "custom_ssp = " << woss_bh_test->custom_ssp << endl;
      }
    }
  }
  else {
    cerr << argv[0] << " usage: <debug_level> <seed> <db_path> <bathy_db_file_path> <ssp_db_file_path> <res_path>"
         << " <tx_lat> <tx_lon> <tx_depth> <rx_lat> <rx_lon> <rx_depth> <frequency> [<custom_bathy, \"#\" to skip>]"
         << " [<custom_sedim>, \"#\" to skip] [<custom_ssp>, \"#\" to skip]" << endl;
    
    cerr << "<custom_bathy> syntax: \"tot_ranges|range1[m]|depth1[m]|....|rangeN[m]|depthN[m]\"" << endl
         << "<custom_sedim> syntax: \"SedimName|vel_comp[m/s]|vel_shear[m/s]|dens[g/cm3]|atten_comp[db/wavelength]|atten_shear[db/wavelength]|bottom depth[m]\"" << endl
         << "<custom_ssp>   syntax: \"tot_depths|depth1[m]|speed1[m/s]|...|depthN[m]|speedN[m/s]\"" << endl;

    cerr << "3D syntax: " << argv[0]
         << " 3D <debug_level> <seed> <db_path> <bathy_db_file_path> <ssp_db_file_path> <res_path>"
         << " <tx_lat> <tx_lon> <tx_depth> <rx_lat> <rx_lon> <rx_depth> <frequency>"
         << " [<custom_bathy>, \"#\" to skip] [<custom_sedim>, \"#\" to skip]"
         << " [<custom_ssp>, \"#\" to skip] [<custom_altim>, \"#\" to skip]"
         << " [<y_range_3d>] [<y_steps_3d>] [<box_x_3d>] [<box_y_3d>]"
         << " [<min_theta_rx>] [<max_theta_rx>] [<theta_steps_rx>]"
         << " [<min_beta_tx>] [<max_beta_tx>] [<beta_steps_tx>] [<custom_top_sedim>]" << endl
         << "<custom_altim> syntax: \"tot_ranges|range1[m]|value1[m]|...|rangeN[m]|valueN[m]\""
         << " (3D mode; required when db_path is empty)" << endl
         << "<custom_top_sedim>: same syntax as <custom_sedim>; with <custom_altim> it engages" << endl
         << " the long altimetry type (RL), but 3D bellhop does not support top sediment yet" << endl;

    // argc == 1 means internal test, which should pass
    if (argc == 1)
    {
      return 0;
    }

    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM);
  }

  woss_bh_test->run();
  delete woss_bh_test;

  return 0;
}

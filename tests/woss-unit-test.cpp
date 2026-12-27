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

/**
 * @file   woss-unit-test.cpp
 * @author Federico Guerra
 *
 * @brief Unit tests for WOSS components
 *
 *
 */

#include "definitions-handler.h"
#include "woss-test.h"
#include <memory>
#ifdef WOSS_MULTITHREAD
#include "thread-pool-definitions.h"
#endif
#include "ac-toolbox-arr-asc-reader.h"
#include "ac-toolbox-arr-bin-reader.h"
#include "ac-toolbox-shd-reader.h"
#include "location-definitions.h"
#include "random-generator-definitions.h"
#include "res-pressure-bin-db-creator.h"
#include "res-pressure-bin-db.h"
#include "res-pressure-txt-db-creator.h"
#include "res-pressure-txt-db.h"
#include "res-time-arr-bin-db-creator.h"
#include "res-time-arr-bin-db.h"
#include "res-time-arr-txt-db-creator.h"
#include "res-time-arr-txt-db.h"
#include "transducer-definitions.h"
#include "transducer-handler.h"
#include "woss-db-custom-data-container.h"
#include "woss-db-manager.h"
#include "bathymetry-utm-csv-db.h"
#include "sediment-deck41-coord-db.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>

static constexpr inline const char *TRANSDUCER_TEST_TMP_PREFIX = "/tmp/woss_transducer_test_";
static constexpr inline double TRANSDUCER_TEST_ABS_EPS = (1.0e-9);
static constexpr inline double TRANSDUCER_TEST_REL_EPS = (1.0e-6);

static std::string makeFixturePath(const std::string &name);
static bool writeFixtureFile(const std::string &path, const char *content);
static void cleanupFixtureFile(const std::string &path);
static std::vector<std::pair<double, double>>
parseBeamPatternRows(const std::string &text, bool &ok);
static std::string printRows(const std::vector<std::pair<double, double>> &rows);
static bool transducerNearlyEqual(double a, double b, double rel_eps);

static constexpr inline const char *TRANSDUCER_TEST_FIXTURE_RESON = R"db(
RESON-TC1026 TOROIDAL
36000.0 4000.0
100 0.01
1.0 1.0 1.0 1.0
11
20000.0    130
23500.0    130
27500.0    133
28000.0    133
30000.0    132
37000.0    137
38000.0    137
40500.0    132
42500.0    134
43000.0    133
50000.0    123
6
20000.0    -190
30000.0    -195
37500.0    -193
40500.0    -200
44000.0    -200
47500.0    -210
14
20000.0    73.9
22500.0    98.0
23000.0    12.3
24500.0    12.3
26500.0    168.7
30000.0    88.5
32500.0    81.4
33000.0    200.0
35500.0    190.5
36000.0    230.3
37500.0    295.6
42500.0    28.7
45000.0    83.7
50000.0    20.0
13
-180  0
-150 -1
-120 -3
 -90 -7
 -60 -3
 -30 -1
   0  0
  30 -1
  60 -7
  90 -10
 120 -7
 150 -1
 180  0
)db";

static constexpr inline const char *TRANSDUCER_TEST_FIXTURE_ITT = R"db(
ITT-SB31CT TOROIDAL
10000.0 4000.0
400 0.1
1.0 1.0 1.0 1.0
10
5000.0    160
5200.0    138
7000.0    150
8000.0    155
9000.0    156
10500.0   156
11000.0   152
12000.0   143
13500.0   143
15000.0   132
5
5000.0    -182
10000.0   -182
12000.0   -193
13000.0   -192
15000.0   -198
7
5000.0     1900.0
5200.0      700.0
6500.0     2400.0
7500.0     9800.0
9500.0    18200.0
11500.0    6400.0
15000.0     600.0
15
-180  0
-150 -5
-120 -10
 -90 -18
 -60 -10
 -30 -5
   0  0
  30 -3
  60 -20
  70 -15
  90 -15
 110 -15
 120 -20
 150 -3
 180  0
)db";

static constexpr inline const char *TRANSDUCER_TEST_FIXTURE_ITC3001 = R"db(
ITC-3001 CONICAL
17500.0 5000.0
2000 0.1
1.0 1.0 1.0 1.0
7
8000.0    133
10000.0   140
17000.0   157
18100.0   157
22000.0   150
25000.0   153
26000.0   150
5
8000.0    -175
18000.0   -162
19000.0   -161
22000.0   -172
24000.0   -170
4
8000.0    100
17500.0   1000
22000.0   250
26000.0   650
25
-180  -40
-160  -34
-150  -40
-140  -32
-130  -40
-120  -30
-110  -40
-100  -30
 -90  -40
 -60  -22
 -40  -40
 -30  -15
   0    0
  30  -15
  40  -40
  60  -22
  90  -40
 100  -30
 110  -40
 120  -30
 130  -40
 140  -32
 150  -40
 160  -34
 180  -40
)db";

using namespace woss;
using namespace std;

class WossUnitTest : public WossTest {

public:
  WossUnitTest() = default;
  virtual ~WossUnitTest() = default;

  virtual void doConfig() override;
  virtual void doInit() override;
  virtual void doRun() override;

private:
  void testTimeReference();
  void testSettings();
  void testExceptions();
  void testTime();
  void testRandomGenerator();
  void testCoordZ();
  void testSediment();
  void testSSP();
  void testBellhopCreator();
  void testBellhopWoss();
  void testPressure();
  void testTimeArr();
  void testDefHandler();
  void testPDouble();
  void testAltimetry();
  void testThreadPool();
  void testTransducer();
  void testTransducerHandler();
  void testTransducerFileImport();
  void testTransducerWriteSPL();
  void testTransducerWriteVertBeamPattern();
  void testLocation();
  void testArrDataAndReaders();
  void testArrData3D();
  void testShdDataAndReaders();
  void testCustomDataContainer();
  void testResPressureDb();
  void testResTimeArrDb();
  void testWossDbManager();
  void testAltimetryScalarMap();
  void testCustomSSPRangeTokens();
  void testWossCreatorContainer();
  void testBellhopCreator3D();
  void testDefinitionsMathGuards();
  void testCustomSSPSubFormats();
  void testAverageSSP();
  void testSedimDeck41Indexes();
  void testBathyUtmCsvDb();
  void testStepsNormalization3D();
  void testBeamRunTypeGuard();
  void testTopSedimentSelection3D();
};

void WossUnitTest::doConfig() { setWossTestDebug(true); }

void WossUnitTest::doInit() {}

void WossUnitTest::testTimeReference() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug) {
    cout << "Test: TimeReference..." << endl;
  }

  TestTimeReference timeRef;
  double setTime = 123.456;

  timeRef.setTimeReference(setTime);
  if (abs(timeRef.getTimeReference() - setTime) > 1e-9) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeReference failed to store time correctly");
  }
}

void WossUnitTest::testSettings() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug) {
    cout << "Test: WossTest Settings..." << endl;
  }

  // Random Stream
  setWossRandomGenStream(42);
  if (getWossRandomGenStream() != 42) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Random stream mismatch");
  }

  // ResDb Debug
  setResDbCreatorDebug(true);
  if (!getResDbCreatorDebug()) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "Debug flag set failed (expected true)");
  }

  setResDbCreatorDebug(false);
  if (getResDbCreatorDebug()) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "Debug flag clear failed (expected false)");
  }
}

void WossUnitTest::testExceptions() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: WossException..." << endl;
  try {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_UNKNOWN, "TestInfoString");
  } catch (const WossException &e) {
    string info = e.getInfo();
    if (info != "TestInfoString") {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Exception info string mismatch");
    }
    if (e.getErrorType() != WossErrorType::WOSS_ERROR_UNKNOWN) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Exception type mismatch");
    }
  }
}

void WossUnitTest::testCoordZ() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug) {
    cout << "Test: CoordZ..." << endl;
  }

  CoordZ c1(10, 20, 30);
  if (c1.getLatitude() != 10 || c1.getLongitude() != 20 ||
      c1.getDepth() != 30) {
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "CoordZ constructor failed to set values correctly");
  }
}

void WossUnitTest::testSediment() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug) {
    cout << "Test: Sediment..." << endl;
  }

  // setup def handler
  def_handler.setSediment(std::make_unique<Sediment>());

  // create a sediment from prototype
  auto s1 = def_handler.createSediment("Sand", 1650.0, 0.0, 1.9, 0.8, 0.0, 10.0);

  if (s1->getType() != "Sand")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment type mismatch");
  if (s1->getVelocityC() != 1650.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment sound speed mismatch");
  if (s1->getDepth() != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment depth mismatch");
  if (!s1->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "Sediment validity check failed");

  auto s_invalid = def_handler.createSediment();
  if (s_invalid->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "Invalid Sediment check failed");

  // 2. Setters
  s_invalid->set("Silt", 1580, 0, 1.7, 0.5, 0, 5.0);
  if (!s_invalid->isValid() || s_invalid->getType() != "Silt")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment set() mismatch");

  // 3. Operators
  auto s2 = s1->clone();

  *s2 *= 2.0;

  // Expecting all scalar values multiplied by 2.
  if (s2->getVelocityC() != 3300.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator* mismatch");

  // Check +=
  auto s3 = s1->clone();

  *s3 += 100.0; // Adds 100 to all scalar fields

  if (s3->getVelocityC() != 1750.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator+= mismatch");

  // Check additions of two sediments
  auto s4 = s1->clone();

  *s4 += *s1;
  *s4 += *s1;

  if (s4->getVelocityC() != 4950.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator+= mismatch");

  // Equality
  if (*s1 == *s2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator== mismatch");

  auto s1_clone = s1->clone();
  if (*s1 != *s1_clone)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator!= (clone) mismatch");

  // 4. Subclasses (Just checking one)
  SedimentSand sand;
  if (sand.getType() != "SAND")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SedimentSand type mismatch");

  // 5. Factory Methods & Clone
  auto s_create_def = s1->create();
  if (s_create_def->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment::create() should return invalid");

  auto s_create_args = s1->create("Sand", 1650.0, 0.0, 1.9, 0.8, 0.0, 10.0);
  if (s_create_args->getType() != "Sand" ||
      s_create_args->getVelocityC() != 1650.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment::create(args) failed");

  auto s_cloned_ptr = s1->clone();
  if (*s_cloned_ptr != *s1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment::clone() failed");

  // 6. BUG-7 regression: operator/(Sediment, double) divides field-by-scalar
  Sediment s_div("SAND", 1650.0, 110.0, 1.9, 0.8, 2.5);
  auto r_div = s_div / 2.0;

  if (r_div.getVelocityC() != 825.0 || r_div.getVelocityS() != 55.0 || r_div.getDensity() != 0.95
      || r_div.getAttenuationC() != 0.4 || r_div.getAttenuationS() != 1.25)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator/(Sediment, double) mismatch");
  if (r_div.getType() != "( SAND / 2 )")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator/(Sediment, double) type mismatch");

  // Sibling lock: double / Sediment (already correct, must stay so)
  auto r_div_rev = 2.0 / s_div;
  if (std::abs(r_div_rev.getVelocityC() - 2.0 / 1650.0) > 1e-12)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Sediment operator/(double, Sediment) mismatch");
}

void WossUnitTest::testSSP() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: SSP..." << endl;

  // setup def handler
  def_handler.setSSP(std::make_unique<SSP>());

  // 1. Basic Insertion & size
  auto ssp1 = def_handler.createSSP();

  if (ssp1->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "SSP should be invalid when empty");

  ssp1->insertValue(0.0, 1500.0);
  ssp1->insertValue(100.0, 1490.0);
  ssp1->insertValue(500.0, 1480.0);
  ssp1->insertValue(1000.0, 1485.0);

  if (!ssp1->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "SSP validity check failed");
  if (ssp1->size() != 4)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP size mismatch");
  if (ssp1->getMinDepthValue() != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP Min Depth Value mismatch");
  if (ssp1->getMaxDepthValue() != 1000.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP Max Depth Value mismatch");

  // 2. Find/Erase
  if (ssp1->findValue(500.0) == ssp1->end())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                        "SSP findValue (existing) failed");

  ssp1->eraseValue(500.0);
  if (ssp1->size() != 3)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP size after erase mismatch");
  if (ssp1->findValue(500.0) != ssp1->end())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                        "SSP findValue (erased) failed");

  // 3. Operators
  // Scalar mult
  auto ssp2 = ssp1->clone();

  *ssp2 *= 1.1; // Increase all SS by 10%

  // Original at 0.0 was 1500.0
  double val0 = ssp2->findValue(0.0)->second;
  if (abs(val0 - 1650.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP scalar multiplication mismatch");

  // SSP addition
  auto ssp3 = def_handler.createSSP();

  *ssp3 = *ssp1 + *ssp1; // 2x values

  double val0_s3 = ssp3->findValue(0.0)->second;
  if (abs(val0_s3 - 3000.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP addition mismatch");

  // 4. Truncate
  auto ssp_trunc = ssp1->truncate(100.0);
  if (ssp_trunc->getMaxDepthValue() > 100.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP truncate max depth mismatch");

  // Should have 0.0 and 100.0 (1000.0 was removed)
  if (ssp_trunc->size() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Truncate size mismatch");

  // 5. Transform (Basic check)
  auto ssp_trans =
      ssp1->transform(Coord(0, 0), 0.0, 1000.0, 11); // Interpolate to 11 steps
  // The transform honors the requested total_depth_steps for every profile
  // (randomizable or not): the result has exactly 11 equally-spaced depth points.
  if (ssp_trans->size() != 11)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Unsuccessful interpolation");

  // Node-exact copies at the source nodes (the 11-point grid on [0, 1000] has
  // 100 m spacing and contains 0, 100 and 1000).
  if (abs(ssp_trans->findValue(0.0)->second - 1500.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transform node-exact value mismatch at 0 m");
  if (abs(ssp_trans->findValue(100.0)->second - 1490.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transform node-exact value mismatch at 100 m");
  if (abs(ssp_trans->findValue(1000.0)->second - 1485.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transform node-exact value mismatch at 1000 m");

  // Interpolated point between the source nodes 100 and 1000:
  // 1490 + (1485 - 1490) * (200 - 100) / (1000 - 100) = 1489.444444...
  if (abs(ssp_trans->findValue(200.0)->second - 1489.444444444444) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transform interpolated value mismatch at 200 m");

  // <= 0 steps: the upstream fallback resamples at the source node count (3).
  auto ssp_trans_def =
      ssp1->transform(Coord(0, 0), 0.0, 1000.0, 0);
  if (ssp_trans_def->size() != 3)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transform default steps fallback mismatch");

  // 6. Advanced Insertion (Calculation from T, S, P)
  auto ssp_calc = def_handler.createSSP();

  // insertValue(depth, T, S, coord) -> Calculates SS
  ssp_calc->insertValue(0.0, 10.0, 35.0); // depth 0, T=10, S=35.
  // Check calculated SS
  double ss_val = ssp_calc->findValue(0.0)->second;
  // 1490 +/- 20 m/s range roughly standard
  if (ss_val < 1400.0 || ss_val > 1600.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Calculated SS out of range");

  // 7. Factory Methods & Clone
  // create(depth_precision)
  auto ssp_ptr1 = ssp1->create();
  if (ssp_ptr1->size() != 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP::create() failed");

  // create(ssp_map, ...)
  auto dm = DepthMap();
  dm[PDouble(0.0)] = 1500.0;
  auto ssp_ptr2 = ssp1->create(dm);
  if (ssp_ptr2->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP::create(map) failed");

  // clone
  auto ssp_clone_ptr = ssp1->clone();
  if (*ssp1 != *ssp_clone_ptr) {
    if (debug) {
      cout << "SSP::clone() failed." << endl;
      cout << "ssp1: " << *ssp1 << endl;
      cout << "ssp_clone_ptr: " << *ssp_clone_ptr << endl;
    }
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SSP::clone() failed");
  }

  // 8. BUG-5 regression: the scalar operators must blend ALL FOUR maps
  //    (pre-fix, the pressit/salit blocks corrupted temperature_map)
  {
    auto ssp_base = def_handler.createSSP();
    ssp_base->insertValue(0.0, 10.0, 35.0, std::complex<double>(1.0, 0.0), 1500.0);
    ssp_base->insertValue(100.0, 10.5, 35.1, std::complex<double>(0.8, 0.1), 1490.0);

    auto check_scalar_op = [&ssp_base]( char op, double right ) {
      auto clone = ssp_base->clone();

      switch ( op ) {
        case '*': *clone *= right; break;
        case '-': *clone -= right; break;
        case '/': *clone /= right; break;
        case '+': *clone += right; break;
        default: break;
      }

      // Key sets preserved in all four maps
      if ( std::distance( clone->temperature_begin(), clone->temperature_end() )
           != std::distance( ssp_base->temperature_begin(), ssp_base->temperature_end() )
           || std::distance( clone->pressure_begin(), clone->pressure_end() )
           != std::distance( ssp_base->pressure_begin(), ssp_base->pressure_end() )
           || std::distance( clone->salinity_begin(), clone->salinity_end() )
           != std::distance( ssp_base->salinity_begin(), ssp_base->salinity_end() ) )
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "SSP scalar operator corrupted an auxiliary map key set");

      for ( const auto& base_it : *ssp_base ) {
        PDouble key = base_it.first;

        auto temp_it = clone->temperature_find( key );
        auto press_it = clone->pressure_find( key );
        auto sal_it = clone->salinity_find( key );

        if ( temp_it == clone->temperature_end() || press_it == clone->pressure_end() || sal_it == clone->salinity_end() )
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                              "SSP scalar operator lost an auxiliary map key");

        double exp_temp = ssp_base->temperature_find( key )->second;
        double exp_press = ssp_base->pressure_find( key )->second;
        double exp_sal = ssp_base->salinity_find( key )->second;
        double exp_ssp = base_it.second;

        switch ( op ) {
          case '*': exp_temp *= right; exp_press *= right; exp_sal *= right; exp_ssp *= right; break;
          case '-': exp_temp -= right; exp_press -= right; exp_sal -= right; exp_ssp -= right; break;
          case '/': exp_temp /= right; exp_press /= right; exp_sal /= right; exp_ssp /= right; break;
          case '+': exp_temp += right; exp_press += right; exp_sal += right; exp_ssp += right; break;
          default: break;
        }

        if ( std::abs( temp_it->second - exp_temp ) > 1e-12
             || std::abs( press_it->second - exp_press ) > 1e-12
             || std::abs( sal_it->second - exp_sal ) > 1e-12
             || std::abs( clone->findValue( key )->second - exp_ssp ) > 1e-12 )
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                              "SSP scalar operator value mismatch");
      }
    };

    check_scalar_op( '*', 0.5 );
    check_scalar_op( '-', 10.0 );
    check_scalar_op( '/', 2.0 );
    check_scalar_op( '+', 100.0 );
  }

  // 9. BUG-6 regression: truncate must never dereference end()
  {
    auto ssp_tr = def_handler.createSSP();
    ssp_tr->insertValue(0.0, 1500.0);
    ssp_tr->insertValue(1000.0, 1485.0);

    // (a) max_depth deeper than the whole grid: unchanged clone
    auto trunc_deep = ssp_tr->truncate(5000.0);
    if (trunc_deep == nullptr || trunc_deep->isValid() == false || trunc_deep->size() != 2)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "SSP truncate(5000.0) end-guard mismatch");
    if (trunc_deep->findValue(0.0)->second != 1500.0 || trunc_deep->findValue(1000.0)->second != 1485.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "SSP truncate(5000.0) values changed");

    // (b) duplicate-edge path: the edge value is duplicated at max depth
    auto trunc_edge = ssp_tr->truncate(100.0);
    if (trunc_edge == nullptr || trunc_edge->size() != 2 || trunc_edge->getMaxDepthValue() != 100.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "SSP truncate(100.0) duplicate-edge mismatch");
    if (trunc_edge->findValue(100.0)->second != 1500.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "SSP truncate(100.0) duplicated value mismatch");
  }

  // 10. BUG-12 regression: g_z must follow the international gravity formula.
  //     Reached through the public insertValue(T, S, pressure, coords) path: the
  //     inserted depth key = getDepthfromPressure(coords, pressure) quantized to
  //     1e-6 m (canonical ocean branch: isCanonOcean is lat in [-40, 60],
  //     checked first in getDepthCorreptions).
  {
    auto ssp_gz = def_handler.createSSP();
    Coord coords(42.6, 10.125);   // latitude 42.6 deg -> canonical branch
    double pressure_bar = 50.0;   // [bar]
    ssp_gz->insertValue(10.0, 35.0, std::complex<double>(pressure_bar, 0.0), coords);

    double pp = pressure_bar / 10.0;   // bar -> MPa, as inside getDepthfromPressure
    double lat = coords.getLatitude();
    double gz = 9.780318 * ( 1.0 + 0.0052788 * pow(std::sin(lat), 2.0) + 0.0000236 * pow(std::sin(lat), 4.0) );
    double expected = ( ( 9.72659e2 * pp - 2.2512e-1 * pow(pp, 2.0) + 2.279e-4 * pow(pp, 3.0) - 1.82e-7 * pow(pp, 4.0) )
                     / ( gz + 1.092e-4 * pp ) )
                    + ( pp / (pp + 1.0) + 5.7e-2 * pp );   // canonical-branch correction

    if ( ssp_gz->size() != 1 )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "SSP::g_z depth-from-pressure insertion failed");
    double actual = (double) ssp_gz->begin()->first;

    if ( std::abs( actual - expected ) > 1e-5 )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "SSP::g_z depth-from-pressure mismatch (canonical branch)");

    // Equator anchor: g_z(0) = 9.780318 exactly (old and new formula agree there)
    auto ssp_gz_eq = def_handler.createSSP();
    Coord coords_eq(0.0, 10.125);
    ssp_gz_eq->insertValue(10.0, 35.0, std::complex<double>(pressure_bar, 0.0), coords_eq);
    double expected_eq = ( ( 9.72659e2 * pp - 2.2512e-1 * pow(pp, 2.0) + 2.279e-4 * pow(pp, 3.0) - 1.82e-7 * pow(pp, 4.0) )
                        / ( 9.780318 + 1.092e-4 * pp ) )
                       + ( pp / (pp + 1.0) + 5.7e-2 * pp );
    double actual_eq = (double) ssp_gz_eq->begin()->first;

    if ( std::abs( actual_eq - expected_eq ) > 1e-5 )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "SSP::g_z depth-from-pressure mismatch (equator anchor)");
  }

  if (debug)
    cout << "SSP Tests Passed." << endl;
}

void WossUnitTest::testBellhopCreator() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: BellhopCreator..." << endl;

  // 1. Global settings
  bellhop_creator->setRaysNumber(500);
  if (bellhop_creator->getRaysNumber() != 500) {
    if (debug)
      cout << "BellhopCreator RaysNumber mismatch " << bellhop_creator->getRaysNumber()
           << " != 500" << endl;
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopCreator RaysNumber mismatch");
  }

  bellhop_creator->setThorpeAttFlag(true);
  if (!bellhop_creator->getThorpeAttFlag()) {
    if (debug)
      cout << "BellhopCreator ThorpeAttFlag mismatch "
           << bellhop_creator->getThorpeAttFlag() << " != true" << endl;
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopCreator ThorpeAttFlag mismatch");
  }

  bellhop_creator->setBellhopPath("/usr/bin/bellhop");
  if (bellhop_creator->getBellhopPath() != "/usr/bin/bellhop") {
    if (debug)
      cout << "BellhopCreator BellhopPath mismatch " << bellhop_creator->getBellhopPath()
           << " != /usr/bin/bellhop" << endl;
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopCreator BellhopPath mismatch");
  }

  bellhop_creator->setBellhopBinName(BellhopWoss::WOSS_BELLHOP_BIN_NAME);
  if (bellhop_creator->getBellhopBinName() != BellhopWoss::WOSS_BELLHOP_BIN_NAME) {
    if (debug)
      cout << "bellhop_creator BellhopBinName mismatch "
           << bellhop_creator->getBellhopBinName()
           << " != " << BellhopWoss::WOSS_BELLHOP_BIN_NAME << endl;
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopCreator BellhopBinName mismatch");
  }

  // erase Global first
  bellhop_creator->eraseRaysNumber();

  // 2. Location-specific settings (Container test)
  CoordZ tx(45.0, 12.0, 10.0);
  CoordZ rx(45.1, 12.1, 100.0);

  // bellhop_creator->setDebug(true);

  bellhop_creator->setRaysNumber(1000, tx, rx);

  int rays = bellhop_creator->getRaysNumber(tx, rx);
  if (rays != 1000) {
    if (debug)
      cout << "BellhopCreator specific RaysNumber mismatch " << rays
           << " != 1000" << endl;
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopCreator specific RaysNumber mismatch");
  }

  // 3. Other properties
  bellhop_creator->setTotalRuns(5);
  if (bellhop_creator->getTotalRuns() != 5)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopCreator TotalRuns mismatch");

  bellhop_creator->setTxMinDepthOffset(10.0);
  if (bellhop_creator->getTxMinDepthOffset() != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopCreator TxMinDepthOffset mismatch");

  // 4. Enhanced WossCreator Tests
  // Frequency Step
  bellhop_creator->setFrequencyStep(100.0, tx, rx);
  if (bellhop_creator->getFrequencyStep(tx, rx) != 100.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossCreator FrequencyStep mismatch");

  bellhop_creator->eraseFrequencyStep(tx, rx);
  // Default behavior on get might need verification, likely returns 0 or
  // default

  // Evolution Time Quantum
  bellhop_creator->setEvolutionTimeQuantum(0.5, tx, rx);
  if (bellhop_creator->getEvolutionTimeQuantum(tx, rx) != 0.5)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossCreator EvolutionTimeQuantum mismatch");

  bellhop_creator->eraseEvolutionTimeQuantum(tx, rx);

  // SimTime
  SimTime st(Time(1, 1, 2025), Time(2, 1, 2025));
  bellhop_creator->setSimTime(st, tx, rx);
  SimTime st_ret = bellhop_creator->getSimTime(tx, rx);
  if (st_ret.start_time != st.start_time || st_ret.end_time != st.end_time)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossCreator SimTime mismatch");

  bellhop_creator->eraseSimTime(tx, rx);

  // Debug & Other flags
  bellhop_creator->setWossDebug(true);
  if (!bellhop_creator->usingWossDebug())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossCreator WossDebug mismatch");

  if (debug)
    cout << "BellhopCreator Tests Passed." << endl;
}

void WossUnitTest::testTime() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Time..." << endl;

  // 1. Constructors
  Time t_def;
  if (!t_def.isValid())
    WOSS_EXCEPTION_INFO(
        WossErrorType::WOSS_ERROR_INVALID_PARAM,
        "Time default constructor should be valid (initialized to now)");

  Time t1(1, 1, 2025, 12, 0, 0); // Jan 1st 2025, 12:00:00
  if (!t1.isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time constructor failed");

  if (t1.getDay() != 1 || t1.getMonth() != 0 || t1.getYear() != 125)
    // Note: tm_mon is 0-11, tm_year is years since 1900.
    // Time(d,m,y) sets tm_mon = m-1, tm_year = y-1900.
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time getters mismatch (struct tm check)");

  // 2. Setters
  t1.setDay(2);
  if (t1.getDay() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time setDay failed");

  t1.setMonth(2); // Feb
  if (t1.getMonth() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time setMonth failed"); // 2-1 = 1

  t1.setYear(2026);
  if (t1.getYear() != 126)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time setYear failed");

  // 3. Operators
  Time t_base(1, 1, 2025, 12, 0, 0);

  // + seconds
  Time t_plus = t_base + (time_t)3600; // +1 hour -> 13:00:00
  if (t_plus.getHours() != 13)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time operator+ (seconds) failed");

  // - seconds
  Time t_minus = t_base - (time_t)3600; // -> 11:00:00
  if (t_minus.getHours() != 11)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time operator- (seconds) failed");

  // - Time (difference)
  double diff = t_plus - t_base;
  if (std::abs(diff - 3600.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time operator- (Time) failed");

  // Comparison
  if (!(t_base < t_plus))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time operator< failed");
  if (!(t_plus > t_base))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time operator> failed");
  if (t_base != t_plus) {
    if (debug)
      cout << "Test: Time operator== passed" << endl;
  } else
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time operator!= failed");
  if (t_base == t_base) {
    if (debug)
      cout << "Test: Time operator== passed" << endl;
  } else
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time operator== failed");

  // 4. Year boundary (unified y >= 1900): year 1900 is
  // accepted by BOTH the component constructor and setYear
  Time t1900( 1, 1, 1900 );
  if (!t1900.isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time ctor rejected year 1900 (expected unified y >= 1900)");

  Time t_set( 1, 1, 2000 );
  t_set.setYear( 1900 );
  if (t_set.getYear() != 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Time setYear(1900) mismatch (tm_year = years since 1900)");

  if (debug)
    cout << "Time Tests Passed." << endl;
}

void WossUnitTest::testRandomGenerator() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: RandomGenerator..." << endl;

  RandomGenerator rg(12345);

  if (rg.getSeed() != 12345)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "RandomGenerator seed mismatch");

  if (rg.isValid())
    WOSS_EXCEPTION_INFO(
        WossErrorType::WOSS_ERROR_INVALID_PARAM,
        "RandomGenerator should not be valid before initialize");

  rg.initialize();
  if (!rg.isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "RandomGenerator initialize failed");

  // Range check
  for (int i = 0; i < 100; ++i) {
    double r = rg.getRand();
    if (r < 0.0 || r > 1.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "RandomGenerator getRand out of range");
  }

  // Clone
  auto rg_clone = rg.clone();
  if (rg_clone->getSeed() != 12345)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "RandomGenerator clone seed mismatch");

  if (debug)
    cout << "RandomGenerator Tests Passed." << endl;
}

void WossUnitTest::testBellhopWoss() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: BellhopWoss..." << endl;

  CoordZ tx(45.0, 12.0, 10.0);
  CoordZ rx(45.1, 12.1, 100.0);

  // Default Time() is invalid, use specific constructor
  Time start_t(1, 1, 2025, 0, 0, 0);
  Time end_t(2, 1, 2025, 0, 0, 0);

  double f1 = 1000.0;
  double f2 = 2000.0;
  double f_step = 100.0;

  BellhopWoss bh(tx, rx, start_t, end_t, f1, f2, f_step);

  // 1. Base Woss properties
  if (bh.getTxCoordZ() != tx)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss TxCoordZ mismatch");
  if (bh.getRxCoordZ() != rx)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss RxCoordZ mismatch");

  // Frequencies
  if (bh.getMinFrequency() != 1000.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss MinFrequency mismatch");
  if (bh.getMaxFrequency() != 2000.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss MaxFrequency mismatch");

  // 2. Bellhop-specific properties
  bh.setRaysNumber(1234);
  if (bh.getRaysNumber() != 1234)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss RaysNumber mismatch");

  bh.setMinAngle(-45.0);
  bh.setMaxAngle(45.0);
  if (bh.getMinAngle() != -45.0 || bh.getMaxAngle() != 45.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss Angle mismatch");

  bh.setBellhopPath("/bin/bh");
  if (bh.getBellhopPath() != "/bin/bh")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss BellhopPath mismatch");

  bh.setBellhopBinName(BellhopWoss::WOSS_BELLHOPCXX_BIN_NAME);
  if (bh.getBellhopBinName() != BellhopWoss::WOSS_BELLHOPCXX_BIN_NAME)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss BellhopBinName mismatch");

  // Transform SSP depth steps clamp (MAX_TRANSFORM_SSP_DEPTH_STEPS)
  bh.setTransformSSPDepthSteps(BellhopWoss::MAX_TRANSFORM_SSP_DEPTH_STEPS + 1);
  if (bh.getTransformSSPDepthSteps() != BellhopWoss::MAX_TRANSFORM_SSP_DEPTH_STEPS)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss TransformSSPDepthSteps clamp mismatch");

  bh.setTransformSSPDepthSteps(61);
  if (bh.getTransformSSPDepthSteps() != 61)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss TransformSSPDepthSteps passthrough mismatch");

  bh.setThorpeAttFlag(true);
  if (!bh.getThorpeAttFlag())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss ThorpeAttFlag mismatch");

  // 3. Validity (Should be invalid as it's not initialized/run)
  if (bh.isValid())
    WOSS_EXCEPTION_INFO(
        WossErrorType::WOSS_ERROR_WRONG_STATE,
        "BellhopWoss validity check failed (should be invalid)");

  // 4. BUG-2 regression: both constructors must initialize the syntax/Thorpe/bin-name members
  BellhopWoss bh_default;
  if (bh_default.getBellhopArrSyntax() != BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss default-ctor ArrSyntax mismatch");
  if (bh_default.getBellhopShdSyntax() != BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss default-ctor ShdSyntax mismatch");
  if (bh_default.getThorpeAttFlag() == false)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss default-ctor ThorpeAttFlag mismatch");

  BellhopWoss bh_pair(tx, rx, start_t, end_t, f1, f2, f_step);
  if (bh_pair.getBellhopArrSyntax() != BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss pair-ctor ArrSyntax mismatch");
  if (bh_pair.getBellhopShdSyntax() != BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss pair-ctor ShdSyntax mismatch");
  if (bh_pair.getThorpeAttFlag() == false)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss pair-ctor ThorpeAttFlag mismatch");
  if (bh_pair.getBellhopBinName() != BellhopWoss::WOSS_BELLHOP_BIN_NAME)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "BellhopWoss pair-ctor BellhopBinName mismatch");

  if (debug)
    cout << "BellhopWoss Tests Passed." << endl;
}

void WossUnitTest::testPressure() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Pressure..." << endl;

  // 1. Constructors
  Pressure p1(1.0, 2.0);
  if (p1.real() != 1.0 || p1.imag() != 2.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure constructor(double, double) mismatch");

  std::complex<double> c(3.0, 4.0);
  Pressure p2(c);
  if (p2.real() != 3.0 || p2.imag() != 4.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure constructor(complex) mismatch");

  // 2. Calculations
  double abs_val = p2.abs(); // sqrt(9 + 16) = 5
  if (std::abs(abs_val - 5.0) > 1e-9)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure abs() calculation mismatch");

  // Transmission Loss
  // TL = -20 * log10(abs) = -20 * log10(5) approx -13.979
  double tl = p2.getTxLossDb();
  if (tl > -13.9)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure getTxLossDb() calculation mismatch");

  // 3. Operators
  Pressure p3 = p1 + p2; // (1+3) + i(2+4) = 4 + 6i
  if (p3.real() != 4.0 || p3.imag() != 6.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure operator+ mismatch");

  Pressure p4 = p2 * p1; // (3+4i) * (1+2i) = 3 + 6i + 4i - 8 = -5 + 10i
  if (p4.real() != -5.0 || p4.imag() != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure operator* mismatch");

  p1 += p2;
  if (p1.real() != 4.0 || p1.imag() != 6.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure operator+= mismatch");

  // 4. Factory Methods
  // create(double, double)
  auto p_dbl = p1.create(1.5, 2.5);
  if (p_dbl->real() != 1.5 || p_dbl->imag() != 2.5)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "create(double, double) failed");

  // create(complex)
  auto p_cplx = p1.create(std::complex<double>(5.0, 5.0));
  if (p_cplx->real() != 5.0 || p_cplx->imag() != 5.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "create(complex) failed");

  // create(TimeArr)
  TimeArr ta;
  ta.insertValue(0.0, Pressure(10.0, 0.0));
  // TimeArr to Pressure conversion sums values (coherent sum operator implicit)
  auto p_ta = p1.create(ta);
  if (p_ta->real() != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "create(TimeArr) failed");

  // create from invalid complex
  auto p_invalid_ptr = p1.create(Pressure::createNotValid());
  if (p_invalid_ptr->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure invalid creation check failed");

  // clone()
  auto p_clone = p1.clone();
  if (*p_clone != p1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "clone() failed");

  // createArray()
  auto p_arr = p1.createArray(10);
  if (!p_arr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "createArray() failed");
  // Verify default initialization of array elements
  if (p_arr[0].real() != 0.0 || p_arr[9].imag() != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "createArray() element initialization failed");

  // 5. Pressure(TimeArr) coherent sum starts from an explicitly
  // zero-initialized accumulator
  TimeArr ta_csum;
  ta_csum.insertValue( 0.1, std::complex<double>( 3.0, 0.0 ) );
  ta_csum.insertValue( 0.2, std::complex<double>( 0.0, 4.0 ) );

  Pressure p_csum( ta_csum );
  if ( abs( p_csum.real() - 3.0 ) > 1e-9 || abs( p_csum.imag() - 4.0 ) > 1e-9 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Pressure(TimeArr) coherent sum mismatch");

  if (debug)
    cout << "Pressure Tests Passed." << endl;
}

void WossUnitTest::testTimeArr() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: TimeArr..." << endl;

  def_handler.setTimeArr(std::make_unique<TimeArr>());
  def_handler.setPressure(std::make_unique<Pressure>());

  // 1. Creators
  // Default
  auto ta_def = def_handler.createTimeArr();

  if (ta_def->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "TimeArr default constructor should be invalid");

  // From Map
  TimeArrMap m;
  m[0.1] = std::complex<double>(1.0, 0.0);

  auto ta_map = def_handler.createTimeArr(m);

  if (ta_map->size() != 1 || ta_map->findValue(0.1) == ta_map->end())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr map constructor failed");

  // From Pressure (Factory)
  auto p_conv = def_handler.createPressure(10.0, 0.0);
  auto ta_conv = ta_def->create(*p_conv);

  if (!ta_conv->isConvertedFromPressure())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "isConvertedFromPressure failed");
  if (ta_conv->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr creation from Pressure size mismatch");

  // Clone
  auto ta_clone = ta_map->clone();
  if (*ta_clone != *ta_map)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr clone failed");

  // Create Array
  auto ta_arr = ta_def->createArray(5);
  if (!ta_arr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr createArray failed");

  // 2. Manipulation & SumValue
  auto ta = def_handler.createTimeArr();
  auto p1 = def_handler.createPressure(1.0, 0.0);

  ta->insertValue(0.1, *p1);
  if (ta->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr insertValue failed");

  // Sum value (coherent sum) - Existing delay
  ta->sumValue(0.1, *p1); // 1.0 + 1.0 = 2.0
  if (ta->findValue(0.1)->second.real() != 2.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr sumValue (existing key) failed");

  // Sum value - New delay
  ta->sumValue(0.2, *p1);
  if (ta->size() != 2 || ta->findValue(0.2)->second.real() != 1.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr sumValue (new key) failed");

  // 3. Coherent Sum Sample
  // Setup: (0.1, 1.0), (0.15, 1.0), (0.3, 1.0)
  auto ta_coh = def_handler.createTimeArr();

  ta_coh->insertValue(0.1, std::complex<double>(1.0, 0.0));
  ta_coh->insertValue(0.15, std::complex<double>(1.0, 0.0));
  ta_coh->insertValue(0.3, std::complex<double>(1.0, 0.0));

  // Resolution 0.1:
  // 0.1 starts bin. 0.15 <= 0.1+0.1? Yes -> Sum to 0.1
  // 0.3 > 0.1+0.1? Yes -> New bins starts at 0.3
  auto ta_coh_res = ta_coh->coherentSumSample(0.1);

  if (ta_coh_res->size() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "CoherentSumSample size mismatch");
  if (ta_coh_res->findValue(0.1)->second.real() != 2.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "CoherentSumSample logic bin 1 mismatch");
  if (ta_coh_res->findValue(0.3)->second.real() != 1.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "CoherentSumSample logic bin 2 mismatch");

  // 4. Incoherent Sum Sample
  // Setup: (0.1, 3.0), (0.15, 4.0). Sum of squares = 9+16=25. Sqrt = 5.
  auto ta_incoh = def_handler.createTimeArr();
  ta_incoh->insertValue(0.1, std::complex<double>(3.0, 0.0));
  ta_incoh->insertValue(0.15, std::complex<double>(4.0, 0.0));

  auto ta_incoh_res = ta_incoh->incoherentSumSample(0.1);

  if (ta_incoh_res->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "IncoherentSumSample size mismatch");
  // Result should be real ~5.0.
  if (abs(ta_incoh_res->findValue(0.1)->second.real() - 5.0) > 1e-9)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "IncoherentSumSample calculation mismatch");

  // 5. Crop
  // ta_coh has 0.1, 0.15, 0.3
  // Crop [0.12, 0.25) -> should keep 0.15
  auto ta_crop = ta_coh->crop(0.12, 0.25);
  if (ta_crop->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Crop size mismatch");
  if (ta_crop->findValue(0.15) == ta_crop->end())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Crop content mismatch");

  // 6. Check Pressure Attenuation
  // Use ta_coh (0.1 -> 1.0, 0.15 -> 1.0, 0.3 -> 1.0).
  // Let's ensure one value is very large to trigger it.
  ta_coh->insertValue(0.4, std::complex<double>(100.0, 0.0));
  bool corrected = ta_coh->checkPressureAttenuation(1000.0, 1000.0);
  // Should return true because 100.0 >= 1.0
  if (!corrected)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "CheckPressureAttenuation failed to trigger");
  // Verify value changed
  if (std::abs(ta_coh->findValue(0.4)->second) >= 100.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "CheckPressureAttenuation failed to apply attenuation");

  // 7. LowerBoundTxLoss
  // Setup:
  // p1: abs=100. TL = -20log10(100) = -40 dB
  // p2: abs=0.001. TL = -20log10(0.001) = 60 dB
  auto ta_tl = def_handler.createTimeArr();
  ta_tl->insertValue(0.1, std::complex<double>(100.0, 0.0));
  ta_tl->insertValue(0.2, std::complex<double>(0.001, 0.0));

  // Find TL <= -30 dB. Should find p1 (-40).
  auto it_tl = ta_tl->lowerBoundTxLoss(-30.0);
  if (it_tl == ta_tl->end() || std::abs((double)it_tl->first - 0.1) > 1e-9)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "LowerBoundTxLoss fail case 1");

  // Find TL <= -50 dB. Should find none (min is -40).
  it_tl = ta_tl->lowerBoundTxLoss(-50.0);
  if (it_tl != ta_tl->end())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "LowerBoundTxLoss fail case 2");

  // 8. Set Delay Precision (Modification)
  // Setup: (0.1234567, 1.0) with high precision (default 1e-7)
  auto ta_prec = def_handler.createTimeArr(1e-9);
  ta_prec->insertValue(0.1234567, std::complex<double>(1.0, 0.0));

  // Change precision to 0.1
  ta_prec->setDelayPrecision(0.1);

  double new_prec = ta_prec->begin()->first.getPrecision();
  if (new_prec != 0.1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "SetDelayPrecision failed");

  // 9. Sentinel maps: createNotValid()/createImpulse() 
  const TimeArrMap& shared_node_a = TimeArr::createNotValid();
  const TimeArrMap& shared_node_b = TimeArr::createNotValid();
  if ( &shared_node_a != &shared_node_b )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "sentinel factory must return the same shared node (\"it is the same node!\")");

  TimeArrMap not_valid_a = TimeArr::createNotValid();
  TimeArrMap not_valid_b = TimeArr::createNotValid();

  if (not_valid_a.empty() || not_valid_b.empty())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr sentinel map returned empty (shared-static aliasing)");
  if (not_valid_a.size() != 1 || not_valid_b.size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "createNotValid must return a single-tap map");
  if (not_valid_a[0.0] != Pressure::createNotValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "createNotValid sentinel content mismatch");

  TimeArrMap impulse = TimeArr::createImpulse();
  if (impulse.empty() || impulse[0.0] != std::complex<double>( 1.0, 0.0 ))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "createImpulse sentinel content mismatch");

  // Building a TimeArr from a sentinel map must COPY, not swap away the caller map
  TimeArr ta_not_valid( not_valid_a );
  if (ta_not_valid.isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr built from createNotValid map should be invalid");
  if (not_valid_a.empty())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr map ctor must copy, not empty the caller map");

  // The shared node must stay intact after a direct construction from it
  TimeArr ta_from_shared( TimeArr::createNotValid() );
  if (ta_from_shared.isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr built from the shared not-valid node should be invalid");
  if (shared_node_a.size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "the shared not-valid node must stay intact after TimeArr construction");

  // 10. Invalid-source guards: getMax/MinDelayValue positive path (the asserts
  // must not fire), empty-safe operator<<, and the graceful not-valid sentinel
  // returned by coherentSumSample/incoherentSumSample/crop when the source is
  // not valid (empty OR holding the sentinel - the guard is !isValid())
  TimeArr ta_minmax;
  ta_minmax.insertValue( 0.1, std::complex<double>( 1.0, 0.0 ) );
  ta_minmax.insertValue( 0.3, std::complex<double>( 1.0, 0.0 ) );

  if ( abs( ta_minmax.getMinDelayValue() - 0.1 ) > 1e-9 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "getMinDelayValue mismatch on valid profile");
  if ( abs( ta_minmax.getMaxDelayValue() - 0.3 ) > 1e-9 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "getMaxDelayValue mismatch on valid profile");

  // operator<< must be empty-safe (prints a marker, no deref of begin()/rbegin())
  TimeArr ta_empty;
  std::ostringstream oss;
  oss << ta_empty;
  if ( oss.str().find( "empty" ) == std::string::npos )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "operator<< on empty TimeArr must print an empty marker");

  // Empty source -> graceful not-valid result via the dedicated createNotValid API
  TimeArr ta_empty_src;

  std::unique_ptr<TimeArr> empty_coh = ta_empty_src.coherentSumSample( 0.1 );
  if ( !empty_coh || empty_coh->isValid() || empty_coh->size() != 1
       || empty_coh->begin()->second != Pressure::createNotValid() )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "coherentSumSample on empty TimeArr must return the not-valid sentinel");

  std::unique_ptr<TimeArr> empty_incoh = ta_empty_src.incoherentSumSample( 0.1 );
  if ( !empty_incoh || empty_incoh->isValid() || empty_incoh->size() != 1
       || empty_incoh->begin()->second != Pressure::createNotValid() )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "incoherentSumSample on empty TimeArr must return the not-valid sentinel");

  std::unique_ptr<TimeArr> empty_crop = ta_empty_src.crop( 0.0, 1.0 );
  if ( !empty_crop || empty_crop->isValid() || empty_crop->size() != 1
       || empty_crop->begin()->second != Pressure::createNotValid() )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "crop on empty TimeArr must return the not-valid sentinel");

  // Not-valid source (sentinel map): same graceful sentinel result - the guard
  // is !isValid(), not empty()
  TimeArr ta_invalid_src( TimeArr::createNotValid() );
  if ( ta_invalid_src.isValid() )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr built from the not-valid sentinel map must be invalid");

  std::unique_ptr<TimeArr> inval_coh = ta_invalid_src.coherentSumSample( 0.1 );
  if ( !inval_coh || inval_coh->isValid() || inval_coh->size() != 1
       || inval_coh->begin()->second != Pressure::createNotValid() )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "coherentSumSample on a not-valid TimeArr must return the not-valid sentinel");

  std::unique_ptr<TimeArr> inval_incoh = ta_invalid_src.incoherentSumSample( 0.1 );
  if ( !inval_incoh || inval_incoh->isValid() || inval_incoh->size() != 1
       || inval_incoh->begin()->second != Pressure::createNotValid() )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "incoherentSumSample on a not-valid TimeArr must return the not-valid sentinel");

  std::unique_ptr<TimeArr> inval_crop = ta_invalid_src.crop( 0.0, 1.0 );
  if ( !inval_crop || inval_crop->isValid() || inval_crop->size() != 1
       || inval_crop->begin()->second != Pressure::createNotValid() )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "crop on a not-valid TimeArr must return the not-valid sentinel");

  // 11. insertValue replace semantics: insertValue
  // REPLACES the value at an existing key
  TimeArr ta_replace;
  ta_replace.insertValue( 0.1, std::complex<double>( 1.0, 0.0 ) );
  ta_replace.insertValue( 0.1, std::complex<double>( 5.0, 0.0 ) );

  if ( ta_replace.size() != 1 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "insertValue grew the map on an existing delay");
  if ( abs( ta_replace.findValue( 0.1 )->second.real() - 5.0 ) > 1e-9 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "insertValue did not replace the value at an existing delay");

  // 12. Coherent sum accumulator: explicitly
  // zero-initialized; deterministic (0, 0) on an empty profile
  TimeArr ta_coh_sum;
  ta_coh_sum.insertValue( 0.1, std::complex<double>( 3.0, 0.0 ) );
  ta_coh_sum.insertValue( 0.2, std::complex<double>( 0.0, 4.0 ) );

  std::complex<double> sum( ta_coh_sum );
  if ( abs( sum.real() - 3.0 ) > 1e-9 || abs( sum.imag() - 4.0 ) > 1e-9 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TimeArr coherent sum mismatch");

  // Empty profile: deterministic (0, 0)
  TimeArr ta_empty_csum;
  std::complex<double> empty_sum( ta_empty_csum );
  if ( empty_sum.real() != 0.0 || empty_sum.imag() != 0.0 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "empty TimeArr coherent sum must be (0, 0)");

  if (debug)
    cout << "TimeArr Tests Passed." << endl;
}

void WossUnitTest::testDefHandler() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: DefHandler..." << endl;

  // Basic settings
  def_handler.setDebug(true);

  if (!def_handler.getDebug())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler setDebug failed");

  def_handler.setDebug(false);

  // Testing dynamic object creation via prototypes
  // DefHandler takes ownership of the pointer.
  def_handler.setTimeArr(std::make_unique<TimeArr>());

  // Create new instance
  auto ta = def_handler.createTimeArr();

  if (ta == nullptr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler createTimeArr failed");

  // Testing Pressure
  def_handler.setPressure(std::make_unique<Pressure>(1.0, 1.0));
  auto p = def_handler.createPressure();

  if (p == nullptr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                        "DefHandler createPressure failed");

  // SSP
  def_handler.setSSP(std::make_unique<SSP>());
  auto ssp_ptr = def_handler.createSSP();

  if (ssp_ptr == nullptr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler::createSSP failed");

  // Sediment
  def_handler.setSediment(std::make_unique<Sediment>());
  auto sed_ptr = def_handler.createSediment();

  if (!sed_ptr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler::createSediment failed");

  // Transducer
  def_handler.setTransducer(std::make_unique<Transducer>());
  auto tr_ptr = def_handler.createTransducer();
  if (!tr_ptr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler::createTransducer failed");

  // Altimetry
  def_handler.setAltimetry(std::make_unique<Altimetry>());
  auto alt_ptr_h = def_handler.createAltimetry();
  if (!alt_ptr_h)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler::createAltimetry failed");

  // Location
  def_handler.setLocation(std::make_unique<Location>());
  auto loc_ptr_h = def_handler.createLocation();

  if (!loc_ptr_h)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler::createLocation failed");

  // Arrays
  // Pressure Array
  auto p_arr = def_handler.createPressureArray(5);
  if (!p_arr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler::createPressureArray failed");

  // TimeArr Array
  auto ta_arr_h = def_handler.createTimeArrArray(5);
  if (!ta_arr_h)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "DefHandler::createTimeArrArray failed");

  if (debug)
    cout << "DefHandler Tests Passed." << endl;
}

void WossUnitTest::testPDouble() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: PDouble..." << endl;

  // 1. Constructors
  PDouble pd1(1.0, 1e-5);
  if (pd1.getValue() != 1.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble getValue mismatch");
  if (pd1.getPrecision() != 1e-5)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble getPrecision mismatch");

  // 2. Operators
  PDouble pd2(2.0, 1e-6);

  // + (takes max precision: 1e-5)
  PDouble sum = pd1 + pd2;
  if (sum.getValue() != 3.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble addition value mismatch");
  if (sum.getPrecision() != 1e-5)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble addition precision mismatch");

  // *
  PDouble prod = pd1 * pd2; // 1*2 = 2
  if (prod.getValue() != 2.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble multiplication value mismatch");

  // Comparison (uses precision)
  PDouble pd_close(1.000001, 1e-5); // Diff is 1e-6, which is <= 1e-5
  if (pd1 != pd_close)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble inequality check failed (should be equal)");
  if (!(pd1 == pd_close))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble equality check failed");

  PDouble pd_far(1.1, 1e-5);
  if (pd1 == pd_far)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble equality check failed (should be unequal)");

  // Casts
  double d_val = (double)pd1;
  if (d_val != 1.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "PDouble cast to double failed");

  if (debug)
    cout << "PDouble Tests Passed." << endl;
}

void WossUnitTest::testAltimetry() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Altimetry..." << endl;

  def_handler.setAltimetry(std::make_unique<Altimetry>());

  // 1. Constructors
  auto alt = def_handler.createAltimetry();
  // By default empty
  if (alt->size() != 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "Altimetry default constructor should be empty");

  // 2. Manipulation
  alt->insertValue(0.0, 10.0);   // range 0, alt 10
  alt->insertValue(100.0, -5.0); // range 100, alt -5

  if (alt->size() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry insertValue size mismatch");
  if (alt->getMaxRangeValue() != 100.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry getMaxRangeValue mismatch");

  // Check values via iterators or find
  if (alt->findValue(0.0)->second != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry findValue (0.0) mismatch");

  // 3. Operators (with Scalar)
  // + scalar: Adds to altimetry values
  auto alt_plus = alt->clone();

  *alt_plus += 2.0;

  // 0.0 -> 12.0, 100.0 -> -3.0
  if (alt_plus->findValue(0.0)->second != 12.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry operator+= (scalar) mismatch");

  // * scalar
  auto alt_scaled = alt->clone();

  *alt_scaled *= 2.0;

  // 0.0 -> 20.0, 100.0 -> -10.0
  if (alt_scaled->findValue(0.0)->second != 20.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry operator*= (scalar) mismatch");

  // 4. Operators (with Altimetry)
  // Let's test same-range addition
  auto alt2 = def_handler.createAltimetry();

  alt2->insertValue(0.0, 5.0);
  alt2->insertValue(100.0, 5.0);

  auto alt_sum = alt->clone();
  *alt_sum += *alt2;

  // 0.0: 10+5=15
  // 100.0: -5+5=0
  if (alt_sum->findValue(0.0)->second != 15.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry operator+ (Altimetry) mismatch (0.0)");
  if (alt_sum->findValue(100.0)->second != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry operator+ (Altimetry) mismatch (100.0)");

  // 5. Min/Max Altimetry Values
  // Let's try factory for safe measure regarding cached min/max
  AltimetryMap m;
  m[0.0] = 10.0;
  m[100.0] = -5.0;
  auto alt_ptr = alt->create(m);

  if (alt_ptr->getMaxAltimetryValue() != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry getMaxAltimetryValue mismatch");
  if (alt_ptr->getMinAltimetryValue() != -5.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry getMinAltimetryValue mismatch");

  // 6. Factory Methods & Clone
  // create()
  auto alt_def_ptr = alt->create();
  if (alt_def_ptr->size() != 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry::create() failed");

  // clone()
  auto alt_clone_ptr = alt->clone();
  if (*alt_clone_ptr != *alt)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Altimetry::clone() failed");

  // 7. AltimBretschneider model spans [-R, +R] (extend-range)
  AltimBretschneider bret;
  bret.setCharacteristicHeight(1.5);
  bret.setAveragePeriod(3.0);
  bret.setDepth(80.0);
  bret.setRange(1000.0);
  bret.setTotalRangeSteps(100);
  bret.initialize();
  if (bret.getMinRangeValue() != -1000.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "AltimBretschneider getMinRangeValue != -range");
  if (bret.getMaxRangeValue() != 1000.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "AltimBretschneider getMaxRangeValue != +range");
  if (bret.size() != 101)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "AltimBretschneider size != total_range_steps + 1");

  // 8. BUG-3 regression: Altimetry(range, altimetry) stores its arguments per the declaration
  {
    Altimetry alt_scalar(1000.0, 2.5);   // declaration order: range, altimetry

    if (alt_scalar.getRange() != 1000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Altimetry scalar-ctor range mismatch");
    if (alt_scalar.findValue(1000.0) == alt_scalar.end() || alt_scalar.findValue(1000.0)->second != 2.5)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Altimetry scalar-ctor map mismatch");
    if (alt_scalar.getRangePrecision() >= 1.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Altimetry scalar-ctor range precision mismatch");
    if (alt_scalar.getMinAltimetryValue() != 2.5 || alt_scalar.getMaxAltimetryValue() != 2.5)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Altimetry scalar-ctor min/max mismatch");
  }

  if (debug)
    cout << "Altimetry Tests Passed." << endl;
}

void WossUnitTest::testThreadPool() {
  WOSS_TEST_TIMING_SCOPE()
#ifdef WOSS_MULTITHREAD
  if (debug)
    cout << "Test: ThreadPool..." << endl;

  ThreadPool pool(4);
  if (pool.getNumThreads() != 4)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ThreadPool thread count mismatch");

  // Test simple task
  auto f1 = pool.submit([] { return 1; });
  auto f2 = pool.submit([] { return 2; });

  if (f1.get() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ThreadPool task 1 result mismatch");
  if (f2.get() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ThreadPool task 2 result mismatch");

  // Test that destruction works (implicit, but good to know we don't hang)
  if (debug)
    cout << "ThreadPool Tests Passed." << endl;
#endif
}

void WossUnitTest::testTransducer() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Transducer..." << endl;

  // 1. Constructor & Beampattern
  Transducer t1;

  if (t1.isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "Transducer should be invalid initially");

  t1.beampattern_insert(0.0, 10.0);
  t1.beampattern_insert(90.0, 5.0);

  if (t1.beampattern_size() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer beampattern size mismatch");

  // Check values
  if (t1.beampattern_find(0.0)->second != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer beampattern value mismatch (0.0)");

  // 2. Manipulation
  t1.beampattern_rotate(10.0); // Shift angles by 10

  if (debug)
    cout << "t1: " << t1 << endl;

  // 0 -> 10, 90 -> 100
  if (t1.beampattern_find(10.0)->second != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer beampattern rotate value mismatch");
  if (t1.beampattern_find(0.0) != t1.beampattern_end())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer beampattern rotate old key mismatch");

  t1.beampattern_sum(5.0); // Add 5dB to all
  if (t1.beampattern_find(10.0)->second != 15.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer beampattern sum mismatch");

  t1.beampattern_multiply(2.0); // Multiply by 2 -> 30
  if (t1.beampattern_find(10.0)->second != 30.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer beampattern multiply mismatch");

  // 3. OCV / TVR
  t1.ocv_insert(1000.0, -170.0);
  if (t1.ocv_find(1000.0)->second != -170.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer OCV mismatch");

  t1.tvr_insert(2000.0, 140.0);
  if (t1.tvr_find(2000.0)->second != 140.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer TVR mismatch");

  // 4. Operators
  auto t_clone = t1.clone();

  if (debug)
    cout << "Transducer 1: " << t1 << endl
         << "Transducer 2: " << *t_clone << endl;

  if (t1 != *t_clone)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer clone mismatch");

  // 6. Factory Methods
  // create()
  auto t_create_def = t1.create();
  if (t_create_def->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer::create() failed");

  // create(maps...)
  std::map<PDouble, double> bpm;
  bpm[PDouble(0.0)] = 10.0;

  std::map<PDouble, double> cm;
  std::map<PDouble, double> tvrm;
  std::map<PDouble, double> ocvm;
  auto t_create_maps = t1.create(bpm, cm, tvrm, ocvm);
  if (t_create_maps->beampattern_size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Transducer::create(maps) failed");

  // 7. BUG-10 regression: setOCVPrecision must update the OCV state
  {
    Transducer t_ocv(1.0, 1.0, 1.0, 2.0);   // beam / conductance / tvr / ocv precisions

    t_ocv.ocv_insert(1000.0, 10.0);
    t_ocv.ocv_insert(2000.0, 12.0);
    t_ocv.setOCVPrecision(1.0);   // equals beam (1.0), differs from ocv (2.0): pre-fix guard blocked the rebuild

    if (t_ocv.getOCVPrecision() != 1.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Transducer setOCVPrecision guard mismatch");
    if (t_ocv.ocv_size() != 2)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Transducer setOCVPrecision map mismatch");
  }

  // 8. BUG-11 regression: getValue single-value branch must test the queried map
  {
    Transducer t_spl;
    t_spl.tvr_insert(1000.0, 150.0);   // single TVR entry
    t_spl.conductance_insert(1000.0, 10.0);
    t_spl.conductance_insert(2000.0, 20.0);
    t_spl.setMaxPower(1.0);

    double spl = t_spl.getSPL(1500.0, 1.0);
    double expected_spl = -10.0 * std::log10(15.0e-6) + 150.0;   // conductance interpolated to 15 uS; single TVR = 150 dB

    if (std::abs(spl - expected_spl) > 1e-9)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Transducer getValue single-value branch mismatch");
  }

  // 9. BUG-13 regression: beampattern_replace must key the normalized angle
  {
    Transducer t_bp;
    t_bp.beampattern_insert(45.0, 3.0);
    t_bp.beampattern_replace(-315.0, 5.0);   // equivalent to 45.0 after normalization

    if (t_bp.beampattern_size() != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Transducer beampattern_replace normalization mismatch");
    if (t_bp.beampattern_find(45.0)->second != 5.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Transducer beampattern_replace value mismatch");
  }

  if (debug)
    cout << "Transducer Tests Passed." << endl;
}

void WossUnitTest::testTransducerHandler() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: TransducerHandler..." << endl;

  TransducerHandler th;
  if (!th.empty())
    WOSS_EXCEPTION_INFO(
        WossErrorType::WOSS_ERROR_WRONG_STATE,
        "TransducerHandler default constructor should be empty");

  Transducer t_ref;
  t_ref.setTypeName("MyTransducer");
  t_ref.beampattern_insert(0.0, 0.0);

  // Insert
  th.insertValue("T1", t_ref);
  if (th.size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TransducerHandler insert failed");

  // Get
  auto t_ptr = th.getValue("T1");
  if (!t_ptr || t_ptr->getTypeName() != "MyTransducer")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TransducerHandler getValue failed");

  // Replace
  Transducer t_new;
  t_new.setTypeName("NewTransducer");
  th.replaceValue("T1", t_new);
  auto t_chk = th.getValue("T1");
  if (t_chk->getTypeName() != "NewTransducer")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "TransducerHandler replaceValue failed");

  // Erase
  th.eraseValue("T1");
  if (!th.empty())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "TransducerHandler not empty after erase");

  // ASCII round-trip via handler (fixtures embedded at file scope)
  std::string p = makeFixturePath("roundtrip");
  if (!writeFixtureFile(p, TRANSDUCER_TEST_FIXTURE_RESON))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                        "TransducerHandler round-trip fixture write failed");

  if (!th.importValueAscii("RESON-RT", p))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                        "TransducerHandler round-trip import failed");

  std::string p2 = makeFixturePath("roundtrip_out");
  if (!th.writeValueAscii("RESON-RT", p2))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                        "TransducerHandler round-trip writeValueAscii failed");

  if (!th.importValueAscii("RESON-RT2", p2))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                        "TransducerHandler round-trip second import failed");

  auto t_rt1 = th.getValue("RESON-RT");
  auto t_rt2 = th.getValue("RESON-RT2");
  if (*t_rt1 != *t_rt2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                        "TransducerHandler ASCII round-trip mismatch");

  th.eraseValue("RESON-RT");
  th.eraseValue("RESON-RT2");
  cleanupFixtureFile(p);
  cleanupFixtureFile(p2);

  if (debug)
    cout << "TransducerHandler Tests Passed." << endl;
  if (debug)
    cout << "TransducerHandler Round-Trip Tests Passed." << endl;
}

static std::string makeFixturePath(const std::string &name) {
  return std::string(TRANSDUCER_TEST_TMP_PREFIX) +
         std::to_string(static_cast<long>(getpid())) + "_" + name + ".txt";
}

static bool writeFixtureFile(const std::string &path, const char *content) {
  std::ofstream file(path);
  if (!file.is_open())
    return false;
  file << content;
  file.close();
  return file.good();
}

static void cleanupFixtureFile(const std::string &path) {
  std::filesystem::remove(std::filesystem::path(path));
}

static double parseBeamPatternToken(const std::string &token) {
  // strtod accepts "nan"/"inf" literals that istream >> double rejects;
  // NaN/+-inf rows are asserted as-is
  char *end = nullptr;
  double v = std::strtod(token.c_str(), &end);
  return (end == token.c_str()) ? std::numeric_limits<double>::quiet_NaN() : v;
}

static std::vector<std::pair<double, double>>
parseBeamPatternRows(const std::string &text, bool &ok) {
  std::vector<std::pair<double, double>> rows;
  std::istringstream in(text);
  int n = 0;
  if (!(in >> n) || n <= 0) {
    ok = false;
    return rows;
  }
  for (int i = 0; i < n; i++) {
    std::string keyToken, valueToken;
    if (!(in >> keyToken >> valueToken)) {
      ok = false;
      return rows;
    }
    rows.push_back(std::make_pair(parseBeamPatternToken(keyToken),
                                  parseBeamPatternToken(valueToken)));
  }
  in >> std::ws;  // accept the trailing newline(s) of the last row
  ok = in.eof();
  return rows;
}

static std::string printRows(const std::vector<std::pair<double, double>> &rows) {
  std::ostringstream oss;
  oss.precision(17);
  for (const auto &row : rows)
    oss << row.first << " " << row.second << " ";
  return oss.str();
}

static bool transducerNearlyEqual(double a, double b, double rel_eps) {
  if (std::isnan(a) && std::isnan(b))
    return true;
  if (std::isnan(a) || std::isnan(b))
    return false;
  if (std::isinf(a) && std::isinf(b) &&
      (std::signbit(a) == std::signbit(b)))
    return true;
  if (std::isinf(a) || std::isinf(b))
    return false;
  return std::abs(a - b) <=
         rel_eps * std::max(1.0, std::max(std::abs(a), std::abs(b)));
}

struct TransducerFileImportSpec {
  const char *content;
  const char *key;
  const char *name;
  bool conical;
  double res;
  double bw;
  double maxPower;
  double duty;
  int tvrN;
  int ocvN;
  int condN;
  int beamN;
  double beamFirstVal;
  double beamLastVal;
  double spotKey;
  double spotValue;
};

void WossUnitTest::testTransducerFileImport() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Transducer File Import..." << endl;

  const TransducerFileImportSpec specs[] = {
      { TRANSDUCER_TEST_FIXTURE_RESON, "RESON-TC1026", "RESON-TC1026", false,
        36000.0, 4000.0, 100.0, 0.01, 11, 6, 14, 13, 0.0, 0.0, 90.0, -10.0 },
      { TRANSDUCER_TEST_FIXTURE_ITT, "ITT-SB31CT", "ITT-SB31CT", false,
        10000.0, 4000.0, 400.0, 0.1, 10, 5, 7, 15, 0.0, 0.0, 60.0, -20.0 },
      { TRANSDUCER_TEST_FIXTURE_ITC3001, "ITC-3001", "ITC-3001", true,
        17500.0, 5000.0, 2000.0, 0.1, 7, 5, 4, 25, -40.0, -40.0, -90.0,
        -40.0 }
  };

  for (const auto &spec : specs) {
    std::string p = makeFixturePath(spec.key);
    if (!writeFixtureFile(p, spec.content))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                          "Transducer file import fixture write failed");

    TransducerHandler th;
    if (!th.importValueAscii(spec.key, p))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                          "Transducer file import failed");

    if (th.size() != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import size mismatch");

    auto t = th.getValue(spec.key);
    if (!t->isValid())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import invalid transducer");

    if (t->getTypeName() != spec.name)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import name mismatch");

    if (t->hasConicalSymmetry() != spec.conical)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import symmetry mismatch");

    if (!transducerNearlyEqual(t->getResonanceFrequency(), spec.res,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import resonance mismatch");

    if (!transducerNearlyEqual(t->getBandwith3dB(), spec.bw,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import bandwidth mismatch");

    if (!transducerNearlyEqual(t->getMaxPower(), spec.maxPower,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import max power mismatch");

    if (!transducerNearlyEqual(t->getDutyCycle(), spec.duty,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import duty cycle mismatch");

    if (!transducerNearlyEqual(t->getTVRPrecision(), 1.0,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import tvr precision mismatch");

    if (!transducerNearlyEqual(t->getOCVPrecision(), 1.0,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import ocv precision mismatch");

    if (!transducerNearlyEqual(t->getConductancePrecision(), 1.0,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import conductance precision "
                          "mismatch");

    if (!transducerNearlyEqual(t->getBeamPrecision(), 1.0,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam precision mismatch");

    if (t->tvr_size() != spec.tvrN)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import tvr size mismatch");

    if (t->ocv_size() != spec.ocvN)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import ocv size mismatch");

    if (t->conductance_size() != spec.condN)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import conductance size mismatch");

    if (t->beampattern_size() != spec.beamN)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam size mismatch");

    if (t->beampattern_begin()->first != PDouble(-180.0))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam first key mismatch");

    if (t->beampattern_rbegin()->first != PDouble(180.0))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam last key mismatch");

    if (!transducerNearlyEqual(t->beampattern_begin()->second,
                               spec.beamFirstVal, TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam first value mismatch");

    if (!transducerNearlyEqual(t->beampattern_rbegin()->second,
                               spec.beamLastVal, TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam last value mismatch");

    auto spot = t->beampattern_find(spec.spotKey);
    if (spot == t->beampattern_end())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam spot key missing");

    if (!transducerNearlyEqual(spot->second, spec.spotValue,
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer file import beam spot value mismatch");

    // Binary round-trip: write the imported transducer as binary, re-import
    // under a second name, and compare the full state. 
    std::string p_bin = p + ".bin";
    std::string bin_key = std::string(spec.key) + "-BIN";

    if (!th.writeValueBinary(spec.key, p_bin))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                          "Transducer binary write failed");

    if (!th.importValueBinary(bin_key, p_bin))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                          "Transducer binary import failed");

    auto tb = th.getValue(bin_key);
    if (!tb || !tb->isValid())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip invalid transducer");

    if (tb->getTypeName() != spec.name)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip name mismatch");

    // Regression pin for the fixed line: symmetry must survive the round-trip
    if (tb->hasConicalSymmetry() != spec.conical)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip symmetry mismatch");

    if (!transducerNearlyEqual(tb->getResonanceFrequency(), t->getResonanceFrequency(),
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip resonance mismatch");

    if (!transducerNearlyEqual(tb->getBandwith3dB(), t->getBandwith3dB(),
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip bandwidth mismatch");

    if (!transducerNearlyEqual(tb->getMaxPower(), t->getMaxPower(),
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip max power mismatch");

    if (!transducerNearlyEqual(tb->getDutyCycle(), t->getDutyCycle(),
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip duty cycle mismatch");

    if (!transducerNearlyEqual(tb->getTVRPrecision(), t->getTVRPrecision(),
                               TRANSDUCER_TEST_ABS_EPS)
        || !transducerNearlyEqual(tb->getOCVPrecision(), t->getOCVPrecision(),
                                  TRANSDUCER_TEST_ABS_EPS)
        || !transducerNearlyEqual(tb->getConductancePrecision(), t->getConductancePrecision(),
                                  TRANSDUCER_TEST_ABS_EPS)
        || !transducerNearlyEqual(tb->getBeamPrecision(), t->getBeamPrecision(),
                                  TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip precision mismatch");

    if (tb->tvr_size() != spec.tvrN || tb->ocv_size() != spec.ocvN
        || tb->conductance_size() != spec.condN || tb->beampattern_size() != spec.beamN)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip map size mismatch");

    if (tb->beampattern_begin()->first != t->beampattern_begin()->first
        || tb->beampattern_rbegin()->first != t->beampattern_rbegin()->first)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip beam edge key mismatch");

    if (!transducerNearlyEqual(tb->beampattern_begin()->second,
                               t->beampattern_begin()->second, TRANSDUCER_TEST_ABS_EPS)
        || !transducerNearlyEqual(tb->beampattern_rbegin()->second,
                                  t->beampattern_rbegin()->second, TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip beam edge value mismatch");

    auto spot_b = tb->beampattern_find(spec.spotKey);
    if (spot_b == tb->beampattern_end()
        || !transducerNearlyEqual(spot_b->second, spot->second, TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip beam spot mismatch");

    // Cross-check of the internal maps through the public SPL pipeline
    if (!transducerNearlyEqual(tb->getSPL(spec.res, 100.0), t->getSPL(spec.res, 100.0),
                               TRANSDUCER_TEST_ABS_EPS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "Transducer binary round-trip SPL mismatch");

    cleanupFixtureFile(p);
    cleanupFixtureFile(p_bin);
  }

  if (debug)
    cout << "Transducer File Import Tests Passed." << endl;
}

static constexpr inline const double TRANSDUCER_TEST_GOLDEN_RESON_SPL[][2] = {
    { 20000, 191.31355561605176 },
    { 21000, 190.78105529070899 },
    { 22000, 190.30677293887797 },
    { 23000, 199.10094888560602 },
    { 24000, 199.53768945507016 },
    { 25000, 194.13976400564192 },
    { 26000, 190.8664301522881 },
    { 27000, 190.71126402122107 },
    { 28000, 191.7183160390573 },
    { 29000, 192.04497441261378 },
    { 30000, 192.53056729302176 },
    { 31000, 193.58792929400255 },
    { 32000, 194.56266974110656 },
    { 33000, 191.48987516627807 },
    { 34000, 192.26875035269859 },
    { 35000, 192.99766033686805 },
    { 36000, 192.81627612952656 },
    { 37000, 192.62513686948583 },
    { 38000, 192.70393047296716 },
    { 39000, 191.99333342247672 },
    { 40000, 191.1574011517132 },
    { 41000, 192.17970957158013 },
    { 42000, 196.10718447297177 },
    { 43000, 197.01209493236885 },
    { 44000, 194.20434320884587 },
    { 45000, 191.88474005328817 },
    { 46000, 191.4776963527402 },
    { 47000, 191.04551677431459 },
    { 48000, 190.60025779238896 },
    { 49000, 190.18732142511294 },
    { 50000, 189.98970004336019 }
};
static constexpr inline const double TRANSDUCER_TEST_GOLDEN_RESON[][2] = {
    { -180, -0.55920038762119462 },
    { -155.68965517241398, -1.1657244596365148 },
    { -146.37931034482773, -1.8208853983816289 },
    { -143.27586206896564, -2.0632438071736741 },
    { -132.41379310344834, -3.0370720195528511 },
    { -126.20689655172417, -3.7104839202721736 },
    { -124.65517241379312, -3.8965190376534165 },
    { -123.10344827586209, -4.0908812162978112 },
    { -121.55172413793105, -4.2943509794285735 },
    { -120, -4.507824011130932 },
    { -118.44827586206895, -4.2943509794285735 },
    { -116.89655172413791, -4.0908812162978112 },
    { -115.34482758620688, -3.8965190376534165 },
    { -113.79310344827583, -3.7104839202721736 },
    { -107.58620689655166, -3.0370720195528511 },
    { -93.620689655172256, -1.8208853983816289 },
    { -84.310344827586022, -1.1657244596365148 },
    { -57.93103448275847, -0.51128896343226127 },
    { -48.620689655172271, -0.33408634632226292 },
    { -40.862068965517096, -0.19174780341251302 },
    { -33.103448275861936, -0.053926692184522507 },
    { -26.896551724137808, -0.053926692184514687 },
    { -19.137931034482648, -0.19174780341250497 },
    { -11.379310344827488, -0.33408634632225459 },
    { -3.6206896551723133, -0.4812485261393239 },
    { -2.0689655172413097, -0.5112889634322525 },
    { 24.310344827586249, -1.08088516273503 },
    { 33.620689655172441, -1.3852186321040141 },
    { 36.724137931034505, -1.4915942054370257 },
    { 47.586206896551744, -1.8858739286963906 },
    { 53.793103448275872, -2.1283660936627764 },
    { 55.34482758620689, -2.1911654112183698 },
    { 56.896551724137936, -2.2548861518970318 },
    { 58.448275862068982, -2.319555758011322 },
    { 60, -2.3852029163817168 },
    { 61.551724137931046, -2.319555758011322 },
    { 63.103448275862092, -2.2548861518970318 },
    { 64.655172413793139, -2.1911654112183698 },
    { 66.206896551724128, -2.1283660936627764 },
    { 72.413793103448256, -1.8858739286963906 },
    { 86.379310344827559, -1.3852186321040141 },
    { 95.689655172413723, -1.08088516273503 },
    { 122.06896551724131, -0.5112889634322525 },
    { 131.3793103448275, -0.33408634632225459 },
    { 139.13793103448265, -0.19174780341250497 },
    { 146.89655172413779, -0.053926692184514687 },
    { 153.10344827586192, -0.053926692184522507 },
    { 160.8620689655171, -0.19174780341251302 },
    { 168.62068965517227, -0.33408634632226292 },
    { 176.37931034482742, -0.48124852613933244 },
    { 177.93103448275846, -0.51128896343226127 },
    { 180, -0.55920038762119462 },
};
static constexpr inline const double TRANSDUCER_TEST_GOLDEN_ITT[][2] = {
    { -180, -1.4830237999929474 },
    { -155.68965517241398, -3.21820564846512 },
    { -146.37931034482773, -4.1092861682496533 },
    { -143.27586206896564, -4.4521664200862521 },
    { -132.41379310344834, -5.9244999643394429 },
    { -126.20689655172417, -7.0630351222577179 },
    { -124.65517241379312, -7.4013021971692545 },
    { -123.10344827586209, -7.7681590053668073 },
    { -121.55172413793105, -8.1688881597682972 },
    { -120, -8.6103868225581301 },
    { -118.44827586206895, -8.1688881597682972 },
    { -116.89655172413791, -7.7681590053668073 },
    { -115.34482758620688, -7.4013021971692545 },
    { -113.79310344827583, -7.0630351222577179 },
    { -107.58620689655166, -5.9244999643394429 },
    { -93.620689655172256, -4.1092861682496533 },
    { -84.310344827586022, -3.21820564846512 },
    { -57.93103448275847, -1.3629589785677063 },
    { -48.620689655172271, -0.85959841656708802 },
    { -40.862068965517096, -0.48056000645964542 },
    { -33.103448275861936, -0.13196373563762756 },
    { -26.896551724137808, -0.18193318673806363 },
    { -19.137931034482648, -0.67319370236456 },
    { -11.379310344827488, -1.2271967211136556 },
    { -3.6206896551723133, -1.8623481846274605 },
    { -2.0689655172413097, -2.0013379429912481 },
    { 24.310344827586249, -5.1510767795093706 },
    { 33.620689655172441, -5.7431031583230858 },
    { 36.724137931034505, -5.9598483786549217 },
    { 47.586206896551744, -6.8169894759788097 },
    { 53.793103448275872, -7.3953136398318531 },
    { 55.34482758620689, -7.5527837409448288 },
    { 56.896551724137936, -7.7161790380142925 },
    { 58.448275862068982, -7.8859629239662121 },
    { 60, -8.062655372732042 },
    { 61.551724137931046, -7.8859629239662121 },
    { 63.103448275862092, -7.7161790380142925 },
    { 64.655172413793139, -7.5527837409448288 },
    { 66.206896551724128, -7.3953136398318531 },
    { 72.413793103448256, -6.8169894759788097 },
    { 86.379310344827559, -5.7431031583230858 },
    { 95.689655172413723, -5.1510767795093706 },
    { 122.06896551724131, -2.0013379429912481 },
    { 131.3793103448275, -1.2271967211136556 },
    { 139.13793103448265, -0.67319370236456 },
    { 146.89655172413779, -0.18193318673806363 },
    { 153.10344827586192, -0.13196373563762756 },
    { 160.8620689655171, -0.48056000645964542 },
    { 168.62068965517227, -0.85959841656708802 },
    { 176.37931034482742, -1.2749090336499203 },
    { 177.93103448275846, -1.3629589785677063 },
    { 180, -1.4830237999929474 },
};
static constexpr inline const double TRANSDUCER_TEST_GOLDEN_ITC3001[][2] = {
    { -180, -32.456516642889575 },
    { -174.31034482758625, -30.629838925351724 },
    { -147.93103448275869, -33.545777306508882 },
    { -138.6206896551725, -30 },
    { -130.86206896551735, -31.758741660834602 },
    { -123.10344827586219, -35.816987086802762 },
    { -116.89655172413806, -33.25529802244673 },
    { -109.1379310344829, -28.526296679811722 },
    { -101.37931034482773, -26.316300881378236 },
    { -93.620689655172583, -24.85866491254658 },
    { -92.068965517241537, -24.617820834879232 },
    { -65.689655172413978, -22.333005360526208 },
    { -56.379310344827744, -23.801482972324983 },
    { -53.275862068965651, -24.426842430882317 },
    { -42.413793103448349, -27.818865585512881 },
    { -36.206896551724171, -32.71914068568239 },
    { -34.655172413793132, -40 },
    { -33.103448275862085, -40 },
    { -31.551724137931043, -23.769616047505181 },
    { -30, -21.52735228276012 },
    { -28.448275862068957, -23.769616047505181 },
    { -26.896551724137915, -40 },
    { -25.344827586206868, -40 },
    { -23.793103448275826, -32.71914068568239 },
    { -17.586206896551651, -27.818865585512881 },
    { -3.62068965517226, -23.801482972324983 },
    { 5.6896551724139854, -22.333005360526208 },
    { 32.06896551724153, -24.617820834879232 },
    { 41.379310344827729, -26.316300881378236 },
    { 49.137931034482904, -28.526296679811722 },
    { 56.896551724138064, -33.25529802244673 },
    { 63.103448275862192, -35.816987086802762 },
    { 70.862068965517352, -31.758741660834602 },
    { 78.620689655172512, -30 },
    { 86.379310344827687, -32.814983111327109 },
    { 87.93103448275869, -33.545777306508882 },
    { 114.31034482758625, -30.629838925351724 },
    { 123.62068965517244, -34.213607900318934 },
    { 126.72413793103451, -36.635402661514071 },
    { 137.58620689655174, -34.371379615206273 },
    { 143.79310344827587, -32.544386055695213 },
    { 145.34482758620689, -32 },
    { 146.89655172413794, -32 },
    { 148.44827586206898, -32.503155480861984 },
    { 150, -32.889129230889061 },
    { 151.55172413793102, -32.503155480861984 },
    { 153.10344827586206, -32 },
    { 154.65517241379311, -32 },
    { 156.20689655172413, -32.544386055695213 },
    { 162.41379310344826, -34.371379615206273 },
    { 176.37931034482756, -34.213607900318934 },
    { 180, -32.456516642889575 },
};

void WossUnitTest::testTransducerWriteSPL() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Transducer writeSPL..." << endl;

  const char *const fix_keys[] = {"RESON-TC1026", "ITT-SB31CT", "ITC-3001"};
  const char *const fix_contents[] = {TRANSDUCER_TEST_FIXTURE_RESON,
                                      TRANSDUCER_TEST_FIXTURE_ITT,
                                      TRANSDUCER_TEST_FIXTURE_ITC3001};

  auto loadFixtures = [&](TransducerHandler &th, vector<string> &paths) {
    for (int i = 0; i < 3; i++) {
      std::string p = makeFixturePath(fix_keys[i]);
      if (!writeFixtureFile(p, fix_contents[i]))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                            "writeSPL fixture write failed");
      paths.push_back(p);
      if (!th.importValueAscii(fix_keys[i], p))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                            "writeSPL fixture import failed");
    }
  };

  auto splRows = [](const Transducer &t, double step, double power) {
    std::ostringstream oss;
    t.writeSPL(oss, step, power);
    std::vector<std::pair<double, double>> rows;
    std::istringstream in(oss.str());
    while (true) {
      double key = 0.0;
      double value = 0.0;
      if (!(in >> key))
        break;
      if (!(in >> value))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                            "writeSPL output parse failed");
      rows.push_back(std::make_pair(key, value));
    }
    if (rows.empty())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "writeSPL output parse failed");
    return rows;
  };

  TransducerHandler th;
  vector<string> paths;
  loadFixtures(th, paths);

  auto tReson = th.getValue("RESON-TC1026");
  auto tItt = th.getValue("ITT-SB31CT");
  auto tItc = th.getValue("ITC-3001");

  // Case 1: RESON, step 1000, power 100
  {
    auto rows = splRows(*tReson, 1000.0, 100.0);
    if (rows.size() != 31)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL RESON row count mismatch");
    if (rows[0].first != 20000.0 || rows[30].first != 50000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL RESON grid bounds mismatch");
    for (size_t i = 0; i < rows.size(); i++)
      if (!transducerNearlyEqual(rows[i].second,
                                 tReson->getSPL(rows[i].first, 100.0),
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeSPL RESON per-row SPL mismatch");
  }

  // Case 2: ITT, step 2500, power 50
  {
    auto rows = splRows(*tItt, 2500.0, 50.0);
    if (rows.size() != 5)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL ITT row count mismatch");
    if (rows[0].first != 5000.0 || rows[4].first != 15000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL ITT grid bounds mismatch");
    for (size_t i = 0; i < rows.size(); i++)
      if (!transducerNearlyEqual(rows[i].second,
                                 tItt->getSPL(rows[i].first, 50.0),
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeSPL ITT per-row SPL mismatch");
  }

  // Case 3: ITC-3001, step 3000, power 1000
  {
    auto rows = splRows(*tItc, 3000.0, 1000.0);
    if (rows.size() != 7)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL ITC-3001 row count mismatch");
    if (rows[0].first != 8000.0 || rows[6].first != 26000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL ITC-3001 grid bounds mismatch");
    for (size_t i = 0; i < rows.size(); i++)
      if (!transducerNearlyEqual(rows[i].second,
                                 tItc->getSPL(rows[i].first, 1000.0),
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeSPL ITC-3001 per-row SPL mismatch");
  }

  // Case 4: clamp — RESON, step 1000, power 1e9 behaves as power 100
  {
    auto rows = splRows(*tReson, 1000.0, 1e9);
    if (rows.size() != 31)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL RESON clamp row count mismatch");
    for (size_t i = 0; i < rows.size(); i++)
      if (!transducerNearlyEqual(rows[i].second,
                                 tReson->getSPL(rows[i].first, 100.0),
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeSPL RESON clamp SPL mismatch");
  }

  // Case 5: single row — RESON, step 50000, power 100
  {
    auto rows = splRows(*tReson, 50000.0, 100.0);
    if (rows.size() != 1 || rows[0].first != 20000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeSPL RESON single row mismatch");
  }

  // Case 6: golden — RESON, step 1000, power 100
  {
    auto rows = splRows(*tReson, 1000.0, 100.0);
    size_t goldenRows = sizeof(TRANSDUCER_TEST_GOLDEN_RESON_SPL) /
                        sizeof(TRANSDUCER_TEST_GOLDEN_RESON_SPL[0]);
    bool goldenOk = (goldenRows > 0 && rows.size() == goldenRows);
    for (size_t i = 0; i < rows.size() && goldenOk; i++)
      if (!transducerNearlyEqual(rows[i].first,
                                 TRANSDUCER_TEST_GOLDEN_RESON_SPL[i][0],
                                 TRANSDUCER_TEST_REL_EPS) ||
          !transducerNearlyEqual(rows[i].second,
                                 TRANSDUCER_TEST_GOLDEN_RESON_SPL[i][1],
                                 TRANSDUCER_TEST_REL_EPS))
        goldenOk = false;
    if (!goldenOk)
    {
      // WossException::info is capped at 250 chars; print full actual vector
      std::cout << "GOLDEN_ACTUAL writeSPL " << printRows(rows) << std::endl;
      std::string msg = "writeSPL golden mismatch actual = " + printRows(rows);
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, msg.c_str());
    }
  }

  for (const auto &p : paths)
    cleanupFixtureFile(p);

  if (debug)
    cout << "Transducer writeSPL Tests Passed." << endl;
}

struct BeamSweepCase {
  int g;
  double theta;
  double phi;
  int rxKind;
  double ib;
  double vr;
  double hr;
  double m;
  double a;
};

void WossUnitTest::testTransducerWriteVertBeamPattern() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Transducer writeVertBeamPattern..." << endl;

  const char *const fix_keys[] = {"RESON-TC1026", "ITT-SB31CT", "ITC-3001"};
  const char *const fix_contents[] = {TRANSDUCER_TEST_FIXTURE_RESON,
                                      TRANSDUCER_TEST_FIXTURE_ITT,
                                      TRANSDUCER_TEST_FIXTURE_ITC3001};

  auto loadFixtures = [&](TransducerHandler &th, vector<string> &paths) {
    for (int i = 0; i < 3; i++) {
      std::string p = makeFixturePath(fix_keys[i]);
      if (!writeFixtureFile(p, fix_contents[i]))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                            "writeVertBeamPattern fixture write failed");
      paths.push_back(p);
      if (!th.importValueAscii(fix_keys[i], p))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_IO_ERROR,
                            "writeVertBeamPattern fixture import failed");
    }
  };

  auto mkTx = [](double thetaDeg, double phiDeg, double d) {
    return CoordZ(90.0 - thetaDeg, phiDeg, d);
  };
  auto rxH = [](const CoordZ &tx) {
    return CoordZ(tx.getLatitude(), tx.getLongitude() + 1.0, tx.getDepth());
  };
  auto rxV = [](const CoordZ &tx) {
    return CoordZ(tx.getLatitude(), tx.getLongitude(), tx.getDepth() - 1000.0);
  };
  auto rxO = [](const CoordZ &tx) {
    return CoordZ(tx.getLatitude() + 1.0, tx.getLongitude(),
                  tx.getDepth() + 50.0);
  };
  auto makeRx = [&](const CoordZ &tx, int rxKind) {
    if (rxKind == 1)
      return rxV(tx);
    if (rxKind == 2)
      return rxO(tx);
    return rxH(tx);
  };

  auto bpRows = [](const Transducer &t, const CoordZ &tx, const CoordZ &rx,
                   double ib, double vr, double hr, double m, double a,
                   std::string &text, bool *callOk = nullptr) {
    std::ostringstream oss;
    bool call_ok = t.writeVertBeamPattern(oss, tx, rx, ib, vr, hr, m, a);
    text = oss.str();
    if (callOk)
      *callOk = call_ok;
    if (!call_ok)
    {
      // Degenerate geometry guard  false must come with empty output
      if (!text.empty())
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                            "writeVertBeamPattern guard path broken");
      return std::vector<std::pair<double, double>>{};
    }
    bool ok = false;
    auto rows = parseBeamPatternRows(text, ok);
    if (!ok)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_BAD_FORMAT,
                          "writeVertBeamPattern output parse failed");
    return rows;
  };

  TransducerHandler th;
  vector<string> paths;
  loadFixtures(th, paths);

  auto tReson = th.getValue("RESON-TC1026");
  auto tItt = th.getValue("ITT-SB31CT");
  auto tItc = th.getValue("ITC-3001");

  // A. Analytic checks on an omnidirectional synthetic beam
  {
    Transducer omni;
    for (double angle = -180.0; angle <= 180.0; angle += 10.0)
      omni.beampattern_insert(angle, 1.0);

    // G1 is endfire-degenerate, so the analytic
    // omni cases run on the G4 geometry (T3 + rxO).
    CoordZ tx = mkTx(60.0, 90.0, 100.0);
    CoordZ rx = rxO(tx);

    std::string text;
    auto rows = bpRows(omni, tx, rx, 0.0, 0.0, 0.0, 1.0, 0.0, text);
    if (rows.size() < 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeVertBeamPattern omni empty ring");
    // dB-as-linear quirk: insert value 1.0 is stored,
    // read back via 10*log10(pow(10, 1.0/10)) == 1.0 - not 0.0 dB.
    for (size_t i = 0; i < rows.size(); i++)
      if (!transducerNearlyEqual(rows[i].second, 1.0,
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeVertBeamPattern omni 0 dB mismatch");

    // beampattern_multiply then beampattern_sum
    // on the populated map: gain' = mult*gain + add (dB-domain values). Omni pass-through
    // gain is 1.0 (dB-as-linear), so m=2 yields 2.0 on every row.
    rows = bpRows(omni, tx, rx, 0.0, 0.0, 0.0, 2.0, 0.0, text);
    for (size_t i = 0; i < rows.size(); i++)
      if (!transducerNearlyEqual(rows[i].second, 2.0,
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeVertBeamPattern omni mult gain mismatch");

    // a=-3 shifts the omni pass-through gain 1.0 to -2.0.
    rows = bpRows(omni, tx, rx, 0.0, 0.0, 0.0, 1.0, -3.0, text);
    for (size_t i = 0; i < rows.size(); i++)
      if (!transducerNearlyEqual(rows[i].second, -2.0,
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeVertBeamPattern omni add gain mismatch");

    // m=0 zeroes the gain, add is applied -> 2.0;
    // m=-1 sign-flips the pass-through 1.0 -> -1.0 (pure arithmetic, no warnings).
    auto rows_ref = bpRows(omni, tx, rx, 0.0, 0.0, 0.0, 1.0, 0.0, text);
    rows = bpRows(omni, tx, rx, 0.0, 0.0, 0.0, 0.0, 2.0, text);
    if (rows.size() != rows_ref.size())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeVertBeamPattern omni zero-mult row count mismatch");
    for (size_t i = 0; i < rows.size(); i++)
      if (rows[i].first != rows_ref[i].first ||
          !transducerNearlyEqual(rows[i].second, 2.0,
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeVertBeamPattern omni zero-mult gain mismatch");
    rows = bpRows(omni, tx, rx, 0.0, 0.0, 0.0, -1.0, 0.0, text);
    if (rows.size() != rows_ref.size())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeVertBeamPattern omni negative-mult row count mismatch");
    for (size_t i = 0; i < rows.size(); i++)
      if (rows[i].first != rows_ref[i].first ||
          !transducerNearlyEqual(rows[i].second, -rows_ref[i].second,
                                 TRANSDUCER_TEST_ABS_EPS))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "writeVertBeamPattern omni negative-mult gain mismatch");
  }

  const BeamSweepCase sweepCases[] = {
      {1, 90.0, 0.0, 0, 0.0, 0.0, 0.0, 1.0, 0.0},
      {2, 90.0, 0.0, 0, M_PI / 4.0, 0.0, 0.0, 1.0, 0.0},
      {3, 90.0, 0.0, 1, 0.0, 30.0, 0.0, 1.0, 0.0},
      {4, 90.0, 0.0, 2, M_PI / 2.0, -30.0, 45.0, 1.0, 0.0},
      {5, 30.0, 0.0, 0, 0.0, 0.0, -45.0, 1.0, 0.0},
      {6, 30.0, 0.0, 1, M_PI, 90.0, 0.0, 1.0, 0.0},
      {7, 90.0, 45.0, 0, -M_PI / 2.0, 0.0, 180.0, 1.0, 0.0},
      {8, 90.0, 45.0, 2, 0.0, 45.0, 90.0, 1.0, 0.0},
      {9, 60.0, 90.0, 0, M_PI / 2.0, 0.0, 0.0, 2.0, 0.0},
      {10, 60.0, 90.0, 1, 0.0, -45.0, -90.0, 1.0, 0.0},
      {11, 60.0, 90.0, 2, M_PI / 4.0, 60.0, 30.0, 0.5, 6.0},
      {12, 90.0, 0.0, 0, 0.0, 90.0, 0.0, 1.0, 0.0}
  };

  auto runSweepCase = [&](const Transducer &t, const char *key,
                          const BeamSweepCase &c) {
    CoordZ tx = mkTx(c.theta, c.phi, 100.0);
    CoordZ rx = makeRx(tx, c.rxKind);

    std::string text1;
    std::string text2;
    bool callOk1 = false;
    bool callOk2 = false;
    auto rows = bpRows(t, tx, rx, c.ib, c.vr, c.hr, c.m, c.a, text1, &callOk1);
    bpRows(t, tx, rx, c.ib, c.vr, c.hr, c.m, c.a, text2, &callOk2);
    std::string prefix =
        std::string("writeVertBeamPattern ") + key + " G" +
        std::to_string(c.g);

    // endfire cases (rx along tx boresight,
    // G1/G2/G3/G7/G12) have an undefined plane normal (NaN) - the guard must
    // return false with an empty stream; all other Gs must return true.
    const bool isEndfire = (c.g == 1 || c.g == 2 || c.g == 3 || c.g == 7 ||
                            c.g == 12);
    if (isEndfire)
    {
      if (callOk1 || !text1.empty() || callOk2 || !text2.empty())
      {
        std::string msg = prefix + " endfire case returned data";
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            msg.c_str());
      }
      if (debug)
        cout << prefix << " endfire guard ok" << endl;
      return;
    }
    if (!callOk1)
    {
      std::string msg = prefix + " returned false for non-endfire case";
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          msg.c_str());
    }

    if (rows.size() < 1)
    {
      std::string msg = prefix + " empty ring";
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          msg.c_str());
    }
    for (size_t i = 0; i < rows.size(); i++)
      if (rows[i].first < -180.0 || rows[i].first > 180.0)
      {
        std::string msg = prefix + " key domain violation";
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            msg.c_str());
      }
    for (size_t i = 0; i + 1 < rows.size(); i++)
      if (!(rows[i].first < rows[i + 1].first))
      {
        std::string msg = prefix + " keys not strictly ascending";
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            msg.c_str());
      }
    if (text1 != text2)
    {
      std::string msg = prefix + " non-deterministic output";
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          msg.c_str());
    }

    if (c.g == 9)
    {
      // rows(m) == m * rows(1)
      std::string text1;
      auto rows1 = bpRows(t, tx, rx, c.ib, c.vr, c.hr, 1.0, 0.0, text1);
      if (rows1.size() != rows.size())
      {
        std::string msg = prefix + " mult row count mismatch";
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            msg.c_str());
      }
      for (size_t i = 0; i < rows.size(); i++)
        if (rows[i].first != rows1[i].first ||
            !transducerNearlyEqual(rows[i].second, c.m * rows1[i].second,
                                   TRANSDUCER_TEST_REL_EPS))
        {
          std::string msg = prefix + " mult transform mismatch";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                              msg.c_str());
        }
    }

    if (c.g == 11)
    {
      // rows(m,a) == m * rows(1,0) + a
      std::string text1;
      auto rows1 = bpRows(t, tx, rx, c.ib, c.vr, c.hr, 1.0, 0.0, text1);
      if (rows1.size() != rows.size())
      {
        std::string msg = prefix + " transform row count mismatch";
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            msg.c_str());
      }
      for (size_t i = 0; i < rows.size(); i++)
        if (rows[i].first != rows1[i].first ||
            !transducerNearlyEqual(rows[i].second, c.m * rows1[i].second + c.a,
                                   TRANSDUCER_TEST_REL_EPS))
        {
          std::string msg = prefix + " transform mismatch";
          WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                              msg.c_str());
        }
    }

    if (debug)
      cout << "writeVertBeamPattern case G" << c.g << " ok for " << key
           << endl;
  };

  const char *toroidalKeys[] = {"RESON-TC1026", "ITT-SB31CT"};
  const Transducer *toroidalTx[] = {tReson.get(), tItt.get()};
  for (int f = 0; f < 2; f++)
    for (const auto &c : sweepCases)
      runSweepCase(*toroidalTx[f], toroidalKeys[f], c);

  const int conicalCaseIdx[] = {0, 2, 5, 8, 10, 11};
  for (int idx : conicalCaseIdx)
    runSweepCase(*tItc, "ITC-3001", sweepCases[idx]);

  // E. Guard path rx == tx is fully degenerate;
  // the guard must return false with an empty output stream.
  {
    Transducer omni;
    for (double angle = -180.0; angle <= 180.0; angle += 10.0)
      omni.beampattern_insert(angle, 1.0);
    CoordZ tx = mkTx(90.0, 0.0, 100.0);
    std::string text;
    bool callOk = true;
    auto rows = bpRows(omni, tx, tx, 0.0, 0.0, 0.0, 1.0, 0.0, text, &callOk);
    if (callOk || !text.empty() || !rows.empty())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "writeVertBeamPattern rx==tx guard failed");
    if (debug)
      cout << "writeVertBeamPattern rx==tx guard ok" << endl;
  }

  // D. Golden vectors for G4 on each fixture (Q8 amendment: G1 is endfire-
  // degenerate; G4 is the first non-degenerate sweep case)
  {
    const BeamSweepCase &gc = sweepCases[3];
    CoordZ tx = mkTx(gc.theta, gc.phi, 100.0);
    CoordZ rx = makeRx(tx, gc.rxKind);

    const Transducer *goldenTxs[] = {tReson.get(), tItt.get(), tItc.get()};
    const char *goldenKeys[] = {"RESON-TC1026", "ITT-SB31CT", "ITC-3001"};
    const double (*goldenVecs[])[2] = {TRANSDUCER_TEST_GOLDEN_RESON,
                                       TRANSDUCER_TEST_GOLDEN_ITT,
                                       TRANSDUCER_TEST_GOLDEN_ITC3001};
    const size_t goldenSizes[] = {
        sizeof(TRANSDUCER_TEST_GOLDEN_RESON) /
            sizeof(TRANSDUCER_TEST_GOLDEN_RESON[0]),
        sizeof(TRANSDUCER_TEST_GOLDEN_ITT) /
            sizeof(TRANSDUCER_TEST_GOLDEN_ITT[0]),
        sizeof(TRANSDUCER_TEST_GOLDEN_ITC3001) /
            sizeof(TRANSDUCER_TEST_GOLDEN_ITC3001[0])};

    std::vector<int> goldenFailed;
    for (int f = 0; f < 3; f++)
    {
      std::string text;
      auto rows = bpRows(*goldenTxs[f], tx, rx, gc.ib, gc.vr, gc.hr, gc.m,
                         gc.a, text);
      size_t goldenRows = goldenSizes[f];
      bool goldenOk = (goldenRows > 0 && rows.size() == goldenRows);
      for (size_t i = 0; i < rows.size() && goldenOk; i++)
        if (!transducerNearlyEqual(rows[i].first, goldenVecs[f][i][0],
                                   TRANSDUCER_TEST_REL_EPS) ||
            !transducerNearlyEqual(rows[i].second, goldenVecs[f][i][1],
                                   TRANSDUCER_TEST_REL_EPS))
          goldenOk = false;
      if (!goldenOk)
      {
        // WossException::info is capped at 250 chars; print full actual vector
        std::cout << "GOLDEN_ACTUAL writeVertBeamPattern " << goldenKeys[f]
                  << " " << printRows(rows) << std::endl;
        goldenFailed.push_back(f);
      }
    }
    if (!goldenFailed.empty())
    {
      std::string msg = std::string("writeVertBeamPattern golden mismatch ")
                        + goldenKeys[goldenFailed[0]];
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          msg.c_str());
    }
  }

  for (const auto &p : paths)
    cleanupFixtureFile(p);

  if (debug)
    cout << "writeVertBeamPattern Tests Passed." << endl;
}

void WossUnitTest::testLocation() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Location..." << endl;

  def_handler.setLocation(std::make_unique<Location>());

  // 1. Constructors
  auto loc1 = def_handler.createLocation(10.0, 20.0, 30.0, 0.1);

  if (loc1->getLatitude() != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location getLatitude mismatch");
  if (loc1->getLongitude() != 20.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location getLongitude mismatch");
  if (loc1->getDepth() != 30.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location getDepth mismatch");

  // 2. Factory
  auto loc_ptr = loc1->create(11.0, 21.0, 31.0);
  if (loc_ptr->getLatitude() != 11.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location create mismatch");

  // 3. Orientation
  loc1->setVerticalOrientation(45.0);
  if (loc1->getVerticalOrientation() != 45.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location getVerticalOrientation mismatch");

  loc1->setHorizontalOrientation(90.0);
  if (loc1->getHorizontalOrientation() != 90.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location getHorizontalOrientation mismatch");

  // 4. Equivalency
  CoordZ c1(10.0, 20.0, 30.0);
  if (!loc1->isEquivalentTo(c1))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location isEquivalentTo failed for equivalent coord");

  CoordZ c2(10.000001, 20.0, 30.0);
  // If we set dist=0.1 meters, 1e-6 degrees lat is ~0.11m. It might fail or
  // pass depending on precision. Let's test explicit fail
  CoordZ c_far(11.0, 20.0, 30.0);
  if (loc1->isEquivalentTo(c_far))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location isEquivalentTo passed for different coord");

  // 5. Constructor 2 (latitude, longitude, depth, dist) must initialize ALL
  // members
  Location loc( 10.0, 20.0, 30.0, 0.5 );

  if (loc.getVerticalOrientation() != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location ctor 2: vertical_orientation not initialized to 0.0");
  if (loc.getHorizontalOrientation() != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location ctor 2: horizontal_orientation not initialized to 0.0");
  if (loc.getBearing() != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Location ctor 2: bearing not initialized to 0.0");

  if (debug)
    cout << "Location Tests Passed." << endl;
}

void WossUnitTest::testArrDataAndReaders() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: ArrData & Readers..." << endl;

  // 1. ArrData
  ArrData data;
  data.initialize();
  if (data.Nsd != 0 || data.Nrd != 0 || data.frequency != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "ArrData initialization failed");

  // Setup dummy data for index test
  data.Nsd = 1;
  data.Nrd = 2; // depths: d0, d1
  data.Nrr = 2; // ranges: r0, r1
  // Flattened size: Nsd * Nrd * Nrr = 4
  // Let's allocate arrays to be safe if getIndex accesses them for values
  data.tx_depths = std::make_unique<float[]>(1);
  data.tx_depths[0] = 10.0;
  data.rx_depths = std::make_unique<float[]>(2);
  data.rx_depths[0] = 50.0;
  data.rx_depths[1] = 60.0;
  data.rx_ranges = std::make_unique<double[]>(2);
  data.rx_ranges[0] = 1000.0;
  data.rx_ranges[1] = 2000.0;

  // Check index logic (assuming we pass values that exist)
  int idx = data.getTimeArrIndex(10.0, 60.0, 2000.0);

  if (idx < 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_OUT_OF_RANGE_PARAM,
                        "ArrData getTimeArrIndex failed");

  // Nearest-cell quantization bias band (rx_depths {50,60}, N=2, spacing 10): the pre-fix divisor
  // (span/array_size) shifted the boundary toward the upper cell (query 53 -> 60 instead of 50)
  // and returned the out-of-range index 2 for [55, 60).
  {
    int idx = data.getIndex(53.0f, data.rx_depths.get(), 2);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ArrData::getIndex() 53.0 on {50,60} should be 0 (nearest), got " + std::to_string(idx)).c_str());

    idx = data.getIndex(57.0f, data.rx_depths.get(), 2);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ArrData::getIndex() 57.0 on {50,60} should be 1 (nearest; pre-fix returned the out-of-range 2), got " + std::to_string(idx)).c_str());

    idx = data.getIndex(55.0f, data.rx_depths.get(), 2);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ArrData::getIndex() midpoint 55.0 on {50,60} should be 1 (tie to upper), got " + std::to_string(idx)).c_str());

    // flat-index API consistency: depth 57 -> rx_depth index 1 -> flat offset 1*Nrr = 2
    idx = data.getTimeArrIndex(10.0, 57.0, 1000.0);
    if (idx != 2)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ArrData::getTimeArrIndex() depth 57.0 should encode rx_depth index 1 (flat 2), got " + std::to_string(idx)).c_str());
  }

  // 2. Readers (Instantiation)
  // Needs a Woss object
  BellhopWoss woss_dummy; // Default

  ArrAscResReader asc_reader(woss_dummy);
  // asc_reader.initialize() would try to read file from woss settings.

  ArrBinResReader bin_reader(woss_dummy);

  if (debug)
    cout << "ArrData & Readers Tests Passed." << endl;
}

void WossUnitTest::testArrData3D() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: ArrData3D..." << endl;

  // 1. ArrData3D default construction
  ArrData3D arr3d;
  if (arr3d.Nsd != 0 || arr3d.Nrd != 0 || arr3d.Nrr != 0 || arr3d.Ntheta != 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "ArrData3D default construction should have all counts at 0");
  if (arr3d.frequency != 0.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "ArrData3D default frequency should be 0.0");
  if (arr3d.tx_depths != nullptr || arr3d.theta != nullptr
      || arr3d.rx_depths != nullptr || arr3d.rx_ranges != nullptr
      || arr3d.arr_values != nullptr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "ArrData3D default pointers should be nullptr");

  // 2. ArrData3D::initialize()
  arr3d.Nsd = 3;
  arr3d.Nrd = 4;
  arr3d.Nrr = 5;
  arr3d.Ntheta = 6;
  arr3d.frequency = 1000.0f;
  arr3d.tx_depths = std::make_unique<float[]>(3);
  arr3d.tx_depths[0] = 10.0f;
  arr3d.theta = std::make_unique<double[]>(6);
  for (int i = 0; i < 6; ++i) arr3d.theta[i] = static_cast<float>(i * 30);
  arr3d.rx_depths = std::make_unique<float[]>(4);
  arr3d.rx_depths[0] = 50.0f;
  arr3d.rx_ranges = std::make_unique<double[]>(5);
  for (int i = 0; i < 5; ++i) arr3d.rx_ranges[i] = static_cast<float>((i + 1) * 1000);
  arr3d.arr_values = std::make_unique<TimeArr[]>(3 * 6 * 4 * 5);

  arr3d.initialize();
  if (arr3d.Nsd != 0 || arr3d.Nrd != 0 || arr3d.Nrr != 0 || arr3d.Ntheta != 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ArrData3D::initialize() should reset all counts to 0");
  if (arr3d.frequency != 0.0f)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ArrData3D::initialize() should reset frequency to 0.0");
  if (arr3d.tx_depths != nullptr || arr3d.theta != nullptr
      || arr3d.rx_depths != nullptr || arr3d.rx_ranges != nullptr
      || arr3d.arr_values != nullptr)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ArrData3D::initialize() should reset all pointers to nullptr");

  // 3. ArrData3D::getIndex() boundary checks
  {
    ArrData3D ad3;
    ad3.Ntheta = 3;
    ad3.theta = std::make_unique<double[]>(3);
    ad3.theta[0] = 0.0f;
    ad3.theta[1] = 90.0f;
    ad3.theta[2] = 180.0f;

    int idx = ad3.getIndex(-10.0f, ad3.theta.get(), 3);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getIndex() below first should return 0");

    idx = ad3.getIndex(0.0f, ad3.theta.get(), 3);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getIndex() at first should return 0");

    idx = ad3.getIndex(180.0f, ad3.theta.get(), 3);
    if (idx != 2)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getIndex() at last should return 2");

    idx = ad3.getIndex(200.0f, ad3.theta.get(), 3);
    if (idx != 2)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getIndex() above last should return 2");

    // Bias band + exact-interior-point checks on theta {0,90,180} (N=3, spacing 90): the pre-fix
    // divisor (span/3) misindexed the exact interior point 90 (-> 2 instead of 1) and returned
    // the out-of-range 3 for [150, 180).
    idx = ad3.getIndex(90.0f, ad3.theta.get(), 3);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ArrData3D::getIndex() exact interior point 90.0 should map to index 1 (pre-fix returned 2), got " + std::to_string(idx)).c_str());

    idx = ad3.getIndex(40.0f, ad3.theta.get(), 3);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ArrData3D::getIndex() 40.0 nearest 0 -> 0 (pre-fix returned 1), got " + std::to_string(idx)).c_str());

    idx = ad3.getIndex(100.0f, ad3.theta.get(), 3);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ArrData3D::getIndex() 100.0 nearest 90 -> 1 (pre-fix returned 2), got " + std::to_string(idx)).c_str());

    idx = ad3.getIndex(160.0f, ad3.theta.get(), 3);
    if (idx != 2)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ArrData3D::getIndex() 160.0 nearest 180 -> 2 (pre-fix returned the out-of-range 3), got " + std::to_string(idx)).c_str());

    ad3.Ntheta = 1;
    ad3.theta = std::make_unique<double[]>(1);
    ad3.theta[0] = 45.0f;
    idx = ad3.getIndex(0.0f, ad3.theta.get(), 1);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getIndex() single element should return 0");
    idx = ad3.getIndex(999.0f, ad3.theta.get(), 1);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getIndex() single element high should return 0");
  }

  // 4. ArrData3D::getTimeArrIndex() 4D index layout
  {
    ArrData3D ad3;
    ad3.Nsd = 2;
    ad3.Ntheta = 3;
    ad3.Nrd = 2;
    ad3.Nrr = 2;

    ad3.tx_depths = std::make_unique<float[]>(2);
    ad3.tx_depths[0] = 10.0f;
    ad3.tx_depths[1] = 20.0f;

    ad3.theta = std::make_unique<double[]>(3);
    ad3.theta[0] = 0.0f;
    ad3.theta[1] = 90.0f;
    ad3.theta[2] = 180.0f;

    ad3.rx_depths = std::make_unique<float[]>(2);
    ad3.rx_depths[0] = 50.0f;
    ad3.rx_depths[1] = 100.0f;

    ad3.rx_ranges = std::make_unique<double[]>(2);
    ad3.rx_ranges[0] = 1000.0f;
    ad3.rx_ranges[1] = 2000.0f;

    // All indices 0: expected 0
    int idx = ad3.getTimeArrIndex(10.0, 0.0, 50.0, 1000.0);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getTimeArrIndex() all-zero indices should be 0");

    // All indices 1: expected 1*3*2*2 + 1*2*2 + 1*2 + 1 = 19
    idx = ad3.getTimeArrIndex(20.0, 90.0, 100.0, 2000.0);
    if (idx != 19)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ArrData3D::getTimeArrIndex() all-1 indices expected 19, got " + std::to_string(idx)).c_str());

    int total_elements = ad3.Nsd * ad3.Ntheta * ad3.Nrd * ad3.Nrr;
    if (idx < 0 || idx >= total_elements)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D::getTimeArrIndex() index out of bounds");
  }

  // 5. ArrData3D realistic 3D grid
  {
    ArrData3D ad3;
    ad3.Nsd = 1;
    ad3.Ntheta = 4;
    ad3.Nrd = 3;
    ad3.Nrr = 5;
    ad3.frequency = 15000.0f;

    ad3.tx_depths = std::make_unique<float[]>(1);
    ad3.tx_depths[0] = 100.0f;

    ad3.theta = std::make_unique<double[]>(4);
    ad3.theta[0] = 0.0f;
    ad3.theta[1] = 90.0f;
    ad3.theta[2] = 180.0f;
    ad3.theta[3] = 270.0f;

    ad3.rx_depths = std::make_unique<float[]>(3);
    ad3.rx_depths[0] = 50.0f;
    ad3.rx_depths[1] = 100.0f;
    ad3.rx_depths[2] = 150.0f;

    ad3.rx_ranges = std::make_unique<double[]>(5);
    for (int i = 0; i < 5; ++i)
      ad3.rx_ranges[i] = static_cast<float>((i + 1) * 1000);

    int total = ad3.Nsd * ad3.Ntheta * ad3.Nrd * ad3.Nrr;
    ad3.arr_values = std::make_unique<TimeArr[]>(total);

    if (total != 60)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "ArrData3D realistic grid total should be 60");

    for (int t = 0; t < 4; ++t) {
      for (int d = 0; d < 3; ++d) {
        for (int r = 0; r < 5; ++r) {
          int idx = ad3.getTimeArrIndex(100.0, ad3.theta[t], ad3.rx_depths[d], ad3.rx_ranges[r]);
          if (idx < 0 || idx >= total)
            WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                                "ArrData3D realistic grid index out of bounds");
        }
      }
    }
  }

  if (debug)
    cout << "ArrData3D Tests Passed." << endl;
}

void WossUnitTest::testShdDataAndReaders() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: ShdData & Readers..." << endl;

  // 1. ShdData
  ShdData shd;
  shd.initialize();
  if (shd.Ntheta != 0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                        "ShdData initialization failed");

  shd.Ntheta = 1;
  shd.Nsd = 1;
  shd.Nrd = 1;
  shd.Nrr = 1;
  shd.tx_depths = std::make_unique<float[]>(1);
  shd.tx_depths[0] = 10.0;
  shd.rx_depths = std::make_unique<float[]>(1);
  shd.rx_depths[0] = 100.0;
  shd.rx_ranges = std::make_unique<float[]>(1);
  shd.rx_ranges[0] = 500.0;
  shd.theta = std::make_unique<float[]>(1);
  shd.theta[0] = 0.0;

  int idx = shd.getPressureIndex(10.0, 100.0, 500.0, 0.0);
  if (idx < 0)
    WOSS_EXCEPTION(WossErrorType::WOSS_ERROR_INVALID_PARAM);

  // 2. ShdData_v1
  ShdData_v1 shd_v1;
  shd_v1.initialize();

  // 1b. Nearest-cell quantization bias band (2-element grids): ShdData rx_depths {90,110}
  // (spacing 20), rx_ranges {400,600} (spacing 200).
  {
    shd.rx_depths = std::make_unique<float[]>(2);
    shd.rx_depths[0] = 90.0f;
    shd.rx_depths[1] = 110.0f;
    shd.rx_ranges = std::make_unique<float[]>(2);
    shd.rx_ranges[0] = 400.0f;
    shd.rx_ranges[1] = 600.0f;

    int idx = shd.getIndex(95.0f, shd.rx_depths.get(), 2);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData::getIndex() 95.0 on {90,110} should be 0 (nearest; pre-fix returned 1), got " + std::to_string(idx)).c_str());

    idx = shd.getIndex(105.0f, shd.rx_depths.get(), 2);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData::getIndex() 105.0 on {90,110} should be 1 (pre-fix returned the out-of-range 2), got " + std::to_string(idx)).c_str());

    idx = shd.getIndex(450.0f, shd.rx_ranges.get(), 2);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData::getIndex() 450 on {400,600} should be 0 (pre-fix returned 1), got " + std::to_string(idx)).c_str());

    idx = shd.getIndex(550.0f, shd.rx_ranges.get(), 2);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData::getIndex() 550 on {400,600} should be 1 (pre-fix returned the out-of-range 2), got " + std::to_string(idx)).c_str());
  }

  // 2b. ShdData_v1 both overloads on the same grids (float depths, double ranges).
  {
    shd_v1.rx_depths = std::make_unique<float[]>(2);
    shd_v1.rx_depths[0] = 90.0f;
    shd_v1.rx_depths[1] = 110.0f;
    shd_v1.rx_ranges = std::make_unique<double[]>(2);
    shd_v1.rx_ranges[0] = 400.0;
    shd_v1.rx_ranges[1] = 600.0;

    int idx = shd_v1.getIndex(95.0f, shd_v1.rx_depths.get(), 2);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData_v1::getIndex(float) 95.0 on {90,110} should be 0, got " + std::to_string(idx)).c_str());

    idx = shd_v1.getIndex(105.0f, shd_v1.rx_depths.get(), 2);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData_v1::getIndex(float) 105.0 on {90,110} should be 1, got " + std::to_string(idx)).c_str());

    idx = shd_v1.getIndex(450.0, shd_v1.rx_ranges.get(), 2);
    if (idx != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData_v1::getIndex(double) 450 on {400,600} should be 0, got " + std::to_string(idx)).c_str());

    idx = shd_v1.getIndex(550.0, shd_v1.rx_ranges.get(), 2);
    if (idx != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("ShdData_v1::getIndex(double) 550 on {400,600} should be 1, got " + std::to_string(idx)).c_str());
  }

  // 3. ShdResReader
  BellhopWoss woss_dummy;
  ShdResReader shd_reader(woss_dummy);

  if (debug)
    cout << "ShdData & Readers Tests Passed." << endl;
}

void WossUnitTest::testCustomDataContainer() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: CustomDataContainer..." << endl;

  // Re-setting prototypes to ensure valid factory behavior locally
  def_handler.setSSP(std::make_unique<SSP>());
  def_handler.setSediment(std::make_unique<Sediment>());
  def_handler.setAltimetry(std::make_unique<Altimetry>());
  def_handler.setPressure(std::make_unique<Pressure>());
  def_handler.setTimeArr(std::make_unique<TimeArr>());
  def_handler.setLocation(std::make_unique<Location>());

  // 1. CCBathymetry
  {
    if (debug)
      cout << "  Testing CCBathymetry (Value Type)..." << endl;

    WossDbManager::CCBathymetry bathyMap;

    // Insert
    Coord c1(0.0, 0.0);
    // Bearing 0, Range 1000m -> Depth 500m
    if (!bathyMap.insert(500.0, c1, 0.0, 1000.0))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCBathymetry insert failed");

    // Duplicate check
    if (bathyMap.insert(600.0, c1, 0.0, 1000.0))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCBathymetry duplicate insert check failed");

    // Get Exact
    auto val = bathyMap.get(c1, 0.0, 1000.0);
    if (!val || *val != 500.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCBathymetry get (exact) failed");

    // Replace
    bathyMap.replace(550.0, c1, 0.0, 1000.0);
    val = bathyMap.get(c1, 0.0, 1000.0);
    if (!val || *val != 550.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCBathymetry replace failed");

    // Nearest neighbor
    // Insert another point: Bearing 0, Range 2000m -> Depth 600m
    bathyMap.insert(600.0, c1, 0.0, 2000.0);

    // Query at Range 1400m.
    // Rx at Range 1400m, Bearing 0.
    Coord rx(0.0, 0.0);
    // Move Rx north by ~1400m.
    // 1 deg Lat ~= 111km. 1400m ~= 0.0126 deg.

    // Testing basic container operations first.
    // Erase
    bathyMap.erase(c1, 0.0, 1000.0);

    // Note: get() returns nearest neighbor, so removing 1000.0 might still make
    // get() return the value at 2000.0. To verify erase works, let's verify we
    // get the other value, or erase both and check for empty.
    val = bathyMap.get(c1, 0.0, 1000.0);
    if (val && *val == 550.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCBathymetry erase failed (value still 550.0)");

    if (!val || *val != 600.0) {
      // Expecting 600.0 (from range 2000.0) as nearest neighbor
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCBathymetry neighbor lookup after erase failed");
    }

    // Erase the second one
    bathyMap.erase(c1, 0.0, 2000.0);
    val = bathyMap.get(c1, 0.0, 1000.0);
    if (val)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCBathymetry erase (all) failed");
  }

  // 2. CCSediment (Shared Ptr Type)
  {
    if (debug)
      cout << "  Testing CCSediment (Pointer Type)..." << endl;

    WossDbManager::CCSediment sedMap;

    std::shared_ptr<woss::Sediment> s1 =
        def_handler.createSediment("Sand", 1650.0, 0.0, 1.9, 0.8, 0.0, 10.0);

    Coord c1(10.0, 10.0);

    if (!sedMap.insert(s1, c1, 1.57, 500.0))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCSediment insert failed");

    auto ret = sedMap.get(c1, 1.57, 500.0);
    if (!ret || !(*ret) || (*ret)->getType() != "Sand")
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCSediment get failed");

    // Replace with different pointer
    std::shared_ptr<woss::Sediment> s2 =
        def_handler.createSediment("Clay", 1500.0, 0.0, 1.5, 0.2, 0.0, 5.0);

    sedMap.replace(s2, c1, 1.57, 500.0);

    ret = sedMap.get(c1, 1.57, 500.0);
    if (!ret || !(*ret) || (*ret)->getType() != "Clay")
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCSediment replace failed");
  }

  // 3. CCAltimetry
  {
    if (debug)
      cout << "  Testing CCAltimetry..." << endl;
    WossDbManager::CCAltimetry altMap;
    std::shared_ptr<woss::Altimetry> a1 = def_handler.createAltimetry();

    a1->insertValue(0.0, 5.0);

    Coord c1(20.0, 20.0);
    altMap.insert(a1, c1, 0.0, 0.0);

    auto ret = altMap.get(c1, 0.0, 0.0);

    if (!ret || !(*ret) || (*ret)->getMaxAltimetryValue() != 5.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCAltimetry get failed");
  }

  // 4. CCSSP (Time Container)
  {
    if (debug)
      cout << "  Testing CCSSP (Time Container)..." << endl;
    WossDbManager::CCSSP sspMap;

    std::shared_ptr<woss::SSP> ssp1 = def_handler.createSSP();
    ssp1->insertValue(0.0, 1480.0); // Simple isovelocity

    std::shared_ptr<woss::SSP> ssp2 = def_handler.createSSP();
    ssp2->insertValue(0.0, 1520.0);

    Coord c1(30.0, 30.0);
    Time t1(1, 1, 2025, 10, 0, 0);
    Time t2(1, 1, 2025, 11, 0, 0); // 1 hour later

    // Insert at t1
    sspMap.insert(ssp1, c1, 0.0, 100.0, t1);
    // Insert at t2
    sspMap.insert(ssp2, c1, 0.0, 100.0, t2);

    // Get exact t1
    auto ret1 = sspMap.get(c1, 0.0, 100.0, t1);
    if (!ret1 || !(*ret1) ||
        std::abs((*ret1)->findValue(0.0)->second - 1480.0) > 1e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCSSP get (exact t1) failed");

    // Note: get(t2) might wrap around to t1 in CustomDataTimeContainer due to
    // cyclic logic, so we skip verifying t2 returns 1520.0 explicitly. Instead
    // we verify that t2 is present/used by checking interpolation at t_mid.

    // Get interpolated time (t_mid = 10:30)
    Time t_mid(1, 1, 2025, 10, 30, 0);

    // The Container's calculateData logic interpolates linearly if Data is
    // clonable and supports arithmetic. SSP supports * double and + SSP. 1480 *
    // 0.5 + 1520 * 0.5 = 740 + 760 = 1500.
    auto ret_mid = sspMap.get(c1, 0.0, 100.0, t_mid);
    if (!ret_mid || !(*ret_mid))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCSSP get (interpolated) failed to return object");

    double val_mid = (*ret_mid)->findValue(0.0)->second;
    if (std::abs(val_mid - 1500.0) > 1.0) // Allow small floating point margin
    {
      if (debug)
        cout << "Interpolated value: " << val_mid << " Expected: 1500.0"
             << endl;
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "CCSSP get (interpolated) value mismatch");
    }
  }

  // 5. BUG-4 regression: two-candidate nearest-bearing scan (Time container).
  //    Two profiles at bearings 0.0 and pi/2 from the same tx; a query at
  //    bearing ~1e-7 must resolve profile A (1500), not profile B (1400).
  {
    Coord tx_bug4(42.59, 10.125);

    std::shared_ptr<woss::SSP> ssp_a = def_handler.createSSP();
    ssp_a->insertValue(0.0, 1500.0);
    std::shared_ptr<woss::SSP> ssp_b = def_handler.createSSP();
    ssp_b->insertValue(0.0, 1400.0);

    if (!woss_db_manager->setCustomSSP(*ssp_a, tx_bug4, 0.0,
                                       WossDbManager::CCSSP::DB_CDATA_ALL_INNER_KEYS,
                                       WossDbManager::CCSSP::DB_CDATA_ALL_TIME_KEYS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossDbManager setCustomSSP (BUG-4 profile A) failed");
    if (!woss_db_manager->setCustomSSP(*ssp_b, tx_bug4, M_PI / 2.0,
                                       WossDbManager::CCSSP::DB_CDATA_ALL_INNER_KEYS,
                                       WossDbManager::CCSSP::DB_CDATA_ALL_TIME_KEYS))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossDbManager setCustomSSP (BUG-4 profile B) failed");

    Coord rx_eps = Coord::getCoordFromBearing(tx_bug4, 1e-7, 1000.0);
    auto ssp_ret = woss_db_manager->getSSP(tx_bug4, rx_eps, Time());

    if (ssp_ret == nullptr)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossDbManager getSSP (BUG-4) returned null");
    auto val_it = ssp_ret->findValue(0.0);
    if (val_it == ssp_ret->end() || std::abs(val_it->second - 1500.0) > 1e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossDbManager custom-SSP nearest-bearing resolution mismatch (BUG-4)");

    // Cleanup: keep the shared manager state pristine for the other tests
    woss_db_manager->eraseCustomSSP(tx_bug4, 0.0,
                                    WossDbManager::CCSSP::DB_CDATA_ALL_INNER_KEYS,
                                    WossDbManager::CCSSP::DB_CDATA_ALL_TIME_KEYS);
    woss_db_manager->eraseCustomSSP(tx_bug4, M_PI / 2.0,
                                    WossDbManager::CCSSP::DB_CDATA_ALL_INNER_KEYS,
                                    WossDbManager::CCSSP::DB_CDATA_ALL_TIME_KEYS);
  }

  if (debug)
    cout << "CustomDataContainer Tests Passed." << endl;
}

void WossUnitTest::testResPressureDb() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: ResPressureDb (Txt & Bin)..." << endl;

  def_handler.setPressure(std::make_unique<Pressure>());

  // 1. Txt DB Creator & Db
  res_db_creator_press_txt->setDbPathName("test_pressure.txt");
  res_db_creator_press_txt->setSpaceSampling(0.5);

  // Create DB (factory)
  auto db = res_db_creator_press_txt->createWossDb();
  if (!db)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResPressureTxtDb creation failed");

  // Cast to WossResPressDb to use interface
  auto pressDb = dynamic_cast<WossResPressDb *>(db.get());
  if (!pressDb)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResPressureTxtDb cast failed");

  CoordZ tx(0, 0, 0);
  CoordZ rx(1, 1, 100);
  Time t(1, 1, 2025, 0, 0, 0);

  auto p = def_handler.createPressure(1.0, 2.0);

  // Insert
  pressDb->insertValue(tx, rx, 1000.0, t, *p);

  // Get
  auto p_ret = pressDb->getValue(tx, rx, 1000.0, t);
  if (!p_ret || p_ret->real() != 1.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResPressureTxtDb getValue failed");

  // 2. Bin DB Creator & Db
  res_db_creator_press_bin->setDbPathName("test_pressure.bin");
  auto binDb = res_db_creator_press_bin->createWossDb();
  if (!binDb)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResPressureBinDb creation failed");

  auto pressBinDb = dynamic_cast<WossResPressDb *>(binDb.get());
  if (!pressBinDb)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResPressureBinDb cast failed");

  pressBinDb->insertValue(tx, rx, 1000.0, t, *p);
  auto p_bin_ret = pressBinDb->getValue(tx, rx, 1000.0, t);
  if (!p_bin_ret || p_bin_ret->real() != 1.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResPressureBinDb getValue failed");

  if (debug)
    cout << "ResPressureDb Tests Passed." << endl;
}

void WossUnitTest::testResTimeArrDb() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: ResTimeArrDb (Txt & Bin)..." << endl;

  def_handler.setTimeArr(std::make_unique<TimeArr>());

  // 1. Txt
  res_db_creator_time_arr_txt->setDbPathName("test_timearr.txt");
  auto db = res_db_creator_time_arr_txt->createWossDb();
  auto taDb = dynamic_cast<WossResTimeArrDb *>(db.get());
  if (!taDb)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Failed to create WossResTimeArrDb from TxtCreator");

  CoordZ tx(0, 0, 0);
  CoordZ rx(1, 1, 100);
  Time t(1, 1, 2025, 0, 0, 0);

  auto ta = def_handler.createTimeArr();
  ta->insertValue(0.1, Pressure(1.0, 0.0));

  taDb->insertValue(tx, rx, 1000.0, t, *ta);
  auto ta_ret = taDb->getValue(tx, rx, 1000.0, t);
  if (!ta_ret || ta_ret->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResTimeArrTxtDb getValue failed");

  // 2. Bin
  res_db_creator_time_arr_bin->setDbPathName("test_timearr.bin");
  auto binDb = res_db_creator_time_arr_bin->createWossDb();
  auto taBinDb = dynamic_cast<WossResTimeArrDb *>(binDb.get());
  if (!taBinDb)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResTimeArrBinDb creation/cast failed");

  taBinDb->insertValue(tx, rx, 1000.0, t, *ta);
  auto ta_bin_ret = taBinDb->getValue(tx, rx, 1000.0, t);
  if (!ta_bin_ret || ta_bin_ret->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ResTimeArrBinDb getValue failed");

  if (debug)
    cout << "ResTimeArrDb Tests Passed." << endl;
}

void WossUnitTest::testWossDbManager() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: WossDbManager..." << endl;

  // Re-setting prototypes to ensure valid factory behavior locally
  def_handler.setSSP(std::make_unique<SSP>());
  def_handler.setSediment(std::make_unique<Sediment>());
  def_handler.setAltimetry(std::make_unique<Altimetry>());
  def_handler.setPressure(std::make_unique<Pressure>());
  def_handler.setTimeArr(std::make_unique<TimeArr>());

  // 1. Custom Altimetry
  Coord tx(0, 0);
  double bear = 0.0;
  double range = 1000.0;

  auto alt = def_handler.createAltimetry();
  alt->insertValue(0.0, 10.0);

  // Set
  if (!woss_db_manager->setCustomAltimetry(*alt, tx, bear, range))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossDbManager setCustomAltimetry failed");

  // Get
  auto altPtr = woss_db_manager->getCustomAltimetry(tx, bear, range);
  if (!altPtr || altPtr->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossDbManager getCustomAltimetry failed");

  // Erase
  woss_db_manager->eraseCustomAltimetry(tx, bear, range);
  auto altGone = woss_db_manager->getCustomAltimetry(tx, bear, range);
  if (altGone && altGone->size() > 0) // createNotValid() returns empty map
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossDbManager eraseCustomAltimetry failed");

  // 2. Custom Sediment
  auto sed =
      def_handler.createSediment("Sand", 1650.0, 0.0, 1.9, 0.8, 0.0, 10.0);

  woss_db_manager->setCustomSediment(*sed, tx, bear, range);
  auto sedPtr = woss_db_manager->getCustomSediment(tx, bear, range);
  if (!sedPtr || sedPtr->getType() != "Sand")
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossDbManager CustomSediment mismatch");

  // 3. Custom SSP
  Time t(1, 1, 2025, 0, 0, 0);
  auto ssp = def_handler.createSSP();
  ssp->insertValue(0.0, 1500.0);
  woss_db_manager->setCustomSSP(*ssp, tx, bear, range, t);
  auto sspPtr = woss_db_manager->getCustomSSP(tx, bear, range, t);
  if (!sspPtr || sspPtr->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossDbManager CustomSSP mismatch");

  // 4. Custom Bathymetry
  Bathymetry bathy = 500.0;
  woss_db_manager->setCustomBathymetry(bathy, tx, bear, range);
  Bathymetry bVal = woss_db_manager->getCustomBathymetry(tx, bear, range);
  if (std::abs(bVal - 500.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "WossDbManager CustomBathymetry mismatch");

  // 5. BUG-14 regression: custom bathymetry miss returns the HUGE_VAL sentinel
  {
    // Empty the custom bathymetry map first (section 4 stored one entry at (0,0)):
    // the container resolves nearest-neighbor, so a "miss" requires an empty map.
    woss_db_manager->eraseCustomBathymetry(tx, bear, range);

    Coord tx_b(42.6, 10.1);
    Bathymetry bMiss = woss_db_manager->getCustomBathymetry(tx_b, 0.5, 100.0);
    if (std::abs(bMiss - HUGE_VAL) > 1e-9)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossDbManager getCustomBathymetry miss sentinel mismatch");

    Bathymetry bSet = 250.0;
    woss_db_manager->setCustomBathymetry(bSet, tx_b, 0.5, 100.0);
    Bathymetry bHit = woss_db_manager->getCustomBathymetry(tx_b, 0.5, 100.0);
    if (std::abs(bHit - 250.0) > 1e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossDbManager getCustomBathymetry hit mismatch");
  }

  if (debug)
    cout << "WossDbManager Tests Passed." << endl;
}

void WossUnitTest::testAltimetryScalarMap() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: Altimetry scalar map (circle-symmetric)..." << endl;

  def_handler.setAltimetry(std::make_unique<Altimetry>());

  // Isolated DB instance so the legacy path starts with empty custom maps.
  auto db = std::make_shared<WossDbManager>();

  // Generator (cave) P0 and the all-bearings sentinel (-190.0).
  CoordZ p0(0.0, 0.0, 0.0);
  const double all_bearings = WossDbManager::CCAltimetryVal::DB_CDATA_ALL_MEDIUM_KEYS;

  // rx is placed at great-circle distance D due north of P0.
  const double D = 3000.0;
  CoordZ rx(Coord::getCoordFromBearing(p0, 0.0, D));

  // --- Legacy path: empty scalar map must yield a not-valid Altimetry ---
  {
    auto profile = db->getAltimetry(p0, rx, 4);
    if (profile && profile->isValid())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Scalar path: empty ccaltimetry_values_map should yield a not-valid Altimetry");
  }

  // --- Populate the circle-symmetric scalar map at P0, bearing -190.0 ---
  // altitude grows with distance from P0; a negative (above-water) value is also stored.
  db->setCustomAltimetryVal(10.0, p0, all_bearings, 0.0);
  db->setCustomAltimetryVal(20.0, p0, all_bearings, 1000.0);
  db->setCustomAltimetryVal(30.0, p0, all_bearings, 2000.0);
  db->setCustomAltimetryVal(40.0, p0, all_bearings, 3000.0);
  db->setCustomAltimetryVal(-5.0, p0, all_bearings, 500.0); // above water

  // --- Round-trip via getCustomAltimetryVal (negative alt accepted) ---
  if (std::abs(db->getCustomAltimetryVal(p0, all_bearings, 0.0) - 10.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "scalar getCustomAltimetryVal (range 0) mismatch");
  if (std::abs(db->getCustomAltimetryVal(p0, all_bearings, 500.0) + 5.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "scalar getCustomAltimetryVal (negative alt) mismatch");
  if (std::abs(db->getCustomAltimetryVal(p0, all_bearings, 1000.0) - 20.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "scalar getCustomAltimetryVal (range 1000) mismatch");
  if (std::abs(db->getCustomAltimetryVal(p0, all_bearings, 2000.0) - 30.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "scalar getCustomAltimetryVal (range 2000) mismatch");
  if (std::abs(db->getCustomAltimetryVal(p0, all_bearings, 3000.0) - 40.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "scalar getCustomAltimetryVal (range 3000) mismatch");

  // --- Erase via eraseCustomAltimetryVal ---
  // The scalar get performs a lower_bound lookup over the range axis, so it returns the value at
  // the smallest range >= the requested range. Erasing range 1000.0 therefore makes
  // getCustomAltimetryVal(p0, all_bearings, 1000.0) resolve to the next stored range (2000.0 -> 30.0)
  // instead of the erased value (20.0); that resolution is what verifies the erase took effect.
  db->eraseCustomAltimetryVal(p0, all_bearings, 1000.0);
  if (std::abs(db->getCustomAltimetryVal(p0, all_bearings, 1000.0) - 30.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "scalar eraseCustomAltimetryVal did not remove the value");

  // --- Resolution via getAltimetry(tx, rx, N): radial profile folded onto the beam axis ---
  const int range_steps = 4;
  auto profile = db->getAltimetry(p0, rx, range_steps);
  if (!profile || !profile->isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Scalar path: getAltimetry(tx, rx, range_steps) should yield a valid Altimetry");
  if (profile->size() != (range_steps + 1))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Scalar path: getAltimetry should yield range_steps + 1 entries");

  // Beam positions map to distances [D, D/2, 0, D/2, D] from P0, so the resolved
  // altitude pattern is symmetric: [40, 30, 10, 30, 40] with a strictly increasing range axis.
  const double expected[5] = {40.0, 30.0, 10.0, 30.0, 40.0};
  double prev_range = -1.0e300;
  int idx = 0;
  for (auto it = profile->begin(); it != profile->end(); ++it, ++idx) {
    if (it->first.getValue() <= prev_range)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Scalar path: getAltimetry range axis is not strictly increasing");
    prev_range = it->first.getValue();
    if (idx >= 5 || std::abs(it->second - expected[idx]) > 1e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "Scalar path: getAltimetry resolved altitude mismatch");
  }
  if (idx != 5)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Scalar path: getAltimetry entry count mismatch");

  // The transmitter (range 0) resolves to the distance-from-P0 = 0 value.
  auto it_tx = profile->findValue(0.0);
  if (it_tx == profile->end() || it_tx->second != 10.0)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "Scalar path: getAltimetry tx (range 0) altitude mismatch");

  if (debug)
    cout << "Altimetry scalar map Tests Passed." << endl;
}

void WossUnitTest::testCustomSSPRangeTokens() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    std::cout << "Test: Custom SSP range tokens..." << std::endl;

  const double lat = 42.59;
  const double lon = 10.125;
  const CoordZ p0(lat, lon, 0.0);

  const double all_bearings = WossDbManager::CCSSP::DB_CDATA_ALL_MEDIUM_KEYS;
  const double all_ranges = WossDbManager::CCSSP::DB_CDATA_ALL_INNER_KEYS;
  const woss::Time probe_time(1, 1, 2025, 0, 0, 0);

  // rx at great-circle distance d [m] due north of p0, depth 0.0 [m].
  auto north = [&](double d) -> CoordZ { return CoordZ(Coord::getCoordFromBearing(p0, 0.0, d), 0.0); };

  // Every SSP used here has exactly one row (depth 0.0 [m]) with the expected sound speed [m/s].
  auto ssp_at = [&](const char* tag, std::unique_ptr<woss::SSP> p, double expect) {
    if (!p || p->size() != 1 || std::abs(p->begin()->second - expect) > 1e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, tag);
  };

  auto db1 = std::make_shared<WossDbManager>();

  // --- 1. Explicit range keys round-trip (API) ---
  auto ssp1600 = def_handler.createSSP();
  ssp1600->insertValue(0.0, 1600.0);
  db1->setCustomSSP(*ssp1600, p0, all_bearings, 150.0);

  auto ssp1400 = def_handler.createSSP();
  ssp1400->insertValue(0.0, 1400.0);
  db1->setCustomSSP(*ssp1400, p0, all_bearings, -25.0);

  ssp_at("ssp range tokens: explicit key 150 lookup failed", db1->getCustomSSP(p0, all_bearings, 150.0), 1600.0);
  ssp_at("ssp range tokens: negative key -25 round-trip failed", db1->getCustomSSP(p0, all_bearings, -25.0), 1400.0);

  // --- 2. (tx, rx) resolution among explicit keys ---
  ssp_at("ssp range tokens: (tx,rx) explicit key 150 failed", db1->getSSP(p0, north(150.0), probe_time), 1600.0);
  ssp_at("ssp range tokens: (tx,rx) negative key -25 failed", db1->getSSP(p0, north(25.0), probe_time), 1400.0);

  // --- 3. A wildcard-only group is match-all ---
  auto db2 = std::make_shared<WossDbManager>();

  auto ssp1500 = def_handler.createSSP();
  ssp1500->insertValue(0.0, 1500.0);
  db2->setCustomSSP(*ssp1500, p0, all_bearings, all_ranges);

  ssp_at("ssp range tokens: wildcard-only (tx,rx) failed", db2->getSSP(p0, north(500.0), probe_time), 1500.0);
  ssp_at("ssp range tokens: wildcard-only (tx,rx) far query failed", db2->getSSP(p0, north(1000.0), probe_time), 1500.0);
  ssp_at("ssp range tokens: exact-key wildcard failed", db2->getCustomSSP(p0, all_bearings, all_ranges), 1500.0);

  // --- 4. A wildcard row in a mixed group does not mask the explicit keys ---
  db1->setCustomSSP(*ssp1500, p0, all_bearings, all_ranges);

  ssp_at("ssp range tokens: wildcard masks explicit key (tx,rx)", db1->getSSP(p0, north(25.0), probe_time), 1400.0);
  ssp_at("ssp range tokens: wildcard masks explicit key 150 (tx,rx)", db1->getSSP(p0, north(150.0), probe_time), 1600.0);
  ssp_at("ssp range tokens: wildcard masks explicit key 150 (exact)", db1->getCustomSSP(p0, all_bearings, 150.0), 1600.0);

  // --- 5. Importer round-trip (all-ranges token / 150.0 / -25.0) ---
  const char* tokens_file = "/tmp/woss_unit_ssp_range_tokens.txt";
  {
    std::ofstream tokens_out(tokens_file);
    tokens_out << "SSP\n"
               << "42.59\n"
               << "10.125\n"
               << "* 0.0 1500.0\n"
               << "150.0 0.0 1600.0\n"
               << "-25.0 0.0 1400.0\n";
  }

  auto db3 = std::make_shared<WossDbManager>();
  if (!db3->importCustomSSP(tokens_file))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "ssp range tokens: importCustomSSP failed");

  ssp_at("ssp range tokens: importer negative key (tx,rx) failed", db3->getSSP(p0, north(25.0), probe_time), 1400.0);
  ssp_at("ssp range tokens: importer key 150 (tx,rx) failed", db3->getSSP(p0, north(150.0), probe_time), 1600.0);
  ssp_at("ssp range tokens: imported all-keys group must resolve via the exact-key head",
         db3->getCustomSSP(p0, all_bearings, 150.0), 1500.0);
  std::remove(tokens_file);

  // --- 6. Fatal token, and no phantom all-ranges profile left behind at EOF ---
  const char* bad_file = "/tmp/woss_unit_ssp_bad.txt";
  {
    std::ofstream bad_out(bad_file);
    bad_out << "SSP\n"
            << "42.59\n"
            << "10.125\n"
            << "abc 0.0 1500.0\n";
  }

  auto db4 = std::make_shared<WossDbManager>();
  if (db4->importCustomSSP(bad_file))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp range tokens: non-numeric range token must abort the import");

  const char* explicit_file = "/tmp/woss_unit_ssp_explicit.txt";
  {
    std::ofstream explicit_out(explicit_file);
    explicit_out << "SSP\n"
                 << "42.59\n"
                 << "10.125\n"
                 << "150.0 0.0 1600.0\n"
                 << "300.0 0.0 1700.0\n";
  }

  auto db5 = std::make_shared<WossDbManager>();
  if (!db5->importCustomSSP(explicit_file))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "ssp range tokens: explicit-only importCustomSSP failed");

  auto phantom = db5->getCustomSSP(p0, all_bearings, all_ranges);
  if (!phantom || !phantom->empty())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp range tokens: phantom all-ranges profile imported at EOF");

  std::remove(bad_file);
  std::remove(explicit_file);

  std::cout << "Custom SSP range tokens Tests Passed." << std::endl;
}

void WossUnitTest::testWossCreatorContainer() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug) {
    cout << "Test: WossCreatorContainer..." << endl;
  }

  // Setup SDefHandler Location prototype
  def_handler.setLocation(std::make_unique<Location>());

  // Prepare test coordinates and locations
  CoordZ tx_coord(45.0, 12.0, 10.0);
  CoordZ rx_coord(45.1, 12.1, 100.0);
  CoordZ other_tx_coord(45.2, 12.2, 20.0);
  CoordZ other_rx_coord(45.3, 12.3, 200.0);

  std::shared_ptr<Location> tx_loc = def_handler.createLocation(tx_coord);
  std::shared_ptr<Location> rx_loc = def_handler.createLocation(rx_coord);
  std::shared_ptr<Location> other_tx_loc = def_handler.createLocation(other_tx_coord);
  std::shared_ptr<Location> other_rx_loc = def_handler.createLocation(other_rx_coord);

  // Set custom orientations on tx_loc
  tx_loc->setVerticalOrientation(10.0);
  tx_loc->setHorizontalOrientation(20.0);

  // ----------------------------------------------------
  // Test 1: BellhopCreator::CCAngles (aliases WossCreatorContainer< CustomAngles >)
  // ----------------------------------------------------
  {
    BellhopCreator::CCAngles container;
    container.setDebug(true);
    if (!container.isEmpty() || container.size() != 0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE, "CCAngles container initial state check failed");
    }

    CustomAngles angles(1.2, 3.4);
    
    // Test insert with std::shared_ptr<Location>
    if (!container.insert(angles, tx_loc, rx_loc)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles insert location failed");
    }
    if (container.isEmpty() || container.size() != 1) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE, "CCAngles container state after insert failed");
    }

    // Test insert duplicate
    if (container.insert(angles, tx_loc, rx_loc)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles insert duplicate location should fail");
    }

    // Test get with std::shared_ptr<Location>
    CustomAngles ret_angles = container.get(tx_loc, rx_loc);
    if (ret_angles.min_angle != 1.2 || ret_angles.max_angle != 3.4) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles get location value mismatch");
    }

    // Test get with non-existing location should return default constructed CustomAngles
    CustomAngles default_angles = container.get(other_tx_loc, other_rx_loc);
    if (default_angles.min_angle != 0.0 || default_angles.max_angle != 0.0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles get non-existing location should return default constructed value");
    }

    // Test replace with std::shared_ptr<Location>
    CustomAngles new_angles(5.6, 7.8);
    container.replace(new_angles, tx_loc, rx_loc);
    ret_angles = container.get(tx_loc, rx_loc);
    if (ret_angles.min_angle != 5.6 || ret_angles.max_angle != 7.8) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles replace location value mismatch");
    }

    // Test insert with CoordZ (uses SDefHandler location creation under the hood)
    CustomAngles coord_angles(11.1, 22.2);
    if (!container.insert(coord_angles, other_tx_coord, other_rx_coord)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles insert CoordZ failed");
    }
    CustomAngles ret_coord_angles = container.get(other_tx_coord, other_rx_coord);
    if (ret_coord_angles.min_angle != 11.1 || ret_coord_angles.max_angle != 22.2) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles get CoordZ value mismatch");
    }

    // Test replace with CoordZ
    CustomAngles new_coord_angles(33.3, 44.4);
    container.replace(new_coord_angles, other_tx_coord, other_rx_coord);
    ret_coord_angles = container.get(other_tx_coord, other_rx_coord);
    if (ret_coord_angles.min_angle != 33.3 || ret_coord_angles.max_angle != 44.4) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles replace CoordZ value mismatch");
    }

    // Test get CoordZ falls back to ALL_COORDZ when specific coordinate is not found
    CustomAngles all_coord_angles(99.9, 99.9);
    container.replace(all_coord_angles, WossCreatorContainer<CustomAngles>::ALL_COORDZ, WossCreatorContainer<CustomAngles>::ALL_COORDZ);
    CoordZ unknown_tx(10.0, 10.0, 10.0);
    CoordZ unknown_rx(20.0, 20.0, 20.0);
    ret_coord_angles = container.get(unknown_tx, unknown_rx);
    if (ret_coord_angles.min_angle != 99.9 || ret_coord_angles.max_angle != 99.9) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles get CoordZ fallback to ALL_COORDZ failed");
    }

    // Test erase with std::shared_ptr<Location>
    container.erase(tx_loc, rx_loc);
    container.erase(WossCreatorContainer<CustomAngles>::ALL_LOCATIONS, WossCreatorContainer<CustomAngles>::ALL_LOCATIONS);
    ret_angles = container.get(tx_loc, rx_loc);
    if (ret_angles.min_angle != 0.0 || ret_angles.max_angle != 0.0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles erase location failed to remove entry");
    }

    // Test erase with CoordZ
    container.erase(other_tx_coord, other_rx_coord);
    ret_coord_angles = container.get(other_tx_coord, other_rx_coord);
    if (ret_coord_angles.min_angle != 0.0 || ret_coord_angles.max_angle != 0.0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCAngles erase CoordZ failed to remove entry");
    }

    // Test clear
    container.clear();
    if (!container.isEmpty() || container.size() != 0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE, "CCAngles clear failed");
    }
  }

  // ----------------------------------------------------
  // Test 2: BellhopCreator::CCTransducer (aliases WossCreatorContainer< CustomTransducer >)
  // ----------------------------------------------------
  {
    BellhopCreator::CCTransducer container;
    container.setDebug(true);

    CustomTransducer transducer("XMIT", 0.0, 5.0, 15.0, 2.0, -1.0);
    
    // Insert with locations
    if (!container.insert(transducer, tx_loc, rx_loc)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCTransducer insert location failed");
    }

    // get() should rotate the angles:
    // bearing = tx_loc->getBearing() = 0.0
    // vertical = initial_vert_rotation + tx_loc->getVerticalOrientation() = 5.0 + 10.0 = 15.0
    // horizontal = initial_horiz_rotation + tx_loc->getHorizontalOrientation() = 15.0 + 20.0 = 35.0
    CustomTransducer ret_trans = container.get(tx_loc, rx_loc);
    if (ret_trans.type != "XMIT" || 
        ret_trans.initial_bearing != tx_loc->getBearing() ||
        ret_trans.initial_vert_rotation != 15.0 ||
        ret_trans.initial_horiz_rotation != 35.0 ||
        ret_trans.multiply_costant != 2.0 ||
        ret_trans.add_costant != -1.0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCTransducer get location angle rotation failed");
    }

    // Insert with CoordZ
    CustomTransducer transducer2("RCV", 0.0, 3.0, 4.0, 1.0, 0.0);
    if (!container.insert(transducer2, other_tx_coord, other_rx_coord)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCTransducer insert CoordZ failed");
    }

    // For CoordZ get(), it internally creates locations using SDefHandler.
    // The created tx location will have default orientation (0.0 vertical, 0.0 horizontal, 0.0 bearing).
    // So get() should return rotated angles based on default location:
    // vertical = 3.0 + 0.0 = 3.0, horizontal = 4.0 + 0.0 = 4.0, bearing = 0.0
    CustomTransducer ret_trans2 = container.get(other_tx_coord, other_rx_coord);
    if (ret_trans2.type != "RCV" || 
        ret_trans2.initial_bearing != 0.0 ||
        ret_trans2.initial_vert_rotation != 3.0 ||
        ret_trans2.initial_horiz_rotation != 4.0 ||
        ret_trans2.multiply_costant != 1.0 ||
        ret_trans2.add_costant != 0.0) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCTransducer get CoordZ angle rotation failed");
    }
  }

  // ----------------------------------------------------
  // Test 3: BellhopCreator::CCString (aliases WossCreatorContainer< std::string >)
  // ----------------------------------------------------
  {
    BellhopCreator::CCString container;
    std::string val = "TestString";
    if (!container.insert(val, tx_loc, rx_loc)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCString insert location failed");
    }
    if (container.get(tx_loc, rx_loc) != "TestString") {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "CCString get location failed");
    }
  }

  // ----------------------------------------------------
  // Test 4: WossCreatorContainer< SimTime >
  // ----------------------------------------------------
  {
    WossCreatorContainer< SimTime > container;
    SimTime st(Time(1, 1, 2026), Time(2, 1, 2026));
    if (!container.insert(st, tx_loc, rx_loc)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "WossCreatorContainer<SimTime> insert location failed");
    }
    SimTime ret_st = container.get(tx_loc, rx_loc);
    if (ret_st.start_time != st.start_time || ret_st.end_time != st.end_time) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "WossCreatorContainer<SimTime> get location failed");
    }
  }

  // ----------------------------------------------------
  // Test 5: WossCreatorContainer< double >
  // ----------------------------------------------------
  {
    WossCreatorContainer< double > container;
    double val = 3.14159;
    if (!container.insert(val, tx_loc, rx_loc)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "WossCreatorContainer<double> insert location failed");
    }
    if (container.get(tx_loc, rx_loc) != 3.14159) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "WossCreatorContainer<double> get location failed");
    }
  }

  // ----------------------------------------------------
  // Test 6: WossCreatorContainer< int >
  // ----------------------------------------------------
  {
    WossCreatorContainer< int > container;
    int val = 42;
    if (!container.insert(val, tx_loc, rx_loc)) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "WossCreatorContainer<int> insert location failed");
    }
    if (container.get(tx_loc, rx_loc) != 42) {
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, "WossCreatorContainer<int> get location failed");
    }
  }

  if (debug) {
    cout << "WossCreatorContainer Tests Passed." << endl;
  }
}

void WossUnitTest::testBellhopCreator3D() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: BellhopCreator 3D API..." << endl;

  // 1. Default mode is BELLHOP_2D
  {
    BellhopCreator creator;
    if (creator.getBellhopModel() != BellhopModel::BELLHOP_2D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default mode should be BELLHOP_2D");
  }

  // 2. setBellhopModel(BELLHOP_3D) and getBellhopModel()
  {
    BellhopCreator creator;
    creator.setBellhopModel(BellhopModel::BELLHOP_3D);
    if (creator.getBellhopModel() != BellhopModel::BELLHOP_3D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getBellhopModel() should return BELLHOP_3D after setBellhopModel");
  }

  // 3. setBellhopModel(BELLHOP_2D) and getBellhopModel()
  {
    BellhopCreator creator;
    creator.setBellhopModel(BellhopModel::BELLHOP_3D);
    creator.setBellhopModel(BellhopModel::BELLHOP_2D);
    if (creator.getBellhopModel() != BellhopModel::BELLHOP_2D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getBellhopModel() should return BELLHOP_2D after re-setting");
  }

  // 4. Default 3D parameters
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    if (creator.getMinThetaRx3D(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default min theta should be 0.0");
    if (creator.getMaxThetaRx3D(tx, rx) != 360.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default max theta should be 360.0");
    if (creator.getThetaStepsRx3D(tx, rx) != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default total theta steps should be 3");
    if (creator.getBoxX3D(tx, rx) != -1.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default box x 3D should be -1.0");
    if (creator.getBoxY3D(tx, rx) != -1.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default box y 3D should be -1.0");
  }

  // 5. setMinThetaRx3D / setMaxThetaRx3D / setTotalThetaSteps
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    creator.setMinThetaRx3D(-90.0, tx, rx);
    if (creator.getMinThetaRx3D(tx, rx) != -90.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getMinThetaRx3D() mismatch after set");

    creator.setMaxThetaRx3D(90.0, tx, rx);
    if (creator.getMaxThetaRx3D(tx, rx) != 90.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getMaxThetaRx3D() mismatch after set");

    creator.setThetaStepsRx3D(13, tx, rx);
    if (creator.getThetaStepsRx3D(tx, rx) != 13)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getThetaStepsRx3D() mismatch after set");
  }

  // 6. setBoxX3D / setBoxY3D
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    creator.setBoxX3D(5000.0, tx, rx);
    if (creator.getBoxX3D(tx, rx) != 5000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getBoxX3D() mismatch after set");

    creator.setBoxY3D(3000.0, tx, rx);
    if (creator.getBoxY3D(tx, rx) != 3000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getBoxY3D() mismatch after set");
  }

  // 7. setThetaStepsRx3D(0) should throw
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    try {
      creator.setThetaStepsRx3D(0, tx, rx);
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::setThetaStepsRx3D(0) should throw");
    } catch (const WossException&) {
      // Expected
    }
  }

  // 8. setMinThetaRx3D > setMaxThetaRx3D should throw
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    try {
      creator.setMinThetaRx3D(90.0, tx, rx);
      creator.setMaxThetaRx3D(0.0, tx, rx);
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::setMaxThetaRx3D(min>max) should throw");
    } catch (const WossException&) {
      // Expected
    }
  }

  // 9. All locations access
  {
    BellhopCreator creator;
    creator.setMinThetaRx3D(-180.0);
    if (creator.getMinThetaRx3D() != -180.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setMinThetaRx3D() all locations failed");

    creator.setMaxThetaRx3D(180.0);
    if (creator.getMaxThetaRx3D() != 180.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setMaxThetaRx3D() all locations failed");

    creator.setThetaStepsRx3D(37);
    if (creator.getThetaStepsRx3D() != 37)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setThetaStepsRx3D() all locations failed");

    creator.setBoxX3D(10000.0);
    if (creator.getBoxX3D() != 10000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setBoxX3D() all locations failed");

    creator.setBoxY3D(8000.0);
    if (creator.getBoxY3D() != 8000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setBoxY3D() all locations failed");
  }

  // 10. Erase 3D params (just verify they compile and don't throw)
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    creator.setMinThetaRx3D(-45.0, tx, rx);
    creator.eraseMinThetaRx3D(tx, rx);

    creator.setMaxThetaRx3D(180.0, tx, rx);
    creator.eraseMaxThetaRx3D(tx, rx);

    creator.setThetaStepsRx3D(7, tx, rx);
    creator.eraseThetaStepsRx3D(tx, rx);

    creator.setBoxX3D(2000.0, tx, rx);
    creator.eraseBoxX3D(tx, rx);

    creator.setBoxY3D(1500.0, tx, rx);
    creator.eraseBoxY3D(tx, rx);
  }

  // 11. Erase all-locations access (just verify they compile and don't throw)
  {
    BellhopCreator creator;
    creator.setMinThetaRx3D(-180.0);
    creator.eraseMinThetaRx3D();

    creator.setMaxThetaRx3D(180.0);
    creator.eraseMaxThetaRx3D();

    creator.setThetaStepsRx3D(37);
    creator.eraseThetaStepsRx3D();

    creator.setBoxX3D(10000.0);
    creator.eraseBoxX3D();

    creator.setBoxY3D(8000.0);
    creator.eraseBoxY3D();
  }

  // 12. Debug flag propagation to 3D custom containers
  {
    BellhopCreator creator;
    // Default: debug should be false
    if (creator.usingDebug() != false)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator usingDebug() should be false by default");

    // After setDebug(true), usingDebug() should return true
    // This verifies that updateDebugFlag() propagates to all containers including the new 3D ones
    creator.setDebug(true);
    if (creator.usingDebug() != true)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator usingDebug() should be true after setDebug(true)");
  }

  // 13. BellhopWoss 3D API: default values and WOSS_BELLHOP3D_BIN_NAME
  {
    BellhopWoss bh;
    if (bh.getBellhopModel() != BellhopModel::BELLHOP_2D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss default mode should be BELLHOP_2D");
    if (bh.getMinThetaRx3D() != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss default min theta 3D should be 0.0");
    if (bh.getMaxThetaRx3D() != 360.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss default max theta 3D should be 360.0");
    if (bh.getThetaStepsRx3D() != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss default theta steps should be 3");
    if (bh.getBoxX3D() != -1.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss default box x 3D should be -1.0");
    if (bh.getBoxY3D() != -1.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss default box y 3D should be -1.0");
    if (std::string(BellhopWoss::WOSS_BELLHOP3D_BIN_NAME) != "bellhop3D.exe")
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "WOSS_BELLHOP3D_BIN_NAME should be bellhop3D.exe");
  }

  // 14. BellhopWoss 3D API: setters, getters, and fluent chaining
  {
    BellhopWoss bh;
    // Test fluent API: chaining returns reference to self
    bh.setBellhopModel(BellhopModel::BELLHOP_3D)
        .setBoxX3D(5000.0)
        .setBoxY3D(3000.0)
        .setMinThetaRx3D(-45.0)
        .setMaxThetaRx3D(45.0)
        .setThetaStepsRx3D(7);

    if (bh.getBellhopModel() != BellhopModel::BELLHOP_3D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopWoss::getBellhopModel() mismatch after setBellhopModel");
    if (bh.getMinThetaRx3D() != -45.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopWoss::getMinThetaRx3D() mismatch after set");
    if (bh.getMaxThetaRx3D() != 45.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopWoss::getMaxThetaRx3D() mismatch after set");
    if (bh.getThetaStepsRx3D() != 7)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopWoss::getThetaStepsRx3D() mismatch after set");
    if (bh.getBoxX3D() != 5000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopWoss::getBoxX3D() mismatch after set");
    if (bh.getBoxY3D() != 3000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopWoss::getBoxY3D() mismatch after set");
  }

  // 15. BellhopModel N2D: enum values and is3DMode() matrix
  {
    BellhopWoss bh;
    // Default: 2D model, not in 3D mode
    if (bh.getBellhopModel() != BellhopModel::BELLHOP_2D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss default model should be BELLHOP_2D");
    if (bh.is3DMode() != false)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss is3DMode() should be false in default 2D model");

    // 3D model: getter returns 3D, is3DMode() true
    bh.setBellhopModel(BellhopModel::BELLHOP_3D);
    if (bh.getBellhopModel() != BellhopModel::BELLHOP_3D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss getBellhopModel() should be BELLHOP_3D after set");
    if (bh.is3DMode() != true)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss is3DMode() should be true in BELLHOP_3D model");

    // N2D model: getter returns N2D, is3DMode() true, enum value 2
    bh.setBellhopModel(BellhopModel::BELLHOP_N2D);
    if (bh.getBellhopModel() != BellhopModel::BELLHOP_N2D)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss getBellhopModel() should be BELLHOP_N2D after set");
    if (bh.is3DMode() != true)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss is3DMode() should be true in BELLHOP_N2D model");
    if (static_cast<int>(bh.getBellhopModel()) != 2)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopModel::BELLHOP_N2D should have value 2");

    // Round-trip back to 2D: is3DMode() false again
    bh.setBellhopModel(BellhopModel::BELLHOP_2D);
    if (bh.is3DMode() != false)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopWoss is3DMode() should be false after round-trip to BELLHOP_2D");

    // Chainability preserved: fluent chain compiles
    bh.setBellhopModel(BellhopModel::BELLHOP_N2D).setBoxX3D(5000.0);
  }

  // 16. BellhopCreator 3D y-range / y-steps API
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    // Defaults
    if (creator.getYRange3D(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default y range 3D should be 0.0");
    if (creator.getYSteps3D(tx, rx) != 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default y steps 3D should be 1");

    // Set and get (per-location)
    creator.setYRange3D(2000.0, tx, rx);
    if (creator.getYRange3D(tx, rx) != 2000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getYRange3D() mismatch after set");

    creator.setYSteps3D(5, tx, rx);
    if (creator.getYSteps3D(tx, rx) != 5)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getYSteps3D() mismatch after set");

    // All-locations access
    creator.setYRange3D(4000.0);
    if (creator.getYRange3D() != 4000.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setYRange3D() all locations failed");

    creator.setYSteps3D(9);
    if (creator.getYSteps3D() != 9)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setYSteps3D() all locations failed");

    // Erase (just verify they compile and don't throw)
    creator.setYRange3D(1000.0, tx, rx);
    creator.eraseYRange3D(tx, rx);
    creator.setYSteps3D(3, tx, rx);
    creator.eraseYSteps3D(tx, rx);
  }

  // 17. WossTest fluent 3D config API wrappers (Task 8.2)
  {
    // These verify the WossTest fluent setters/getters delegate to BellhopCreator
    // using the all-locations single-argument overloads.
    setWossMinThetaRx3D(-123.0);
    if (getWossMinThetaRx3D() != -123.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossMinThetaRx3D() mismatch after setWossMinThetaRx3D");

    setWossMaxThetaRx3D(123.0);
    if (getWossMaxThetaRx3D() != 123.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossMaxThetaRx3D() mismatch after setWossMaxThetaRx3D");

    setWossThetaStepsRx3D(21);
    if (getWossThetaStepsRx3D() != 21)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossThetaStepsRx3D() mismatch after setWossThetaStepsRx3D");

    setWossMinBetaTx3D(-77.0);
    if (getWossMinBetaTx3D() != -77.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossMinBetaTx3D() mismatch after setWossMinBetaTx3D");

    setWossMaxBetaTx3D(77.0);
    if (getWossMaxBetaTx3D() != 77.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossMaxBetaTx3D() mismatch after setWossMaxBetaTx3D");

    setWossBetaStepsTx3D(11);
    if (getWossBetaStepsTx3D() != 11)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossBetaStepsTx3D() mismatch after setWossBetaStepsTx3D");

    // the source bearing take-off values are independent of the receiver bearing ones
    if (getWossMinThetaRx3D() != -123.0 || getWossMaxThetaRx3D() != 123.0 || getWossThetaStepsRx3D() != 21)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest beta_tx setters must not modify the receiver bearing values");

    setWossBoxX3D(12345.0);
    if (getWossBoxX3D() != 12345.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossBoxX3D() mismatch after setWossBoxX3D");

    setWossBoxY3D(6789.0);
    if (getWossBoxY3D() != 6789.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "WossTest::getWossBoxY3D() mismatch after setWossBoxY3D");
  }

  // 18. Transmitter x offset set/get/erase round-trips (tx_sources_3D)
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    const double off_val = 2.5;
    const double off_val_all = 4.0;

    // tx_min_x_offset
    if (creator.getTxMinXOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default tx_min_x_offset should be 0.0");
    creator.setTxMinXOffset(off_val, tx, rx);
    if (creator.getTxMinXOffset(tx, rx) != off_val)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMinXOffset() mismatch after set");
    creator.eraseTxMinXOffset(tx, rx);
    if (creator.getTxMinXOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMinXOffset() did not restore 0.0");
    creator.setTxMinXOffset(off_val_all);
    if (creator.getTxMinXOffset() != off_val_all)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMinXOffset() all-locations mismatch after set");
    creator.eraseTxMinXOffset();
    if (creator.getTxMinXOffset() != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMinXOffset() all-locations did not restore 0.0");

    // tx_max_x_offset
    if (creator.getTxMaxXOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default tx_max_x_offset should be 0.0");
    creator.setTxMaxXOffset(off_val, tx, rx);
    if (creator.getTxMaxXOffset(tx, rx) != off_val)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMaxXOffset() mismatch after set");
    creator.eraseTxMaxXOffset(tx, rx);
    if (creator.getTxMaxXOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMaxXOffset() did not restore 0.0");
    creator.setTxMaxXOffset(off_val_all);
    if (creator.getTxMaxXOffset() != off_val_all)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMaxXOffset() all-locations mismatch after set");
    creator.eraseTxMaxXOffset();
    if (creator.getTxMaxXOffset() != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMaxXOffset() all-locations did not restore 0.0");
  }

  // 19. Transmitter y offset set/get/erase round-trips (tx_sources_3D)
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    const double off_val = 2.5;
    const double off_val_all = 4.0;

    // tx_min_y_offset
    if (creator.getTxMinYOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default tx_min_y_offset should be 0.0");
    creator.setTxMinYOffset(off_val, tx, rx);
    if (creator.getTxMinYOffset(tx, rx) != off_val)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMinYOffset() mismatch after set");
    creator.eraseTxMinYOffset(tx, rx);
    if (creator.getTxMinYOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMinYOffset() did not restore 0.0");
    creator.setTxMinYOffset(off_val_all);
    if (creator.getTxMinYOffset() != off_val_all)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMinYOffset() all-locations mismatch after set");
    creator.eraseTxMinYOffset();
    if (creator.getTxMinYOffset() != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMinYOffset() all-locations did not restore 0.0");

    // tx_max_y_offset
    if (creator.getTxMaxYOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default tx_max_y_offset should be 0.0");
    creator.setTxMaxYOffset(off_val, tx, rx);
    if (creator.getTxMaxYOffset(tx, rx) != off_val)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMaxYOffset() mismatch after set");
    creator.eraseTxMaxYOffset(tx, rx);
    if (creator.getTxMaxYOffset(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMaxYOffset() did not restore 0.0");
    creator.setTxMaxYOffset(off_val_all);
    if (creator.getTxMaxYOffset() != off_val_all)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getTxMaxYOffset() all-locations mismatch after set");
    creator.eraseTxMaxYOffset();
    if (creator.getTxMaxYOffset() != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseTxMaxYOffset() all-locations did not restore 0.0");
  }

  // 20. BellhopCreator beta_tx (source bearing take-off) defaults
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    if (creator.getMinBetaTx3D(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default min beta_tx should be 0.0");
    if (creator.getMaxBetaTx3D(tx, rx) != 360.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default max beta_tx should be 360.0");
    if (creator.getBetaStepsTx3D(tx, rx) != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator default total beta_tx steps should be 3");
  }

  // 21. setMinBetaTx3D / setMaxBetaTx3D / setBetaStepsTx3D set, get and erase
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    creator.setMinBetaTx3D(-90.0, tx, rx);
    if (creator.getMinBetaTx3D(tx, rx) != -90.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getMinBetaTx3D() mismatch after set");

    creator.setMaxBetaTx3D(90.0, tx, rx);
    if (creator.getMaxBetaTx3D(tx, rx) != 90.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getMaxBetaTx3D() mismatch after set");

    creator.setBetaStepsTx3D(5, tx, rx);
    if (creator.getBetaStepsTx3D(tx, rx) != 5)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::getBetaStepsTx3D() mismatch after set");

    // beta_tx is independent from the receiver theta_rx parameters
    if (creator.getMinThetaRx3D(tx, rx) != 0.0 || creator.getMaxThetaRx3D(tx, rx) != 360.0
        || creator.getThetaStepsRx3D(tx, rx) != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator theta_rx values should be untouched by beta_tx setters");

    // All-locations access
    creator.setMinBetaTx3D(-180.0);
    if (creator.getMinBetaTx3D() != -180.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setMinBetaTx3D() all locations failed");
    creator.setMaxBetaTx3D(180.0);
    if (creator.getMaxBetaTx3D() != 180.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setMaxBetaTx3D() all locations failed");
    creator.setBetaStepsTx3D(7);
    if (creator.getBetaStepsTx3D() != 7)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "BellhopCreator::setBetaStepsTx3D() all locations failed");

    // Erasing the per-location entries falls back to the all-locations values
    creator.setMinBetaTx3D(-45.0, tx, rx);
    creator.eraseMinBetaTx3D(tx, rx);
    if (creator.getMinBetaTx3D(tx, rx) != -180.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseMinBetaTx3D() did not restore the all-locations value");

    creator.setMaxBetaTx3D(45.0, tx, rx);
    creator.eraseMaxBetaTx3D(tx, rx);
    if (creator.getMaxBetaTx3D(tx, rx) != 180.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseMaxBetaTx3D() did not restore the all-locations value");

    creator.setBetaStepsTx3D(3, tx, rx);
    creator.eraseBetaStepsTx3D(tx, rx);
    if (creator.getBetaStepsTx3D(tx, rx) != 7)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseBetaStepsTx3D() did not restore the all-locations value");

    // Erasing the all-locations values leaves the container default-constructed value
    // (same fallback semantics as the theta_rx erase-all block above)
    creator.eraseMinBetaTx3D();
    creator.eraseMaxBetaTx3D();
    creator.eraseBetaStepsTx3D();
    if (creator.getMinBetaTx3D(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseMinBetaTx3D() all locations did not restore 0.0");
    if (creator.getMaxBetaTx3D(tx, rx) != 0.0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseMaxBetaTx3D() all locations did not restore the container default");
    if (creator.getBetaStepsTx3D(tx, rx) != 0)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "BellhopCreator::eraseBetaStepsTx3D() all locations did not restore the container default");
  }

  // 22. ACToolboxWoss::computeRequiredYRange3D() sizes the y-box from the widest of
  //     the receiver theta_rx and the source beta_tx angular spread
  {
    struct YRangeProbe3D : public BellhopWoss {
      using ACToolboxWoss::computeRequiredYRange3D;
    };

    YRangeProbe3D probe;
    const double distance = 10000.0;
    const double margin = 1.2;
    const double min_fraction = 0.01;
    const double min_abs = 100.0;

    // theta_rx spread (5 deg) only: beta_tx spread is null
    const double box_theta_only = probe.computeRequiredYRange3D(distance, -5.0, 5.0, 0.0, 0.0);
    const double exp_box_theta = 2.0 * std::max(distance * std::tan(5.0 * M_PI / 180.0) * margin,
                                                std::max(min_fraction * distance, min_abs));
    if (std::abs(box_theta_only - exp_box_theta) > 1.0e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "computeRequiredYRange3D() theta_rx-only sizing mismatch");

    // beta_tx spread (90 deg, capped at 60 deg) must drive the sizing
    const double box_with_beta = probe.computeRequiredYRange3D(distance, -5.0, 5.0, -90.0, 90.0);
    const double exp_box_beta = 2.0 * distance * std::tan(60.0 * M_PI / 180.0) * margin;
    if (std::abs(box_with_beta - exp_box_beta) > 1.0e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "computeRequiredYRange3D() beta_tx sizing mismatch");
    if (box_with_beta <= box_theta_only)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "computeRequiredYRange3D() must size the y-box from the widest of theta_rx and beta_tx");

    // Symmetry: the two angle pairs are interchangeable in the sizing
    const double box_swapped = probe.computeRequiredYRange3D(distance, -90.0, 90.0, -5.0, 5.0);
    if (std::abs(box_swapped - box_with_beta) > 1.0e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "computeRequiredYRange3D() is not symmetric in theta_rx and beta_tx");

    // Null angular spread falls back to the minimum y-box floor
    const double box_null = probe.computeRequiredYRange3D(distance, 0.0, 0.0, 0.0, 0.0);
    const double exp_box_null = 2.0 * std::max(min_fraction * distance, min_abs);
    if (std::abs(box_null - exp_box_null) > 1.0e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "computeRequiredYRange3D() minimum y-box floor mismatch");
  }


  if (debug)
    cout << "BellhopCreator 3D API Tests Passed." << endl;
}

void WossUnitTest::testDefinitionsMathGuards() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: definitions math guards..." << endl;

  // Positive paths (preconditions hold, guards must not fire)
  auto [ rho, theta, phi ] = convCart2Spher( 0.0, 0.0, 5.0 );
  if ( abs( rho - 5.0 ) > 1e-9 || abs( theta ) > 1e-9 || abs( phi ) > 1e-9 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "convCart2Spher mismatch on z-axis vector");

  // Zero-vector contract:
  // explicit ( 0.0, NaN, 0.0 ) — the transducer endfire guard relies on the
  // NaN propagation for coincident tx/rx geometry
  auto [ rho0, theta0, phi0 ] = convCart2Spher( 0.0, 0.0, 0.0 );
  if ( rho0 != 0.0 || !std::isnan( theta0 ) || phi0 != 0.0 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "convCart2Spher zero-vector contract violation (expected (0, NaN, 0))");

  double interp = linInterp( 0.0, 10.0, 0.0, 100.0, 5.0 );
  if ( abs( interp - 50.0 ) > 1e-9 )
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "linInterp mismatch");

  if (debug)
    cout << "definitions math guards Tests Passed." << endl;
}

void WossUnitTest::testStepsNormalization3D() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: 3D bearing steps normalization and guards..." << endl;

  // normalizeThetaSteps3D: values < 3 clamp up to 3; even values > 2 round up to the next odd
  const std::vector<std::pair<int, int>> norm_cases = {
    { 0, 3 }, { 1, 3 }, { 2, 3 }, { 3, 3 }, { 4, 5 }, { 6, 7 }, { 7, 7 }, { -5, 3 }
  };

  for ( const auto& curr_case : norm_cases ) {
    const int normalized = ACToolboxWoss::normalizeThetaSteps3D( curr_case.first );

    if ( normalized != curr_case.second )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ACToolboxWoss::normalizeThetaSteps3D(" + std::to_string( curr_case.first )
                          + ") should be " + std::to_string( curr_case.second )
                          + "; got " + std::to_string( normalized )).c_str() );

    // The normalized value must always satisfy the companion predicate
    if ( !ACToolboxWoss::isValidThetaSteps( normalized ) )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          ("normalizeThetaSteps3D(" + std::to_string( curr_case.first )
                          + ") output " + std::to_string( normalized ) + " is not valid").c_str() );
  }

  // isValidThetaSteps: odd and >= 3 only (the Dec-2026 Bellhop needs >= 2 distinct beam angles)
  for ( int valid : { 3, 5, 7 } ) {
    if ( !ACToolboxWoss::isValidThetaSteps( valid ) )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ACToolboxWoss::isValidThetaSteps(" + std::to_string( valid ) + ") should be true").c_str() );
  }

  for ( int invalid : { 0, 1, 2, 4, 6 } ) {
    if ( ACToolboxWoss::isValidThetaSteps( invalid ) )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          ("ACToolboxWoss::isValidThetaSteps(" + std::to_string( invalid ) + ") should be false").c_str() );
  }

  // A fresh creator pre-populates both bearing fans with 3 (the Tcl creator default)
  {
    BellhopCreator creator;
    CoordZ tx(37.0, 14.0, 100.0);
    CoordZ rx(37.1, 14.1, 200.0);

    if (creator.getThetaStepsRx3D(tx, rx) != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "Fresh BellhopCreator should default theta steps to 3");
    if (creator.getBetaStepsTx3D(tx, rx) != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "Fresh BellhopCreator should default beta steps to 3");
  }

  // A fresh simulator carries the same defaults
  {
    BellhopWoss bh;
    if (bh.getThetaStepsRx3D() != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "Fresh BellhopWoss should default theta steps to 3");
    if (bh.getBetaStepsTx3D() != 3)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "Fresh BellhopWoss should default beta steps to 3");
  }

  if (debug)
    cout << "3D bearing steps normalization Tests Passed." << endl;
}


void WossUnitTest::testBeamRunTypeGuard() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: forbidden beam/run-type combinations..." << endl;

  // Paraxial (C/R) and simple Gaussian (S) beams cannot produce eigenrays or arrivals (A/a/E)
  for ( const auto& forbidden : std::vector<std::pair<char, char>>{ { 'A', 'C' }, { 'a', 'R' }, { 'E', 'S' } } ) {
    if ( !BellhopWoss::isForbiddenBeamRunType( forbidden.first, forbidden.second ) )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          (std::string("isForbiddenBeamRunType('") + forbidden.first + "', '"
                          + forbidden.second + "') should be true").c_str() );
  }

  // Geometric beams (G/g/B) and non-eigenray run modes stay allowed
  for ( const auto& allowed : std::vector<std::pair<char, char>>{
          { 'A', 'G' }, { 'A', 'B' }, { 'C', 'G' }, { 'S', 'G' }, { 'I', 'C' } } ) {
    if ( BellhopWoss::isForbiddenBeamRunType( allowed.first, allowed.second ) )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          (std::string("isForbiddenBeamRunType('") + allowed.first + "', '"
                          + allowed.second + "') should be false").c_str() );
  }

  if (debug)
    cout << "Beam/run-type guard Tests Passed." << endl;
}


void WossUnitTest::testTopSedimentSelection3D() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    cout << "Test: 3D single top sediment selection..." << endl;

  const SedimentAir air(100.0);
  const SedimentHardBottom hard_bottom;

  // An all-air grid holds exactly one distinct type: that sediment is returned
  {
    SedimentGrid3D grid{ { &air, &air }, { &air, &air } };
    const Sediment* selected = BellhopWoss::selectSingleTopSediment3D( grid );

    if ( selected == nullptr )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should return the single air sediment");
    else if ( selected->getType() != std::string("AIR") )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should return AIR on an all-air grid");
  }

  // An all-hard-bottom grid behaves the same way
  {
    SedimentGrid3D grid{ { &hard_bottom }, { &hard_bottom } };
    const Sediment* selected = BellhopWoss::selectSingleTopSediment3D( grid );

    if ( selected == nullptr )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should return the single hard bottom sediment");
    else if ( selected->getType() != std::string("HARD_BOTTOM") )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should return HARD_BOTTOM on a uniform grid");
  }

  // A mixed grid cannot be represented by the single global record: nullptr
  {
    SedimentGrid3D grid{ { &air, &hard_bottom }, { &hard_bottom, &air } };

    if ( BellhopWoss::selectSingleTopSediment3D( grid ) != nullptr )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should return nullptr on a mixed grid");
  }

  // An empty grid holds zero distinct types: nullptr
  {
    SedimentGrid3D grid;

    if ( BellhopWoss::selectSingleTopSediment3D( grid ) != nullptr )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should return nullptr on an empty grid");
  }

  // Nullptr cells are skipped; a single real type still resolves
  {
    SedimentGrid3D grid{ { nullptr, &air }, { &air, nullptr } };
    const Sediment* selected = BellhopWoss::selectSingleTopSediment3D( grid );

    if ( selected == nullptr || selected->getType() != std::string("AIR") )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should skip nullptr cells");
  }

  // An all-nullptr grid holds zero distinct types: nullptr
  {
    SedimentGrid3D grid{ { nullptr, nullptr } };

    if ( BellhopWoss::selectSingleTopSediment3D( grid ) != nullptr )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "selectSingleTopSediment3D() should return nullptr on an all-nullptr grid");
  }

  // SedimentAir IS Bellhop's air convention and the single source of truth for the .env
  // top-halfspace record: pin the literal values so an accidental drift is caught here.
  {
    const SedimentAir air;
    std::vector<double> vals;
    std::istringstream iss( air.getStringValues() );
    double value = 0.0;
    while ( iss >> value )
      vals.push_back( value );

    const double expected_air[5] = { 343.0, 0.0, 0.0012, 0.0, 0.0 };  // alphaR betaR rho alphaI betaI

    if ( vals.size() != 5 )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "SedimentAir::getStringValues() should hold 5 values");

    for ( std::size_t k = 0; k < 5; ++k ) {
      if ( abs( vals[k] - expected_air[k] ) > 1e-9 )
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                            ("SedimentAir value " + std::to_string( k ) + " drifted from Bellhop's air convention").c_str() );
    }

    if ( air.getType() != std::string("AIR") )
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_WRONG_STATE,
                          "SedimentAir type should be AIR");
  }

  if (debug)
    cout << "3D top sediment selection Tests Passed." << endl;
}


void WossUnitTest::doRun() {
  if (debug)
    cout << "Running Extended WOSS Unit Tests..." << endl;

  testTimeReference();
  testSettings();
  testExceptions();
  testTime();
  testRandomGenerator();
  testCoordZ();
  testSediment();
  testSSP();
  testPressure();
  testTimeArr();
  testPDouble();
  testAltimetry();
  testDefHandler();
  testBellhopCreator();
  testBellhopWoss();
  testThreadPool();
  testTransducer();
  testTransducerHandler();
  testTransducerFileImport();
  testTransducerWriteSPL();
  testTransducerWriteVertBeamPattern();
  testLocation();
  testArrDataAndReaders();
  testArrData3D();
  testShdDataAndReaders();
  testCustomDataContainer();
  testResPressureDb();
  testResTimeArrDb();
  testWossDbManager();
  testAltimetryScalarMap();
  testCustomSSPRangeTokens();
  testWossCreatorContainer();
  testBellhopCreator3D();
  testStepsNormalization3D();
  testBeamRunTypeGuard();
  testTopSedimentSelection3D();
  testDefinitionsMathGuards();
  testCustomSSPSubFormats();
  testAverageSSP();
  testSedimDeck41Indexes();
  testBathyUtmCsvDb();

  if (debug)
    cout << "All Tests Completed Successfully." << endl;
}

void WossUnitTest::testCustomSSPSubFormats() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    std::cout << "Test: Custom SSP sub-formats..." << std::endl;

  def_handler.setSSP(std::make_unique<SSP>());

  const double lat = 42.59;
  const double lon = 10.125;
  const Coord tx_key(lat, lon);
  const double bearing = 0.0;
  const Time t_import(1, 1, 2025, 0, 0, 0);
  const double all_ranges = WossDbManager::CCSSP::DB_CDATA_ALL_INNER_KEYS;

  // Verifies the idx-th row of a group (rows ordered by depth key): depth [m],
  // ssp [m/s], temperature [C], salinity [psu], pressure [dbar]. The finders are
  // fed the row's own PDouble key, so no re-quantization is involved.
  auto check_row = [&](const char* tag, const std::unique_ptr<SSP>& ssp, size_t idx,
                       double exp_depth, double exp_ssp, double exp_temp, double exp_sal, double exp_press) {
    auto it = ssp->begin();
    for (size_t k = 0; k < idx; ++k)
      ++it;
    auto fail = [&](const char* field) {
      std::stringstream ss;
      ss << tag << ": " << field << " mismatch (row " << idx << ")";
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, ss.str().c_str());
    };
    if (std::abs(it->first.getValue() - exp_depth) > 1e-6)
      fail("depth");
    if (std::abs(it->second - exp_ssp) > 1e-9)
      fail("ssp");
    auto temp_it = ssp->temperature_find(it->first);
    if (temp_it == ssp->temperature_end() || std::abs(temp_it->second - exp_temp) > 1e-9)
      fail("temperature");
    auto sal_it = ssp->salinity_find(it->first);
    if (sal_it == ssp->salinity_end() || std::abs(sal_it->second - exp_sal) > 1e-9)
      fail("salinity");
    auto press_it = ssp->pressure_find(it->first);
    if (press_it == ssp->pressure_end() || std::abs(press_it->second - exp_press) > 1e-9)
      fail("pressure");
  };

  // --- 1. FULL sub-format: every column is a literal ---
  const char* full_file = "/tmp/woss_unit_ssp_full.txt";
  {
    std::ofstream full_out(full_file);
    full_out << "FULL\n"
             << "42.59\n"
             << "10.125\n"
             << "* 0.0 15.0 35.0 1.0 1500.0\n"
             << "* 100.0 14.0 35.0 101.0 1490.0\n"
             << "150.0 0.0 15.5 35.1 2.0 1502.0\n";
  }

  auto db1 = std::make_shared<WossDbManager>();
  if (!db1->importCustomSSP(full_file, t_import, tx_key, bearing))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: FULL import failed");

  auto full_all = db1->getCustomSSP(tx_key, bearing, all_ranges, t_import);
  if (!full_all || full_all->size() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: FULL all-ranges group missing");
  check_row("ssp sub-formats: FULL row 0", full_all, 0, 0.0, 1500.0, 15.0, 35.0, 1.0);
  check_row("ssp sub-formats: FULL row 1", full_all, 1, 100.0, 1490.0, 14.0, 35.0, 101.0);

  auto full_150 = db1->getCustomSSP(tx_key, bearing, 150.0, t_import);
  if (!full_150 || full_150->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: FULL 150 group missing");
  check_row("ssp sub-formats: FULL 150 group", full_150, 0, 0.0, 1502.0, 15.5, 35.1, 2.0);

  // --- 2. TEMPERATURE_SALINITY_PRESSURE: depth derived from pressure, ssp computed ---
  const char* tsp_file = "/tmp/woss_unit_ssp_tsp.txt";
  {
    std::ofstream tsp_out(tsp_file);
    tsp_out << "TEMPERATURE_SALINITY_PRESSURE\n"
            << "42.59\n"
            << "10.125\n"
            << "* 15.0 35.0 1.0\n"
            << "* 14.0 35.0 101.0\n";
  }

  auto db2 = std::make_shared<WossDbManager>();
  if (!db2->importCustomSSP(tsp_file, t_import, tx_key, bearing))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: TEMPERATURE_SALINITY_PRESSURE import failed");

  // Delegation lock: the importer must produce exactly what the public SSP
  // overload produces for the same inputs (the empirical physics is NOT
  // replicated; the unit under test is the importer's delegation).
  auto ref_tsp = def_handler.createSSP();
  ref_tsp->insertValue(15.0, 35.0, std::complex<double>(1.0), tx_key);
  ref_tsp->insertValue(14.0, 35.0, std::complex<double>(101.0), tx_key);

  auto tsp_all = db2->getCustomSSP(tx_key, bearing, all_ranges, t_import);
  if (!tsp_all || tsp_all->size() != 2 || tsp_all->size() != ref_tsp->size())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: TSP all-ranges group missing");
  {
    auto got_it = tsp_all->begin();
    auto ref_it = ref_tsp->begin();
    const double exp_temp[2] = {15.0, 14.0};
    const double exp_press[2] = {1.0, 101.0};
    size_t idx = 0;
    for (; got_it != tsp_all->end(); ++got_it, ++ref_it, ++idx) {
      if (std::abs(got_it->first.getValue() - ref_it->first.getValue()) > 1e-9
          || std::abs(got_it->second - ref_it->second) > 1e-9)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: TSP row differs from the reference SSP");
      // Sanity: the formula derives ~10.02 m from pressure 1.0 and ~1001.08 m
      // from 101.0 at lat 42.59 (verified); the (0, 1100) m bound catches a
      // zero/NaN depth derivation.
      if (got_it->first.getValue() <= 0.0 || got_it->first.getValue() >= 1100.0)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: TSP derived depth out of (0, 110) m");
      auto temp_it = tsp_all->temperature_find(got_it->first);
      if (temp_it == tsp_all->temperature_end() || std::abs(temp_it->second - exp_temp[idx]) > 1e-9)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: TSP temperature mismatch");
      auto sal_it = tsp_all->salinity_find(got_it->first);
      if (sal_it == tsp_all->salinity_end() || std::abs(sal_it->second - 35.0) > 1e-9)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: TSP salinity mismatch");
      auto press_it = tsp_all->pressure_find(got_it->first);
      if (press_it == tsp_all->pressure_end() || std::abs(press_it->second - exp_press[idx]) > 1e-9)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: TSP pressure mismatch");
    }
  }

  // --- 3. DEPTH_TEMPERATURE_SALINITY: pressure and ssp derived from depth ---
  const char* dts_file = "/tmp/woss_unit_ssp_dts.txt";
  {
    std::ofstream dts_out(dts_file);
    dts_out << "DEPTH_TEMPERATURE_SALINITY\n"
            << "42.59\n"
            << "10.125\n"
            << "* 0.0 15.0 35.0\n"
            << "* 100.0 14.0 35.0\n"
            << "150.0 50.0 12.0 34.5\n";
  }

  auto db3 = std::make_shared<WossDbManager>();
  if (!db3->importCustomSSP(dts_file, t_import, tx_key, bearing))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: DEPTH_TEMPERATURE_SALINITY import failed");

  auto ref_dts = def_handler.createSSP();
  ref_dts->insertValue(0.0, 15.0, 35.0, tx_key);
  ref_dts->insertValue(100.0, 14.0, 35.0, tx_key);

  auto dts_all = db3->getCustomSSP(tx_key, bearing, all_ranges, t_import);
  if (!dts_all || dts_all->size() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: DTS all-ranges group missing");
  {
    auto got_it = dts_all->begin();
    auto ref_it = ref_dts->begin();
    const double exp_depth[2] = {0.0, 100.0}; // literal input: exact depth keys
    const double exp_temp[2] = {15.0, 14.0};
    size_t idx = 0;
    for (; got_it != dts_all->end(); ++got_it, ++ref_it, ++idx) {
      if (std::abs(got_it->first.getValue() - exp_depth[idx]) > 1e-6)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: DTS depth key not literal");
      if (std::abs(got_it->second - ref_it->second) > 1e-9)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: DTS ssp differs from the reference SSP");
      auto temp_it = dts_all->temperature_find(got_it->first);
      if (temp_it == dts_all->temperature_end() || std::abs(temp_it->second - exp_temp[idx]) > 1e-9)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: DTS temperature mismatch");
      auto sal_it = dts_all->salinity_find(got_it->first);
      if (sal_it == dts_all->salinity_end() || std::abs(sal_it->second - 35.0) > 1e-9)
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: DTS salinity mismatch");
      // Verified: getPressureFromDepth is 0.0 at the surface (depth 0) and
      // ~9.97 at 100 m for lat 42.59 (canon ocean); require non-negative
      // everywhere and strictly positive below the surface.
      auto press_it = dts_all->pressure_find(got_it->first);
      if (press_it == dts_all->pressure_end() || press_it->second < 0.0
          || (idx == 1 && press_it->second <= 0.0))
        WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                            "ssp sub-formats: DTS derived pressure missing or invalid");
    }
  }

  auto ref_dts150 = def_handler.createSSP();
  ref_dts150->insertValue(50.0, 12.0, 34.5, tx_key);

  auto dts_150 = db3->getCustomSSP(tx_key, bearing, 150.0, t_import);
  if (!dts_150 || dts_150->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: DTS 150 group missing");
  check_row("ssp sub-formats: DTS 150 group", dts_150, 0, 50.0, ref_dts150->begin()->second, 12.0, 34.5,
            dts_150->pressure_find(dts_150->begin()->first)->second);

  // --- 4. OBS-20: non-adjacent range re-entry aborts the import (all four sub-formats) ---
  const char* abort_ssp_file = "/tmp/woss_unit_ssp_abort_ssp.txt";
  {
    std::ofstream abort_ssp_out(abort_ssp_file);
    abort_ssp_out << "SSP\n"
                  << "42.59\n"
                  << "10.125\n"
                  << "100.0 0.0 1500.0\n"
                  << "200.0 0.0 1490.0\n"
                  << "100.0 0.0 1480.0\n";
  }

  auto db_abort1 = std::make_shared<WossDbManager>();
  if (db_abort1->importCustomSSP(abort_ssp_file, t_import, tx_key, bearing))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: SSP non-adjacent re-entry must abort the import");

  // Non-transactional semantics (existing behavior): groups inserted before the
  // abort remain retrievable.
  auto survivor = db_abort1->getCustomSSP(tx_key, bearing, 100.0, t_import);
  if (!survivor || survivor->size() != 1)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: pre-abort group must survive");

  const char* abort_full_file = "/tmp/woss_unit_ssp_abort_full.txt";
  {
    std::ofstream abort_full_out(abort_full_file);
    abort_full_out << "FULL\n"
                   << "42.59\n"
                   << "10.125\n"
                   << "100.0 0.0 15.0 35.0 1.0 1500.0\n"
                   << "200.0 0.0 14.0 35.0 2.0 1490.0\n"
                   << "100.0 0.0 14.0 35.0 1.0 1480.0\n";
  }
  auto db_abort2 = std::make_shared<WossDbManager>();
  if (db_abort2->importCustomSSP(abort_full_file, t_import, tx_key, bearing))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: FULL non-adjacent re-entry must abort the import");

  const char* abort_tsp_file = "/tmp/woss_unit_ssp_abort_tsp.txt";
  {
    std::ofstream abort_tsp_out(abort_tsp_file);
    abort_tsp_out << "TEMPERATURE_SALINITY_PRESSURE\n"
                  << "42.59\n"
                  << "10.125\n"
                  << "100.0 15.0 35.0 1.0\n"
                  << "200.0 14.0 35.0 2.0\n"
                  << "100.0 14.0 35.0 1.0\n";
  }
  auto db_abort3 = std::make_shared<WossDbManager>();
  if (db_abort3->importCustomSSP(abort_tsp_file, t_import, tx_key, bearing))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: TEMPERATURE_SALINITY_PRESSURE non-adjacent re-entry must abort the import");

  const char* abort_dts_file = "/tmp/woss_unit_ssp_abort_dts.txt";
  {
    std::ofstream abort_dts_out(abort_dts_file);
    abort_dts_out << "DEPTH_TEMPERATURE_SALINITY\n"
                  << "42.59\n"
                  << "10.125\n"
                  << "100.0 0.0 15.0 35.0\n"
                  << "200.0 10.0 14.0 35.0\n"
                  << "100.0 0.0 14.0 35.0\n";
  }
  auto db_abort4 = std::make_shared<WossDbManager>();
  if (db_abort4->importCustomSSP(abort_dts_file, t_import, tx_key, bearing))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "ssp sub-formats: DEPTH_TEMPERATURE_SALINITY non-adjacent re-entry must abort the import");

  std::remove(full_file);
  std::remove(tsp_file);
  std::remove(dts_file);
  std::remove(abort_ssp_file);
  std::remove(abort_full_file);
  std::remove(abort_tsp_file);
  std::remove(abort_dts_file);

  std::cout << "Custom SSP sub-formats Tests Passed." << std::endl;
}

// Test double: in-memory WossSSPDb stub (time -> SSP) so the manager's
// getAverageSSP window-averaging loop can be exercised without any database
// file. Coordinates are intentionally ignored (single-coord test).
class TestAverageSSPDb : public WossSSPDb {

  public:

  TestAverageSSPDb() = default;

  virtual ~TestAverageSSPDb() override = default;

  virtual bool insertValue( const Coord& coordinates, const Time& time_value, const SSP& ssp_value ) override {
    stored[ (time_t) time_value ] = ssp_value.clone();
    return true;
  }

  virtual std::unique_ptr<SSP> getValue( const Coord& coords, const Time& time, long double ssp_depth_precision ) const override {
    auto it = stored.find( (time_t) time );
    if ( it == stored.end() )
      return SDefHandler::instance().createSSP();
    return it->second->clone();
  }

  protected:

  std::map< time_t, std::unique_ptr<SSP> > stored;
};

void WossUnitTest::testAverageSSP() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    std::cout << "Test: Average SSP..." << std::endl;

  def_handler.setSSP(std::make_unique<SSP>());

  const double lat = 42.59;
  const double lon = 10.125;
  const CoordZ p0(lat, lon, 0.0);
  const double all_bearings = WossDbManager::CCSSP::DB_CDATA_ALL_MEDIUM_KEYS;
  const double all_ranges = WossDbManager::CCSSP::DB_CDATA_ALL_INNER_KEYS;

  // rx at great-circle distance d [m] due north of p0, depth 0.0 [m].
  auto north = [&](double d) -> CoordZ { return CoordZ(Coord::getCoordFromBearing(p0, 0.0, d), 0.0); };

  // Integer-second window: Time wraps time_t and Time += double truncates, so
  // the sampling stays lossless.
  const Time t0(1, 1, 2025, 0, 0, 0);
  const Time t1 = t0 + (time_t) 2;

  // --- 1. Custom-priority branch: a custom (tx,rx) hit returns before any
  // database is consulted (ssp_db is null here). ---
  auto db1 = std::make_shared<WossDbManager>();
  auto ssp1500 = def_handler.createSSP();
  ssp1500->insertValue(0.0, 1500.0);
  db1->setCustomSSP(*ssp1500, p0, all_bearings, all_ranges);

  auto avg1 = db1->getAverageSSP(p0, north(500.0), t0, t1, 2);
  if (!avg1 || avg1->size() != 1 || std::abs(avg1->begin()->second - 1500.0) > 1e-6)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "average ssp: custom (tx,rx) hit must take priority");

  // --- 2. DB-average branch: two snapshots 1 s apart, window [t0, t0+2),
  // max_time_values = 2 -> quantum 1 s -> samples exactly at t0 and t0 + 1 s
  // (the endpoint t1 is excluded). ---
  auto db2 = std::make_shared<WossDbManager>();
  auto stub = std::make_unique<TestAverageSSPDb>();

  auto ssp_a = def_handler.createSSP();
  ssp_a->insertValue(0.0, 1500.0);
  ssp_a->insertValue(10.0, 1490.0);
  auto ssp_b = def_handler.createSSP();
  ssp_b->insertValue(0.0, 1510.0);
  ssp_b->insertValue(10.0, 1494.0);

  stub->insertValue(Coord(lat, lon), t0, *ssp_a);
  stub->insertValue(Coord(lat, lon), t0 + (time_t) 1, *ssp_b);
  db2->setSSPDb(std::move(stub));

  auto avg2 = db2->getAverageSSP(p0, north(500.0), t0, t1, 2);
  if (!avg2 || avg2->size() != 2)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "average ssp: DB-average group size mismatch");
  {
    auto it = avg2->begin();
    if (std::abs(it->first.getValue() - 0.0) > 1e-6 || std::abs(it->second - 1505.0) > 1e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "average ssp: depth 0 average mismatch");
    ++it;
    if (std::abs(it->first.getValue() - 10.0) > 1e-6 || std::abs(it->second - 1492.0) > 1e-6)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "average ssp: depth 10 average mismatch");
  }

  // --- 3. Neither branch: no custom entry and no database -> valid empty
  // sentinel (the production path prints a cerr warning; expected here). ---
  auto db3 = std::make_shared<WossDbManager>();
  auto avg3 = db3->getAverageSSP(p0, north(500.0), t0, t1, 2);
  if (!avg3 || !avg3->empty())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "average ssp: no-db no-custom must return an empty SSP");

  std::cout << "Average SSP Tests Passed." << std::endl;
}

// Test-local probe: exposes the protected DECK41 index functions for
// read-only probing (both are pure computation — no NetCDF access).
#if defined (WOSS_NETCDF_SUPPORT)
struct SedimDeck41CoordDbProbe : public SedimDeck41CoordDb {

  SedimDeck41CoordDbProbe() : SedimDeck41CoordDb() {}

  using SedimDeck41CoordDb::getSedimIndex;
#if defined (WOSS_NETCDF4_SUPPORT)
  using SedimDeck41CoordDb::getSedimIndexes;
#endif // defined (WOSS_NETCDF4_SUPPORT)
};
#endif // defined (WOSS_NETCDF_SUPPORT)

void WossUnitTest::testSedimDeck41Indexes() {
  WOSS_TEST_TIMING_SCOPE()
#if defined (WOSS_NETCDF_SUPPORT)
  if (debug)
    std::cout << "Test: SedimDeck41 indexes..." << std::endl;

  SedimDeck41CoordDbProbe probe;

#if defined (WOSS_NETCDF4_SUPPORT)
  // Creator-side V2 convention reference: boundary clamps at
  // +/-90 / +/-180, then nearest-cell rounding of |coord - START| / SPACING.
  // std::abs on double is REQUIRED (unqualified abs resolves to ::abs(int)).
  auto ref_q_lat = [](double lat) -> int {
    if (lat == Coord::COORD_MIN_LATITUDE)
      lat = Coord::COORD_MIN_LATITUDE + DECK41_V2_SEDIM_SPACING;
    else if (lat == Coord::COORD_MAX_LATITUDE)
      lat = Coord::COORD_MAX_LATITUDE - DECK41_V2_SEDIM_SPACING;
    double q = std::abs((lat - DECK41_V2_SEDIM_START_LAT) / DECK41_V2_SEDIM_SPACING);
    return (int) ((q - floor(q) >= 0.5) ? ceil(q) : floor(q));
  };
  auto ref_q_lon = [](double lon) -> int {
    if (lon == Coord::COORD_MIN_LONGITUDE)
      lon = Coord::COORD_MIN_LONGITUDE + DECK41_V2_SEDIM_SPACING;
    else if (lon == Coord::COORD_MAX_LONGITUDE)
      lon = Coord::COORD_MAX_LONGITUDE - DECK41_V2_SEDIM_SPACING;
    double q = std::abs((lon - DECK41_V2_SEDIM_START_LON) / DECK41_V2_SEDIM_SPACING);
    return (int) ((q - floor(q) >= 0.5) ? ceil(q) : floor(q));
  };

  auto check_v2 = [&](const Coord& c, int exp_lat, int exp_lon, const char* tag) {
    std::pair<int, int> got = probe.getSedimIndexes(c);
    if (got.first != exp_lat || got.second != exp_lon) {
      std::stringstream ss;
      ss << tag << ": expected (" << exp_lat << ", " << exp_lon << "), got ("
         << got.first << ", " << got.second << ")";
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, ss.str().c_str());
    }
    if (got.first < 0 || got.first > DECK41_V2_SEDIM_NLAT
        || got.second < 0 || got.second > DECK41_V2_SEDIM_NLON) {
      std::stringstream ss;
      ss << tag << ": index pair out of [0, N] range";
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM, ss.str().c_str());
    }
  };

  // (a) Realistic mid-latitude: the contract is the replication itself.
  Coord c_a(42.59, 10.125);
  check_v2(c_a, ref_q_lat(c_a.getLatitude()), ref_q_lon(c_a.getLongitude()),
           "sedim indexes: mid-latitude");

  // (b) Grid-aligned position: the floating-point representation is not exact
  // (SPACING is a rounded 1/60), so the replication is the contract; the
  // hand-computed pair additionally catches a gross drift.
  Coord c_b(DECK41_V2_SEDIM_START_LAT + 100.0 * DECK41_V2_SEDIM_SPACING,
            DECK41_V2_SEDIM_START_LON + 200.0 * DECK41_V2_SEDIM_SPACING);
  check_v2(c_b, ref_q_lat(c_b.getLatitude()), ref_q_lon(c_b.getLongitude()),
           "sedim indexes: grid-aligned");
  {
    std::pair<int, int> got = probe.getSedimIndexes(c_b);
    if (std::abs(got.first - 100) > 1 || std::abs(got.second - 200) > 1)
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "sedim indexes: grid-aligned drifted from (100, 200)");
  }

  // (c) frac(q) >= 0.5: nearest-cell rounding rounds UP (the trunc-vs-nearest
  // divergence the creator convention fixes). Margin 0.1 in q-units is far
  // above double eps, so the branch is unambiguous.
  Coord c_c(DECK41_V2_SEDIM_START_LAT + (500.0 + 0.6) * DECK41_V2_SEDIM_SPACING,
            DECK41_V2_SEDIM_START_LON + (600.0 + 0.6) * DECK41_V2_SEDIM_SPACING);
  check_v2(c_c, 501, 601, "sedim indexes: frac >= 0.5");

  // (d) frac(q) < 0.5: floor.
  Coord c_d(DECK41_V2_SEDIM_START_LAT + (500.0 + 0.25) * DECK41_V2_SEDIM_SPACING,
            DECK41_V2_SEDIM_START_LON + (600.0 + 0.25) * DECK41_V2_SEDIM_SPACING);
  check_v2(c_d, 500, 600, "sedim indexes: frac < 0.5");

  // (e)/(f) Boundary clamps at the coordinate extremes.
  Coord c_e(Coord::COORD_MIN_LATITUDE, Coord::COORD_MIN_LONGITUDE);
  check_v2(c_e, ref_q_lat(c_e.getLatitude()), ref_q_lon(c_e.getLongitude()),
           "sedim indexes: min boundary");
  Coord c_f(Coord::COORD_MAX_LATITUDE, Coord::COORD_MAX_LONGITUDE);
  check_v2(c_f, ref_q_lat(c_f.getLatitude()), ref_q_lon(c_f.getLongitude()),
           "sedim indexes: max boundary");
#endif // defined (WOSS_NETCDF4_SUPPORT)

  // V1 legacy lock (V1 is obsolete; this locks the legacy convention against
  // accidental change). Replication of sediment-deck41-coord-db.cpp:122-142,
  // including its asymmetry: the fraction test uses |q| while the rounding
  // applies to the signed q.
  auto ref_v1 = [](const Coord& c) -> int {
    double q_lat = c.getLatitude() / DECK41_MINUTES_SEDIM_SPACING;
    if ((std::abs(q_lat) - floor(std::abs(q_lat))) >= 0.5)
      q_lat = ceil(q_lat);
    else
      q_lat = floor(q_lat);
    q_lat -= (DECK41_MINUTES_SEDIM_NLAT - 1) / 2;
    q_lat = std::abs(q_lat);

    double q_lon = c.getLongitude() / DECK41_MINUTES_SEDIM_SPACING;
    if ((std::abs(q_lon) - floor(std::abs(q_lon))) >= 0.5)
      q_lon = ceil(q_lon);
    else
      q_lon = floor(q_lon);
    q_lon += (DECK41_MINUTES_SEDIM_NLON - 1) / 2;

    return (int) q_lat * DECK41_MINUTES_SEDIM_NLON + (int) q_lon;
  };

  const Coord v1_coords[3] = { Coord(42.59, 10.125), Coord(-33.25, -70.9), Coord(0.0, 0.0) };
  for (const Coord& c : v1_coords) {
    if (probe.getSedimIndex(c) != ref_v1(c))
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "sedim indexes: V1 legacy index mismatch");
  }

  // Origin case: exact hand-computed value (q_lat -> 5400 after the abs,
  // q_lon -> 10800).
  Coord v1_origin(0.0, 0.0);
  if (probe.getSedimIndex(v1_origin) != 5400 * DECK41_MINUTES_SEDIM_NLON + 10800)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "sedim indexes: V1 origin index mismatch");

  std::cout << "SedimDeck41 indexes Tests Passed." << std::endl;
#else // defined (WOSS_NETCDF_SUPPORT)
  if (debug)
    std::cout << "Test: SedimDeck41 indexes... skipped (no NetCDF support)" << std::endl;
#endif // defined (WOSS_NETCDF_SUPPORT)
}

void WossUnitTest::testBathyUtmCsvDb() {
  WOSS_TEST_TIMING_SCOPE()
  if (debug)
    std::cout << "Test: BathyUtmCsvDb..." << std::endl;

  const Coord c(42.59, 10.125);
  const UtmWgs84 utm = UtmWgs84::getUtmWgs84FromCoord(c);
  if (!utm.isValid())
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "bathy utm csv: UTM conversion invalid for the fixture coord");

  const double E = utm.getEasting();
  const double N = utm.getNorthing();

  // Grid contract: spacing 1.0 [m], 5 easting columns x 5 northing rows, starts
  // at floor - 2, so the query coord resolves to cell (2, 2):
  // floor(E - (floor(E) - 2)) == 2 holds exactly. The UTM projection itself is
  // not the unit under test; the indexing/round-trip is.
  const double east_start = std::floor(E) - 2.0;
  const double north_start = std::floor(N) - 2.0;
  const double east_end = east_start + 5.0;
  const double north_end = north_start + 5.0;

  auto write_csv = [&](const char* path, double center_value) {
    std::ofstream out(path);
    for (int row = 0; row < 5; ++row) {
      for (int col = 0; col < 5; ++col) {
        if (col > 0)
          out << ",";
        out << ((row == 2 && col == 2) ? center_value : -100.0);
      }
      out << "\n";
    }
  };

  auto load_db = [&](const char* path) {
    auto db = std::make_shared<BathyUtmCsvDb>(path);
    db->setCSVSeparator(',');
    db->setDbSpacing(1.0);
    db->setDbRangeEasting(east_start, east_end);
    db->setDbRangeNorthing(north_start, north_end);
    db->setDbTotalValues(5, 5);
    if (!db->finalizeConnection())
      WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                          "bathy utm csv: finalizeConnection failed");
    return db;
  };

  // Sea fixture: cell (2, 2) = -122.5 -> getValue returns abs = 122.5.
  const char* sea_file = "/tmp/woss_unit_bathy_sea.csv";
  write_csv(sea_file, -122.5);
  auto sea_db = load_db(sea_file);
  if (std::abs(sea_db->getValue(c) - 122.5) > 1e-9)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "bathy utm csv: sea depth mismatch");

  // Land fixture: cell (2, 2) = +50.0 -> HUGE_VAL (flag off) / 1e-9 (flag on).
  const char* land_file = "/tmp/woss_unit_bathy_land.csv";
  write_csv(land_file, 50.0);
  auto land_db = load_db(land_file);
  if (land_db->getValue(c) != HUGE_VAL)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "bathy utm csv: land point must report HUGE_VAL");
  land_db->setLandApproximationFlag(true);
  if (std::abs(land_db->getValue(c) - 1e-9) > 1e-12)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "bathy utm csv: land approximation mismatch");

  // Out of range: ~111 km north -> northing beyond north_end (the production
  // path prints a cerr warning; expected test output).
  Coord far_coord(43.59, 10.125);
  if (sea_db->getValue(far_coord) != HUGE_VAL)
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "bathy utm csv: out-of-range coord must report HUGE_VAL");

  // Documented unimplemented writer lock.
  Bathymetry unused = 1.0;
  if (sea_db->insertValue(c, unused))
    WOSS_EXCEPTION_INFO(WossErrorType::WOSS_ERROR_INVALID_PARAM,
                        "bathy utm csv: insertValue must return false (unimplemented)");

  std::remove(sea_file);
  std::remove(land_file);

  std::cout << "BathyUtmCsvDb Tests Passed." << std::endl;
}

int main(int argc, char *argv[]) {
  auto test = make_unique<WossUnitTest>();
  test->run();
  return 0;
}

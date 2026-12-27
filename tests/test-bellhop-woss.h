/* WOSS - World Ocean Simulation System -
 *
 * Copyright (C) 2026 2027 Federico Guerra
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
 * @file   test-bellhop-woss.h
 * @author Federico Guerra
 *
 * @brief Provides the interface for TestBellhopWoss class
 *
 * Provides the interface for the TestBellhopWoss class: a test-only
 * subclass of woss::BellhopWoss that re-exposes all protected
 * BellhopWoss / ACToolboxWoss functions publicly (using-declarations)
 * and adds test helper accessors. It adds no overrides and no data
 * members: every inherited production implementation runs unchanged.
 */


#ifndef TEST_BELLHOP_WOSS_H
#define TEST_BELLHOP_WOSS_H


#include <string>
#include "bellhop-woss.h"


namespace woss {

  /**
  * @brief Test-only BellhopWoss subclass exposing protected functions
  *
  * TestBellhopWoss re-exposes, through using-declarations, every protected
  * method of woss::BellhopWoss and woss::ACToolboxWoss, so that test code
  * holding a TestBellhopWoss pointer can call them. It declares no override
  * and no data member; behavior is inherited verbatim from BellhopWoss.
  **/
  class TestBellhopWoss : public BellhopWoss {

    public:

    /**
    * TestBellhopWoss default constructor. Default constructed objects are not valid
    **/
    TestBellhopWoss() = default;

    /**
    * TestBellhopWoss constructor
    * @param tx const reference to a valid CoordZ object ( transmitter )
    * @param rx const reference to a valid CoordZ object ( receiver )
    * @param start_t const reference to a valid Time object for SSP's averaging purposes ( start date time )
    * @param end_t const reference to a valid Time object for SSP's averaging purposes ( end date time )
    * @param start_freq start frequency [Hz]
    * @param end_freq end frequency [Hz]
    * @param freq_step frequency step [Hz]
    **/
    TestBellhopWoss( const CoordZ& tx, const CoordZ& rx, const Time& start_t, const Time& end_t, double start_freq, double end_freq, double freq_step )
    : BellhopWoss( tx, rx, start_t, end_t, start_freq, end_freq, freq_step ) { }

    TestBellhopWoss( const TestBellhopWoss& copy ) = default;

    TestBellhopWoss( TestBellhopWoss&& tmp ) = default;

    virtual ~TestBellhopWoss() override = default;

    TestBellhopWoss& operator=( const TestBellhopWoss& copy ) = default;

    TestBellhopWoss& operator=( TestBellhopWoss&& tmp ) = default;

    /**
    * Exposes the protected BellhopWoss functions for testing purposes
    **/
    using BellhopWoss::normalizeDbSSP;
    using BellhopWoss::normalizeDbSSP3D;
    using BellhopWoss::resetNormalizedDbSSP;
    using BellhopWoss::initResReader;
    using BellhopWoss::initBox;
    using BellhopWoss::initCfgFiles;
    using BellhopWoss::writeCfgFiles;
    using BellhopWoss::writeAllCfgFiles;
    using BellhopWoss::writeNormalizedSSP;
    using BellhopWoss::writeNormalizedSSP3D;
    using BellhopWoss::writeSediment;
    using BellhopWoss::writeHeader;
    using BellhopWoss::writeTransmitter;
    using BellhopWoss::writeReceiver;
    using BellhopWoss::writeRayOptions;
    using BellhopWoss::writeBox;
    using BellhopWoss::writeBeamBlock;
    using BellhopWoss::writeBathymetryFile;
    using BellhopWoss::writeBathymetryFile3D;
    using BellhopWoss::computeReducedBathyGrid3D;
    using BellhopWoss::writeBeamPatternFile;
    using BellhopWoss::writeAltimetryFile;
    using BellhopWoss::writeAltimetryFile3D;
    using BellhopWoss::removeAllCfgFiles;
    using BellhopWoss::removeCfgFiles;
    using BellhopWoss::checkBoundaries;
    using BellhopWoss::checkDepthOffsets;
    using BellhopWoss::checkAngles;
    using BellhopWoss::checkRangeOffsets;
    using BellhopWoss::checkXyOffsets;
    using BellhopWoss::checkBeamCounts;
    using BellhopWoss::singleTopSediment3D;
    using BellhopWoss::writeTopHalfspaceRecord;

    /**
    * Exposes the protected ACToolboxWoss functions for testing purposes
    **/
    using ACToolboxWoss::checkSSPUnicity;
    using ACToolboxWoss::checkSedimentUnicity;
    using ACToolboxWoss::initRangeVector;
    using ACToolboxWoss::initCoordZVector;
    using ACToolboxWoss::initCoordZGrid3D;
    using ACToolboxWoss::initSedimentMap;
    using ACToolboxWoss::initSedimentMap3D;
    using ACToolboxWoss::initAltimetry;
    using ACToolboxWoss::initAltimetry3D;
    using ACToolboxWoss::isAltimetryValid;
    using ACToolboxWoss::initSSPMap;
    using ACToolboxWoss::computeReducedSSPGrid3D;
    using ACToolboxWoss::initSSPMap3D;
    using ACToolboxWoss::rangeGridValue;
    using ACToolboxWoss::yGrid3DValue;
    using ACToolboxWoss::computeRequiredYRange3D;

    /**
    * Gets the pathname of the Bellhop configuration ( env ) file currently set
    * @returns pathname of the Bellhop configuration file []
    **/
    std::string getBellhopEnvFilePath() const { return bellhop_env_file; }

    /**
    * Gets the pathname of the Bellhop bathymetry file currently set
    * @returns pathname of the Bellhop bathymetry file []
    **/
    std::string getBathymetryFilePath() const { return bathymetry_file; }

    /**
    * Gets the pathname of the Bellhop altimetry file currently set
    * @returns pathname of the Bellhop altimetry file []
    **/
    std::string getAltimetryFilePath() const { return altimetry_file; }

    /**
    * Gets the pathname of the Bellhop beam pattern file currently set
    * @returns pathname of the Bellhop beam pattern file []
    **/
    std::string getBeamPatternFilePath() const { return beam_pattern_file; }

    /**
    * Gets the pathname of the Bellhop SSP matrix file currently set
    * @returns pathname of the Bellhop SSP matrix file []
    **/
    std::string getSspFilePath() const { return ssp_file; }

    /**
    * Gets the pathname of the Bellhop SHD result file currently set
    * @returns pathname of the Bellhop SHD result file []
    **/
    std::string getShdFilePath() const { return shd_file; }

    /**
    * Gets the pathname of the Bellhop ARR result file currently set
    * @returns pathname of the Bellhop ARR result file []
    **/
    std::string getArrFilePath() const { return arr_file; }

    /**
    * Gets the current working path ( per frequency / time / run directory )
    * @returns current working path []
    **/
    std::string getCurrPath() const { return curr_path; }

    /**
    * Gets the normalized SSP matrix in use ( 2D )
    * @returns const reference to the normalized SSP map
    **/
    const NormSSPMap& getNormalizedSspMap() const { return normalized_ssp_map; }

    /**
    * Gets the normalized SSP matrix in use ( 3D )
    * @returns const reference to the 3D normalized SSP map
    **/
    const NormSSPMap3D& getNormalizedSspMap3D() const { return normalized_ssp_map_3d; }

    /**
    * Gets the DB SSP map in use ( 2D, non-normalized )
    * @returns const reference to the SSP map
    **/
    const SSPMap& getSspMap() const { return ssp_map; }

    /**
    * Gets the bottom sediment map in use ( 2D, non-normalized )
    * @returns const reference to the bottom sediment map
    **/
    const SedimentMap& getSedimentMapBottom() const { return sediment_map_bottom; }

    /**
     * Gets the 3D top sediment grid used by the .env top-halfspace record selection
     * @returns const reference to the 3D top sediment grid
     **/
    const SedimentGrid3D& getSedimentGrid3DTop() const { return sediment_grid_3d_top; }

    /**
     * Gets the 2D top sediment grid used by the .env top-halfspace record selection
     * @returns const reference to the 2D top sediment grid
     **/
    const SedimentGrid& getSedimentGridTop() const { return sediment_grid_top; }

    /**
    * Prepares the env-file stream for single-writer tests: creates ( idempotently )
    * the work directory, computes the file pathnames, opens the env file on f_out
    * with the production decimal precision and leaves it OPEN.
    * @param curr_frequency frequency in use [Hz]
    * @param curr_run current run number
    * @returns <i>true</i> if the stream is open, <i>false</i> otherwise
    **/
    bool openCfgStreamForTest( double curr_frequency, int curr_run ) {
      if ( mkWorkDir( curr_frequency, curr_run ) == false )
        return false;

      initCfgFiles( curr_frequency, curr_run );

      f_out.open( bellhop_env_file.c_str() );
      f_out.precision( WOSS_DECIMAL_PRECISION );

      return f_out.is_open();
    }

    /**
    * Closes the env-file stream previously opened by openCfgStreamForTest()
    **/
    void closeCfgStreamForTest() {
      if ( f_out.is_open() )
        f_out.close();
    }

  };

}

#endif /* TEST_BELLHOP_WOSS_H */
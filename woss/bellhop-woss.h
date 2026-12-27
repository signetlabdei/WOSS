/* WOSS - World Ocean Simulation System -
 * 
 * Copyright (C) 2009 2027 Federico Guerra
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
 * @file   bellhop-woss.h
 * @author Federico Guerra
 * 
 * @brief Provides the interface for woss::BellhopWoss class
 *
 * Provides the interface for woss::BellhopWoss class
 */


#ifndef WOSS_BELLHOP_H
#define WOSS_BELLHOP_H


#include <iomanip>
#include <memory>
#include <map>
#include <iostream>
#include <cmath>
#include <definitions.h>
#include <coordinates-definitions.h>
#include <sediment-definitions.h>
#include <transducer-definitions.h>
#include <ssp-definitions.h>
#include "ac-toolbox-arr-asc-reader.h"
#include "ac-toolbox-arr-bin-reader.h"
#include "ac-toolbox-shd-reader.h"
#include "ac-toolbox-woss.h"


namespace woss {

  static constexpr inline double BELLHOP_QUAD_SSP_RANGE_FACTOR = 1.05; /**< Bellhop range factor multiplier, used in SSP quad file */

  /**
   * Bellhop mode selection: 2D (default), 3D (true 3D) or N2D (N x 2D).
   * BELLHOP_2D uses bellhop.exe with rz (range-depth) profiles.
   * BELLHOP_3D uses bellhop3D.exe with xyz (x-y-z) grids and writes the run-type
   * flag '3' at position 6 of the ray options string -> full 3D calculation
   * (horizontal refraction).
   * BELLHOP_N2D uses bellhop3D.exe with xyz (x-y-z) grids, leaving the ray options
   * string as-is -> Bellhop defaults position 6 to '2' -> N x 2D calculation
   * (neglects horizontal refraction).
   */
  enum class BellhopModel {
    BELLHOP_2D = 0, ///< 2D mode (default) — uses bellhop.exe
    BELLHOP_3D,     ///< True 3D mode — uses bellhop3D.exe, with horizontal refraction
    BELLHOP_N2D     ///< N x 2D mode — uses bellhop3D.exe, neglects horizontal refraction
  };

  using NormSSPMap = std::map< double, std::unique_ptr<SSP> >;
  using NormSSPMap3D = std::map<std::pair<int,int>, std::unique_ptr<SSP>>;
  using NSMIter = NormSSPMap::iterator;
  using NSMCIter = NormSSPMap::const_iterator;
  using NSMRIter = NormSSPMap::reverse_iterator;
  using NSMCRIter = NormSSPMap::const_reverse_iterator;

  /*
   * .arr file syntax to be used during parsing
   */
  enum class BellhopArrSyntax {
    BELLHOP_CREATOR_ARR_FILE_SYNTAX_0 = 0, ///< Pre 31 august 2016 syntax, without imaginary time delay
    BELLHOP_CREATOR_ARR_FILE_SYNTAX_1, ///< Post 31 August 2016 syntax, with imaginary time delay
    BELLHOP_CREATOR_ARR_FILE_SYNTAX_2, ///< Post 31 March 2019 syntax, with different header syntax
    BELLHOP_CREATOR_ARR_FILE_INVALID ///< invalid syntax, must always be the last element
  };

  /*
   * .shd file syntax to be used during parsing
   */
  enum class BellhopShdSyntax {
    BELLHOP_CREATOR_SHD_FILE_SYNTAX_0 = 0,
    BELLHOP_CREATOR_SHD_FILE_SYNTAX_1,
    BELLHOP_CREATOR_SHD_FILE_INVALID ///< invalid syntax, must always be the last element
  };

  /**
  * @brief Implempentation of ACToolboxWoss for Bellhop raytracing program
  *
  * BellhopWoss class has the task to create enviromental file, run Bellhop and read its results.
  **/
  class BellhopWoss : public ACToolboxWoss { 

    public:

    static constexpr inline const char* WOSS_BELLHOP_BIN_NAME = "bellhop.exe"; /**< bellhop binary name */

    static constexpr inline const char* WOSS_BELLHOP_3D_BIN_NAME = "bellhop3d.exe"; /**< bellhop binary name */

    static constexpr inline const char* WOSS_BELLHOPCXX_BIN_NAME = "bellhopcxx"; /**< bellhopcxx binary name */ 

    static constexpr inline const char* WOSS_BELLHOPCUDA_BIN_PATH = "bellhopcuda"; /**< bellhopcuda binary path */ 

    static constexpr inline const char* WOSS_BELLHOP3D_BIN_NAME = "bellhop3D.exe"; /**< bellhop3D binary name */

    static constexpr inline int BELLHOP_RUN_TYPE_3D_POS = 6; /**< 1-based position of the '2'/'3' 2D-vs-3D run-type flag inside the quoted ray options string (Bellhop ReadRunType) */

    static constexpr inline char WOSS_ALTIMETRY_TYPE_LONG_SYNTAX = 'L'; /**< 2nd character of altimetry_type selecting the long (bathymetry-style geoacoustic) format */

    /**
     * Reports whether a run-type/beam-type combination is forbidden by the Dec-2026 Bellhop release:
     * paraxial (C/R) and simple Gaussian (S) beams cannot be used for eigenrays or arrivals (A/a/E)
     * — Bellhop ReadRunType fatals with "use geometric beams (G, g, or B)".
     * @param run_type 1st character of the ray-options string (run type)
     * @param beam_type 2nd character of the ray-options string (beam type)
     * @returns <i>true</i> if the combination is forbidden
     **/
    static constexpr inline bool isForbiddenBeamRunType( char run_type, char beam_type ) {
      return ( ( run_type == 'A' || run_type == 'a' || run_type == 'E' )
               && ( beam_type == 'C' || beam_type == 'R' || beam_type == 'S' ) );
    }

    /**
     * Pure selection core for the .env top-halfspace record in 3D: returns the sole Sediment of the
     * grid when it holds exactly ONE distinct sediment type (by getType()), or nullptr when the grid
     * holds zero or more than one distinct type (the caller then writes the air constants). Boundary
     * duplicates and reduced-grid drops never change the distinct-type set, so scanning every cell is
     * faithful to the cells actually written to the .ati.
     * @param grid the 3D top sediment grid (sediment_grid_3d_top layout); nullptr cells are skipped
     * @returns the single distinct Sediment, or nullptr for zero/multiple distinct types
     **/
    static const Sediment* selectSingleTopSediment3D( const SedimentGrid3D& grid );

    /**
     * Pure selection core for the .env top-halfspace record in 2D: returns the sole Sediment of the
     * grid when it holds exactly ONE distinct sediment type (by getType()), or nullptr when the grid
     * holds zero or more than one distinct type (the caller then writes the air constants). Mirrors
     * selectSingleTopSediment3D for the 1D sediment_grid_top layout (one entry per coordz index).
     * @param grid the 2D top sediment grid (sediment_grid_top layout); nullptr cells are skipped
     * @returns the single distinct Sediment, or nullptr for zero/multiple distinct types
     **/
    static const Sediment* selectSingleTopSediment2D( const SedimentGrid& grid );

    /**
    * BellhopWoss default constructor. Default constructed objects are not valid
    **/
    BellhopWoss();

    /**
    * BellhopWoss constructor
    * @param tx const reference to a valid CoordZ object ( transmitter )
    * @param rx const reference to a valid CoordZ object ( receiver )
    * @param start_t const reference to a valid Time object for SSP's averaging purposes ( start date time )
    * @param end_t const reference to a valid Time object for SSP's averaging purposes ( end date time )
    * @param start_freq start frequency [Hz]
    * @param end_freq end frequency [Hz]
    * @param freq_step frequency step [Hz]
    **/
    BellhopWoss(const CoordZ& tx, const CoordZ& rx, const Time& start_t, const Time& end_t, double start_freq, double end_freq, double freq_step ) ;

    BellhopWoss(const BellhopWoss& copy) = default;

    BellhopWoss(BellhopWoss&& tmp) = default;

    virtual ~BellhopWoss() override = default;

    BellhopWoss& operator=(const BellhopWoss& copy) = default;

    BellhopWoss& operator=(BellhopWoss&& tmp) = default;

    /**
    * Gets enviromental data and writes the env file
    * @return <i>true</i> if method was successful, <i>false</i> otherwise
    **/
    virtual bool initialize() override;

    /**
    * Initializes the ShdResReader object for given frequency
    * @param curr_frequency frequency in use [Hz]
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initPressResReader( double curr_frequency );

    /**
    * Initializes the ArrAscResReader or ArrBinResReader object for given frequency
    * @param curr_frequency frequency in use [Hz]
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initTimeArrResReader( double curr_frequency ); 

    /**
    * Runs the channel simulator. It is mandatory to set <b>has_run</b> to <i>true</i> before
    * returning from this function
    * @return <i>true</i> if method was successful, <i>false</i> otherwise
    **/   
    virtual bool run() override;

    /**
    * Performs a time evoulion of all time-dependant parameters
    * @param time_value constant reference to a valid Time object (between start_time and end_time)
    * @return <i>true</i> if method was successful, <i>false</i> otherwise
    **/  
    virtual bool timeEvolve( const Time& time_value ) override;

    /**
    * Checks the validity of Woss
    * @return <i>true</i> if it's valid, <i>false</i> otherwise
    **/
    virtual bool isValid() const override;

    /**
    * Gets the average Pressure value in given rx range-depth box
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a std::unique_ptr to a valid Pressure value; a not valid Pressure if shd_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> getAvgPressure( double frequency, double tx_depth, double start_rx_depth = WOSS_MIN_DEPTH, double start_rx_range = WOSS_MIN_RANGE, double end_rx_depth = WOSS_MAX_DEPTH , double end_rx_range = WOSS_MAX_RANGE ) const;

    /**
    * Gets a Pressure value of given range, depths
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to a valid Pressure value; a not valid Pressure if shd_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> getPressure( double frequency, double tx_depth, double rx_depth, double rx_range ) const;

    /**
    * Gets a TimeArr value for given range, depths
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to a valid TimeArr value; a not valid TimeArr if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<TimeArr> getTimeArr( double frequency, double tx_depth, double rx_depth, double rx_range ) const;

    /**
    * Gets the average TimeArr value in the given rx range-depth box
    * @param frequency frequency [Hz]
    * @param tx_depth transmitter depth [m]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a std::unique_ptr to a valid TimeArr value; a not valid TimeArr if arr_file/shd_file hasn't been read yet
    **/
    virtual std::unique_ptr<TimeArr> getAvgTimeArr( double frequency, double tx_depth, double start_rx_depth = WOSS_MIN_DEPTH, double start_rx_range = WOSS_MIN_RANGE, double end_rx_depth = WOSS_MAX_DEPTH , double end_rx_range = WOSS_MAX_RANGE ) const override;

    /**
    * Gets a TimeArr value for given range, depths and bearing angle theta (Bellhop 3D mode)
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to a valid TimeArr value; a not valid TimeArr if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<TimeArr> getTimeArr( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const;

    /**
    * Gets a Pressure value of given range, depths and bearing angle theta (Bellhop 3D mode)
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to a valid Pressure value; a not valid Pressure if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> getPressure( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const;

    /**
    * Gets the average Pressure value in given rx range-depth box and bearing angle theta (Bellhop 3D mode)
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a valid Pressure value; a not valid Pressure if shd_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> getAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) const;

     /**
     * Sets the thorpe attenuation flag
     * @param flag boolean flag
     * @returns reference to <b>*this</b>
     */
    BellhopWoss& setThorpeAttFlag( bool flag ) { use_thorpe_att = flag; return *this; }

    /**
    * Sets the transmitter mimimum depth offset [m]
    * @param offset 0 <= depth offset <= 0 [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTxMinDepthOffset( double offset ) { tx_min_depth_offset = offset; return *this; }

    /**
    * Sets the transmitter maximum depth offset [m]
    * @param offset 0 <= depth offset <= 0 [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTxMaxDepthOffset( double offset ) { tx_max_depth_offset = offset; return *this; }

    /**
    * Sets the transmitter x offset min [km]
    * @param offset 0 <= offset <= box_x_3d/1000.0 [km]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTxMinXOffset( double offset ) { tx_min_x_offset = offset; return *this; }

    /**
    * Sets the transmitter x offset max [km]
    * @param offset 0 <= offset <= box_x_3d/1000.0 [km]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTxMaxXOffset( double offset ) { tx_max_x_offset = offset; return *this; }

    /**
    * Sets the transmitter y offset min [km]
    * @param offset 0 <= offset <= box_y_3d/1000.0 [km]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTxMinYOffset( double offset ) { tx_min_y_offset = offset; return *this; }

    /**
    * Sets the transmitter y offset max [km]
    * @param offset 0 <= offset <= box_y_3d/1000.0 [km]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTxMaxYOffset( double offset ) { tx_max_y_offset = offset; return *this; }

    /**
    * Sets the number of transmitters
    * @param sources number of transmitters
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTotalTransmitters( int sources ) { total_transmitters = sources; return *this; }

    /**
    * Sets the receiver mimimum depth offset [m]
    * @param offset 0 <= depth offset <= 0 [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setRxMinDepthOffset( double offset ) { rx_min_depth_offset = offset; return *this; }

    /**
    * Sets the receiver maximum depth offset [m]
    * @param offset 0 <= depth offset <= 0 [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setRxMaxDepthOffset( double offset ) { rx_max_depth_offset = offset; return *this; }
    
    /**
    * Sets the receiver mimimum range offset [m]
    * @param offset -total_distance <= range offset <= total_distance [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setRxMinRangeOffset( double offset ) { rx_min_range_offset = offset; return *this; }
    
    /**
    * Sets the receiver maximum depth offset [m]
    * @param offset -total_distance <= range offset <= total_distance [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setRxMaxRangeOffset( double offset ) { rx_max_range_offset = offset; return *this; }

    /**
    * Sets the number of receiver depths
    * @param number number of receiver depths
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setRxTotalDepths( int number ) { total_rx_depths = number; return *this; }

    /**
    * Sets the number of receiver ranges
    * @param number number of receiver ranges
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setRxTotalRanges( int number ) { total_rx_ranges = number; return *this; }

    /**
    * Sets the number of launched rays
    * @param number number of launched rays (>= 0)
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setRaysNumber( int number ) { total_rays = number; return *this; }

    /**
    * Sets the mimimum launch angle for all BellhopWoss that will be created
    * @param angle number of launched rays (>= 0)
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setMinAngle( double angle ) { min_angle = angle; return *this; }

    /**
    * Sets the maximum launch angle for all BellhopWoss that will be created
    * @param angle number of launched rays (>= 0)
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setMaxAngle( double angle ) { max_angle = angle; return *this; }

    /**
    * Sets the maximum depth for Bellhop rays
    * @param depth maximum ray depth [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBoxDepth( double depth ) { box_depth = depth; return *this; }

    /**
    * Sets the maximum range for Bellhop rays
    * @param range maximum ray range [m]
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBoxRange( double range ) { box_range = range; return *this; }

    /**
    * Sets the path of bellhop program
    * @param path filesystem path
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBellhopPath( const std::string& path ) { bellhop_path = path; return *this; }

    /**
    * Sets the bellhop binary name
    * @param name binary name
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBellhopBinName( const std::string& name ) { bellhop_bin_name = name; return *this; }

    /**
    * Sets the Bellhop model (2D, 3D or N2D)
    * @param mode Bellhop model
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBellhopModel( BellhopModel mode ) { model_type = mode; return *this; }

    /**
    * Sets the x extent of the 3D computational box [m]
    * @param value x extent
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBoxX3D( double value ) { box_x_3d = value; return *this; }

    /**
    * Sets the y extent of the 3D computational box [m]
    * @param value y extent
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBoxY3D( double value ) { box_y_3d = value; return *this; }

    /**
    * Sets the bellhop arr file syntax
    * @param syntax syntax to be used
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBellhopArrSyntax( BellhopArrSyntax syntax ) { bellhop_arr_syntax = syntax; return *this; }
    
    /**
    * Sets the bellhop shd file syntax
    * @param syntax syntax to be used
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBellhopShdSyntax( BellhopShdSyntax syntax ) { bellhop_shd_syntax = syntax; return *this; }
    
    /**
    * Sets the beam option string . See Bellhop documentation for more info
    * @param options beam options ( G, C, R , B)
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBeamOptions( const std::string& options ) { beam_options = options; return *this; }

    /**
    * Sets the Bellhop run mode string. See Bellhop documentation for more info
    * @param mode Bellhop run mode ( A, a , C, I , S) 
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBhMode( const std::string& mode );

    /**
    * Sets the bathymetry type ( L, C). See Bellhop documentation for more info
    * @param type beam options
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBathymetryType( const std::string& type ) { bathymetry_type = type; return *this; }

    /**
    * Sets the bathymetry write method (S, D)
    * @param type beam options
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBathymetryMethod( const std::string& type ) { bathymetry_method = type; return *this; }

    /**
    * Sets the altimetry type. The value is a 1-2 character code: the first character is the
    * geometry ('R' regular or 'C' curvilinear) and the optional second character is the line
    * format ('L' long format with geoacoustic parameters, 'S' short format with range only).
    * In 3D mode the first character is mandatory and must be 'R' or 'C'; in 2D mode an omitted
    * second character defaults to 'S'. See Bellhop documentation for more info
    * @param type beam options
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setAltimetryType( const std::string& type ) { altimetry_type = type; return *this; }

    /**
    * Sets the transducer type. See TransducerDbCreator for more info
    * @param ptr tranducer type
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setTransducer( std::unique_ptr<Transducer> ptr ) { transducer = std::move(ptr); return *this; }

    /**
    * Maximum number of depth steps accepted by setTransformSSPDepthSteps: a larger value
    * is clamped to it (with a debug warning). The written Bellhop SSP grid carries one
    * entry per step, so the configuration files and the run time grow linearly with the
    * step count; 10000 steps give ~2 m resolution on a 5500 m-deep ocean profile.
    **/
    static constexpr inline int MAX_TRANSFORM_SSP_DEPTH_STEPS = ( 10000 );

    /**
    * Sets the number of equally-spaced depth steps of the normalized SSP grid written
    * to Bellhop (one SSP entry per step; the profiles are linearly resampled between
    * their original depth nodes). Use a REALISTIC number (tens to a few hundreds for
    * typical profiles): values above MAX_TRANSFORM_SSP_DEPTH_STEPS are clamped to it
    * (debug warning); values <= 0 (e.g. the BELLHOP_NOT_SET sentinel) disable the
    * normalization transform: the written grid keeps the original depth nodes (truncated
    * to the water column) only when the SSP map is already a normalized matrix (all
    * profiles share the same depth structure); otherwise it degrades to a single-profile
    * grid (clone of the first profile).
    * @param depth_steps number of depth steps (clamped to MAX_TRANSFORM_SSP_DEPTH_STEPS)
    * @return reference to <b>*this</b>
    **/
    BellhopWoss& setTransformSSPDepthSteps( int depth_steps ) {
      if ( depth_steps > MAX_TRANSFORM_SSP_DEPTH_STEPS ) {
        if ( debug )
          std::cout << "BellhopWoss::setTransformSSPDepthSteps() depth_steps = " << depth_steps
                    << " clamped to MAX_TRANSFORM_SSP_DEPTH_STEPS = " << MAX_TRANSFORM_SSP_DEPTH_STEPS << std::endl;
        depth_steps = MAX_TRANSFORM_SSP_DEPTH_STEPS;
      }
      transform_ssp_depth_steps = depth_steps;
      return *this;
    }

    /**
    * Sets the transmitter beam pattern
    * @param init_bearing initial bearing of the beam pattern
    * @param vert_rot vertical rotation of the beam pattern
    * @param horiz_rot horizontal rotation of the beam pattern
    * @param mult multiplicative constant
    * @param add additive constant
    * @return reference to <b>*this</b>
    */
    BellhopWoss& setBeamPatternParam( double init_bearing, double vert_rot = 0.0, double horiz_rot = 0.0, double mult = 1.0, double add = 0.0 ) {
      bp_initial_bearing = init_bearing; bp_vertical_rotation = vert_rot; bp_horizontal_rotation = horiz_rot;
      bp_mult_costant = mult; bp_add_costant = add; return *this; }

    /**
     * Gets the thorpe attenuation flag
     * @returns boolean flag
     */
    bool getThorpeAttFlag() const { return use_thorpe_att; }

    /**
    * Gets the transmitter mimimum depth offset [m]
    * @returns depth offset [m]
    */
    double getTxMinDepthOffset() const { return tx_min_depth_offset; }

    /**
    * Gets the transmitter maximum depth offset [m]
    * @returns depth offset [m]
    */
    double getTxMaxDepthOffset() const { return tx_max_depth_offset; }

    /**
    * Gets the number of transmitters
    * @returns number of transmitters
    */
    int getTotalTransmitters() const { return total_transmitters; }

    /**
    * Gets the receiver mimimum depth offset [m]
    * @returns depth offset [m]
    */
    double getRxMinDepthOffset() const { return rx_min_depth_offset; }

    /**
    * Gets the receiver maximum depth offset [m]
    * @returns depth offset [m]
    */
    double getRxMaxDepthOffset() const { return rx_max_depth_offset; }

    /**
    * Gets the receiver mimimum range offset [m]
    * @returns range offset [m]
    */
    double getRxMinRangeOffset() const { return rx_min_range_offset; }

    /**
    * Gets the receiver maximum range offset [m]
    * @returns range offset [m]
    */
    double getRxMaxRangeOffset() const { return rx_max_range_offset; }

    /**
    * Gets the total number of receiver depths
    * @returns number of receiver depths
    */
    int getRxTotalDepths() const { return total_rx_depths; }

    /**
    * Gets the total number of receiver ranges
    * @returns number of receiver ranges
    */
    int getRxTotalRanges() const { return total_rx_ranges; }

    /**
    * Gets the total number of launched angles
    * @returns number of launched angles
    */
    int getRaysNumber() const { return total_rays; }

    /**
    * Gets the minimum launch angle
    * @returns minimum launch angle
    */
    double getMinAngle() const { return min_angle; }

    /**
    * Gets the maximum launch angle
    * @returns maximum launch angle
    */
    double getMaxAngle() const { return max_angle; }

    /**
    * Gets the maximum ray depth
    * @returns maximum ray depth
    */
    double getBoxDepth() const { return box_depth; }
    
    /**
    * Gets the maximum ray range
    * @returns maximum ray range
    */
    double getBoxRange() const { return box_range; }

    /**
    * Gets the Bellhop model (2D, 3D or N2D)
    * @returns current bellhop model
    */
    BellhopModel getBellhopModel() const { return model_type; }

    /**
    * Gets the x extent of the 3D computational box [m]
    * @returns box x_component extend for 3D [m]
    */
    double getBoxX3D() const { return box_x_3d; }

    /**
    * Gets the y extent of the 3D computational box [m]
    * @returns box y_component extend for 3D [m]
    */
    double getBoxY3D() const { return box_y_3d; }

    /**
    * Returns the depth steps (and possibly transform) of all SSP in use
    * @return transformed SSP depth steps
    */ 
    int getTransformSSPDepthSteps() const  { return transform_ssp_depth_steps; }

    /**
    * Gets the path of bellhop program
    * @return path of bellhop program
    */
    std::string getBellhopPath() const { return bellhop_path; }

    /**
    * Gets the bellhop binary name
    * @return bellhop binary name
    */
    std::string getBellhopBinName() const { return bellhop_bin_name; }

   /**
    * Gets the .arr file sintax
    * @return arr file syntax
    */
    BellhopArrSyntax getBellhopArrSyntax() const { return bellhop_arr_syntax; }

   /**
    * Gets the .shd file sintax
    * @return shd file syntax
    */
    BellhopShdSyntax getBellhopShdSyntax() const { return bellhop_shd_syntax; }

    /**
    * Gets the beam option string
    * @returns std::string
    */
    std::string getBeamOptions() const { return beam_options; }

    /**
    * Gets bathymetry type string
    * @returns std::string
    */
    std::string getBathymetryType() const { return bathymetry_type; }

    /**
    * Gets bathymetry write method string
    * @returns std::string
    */
    std::string getBathymetryMethod() const { return bathymetry_method; }

    /**
    * Gets altimetry type string
    * @returns std::string
    */
    std::string getAltimetryType() const { return altimetry_type; }

    /**
    * Gets current Trasducer
    * @returns unique_ptr to a Transducer
    */
    std::unique_ptr<Transducer> getTransducer() const { return transducer->clone(); }

    /**
    * Checks the validity of Bellhop run mode
    * @return <i>true</i> if it's valid, <i>false</i> otherwise
    **/
    bool isValidBhMode( const std::string& ) const ;

    /**
    * Signals if the instance is using Bellhop in SHD mode ( C, S , I)
    * @return <i>true</i> if it is using it, <i>false</i> otherwise
    */
    bool usingPressMode() const { return using_press_mode; }

    /**
    * Signals if the instance is using Bellhop in ARR mode ( A, a)
    * @return <i>true</i> if it is using it, <i>false</i> otherwise
    */
    bool usingTimeArrMode() const { return using_time_arrival_mode; }

    /**
    * Signals if the instance is using Bellhop with SSP matrix file
    * @return <i>true</i> if it is using it, <i>false</i> otherwise
    */
    bool usingSSPFile() const { return using_ssp_file; }

    /**
     * Returns true if the instance runs the 3D (xyz-grid) pipeline, i.e. model
     * BELLHOP_3D (true 3D) or BELLHOP_N2D (N x 2D); both run bellhop3d.exe.
     * @returns <i>true</i> if in 3D mode, <i>false</i> otherwise
     **/
    virtual bool is3DMode() const override { return model_type == BellhopModel::BELLHOP_3D || model_type == BellhopModel::BELLHOP_N2D; }

    protected:

    /**
     * let bellhop calculate thorpe attenuation
     **/
    bool use_thorpe_att;
    
    /**
    * Bellhop beam options ( G, C, R, B )
    **/
    std::string beam_options;
    
    /**
    * Bathymetry type ( L, C )
    **/
    std::string bathymetry_type;

    /**
    * Bathymetry write method ( S, D )
    **/
    std::string bathymetry_method;

    /**
    * Bellhop Altimetry type. The value is a 1-2 character code: the first character is the
    * geometry ('R' regular or 'C' curvilinear) and the optional second character is the line
    * format ('L' long format with geoacoustic parameters, 'S' short format with range only).
    * In 3D mode the first character is mandatory and must be 'R' or 'C'; in 2D mode an omitted
    * second character defaults to 'S'. See Bellhop documentation for more info     
    **/
    std::string altimetry_type;    
    
    /**
    * Bellhop run mode ( A, a, C, I, S )
    **/
    std::string bellhop_op_mode;

    /**
    * Pathname of Bellhop configuration file
    **/ 
    std::string bellhop_env_file;

    /**
    * Pathname of Bellhop bathymetry file
    **/ 
    std::string bathymetry_file;
    
    /**
    * Pathname of Bellhop altimetry file
    **/ 
    std::string altimetry_file;
    
    /**
    * Pathname of Bellhop beam pattern file
    **/     
    std::string beam_pattern_file;

    /**
    * Pathname of Bellhop SSP file
    **/ 
    std::string ssp_file;

    /**
    * Pathname of Bellhop SHD file
    **/ 
    std::string shd_file;

    /**
    * Pathname of Bellhop ARR file
    **/ 
    std::string arr_file;

    /**
    * Pathname of Bellhop program
    **/
    std::string bellhop_path;

    /**
    * Bellhop binary name
    **/
    std::string bellhop_bin_name;
    
    /**
     * .arr file syntax to be used during file parsing
     */
    BellhopArrSyntax bellhop_arr_syntax;

    /**
     * .shd file syntax to be used during file parsing
     */
    BellhopShdSyntax bellhop_shd_syntax;

    /**
    * Current working path
    **/    
    std::string curr_path;
    
    std::string transducer_type;

    /**
    * Transmitter minimum depth offset [m]
    **/  
    double tx_min_depth_offset;

    /**
    * Transmitter maximum depth offset [m]
    **/ 
    double tx_max_depth_offset;

    /**
    * Transmitter x offset min [km]
    **/  
    double tx_min_x_offset;

    /**
    * Transmitter x offset max [km]
    **/    
    double tx_max_x_offset;

    /**
    * Transmitter y offset min [km]
    **/  
    double tx_min_y_offset;

    /**
    * Transmitter y offset max [km]
    **/    
    double tx_max_y_offset;

    /**
    * Number of transmitter
    **/  
    int total_transmitters;

    /**
    * Number of receiver depths
    **/  
    int total_rx_depths;

    /**
    * Receiver minimum depth offset [m]
    **/
    double rx_min_depth_offset;

    /**
    * Receiver maximum depth offset [m]
    **/
    double rx_max_depth_offset;

   /**
    * Number of receiver ranges.
    *
    * On some configuration (linux distribution / cpu ) bellhop will output an empty file
    * with a value of <i>total_rx_ranges</i> = 1.
    **/  
    int total_rx_ranges;

    /**
    * Receiver minimum range offset [m]
    **/
    double rx_min_range_offset;

    /**
    * Receiver maximum range offset [m]
    **/
    double rx_max_range_offset;

    /**
    * Number of launched rays
    **/ 
    int total_rays;

    /**
    * Minimum launching angle [decimal degrees]
    **/ 
    double min_angle;

    /**
    * Maximum launching angle [decimal degrees]
    **/ 
    double max_angle;

    /**
    * Minimum depth of normalized SSP matrix [m]
    **/ 
    double min_normalized_ssp_depth;

    /**
    * Maximum depth of normalized SSP matrix [m]
    **/ 
    double max_normalized_ssp_depth;

    /**
    * Depth steps of all SSP involved
    **/ 
    int curr_norm_ssp_depth_steps;

    /**
    * transformed SSP depth steps. Set <= 0 in order to disable the feature.
    **/ 
    int transform_ssp_depth_steps;

    /**
    * Transmitter beam pattern
    **/
    std::unique_ptr<Transducer> transducer;
    
    double bp_initial_bearing;
    
    double bp_vertical_rotation;
    
    double bp_horizontal_rotation;
    
    double bp_mult_costant;
    
    double bp_add_costant;

    bool using_ssp_file;

    bool using_press_mode;

    bool using_time_arrival_mode;

    /**
    * SSP matrix normalized for Bellhop requirements (same depths and same depth-steps for all SSP involved)
    **/ 
    NormSSPMap normalized_ssp_map;

    /**
    * 3D SSP matrix normalized for Bellhop requirements, keyed by (y_index, range_index)
    **/ 
    NormSSPMap3D normalized_ssp_map_3d;

    /**
    * SSP matrix normalized and randomized for Bellhop requirements (same depths and same depth-steps for all SSP involved)
    **/
    NormSSPMap randomized_ssp_map;

    /**
    * 3D SSP matrix normalized and randomized for Bellhop requirements, keyed by (y_index, range_index)
    **/
    NormSSPMap3D randomized_ssp_map_3d;

    /**
    * Bellhop box depth [m]
    **/ 
    double box_depth;

    /**
    * Bellhop box range [m]
    **/ 
    double box_range;

    /**
    * Bellhop model (2D, 3D or N2D)
    **/ 
    BellhopModel model_type;

    /**
    * x extent of the 3D computational box [m]
    **/ 
    double box_x_3d;
    
    /**
    * y extent of the 3D computational box [m]
    **/ 
    double box_y_3d;
    
    /**
    * ofstream for file writing
    **/
    std::ofstream f_out;

    /**
     * Reduced (non-lossy) x indices kept for the 3D bathymetry matrix: always the two grid
     * endpoints (0 and last) plus every interior index that is a change-point. For the short
     * format ('S') a change-point is where depth differs from an x neighbour for any y-row; for
     * the long format ('L') it also includes where the sediment province differs.
     **/
    std::vector<int> bathy_x_reduced_indices_3d;

    /**
     * Reduced (non-lossy) y indices kept for the 3D bathymetry matrix (symmetric to x).
     **/
    std::vector<int> bathy_y_reduced_indices_3d;

    /**
    * Returns the amplitude divisor for the Monte-Carlo averaging of the
    * multi-run results: total_runs when the SHD reader family is active
    * (the readers merge the per-run pressures coherently into one cell, so
    * dividing the amplitudes by total_runs yields the mean field, which
    * converges to the true field), and sqrt(total_runs) when the ARR reader
    * family is active (the jittered per-run arrivals coexist as separate
    * entries — an incoherent merge whose power scales with total_runs — so
    * dividing the amplitudes by sqrt(total_runs) keeps the averaged power
    * equal to the single-run power)
    * @returns the amplitude divisor [dimensionless]
    **/
    virtual double getMcAmplitudeDivisor() const;

    /**
    * Normalizes the SSP matrix for Bellhop requirements (same depths and same depth-steps for all SSP involved)
    **/
    virtual void normalizeDbSSP();

    /**
    * Normalizes the 3D SSP matrix for Bellhop requirements (same depths and same depth-steps for all SSP involved)
    **/
    virtual void normalizeDbSSP3D();

    /**
     * Deletes all normalized SSPs
     **/    
    virtual void resetNormalizedDbSSP();

    /**
    * Initializes the ResReader object for given frequency
    * @param curr_frequency frequency in use [Hz]
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    bool initResReader( double curr_frequency );

    /**
    * Initializes the Bellhop box
    * @param depth box depth [m]
    * @param range box range [m]
    **/
    void initBox( double depth, double range );

    /**
    * Initializes the configuration file(s)
    * @param curr_frequency frequency in use [Hz]
    * @param curr_run current run number
    **/
    void initCfgFiles( double curr_frequency, int curr_run );

    /**
    * Writes the configuration file(s)
    * @param curr_frequency frequency in use [Hz]
    * @param curr_run current run number
    **/
    void writeCfgFiles( double curr_frequency, int curr_run ); 

    /**
    * Writes all configuration files
    **/
    void writeAllCfgFiles(); 

    /**
    * Writes the normalized SSP matrix in the configuration file(s).
    * The inline .env SSP depth records carry ALL six columns read by Bellhop ReadSSP
    * ("z c betaR rho alphaI betaI"; the four trailing items are the water defaults
    * 0.0 1.0 0.0 0.0).
    * @param curr_run current run number
    **/  
    void writeNormalizedSSP( int curr_run );

    /**
    * Writes the normalized SSP matrix in the configuration file(s).
    * The inline .env SSP depth records carry ALL six columns read by Bellhop ReadSSP
    * ("z c betaR rho alphaI betaI"; the four trailing items are the water defaults
    * 0.0 1.0 0.0 0.0). The .ssp matrix file ('H' format) is unaffected.
    * @param curr_run current run number
    **/  
    void writeNormalizedSSP3D( int curr_run );

    /**
    * Writes the db Sediment in the configuration file(s)
    **/  
    void writeSediment();

    /**
    * Writes the header in the configuration file(s)
    * @param curr_frequency frequency in use [Hz]
    * @param curr_run current run number
    **/
    void writeHeader( double curr_frequency, int curr_run );

    /**
    * Writes the transmitter info in the configuration file(s)
    **/ 
    void writeTransmitter();

    /**
    * Writes the receiver info in the configuration file(s)
    **/ 
    void writeReceiver(); 

    /**
    * Writes the ray options in the configuration file(s)
    **/ 
    void writeRayOptions();

    /**
    * Writes the box options in the configuration file(s)
    **/ 
    void writeBox();

    void writeBeamBlock(); 

    /**
    * Writes db created bathymetry in the configuration file(s)
    **/ 
    void writeBathymetryFile();

     /**
    * Writes db created bathymetry in the configuration file(s)
    **/ 
    void writeBathymetryFile3D();   

    /**
     * Computes bathy_x_reduced_indices_3d / bathy_y_reduced_indices_3d from coordz_grid_3d and
     * sediment_grid_3d_bottom (endpoints always kept + interior change-points). Format-dependent: uses
     * depth only for short ('S'), depth + sediment for long ('L'). Requires coordz_grid_3d,
     * sediment_grid_3d_bottom, x_vec_3d and y_vec_3d to be populated (via ACToolboxWoss::initialize()).
     **/
    void computeReducedBathyGrid3D();
  
    /**
    * Writes transmitter beam pattern file(s)
    **/ 
    void writeBeamPatternFile(); 
    
    /**
    * Writes db created altimetry in the configuration file(s).
    * The file is written only if the altimetry is valid ( isAltimetryValid() ):
    * in 2D mode the 2D altimetry profile ( altimetry_value )
    * @param curr_run current run number
    **/ 
    void writeAltimetryFile( int curr_run );

    /**
    * Writes db created altimetry in the configuration file(s).
    * The file is written only if the altimetry is valid ( isAltimetryValid() ):
    * in 3D mode the Cartesian altimetry grid ( altimetry_3d ) in the Bellhop 3D 
    * regular-grid format ( type code 'RS' : nx/ny headers in km, then one line 
    * per y-row with nx altimetry values in meters ), 
    * requiring all the 3D altimetry lines to be set and valid.
    * Each y-row profile is keyed by the along-row grid coordinate and its values are
    * resolved at each cell's TRUE generator distance (initAltimetry3D), so the cell of
    * y-row j is sampled at x_vec_3d[rx_actual[i]] — the exact profile key — and a
    * circle-symmetric map centered anywhere (tx or an off-center generator) is written
    * as its exact circular intersection with every y-row.
    * @param curr_run current run number
    **/ 
    void writeAltimetryFile3D( int curr_run );

    /**
    * Writes all configuration files
    **/
    void removeAllCfgFiles();

    /**
    * Removes the configuration file(s)
    * @param curr_frequency frequency in use [Hz]
    * @param curr_run current run number
    **/
    void removeCfgFiles( double curr_frequency, int curr_run );

    /**
    * Checks parameters passed by a WossManager request and modifies them in place if they are not consistent with data
    * @param frequency frequency [Hz]
    * @param tx_depth transmitter depth [m]
    * @param rx_start_depth receiver start depth [m]
    * @param rx_start_range receiver start range [m]
    * @param rx_end_depth receiver end depth [m]
    * @param rx_end_range receiver end range [m]
    **/ 
    void checkBoundaries( double& frequency, double& tx_depth, double& rx_start_depth, double& rx_start_range, double& rx_end_depth, double& rx_end_range ) const;

    /**
    * Checks the consistency of tx and rx depth offsets and modifies them if needed
    **/ 
    void checkDepthOffsets();

    /**
    * Checks the consistency of input offsets and modifies them if needed
    * @param coords 3-D coordinates of the point to be tested
    * @param min_offset min offset to be tested [m]
    * @param max_offset max offset to be tested [m]
    * @param min_depth_value min depth value of point to be tested [m]
    * @param max_depth_value max depth value of point to be tested [m]
    **/ 
    void checkDepthOffsets( const CoordZ& coords, double& min_offset, double& max_offset, double min_depth_value, double max_depth_value );

    /**
    * Checks the consistency of given launching angle and modifies them if needed
    **/ 
    void checkAngles();

    /**
     * Enforces the Bellhop beam-count contract before any file is written:
     * clamps total_rays == 1 to 2 (field runs need >= 2 distinct beam angles; the <= 0
     * BELLHOP_NOT_SET sentinel means "automatic" and is left untouched), and aborts (exit(1))
     * on forbidden beam/run-type combinations (isForbiddenBeamRunType).
     **/
    void checkBeamCounts();

    /**
     * Returns the sole top sediment of sediment_grid_3d_top when exactly one distinct type is
     * present, else nullptr (see selectSingleTopSediment3D).
     * @returns the single distinct top Sediment, or nullptr
     **/
    const Sediment* singleTopSediment3D() const;

    /**
     * Returns the sole top sediment of sediment_grid_top when exactly one distinct type is
     * present, else nullptr (see selectSingleTopSediment2D).
     * @returns the single distinct top Sediment, or nullptr
     **/
    const Sediment* singleTopSediment2D() const;

    /**
     * Writes the .env top-halfspace record (the line TopBot reads for BC 'A':
     * "0.0 alphaR betaR rho alphaI betaI  /") on f_out, immediately after the OPTIONS1 line.
     * 2D: singleTopSediment2D() values when exactly one distinct top sediment type exists,
     * 3D: singleTopSediment3D() values when exactly one distinct top sediment type exists,
     * else the air constants (a long 2D .ati overrides the record per segment anyway).
     * The record properties describe the TOP HALF-SPACE only: they must never reach the
     * water column — this is neutralized by the six-column inline SSP records written by
     * writeNormalizedSSP() / writeNormalizedSSP3D().
     **/
    void writeTopHalfspaceRecord();

    /**
    * Checks the consistency of rx range offsets and modifies them if needed
    **/ 
    void checkRangeOffsets();

    /**
    * Checks the consistency of tx x and y offsets against the 3D box and aborts if out of bounds
    **/ 
    void checkXyOffsets();

  };

  //inline functions
  //////////
  inline bool BellhopWoss::isValidBhMode( const std::string& mode ) const {
    return (  mode == "a" || mode == "A" || mode == "C" || mode == "I" || mode == "S" );
  }

  inline void BellhopWoss::initBox( double depth, double range ) {
    if(box_depth < 0) //box depth not set by user - default to depth + 10%
      box_depth = depth + depth / 10.0;

    if(box_range < 0) //box range not set by user - default to range + 10%
      box_range = range + range / 10.0;

    if (box_x_3d < 0) //box 3D range not set by user - default to range + 10%
      box_x_3d = range + range / 10.0;

    if (box_y_3d < 0) //box Y range not set by user - default to y_range_3d / 2.0
      box_y_3d = y_range_3d / 2.0;

    
    if (is3DMode() == true) {
      const double x_margin = box_x_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR;
      const double y_margin = box_y_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR;

      // Safety net: the SSP boundary uses box_y_3d, so exit with error if the y-data extent
      // (y_range_3d/2) no longer matches the y-box within a small tolerance.
      if ( std::abs( y_range_3d / 2.0 - box_y_3d ) > 1.0e-3 ) {
        std::cerr << "BellhopWoss(" << woss_id << ")::initBox() ERROR: y-data extent (y_range_3d/2 = "
                  << (y_range_3d / 2.0) << " m) does not match y-box (box_y_3d = " << box_y_3d << " m); "
                  << "the 3D SSP field may not cover the whole y-box." << std::endl;
        std::exit(1);
      }

      // Guard : back()/front() on empty vectors is UB — skip the margin check
      // while a 3D coordinate vector is not populated yet.
      if ( x_vec_3d.empty() == false && y_vec_3d.empty() == false
           && !( x_margin > std::max(x_vec_3d.back(), -x_vec_3d.front())
          && y_margin > std::max(y_vec_3d.back(), -y_vec_3d.front())) ) {
        std::cerr << "BellhopWoss(" << woss_id << ")::initBox() ERROR: " 
                  << "x_margin = " << x_margin << "; max x = " << (std::max(x_vec_3d.back(), -x_vec_3d.front())) 
                  << "; y_margin = " << y_margin << "; max y = " << (std::max(y_vec_3d.back(), -y_vec_3d.front())) 
                  << std::endl;
        std::exit(1);
      }
    }
  }

  inline void BellhopWoss::writeSediment() {
    f_out << "\'A*\' 0.0" << std::setw(30) << "! BOTTOM TYPE" << std::endl
          << max_normalized_ssp_depth << " " 
          << (is3DMode() == true ? sediment_map_3d_bottom.begin()->second->getStringValues() : sediment_map_bottom.begin()->second->getStringValues()) 
          <<  "  /  ! " << (is3DMode() == true? sediment_map_3d_bottom.begin()->second->getType() : sediment_map_bottom.begin()->second->getType()) << " BOTTOM TYPE " << std::endl;
  }

  inline void BellhopWoss::writeHeader( double curr_frequency, int curr_run ) {
    f_out.precision(WOSS_DECIMAL_PRECISION);
    f_out << "\'BELLHOP - woss id = " << woss_id << "; run = " << curr_run 
          << "; tx(" << tx_coordz.getLatitude() << "," << tx_coordz.getLongitude() << "," << tx_coordz.getDepth() << ")"
          << "; rx(" << rx_coordz.getLatitude() << "," << rx_coordz.getLongitude() << "," << rx_coordz.getDepth() << ")"
          << "; dist = " << total_distance << "\'" << std::endl
          << curr_frequency << std::setw(30) << "! FREQUENCY [HZ]" << std::endl
          << 1 << std::setw(30) << "! NMEDIA" << std::endl;
  }

  inline void BellhopWoss::writeTransmitter() {
    // SOURCE X COORDINATES (3D only): total_transmitters points from 0+tx_min_x_offset to 0+tx_max_x_offset
    if (is3DMode() == true) {
      f_out << total_transmitters << "  " << "/  ! SOURCE X COORDINATES" << std::endl;
      for (int i = 0; i < total_transmitters; ++i) {
        double curr_x = (total_transmitters == 1)
          ? tx_min_x_offset
          : tx_min_x_offset + i * (tx_max_x_offset - tx_min_x_offset) / (total_transmitters - 1);
        f_out << " " << curr_x;
      }
      f_out << "  /" << std::endl;
    }
    // SOURCE Y COORDINATES (3D only): total_transmitters points from 0+tx_min_y_offset to 0+tx_max_y_offset
    if (is3DMode() == true) {
      f_out << total_transmitters << "  " << "/  ! SOURCE Y COORDINATES" << std::endl;
      for (int i = 0; i < total_transmitters; ++i) {
        double curr_y = (total_transmitters == 1)
          ? tx_min_y_offset
          : tx_min_y_offset + i * (tx_max_y_offset - tx_min_y_offset) / (total_transmitters - 1);
        f_out << " " << curr_y;
      }
      f_out << "  /" << std::endl;
    }
    // NUMBER OF SOURCES + SOURCES' DEPTHS (2D and 3D): total_transmitters points from
    // tx_coordz.getDepth()+tx_min_depth_offset to tx_coordz.getDepth()+tx_max_depth_offset
    f_out << total_transmitters << std::setw(30) << "! NUMBER OF SOURCES" << std::endl;
    for (int i = 0; i < total_transmitters; ++i) {
      double curr_depth = (total_transmitters == 1)
        ? (tx_coordz.getDepth() + tx_min_depth_offset)
        : (tx_coordz.getDepth() + tx_min_depth_offset
             + i * (tx_max_depth_offset - tx_min_depth_offset) / (total_transmitters - 1));
      f_out << " " << curr_depth;
    }
    f_out << "  " << "/  ! "
          << (total_transmitters == 1 ? "SOURCE'S DEPTH" : "SOURCES' DEPTHS") << std::endl;
  }

  inline void BellhopWoss::writeReceiver() {
    f_out << total_rx_depths << std::setw(30) << "! NUMBER OF RX DEPTH(S)" << std::endl;
    if (total_rx_depths == 1) 
      f_out << rx_coordz.getDepth() + rx_min_depth_offset << "  " << "/" << std::setw(30) << "! RX'S DEPTH" << std::endl;
    else 
      f_out << rx_coordz.getDepth() + rx_min_depth_offset << "  " << rx_coordz.getDepth() + rx_max_depth_offset << "  " << "/" 
            << std::setw(30) << "! RX'S DEPTHS" << std::endl;

    f_out << total_rx_ranges << std::setw(30) << "!NUMBER OF RX RANGE(S)" << std::endl;
    if (total_rx_ranges == 1) 
      f_out << ((total_great_circle_distance + rx_min_range_offset) / 1000.0) << "  " << "/" << std::setw(30) << "! RX'S RANGE" << std::endl;
    else 
      f_out << ((total_great_circle_distance + rx_min_range_offset) / 1000.0) << "  " << ((total_great_circle_distance + rx_max_range_offset)/1000.0) << "  " << "/" 
            << std::setw(30) << "! RX'S RANGES" << std::endl;

    if (is3DMode() == true) {
      f_out << total_theta_steps_rx_3d << "  " << "/  ! NUMBER OF RECEIVER BEARING ANGLES" << std::endl;
      
      if (total_theta_steps_rx_3d == 1) {
        f_out << min_theta_rx_3d << "  " << "/  ! RECEIVER BEARING ANGLE" << std::endl;
      }
      else {
        f_out << min_theta_rx_3d << "  " << max_theta_rx_3d << "  " << "/  ! RECEIVER BEARING ANGLES" << std::endl;
      }
    }
  }

  inline void BellhopWoss::writeRayOptions() {
    std::string ray_options = bellhop_op_mode + beam_options;

    if ( transducer != nullptr && transducer->isValid() )
      ray_options += "*";

    if ( model_type == BellhopModel::BELLHOP_3D ) {
      if ( ray_options.length() < static_cast<std::size_t>(BELLHOP_RUN_TYPE_3D_POS) )
        ray_options += std::string(static_cast<std::size_t>(BELLHOP_RUN_TYPE_3D_POS - 1) - ray_options.length(), ' ') + "3";
      else {
        std::cerr << "BellhopWoss(" << woss_id << ")::writeRayOptions() WARNING: ray options string '"
                  << ray_options << "' occupies position " << BELLHOP_RUN_TYPE_3D_POS
                  << " of the run type; true-3D flag '3' not appended" << std::endl;
        std::exit(1);
      }
    }

    f_out << "\'" << ray_options << "\'" << std::setw(30) << "! RAY OPTIONS" << std::endl
          << total_rays << std::setw(30) << "! NUMBER OF RAYS" << std::endl
          << min_angle << "  " << max_angle << "  " << "/" << std::setw(30) << "! START, END ANGLES" << std::endl;

    if (is3DMode() == true) {
      // In N×2D mode, Bellhop forces beta = theta (angleMod.f90) and discards the beta section
      // read from the .env file; write the theta_rx values as the bearing take-off angles there.
      const int steps = (model_type == BellhopModel::BELLHOP_N2D)
                          ? total_theta_steps_rx_3d : total_beta_steps_3d;
      const double bmin = (model_type == BellhopModel::BELLHOP_N2D)
                          ? min_theta_rx_3d : min_beta_tx_3d;
      const double bmax = (model_type == BellhopModel::BELLHOP_N2D)
                          ? max_theta_rx_3d : max_beta_tx_3d;

      if (model_type == BellhopModel::BELLHOP_N2D
          && (min_beta_tx_3d != min_theta_rx_3d || max_beta_tx_3d != max_theta_rx_3d
              || total_beta_steps_3d != total_theta_steps_rx_3d)) {
        std::cout << "BellhopWoss(" << woss_id << ")::writeRayOptions() INFO: beta_tx_3d "
                  << "configured as [" << min_beta_tx_3d << ", " << max_beta_tx_3d
                  << ", " << total_beta_steps_3d << "] is ignored in N×2D mode; "
                  << "writing theta_rx [" << min_theta_rx_3d << ", " << max_theta_rx_3d
                  << ", " << total_theta_steps_rx_3d << "] as bearing take-off angles."
                  << std::endl;
      }

      f_out << steps << "  " << "/  ! NUMBER OF BEARING TAKE-OFF ANGLES" << std::endl;

      if (steps == 1) {
        f_out << bmin << "  " << "/  ! BEARING TAKE-OFF ANGLE" << std::endl;
      }
      else {
        f_out << bmin << "  " << bmax << "  " << "/  ! BEARING TAKE-OFF ANGLES" << std::endl;
      }
    }
  }

  inline void BellhopWoss::writeBox() {
    if (is3DMode() == true) {
      f_out << "0.0" << " " << (box_x_3d / 1000.0) << " " << (box_y_3d / 1000.0) << " " << box_depth
            << " ,  ! RAY-STEP, BOX X, BOX Y, BOX DEPTH" << std::endl;
    } else {
      f_out << "0.0" << " " << box_depth << " " << (box_range/1000.0)  << " ,  "
                     << "! RAY-STEP , BOX DEPTH, BOX RANGE" << std::endl;
    }
  }

  inline void BellhopWoss::writeBeamBlock() {  
    f_out << "\'MS\' 1.0 100.0 0," << std::endl << "3 5" << std::endl;
  }

}

#endif /* WOSS_BELLHOP_H */

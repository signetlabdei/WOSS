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
 * @file   ac-toolbox-woss.h
 * @author Federico Guerra
 * 
 * @brief Provides the interface for woss::ACToolboxWoss class
 *
 * Provides the interface for the woss::ACToolboxWoss class
 */


#ifndef AC_TOOLBOX_WOSS_DEFINITIONS_H
#define AC_TOOLBOX_WOSS_DEFINITIONS_H


#include <vector>
#include <map>
#include <set>
#include <memory>
#include <cmath>
#include <algorithm>
#include <ssp-definitions.h>
#include <altimetry-definitions.h>
#include "woss.h"


namespace woss {

  class Sediment;

  /**
  * Vector of range values [m]
  **/
  using RangeVector = std::vector< double >;

  /**
  * A map of dynamically allocated woss::SSP
  **/
  using SSPMap = std::map< int, std::unique_ptr<SSP> >;

  /**
   * A dense, non-owning 1D grid of SSP pointers, indexed by coordz index.
   * One entry per coordz index; entries reference objects owned by a companion SSPMap, and identical
   * SSPs share a single pointer. Populated by initSSPMap(); size == coordz_vector.size().
   **/
  using SSPGrid = std::vector<const SSP*>;

  /**
   * A map of dynamically woss::Sediment
   **/
  using SedimentMap = std::map< int, std::unique_ptr<Sediment> >;

/**
   * A dense, non-owning 1D grid of Sediment pointers, indexed by coordz index.
   * One entry per coordz index; entries reference objects owned by a companion SedimentMap.
   **/
  using SedimentGrid = std::vector<const Sediment*>;

  /**
  * A 3D map of SSP keyed by (y_index, range_index) pair
  **/
  using SSPMap3D = std::map<std::pair<int,int>, std::unique_ptr<SSP>>;

  /**
  * A 3D map of Sediment keyed by (y_index, range_index) pair
  **/
  using SedimentMap3D = std::map<std::pair<int,int>, std::unique_ptr<Sediment>>;

  /**
  * A 2D grid of Sediment pointers, indexed by [y_index][range_index]
  **/
  using SedimentGrid3D = std::vector<std::vector<const Sediment*>>;

  /**
  * A 2D grid of CoordZ objects, indexed by [y_index][range_index]
  **/
  using CoordZGrid3D = std::vector<std::vector<CoordZ>>;

  /**
  * @brief base class for implementing acoustic-toolbox channel simulators (Bellhop, Kraken, etc...) 
  *
  * Class ACToolboxWoss should be the base class of any Woss that wants to implement any acoustic-toolbox channel simulator
  * (Bellhop, Kraken, Fields, Sparc, etc...)
  */
  class ACToolboxWoss : public WossResReader {

    public:

    static constexpr inline double ACTOOLBOX_Y_RANGE_MARGIN = (1.2); /**< Safety margin multiplier applied to the cross-range needed by the widest azimuthal beam when sizing the 3D y-range */
    static constexpr inline double ACTOOLBOX_Y_RANGE_MIN_FRACTION = (0.01); /**< Minimum 3D y-range extent as a fraction of the tx-rx great circle distance */
    static constexpr inline double ACTOOLBOX_Y_RANGE_MIN_ABS = (100.0); /**< Minimum absolute 3D y-range extent [m] */
    static constexpr inline double ACTOOLBOX_Y_RANGE_THETA_MAX_ABS = (60.0); /**< Cap [degrees] applied to the widest bearing angle used to size the 3D y-range, so that tan(theta) stays bounded */

    /**
    * ACToolboxWoss default constructor. Default constructed objects are not valid
    **/
    ACToolboxWoss();

    /**
    * ACToolboxWoss constructor
    * @param tx const reference to a valid CoordZ object ( transmitter )
    * @param rx const reference to a valid CoordZ object ( receiver )
    * @param start_t const reference to a valid Time object for SSP's averaging purposes ( start date time )
    * @param end_t const reference to a valid Time object for SSP's averaging purposes ( end date time )
    * @param start_freq start frequency [Hz]
    * @param end_freq end frequency [Hz]
    * @param freq_step frequency step [Hz]
    **/
    ACToolboxWoss( const CoordZ& tx, const CoordZ& rx, const Time& start_t, const Time& end_t, double start_freq, double end_freq, double freq_step );

    virtual ~ACToolboxWoss() override = default;

    /**
    * Initializes the enviroment for acoustic-toolbox channel simulator
    * @return <i>true</i> if method was successful, <i>false</i> otherwise
    **/
    virtual bool initialize() override;

    /**
    * Checks the validity of ACToolboxWoss
    * @return <i>true</i> if it's valid, <i>false</i> otherwise
    **/
    virtual bool isValid() const override;

    /**
     * Checks whether a total range steps value describes a usable range grid: a positive, even
     * number of intervals of the [-D, +D] grid, so that range 0.0 (the transmitter position) is
     * guaranteed to be a grid point (see rangeGridValue()).
     *
     * @param steps requested total number of range steps
     * @returns <i>true</i> if the value can be used as-is
     **/
    static constexpr bool isValidRangeSteps( int steps ) { return( steps > 0 && steps % 2 == 0 ); }

    /**
     * Normalizes a total range steps value to the nearest usable one (see isValidRangeSteps()):
     * a positive odd value is rounded up to the next even number; a non-positive value is
     * returned unchanged so that callers can reject it (initRangeVector() refuses it).
     *
     * @param steps requested total number of range steps
     * @returns the number of range intervals the grid will actually use
     **/
    static constexpr int normalizeRangeSteps( int steps ) { return( steps > 0 && steps % 2 != 0 ? steps + 1 : steps ); }

    /**
     * Checks whether a 3D y steps value describes a usable y grid: a positive, odd number of
     * points, so that the centre row y == 0.0 (the transmitter row, where the tx bathymetry is
     * sampled) is guaranteed to be present (see yGrid3DValue()).
     *
     * @param steps requested total number of y steps
     * @returns <i>true</i> if the value can be used as-is
     **/
    static constexpr bool isValidYSteps( int steps ) { return( steps > 0 && steps % 2 != 0 ); }

    /**
     * Normalizes a 3D y steps value to the nearest usable one (see isValidYSteps()): a positive
     * even value is rounded up to the next odd number; a non-positive value is returned unchanged.
     *
     * @param steps requested total number of y steps
     * @returns the number of y points the grid will actually use
     **/
    static constexpr int normalizeYSteps3D( int steps ) { return( steps > 0 && steps % 2 == 0 ? steps + 1 : steps ); }

    /**
     * Checks whether a 3D bearing (theta/beta) steps value is usable: an ODD number of bearing
     * samples >= 3, so that the line-of-sight bearing theta == 0.0 is always included AND the
     * field calculations have at least two distinct angles (the Dec-2026 Bellhop release fatals
     * on Dbeta/Dalpha == 0 in field runs).
     *
     * @param steps requested number of bearing steps
     * @returns <i>true</i> if the value can be used as-is
     **/
    static constexpr bool isValidThetaSteps( int steps ) { return( steps > 2 && steps % 2 != 0 ); }

    /**
     * Normalizes a 3D bearing (theta/beta) steps value to the nearest usable one
     * (see isValidThetaSteps()): values < 3 are clamped up to 3 (the Dec-2026 Bellhop release
     * requires at least two distinct beam angles for field calculations, and 3 is the smallest
     * odd count satisfying it); a value > 2 that is even is rounded up to the next odd number.
     *
     * @param steps requested number of bearing steps
     * @returns the number of bearing steps the run will actually use (always odd, >= 3)
     **/
    static constexpr int normalizeThetaSteps3D( int steps ) { return( steps < 3 ? 3 : ( steps % 2 == 0 ? steps + 1 : steps ) ); }

    /**
     * Sets the total number of range steps.
     *
     * The range grid spans [-D, +D] with `steps` intervals, so range 0.0 (the transmitter
     * position) lands exactly on a grid point only when `steps` is even. An odd value is
     * artificially rounded up to the next even number; keep the count even to avoid this.
     * The value stored here (and reported by getTotalRangeSteps()-like accessors) is the raw
     * user value, while the grid uses the even-rounded one; see getRangeSteps().
     *
     * @param steps total number of range steps (even, > 0; odd values are rounded up automatically)
     **/
    ACToolboxWoss& setRangeSteps( int steps ) {
      steps = normalizeRangeSteps( steps );
      total_range_steps = steps;
      coordz_vector.reserve( steps + 2 );
      range_vector.reserve( steps + 2 );
      return *this;
    }

    /**
    * Sets the depth precision for all SSP that will be created
    * @param precision depth precision [m]
    **/
    ACToolboxWoss& setSSPDepthPrecision( long double precision ) { ssp_depth_precision = precision; return *this; }

    /**
    * Gets the total number of range steps
    * @returns total number of range steps
    **/
    int getRangeSteps() const { return total_range_steps; }

    /**
    * Gets the depth precision for all SSP that will be created
    * @returns depth precision [m]
    **/
    long double getSSPDepthPrecision() const { return ssp_depth_precision; }

    /**
    * Gets the minimum number depth steps of all SSP currently in use
    * @returns mimimum SSP depth steps
    **/
    int getMinSSPDepthSteps() const { return min_ssp_depth_steps; }

    /**
    * Gets the maximum number depth steps of all SSP currently in use
    * @returns maximum SSP depth steps
    **/
    int getMaxSSPDepthSteps() const { return max_ssp_depth_steps; }

    /**
    * Gets the minimum depth of all SSP currently in use
    * @returns mimimum SSP depth [m]
    **/
    double getMinSSPDepth() const { return( *(min_ssp_depth_set.begin()) ); }

    /**
    * Gets the maximum depth of all SSP currently in use
    * @returns maximum SSP depth [m]
    **/
    double getMaxSSPDepth() const { return( *(max_ssp_depth_set.rbegin()) ); }

    /**
    * Gets the minimum depth of bathymetry in use
    * @returns mimimum bathymetry depth [m]
    **/
    double getMinBathymteryDepth() const { return min_bathymetry_depth; }

    /**
    * Gets the maximum depth of bathymetry in use
    * @returns maximum bathymetry depth [m]
    **/
    double getMaxBathymetryDepth() const { return max_bathymetry_depth; }

    /**
    * Gets the bathymetry depth sampled at the transmitter position (range 0) [m]. Populated by
    * initialize(); consumed as the transmitter-side maximum depth bound (see BellhopWoss).
    * @returns transmitter bathymetry depth [m]
    **/
    double getTxBathymetryDepth() const { return tx_bathy_depth; }

    /**
    * Sets the y range extent for 3D mode [m]. The y axis spans [-y_range/2, +y_range/2].
    * @param value y range extent [m]
    **/
    ACToolboxWoss& setYRange3D( double value ) { y_range_3d = value; return *this; }

    /**
    * Gets the y range extent for 3D mode [m]
    * @returns y range extent [m]
    **/
    double getYRange3D() const { return y_range_3d; }

    /**
    * Sets the total number of y steps for 3D mode. Even counts are rounded up to the next odd
    * value so the y grid always contains the origin row (y == 0.0), where tx_bathy_depth is
    * sampled at r == 0.0 (mirrors setRangeSteps() forcing an even range count).
    * @param value total number of y steps (odd; even values are rounded up automatically)
    **/
    ACToolboxWoss& setYSteps3D( int value ) {
      value = normalizeYSteps3D( value );
      total_y_steps_3d = value;
      return *this;
    }

    /**
    * Gets the total number of y steps for 3D mode
    * @returns total number of y steps
    **/
    int getYSteps3D() const { return total_y_steps_3d; }

     /**
     * Sets the minimum receiver bearing angle for 3D mode [degrees]
     * @param value minimum receiver bearing angle [degrees]
     **/
     ACToolboxWoss& setMinThetaRx3D( double value ) { min_theta_rx_3d = value; return *this; }

     /**
     * Gets the minimum receiver bearing angle for 3D mode [degrees]
     * @returns minimum receiver bearing angle [degrees]
     **/
     double getMinThetaRx3D() const { return min_theta_rx_3d; }

     /**
     * Sets the maximum receiver bearing angle for 3D mode [degrees]
     * @param value maximum receiver bearing angle [degrees]
     **/
     ACToolboxWoss& setMaxThetaRx3D( double value ) { max_theta_rx_3d = value; return *this; }

     /**
     * Gets the maximum receiver bearing angle for 3D mode [degrees]
     * @returns maximum receiver bearing angle [degrees]
     **/
     double getMaxThetaRx3D() const { return max_theta_rx_3d; }

     /**
     * Sets the number of receiver bearing steps for 3D mode
     * Must be odd in order to always include the LOS theta 0.0
     * If even number is given, it will be made odd.
     * @param steps number of receiver bearing steps
     **/
     ACToolboxWoss& setThetaStepsRx3D( int steps ) { 
      steps = normalizeThetaSteps3D( steps );
      total_theta_steps_rx_3d = steps; 
      return *this; 
     }

     /**
     * Gets the number of receiver bearing steps for 3D mode
     * @returns number of receiver bearing steps
     **/
     int getThetaStepsRx3D() const { return total_theta_steps_rx_3d; }

     /**
     * Sets the minimum source bearing take-off angle for 3D mode [degrees]
     * @param value minimum source bearing angle [degrees]
     **/
     ACToolboxWoss& setMinBetaTx3D( double value ) { min_beta_tx_3d = value; return *this; }

     /**
     * Gets the minimum source bearing take-off angle for 3D mode [degrees]
     * @returns minimum source bearing angle [degrees]
     **/
     double getMinBetaTx3D() const { return min_beta_tx_3d; }

     /**
     * Sets the maximum source bearing take-off angle for 3D mode [degrees]
     * @param value maximum source bearing angle [degrees]
     **/
     ACToolboxWoss& setMaxBetaTx3D( double value ) { max_beta_tx_3d = value; return *this; }

     /**
     * Gets the maximum source bearing take-off angle for 3D mode [degrees]
     * @returns maximum source bearing angle [degrees]
     **/
     double getMaxBetaTx3D() const { return max_beta_tx_3d; }

     /**
     * Sets the number of source bearing take-off steps for 3D mode.
     * Must be odd in order to keep the beam set symmetric about the LOS;
     * if even, it will be rounded up to the next odd number.
     * @param steps number of source bearing steps
     **/
     ACToolboxWoss& setBetaStepsTx3D( int steps ) {
       steps = normalizeThetaSteps3D( steps );
       total_beta_steps_3d = steps;
       return *this;
     }

     /**
     * Gets the number of source bearing take-off steps for 3D mode
     * @returns number of source bearing steps
     **/
     int getBetaStepsTx3D() const { return total_beta_steps_3d; }

     /**
      * Returns true if the derived class runs the 3D (xyz-grid) pipeline (true 3D
      * or N x 2D mode)
      * @returns <i>true</i> if in 3D mode, <i>false</i> otherwise
      **/
     virtual bool is3DMode() const = 0;

    protected:

    /**
     * Value of the index-th point of the range grid [m], spanning [-D, +D] with `total_steps`
     * intervals (D = tx-rx great circle distance).
     *
     * The three special indices are returned bit-exactly so that they can be identified by value:
     * index 0 gives -D, index total_steps/2 gives 0.0 (the transmitter position) and index
     * total_steps gives +D (the receiver position). The naive form
     * `-D + (2.0 * D / total_steps) * index` is NOT bit-exact at the midpoint for most distances
     * (e.g. D = 1999.9998126362109 with total_steps = 3000 yields -2.27e-13), which is precisely
     * why the grid is snapped at those indices. `total_steps` must be even (see setRangeSteps()).
     *
     * @param index grid index, in [0, total_steps]
     * @param total_steps number of grid intervals (even and > 0)
     * @param distance tx-rx great circle distance [m]
     * @returns the grid value [m]; quiet NaN if total_steps <= 0 or index is out of range
     **/
    static constexpr double rangeGridValue( int index, int total_steps, double distance );

    /**
     * Value of the index-th point of the 3D y grid [m], spanning [-y_range/2, +y_range/2] with
     * `total_y_steps` points. Index 0 gives -y_range/2, index (total_y_steps-1)/2 gives 0.0 (the
     * transmitter row, where the bathymetry at the tx is sampled) and index total_y_steps-1 gives
     * +y_range/2, bit-exactly. `total_y_steps` must be odd (see setYSteps3D()); a single-point
     * grid gives 0.0.
     *
     * @param index grid index, in [0, total_y_steps-1]
     * @param total_y_steps number of grid points (odd and > 0)
     * @param y_range y axis extent [m]
     * @returns the grid value [m]; quiet NaN if total_y_steps <= 0 or index is out of range
     **/
    static constexpr double yGrid3DValue( int index, int total_y_steps, double y_range );

    /**
    * Depth precision of all SSP that will be created [m]
    **/
    long double ssp_depth_precision;

    /**
     * Bathymetry depth [m] sampled at the transmitter position (range 0). Populated by
     * initCoordZVector() in 2D mode and initCoordZGrid3D() in 3D mode; consumed by
     * BellhopWoss::checkDepthOffsets() as the transmitter-side maximum depth bound. Unlike
     * coordz_vector[0] (the -D endpoint, which is empty in 3D), this always identifies the
     * transmitter in both modes.
     **/
    double tx_bathy_depth;

    /**
    * Minimum bathymetry depth [m]
    **/
    double min_bathymetry_depth;

    /**
    * Maximum bathymetry depth [m]
    **/
    double max_bathymetry_depth;

    /**
    * Minimum altimetry depth [m]
    **/
    double min_altimetry_depth;

    /**
    * Maximum altimetry depth [m]
    **/
    double max_altimetry_depth;

    /**
    * Set of all minimum SSP depth [m] currently in use
    **/
    std::set< double > min_ssp_depth_set;

    /**
    * Set of all maximum SSP depth [m] currently in use
    **/
    std::set< double > max_ssp_depth_set;

    /**
    * Miminum number of currently in use SSP depth steps 
    **/
    int min_ssp_depth_steps;

    /**
    * Maximum number of currently in use SSP depth steps 
    **/
    int max_ssp_depth_steps;

    /**
    * Number of range steps
    **/
    int total_range_steps;

    /**
    * Vector of all CoordZ involved. Its size is equal to total_range_steps
    **/  
    CoordZVector coordz_vector;

    /**
    * Vector of all ranges [m] involved. Its size is equal to total_range_steps
    **/
    RangeVector range_vector;

    /**
    * Map of all SSP involved. Its size is less or equal to total_range_steps
    **/
    SSPMap ssp_map;

    /**
    * Dense, non-owning grid of SSP pointers, one per coordz index.
    * Populated by initSSPMap; size == coordz_vector.size. Entries reference objects owned by
    * ssp_map; identical SSPs share a single pointer, and invalid SSPs are nullptr.
    **/
    SSPGrid ssp_grid;

    /**
    * Map of all bottom Sediment involved. Its size is less or equal to total_range_steps
    **/
    SedimentMap sediment_map_bottom;

    /**
    * Map of all top Sediment involved. Its size is less or equal to total_range_steps
    **/
    SedimentMap sediment_map_top;

    /**
    * Dense, non-owning grid of bottom Sediment pointers, one per coordz index.
    * Populated by initSedimentMap; size == coordz_vector.size().
    **/
    SedimentGrid sediment_grid_bottom;

    /**
    * Dense, non-owning grid of top Sediment pointers, one per coordz index.
    * Populated by initSedimentMap; size == coordz_vector.size().
    **/
    SedimentGrid sediment_grid_top;

    /**
    * Altimetry in use
    **/
    std::unique_ptr<Altimetry> altimetry_value;

    /**
     * Vector of 3D Altimetry, one Altimetry per y-row, indexed [y_index].
     * Populated by initAltimetry3D() from the WossDbManager in 3D mode; each Altimetry
     * maps the along-row grid coordinate x_vec_3d -> surface_height, every value resolved at
     * the cell's TRUE generator distance ( any map-generator position, not only tx ).
     * Rows with no resolved cell stay nullptr.
     **/
    std::vector<std::unique_ptr<Altimetry>> altimetry_3d;

    /**
    * <i>True</i> if ssp_map is transformable
    * @see SSP::isTransformable()
    **/
    bool is_ssp_map_transformable;

    /**
     * Y range extent for 3D mode [m]. The y axis spans [-y_range_3d/2, +y_range_3d/2].
     **/
    double y_range_3d;

    /**
     * Total number of y steps for 3D mode
     **/
    int total_y_steps_3d;

     /**
      * Minimum receiver bearing angle for 3D mode [degrees]
     **/
     double min_theta_rx_3d;

     /**
      * Maximum receiver bearing angle for 3D mode [degrees]
     **/
     double max_theta_rx_3d;

     /**
      * Number of receiver bearing steps for 3D mode
     **/
     int total_theta_steps_rx_3d;

     /**
      * Minimum source bearing take-off angle for 3D mode [degrees]
     **/
     double min_beta_tx_3d;

     /**
      * Maximum source bearing take-off angle for 3D mode [degrees]
     **/
     double max_beta_tx_3d;

     /**
      * Number of source bearing take-off steps for 3D mode
     **/
     int total_beta_steps_3d;

    /**
     * Vector of x values [m] for the 3D Cartesian grid. Computed the same way as range_vector (2D).
     **/
    std::vector<double> x_vec_3d;

    /**
     * Vector of y values [m] for the 3D Cartesian grid. Spans [-y_range_3d/2, +y_range_3d/2].
     **/
    std::vector<double> y_vec_3d;

    /**
     * 3D map of SSP keyed by (y_index, range_index)
     **/
    SSPMap3D ssp_map_3d;

    /**
     * 3D map of bottom Sediment keyed by (y_index, range_index)
     **/
    SedimentMap3D sediment_map_3d_bottom;

    /**
     * 2D grid of bottom Sediment pointers, indexed by [y_index][range_index]
     **/
    SedimentGrid3D sediment_grid_3d_bottom;

    /**
     * 3D map of top Sediment keyed by (y_index, range_index)
     **/
    SedimentMap3D sediment_map_3d_top;

    /**
     * 2D grid of top Sediment pointers, indexed by [y_index][range_index]
     **/
    SedimentGrid3D sediment_grid_3d_top;

    /**
     * 3D position-to-canonical-index map for SSP: maps every grid position (y_index, range_index)
     * to the canonical (y_index, range_index) key of the unique SSP it resolves to. Built in
     * initSSPMap3D() so the SSP-matrix writer can resolve every position to its own profile
     * (never to a dropped-position fallback).
     **/
    std::map<std::pair<int,int>, std::pair<int,int>> ssp_pos_index_3d;

    /**
     * Reduced (non-lossy) x indices kept for the 3D SSP matrix: always includes the two grid
     * endpoints (0 and last) plus every interior index that is a change-point. Used together with
     * ssp_y_reduced_indices_3d to shrink the written nx*ny matrix without loss of fidelity.
     **/
    std::vector<int> ssp_x_reduced_indices_3d;

    /**
     * Reduced (non-lossy) y indices kept for the 3D SSP matrix: always includes the two grid
     * endpoints (0 and last) plus every interior index that is a change-point.
     **/
    std::vector<int> ssp_y_reduced_indices_3d;

    /**
     * 2D grid of CoordZ objects, indexed by [y_index][range_index]
     **/
    CoordZGrid3D coordz_grid_3d;

    /**
    * Checks whether the given SSP already exists in the map.
    * @param ref reference SSP to look up
    * @returns pointer to the existing SSP if found; <i>nullptr</i> if <i>ref</i> is unique
    **/
    virtual const SSP* checkSSPUnicity( const SSP& ref ) const;

    /**
    * Checks whether the given Sediment already exists in the map.
    * @param ref reference Sediment to look up
    * @param sedim_map the SedimentMap to search
    * @returns pointer to the existing Sediment if found; <i>nullptr</i> if <i>ref</i> is unique
    **/
    virtual const Sediment* checkSedimentUnicity( const Sediment& ref, const SedimentMap& sedim_map ) const;

    /**
    * Initializes range_vector
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initRangeVector();

    /**
    * Initializes coordz_vector
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initCoordZVector();

    /**
    * Initializes coordz_grid_3d: a 3D Cartesian grid of CoordZ objects centered on the transmitter.
    * The grid is indexed by [y_index][x_index]. The x axis reuses the 2D range (range_vector);
    * the y axis spans [-y_range_3d/2, +y_range_3d/2] with total_y_steps_3d points.
     * Requires range_vector to be populated (via initRangeVector()) and y_range_3d / total_y_steps_3d to be set.
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initCoordZGrid3D();
    
    /**
    * Initializes the sparse sediment_map and fills the dense per-index sediment_grid.
    * @param sedim_map the SedimentMap to populate (one entry per unique sediment)
    * @param sediment_grid the SedimentGrid to fill (one entry per coordz index)
    * @param req_type the type of sediment request
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initSedimentMap( SedimentMap& sedim_map, SedimentGrid& sediment_grid, SedimentReqType req_type );

    /**
    * Initializes sediment_map_3d_bottom: a 3D map of Sediment keyed by (y_index, range_index).
    * Requires coordz_grid_3d to be populated (via initCoordZGrid3D()).
    * @param sedim_map the SedimentMap3D that has to be initialized
    * @param sedim_grid the SedimentGrid3D that has to be initialized
    * @param req_type the type of sediment request
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initSedimentMap3D(SedimentMap3D& sedim_map, SedimentGrid3D& sedim_grid, SedimentReqType req_type);

    /**
    * Initializes altimetry_value
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/    
    virtual bool initAltimetry();

    /**
     * Initializes altimetry_3d: one Altimetry per y-row, keyed by the along-row grid
     * coordinates x_vec_3d; every cell value is resolved from the WossDbManager scalar
     * circle-symmetry map via getAltimetryValue( tx_coordz, coordz_grid_3d[j][i] ), i.e. at
     * the cell's TRUE generator distance (any map-generator position, not only tx). Requires
     * coordz_grid_3d, range_vector (= x_vec_3d) and total_y_steps_3d to be populated
     * (initCoordZGrid3D() runs first in initialize()). Missed cells are skipped (the row
     * profile then samples them at the nearest resolved key, mirroring the previous strip
     * path); a row with zero resolved cells stays nullptr (handled by isAltimetryValid()).
     * @returns <i>true</i> if at least one row was built, <i>false</i> otherwise
     **/
    virtual bool initAltimetry3D();

    /**
     * Checks the validity of the altimetry in use, according to the current mode.
     * In 2D mode, checks the 2D altimetry profile ( altimetry_value ). In 3D mode, checks
     * that all the 3D altimetry rows ( altimetry_3d ) are set and valid.
     * @return <i>true</i> if the altimetry is valid, <i>false</i> otherwise
     **/
    bool isAltimetryValid() const;

        
        
    /**
    * Initializes the sparse ssp_map and fills the dense per-index ssp_grid.
    * @param ssp_grid the SSPGrid to fill (one entry per coordz index)
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initSSPMap( SSPGrid& ssp_grid );

    /**
     * Computes the non-lossy reduced x/y index sets (ssp_x_reduced_indices_3d / ssp_y_reduced_indices_3d)
     * used by the 3D SSP-matrix writer. An interior index is kept only when it is a change-point
     * (its SSP differs, per SSP::operator==, from a neighbour) for at least one row; the two grid
     * endpoints are always kept. Requires ssp_map_3d and ssp_pos_index_3d to be populated
     * (via initSSPMap3D()).
     **/
    virtual void computeReducedSSPGrid3D();

    /**
     * Initializes ssp_map_3d: a 3D map of SSP keyed by (y_index, range_index).
     * Requires coordz_grid_3d to be populated (via initCoordZGrid3D()).
     * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
     **/
    virtual bool initSSPMap3D();

     /**
      * Computes the required 3D y-range extent [m] that keeps the widest azimuthal beam
      * inside the 3D Cartesian grid. Given the tx-rx great-circle distance and the widest
      * angular spread (max of |theta_rx| and |beta_tx|) it returns
      * 2 * max( distance * tan(theta_max_abs * pi/180) * MARGIN,
      *          max(FRACTION * distance, MIN_ABS) ), where
      * theta_max_abs = min(ACTOOLBOX_Y_RANGE_THETA_MAX_ABS,
      *                     max(|theta_rx_min|, |theta_rx_max|, |beta_tx_min|, |beta_tx_max|)),
      * capped at ACTOOLBOX_Y_RANGE_THETA_MAX_ABS (60 deg) so tan(theta) stays bounded
      * (theta -> 90 deg would make the y-range blow up).
      * @param distance tx-rx great-circle distance [m]
      * @param theta_rx_min minimum receiver bearing angle [degrees]
      * @param theta_rx_max maximum receiver bearing angle [degrees]
      * @param beta_tx_min minimum source bearing angle [degrees]
      * @param beta_tx_max maximum source bearing angle [degrees]
      * @returns required y-range extent [m]
      **/
     constexpr double computeRequiredYRange3D( double distance,
                                               double theta_rx_min, double theta_rx_max,
                                               double beta_tx_min, double beta_tx_max ) const {
       // Widest beam half-spread [deg]; the y-box must cover its cross-range at `distance`, over both
       // the receiver bearing spread (theta_rx) and the source take-off spread (beta_tx). theta_max_abs
       // is capped at ACTOOLBOX_Y_RANGE_THETA_MAX_ABS (60 deg) so tan(theta) stays bounded: theta -> 90 deg
       // (tan -> +inf) would make the required y-range blow up, and bearings beyond 60 deg from the
       // tx-rx axis are highly oblique and never the intent for a down-range beam. (-inf is impossible:
       // theta_max_abs is built from absolute values.)
       const double theta_max_abs = std::min( ACTOOLBOX_Y_RANGE_THETA_MAX_ABS,
                                              std::max( { std::abs( theta_rx_min ), std::abs( theta_rx_max ),
                                                          std::abs( beta_tx_min ), std::abs( beta_tx_max ) } ) );
       const double required_box_y = distance * std::tan( theta_max_abs * M_PI / 180.0 ) * ACTOOLBOX_Y_RANGE_MARGIN;
       const double min_box_y = std::max( ACTOOLBOX_Y_RANGE_MIN_FRACTION * distance, ACTOOLBOX_Y_RANGE_MIN_ABS );
       return 2.0 * std::max( required_box_y, min_box_y );
     }

  };

  inline bool ACToolboxWoss::is3DMode() const { return false; }
}

#endif /* AC_TOOLBOX_WOSS_DEFINITIONS_H */


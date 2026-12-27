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
 * @file   ac-toolbox-woss.cpp
 * @author Federico Guerra
 * 
 * @brief Provides the implementation of woss::ACToolboxWoss class
 *
 * Provides the implementation of the woss::ACToolboxWoss class
 */


#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <limits>

#include <woss-db-manager.h>
#include <definitions-handler.h>
#include "ac-toolbox-woss.h"


using namespace woss;

 
static constexpr inline double BATHY_LAND_VALUE = (0.01);



ACToolboxWoss::ACToolboxWoss() 
  : WossResReader(),
    ssp_depth_precision(SSP_CUSTOM_DEPTH_PRECISION),
    tx_bathy_depth(0.0),
    min_bathymetry_depth(HUGE_VAL),
    max_bathymetry_depth(0.0),
    min_altimetry_depth(HUGE_VAL),
    max_altimetry_depth(-HUGE_VAL),
    min_ssp_depth_set(),
    max_ssp_depth_set(),
    min_ssp_depth_steps(INT_MAX),
    max_ssp_depth_steps(0),
    total_range_steps(0),
    coordz_vector(),
    range_vector(),
    ssp_map(),
    ssp_grid(),
    sediment_map_bottom(),
    sediment_map_top(),
    sediment_grid_bottom(),
    sediment_grid_top(),
    altimetry_value(nullptr),
    altimetry_3d(),
    is_ssp_map_transformable(false),
    y_range_3d(),
    total_y_steps_3d(),
    min_theta_rx_3d(0.0),
    max_theta_rx_3d(360.0),
    total_theta_steps_rx_3d(3),
    min_beta_tx_3d(0.0),
    max_beta_tx_3d(360.0),
    total_beta_steps_3d(3),
    x_vec_3d(),
    y_vec_3d(),
    ssp_map_3d(),
    sediment_map_3d_bottom(),
    sediment_grid_3d_bottom(),
    sediment_map_3d_top(),
    sediment_grid_3d_top(),
    ssp_pos_index_3d(),
    ssp_x_reduced_indices_3d(),
    ssp_y_reduced_indices_3d(),
    coordz_grid_3d()
{

}


ACToolboxWoss::ACToolboxWoss( const CoordZ& tx, const CoordZ& rx, const Time& start_t, const Time& end_t, double start_freq, double end_freq, double freq_step ) 
  : WossResReader( tx, rx, start_t, end_t, start_freq, end_freq, freq_step ),
    ssp_depth_precision(SSP_CUSTOM_DEPTH_PRECISION),
    tx_bathy_depth(0.0),
    min_bathymetry_depth(HUGE_VAL),
    max_bathymetry_depth(0.0),
    min_altimetry_depth(HUGE_VAL),
    max_altimetry_depth(-HUGE_VAL),
    min_ssp_depth_set(),
    max_ssp_depth_set(),
    min_ssp_depth_steps(INT_MAX),
    max_ssp_depth_steps(0),
    total_range_steps(0),
    coordz_vector(),
    range_vector(),
    ssp_map(),
    ssp_grid(),
    sediment_map_bottom(),
    sediment_map_top(),
    sediment_grid_bottom(),
    sediment_grid_top(),
    altimetry_value(nullptr),
    altimetry_3d(),
    is_ssp_map_transformable(false),
    y_range_3d(),
    total_y_steps_3d(),
    min_theta_rx_3d(0.0),
    max_theta_rx_3d(360.0),
    total_theta_steps_rx_3d(3),
    min_beta_tx_3d(0.0),
    max_beta_tx_3d(360.0),
    total_beta_steps_3d(3),
    x_vec_3d(),
    y_vec_3d(),
    ssp_map_3d(),
    sediment_map_3d_bottom(),
    sediment_grid_3d_bottom(),
    sediment_map_3d_top(),
    sediment_grid_3d_top(),
    ssp_pos_index_3d(),
    ssp_x_reduced_indices_3d(),
    ssp_y_reduced_indices_3d(),
    coordz_grid_3d()
{

}


bool ACToolboxWoss::isValid() const {
  return( start_time.isValid() && end_time.isValid() && tx_coordz.isValid() 
          && rx_coordz.isValid() && frequencies.size() > 0);
}


bool ACToolboxWoss::initialize() {
  bool is_ok = WossResReader::initialize();
  assert(is_ok);
  
  // required for both 2D and 3D
  range_vector.clear();

  is_ok = initRangeVector();
  assert(is_ok);
  
  // 3D mode initialization
  if (is3DMode() == true) {
    is_ok = initCoordZGrid3D();
    assert(is_ok);

    is_ok = initSedimentMap3D(sediment_map_3d_bottom, sediment_grid_3d_bottom, SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM);
    assert(is_ok);

    is_ok = initSedimentMap3D(sediment_map_3d_top, sediment_grid_3d_top, SedimentReqType::SEDIMENT_REQ_TYPE_TOP);

    is_ok = initSSPMap3D();
    assert(is_ok);

    is_ok = initAltimetry3D();
  }
  else {
    coordz_vector.clear();
    is_ok = initCoordZVector();
    assert(is_ok);

    is_ok = initSedimentMap(sediment_map_bottom, sediment_grid_bottom, SedimentReqType::SEDIMENT_REQ_TYPE_BOTTOM);
    assert(is_ok);

    is_ok = initSedimentMap(sediment_map_top, sediment_grid_top, SedimentReqType::SEDIMENT_REQ_TYPE_TOP);

    is_ok = initSSPMap( ssp_grid );
    assert(is_ok);

    is_ok = initAltimetry();
  }

  if (is_ok) {
    if (debug) 
      std::cout << "ACToolboxWoss(" << woss_id << ")::initialize() min_bathymetry_depth = " << min_bathymetry_depth
                << "; max_bathymetry_depth = " << max_bathymetry_depth 
                << "; min_altimetry_depth = " << min_altimetry_depth 
                << "; max_altimetry_depth = " << max_altimetry_depth << std::endl;

    assert( (min_bathymetry_depth >= min_altimetry_depth) && (max_altimetry_depth <= max_bathymetry_depth) );
  }
  return true;
}


constexpr double ACToolboxWoss::rangeGridValue( int index, int total_steps, double distance ) {
  if ( total_steps <= 0 || index < 0 || index > total_steps )
    return std::numeric_limits<double>::quiet_NaN();

  // Snapped, bit-exact special indices: the two grid endpoints and the transmitter point at
  // range 0.0. The generic form below rounds (2.0 * distance / total_steps) *before* scaling by
  // index, so at index == total_steps/2 it is NOT exactly 0.0 for most distances (e.g.
  // D = 1999.9998126362109 with total_steps = 3000 gives -2.27e-13).
  if ( index == 0 ) 
    return -distance;
  if ( index == total_steps / 2 ) 
    return 0.0;
  if ( index == total_steps ) 
    return distance;

  return( -distance + ( 2.0 * distance / total_steps ) * index );
}


constexpr double ACToolboxWoss::yGrid3DValue( int index, int total_y_steps, double y_range ) {
  if ( total_y_steps <= 0 || index < 0 || index >= total_y_steps )
    return std::numeric_limits<double>::quiet_NaN();

  if ( total_y_steps == 1 )
    return 0.0;

  // Snapped endpoints and centre row (total_y_steps is forced odd, see setYSteps3D()).
  if ( index == 0 ) 
    return -y_range / 2.0;
  if ( index == (total_y_steps - 1) / 2 ) 
    return 0.0;
  if ( index == total_y_steps - 1 ) 
    return y_range / 2.0;

  return( -y_range / 2.0 + index * y_range / ( total_y_steps - 1 ) );
}


bool ACToolboxWoss::initRangeVector() {
  // The transmitter must land exactly on a grid point (index total_range_steps / 2), which
  // requires a positive, even number of intervals; setRangeSteps() enforces the even count.
  if ( total_range_steps <= 0 || total_range_steps % 2 != 0 ) {
    std::cerr << "ACToolboxWoss(" << woss_id << ")::initRangeVector() invalid total_range_steps = "
              << total_range_steps << ", a positive even number is required" << std::endl;
    return false;
  }

  for (int i = 0; i <= total_range_steps; i++) {
    range_vector.push_back( rangeGridValue( i, total_range_steps, total_great_circle_distance ) );
    
    if (debug)
      std::cout << "ACToolboxWoss(" << woss_id << ")::initRangeVector() i = " << i
                << "; curr range = " << range_vector[i] << std::endl; 
  }
  return( range_vector.size() > 0 );
}


bool ACToolboxWoss::initCoordZVector() {
  if (debug) 
    std::cout << "ACToolboxWoss(" << woss_id << ")::initCoordZVector() tx coord = " << tx_coordz << "; rx coord = " << rx_coordz << " ; bearing = " << bearing << std::endl;

  bool valid = true;
  CoordZ curr_coord;
  double curr_bathy;

  // The transmitter sits at grid index total_range_steps/2 (range 0.0) and the receiver at the
  // last index (range +D). Those indices are snapped bit-exactly by rangeGridValue(), and they
  // are identified here by INDEX: comparing the computed range value against 0.0 / +D fails for
  // distances that are not floating-point friendly (e.g. D = 1999.9998126362109 gives a midpoint
  // of -2.27e-13), which used to leave tx_bathy_depth unset and abort on its assertion.
  const int tx_index = total_range_steps / 2;
  const int rx_index = total_range_steps;

  for (size_t idx = 0; idx < range_vector.size(); idx++) {
    const double it = range_vector[idx];

    if ( (int)idx == tx_index ) { // transmitter range
      curr_coord = tx_coordz;
    }
    else if ( (int)idx == rx_index ) { // receiver range
      curr_coord = rx_coordz;
    }
    else {
      curr_coord = CoordZ( Coord::getCoordFromBearing(tx_coordz, bearing, it) );
    }

    curr_bathy = db_manager->getBathymetry( tx_coordz, curr_coord );

    if ( (int)idx == tx_index ) {
      // Bathymetry depth at the transmitter (range 0); used as the tx-side max depth bound.
      tx_bathy_depth = curr_bathy;
    }

    if ( it >= 0) {
      // forward propagation, we need to assert
      assert( curr_bathy != HUGE_VAL && curr_bathy >= 0.0);
    }
    else {
      // negative values, we artificially set to 0.01 we are interested in the forward propagation
      if (curr_bathy == HUGE_VAL || curr_bathy == 0.0) {
        curr_bathy = BATHY_LAND_VALUE;
      }
    }

    
    if (curr_bathy > max_bathymetry_depth) 
      max_bathymetry_depth = curr_bathy;
    if (curr_bathy < min_bathymetry_depth) 
      min_bathymetry_depth = curr_bathy;

    curr_coord.setDepth( curr_bathy );
    
    valid = valid && curr_coord.isValid();

    if (debug)
      std::cout << "ACToolboxWoss(" << woss_id << ")::initCoordZVector() coordinate = " << curr_coord << "; dist = " << tx_coordz.getGreatCircleDistance(curr_coord) << std::endl;

    coordz_vector.push_back(curr_coord);
  }

  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::initCoordZVector() tx_bathy_depth = " << tx_bathy_depth << std::endl;

  assert(tx_bathy_depth != 0.0);

  return valid;
}


bool ACToolboxWoss::initCoordZGrid3D() {
  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::initCoordZGrid3D() total_y_steps_3d = "
              << total_y_steps_3d << "; total_range_steps = " << total_range_steps
              << "; y_range_3d = " << y_range_3d << std::endl;

  coordz_grid_3d.clear();
  x_vec_3d.clear();
  y_vec_3d.clear();

  if (total_y_steps_3d <= 0 || range_vector.empty())
    return false;

  // Size the 3D y-range from the tx-rx great-circle distance so the widest azimuthal
  // beam stays inside the 3D Cartesian grid. Auto (<=0) initializes; user-set (>0) grows.
  if (total_great_circle_distance > 0.0) {
    const double y_range_required = computeRequiredYRange3D( total_great_circle_distance, min_theta_rx_3d, max_theta_rx_3d, min_beta_tx_3d, max_beta_tx_3d );
    if (y_range_3d <= 0.0) {
      y_range_3d = y_range_required;
    } 
    else if (y_range_3d < y_range_required) {
      std::cerr << "ACToolboxWoss(" << woss_id << ")::initCoordZGrid3D() y_range_3d = "
                << y_range_3d << " is < than y_range_required = " << y_range_required
                << " to contain the widest beam" << std::endl;
      exit(1);
    }
  }

  // Compute x_vec_3d the same way as range_vector (2D case: x is the range)
  x_vec_3d = range_vector;

  // Compute y_vec_3d: spans [-y_range_3d/2, +y_range_3d/2] with total_y_steps_3d points.
  // yGrid3DValue() snaps the endpoints and the centre row exactly, so the transmitter row
  // (y == 0.0) is always present and identifiable by index (total_y_steps_3d is forced odd by
  // setYSteps3D()).
  for (int j = 0; j < total_y_steps_3d; ++j)
    y_vec_3d.push_back( yGrid3DValue( j, total_y_steps_3d, y_range_3d ) );

  // Transmitter cell of the grid: the x index of range 0.0 (total_range_steps/2, see
  // rangeGridValue) and the centre y index. Detection is by index, not by value: the x grid comes
  // from range_vector and comparing sqrt(x^2 + y^2) against 0.0 fails whenever the tx-rx distance
  // is not floating-point friendly, which used to leave tx_bathy_depth unset in 3D as well.
  const int tx_x_index = total_range_steps / 2;
  const int tx_y_index = (total_y_steps_3d - 1) / 2;

  bool valid = true;

  for (size_t j = 0; j < y_vec_3d.size(); ++j) {
    double y_j = y_vec_3d[j];

    std::vector<CoordZ> row;
    for (size_t i = 0; i < x_vec_3d.size(); ++i) {
      double x_i = x_vec_3d[i];

      const bool is_tx_cell = ( (int)i == tx_x_index && (int)j == tx_y_index );

      // Compute the CoordZ at (x_i, y_j) in the local tangent plane at tx_coordz
      CoordZ dest_coord;
      double r = std::sqrt(x_i * x_i + y_j * y_j);
      if ( is_tx_cell ) {
        // At the origin (x == 0.0 && y == 0.0), the destination is the transmitter itself
        dest_coord = tx_coordz;
      }
      else {
        double theta = std::atan2(y_j, x_i);  // angle from initial bearing [radians]
        dest_coord = CoordZ( Coord::getCoordFromBearing(tx_coordz, bearing + theta, r) );
      }

      double curr_bathy = db_manager->getBathymetry( tx_coordz, dest_coord );

      if ( is_tx_cell ) {
        // At the origin (x == 0.0 && y == 0.0) the point is the transmitter itself.
        tx_bathy_depth = curr_bathy;
      }

      if ( x_i >= 0) {
        // forward propagation, we need to assert
        assert( curr_bathy != HUGE_VAL && curr_bathy >= 0);
      }
      else {
        // negative values, we artificially set to 0.01 we are interested in the forward propagation
        if (curr_bathy == HUGE_VAL || curr_bathy == 0.0) {
          curr_bathy = BATHY_LAND_VALUE;
        }
      }

      dest_coord.setDepth( curr_bathy );

      valid = valid && dest_coord.isValid();
   
      if (curr_bathy > max_bathymetry_depth) 
        max_bathymetry_depth = curr_bathy;
      if (curr_bathy < min_bathymetry_depth) 
        min_bathymetry_depth = curr_bathy;

      if (debug)
        std::cout << "ACToolboxWoss(" << woss_id << ")::initCoordZGrid3D() j = " << j
                  << "; i = " << i << "; x = " << x_i
                  << "; y = " << y_j << "; r = " << r << std::endl
                  << "; coord = " << dest_coord 
                  << "; min_bathymetry_depth = " << min_bathymetry_depth 
                  << "; max_bathymetry_depth = " << max_bathymetry_depth  << std::endl;

      row.push_back(dest_coord);
    }
    coordz_grid_3d.push_back(row);
  }

  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::initCoordZGrid3D() grid size = "
              << coordz_grid_3d.size() << " x " << (coordz_grid_3d.empty() ? 0 : coordz_grid_3d[0].size()) 
              << "; tx_bathy_depth = " << tx_bathy_depth << std::endl;

  assert(tx_bathy_depth != 0.0);

  return valid;
}


bool ACToolboxWoss::initAltimetry() {
  altimetry_value = db_manager->getAltimetry( tx_coordz, rx_coordz, total_range_steps );
  
  bool ret_value = false;

  altimetry_value->setRange(tx_coordz.getGreatCircleDistance(rx_coordz));
  altimetry_value->setTotalRangeSteps(total_range_steps);
  altimetry_value->setDepth( max_bathymetry_depth );
  
  if (debug) 
    std::cout << "ACToolboxWoss(" << woss_id << ")::initAltimetry() altimetry_value = " << *altimetry_value << std::endl;

  if ( altimetry_value->isValid() == true ) {
    if (debug) 
      std::cout << "ACToolboxWoss(" << woss_id << ")::initAltimetry() range =  " << altimetry_value->getRange() 
                << "; total range steps = " << altimetry_value->getTotalRangeSteps() << std::endl;

    ret_value = altimetry_value->initialize();

    if ( ret_value == true ) {
      min_altimetry_depth = altimetry_value->getMinAltimetryValue();
      max_altimetry_depth = altimetry_value->getMaxAltimetryValue();

      if (debug) 
        std::cout << "ACToolboxWoss(" << woss_id << ")::initAltimetry() Altimetry = " 
                  << *altimetry_value
                  << "; min altim depth = " << min_altimetry_depth 
                  << "; max altim depth = " << max_altimetry_depth << std::endl;
    }
  }
  else {
    ret_value = false;
  }
  return( ret_value );
}


bool ACToolboxWoss::initAltimetry3D() {
  bool ret_val = false;
  altimetry_3d.clear();
  altimetry_3d.resize( static_cast<size_t>( total_y_steps_3d ) );

  // range_vector is populated by initRangeVector(); coordz_grid_3d by initCoordZGrid3D().
  // Both are required to address one Altimetry per y-row.
  if ( total_y_steps_3d <= 0 || range_vector.empty() || coordz_grid_3d.empty() )
    return ret_val;

  const double x_last = range_vector.back();

  for ( int j = 0; j < total_y_steps_3d; ++j ) {
    // Empty per-row profile: one Altimetry per y-row, keyed by the along-row grid coordinate
    // x_vec_3d, every value resolved at the cell's TRUE generator distance through the scalar
    // circle-symmetry map (any map-generator position, not only tx).
    auto alt = SDefHandler::instance().createAltimetry();

    for ( size_t i = 0; i < x_vec_3d.size(); ++i ) {
      const double v = db_manager->getAltimetryValue( tx_coordz, coordz_grid_3d[ static_cast<size_t>( j ) ][ i ] );

      // Missed cells are skipped (the profile then samples them at the nearest resolved key
      // via findNearestValue); the insertValue HUGE_VAL assert is never triggered.
      if ( v != HUGE_VAL )
        alt->insertValue( x_vec_3d[ i ], v );
    }

    if ( alt != nullptr && alt->isValid() == true ) {
      // we have at least one resolved cell in this row
      ret_val = true;
      // SetRange(x_last) makes the row Altimetry span the x_vec_3d extent;
      // initialize() then builds the range profile keyed to x_vec_3d.
      alt->setRange( x_last );
      alt->setTotalRangeSteps( total_range_steps );
      alt->setDepth( max_bathymetry_depth );
      alt->initialize();

      // Fold this row's surface extremes into the inherited running min/max. The members
      // start at HUGE_VAL / -HUGE_VAL (constructor sentinels), so the first valid row sets
      // them and later rows keep the global extreme; no valid row leaves them at the sentinels.
      const double curr_min_alt = alt->getMinAltimetryValue();
      const double curr_max_alt = alt->getMaxAltimetryValue();
      if ( curr_min_alt < min_altimetry_depth )
        min_altimetry_depth = curr_min_alt;
      if ( curr_max_alt > max_altimetry_depth )
        max_altimetry_depth = curr_max_alt;

      if (debug)
        std::cout << "ACToolboxWoss(" << woss_id << ")::initAltimetry3D() row " << j << " alt = " << *alt << std::endl;

      altimetry_3d[ static_cast<size_t>( j ) ] = std::move( alt );
    }
    // else: altimetry_3d[j] stays nullptr -> flat 0.0 surface in writeAltimetryFile() 3D branch.
  }

  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::initAltimetry3D() min_altimetry_depth = "
              << min_altimetry_depth << "; max_altimetry_depth = " << max_altimetry_depth
              << "; ret_val = " << ret_val << std::endl;

  return ret_val;
}


bool ACToolboxWoss::isAltimetryValid() const {
  if (is3DMode() == true) {
    // 3D mode: every y-row must be set and valid.
    if (altimetry_3d.size() != static_cast<size_t>( total_y_steps_3d ))
      return false;

    for ( const auto& alt : altimetry_3d ) {
      if ( alt == nullptr || alt->isValid() == false )
        return false;
    }
    return true;
  }

  // 2D mode
  return ( altimetry_value != nullptr && altimetry_value->isValid() );
}



bool ACToolboxWoss::initSedimentMap(SedimentMap& sedim_map, SedimentGrid& sediment_grid, SedimentReqType req_type) {
  sedim_map.clear();
  sediment_grid.clear();
  sediment_grid.reserve( coordz_vector.size() );

  for (auto it = coordz_vector.cbegin() ; it != coordz_vector.cend(); ++it) {
    auto curr_sediment = db_manager->getSediment( tx_coordz, *it, req_type );

    if ( curr_sediment->isValid() ) {
      if (debug)
        std::cout << "ACToolboxWoss(" << woss_id << ")::initSedimentMap() i = " 
                  << std::distance(coordz_vector.cbegin(), it) 
                  << "; sediment = " << *curr_sediment << std::endl;

      const Sediment* existing = checkSedimentUnicity( *curr_sediment, sedim_map );

      if ( existing == nullptr ) {
        auto key = std::distance(coordz_vector.cbegin(), it);
        auto ret = sedim_map.try_emplace( key, std::move(curr_sediment) );
        
        assert(ret.second == true);

        if (debug)
          std::cout << "ACToolboxWoss(" << woss_id << ")::initSedimentMap() unique sedim found, i = " 
                    << ret.first->first << "; range = " << range_vector[ret.first->first]
                    << "; sediment map size = " << sedim_map.size() << std::endl;

        sediment_grid.push_back( ret.first->second.get() );
      }
      else {
        // duplicate of an already-owned sediment: store the canonical pointer in the grid
        sediment_grid.push_back( existing );
      }
    }
    else {
      if (debug) 
        std::cout << "ACToolboxWoss(" << woss_id << ")::initSedimentMap() invalid sediment at range step i = " 
                  << std::distance(coordz_vector.cbegin(), it) << std::endl;

      sediment_grid.push_back( nullptr );
    }
  }

  if (debug) 
    std::cout << "ACToolboxWoss(" << woss_id << ")::initSedimentMap() sediment map size = " << sedim_map.size() 
              << std::endl;

  return( sedim_map.size() > 0 );
}


bool ACToolboxWoss::initSedimentMap3D(SedimentMap3D& sedim_map, SedimentGrid3D& sedim_grid, SedimentReqType req_type) {
  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << "):initSedimentMap3D() total_y_steps_3d = "
              << total_y_steps_3d << "; total_range_steps = " << total_range_steps << std::endl;

  sedim_map.clear();
  sedim_grid.clear();

  if (coordz_grid_3d.empty())
    return false;

  for (size_t iy = 0; iy < coordz_grid_3d.size(); ++iy) {
    std::vector<const Sediment*> row;
    for (size_t ir = 0; ir < coordz_grid_3d[iy].size(); ++ir) {
      const CoordZ& grid_point = coordz_grid_3d[iy][ir];
      auto curr_sediment = db_manager->getSediment( tx_coordz, grid_point, req_type );

      if (debug)
        std::cout << "ACToolboxWoss(" << woss_id << ")::initSedimentMap3D() iy = " << iy << "; ir = " << ir 
                  << "; grid_point = " << grid_point << "; curr_sediment = " << *curr_sediment << std::endl;

      const Sediment* stored_ptr = nullptr;

      if ( curr_sediment->isValid() ) {
        // Check unicity against existing entries in sedim_map
        bool is_unique = true;
        for (const auto& it : sedim_map) {
          if ( *curr_sediment == *(it.second) ) {
            is_unique = false;
            stored_ptr = it.second.get();
            break;
          }
        }

        if (is_unique) {
          auto key = std::make_pair( static_cast<int>(iy), static_cast<int>(ir) );
          auto ret = sedim_map.try_emplace( key, std::move(curr_sediment) );

          assert(ret.second == true);
          stored_ptr = ret.first->second.get();

          if (debug)
            std::cout << "ACToolboxWoss(" << woss_id << ")::initSedimentMap3D() unique sediment found, iy = " << iy
                      << "; ir = " << ir << "; sediment map 3d size = " << sedim_map.size() << std::endl;
        }
      }
      else {
        if (debug)
          std::cout << "ACToolboxWoss(" << woss_id << ")::initSedimentMap3D() invalid sediment at iy = " << iy
                    << "; ir = " << ir << std::endl;
      }

      row.push_back(stored_ptr);
    }
    sedim_grid.push_back(row);
  }

  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << "):initSedimentMap3D() sediment map 3d size = " << sedim_map.size() << std::endl;

  return( sedim_map.size() > 0 );
}


const Sediment* ACToolboxWoss::checkSedimentUnicity( const Sediment& ref, const SedimentMap& sedim_map ) const {
  for( const auto& it : sedim_map) {
    if( ref == (*it.second) ) {
      return it.second.get();
    }
  }
  return nullptr;
}


bool ACToolboxWoss::initSSPMap( SSPGrid& ssp_grid ) {
  ssp_map.clear();
  ssp_grid.clear();

  is_ssp_map_transformable = true;

  for( auto it = coordz_vector.cbegin(); it != coordz_vector.cend(); ++it ) {
    auto curr_ssp = db_manager->getSSP( tx_coordz, *it, current_time );

    if ( curr_ssp->isValid() ) {
      is_ssp_map_transformable = is_ssp_map_transformable && curr_ssp->isTransformable();

      min_ssp_depth_set.emplace( curr_ssp->getMinDepthValue() );
      max_ssp_depth_set.emplace( curr_ssp->getMaxDepthValue() );

      if ( curr_ssp->size() > max_ssp_depth_steps ) 
        max_ssp_depth_steps = curr_ssp->size();
      if ( curr_ssp->size() < min_ssp_depth_steps ) 
        min_ssp_depth_steps = curr_ssp->size();

      if (debug) 
        std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap() i = " 
                  << std::distance(coordz_vector.cbegin(), it)
                  << "; ssp = " << *curr_ssp << std::endl;

      const SSP* ret = checkSSPUnicity( *curr_ssp );

      if ( ret == nullptr ) {
        auto key = std::distance(coordz_vector.cbegin(), it);
        auto r = ssp_map.try_emplace( key, std::move(curr_ssp) );

        assert( r.second == true );

        ssp_grid.push_back( r.first->second.get() );
      }
      else {
        ssp_grid.push_back( ret );
      }
    }
    else {
      ssp_grid.push_back( nullptr );

      if (debug)
        std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap() invalid ssp at range step i = "
                  << std::distance(coordz_vector.cbegin(), it) << std::endl;
    }
  }

  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap() ssp vector size = " 
              << ssp_map.size() << std::endl;

  return( ssp_map.size() > 0 );
}


bool ACToolboxWoss::initSSPMap3D() {
  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap3D() total_y_steps_3d = "
              << total_y_steps_3d << "; total_range_steps = " << total_range_steps << std::endl;

  ssp_map_3d.clear();

  if (coordz_grid_3d.empty())
    return false;

  is_ssp_map_transformable = true;

  for (size_t iy = 0; iy < coordz_grid_3d.size(); ++iy) {
    for (size_t ir = 0; ir < coordz_grid_3d[iy].size(); ++ir) {
      const CoordZ& grid_point = coordz_grid_3d[iy][ir];
      auto curr_ssp = db_manager->getSSP( tx_coordz, grid_point, current_time );

      if ( curr_ssp->isValid() ) {
        is_ssp_map_transformable = is_ssp_map_transformable && curr_ssp->isTransformable();

        min_ssp_depth_set.emplace( curr_ssp->getMinDepthValue() );
        max_ssp_depth_set.emplace( curr_ssp->getMaxDepthValue() );

        if ( curr_ssp->size() > max_ssp_depth_steps )
          max_ssp_depth_steps = curr_ssp->size();
        if ( curr_ssp->size() < min_ssp_depth_steps )
          min_ssp_depth_steps = curr_ssp->size();

        if (debug) 
          std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap3D() iy = " 
                    << iy << "; ir = " << ir << "; grid_point = " << grid_point
                    << "; ssp = " << *curr_ssp << std::endl;

        // Check unicity against existing entries in ssp_map_3d, remembering the canonical key
        // (the first position that already holds an equal profile) for every grid position.
        bool is_unique = true;
        std::pair<int,int> canonical_key( static_cast<int>(iy), static_cast<int>(ir) );
        for (const auto& it : ssp_map_3d) {
          if ( *curr_ssp == *(it.second) ) {
            is_unique = false;
            canonical_key = it.first;
            break;
          }
        }

        if (is_unique) {
          auto key = std::make_pair( static_cast<int>(iy), static_cast<int>(ir) );
          auto ret = ssp_map_3d.try_emplace( key, std::move(curr_ssp) );

          assert(ret.second == true);

          // This position is its own canonical profile
          ssp_pos_index_3d[key] = key;

          if (debug)
            std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap3D() unique SSP found, iy = " << iy
                      << "; ir = " << ir << "; ssp map 3d size = " << ssp_map_3d.size() << std::endl;
        }
        else {
          // Duplicate of an existing profile: remember which canonical position it resolves to so
          // the matrix writer can resolve this position to its own profile (never first_ssp).
          ssp_pos_index_3d[std::make_pair( static_cast<int>(iy), static_cast<int>(ir) )] = canonical_key;
        }
      }
      else {
        if (debug)
          std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap3D() invalid ssp at iy = " << iy
                    << "; ir = " << ir << std::endl;
      }
    }
  }

  // Build the non-lossy reduced x/y index sets for the SSP matrix (endpoints always kept, plus
  // interior change-points). Requires ssp_map_3d and ssp_pos_index_3d populated above.
  computeReducedSSPGrid3D();

  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::initSSPMap3D() ssp map 3d size = " << ssp_map_3d.size() << std::endl;

  return( ssp_map_3d.size() > 0 );
}


void ACToolboxWoss::computeReducedSSPGrid3D() {
  if (coordz_grid_3d.empty())
    return;

  const int nx = static_cast<int>(x_vec_3d.size());
  const int ny = static_cast<int>(y_vec_3d.size());

  // Resolve a grid position (y_index, range_index) to its canonical SSP, or nullptr when the
  // position is invalid/missing (never populated in ssp_pos_index_3d).
  auto get_canonical_ssp = [&]( int iy, int ir ) -> const SSP* {
    auto pos_it = ssp_pos_index_3d.find( std::make_pair( iy, ir ) );
    if ( pos_it == ssp_pos_index_3d.end() )
      return nullptr;
    auto map_it = ssp_map_3d.find( pos_it->second );
    return ( map_it == ssp_map_3d.end() ) ? nullptr : map_it->second.get();
  };

  // Reduced x index set: the two grid endpoints (0 and nx-1) are always kept, plus every interior
  // index ir that is a change-point (its SSP differs, per SSP::operator==, from an x neighbour for
  // at least one y-row). A missing neighbour is treated as "different" so a possibly-varying point
  // is never dropped.
  ssp_x_reduced_indices_3d.clear();
  if ( nx > 0 ) {
    ssp_x_reduced_indices_3d.push_back( 0 );
    for ( int ir = 1; ir < nx - 1; ++ir ) {
      bool is_change_point = false;
      for ( int iy = 0; iy < ny && !is_change_point; ++iy ) {
        const SSP* s_curr = get_canonical_ssp( iy, ir );
        const SSP* s_left = get_canonical_ssp( iy, ir - 1 );
        const SSP* s_right = get_canonical_ssp( iy, ir + 1 );
        if ( !s_curr || !s_left || !s_right ) {
          is_change_point = true;
        }
        else if ( !( *s_curr == *s_left ) || !( *s_curr == *s_right ) ) {
          is_change_point = true;
        }
      }
      if ( is_change_point )
        ssp_x_reduced_indices_3d.push_back( ir );
    }
    if ( nx - 1 != 0 )
      ssp_x_reduced_indices_3d.push_back( nx - 1 );
  }

  // Reduced y index set: symmetric reduction along y.
  ssp_y_reduced_indices_3d.clear();
  if ( ny > 0 ) {
    ssp_y_reduced_indices_3d.push_back( 0 );
    for ( int jy = 1; jy < ny - 1; ++jy ) {
      bool is_change_point = false;
      for ( int ix = 0; ix < nx && !is_change_point; ++ix ) {
        const SSP* s_curr = get_canonical_ssp( jy, ix );
        const SSP* s_up = get_canonical_ssp( jy - 1, ix );
        const SSP* s_down = get_canonical_ssp( jy + 1, ix );
        if ( !s_curr || !s_up || !s_down ) {
          is_change_point = true;
        }
        else if ( !( *s_curr == *s_up ) || !( *s_curr == *s_down ) ) {
          is_change_point = true;
        }
      }
      if ( is_change_point )
        ssp_y_reduced_indices_3d.push_back( jy );
    }
    if ( ny - 1 != 0 )
      ssp_y_reduced_indices_3d.push_back( ny - 1 );
  }

  if (debug)
    std::cout << "ACToolboxWoss(" << woss_id << ")::computeReducedSSPGrid3D() nx_red = "
              << ssp_x_reduced_indices_3d.size() << "; ny_red = " << ssp_y_reduced_indices_3d.size() << std::endl;
}


const SSP* ACToolboxWoss::checkSSPUnicity( const SSP& ref ) const {
  for( const auto& it : ssp_map ) {
    if( ref == *(it.second) ) {
      return it.second.get();
    }
  }

  return nullptr;
}

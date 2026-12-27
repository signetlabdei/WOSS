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
 * @file   bellhop-woss.cpp
 * @author Federico Guerra
 * 
 * @brief Provides the implementation of woss::BellhopWoss class
 *
 * Provides the implementation of woss::BellhopWoss class
 */

#include <algorithm>
#include <cmath>
#include <iostream>
#include <cstdlib>
#include <iomanip>
#include <iterator>
#include <set>
#include <altimetry-definitions.h>
#include "bellhop-woss.h"


static constexpr inline int BELLHOP_NOT_SET = (-3000);

static constexpr inline const char* WOSS_BELLHOP_NAME = "bellhop";  /**< Bellhop configuration file name */

static constexpr inline const char* WOSS_BELLHOP_ATI = ".ati"; /**< Bellhop altimetry file extension */

static constexpr inline const char* WOSS_BELLHOP_BTY = ".bty"; /**< Bellhop batimetry file extension */

#if 0
static constexpr inline const char* WOSS_BELLHOP_TRC = ".trc"; /**< Bellhop top reflection coefficients file extension */

static constexpr inline const char* WOSS_BELLHOP_BRC = ".brc"; /**< Bellhop bottom reflection coefficients file extension */
#endif 

static constexpr inline const char* WOSS_BELLHOP_SBP = ".sbp"; /**< Bellhop source beam pattern extension */

static constexpr inline const char* WOSS_BELLHOP_SSP = ".ssp"; /**< Bellhop SSP matrix file extension */

static constexpr inline const char* WOSS_BELLHOP_SHD = ".shd"; /**< Bellhop binary SHD file extension */

static constexpr inline const char* WOSS_BELLHOP_ARR = ".arr";  /**< Bellhop ARR file extension */

static constexpr inline const char* WOSS_BELLHOP_ENV = ".env";  /**< Bellhop configuration file extension */

static constexpr inline const char* WOSS_BATHYMETRY_MODE_SLOPE = "S"; /**< Bathymetry write method: Slope */

static constexpr inline const char* WOSS_BATHYMETRY_MODE_DISCRETE = "D"; /**< Bathymetry write method: Discrete */

static constexpr inline const char* WOSS_BATHYMETRY_TYPE_REGULAR = "R"; /**< 3D bathymetry type-code first char: regular grid */

static constexpr inline const char* WOSS_BATHYMETRY_TYPE_CURVILINEAR = "C"; /**< 3D bathymetry type-code first char: curvilinear grid */

static constexpr inline char WOSS_BATHYMETRY_TYPE_LONG_SYNTAX = 'L'; /**< Bathymetry write method: Long, with geoacustic */

using namespace woss;


BellhopWoss::BellhopWoss() 
: use_thorpe_att(true),
  beam_options(),
  bathymetry_type(),
  bathymetry_method(),
  altimetry_type(),
  bellhop_op_mode(),
  bellhop_env_file(),
  bathymetry_file(),
  altimetry_file(),
  beam_pattern_file(),
  ssp_file(),
  shd_file(),
  arr_file(),
  bellhop_path(""),
  bellhop_bin_name(WOSS_BELLHOP_BIN_NAME),
  bellhop_arr_syntax(BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2),
  bellhop_shd_syntax(BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1),
  curr_path(),
  tx_min_depth_offset(0.0),
  tx_max_depth_offset(0.0),
  tx_min_x_offset(0.0),
  tx_max_x_offset(0.0),
  tx_min_y_offset(0.0),
  tx_max_y_offset(0.0),
  total_transmitters(BELLHOP_NOT_SET),
  total_rx_depths(BELLHOP_NOT_SET),
  rx_min_depth_offset(0.0),
  rx_max_depth_offset(0.0),
  total_rx_ranges(BELLHOP_NOT_SET),
  rx_min_range_offset(0.0),
  rx_max_range_offset(0.0),
  total_rays(BELLHOP_NOT_SET),
  min_angle(BELLHOP_NOT_SET),
  max_angle(BELLHOP_NOT_SET),
  min_normalized_ssp_depth(HUGE_VAL),
  max_normalized_ssp_depth(0.0),
  curr_norm_ssp_depth_steps(BELLHOP_NOT_SET),
  transform_ssp_depth_steps(BELLHOP_NOT_SET),
  transducer(nullptr),
  bp_initial_bearing(0.0),
  bp_vertical_rotation(0.0),
  bp_horizontal_rotation(0.0),
  bp_mult_costant(1.0),
  bp_add_costant(0.0),
  using_ssp_file(false),
  using_press_mode(false),
  using_time_arrival_mode(false),
  normalized_ssp_map(),
  randomized_ssp_map(),
  box_depth(BELLHOP_NOT_SET),
  box_range(BELLHOP_NOT_SET),
   model_type(BellhopModel::BELLHOP_2D),
   box_x_3d(-1.0),
   box_y_3d(-1.0),
   f_out(),
   bathy_x_reduced_indices_3d(),
   bathy_y_reduced_indices_3d()
{

}


BellhopWoss::BellhopWoss(const CoordZ& tx, const CoordZ& rx, const Time& start_t, const Time& end_t, double start_freq, double end_freq, double freq_step )  
: ACToolboxWoss( tx, rx, start_t, end_t, start_freq, end_freq, freq_step ), 
  use_thorpe_att(true),
  beam_options(),
  bathymetry_type(),
  bathymetry_method(),
  altimetry_type(),
  bellhop_op_mode(),
  bellhop_env_file(),
  bathymetry_file(),
  altimetry_file(),
  beam_pattern_file(),
  ssp_file(),
  shd_file(),
  arr_file(),
  bellhop_path(""),
  bellhop_bin_name(WOSS_BELLHOP_BIN_NAME),
  bellhop_arr_syntax(BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2),
  bellhop_shd_syntax(BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1),
  curr_path(),
  tx_min_depth_offset(0.0),
  tx_max_depth_offset(0.0),
  tx_min_x_offset(0.0),
  tx_max_x_offset(0.0),
  tx_min_y_offset(0.0),
  tx_max_y_offset(0.0),
  total_transmitters(BELLHOP_NOT_SET),
  total_rx_depths(BELLHOP_NOT_SET),
  rx_min_depth_offset(0.0),
  rx_max_depth_offset(0.0),
  total_rx_ranges(BELLHOP_NOT_SET),
  rx_min_range_offset(0.0),
  rx_max_range_offset(0.0),
  total_rays(BELLHOP_NOT_SET),
  min_angle(BELLHOP_NOT_SET),
  max_angle(BELLHOP_NOT_SET),
  min_normalized_ssp_depth(HUGE_VAL),
  max_normalized_ssp_depth(0.0),
  curr_norm_ssp_depth_steps(BELLHOP_NOT_SET),
  transform_ssp_depth_steps(BELLHOP_NOT_SET),
  transducer(nullptr),
  bp_initial_bearing(0.0),
  bp_vertical_rotation(0.0),
  bp_horizontal_rotation(0.0),
  bp_mult_costant(1.0),
  bp_add_costant(0.0),
  using_ssp_file(false),
  using_press_mode(false),
  using_time_arrival_mode(false),
  normalized_ssp_map(),
  randomized_ssp_map(),
  box_depth(BELLHOP_NOT_SET),
  box_range(BELLHOP_NOT_SET),
   model_type(BellhopModel::BELLHOP_2D),
   box_x_3d(-1.0),
   box_y_3d(-1.0),
   f_out(),
   bathy_x_reduced_indices_3d(),
   bathy_y_reduced_indices_3d()
{

}


bool BellhopWoss::isValid() const {
  return ( ACToolboxWoss::isValid() && isValidBhMode(bellhop_op_mode) && total_transmitters != BELLHOP_NOT_SET && total_rx_depths != BELLHOP_NOT_SET 
        && total_range_steps != BELLHOP_NOT_SET && total_rx_ranges != BELLHOP_NOT_SET && total_rays != BELLHOP_NOT_SET 
        && min_angle != BELLHOP_NOT_SET && max_angle != BELLHOP_NOT_SET );
}


BellhopWoss& BellhopWoss::setBhMode( const std::string& mode ) {
  if (isValidBhMode(mode) == true) {
    bellhop_op_mode = mode;

    if ( mode == "A" || mode == "a" ) {
      using_time_arrival_mode = true;
      using_press_mode = false;
    }
    else if (mode == "C" || mode == "I" || mode == "S") {
      using_press_mode = true;
      using_time_arrival_mode = false;
    }
  }
  else {
    std::cerr << "BellhopWoss(" << woss_id << ")::setBhMode() ERROR wrong Bellhop Mode!" << std::endl;
    exit(1);
  }

  return *this;
}


void BellhopWoss::resetNormalizedDbSSP()
{
  normalized_ssp_map.clear();
  normalized_ssp_map_3d.clear();
  randomized_ssp_map_3d.clear();
}


void BellhopWoss::normalizeDbSSP() {
  double max_bathy_depth;
  max_bathy_depth = max_bathymetry_depth;

  bool is_normalized_matrix = ( min_ssp_depth_set.size() == 1 && max_ssp_depth_set.size() == 1 
                             && min_ssp_depth_steps == max_ssp_depth_steps );

  if (debug)
    std::cout << "BellhopWoss::normalizeDbSSP() is_ssp_map_transformable = " << is_ssp_map_transformable
              << "; transform_ssp_depth_steps = " << transform_ssp_depth_steps 
              << "; is_normalized_matrix = " << is_normalized_matrix << std::endl;

  if ((is_ssp_map_transformable == true) && (transform_ssp_depth_steps > 0)) {  
    min_normalized_ssp_depth = std::min( min_altimetry_depth, *( min_ssp_depth_set.begin() ) );

    if (max_bathy_depth <= *( max_ssp_depth_set.rbegin()))
      max_normalized_ssp_depth = max_bathy_depth;
    else
      max_normalized_ssp_depth = *( max_ssp_depth_set.rbegin());

    if (debug) 
      std::cout << "BellhopWoss::normalizeDbSSP() min norm ssp depth = " << min_normalized_ssp_depth
                << "; min alt depth = " << min_altimetry_depth 
                << "; max_normalized_ssp_depth " << max_normalized_ssp_depth 
                << "; max_bathy_depth = " << max_bathy_depth << std::endl;
    
    const SSP* prev_written_ssp = nullptr;
    size_t prev_written_idx = 0;
    // ssp_grid holds canonical pointers (initSSPMap unicity): equal profiles share the same pointer
    for (size_t i = 0; i < ssp_grid.size(); ++i) {
      if (ssp_grid[i] == nullptr)
        continue;
      if (prev_written_ssp != nullptr) {
        if (ssp_grid[i] == prev_written_ssp) {
          prev_written_idx = i;  // constant run: the pinned last range advances with the run
          continue;
        }
        // Transition: pin the last range step of the run that just ended so Bellhop's linear
        // range interpolation stays exact across the whole constant region.
        if (normalized_ssp_map.find( range_vector[prev_written_idx] ) == normalized_ssp_map.end()) {
          normalized_ssp_map[ range_vector[prev_written_idx] ] = ssp_grid[prev_written_idx]->transform( tx_coordz,
                  min_normalized_ssp_depth, max_normalized_ssp_depth, transform_ssp_depth_steps );
          assert( normalized_ssp_map[ range_vector[prev_written_idx] ]->isValid() );
        }
      }

      normalized_ssp_map[ range_vector[i] ] = ssp_grid[i]->transform( tx_coordz,
                min_normalized_ssp_depth, max_normalized_ssp_depth, transform_ssp_depth_steps );

      assert( normalized_ssp_map[ range_vector[i] ]->isValid() );

      prev_written_ssp = ssp_grid[i];
      prev_written_idx = i;
    }

    curr_norm_ssp_depth_steps = normalized_ssp_map.begin()->second->size(); 

    return;
  }

  if ( is_normalized_matrix == true ) {
    const SSP* prev_written_ssp = nullptr;
    size_t prev_written_idx = 0;
    // ssp_grid holds canonical pointers (initSSPMap unicity): equal profiles share the same pointer
    for (size_t i = 0; i < ssp_grid.size(); ++i) {
      if (ssp_grid[i] == nullptr)
        continue;
      if (prev_written_ssp != nullptr) {
        if (ssp_grid[i] == prev_written_ssp) {
          prev_written_idx = i;  // constant run: the pinned last range advances with the run
          continue;
        }
        // Transition: pin the last range step of the run that just ended so Bellhop's linear
        // range interpolation stays exact across the whole constant region.
        if (normalized_ssp_map.find( range_vector[prev_written_idx] ) == normalized_ssp_map.end())
          normalized_ssp_map[ range_vector[prev_written_idx] ] = ssp_grid[prev_written_idx]->truncate( ceil(max_bathy_depth) );
      }

      normalized_ssp_map[ range_vector[i] ] = ssp_grid[i]->truncate( ceil(max_bathy_depth) );

      prev_written_ssp = ssp_grid[i];
      prev_written_idx = i;
    }

    min_normalized_ssp_depth = *( min_ssp_depth_set.begin() );
    max_normalized_ssp_depth = *( max_ssp_depth_set.rbegin() );

    if (max_bathy_depth <= *( max_ssp_depth_set.rbegin()))
      max_normalized_ssp_depth = ceil(max_bathy_depth);
    else
      max_normalized_ssp_depth = *( max_ssp_depth_set.rbegin());

    curr_norm_ssp_depth_steps = normalized_ssp_map.begin()->second->size();

    return;
  }

  normalized_ssp_map[0.0] = ssp_map.begin()->second->clone();
  min_normalized_ssp_depth = ssp_map.begin()->second->getMinDepthValue();
  max_normalized_ssp_depth = ssp_map.begin()->second->getMaxDepthValue();
  curr_norm_ssp_depth_steps = ssp_map.begin()->second->size();
}


void BellhopWoss::normalizeDbSSP3D() {
  if (ssp_map_3d.empty())
    return;

  double max_bathy_depth = max_bathymetry_depth;

  bool is_normalized_matrix = ( min_ssp_depth_set.size() == 1 && max_ssp_depth_set.size() == 1 
                             && min_ssp_depth_steps == max_ssp_depth_steps );

  if (debug)
    std::cout << "BellhopWoss::normalizeDbSSP3D() is_ssp_map_transformable = " << is_ssp_map_transformable
              << "; transform_ssp_depth_steps = " << transform_ssp_depth_steps 
              << "; is_normalized_matrix = " << is_normalized_matrix << std::endl;

  if ((is_ssp_map_transformable == true) && (transform_ssp_depth_steps > 0)) {
    min_normalized_ssp_depth = std::min( min_altimetry_depth, *( min_ssp_depth_set.begin() ) );

    if (max_bathy_depth <= *( max_ssp_depth_set.rbegin()))
      max_normalized_ssp_depth = max_bathy_depth;
    else
      max_normalized_ssp_depth = *( max_ssp_depth_set.rbegin());

    if (debug) 
      std::cout << "BellhopWoss::normalizeDbSSP3D() min norm ssp depth = " << min_normalized_ssp_depth
                << "; min alt depth = " << min_altimetry_depth 
                << "; max_normalized_ssp_depth " << max_normalized_ssp_depth 
                << "; max_bathy_depth = " << max_bathy_depth << std::endl;

    for ( const auto& it : ssp_map_3d ) {
      normalized_ssp_map_3d[it.first] = it.second->transform( tx_coordz, 
                  min_normalized_ssp_depth, max_normalized_ssp_depth, transform_ssp_depth_steps);
      assert( normalized_ssp_map_3d[it.first]->isValid() );
    }

    curr_norm_ssp_depth_steps = normalized_ssp_map_3d.begin()->second->size();
    return;
  }

  if ( is_normalized_matrix == true ) {
    for ( const auto& it : ssp_map_3d ) {
      normalized_ssp_map_3d[it.first] = it.second->truncate(ceil(max_bathy_depth));
    }

    min_normalized_ssp_depth = *( min_ssp_depth_set.begin() );
    max_normalized_ssp_depth = *( max_ssp_depth_set.rbegin() );

    if (max_bathy_depth <= *( max_ssp_depth_set.rbegin()))
      max_normalized_ssp_depth = ceil(max_bathy_depth);
    else
      max_normalized_ssp_depth = *( max_ssp_depth_set.rbegin());

    curr_norm_ssp_depth_steps = normalized_ssp_map_3d.begin()->second->size();
    return;
  }

  normalized_ssp_map_3d[ssp_map_3d.begin()->first] = ssp_map_3d.begin()->second->clone();
  min_normalized_ssp_depth = ssp_map_3d.begin()->second->getMinDepthValue();
  max_normalized_ssp_depth = ssp_map_3d.begin()->second->getMaxDepthValue();
  curr_norm_ssp_depth_steps = ssp_map_3d.begin()->second->size();
}


void BellhopWoss::writeNormalizedSSP3D( int curr_run ) {
  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::writeNormalizedSSP3D() 3D = " << is3DMode()
              << "; curr_run = " << curr_run << std::endl;

  // 3D SSP (hexahedral 'H' format or C-linear 'C' format)
  bool using_ssp_file_3d = (normalized_ssp_map_3d.size() > 1);
  bool altimetry_valid = isAltimetryValid();

  // A long-format altimetry file carries the top boundary condition per segment, so the .env
  // top BC must be 'A' (Bellhop ReadBdryPts requires it for the long format) and the top
  // halfspace record must follow the OPTIONS1 line.
  const bool long_alti = ( altimetry_valid
                           && ( altimetry_type.length() > 1 )
                           && ( altimetry_type.at( 1 ) == WOSS_ALTIMETRY_TYPE_LONG_SYNTAX ) );
  // The top BC also becomes 'A' when the top grid holds exactly one uniform non-air sediment, even for
  // a short .ati: the .env top-halfspace record then carries that sediment for the 3D top reflection.
  // Air is excluded (it behaves as vacuum, |R| ~ 0.9995); a mixed/absent top keeps 'V'.
  const Sediment* single_top = singleTopSediment3D();
  const SedimentAir air_ref;
  const bool uniform_non_air_top = ( single_top != nullptr
                                    && single_top->getType() != air_ref.getType() );
  const char top_bc = ( ( long_alti || uniform_non_air_top ) ? 'A' : 'V' );

  if (using_ssp_file_3d)
    f_out << "\'H" << top_bc << "W";
  else
    f_out << "\'C" << top_bc << "W";

  if (use_thorpe_att == true)
    f_out << "T";
  else if (altimetry_valid)
    f_out << " ";   // keep the altimetry flag in the 5th TopOpt position

  f_out << ( altimetry_valid ? "*" : "" )
        << "\'" << std::setw(30) << "! OPTIONS1" << std::endl;

  if ( top_bc == 'A' )
    writeTopHalfspaceRecord();

  f_out << "0 0.0 " << max_normalized_ssp_depth << std::setw(30) << "! NMESH SIGMAS Z(NSSP)" << std::endl;

  // Write SSP inline in .env (C-linear), no .ssp file
  auto it1 = normalized_ssp_map_3d.begin();

  SSP* curr_ssp;
  std::unique_ptr<SSP> tmp_uniq;

  if (curr_run > 0) {
    tmp_uniq = it1->second->randomize(0.0001);
    curr_ssp = tmp_uniq.get();
  } else {
    curr_ssp = it1->second.get();
    tmp_uniq = nullptr;
  }

  // Inline SSP records: ALL six columns read by Bellhop ReadSSP
  // (z c betaR rho alphaI betaI). The four trailing water defaults (0.0 1.0 0.0 0.0)
  // are explicit.
  auto it4 = curr_ssp->begin();
  f_out << std::min((double)it4->first, min_normalized_ssp_depth) << "  " << it4->second << "  0.0  1.0  0.0  0.0  / " << std::endl;
  it4++;

  for (; it4 != curr_ssp->end(); it4++) {
    f_out << it4->first << "  " << it4->second << "  0.0  1.0  0.0  0.0  / " << std::endl;
  }

  if (using_ssp_file_3d == true) {
    // using_ssp_file_3d == true: write .ssp file with extended grid (H format)
    int nx = static_cast<int>(x_vec_3d.size());
    int ny = static_cast<int>(y_vec_3d.size());
    int nz = curr_norm_ssp_depth_steps;

    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::writeNormalizedSSP3D() nx = " << nx
                << "; ny = " << ny << "; nz = " << nz << std::endl;
            
    // Monte Carlo randomization
    NormSSPMap3D* write_ssp_map_3d;
    if (curr_run > 0) {
      randomized_ssp_map_3d.clear();
      for (const auto& it : normalized_ssp_map_3d)
        randomized_ssp_map_3d[it.first] = it.second->randomize(0.0001);
      write_ssp_map_3d = &randomized_ssp_map_3d;
    } else {
      write_ssp_map_3d = &normalized_ssp_map_3d;
    }

    std::ofstream ssp_out ( ssp_file.c_str() );
    assert ( ssp_out.is_open() );
    ssp_out.precision(WOSS_DECIMAL_PRECISION);

    // Reduced (non-lossy) grid dimensions: boundaries (+2) + kept interior/endpoints.
    // ssp_x_reduced_indices_3d / ssp_y_reduced_indices_3d were computed in initSSPMap3D() and always
    // contain the two grid endpoints, so nx_ext' >= 4 and ny_ext' >= 4 (Bellhop needs Nx,Ny >= 2).
    int nx_red = static_cast<int>(ssp_x_reduced_indices_3d.size());
    int ny_red = static_cast<int>(ssp_y_reduced_indices_3d.size());
    int nx_ext = nx_red + 2;
    int ny_ext = ny_red + 2;

    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::writeNormalizedSSP3D() nx_ext = " << nx_ext
                << "; ny_ext = " << ny_ext << "; nz = " << nz << std::endl;

    // x coordinates (km): count, then extra-first / actual / extra-last array
    ssp_out << nx_ext << std::endl;
    ssp_out << std::setw(WOSS_STREAM_TAB_SPACE) << (-box_x_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0;
    for (int p = 0; p < nx_red; ++p)
      ssp_out << std::setw(WOSS_STREAM_TAB_SPACE) << x_vec_3d[ssp_x_reduced_indices_3d[p]] / 1000.0;

    ssp_out << std::setw(WOSS_STREAM_TAB_SPACE) << (box_x_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0 << std::endl;

    // y coordinates (km): count, then extra-first / actual / extra-last array (Cartesian)
    ssp_out << ny_ext << std::endl;
    ssp_out << std::setw(WOSS_STREAM_TAB_SPACE) << (-box_y_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0;
    for (int p = 0; p < ny_red; ++p)
      ssp_out << std::setw(WOSS_STREAM_TAB_SPACE) << y_vec_3d[ssp_y_reduced_indices_3d[p]] / 1000.0;
    
    ssp_out << std::setw(WOSS_STREAM_TAB_SPACE) << (box_y_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0 << std::endl;

    // z coordinates (m): count, then array from first SSP in write map
    ssp_out << nz << std::endl;
    auto& first_ssp = write_ssp_map_3d->begin()->second;
    auto z_it = first_ssp->begin();
    for (int k = 0; k < nz; k++) {
      ssp_out << (k > 0 ? " " : "") << z_it->first;
      z_it++;
    }
    ssp_out << std::endl;

    // SSP matrix: nz * ny_ext rows, each with nx_ext values.
    // The Fortran Hexahedral() reader reads SSP%cMat3(:,iy2,iz2) => all x (nx_ext points) for a
    // fixed (y,z); so the outer loop is z (iz2), then y (iy2), then x (the nx_ext values on the row).
    // rx_actual / ry_actual map each reduced position (including the two extrapolated boundaries per
    // axis) back to its actual grid index; ssp_pos_index_3d then resolves that index to the canonical
    // profile, so heterogeneous fields write the correct SSP at every position (no first_ssp fallback).
    std::vector<int> rx_actual( nx_ext );
    std::vector<int> ry_actual( ny_ext );
    for (int i = 0; i < nx_ext; ++i)
      rx_actual[i] = ssp_x_reduced_indices_3d[ (i == 0) ? 0 : (i < nx_ext - 1 ? i - 1 : nx_red - 1) ];
    for (int j = 0; j < ny_ext; ++j)
      ry_actual[j] = ssp_y_reduced_indices_3d[ (j == 0) ? 0 : (j < ny_ext - 1 ? j - 1 : ny_red - 1) ];
    for (int k = 0; k < nz; k++) {                 // iz2: z layer (outer)
      for (int j = 0; j < ny_ext; j++) {           // iy2: y row
        for (int i = 0; i < nx_ext; i++) {         // ix: x point along the row
          auto key = std::make_pair( ry_actual[j], rx_actual[i] );
          auto pos_it = ssp_pos_index_3d.find( key );
          // valid position -> its canonical profile; invalid (never-valid) position -> shared-depth first profile
          auto ssp_it = ( pos_it != ssp_pos_index_3d.end() )
            ? write_ssp_map_3d->find( pos_it->second )->second->begin()
            : first_ssp->begin();
          std::advance( ssp_it, k );                // z-index k
          ssp_out << (i > 0 ? " " : "") << ssp_it->second;
        }
        ssp_out << std::endl;
      }
    }

    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::writeNormalizedSSP3D() wrote ssp file " << std::endl;

    ssp_out.close();
  }
}


void BellhopWoss::writeNormalizedSSP( int curr_run ) {
  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::writeNormalizedSSP() 3D = " << is3DMode()
              << "; curr_run = " << curr_run << std::endl;

  bool using_ssp_file;

  if (normalized_ssp_map.size() > 1) 
    using_ssp_file = true;
  else 
    using_ssp_file = false;

  // A long-format altimetry file carries the top boundary condition per segment, so the .env
  // top BC must be 'A' (Bellhop ReadBdryPts requires it for the long format) and the top
  // halfspace record must follow the OPTIONS1 line.
  const bool long_alti = ( ( altimetry_value != nullptr ) && ( altimetry_value->isValid() )
                           && ( altimetry_type.length() > 1 )
                           && ( altimetry_type.at( 1 ) == WOSS_ALTIMETRY_TYPE_LONG_SYNTAX ) );
  // The top BC also becomes 'A' when the top grid holds exactly one uniform non-air sediment, even for
  // a short .ati: the .env top-halfspace record then carries that sediment. Air is excluded (vacuum);
  // a mixed/absent top keeps 'V'. (A long 2D .ati overrides the record per segment anyway.)
  const Sediment* single_top = singleTopSediment2D();
  const SedimentAir air_ref;
  const bool uniform_non_air_top = ( single_top != nullptr
                                    && single_top->getType() != air_ref.getType() );
  const char top_bc = ( ( long_alti || uniform_non_air_top ) ? 'A' : 'V' );

  if (using_ssp_file == false) { 
    f_out << "\'C" << top_bc << "W";
  }
  else {
    f_out << "\'Q" << top_bc << "W";
  }
    
  if (use_thorpe_att == true)
    f_out << "T";
  else 
    f_out << " ";
  
  f_out << ( ( (altimetry_value != nullptr) && (altimetry_value->isValid()) ) ? "*" : "" )  
        << "\'" << std::setw(30) << "! OPTIONS1" << std::endl;

  if ( top_bc == 'A' )
    writeTopHalfspaceRecord();
  
  f_out << "0 0.0 " << max_normalized_ssp_depth << std::setw(30) << "! NMESH SIGMAS Z(NSSP)" << std::endl;
 
  auto it1 = normalized_ssp_map.begin();

  /////////////////////////////////////////////
  DConstIter it2;
  DConstIter it3;
  SSP* curr_ssp;
  std::unique_ptr<SSP> tmp_uniq;

  if ( curr_run > 0 ) {
    tmp_uniq = it1->second->randomize( 0.0001 );
    curr_ssp = tmp_uniq.get();
  }
  else {
    curr_ssp = it1->second.get();
    tmp_uniq = nullptr;
  }
  ////////////////////
  auto it4 = curr_ssp->begin();
  // Inline SSP records: ALL six columns read by Bellhop
  // (z c betaR rho alphaI betaI). The four trailing water defaults (0.0 1.0 0.0 0.0)
  // are explicit.
  f_out << std::min( (double)it4->first, min_normalized_ssp_depth ) << "  " << it4->second << "  0.0  1.0  0.0  0.0  / "<< std::endl;
  it4++;
  
  for ( ; it4 != curr_ssp->end(); it4++) { 
     f_out << it4->first << "  " << it4->second << "  0.0  1.0  0.0  0.0  / "<< std::endl;
  }  

  if (using_ssp_file == true) {
    if ( curr_run > 0 ) {
      randomized_ssp_map.clear();
    }
     
    std::ofstream ssp_out ( ssp_file.c_str() );
    assert ( ssp_out.is_open() );

    ssp_out.precision(WOSS_DECIMAL_PRECISION);

    /*
     * Bellhop does NOT extrapolate SSP
     * Therefore we need to add two additional SSPs
     * - the first one at -box_range * BELLHOP_QUAD_SSP_RANGE_FACTOR
     * - the last one at box_range * BELLHOP_QUAD_SSP_RANGE_FACTOR
     */
    ssp_out << normalized_ssp_map.size() + 2 << std::endl;

    // first box range
    ssp_out << std::setw(30) << (-box_range * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0;

    //write actual ranges
    for (const auto& it : normalized_ssp_map) {
      ssp_out << std::setw(30) << ((double) it.first / 1000.0); // write ranges
       
      if ( curr_run > 0 ) {
        randomized_ssp_map[it.first] = it.second->randomize( 0.0001 );
      }
    }
    
    // last box range
    ssp_out << std::setw(30) << (box_range * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0 << std::endl;

 
    NormSSPMap* write_ssp_map;
    if ( curr_run > 0 ) {
      write_ssp_map = &randomized_ssp_map;
    }
    else {
      write_ssp_map = &normalized_ssp_map;
    }
    auto first_it = write_ssp_map->begin();
    auto last_it = write_ssp_map->rbegin();

    assert (first_it != write_ssp_map->end());
    assert (last_it != write_ssp_map->rend());

    for (int i = 0; i < curr_norm_ssp_depth_steps; i++) {
      // write first SSP at first box range
      auto first_it2 = first_it->second->at(i);
      assert( first_it2 != first_it->second->end() );
      ssp_out << std::setw(30) << first_it2->second;

      // write actual SSPs
      for ( const auto& it : *write_ssp_map ) {
        auto it2 = it.second->at(i);
        assert( it2 != it.second->end() );
        ssp_out << std::setw(30) << it2->second;
      }

      // write last SSP at last box range
      auto last_it2 = last_it->second->at(i);
      assert( last_it2 != last_it->second->end() );
      ssp_out << std::setw(30) << last_it2->second;

      ssp_out << std::endl;
    }

    ssp_out.close();
  }
}


void BellhopWoss::checkBoundaries( double& frequency, double& tx_depth, double& rx_start_depth, double& rx_start_range, double& rx_end_depth, double& rx_end_range ) const {
  if ( frequency <= *(frequencies.begin()) ) 
    frequency = *(frequencies.begin());
  
  if ( frequency >= *(frequencies.rbegin()) ) 
    frequency = *(frequencies.rbegin());

  if (tx_depth <= tx_coordz.getDepth() + tx_min_depth_offset) 
    tx_depth = tx_coordz.getDepth() + tx_min_depth_offset;
  
  if (tx_depth >= tx_coordz.getDepth() + tx_max_depth_offset) 
    tx_depth = tx_coordz.getDepth() + tx_max_depth_offset; 
  
  if (rx_start_depth <= rx_coordz.getDepth() + rx_min_depth_offset) 
    rx_start_depth = rx_coordz.getDepth() + rx_min_depth_offset;
  
  if (rx_start_depth >= rx_coordz.getDepth() + rx_max_depth_offset) 
    rx_start_depth = rx_coordz.getDepth() + rx_max_depth_offset;
  
  if (rx_end_depth <= rx_coordz.getDepth() + rx_min_depth_offset) 
    rx_end_depth = rx_coordz.getDepth() + rx_min_depth_offset; 
 
  if (rx_end_depth >= rx_coordz.getDepth() + rx_max_depth_offset) 
    rx_end_depth = rx_coordz.getDepth() + rx_max_depth_offset;
  
  if (rx_start_range <= total_great_circle_distance + rx_min_range_offset) 
    rx_start_range = total_great_circle_distance + rx_min_range_offset;
  
  if (rx_start_range >= total_great_circle_distance + rx_max_range_offset) 
    rx_start_range = total_great_circle_distance + rx_max_range_offset;
  
  if (rx_end_range <= total_great_circle_distance + rx_min_range_offset) 
    rx_end_range = total_great_circle_distance + rx_min_range_offset;
  
  if (rx_end_range >= total_great_circle_distance + rx_max_range_offset) 
    rx_end_range = total_great_circle_distance + rx_max_range_offset;
}


void BellhopWoss::checkDepthOffsets(const CoordZ& coordinates, double& min_depth_offset, double& max_depth_offset, double min_depth_value, double max_depth_value) {
  double total_depth = max_depth_value - min_depth_value; 
  double total_depth_offset = abs( max_depth_offset - min_depth_offset );

  if ( total_depth_offset >= total_depth ) 
    total_depth_offset = total_depth - total_depth/50.0;
    
  if ( (coordinates.getDepth() + min_depth_offset) <= min_depth_value ) {
    min_depth_offset = min_depth_value + min_depth_value/50.0 - coordinates.getDepth();
  }

  if ( (coordinates.getDepth() + max_depth_offset) <= min_depth_value ) {
    max_depth_offset = (min_depth_value + min_depth_value/50.0 + total_depth_offset) - coordinates.getDepth();
  }

  if ( (coordinates.getDepth() + min_depth_offset) >= max_depth_value ) {
    min_depth_offset = max_depth_value - max_depth_value/50.0 - total_depth_offset - coordinates.getDepth();
  }

  if ( (coordinates.getDepth() + max_depth_offset) >= max_depth_value ) {
    max_depth_offset = max_depth_value - max_depth_value/50.0 - coordinates.getDepth();
  }

  if (debug) 
    std::cout << "BellhopWoss(" << woss_id << ")::checkDepthOffsets() WARNING, latitude = " 
              << coordinates.getLatitude() << "; longitude = " << coordinates.getLongitude() 
              << "; depth = " << (coordinates.getDepth())
              << "; min depth value = " << min_depth_value << "; max depth value = " << max_depth_value 
              << "; total depth offset = " << total_depth_offset << "; total depth = " << total_depth 
              << "; new min depth offset = " << min_depth_offset << "; new max depth offset = " 
              << max_depth_offset << std::endl;
  
}


void BellhopWoss::checkDepthOffsets() {
  double min_depth = min_normalized_ssp_depth;
  if (min_depth <= 0.0) 
    min_depth = 1.0e-1;

  checkDepthOffsets(tx_coordz, tx_min_depth_offset, tx_max_depth_offset, min_depth, tx_bathy_depth );
  checkDepthOffsets(rx_coordz, rx_min_depth_offset, rx_max_depth_offset, min_depth, std::min(max_bathymetry_depth, max_normalized_ssp_depth) );
}


void BellhopWoss::checkRangeOffsets() {
  double total_range_offset = abs( rx_max_range_offset - rx_min_range_offset );

  if ( total_range_offset >= 1.1*total_great_circle_distance ) 
    total_range_offset = 1.1*total_great_circle_distance - total_great_circle_distance/50.0;

  if ( rx_min_range_offset <= -total_great_circle_distance ) {
    double new_value = -total_great_circle_distance;
    rx_min_range_offset = new_value - new_value/1000.0;
  }

  if ( rx_max_range_offset <= -total_great_circle_distance ) {
    double new_value = (-total_great_circle_distance + total_range_offset);
    rx_max_range_offset = new_value - new_value/1000.0;
  }

  if ( rx_min_range_offset >= 0.1*total_great_circle_distance ) {
    double new_value = (1.1*total_great_circle_distance - total_range_offset);
    rx_min_range_offset = new_value - new_value/1000.0;
  }

  if ( rx_max_range_offset >= 0.1*total_great_circle_distance ) {
    double new_value = 0.1*total_great_circle_distance;
    rx_max_range_offset = new_value - new_value/1000.0;
  }

  if (debug) 
    std::cout << "BellhopWoss(" << woss_id << ")::checkRangeOffsets() WARNING, tx latitude = " 
              << tx_coordz.getLatitude() << "; tx longitude = " << tx_coordz.getLongitude() 
              << "; rx latitude = " << rx_coordz.getLatitude() << "; rx longitude = " << rx_coordz.getLongitude() 
              << "; total range offset = " << total_range_offset << "; total great circle distance = " << total_great_circle_distance
              << std::endl << "new min rx range offset = " << rx_min_range_offset << "; new rx max range offset = " 
              << rx_max_range_offset << std::endl;
}


void BellhopWoss::checkXyOffsets() {
  // Only 3D mode has Cartesian source X/Y coordinates; 2D uses range-depth and has no x/y offsets.
  if (is3DMode() != true) {
    return;
  }
  // box_x_3d / box_y_3d are in meters; source X/Y are emitted in km, so the valid offset range
  // (base == 0.0) is [0, box_/1000.0] km.
  const double x_max_km = box_x_3d / 1000.0;
  const double y_max_km = box_y_3d / 1000.0;
  if (tx_min_x_offset < 0.0 || tx_min_x_offset > x_max_km
      || tx_max_x_offset < 0.0 || tx_max_x_offset > x_max_km) {
    std::cerr << "BellhopWoss(" << woss_id << ")::checkXyOffsets() ERROR: tx x offsets ("
              << tx_min_x_offset << ", " << tx_max_x_offset << " km) are outside the 3D box [0, "
              << x_max_km << " km]." << std::endl;
    std::exit(1);
  }
  if (tx_min_y_offset < 0.0 || tx_min_y_offset > y_max_km
      || tx_max_y_offset < 0.0 || tx_max_y_offset > y_max_km) {
    std::cerr << "BellhopWoss(" << woss_id << ")::checkXyOffsets() ERROR: tx y offsets ("
              << tx_min_y_offset << ", " << tx_max_y_offset << " km) are outside the 3D box [0, "
              << y_max_km << " km]." << std::endl;
    std::exit(1);
  }
}


void BellhopWoss::checkAngles() {
  if ( total_great_circle_distance == 0.0 && total_distance != 0.0 ) {
    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::checkAngles() vertical channel: old angles = " << min_angle << "; " << max_angle << std::endl; 
    
    max_angle = std::max( std::abs( min_angle ), std::abs( max_angle ) );
    min_angle = -max_angle; 

    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::checkAngles() vertical channel: new angles = " << min_angle << "; " << max_angle << std::endl; 
  }
}


void BellhopWoss::checkBeamCounts() {
  // BELLHOP_NOT_SET (<= 0) means "automatic": leave it untouched.
  if ( total_rays == 1 ) {
    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::checkBeamCounts() INFO: total_rays = 1 is not usable "
                << "for field calculations (Bellhop requires at least two distinct beam angles); using 2."
                << std::endl;

    total_rays = 2;
  }

  const std::string ray_options = bellhop_op_mode + beam_options;

  if ( ray_options.length() >= 2 && isForbiddenBeamRunType( ray_options[0], ray_options[1] ) ) {
    std::cerr << "BellhopWoss(" << woss_id << ")::checkBeamCounts() ERROR: beam type '" << beam_options
              << "' cannot be used with run mode '" << bellhop_op_mode
              << "': Bellhop requires geometric beams (G, g, or B) for eigenrays or arrivals."
              << std::endl;
    std::exit(1);
  }
}


const Sediment* BellhopWoss::selectSingleTopSediment3D( const SedimentGrid3D& grid ) {
  std::set<std::string> types;
  const Sediment* single = nullptr;

  for ( const auto& row : grid ) {
    for ( const Sediment* cell : row ) {
      if ( cell == nullptr )
        continue;

      if ( types.insert( cell->getType() ).second )
        single = cell;

      if ( types.size() > 1 )
        return nullptr;
    }
  }

  return single;
}


const Sediment* BellhopWoss::selectSingleTopSediment2D( const SedimentGrid& grid ) {
  std::set<std::string> types;
  const Sediment* single = nullptr;

  for ( const Sediment* cell : grid ) {
    if ( cell == nullptr )
      continue;

    if ( types.insert( cell->getType() ).second )
      single = cell;

    if ( types.size() > 1 )
      return nullptr;
  }

  return single;
}


const Sediment* BellhopWoss::singleTopSediment3D() const {
  return selectSingleTopSediment3D( sediment_grid_3d_top );
}


const Sediment* BellhopWoss::singleTopSediment2D() const {
  return selectSingleTopSediment2D( sediment_grid_top );
}


void BellhopWoss::writeTopHalfspaceRecord() {
  // Bellhop's air convention is woss::SedimentAir — the single source of truth for those values.
  // Air is used whenever the top grid does not hold exactly one distinct sediment type (2D or 3D):
  // mixed provinces cannot be represented by the single global record, and air behaves as vacuum
  // (|R| ~ 0.9995, phase inversion). A uniform top sediment is written instead.
  const SedimentAir air;
  const Sediment* sedim = ( is3DMode() == true ) ? singleTopSediment3D() : singleTopSediment2D();
  const Sediment& halfspace = ( sedim != nullptr ) ? *sedim : air;

  // Token order must match Bellhop TopBot: READ zTemp, alphaR, betaR, rhoR, alphaI, betaI.
  f_out << "0.0 " << halfspace.getStringValues() << "  /"
        << std::setw(30) << "! TOP HALFSPACE " << halfspace.getType() << std::endl;
}


void BellhopWoss::computeReducedBathyGrid3D() {
  if (coordz_grid_3d.empty())
    return;

  const int nx = static_cast<int>(x_vec_3d.size());
  const int ny = static_cast<int>(y_vec_3d.size());

  // Resolve a grid position (y_index, range_index) to its CoordZ, or nullptr when the position is
  // invalid/missing (never populated in the grid). getDepth() returns by value, so we return a
  // pointer into the grid rather than the address of a temporary.
  auto get_coordz = [&]( int iy, int ir ) -> const CoordZ* {
    if ( iy < 0 || iy >= ny || ir < 0 || ir >= nx )
      return nullptr;
    if ( coordz_grid_3d[iy].size() <= static_cast<size_t>(ir) )
      return nullptr;
    return &coordz_grid_3d[iy][ir];
  };

  // Resolve a grid position to its sediment province pointer, or nullptr when invalid/missing.
  auto get_sediment = [&]( int iy, int ir ) -> const Sediment* {
    if ( iy < 0 || iy >= ny || ir < 0 || ir >= nx )
      return nullptr;
    if ( sediment_grid_3d_bottom[iy].size() <= static_cast<size_t>(ir) )
      return nullptr;
    return sediment_grid_3d_bottom[iy][ir];
  };

  // Long format ('L') compares depth AND sediment province; short format ('S') compares depth only.
  bool long_format = ( bathymetry_type.length() > 1
                       && bathymetry_type.at(1) == WOSS_BATHYMETRY_TYPE_LONG_SYNTAX );

  // Reduced x index set: the two grid endpoints (0 and nx-1) are always kept, plus every interior
  // index ir that is a change-point. For the short format ('S') a change-point is where depth differs
  // from an x neighbour for any y-row; for the long format ('L') it also includes where the sediment
  // province differs. A missing neighbour is treated as "different" so a possibly-varying point is
  // never dropped.
  bathy_x_reduced_indices_3d.clear();
  if ( nx > 0 ) {
    bathy_x_reduced_indices_3d.push_back( 0 );
    for ( int ir = 1; ir < nx - 1; ++ir ) {
      bool is_change_point = false;
      for ( int iy = 0; iy < ny && !is_change_point; ++iy ) {
        const CoordZ* c_curr = get_coordz( iy, ir );
        const CoordZ* c_left = get_coordz( iy, ir - 1 );
        const CoordZ* c_right = get_coordz( iy, ir + 1 );
        const Sediment* s_curr = get_sediment( iy, ir );
        const Sediment* s_left = get_sediment( iy, ir - 1 );
        const Sediment* s_right = get_sediment( iy, ir + 1 );
        if ( long_format ) {
          // A missing neighbour (depth or sediment) is a change-point; otherwise a change-point is
          // where depth OR sediment province differs from either x neighbour.
          if ( !c_curr || !c_left || !c_right || !s_curr || !s_left || !s_right )
            is_change_point = true;
          else if ( ( c_curr->getDepth() != c_left->getDepth() )
                 || ( c_curr->getDepth() != c_right->getDepth() )
                 || ( s_curr != s_left )
                 || ( s_curr != s_right ) )
            is_change_point = true;
        }
        else {
          if ( !c_curr || !c_left || !c_right )
            is_change_point = true;
          else if ( ( c_curr->getDepth() != c_left->getDepth() )
                 || ( c_curr->getDepth() != c_right->getDepth() ) )
            is_change_point = true;
        }
      }
      if ( is_change_point )
        bathy_x_reduced_indices_3d.push_back( ir );
    }
    if ( nx - 1 != 0 )
      bathy_x_reduced_indices_3d.push_back( nx - 1 );
  }

  // Reduced y index set: symmetric reduction along y.
  bathy_y_reduced_indices_3d.clear();
  if ( ny > 0 ) {
    bathy_y_reduced_indices_3d.push_back( 0 );
    for ( int jy = 1; jy < ny - 1; ++jy ) {
      bool is_change_point = false;
      for ( int ix = 0; ix < nx && !is_change_point; ++ix ) {
        const CoordZ* c_curr = get_coordz( jy, ix );
        const CoordZ* c_up = get_coordz( jy - 1, ix );
        const CoordZ* c_down = get_coordz( jy + 1, ix );
        const Sediment* s_curr = get_sediment( jy, ix );
        const Sediment* s_up = get_sediment( jy - 1, ix );
        const Sediment* s_down = get_sediment( jy + 1, ix );
        if ( long_format ) {
          if ( !c_curr || !c_up || !c_down || !s_curr || !s_up || !s_down )
            is_change_point = true;
          else if ( ( c_curr->getDepth() != c_up->getDepth() )
                 || ( c_curr->getDepth() != c_down->getDepth() )
                 || ( s_curr != s_up )
                 || ( s_curr != s_down ) )
            is_change_point = true;
        }
        else {
          if ( !c_curr || !c_up || !c_down )
            is_change_point = true;
          else if ( ( c_curr->getDepth() != c_up->getDepth() )
                 || ( c_curr->getDepth() != c_down->getDepth() ) )
            is_change_point = true;
        }
      }
      if ( is_change_point )
        bathy_y_reduced_indices_3d.push_back( jy );
    }
    if ( ny - 1 != 0 )
      bathy_y_reduced_indices_3d.push_back( ny - 1 );
  }

  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::computeReducedBathyGrid3D() nx_red = "
              << bathy_x_reduced_indices_3d.size() << "; ny_red = "
              << bathy_y_reduced_indices_3d.size() << std::endl;
}


void BellhopWoss::writeBathymetryFile3D()  {
  std::ofstream baty_out (bathymetry_file.c_str());
  assert ( baty_out.is_open() );

  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile3D() bathymetry_type = " 
              << bathymetry_type << "; bathymetry_method = " << bathymetry_method 
              << "; sediment_map_3d_bottom size " << sediment_map_3d_bottom.size()
              << "; sediment_grid_3d_bottom size = " << sediment_grid_3d_bottom.size() << std::endl;

  baty_out.precision(WOSS_DECIMAL_PRECISION);

  // Determine geoacoustic syntax
  bool use_geoacustic_syntax = false;

  // if bathymetry_type is configured with 'xL' and we have more than 1 sediment
  if (bathymetry_type.length() > 1) {
    if (bathymetry_type.at(1) == WOSS_BATHYMETRY_TYPE_LONG_SYNTAX) {
      use_geoacustic_syntax = true;

      if (debug) 
        std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile3D(): use_geoacustic_syntax" << std::endl;
    }
    else {
        std::cerr << "BellhopWoss(" << woss_id << ")::writeBathymetryFile3D(): syntax error in bathymetry_type = " << bathymetry_type << std::endl;
        exit(1);
    }
  }

  // bathymetry_method supplies the type-code first char in 3D: 'R' (regular)
  // or 'C' (curvilinear);
  if (bathymetry_method != WOSS_BATHYMETRY_TYPE_REGULAR && bathymetry_method != WOSS_BATHYMETRY_TYPE_CURVILINEAR) {
    std::cerr << "BellhopWoss(" << woss_id << ")::writeBathymetryFile3D(): invalid bathymetry_method = "
              << bathymetry_method << " in 3D mode (valid values: 'R' regular, 'C' curvilinear)" << std::endl;
    exit(1);
  }

  // 3D bathymetry grid (Cartesian x/y).
  // second char 'S' = short (bathymetry only), 'L' = long (bathymetry + geoacoustic)
  baty_out << bathymetry_method << (use_geoacustic_syntax ? "L" : "S") << std::endl;

  // Reduced (non-lossy) grid dimensions: boundaries (+2) + kept interior/endpoints.
  // bathy_x_reduced_indices_3d / bathy_y_reduced_indices_3d were computed in
  // computeReducedBathyGrid3D() and always contain the two grid endpoints, so nx_ext >= 4 and
  // ny_ext >= 4 (ReadBTY3D needs Nx,Ny >= 2).
  int nx_red = static_cast<int>(bathy_x_reduced_indices_3d.size());
  int ny_red = static_cast<int>(bathy_y_reduced_indices_3d.size());
  int nx_ext = nx_red + 2;
  int ny_ext = ny_red + 2;

  // x coordinates (km): count, then extra-first / actual / extra-last array
  baty_out << nx_ext << std::endl;
  baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (-box_x_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0;
  for (int p = 0; p < nx_red; ++p)
    baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << x_vec_3d[bathy_x_reduced_indices_3d[p]] / 1000.0;
  baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (box_x_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0 << std::endl;

  // y coordinates (km): count, then extra-first / actual / extra-last array (Cartesian)
  baty_out << ny_ext << std::endl;
  baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (-box_y_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0;
  for (int p = 0; p < ny_red; ++p)
    baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << y_vec_3d[bathy_y_reduced_indices_3d[p]] / 1000.0;

  baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (box_y_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0 << std::endl;

  // rx_actual / ry_actual map each reduced position (including the two extrapolated boundaries per
  // axis) back to its actual grid index; each cell value is the nearest real depth (boundary rows/cols
  // duplicate the nearest kept real point's depth).
  std::vector<int> rx_actual( nx_ext );
  std::vector<int> ry_actual( ny_ext );
  for (int i = 0; i < nx_ext; ++i)
    rx_actual[i] = bathy_x_reduced_indices_3d[ (i == 0) ? 0 : (i < nx_ext - 1 ? i - 1 : nx_red - 1) ];
  for (int j = 0; j < ny_ext; ++j)
    ry_actual[j] = bathy_y_reduced_indices_3d[ (j == 0) ? 0 : (j < ny_ext - 1 ? j - 1 : ny_red - 1) ];

  // Depth matrix: ny_ext rows x nx_ext cols, row-major [y][x] (x varies fastest), one row per
  // y-line (matches the list-directed READ in ReadBTY3D).
  for (int j = 0; j < ny_ext; j++) {
    for (int i = 0; i < nx_ext; i++)
      baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << coordz_grid_3d[ry_actual[j]][rx_actual[i]].getDepth();
    baty_out << std::endl;
  }

  // Long format ('RL'): the 3D reader (ReadBTY3D, bdry3DMod.f90) does NOT read per-point
  // geoacoustic values. It reads a province index per grid point, then the number of provinces,
  // then one set of geoacoustic properties per province. The .env bottom type is 'A' (acoustic),
  // so each province carries alphaR betaR rho alphaI betaI (Sediment::getStringValues()). The
  // province-index grid is reduced in lockstep with the depth grid (same rx_actual/ry_actual
  // mapping), then the province count and per-province geoacoustics are written.
  if (use_geoacustic_syntax) {
    // Map each kept/boundary grid point to a 1-based province number. sediment_map_3d_bottom holds the
    // unique sediments (one province each); sediment_grid_3d_bottom[ry][rx] points to one of them.
    // Province indices must be in [1, NProvinces] or the reader ERROUTs.
    // Null pre-pass: guarantee every extended-grid point resolves to a real bottom sediment before
    // building the province grid. A nullptr here cannot map to a province and would ERROUT the reader.
    for (int j = 0; j < ny_ext; j++) {
      for (int i = 0; i < nx_ext; i++) {
        if (sediment_grid_3d_bottom[ry_actual[j]][rx_actual[i]] == nullptr) {
          std::cerr << "BellhopWoss(" << woss_id << ")::writeBathymetryFile3D(): no bottom sediment at grid ("
                    << i << "," << j << ") in long 3D mode" << std::endl;
          exit( 1 );
        }
      }
    }

    std::vector<std::vector<int>> province_grid(ny_ext, std::vector<int>(nx_ext, 0));
    for (int j = 0; j < ny_ext; j++) {
      for (int i = 0; i < nx_ext; i++) {
        const Sediment* sed = sediment_grid_3d_bottom[ry_actual[j]][rx_actual[i]];
        int prov = 0;
        int idx = 0;
        for (const auto& it : sediment_map_3d_bottom) {
          ++idx;
          if (it.second.get() == sed) {
            prov = idx;
            break;
          }
        }
        province_grid[j][i] = prov;
      }
    }

    int num_provinces = static_cast<int>(sediment_map_3d_bottom.size());

    // Province indices grid: one row per y-line, nx_ext indices per row (x varies fastest),
    // matching the list-directed READ( BTYFile, * ) Bot( :, iy )%Province.
    for (int j = 0; j < ny_ext; j++) {
      for (int i = 0; i < nx_ext; i++)
        baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << province_grid[j][i];
      baty_out << std::endl;
    }

    // Number of provinces.
    baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << num_provinces << std::endl;

    // Per-province geoacoustic properties (alphaR betaR rho alphaI betaI).
    for (const auto& it : sediment_map_3d_bottom)
      baty_out << std::setw(WOSS_STREAM_TAB_SPACE) << it.second->getStringValues() << std::endl;
  }

  baty_out.close();
}

void BellhopWoss::writeBathymetryFile() {
  std::ofstream baty_out (bathymetry_file.c_str());
  assert ( baty_out.is_open() );

  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile() bathymetry_type = " 
              << bathymetry_type << "; bathymetry_method = " << bathymetry_method 
              << "; sediment_map_bottom size = " << sediment_map_bottom.size() << std::endl;

  baty_out.precision(WOSS_DECIMAL_PRECISION);

  // Determine geoacoustic syntax (shared by 2D and 3D branches)
  bool use_geoacustic_syntax = false;

  // if bathymetry_type is configured with 'xL' and we have more than 1 sediment
  if (bathymetry_type.length() > 1) {
    if (bathymetry_type.at(1) == WOSS_BATHYMETRY_TYPE_LONG_SYNTAX) {
      use_geoacustic_syntax = true;

      if (debug) 
        std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile(): use_geoacustic_syntax" << std::endl;
    }
    else {
        std::cerr << "BellhopWoss(" << woss_id << ")::writeBathymetryFile(): syntax error in bathymetry_type = " << bathymetry_type << std::endl;

        exit(1);
    }
  }

  std::stringstream temp_buffer;
  temp_buffer.precision(WOSS_DECIMAL_PRECISION);

  double prev_depth = BELLHOP_NOT_SET;

  // Bathymetry write method must be 'S' (Slope) or 'D' (Discrete) in 2D.
  if (bathymetry_method != WOSS_BATHYMETRY_MODE_SLOPE
       && bathymetry_method != WOSS_BATHYMETRY_MODE_DISCRETE) {
    std::cerr << "BellhopWoss(" << woss_id << ")::writeBathymetryFile(): invalid bathymetry_method = "
              << bathymetry_method << " in 2D mode (valid values: 'S' Slope, 'D' Discrete)" << std::endl;
    exit(1);
  }

  // if Bathymetry write method D - discrete jumps
  if (bathymetry_method.compare(WOSS_BATHYMETRY_MODE_DISCRETE) == 0) {
    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile(): bathymetry_method = DISCRETE" << std::endl;

    int written_values = 0;
    bool has_last_to_write = false;
    const Sediment* prev_sed = nullptr;

    for (int i = 0; i < static_cast<int>(coordz_vector.size()); i++) {
      double curr_depth = coordz_vector[i].getDepth();
      const Sediment* curr_sed = sediment_grid_bottom[i];

      if (i > 0 && curr_depth == prev_depth && curr_sed == prev_sed) {
        // run unchanged in both depth and sediment: defer the write to the transition point
        has_last_to_write = true;
        continue;
      }

      if (has_last_to_write) {
        // close the preceding constant segment at index i-1
        temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << (range_vector[i-1]/1000.0)
                    << std::setw(WOSS_STREAM_TAB_SPACE)
                    << std::min( prev_depth, max_normalized_ssp_depth );
        if ( use_geoacustic_syntax == true ) {
          const Sediment* fallback = sediment_map_bottom.begin()->second.get();
          temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE * 2)
                     << ( prev_sed != nullptr ? prev_sed : fallback )->getStringValues();
        }
        temp_buffer << std::endl;
        written_values++;
        has_last_to_write = false;
      }

      // open a new segment at index i
      temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << (range_vector[i]/1000.0)
                  << std::setw(WOSS_STREAM_TAB_SPACE)
                  << std::min( curr_depth, max_normalized_ssp_depth );
      if ( use_geoacustic_syntax == true ) {
        const Sediment* fallback = sediment_map_bottom.begin()->second.get();
        temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE * 2)
                   << ( curr_sed != nullptr ? curr_sed : fallback )->getStringValues();
      }
      temp_buffer << std::endl;
      written_values++;

      prev_depth = curr_depth;
      prev_sed = curr_sed;
    }

    baty_out << "\'"<< bathymetry_type << "\'" << std::endl;
    baty_out << written_values << std::endl;
  }
  else { // Bathymetry write method S - Slope
    if (debug) 
      std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile(): bathymetry_method = SLOPE" << std::endl;

    int written_values = 0;
    const Sediment* prev_sed = nullptr;

    for (int i = 0; i < (int) coordz_vector.size(); i++) {
      double curr_depth = coordz_vector[i].getDepth();
      const Sediment* curr_sed = sediment_grid_bottom[i];

      bool depth_changed = (curr_depth != prev_depth);
      bool sed_changed = (i > 0 && curr_sed != prev_sed);

      if (i > 0 && (depth_changed || sed_changed)) {
        double out_depth = depth_changed ? (prev_depth + curr_depth) / 2.0 : curr_depth;
        temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << (range_vector[i]/1000.0)
                    << std::setw(WOSS_STREAM_TAB_SPACE)
                    << std::min( out_depth, max_normalized_ssp_depth );
        if ( use_geoacustic_syntax == true ) {
          const Sediment* fallback = sediment_map_bottom.begin()->second.get();
          temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE * 2)
                     << ( curr_sed != nullptr ? curr_sed : fallback )->getStringValues();
        }
        temp_buffer << std::endl;
        written_values++;

        if (debug)
          std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile() slope; i = "
                    << i << "; range = " << range_vector[i] << "; depth = "
                    << std::min( out_depth, max_normalized_ssp_depth )
                    << "; vals = " << written_values << std::endl;
      }
      else if (i == 0 || i == ((int) coordz_vector.size())-1) {
        temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << (range_vector[i]/1000.0)
                    << std::setw(WOSS_STREAM_TAB_SPACE)
                    << std::min( curr_depth, max_normalized_ssp_depth );

        if ( use_geoacustic_syntax == true ) {
          const Sediment* fallback = sediment_map_bottom.begin()->second.get();
          temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE * 2)
                     << ( curr_sed != nullptr ? curr_sed : fallback )->getStringValues();
        }

        temp_buffer << std::endl;

        written_values++;

        if (debug)
          std::cout << "BellhopWoss(" << woss_id << ")::writeBathymetryFile() slope; i = "
                    << i << "; range = " << range_vector[i] << "; depth = "
                    << std::min( curr_depth, max_normalized_ssp_depth )
                    << "; vals = " << written_values << std::endl;
      }

      prev_depth = curr_depth;
      prev_sed = curr_sed;
    }

    baty_out << "\'"<< bathymetry_type << "\'" << std::endl; 
    baty_out << written_values << std::endl;
  }

  baty_out << temp_buffer.str();
  baty_out.close();
}


void BellhopWoss::writeBeamPatternFile() {
  std::ofstream beam_out ( beam_pattern_file.c_str() );
  assert ( beam_out.is_open() );
  beam_out.precision(WOSS_DECIMAL_PRECISION);
  bool beam_pattern_ok = transducer->writeVertBeamPattern( beam_out, tx_coordz, rx_coordz, bp_initial_bearing, bp_vertical_rotation, bp_horizontal_rotation, bp_mult_costant, bp_add_costant );
  if ( !beam_pattern_ok ) {
    // rx along tx boresight: the vertical beam pattern is undefined (empty ring);
    // write Bellhop's built-in no-pattern default (misc/beampattern.f90:49-53) so
    // ReadPat never reads an empty file.
    std::streamsize old_prec = beam_out.precision( TRANSDUCER_WRITE_PRECISION );
    beam_out << std::setw( TRANSDUCER_WRITE_MARGIN ) << 2 << std::endl;
    beam_out << std::setw( TRANSDUCER_WRITE_MARGIN ) << -180 << std::setw( TRANSDUCER_WRITE_MARGIN ) << 0 << std::endl;
    beam_out << std::setw( TRANSDUCER_WRITE_MARGIN ) << 180 << std::setw( TRANSDUCER_WRITE_MARGIN ) << 0 << std::endl;
    beam_out.precision( old_prec );

    if (debug)
      std::cout << "BellhopWoss::writeBeamPatternFile() degenerate beam-pattern geometry; writing neutral source beam pattern" << std::endl;
  }
  beam_out.close();
}


void BellhopWoss::writeAltimetryFile3D( int curr_run ) { 

  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::writeAltimetryFile3D() 3D = " << is3DMode()
              << "; curr_run = " << curr_run << std::endl;

  // 3D altimetry grid (Cartesian)
  if (isAltimetryValid() == false)
    return;

  // Validate the altimetry_type code before writing anything.
  if ( altimetry_type.length() < 1 ) {
    std::cerr << "BellhopWoss(" << woss_id << ")::writeAltimetryFile3D(): empty altimetry_type" << std::endl;
    exit( 1 );
  }
  const char first_char = altimetry_type.at( 0 );
  const char second_char = altimetry_type.length() > 1 ? altimetry_type.at( 1 ) : 'S';
  if ( first_char != 'R' && first_char != 'C' ) {
    std::cerr << "BellhopWoss(" << woss_id << ")::writeAltimetryFile3D(): invalid 3D altimetry first char '"
              << first_char << "' (valid: 'R' regular, 'C' curvilinear)" << std::endl;
    exit( 1 );
  }
  const bool use_geoacustic_syntax = ( second_char == 'L' );

  // Active set of Altimetry profiles for this run. For curr_run > 0 we build randomized clones
  // (mirror the 2D branch: randomize(0.0001)); the clones preserve the original y-ordering (index j)
  // and, because randomize() keeps the map keys, the original x-ordering. active_alt_3d[j] points
  // into altimetry_3d[j] (curr_run == 0) or into alt_uniq_3d[j] (curr_run > 0). isAltimetryValid()
  // guarantees every altimetry_3d[j] is non-null and valid, so randomize() always yields a valid clone.
  std::vector<std::unique_ptr<Altimetry>> alt_uniq_3d;
  std::vector<const Altimetry*> active_alt_3d( static_cast<size_t>( total_y_steps_3d ) );
  if ( curr_run > 0 ) {
    alt_uniq_3d.reserve( static_cast<size_t>( total_y_steps_3d ) );
    // Recompute the surface extremes from the randomized profiles, exactly as the 2D branch does.
    double rnd_min_alt = HUGE_VAL;
    double rnd_max_alt = -HUGE_VAL;
    for ( int j = 0; j < total_y_steps_3d; ++j ) {
      std::unique_ptr<Altimetry> rnd_alt = altimetry_3d[ static_cast<size_t>( j ) ]->randomize( 0.0001 );
      const double c_min = rnd_alt->getMinAltimetryValue();
      const double c_max = rnd_alt->getMaxAltimetryValue();
      if ( c_min < rnd_min_alt )
        rnd_min_alt = c_min;
      if ( c_max > rnd_max_alt )
        rnd_max_alt = c_max;
      alt_uniq_3d.push_back( std::move( rnd_alt ) );
      active_alt_3d[ static_cast<size_t>( j ) ] = alt_uniq_3d.back().get();
    }
    min_altimetry_depth = rnd_min_alt;
    max_altimetry_depth = rnd_max_alt;
  }
  else {
    for ( int j = 0; j < total_y_steps_3d; ++j )
      active_alt_3d[ static_cast<size_t>( j ) ] = altimetry_3d[ static_cast<size_t>( j ) ].get();
  }

  std::ofstream aty_out (altimetry_file.c_str());
  assert ( aty_out.is_open() );
  aty_out.precision(WOSS_DECIMAL_PRECISION);

  const int nx = static_cast<int>(x_vec_3d.size());
  const int ny = static_cast<int>(y_vec_3d.size());

  // Reduced (non-lossy) y indices kept for the altimetry matrix. The two external grid endpoints
  // (0 and ny-1) are always kept, plus every interior jy whose ACTIVE Altimetry differs, per
  // Altimetry::operator==, from at least one y-neighbour; a row is dropped only when it is identical
  // to BOTH neighbours, so a removed row lies on the interpolation segment and the reduction is
  // non-lossy for Bellhop's piecewise-linear surface readback. Mirrors computeReducedSSPGrid3D() /
  // computeReducedBathyGrid3D(). Computed per write (not precomputed in initialize()) because the
  // active set changes with curr_run (randomized clones for curr_run > 0). The x-axis is shared by
  // every row (x_vec_3d) and is therefore never reduced.
  std::vector<int> altimetry_y_reduced_indices_3d;
  altimetry_y_reduced_indices_3d.reserve( static_cast<size_t>( ny ) );
  if ( ny > 0 ) {
    altimetry_y_reduced_indices_3d.push_back( 0 );
    for ( int jy = 1; jy < ny - 1; ++jy ) {
      bool is_change_point = false;
      if ( !( *active_alt_3d[ static_cast<size_t>( jy ) ] == *active_alt_3d[ static_cast<size_t>( jy - 1 ) ] )
            || !( *active_alt_3d[ static_cast<size_t>( jy ) ] == *active_alt_3d[ static_cast<size_t>( jy + 1 ) ] ) )
        is_change_point = true;
      // Top-sediment change across the shared range axis (rework decision E): keep the row if the top
      // sediment differs from either y-neighbour at any ix, so the resolution-locked province table also
      // captures sediment-only changes. Mirrors computeReducedBathyGrid3D() long_format (L883-890). A
      // nullptr top sediment is treated as a change-point (an uncertain point that must never be dropped).
      if ( !is_change_point ) {
        for ( int ix = 0; ix < nx && !is_change_point; ++ix ) {
          const Sediment* s_curr = sediment_grid_3d_top[ static_cast<size_t>( jy ) ][ static_cast<size_t>( ix ) ];
          const Sediment* s_up = sediment_grid_3d_top[ static_cast<size_t>( jy - 1 ) ][ static_cast<size_t>( ix ) ];
          const Sediment* s_down = sediment_grid_3d_top[ static_cast<size_t>( jy + 1 ) ][ static_cast<size_t>( ix ) ];
          if ( s_curr == nullptr || s_up == nullptr || s_down == nullptr
                || s_curr != s_up || s_curr != s_down )
            is_change_point = true;
        }
      }
      if ( is_change_point )
        altimetry_y_reduced_indices_3d.push_back( jy );
    }
    if ( ny - 1 != 0 )
      altimetry_y_reduced_indices_3d.push_back( ny - 1 );
  }

  const int ny_red = static_cast<int>( altimetry_y_reduced_indices_3d.size() );

  // Extend the reduced grid by one node on each side (±box_*_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) so the ray
  // starting at range 0.0 is strictly interior to the altimetry grid. This mirrors writeBathymetryFile()
  // and removes Bellhop's GetTopSeg3D ERROUT ("Altimetry undefined above the ray"). nx_ext is nx + 2
  // because the x-axis is not reduced; ny_ext is ny_red + 2 over the reduced y set.
  const int nx_ext = nx + 2;
  const int ny_ext = ny_red + 2;

  // Type code: R regular grid; second char L (long/geoacoustic) or S (short/altimetry only).
  aty_out << first_char << ( use_geoacustic_syntax ? 'L' : 'S' ) << std::endl;

  // x coordinates (km): count, then extra-first / actual / extra-last array (unchanged)
  aty_out << nx_ext << std::endl;
  aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (-box_x_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0;
  for (int i = 0; i < nx; i++)
    aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << x_vec_3d[i] / 1000.0;
  aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (box_x_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0 << std::endl;

  // y coordinates (km): count, then extra-first / reduced / extra-last array
  aty_out << ny_ext << std::endl;
  aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (-box_y_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0;
  for ( int p = 0; p < ny_red; ++p )
    aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << y_vec_3d[ altimetry_y_reduced_indices_3d[ p ] ] / 1000.0;

  aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << (box_y_3d * BELLHOP_QUAD_SSP_RANGE_FACTOR) / 1000.0 << std::endl;

  // rx_actual / ry_actual map each extended position back to its actual grid index; the two extra
  // boundary nodes on each axis duplicate the nearest kept real point (mirrors writeBathymetryFile).
  // ry_actual now indexes the reduced y set: each extended position maps to the actual y-row kept in
  // altimetry_y_reduced_indices_3d.
  std::vector<int> rx_actual( nx_ext );
  std::vector<int> ry_actual( ny_ext );
  for (int i = 0; i < nx_ext; i++)
    rx_actual[i] = ( i == 0 ) ? 0 : ( i < nx_ext - 1 ? i - 1 : nx - 1 );
  for (int j = 0; j < ny_ext; j++)
    ry_actual[j] = altimetry_y_reduced_indices_3d[ ( j == 0 ) ? 0 : ( j < ny_ext - 1 ? j - 1 : ny_red - 1 ) ];

  // Grid data: ny_ext rows x nx_ext cols, row-major [y][x] (x varies fastest), matching the
  // list-directed READ in ReadEnvironmentBell. Each y-row profile (active_alt_3d) is keyed by
  // the along-row grid coordinate x_vec_3d and its values were resolved per cell at the TRUE
  // generator distance (initAltimetry3D -> getAltimetryValue), so the cell is sampled at its
  // own along-row coordinate x_vec_3d[rx_actual[i]] — an exact profile key. NOTE: sampling at
  // the x-coordinate is CORRECT here (the profiles are x-keyed with generator-resolved values);
  // it is NOT the corridor defect, which sampled radius-keyed strips at x. ry_actual[j] already
  // holds the actual y-row index, so active_alt_3d[ry_actual[j]] is the profile to sample.
  for (int j = 0; j < ny_ext; j++) {
    for (int i = 0; i < nx_ext; i++) {
      double alt_val = 0.0;
      const int curr_j = ry_actual[j];
      if ( curr_j < total_y_steps_3d && active_alt_3d[ static_cast<size_t>( curr_j ) ] != nullptr ) {
        alt_val = active_alt_3d[ static_cast<size_t>( curr_j ) ]->findNearestValue( x_vec_3d[ static_cast<size_t>( rx_actual[i] ) ] );
      }
      aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << alt_val;
    }
    aty_out << std::endl;
  }

  if (use_geoacustic_syntax) {
    // Null pre-pass: guarantee every extended-grid point resolves to a real top sediment before
    // building the province grid. A nullptr here cannot map to a province and would ERROUT the reader.
    for (int j = 0; j < ny_ext; j++) {
      for (int i = 0; i < nx_ext; i++) {
        if (sediment_grid_3d_top[ry_actual[j]][rx_actual[i]] == nullptr) {
          std::cerr << "BellhopWoss(" << woss_id << ")::writeAltimetryFile(): no top sediment at grid ("
                    << i << "," << j << ") in long 3D mode" << std::endl;
          exit( 1 );
        }
      }
    }

    // Map each kept/boundary grid point to a 1-based province number. sediment_map_3d_top holds the
    // unique sediments (one province each); sediment_grid_3d_top[ry][rx] points to one of them.
    // Province indices must be in [1, NProvinces] or the reader ERROUTs.
    std::vector<std::vector<int>> province_grid(ny_ext, std::vector<int>(nx_ext, 0));
    for (int j = 0; j < ny_ext; j++) {
      for (int i = 0; i < nx_ext; i++) {
        const Sediment* sed = sediment_grid_3d_top[ry_actual[j]][rx_actual[i]];
        int prov = 0;
        int idx = 0;
        for (const auto& it : sediment_map_3d_top) {
          ++idx;
          if (it.second.get() == sed) {
            prov = idx;
            break;
          }
        }
        province_grid[j][i] = prov;
      }
    }

    const int num_provinces = static_cast<int>(sediment_map_3d_top.size());

    // Province indices grid: one row per y-line, nx_ext indices per row (x varies fastest),
    // matching the list-directed READ( ATIFile, * ) Alt( :, iy )%Province.
    for (int j = 0; j < ny_ext; j++) {
      for (int i = 0; i < nx_ext; i++)
        aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << province_grid[j][i];
      aty_out << std::endl;
    }

    // Number of provinces.
    aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << num_provinces << std::endl;

    // Per-province geoacoustic properties (alphaR betaR rho alphaI betaI).
    for (const auto& it : sediment_map_3d_top)
      aty_out << std::setw(WOSS_STREAM_TAB_SPACE) << it.second->getStringValues() << std::endl;
  }

  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::writeAltimetryFile() 3D altimetry grid: nx = "
              << nx << "; ny = " << ny << "; ny_red = " << ny_red << "; use_geoacustic_syntax = " << use_geoacustic_syntax << std::endl;

  aty_out.close();
}

void BellhopWoss::writeAltimetryFile( int curr_run ) { 
  if (debug)
    std::cout << "BellhopWoss(" << woss_id << ")::writeAltimetryFile() 3D = " << is3DMode()
              << "; curr_run = " << curr_run << std::endl;

  // 2D altimetry profile
  if (isAltimetryValid() == false)
    return;

  std::ofstream aty_out (altimetry_file.c_str());
  assert ( aty_out.is_open() );
  aty_out.precision(WOSS_DECIMAL_PRECISION);

  if ( altimetry_type.length() < 1 ) {
    std::cerr << "BellhopWoss(" << woss_id << ")::writeAltimetryFile(): empty altimetry_type" << std::endl;
    exit( 1 );
  }
  const char first_char = altimetry_type.at( 0 );
  if ( first_char != 'L' && first_char != 'C' ) {
    std::cerr << "BellhopWoss(" << woss_id << ")::writeAltimetryFile(): invalid 2D altimetry first char '"
              << first_char << "' (valid: 'L' linear, 'C' curvilinear)" << std::endl;
    exit( 1 );
  }
  bool use_geoacustic_syntax = false;
  if ( altimetry_type.length() > 1 ) {
    const char second_char = altimetry_type.at( 1 );
    if ( second_char == 'L' )
      use_geoacustic_syntax = true;
    else if ( second_char != 'S' ) {
      std::cerr << "BellhopWoss(" << woss_id << ")::writeAltimetryFile(): invalid 2D altimetry second char '"
                << second_char << "' (valid: 'S' short, 'L' long)" << std::endl;
      exit( 1 );
    }
  }

  std::stringstream temp_buffer;
  temp_buffer.precision(WOSS_DECIMAL_PRECISION);
  
  double prev_depth = BELLHOP_NOT_SET;
  int total_same_values = 0;
  bool has_last_depth_to_write = false;
  
  int range_counter = 0;
  Altimetry* curr_alt = nullptr;
  std::unique_ptr<Altimetry> alt_uniq = nullptr;
  
  if ( curr_run > 0 ) {
    alt_uniq = altimetry_value->randomize( 0.0001 );
    curr_alt = alt_uniq.get();
    min_altimetry_depth = curr_alt->getMinAltimetryValue();
    max_altimetry_depth = curr_alt->getMaxAltimetryValue();
  }
  else curr_alt = altimetry_value.get();

  if (use_geoacustic_syntax) {
    // LONG ('L'): emit per-range depth plus the top-sediment geoacoustic suffix. curr_alt is the active
    // altimetry (already randomized for curr_run > 0); the top sediments in sediment_map_top are fixed.
    if (sediment_map_top.empty()) {
      std::cerr << "BellhopWoss(" << woss_id << ")::writeAltimetryFile(): long 2D altimetry requires top sediment but the top sediment map is empty" << std::endl;
      exit( 1 );
    }

    // Sorted, deduplicated union of altimetry range keys and sediment range_vector keys. Both *curr_alt
    // (AltimetryMap) and sediment_map_top (SedimentMap) are std::map, hence sorted by key, and range_vector
    // is increasing in its index, so the sediment ranges are sorted too. std::sort + event_ranges.unique()
    // then yield a single increasing event list over the shared range axis.
    std::vector<double> event_ranges;
    event_ranges.reserve( curr_alt->size() + range_vector.size() );
    for ( const auto& it : *curr_alt )
      event_ranges.push_back( static_cast<double>( it.first ) );
    for ( double r : range_vector )
      event_ranges.push_back( r );
    std::sort( event_ranges.begin(), event_ranges.end() );
    event_ranges.erase( std::unique( event_ranges.begin(), event_ranges.end() ), event_ranges.end() );

    double prev_alt_val = BELLHOP_NOT_SET;
    const Sediment* prev_sed = nullptr;
    double prev_r = 0.0;
    bool has_last_to_write = false;
    int written_values = 0;
    const Sediment* fallback_top = sediment_map_top.begin()->second.get();
    size_t gidx = 0;
    for ( double r : event_ranges ) {
      double curr_alt_val = curr_alt->findNearestValue( r );

      // Advance the per-index grid pointer to the largest range_vector index whose range is <= r
      // (monotonic over the sorted event list, O(N) overall).
      while ( gidx + 1 < range_vector.size() && range_vector[gidx + 1] <= r )
        ++gidx;

      // Top sediment for coordz index gidx; may be nullptr (invalid index), handled with the fallback.
      const Sediment* curr_sed = sediment_grid_top[gidx];

      // Emit only when the height or the top sediment changed (first line always emitted).
      if ( written_values == 0
            || curr_alt_val != prev_alt_val
            || curr_sed != prev_sed ) {
        // Close the previous constant run with a run-last line at its last event range (mirrors the
        // DISCRETE .bty writer), so Bellhop's piecewise-linear interpolation stays flat inside the run.
        if ( has_last_to_write ) {
          temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << ( prev_r / 1000.0 )
                     << std::setw(WOSS_STREAM_TAB_SPACE) << prev_alt_val
                     << std::setw(WOSS_STREAM_TAB_SPACE * 2) << ( prev_sed != nullptr ? prev_sed : fallback_top )->getStringValues() << std::endl;
          ++written_values;
          has_last_to_write = false;
        }
        temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << ( r / 1000.0 )
                   << std::setw(WOSS_STREAM_TAB_SPACE) << curr_alt_val
                   << std::setw(WOSS_STREAM_TAB_SPACE * 2) << ( curr_sed != nullptr ? curr_sed : fallback_top )->getStringValues() << std::endl;
        ++written_values;
      }
      else {
        // Run unchanged at this event: its last range is deferred and emitted at the next transition.
        has_last_to_write = true;
      }

      prev_r = r;
      prev_alt_val = curr_alt_val;
      prev_sed = curr_sed;
    }
    // The trailing run is not pinned: Bellhop extrapolates the profile beyond the last written point.

    aty_out << "\'" << altimetry_type << "\'" << std::endl;
    aty_out << written_values << std::endl;
    aty_out << temp_buffer.str();
    aty_out.close();
    return;
  }
  
  if (debug) 
    std::cout << "BellhopWoss(" << woss_id << ")::writeAltimetryFile() altimetry size " 
              << altimetry_value->size() << std::endl;

  for (const auto& it : *curr_alt) {
    double curr_depth = it.second;

    if ( curr_depth == prev_depth ) {
      total_same_values++;
      range_counter++;
      has_last_depth_to_write = true;
      continue;
    }
    
    if (has_last_depth_to_write) {
      total_same_values--;
      has_last_depth_to_write = false;
      
      temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << (range_vector[range_counter-1]/1000.0) 
                  << std::setw(WOSS_STREAM_TAB_SPACE) << prev_depth << std::endl;

      if (debug) 
        std::cout << "BellhopWoss(" << woss_id << ")::writeAltimetryFile() range = " 
                  << range_vector[range_counter-1]
                  << "; depth = " << prev_depth << std::endl;
    }

    prev_depth = curr_depth;

    temp_buffer << std::setw(WOSS_STREAM_TAB_SPACE) << (range_vector[range_counter]/1000.0) 
                << std::setw(WOSS_STREAM_TAB_SPACE) << curr_depth << std::endl;

    if (debug)
      std::cout << "BellhopWoss(" << woss_id << ")::writeAltimetryFile() range = " 
                << range_vector[range_counter]
                << "; depth = " << curr_depth << std::endl;

    range_counter++;
  }
    
  aty_out << "\'"<< altimetry_type << "\'" << std::endl; 
  aty_out << curr_alt->size() - total_same_values << std::endl;
  aty_out << temp_buffer.str();
  aty_out.close();
}


bool BellhopWoss::initialize() {
  bool is_valid = ACToolboxWoss::initialize();

  assert( isValid() && is_valid );

  resetNormalizedDbSSP();

  if (is3DMode() == true) {
    normalizeDbSSP3D();
    computeReducedBathyGrid3D();
  } 
  else {
    normalizeDbSSP();
  }

  checkDepthOffsets();

  checkRangeOffsets();

  checkAngles();
  
  checkBeamCounts();
  
  initBox( std::min(max_bathymetry_depth, max_normalized_ssp_depth), std::max(total_great_circle_distance,total_distance) + rx_max_range_offset );

  checkXyOffsets();

  writeAllCfgFiles();
  
  return ( is_valid && true );
}


bool BellhopWoss::initPressResReader( double curr_frequency ) {
  auto ptr = std::make_unique<ShdResReader>(*this);

  res_reader_map.try_emplace( curr_frequency, std::move(ptr) );

  if ( res_reader_map[curr_frequency] != nullptr ) {
    res_reader_map[curr_frequency]->setFileName(shd_file);
    return true;
  }
  
  return false;
}


bool BellhopWoss::initTimeArrResReader( double curr_frequency ) {
  std::unique_ptr<ResReader> ptr = nullptr;

  if ( bellhop_op_mode == "A" ) {
    ptr = std::make_unique<ArrAscResReader>( *this ); 
  }
  else if ( bellhop_op_mode == "a" ) {
    ptr = std::make_unique<ArrBinResReader>( *this );
  }

  res_reader_map.try_emplace( curr_frequency, std::move(ptr) );

  if ( res_reader_map[curr_frequency] != nullptr ) {
    res_reader_map[curr_frequency]->setFileName(arr_file);
    return true;
  }

  return false;
}


bool BellhopWoss::run() { 
  is_running = true;
  
  assert((bellhop_arr_syntax != BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_INVALID) && (bellhop_shd_syntax != BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_INVALID));

  std::stringstream str_out;
  
  for ( const auto& curr_frequency : frequencies ) {
    for (int i = 0; i < total_runs; i++ ) {
      if (debug) 
        std::cout << "BellhopWoss(" << woss_id << ")::run() frequency = " << curr_frequency << "; run = " << i << std::endl;

      initCfgFiles( curr_frequency, i );

      std::string bin_name = bellhop_bin_name;
      if (is3DMode() == true) {
        bin_name = WOSS_BELLHOP_3D_BIN_NAME;
      }

      if (debug) 
        str_out << "cd " << curr_path << " && " << bellhop_path << bin_name << " " << WOSS_BELLHOP_NAME << " > " << WOSS_BELLHOP_NAME << ".prt2";
      else 
        str_out << "cd " << curr_path << " && " << bellhop_path << bin_name << " " << WOSS_BELLHOP_NAME << " > " << "/dev/null";

      std::string command = str_out.str();
      str_out.str("");

      int ret_value = std::system(command.c_str());
      if (ret_value != 0) {
        std::cerr << "BellhopWoss(" << woss_id << ")::run() error, " << bin_name << " aborted!" << std::endl;

        is_running = false;
        return false;
      }
      bool is_ok = initResReader( curr_frequency ); 
      assert(is_ok);
    }
  }
  is_running = false;

  if (has_run_once == false) 
    has_run_once = true;

  return true;
}


void BellhopWoss::initCfgFiles( double curr_frequency, int curr_run ) {
  std::stringstream str_out;

  str_out << work_dir_path << "woss" << woss_id 
          << "/freq" << curr_frequency << "/time" << (time_t)current_time << "/run" << curr_run << "/";
          
  curr_path = str_out.str();
  str_out.str("");
  
  bellhop_env_file = curr_path + WOSS_BELLHOP_NAME + WOSS_BELLHOP_ENV;
  bathymetry_file = curr_path + WOSS_BELLHOP_NAME + WOSS_BELLHOP_BTY;
  altimetry_file = curr_path + WOSS_BELLHOP_NAME + WOSS_BELLHOP_ATI;
  beam_pattern_file = curr_path + WOSS_BELLHOP_NAME + WOSS_BELLHOP_SBP;
  
  ssp_file = curr_path + WOSS_BELLHOP_NAME + WOSS_BELLHOP_SSP;
  shd_file = curr_path + WOSS_BELLHOP_NAME + WOSS_BELLHOP_SHD;
  arr_file = curr_path + WOSS_BELLHOP_NAME + WOSS_BELLHOP_ARR;
}


void BellhopWoss::writeCfgFiles( double curr_frequency, int curr_run ) {
  bool is_ok = mkWorkDir( curr_frequency, curr_run );
  assert(is_ok);
  
  initCfgFiles( curr_frequency, curr_run );
  
  f_out.open(bellhop_env_file.c_str());
  assert( f_out.is_open() );
  f_out.precision(WOSS_DECIMAL_PRECISION);
  
  if (is3DMode() == true) {
    writeBathymetryFile3D();
  
    writeAltimetryFile3D( curr_run );
  }
  
  else {
    writeBathymetryFile();
  
    writeAltimetryFile( curr_run );
  }

  if ( transducer != nullptr && transducer->isValid() ) 
    writeBeamPatternFile();
  
  writeHeader( curr_frequency, curr_run );
  
  if ( curr_run > 0 ) {
    resetNormalizedDbSSP();
    if (is3DMode() == true)
      normalizeDbSSP3D();
    else
      normalizeDbSSP();
  }

  if (is3DMode() == true) {
    writeNormalizedSSP3D( curr_run );
  }
  else {
    writeNormalizedSSP( curr_run );
  }
 
  writeSediment();

  writeTransmitter();
  
  writeReceiver();
  
  writeRayOptions();
  
  writeBox();
  
  f_out.close();
}


void BellhopWoss::writeAllCfgFiles() {
  for ( const auto& it : frequencies ) {
    for (int i = 0; i < total_runs; i++ ) {
      writeCfgFiles( it, i );
    }
  }
}


void BellhopWoss::removeAllCfgFiles() {
  for ( const auto& it : frequencies ) {
    for (int i = 0; i < total_runs; i++ ) {
      removeCfgFiles( it, i );
    }
  }
}


void BellhopWoss::removeCfgFiles( double curr_frequency, int curr_run ) {
    rmWorkDir( curr_frequency, curr_run );
}


bool BellhopWoss::initResReader( double curr_frequency )  {
  assert( !(using_press_mode == false && using_time_arrival_mode == false) );
  
  if ( using_press_mode ) 
    return( initPressResReader(curr_frequency) && res_reader_map[curr_frequency]->initialize() );
  if ( using_time_arrival_mode ) 
    return( initTimeArrResReader(curr_frequency) && res_reader_map[curr_frequency]->initialize() );
  return false;
}


double BellhopWoss::getMcAmplitudeDivisor() const {
  // The SHD readers merge the per-run pressures COHERENTLY into one cell
  // (press_values[idx] += complex): dividing the amplitudes by total_runs
  // yields the mean field, which converges to the true field. The ARR
  // readers keep the jittered per-run arrivals as SEPARATE entries (exact
  // delay-key matches are the exception): an incoherent merge whose power
  // scales with total_runs, so dividing the amplitudes by sqrt(total_runs)
  // keeps the averaged power equal to the single-run power.
  if ( using_press_mode ) {
    return (double) total_runs;
  }
  return std::sqrt( (double) total_runs );
}


std::unique_ptr<Pressure> BellhopWoss::getAvgPressure( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, 
                                       double end_rx_depth, double end_rx_range ) const {
  assert( using_press_mode == true && res_reader_map.size() > 0 );

  checkBoundaries( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );
  
  auto ret_val = res_reader_map.find(frequency)->second->readAvgPressure(frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );
  *ret_val /= getMcAmplitudeDivisor();
  return ( ret_val );
}


std::unique_ptr<Pressure> BellhopWoss::getPressure( double frequency, double tx_depth, double rx_depth, double rx_range ) const {
  assert( res_reader_map.size() > 0 );

  checkBoundaries( frequency, tx_depth, rx_depth, rx_range, rx_depth, rx_range );
  auto ret_val = res_reader_map.find(frequency)->second->readPressure(frequency, tx_depth, rx_depth, rx_range );
  *ret_val /= getMcAmplitudeDivisor();
  return ( ret_val );
}


std::unique_ptr<TimeArr> BellhopWoss::getTimeArr( double frequency, double tx_depth, double rx_depth, double rx_range ) const {
  assert( res_reader_map.size() > 0 );

  checkBoundaries( frequency, tx_depth, rx_depth, rx_range, rx_depth, rx_range );
  auto ret_val = res_reader_map.find(frequency)->second->readTimeArr( frequency, tx_depth, rx_depth, rx_range );
  
   if ( debug ) 
     std::cout << "BellhopWoss(" << woss_id << ")::getTimeArr() ret_val = " 
               << *ret_val << std::endl;

  *ret_val /= getMcAmplitudeDivisor();

   if ( debug )
     std::cout << "BellhopWoss(" << woss_id << ")::getTimeArr() total_runs = " 
               << total_runs << "; ret_val/divisor = " << *ret_val << std::endl;

  return ( ret_val );
}


std::unique_ptr<TimeArr> BellhopWoss::getAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) const {
  assert( res_reader_map.size() > 0 );
  checkBoundaries( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );
  auto ret_val = res_reader_map.find(frequency)->second->readAvgTimeArr( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );
  *ret_val /= getMcAmplitudeDivisor();
  return ret_val;
}


std::unique_ptr<Pressure> BellhopWoss::getPressure( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  assert( res_reader_map.size() > 0 );

  checkBoundaries( frequency, tx_depth, rx_depth, rx_range, rx_depth, rx_range );

  auto ret_val = res_reader_map.find(frequency)->second->readPressure( frequency, tx_depth, theta, rx_depth, rx_range );
  *ret_val /= getMcAmplitudeDivisor();
  return ( ret_val );
}


std::unique_ptr<TimeArr> BellhopWoss::getTimeArr( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  assert( res_reader_map.size() > 0 );

  checkBoundaries( frequency, tx_depth, rx_depth, rx_range, rx_depth, rx_range );

  auto ret_val = res_reader_map.find(frequency)->second->readTimeArr( frequency, tx_depth, theta, rx_depth, rx_range );
  *ret_val /= getMcAmplitudeDivisor();
  return ( ret_val );
}


std::unique_ptr<Pressure> BellhopWoss::getAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) const {
  assert( res_reader_map.size() > 0 );

  checkBoundaries( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );

  auto ret_val = res_reader_map.find(frequency)->second->readAvgPressure( frequency, tx_depth, theta, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );
  *ret_val /= getMcAmplitudeDivisor();
  return ( ret_val );
}


bool BellhopWoss::timeEvolve( const Time& time_value ) {
  if ( evolution_time_quantum < 0.0 ) {
    if (has_run_once == false) 
      return true;
    else 
      return false;
  }
  
  if ( !time_value.isValid() )
    return false;
  
  Time t_value = time_value;
  
  if ( t_value > end_time ) 
    t_value = end_time;
  else if ( t_value < start_time ) 
    t_value = start_time;
 
   if ( debug )
     std::cout << "BellhopWoss(" << woss_id << ")::timeEvolve() current_time = "
               << current_time << "; time_value = " 
               << t_value << "; evolution_time_quantum = " << evolution_time_quantum << std::endl;
  
  if ( t_value == current_time ) {
    if ( has_run_once == false )
      return true;
    else 
      return false;
  }
  
  double time_difference = std::abs(current_time - t_value);
  
  if ( debug )
    std::cout << "BellhopWoss(" << woss_id << ")::timeEvolve() time_difference = " << time_difference << std::endl;
  
  if ( ( evolution_time_quantum == 0.0 ) || ( time_difference >= evolution_time_quantum ) ) {
    if ( debug )
      std::cout << "BellhopWoss(" << woss_id << ")::timeEvolve() has to run" << std::endl; 

    current_time = t_value; 
    initialize();

    if ( altimetry_value != nullptr && altimetry_value->isValid() ) {
      auto new_value = altimetry_value->timeEvolve( time_value );
      altimetry_value.reset();
      altimetry_value = std::move(new_value);
    }
    return true;
  } 
  
  if ( has_run_once == false )
    return true;
  else 
    return false;
}

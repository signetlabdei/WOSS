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
 * @file   ac-toolbox-arr-asc-reader.cpp
 * @author Federico Guerra
 *
 * @brief Provides the implementation of woss::ArrAscResReader and woss::ArrData classes
 *
 * Provides the implementation of the woss::ArrAscResReader and woss::ArrData classes
 */

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <cstdlib>
#include <definitions.h>
#include <definitions-handler.h>
#include "ac-toolbox-arr-asc-reader.h"
#include "bellhop-woss.h"


static constexpr inline double ARR_ASC_RES_NOT_SET = (-4000.0);

using namespace woss;


int ArrData::getIndex( float value, float array[], int array_size ) const {
  //std::cout << "ArrData::getIndex() value = " << value << "; array size = " << array_size << std::endl;

  // Defensive guard : an empty dimension cannot be indexed.
  if ( array_size <= 0 )
    return 0;

  if ( value <= array[0] || array_size == 1 ) {
    return 0;
  }
  else if ( value >= array[array_size - 1] ) {
    return( array_size - 1 );
  }
  else {
    // Nearest-cell quantization: the grid spacing is span/(array_size-1); the previous divisor
    // span/array_size stretched normalized positions by array_size/(array_size-1), shifting the
    // selection boundaries toward the upper cell, misindexing exact interior grid points for
    // array_size >= 3, and returning the out-of-range index array_size for values in the top
    // half of the last interval.
    double quantized_value = (value - array[0]) / ( ( array[array_size - 1] - array[0] ) / ( array_size - 1 ) ) ;

    int index = 0;
    if ( ( std::abs( quantized_value ) - floor( std::abs( quantized_value ) ) ) >= 0.5 )
      index = ceil( quantized_value );
    else
      index = floor( quantized_value );

    // Defensive clamp: with the correct divisor the index is already bounded to
    // [0, array_size-1] for ascending arrays; guard against unexpected inputs anyway.
    if ( index < 0 )
      index = 0;
    if ( index > array_size - 1 )
      index = array_size - 1;

    return index;
  }
}


int ArrData::getIndex( double value, double array[], int array_size ) const {
  // Defensive guard : an empty dimension cannot be indexed.
  if ( array_size <= 0 )
    return 0;

  if ( value <= array[0] || array_size == 1 ) {
    return 0;
  }
  else if ( value >= array[array_size - 1] ) {
    return( array_size - 1 );
  }
  else {
    // Nearest-cell quantization: the grid spacing is span/(array_size-1).
    double quantized_value = (value - array[0]) / ( ( array[array_size - 1] - array[0] ) / ( array_size - 1 ) ) ;

    int index = 0;
    if ( ( std::abs( quantized_value ) - floor( std::abs( quantized_value ) ) ) >= 0.5 )
      index = ceil( quantized_value );
    else
      index = floor( quantized_value );

    // Defensive clamp: with the correct divisor the index is already bounded to
    // [0, array_size-1] for ascending arrays; guard against unexpected inputs anyway.
    if ( index < 0 )
      index = 0;
    if ( index > array_size - 1 )
      index = array_size - 1;

    return index;
  }
}


int ArrData::getTimeArrIndex( double tx_depth, double rx_depth, double rx_range ) const {
  int tx_depth_index = getIndex( tx_depth, tx_depths.get(), Nsd );
  int rx_depth_index = getIndex( rx_depth, rx_depths.get(), Nrd );
  int rx_range_index = getIndex( rx_range, rx_ranges.get(), Nrr );

  //std::cout << "ArrData::getTimeArrIndex() tx depth = " << tx_depth
  //          << "; rx depth = " << rx_depth << "; rx range = " << rx_range
  //          << "; tx depth index = " << tx_depth_index << "; rx depth index = " << rx_depth_index
  //          << "; rx range index = " << rx_range_index << "; final index = " <<  tx_depth_index * Nrd * Nrr + rx_depth_index * Nrr + rx_range_index
  //          << "; max index = " << Nsd * Nrd * Nrr << std::endl;

  return( tx_depth_index * Nrd * Nrr + rx_depth_index * Nrr + rx_range_index );
}


void ArrData3D::initialize() {
  tx_depths.reset();
  theta.reset();
  rx_depths.reset();
  rx_ranges.reset();
  arr_values.reset();
  Nrr = 0; Nrd = 0; Nsd = 0; Ntheta = 0; frequency = 0.0;
}


int ArrData3D::getIndex( float value, float array[], int array_size ) const {
  // Defensive guard : an empty dimension cannot be indexed.
  if ( array_size <= 0 )
    return 0;

  if ( value <= array[0] || array_size == 1 ) {
    return 0;
  }
  else if ( value >= array[array_size - 1] ) {
    return( array_size - 1 );
  }
  else {
    // Nearest-cell quantization: the grid spacing is span/(array_size-1); the previous divisor
    // span/array_size stretched normalized positions by array_size/(array_size-1), shifting the
    // selection boundaries toward the upper cell, misindexing exact interior grid points for
    // array_size >= 3, and returning the out-of-range index array_size for values in the top
    // half of the last interval.
    double quantized_value = (value - array[0]) / ( ( array[array_size - 1] - array[0] ) / ( array_size - 1 ) ) ;

    int index = 0;
    if ( ( std::abs( quantized_value ) - floor( std::abs( quantized_value ) ) ) >= 0.5 )
      index = ceil( quantized_value );
    else
      index = floor( quantized_value );

    // Defensive clamp: with the correct divisor the index is already bounded to
    // [0, array_size-1] for ascending arrays; guard against unexpected inputs anyway.
    if ( index < 0 )
      index = 0;
    if ( index > array_size - 1 )
      index = array_size - 1;

    return index;
  }
}


int ArrData3D::getIndex( double value, double array[], int array_size ) const {
  // Defensive guard : an empty dimension cannot be indexed.
  if ( array_size <= 0 )
    return 0;

  if ( value <= array[0] || array_size == 1 ) {
    return 0;
  }
  else if ( value >= array[array_size - 1] ) {
    return( array_size - 1 );
  }
  else {
    // Nearest-cell quantization: the grid spacing is span/(array_size-1).
    double quantized_value = (value - array[0]) / ( ( array[array_size - 1] - array[0] ) / ( array_size - 1 ) ) ;

    int index = 0;
    if ( ( std::abs( quantized_value ) - floor( std::abs( quantized_value ) ) ) >= 0.5 )
      index = ceil( quantized_value );
    else
      index = floor( quantized_value );

    // Defensive clamp: with the correct divisor the index is already bounded to
    // [0, array_size-1] for ascending arrays; guard against unexpected inputs anyway.
    if ( index < 0 )
      index = 0;
    if ( index > array_size - 1 )
      index = array_size - 1;

    return index;
  }
}


int ArrData3D::getTimeArrIndex( double tx_depth, double theta, double rx_depth, double rx_range ) const {
  int tx_depth_index = getIndex( tx_depth, tx_depths.get(), Nsd );
  int theta_index = getIndex( theta, this->theta.get(), Ntheta );
  int rx_depth_index = getIndex( rx_depth, rx_depths.get(), Nrd );
  int rx_range_index = getIndex( rx_range, rx_ranges.get(), Nrr );

  // 4D index layout: tx_depth * theta * rx_depth * rx_range
  return( tx_depth_index * Ntheta * Nrd * Nrr + theta_index * Nrd * Nrr + rx_depth_index * Nrr + rx_range_index );
}


ArrAscResReader::ArrAscResReader( const Woss& woss )
: ResReader(woss),
  arr_file_3d(),
  is_3d_mode(false),
  arr_asc_header_collected(false),
  arr_asc_file_collected(false),
  file_reader(),
  skip_header(0),
  arr_file(),
  last_tx_depth(ARR_ASC_RES_NOT_SET),
  last_start_rx_depth(ARR_ASC_RES_NOT_SET),
  last_start_rx_range(ARR_ASC_RES_NOT_SET),
  last_end_rx_depth(ARR_ASC_RES_NOT_SET),
  last_end_rx_range(ARR_ASC_RES_NOT_SET),
  last_ret_value(Pressure::createNotValid()),
  last_3d_theta(ARR_ASC_RES_NOT_SET),
  last_3d_tx_depth(ARR_ASC_RES_NOT_SET),
  last_3d_start_rx_depth(ARR_ASC_RES_NOT_SET),
  last_3d_start_rx_range(ARR_ASC_RES_NOT_SET),
  last_3d_end_rx_depth(ARR_ASC_RES_NOT_SET),
  last_3d_end_rx_range(ARR_ASC_RES_NOT_SET),
  last_3d_ret_value(Pressure::createNotValid())
{

}


bool ArrAscResReader::initialize() {
  if ( file_name.size() == 0 )
  {
    if (woss_ref.usingDebug()) {
      std::cout << "ArrAscResReader(" << woss_ref.getWossId()
                << ")::initialize() ERROR, file_name " << file_name 
                << " size == 0" << std::endl;
    }
    assert(false);
    return false;
  }

  return( getArrAscHeader() && getArrAscFile() );
}


bool ArrAscResReader::getArrAscHeader() {
  if ( arr_asc_header_collected == true ) 
    return arr_asc_header_collected;

  file_reader.open(file_name.c_str() , std::ios::in);

  if(!file_reader) {
    if (woss_ref.usingDebug()) 
      std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getArrAscHeader() WARNING, can't open " << file_name << std::endl;
    return false;
  }

  file_reader.precision(WOSS_DECIMAL_PRECISION);
  std::cout.precision(WOSS_DECIMAL_PRECISION);

  const BellhopWoss* bwoss_ptr = dynamic_cast<const BellhopWoss*>( &woss_ref );

  if ( bwoss_ptr == nullptr ) {
    std::cerr << "ArrAscResReader::getArrAscHeader() the woss reference is not a woss::BellhopWoss; aborting" << std::endl;
    return false;
  }

  const BellhopWoss& bwoss_ref = *bwoss_ptr;

  if (woss_ref.usingDebug())
    std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getArrAscHeader() syntax = "
              << (int)bwoss_ref.getBellhopArrSyntax() << std::endl;

  if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2) {
    std::string sim_type; // '2D' or '3D'
    file_reader >> sim_type;

    if(sim_type.compare("'2D'") == 0) {
      file_reader >> arr_file.frequency;

      //Read in num sources and source depths
      file_reader >> arr_file.Nsd;
      arr_file.tx_depths = std::move( std::make_unique< float[] >(arr_file.Nsd) );

      for (int i = 0; i < arr_file.Nsd; i++) {
          file_reader >> arr_file.tx_depths[i];

          if (woss_ref.usingDebug()) 
            std::cout << "ArrAscResReader(" << woss_ref.getWossId()
                      << ")::getArrAscHeader() Reading source depth(" << i << "/"
                      << i << ") = " << arr_file.tx_depths[i] << std::endl;
      }

      //Read in num receivers depths and receiver depths
      file_reader >> arr_file.Nrd;
      arr_file.rx_depths = std::move( std::make_unique< float[] >(arr_file.Nrd) );

      for (int i = 0; i < arr_file.Nrd; i++) {
        file_reader >> arr_file.rx_depths[i];

        if (woss_ref.usingDebug()) 
          std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getArrAscHeader() Reading rx depth(" << i << "/"
                    << i << ") = " << arr_file.rx_depths[i] << std::endl;
      }

      //Read in num receivers ranges and receiver ranges
      file_reader >> arr_file.Nrr;
      arr_file.rx_ranges = std::move( std::make_unique< double[] >(arr_file.Nrr) );

      for (int i = 0; i < arr_file.Nrr; i++) {
        file_reader >> arr_file.rx_ranges[i];

        if (woss_ref.usingDebug()) 
          std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getArrAscHeader() Reading rx range(" << i << "/"
                    << i << ") = " << arr_file.rx_ranges[i] << " [m]" << std::endl;
      }
    }
    else {
      // Bellhop 3D mode ARR file: detect from the header and read the 3D-specific fields.
      is_3d_mode = true;

      file_reader >> arr_file_3d.frequency;

      // Source Cartesian x positions (Bellhop 3D writes NSx + Sx[]): read and discarded.
      int32_t NSx = 0;
      file_reader >> NSx;
      for ( int32_t i = 0; i < NSx; i++ ) {
        float discard = 0.0;
        file_reader >> discard;
      }

      // Source Cartesian y positions (Bellhop 3D writes NSy + Sy[]): read and discarded.
      int32_t NSy = 0;
      file_reader >> NSy;
      for ( int32_t i = 0; i < NSy; i++ ) {
        float discard = 0.0;
        file_reader >> discard;
      }

      // Source depth (Bellhop 3D writes NSz + Sz[]): maps to Nsd / tx_depths.
      int32_t NSz = 0;
      file_reader >> NSz;
      arr_file_3d.Nsd = NSz;
      arr_file_3d.tx_depths = std::move( std::make_unique< float[] >(NSz) );
      for ( int32_t i = 0; i < NSz; i++ ) {
        file_reader >> arr_file_3d.tx_depths[i];
      }

      // Receiver depths (Bellhop 3D writes NRz + Rz[]): maps to Nrd / rx_depths.
      int32_t NRz = 0;
      file_reader >> NRz;
      arr_file_3d.Nrd = NRz;
      arr_file_3d.rx_depths = std::move( std::make_unique< float[] >(NRz) );
      for ( int32_t i = 0; i < NRz; i++ ) {
        file_reader >> arr_file_3d.rx_depths[i];
      }

      // Receiver ranges (Bellhop 3D writes NRr + Rr[]): maps to Nrr / rx_ranges.
      int32_t NRr = 0;
      file_reader >> NRr;
      arr_file_3d.Nrr = NRr;
      arr_file_3d.rx_ranges = std::move( std::make_unique< double[] >(NRr) );
      for ( int32_t i = 0; i < NRr; i++ ) {
        file_reader >> arr_file_3d.rx_ranges[i];
      }

      // Bearing angles (Bellhop 3D writes Ntheta + theta[]).
      int32_t Ntheta = 0;
      file_reader >> Ntheta;
      arr_file_3d.Ntheta = Ntheta;
      arr_file_3d.theta = std::move( std::make_unique< double[] >(Ntheta) );
      for ( int32_t i = 0; i < Ntheta; i++ ) {
        file_reader >> arr_file_3d.theta[i];
      }

      if (woss_ref.usingDebug())
        std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getArrAscHeader() 3D: Nsd=" << arr_file_3d.Nsd
                  << "; Ntheta=" << arr_file_3d.Ntheta << "; Nrd=" << arr_file_3d.Nrd
                  << "; Nrr=" << arr_file_3d.Nrr << " [m]" << std::endl;

      arr_file_3d.arr_values = SDefHandler::instance().createTimeArrArray( arr_file_3d.Nsd * arr_file_3d.Ntheta * arr_file_3d.Nrd * arr_file_3d.Nrr );

      skip_header = file_reader.tellg();
      file_reader.close();

      arr_asc_header_collected = true;
      return arr_asc_header_collected;
    }
  }
  else {
    file_reader >> arr_file.frequency;
    file_reader >> arr_file.Nsd;
    file_reader >> arr_file.Nrd;
    file_reader >> arr_file.Nrr;

    arr_file.tx_depths = std::move( std::make_unique< float[] >(arr_file.Nsd) );
    arr_file.rx_depths = std::move( std::make_unique< float[] >(arr_file.Nrd) );
    arr_file.rx_ranges = std::move( std::make_unique< double[] >(arr_file.Nrr) );

    if (woss_ref.usingDebug()) 
      std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getArrAscHeader() freq = " << arr_file.frequency << "; Nsd = " << arr_file.Nsd
                << "; Nrd = " << arr_file.Nrd << "; Nrr = " << arr_file.Nrr << std::endl;

    for (int i = 0; i < arr_file.Nsd; i++) {
      file_reader >> arr_file.tx_depths[i];

      if (woss_ref.usingDebug()) 
      std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() Reading source depth(" << i << "/"
                << i << ") = " << arr_file.tx_depths[i] << std::endl;
    }

    for (int i = 0; i < arr_file.Nrd; i++) {
      file_reader >> arr_file.rx_depths[i];

      if (woss_ref.usingDebug()) 
        std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() Reading rx depth(" << i << "/"
                  << i << ") = " << arr_file.rx_depths[i] << std::endl;
    }

    for (int i = 0; i < arr_file.Nrr; i++) {
      file_reader >> arr_file.rx_ranges[i];

      if (woss_ref.usingDebug()) 
      std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() Reading rx range(" << i << "/"
                << i << ") = " << arr_file.rx_ranges[i] << " [m]" << std::endl;
    }
  }

  arr_file.arr_values = SDefHandler::instance().createTimeArrArray( arr_file.Nsd*arr_file.Nrd*arr_file.Nrr );

  skip_header = file_reader.tellg();
  file_reader.close();

  arr_asc_header_collected = true;
  return arr_asc_header_collected;
}


bool ArrAscResReader::getArrAscFile() {
  if ( !arr_asc_header_collected ) 
    return false;

  assert(skip_header > 0);
  file_reader.open(file_name.c_str() , std::ios::in);
  file_reader.seekg(skip_header);

  file_reader.precision(WOSS_DECIMAL_PRECISION);
  std::cout.precision(WOSS_DECIMAL_PRECISION);

  if ( is_3d_mode ) {
    for (int isd = 0; isd < arr_file_3d.Nsd ; isd++) {
      int max_arrivals = -1;

      file_reader >> max_arrivals;

      for (int itheta = 0; itheta < arr_file_3d.Ntheta ; itheta++) {
        for (int ird = 0; ird < arr_file_3d.Nrd ; ird++) {
          for (int irr = 0; irr < arr_file_3d.Nrr ; irr++) {
            int curr_arrivals = -1;

            file_reader >> curr_arrivals;

            if (curr_arrivals > 0) {
              double curr_amplitude = ARR_ASC_RES_NOT_SET;
              double curr_phase = ARR_ASC_RES_NOT_SET;
              double curr_delay = ARR_ASC_RES_NOT_SET;
              double curr_delay_imag = ARR_ASC_RES_NOT_SET;
              double curr_src_angle = ARR_ASC_RES_NOT_SET;
              double curr_src_azim = ARR_ASC_RES_NOT_SET;   // read to keep the cursor aligned, discarded (scalar pressure path)
              double curr_rx_angle = ARR_ASC_RES_NOT_SET;
              double curr_rx_azim = ARR_ASC_RES_NOT_SET;    // read to keep the cursor aligned, discarded (scalar pressure path)
              double curr_top_bounces = ARR_ASC_RES_NOT_SET;
              double curr_bottom_bounces = ARR_ASC_RES_NOT_SET;

              for (int i = 0; i < curr_arrivals; i++) {
                file_reader >> curr_amplitude;
                file_reader >> curr_phase;
                file_reader >> curr_delay;
                file_reader >> curr_delay_imag;
                file_reader >> curr_src_angle;
                file_reader >> curr_src_azim;
                file_reader >> curr_rx_angle;
                file_reader >> curr_rx_azim;
                file_reader >> curr_top_bounces;
                file_reader >> curr_bottom_bounces;

                if (woss_ref.usingDebug())
                  std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() 3D arrival " << i << " (theta=" << itheta << ")" << std::endl;

                assert(curr_amplitude >= 0.0);

                // GLITCH RECOVERY FROM VERTICAL CHANNEL SIMULATIONS ( HORIZ RANGE == 0, ONLY VERTICAL DEPTH )
                if ( curr_delay <= 0.0 || arr_file_3d.rx_ranges[irr] <= 0.0 )
                  curr_delay = ( std::abs( arr_file_3d.rx_depths[ird] - arr_file_3d.tx_depths[isd] ) ) / 1500.0;
                if ( curr_delay <= 0.0 ) curr_delay = std::abs( curr_delay );

                double exp_term = curr_amplitude * std::exp( 2.0 * M_PI * arr_file_3d.frequency * curr_delay_imag );
                // Exact inverse of Bellhop ApplyContribution mode-C integration
                double phase_term = 2.0 * M_PI * arr_file_3d.frequency * curr_delay - curr_phase * M_PI / 180.0;
                std::unique_ptr<Pressure> curr_pressure_ptr = SDefHandler::instance().createPressure(
                  exp_term * cos( phase_term ),
                  -exp_term * sin( phase_term ) );

                int curr_index = ((isd * arr_file_3d.Ntheta + itheta) * arr_file_3d.Nrd + ird) * arr_file_3d.Nrr + irr;
                arr_file_3d.arr_values[curr_index].sumValue( curr_delay, *curr_pressure_ptr );

                curr_pressure_ptr.reset();
              }
            }
            else {
              int curr_index = ((isd * arr_file_3d.Ntheta + itheta) * arr_file_3d.Nrd + ird) * arr_file_3d.Nrr + irr;
              arr_file_3d.arr_values[curr_index].sumValue( 0.0 , *(SDefHandler::instance().createPressure( 0.0, 0.0 )) ) ;

              if ( woss_ref.usingDebug() )
                std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() 3D: no arrivals, inserted zero value" << std::endl;
            }
          }
        }
      }
    }
    file_reader.close();
    arr_asc_file_collected = true;
    return arr_asc_file_collected;
  }

  const BellhopWoss* bwoss_ptr = dynamic_cast<const BellhopWoss*>( &woss_ref );

  if ( bwoss_ptr == nullptr ) {
    std::cerr << "ArrAscResReader::getArrAscFile() the woss reference is not a woss::BellhopWoss; aborting" << std::endl;
    return false;
  }

  const BellhopWoss& bwoss_ref = *bwoss_ptr;

  for (int isd = 0; isd < arr_file.Nsd ; isd++) {
    int max_arrivals = -1;

    file_reader >> max_arrivals;

    if (woss_ref.usingDebug())
      std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() Reading data for source " << isd << " of "
                << isd << "; max arrivals = " << max_arrivals << std::endl;

    for (int ird = 0; ird < arr_file.Nrd; ird++) {
      for (int irr = 0; irr < arr_file.Nrr; irr++ ) {
        int curr_arrivals = -1;

        file_reader >> curr_arrivals;

        if ( woss_ref.usingDebug() )
          std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() curr_arrivals = "
                    << curr_arrivals << std::endl;

        if (curr_arrivals > 0) {
          double curr_amplitude = ARR_ASC_RES_NOT_SET;
          double curr_phase = ARR_ASC_RES_NOT_SET;
          double curr_delay = ARR_ASC_RES_NOT_SET;
          double curr_delay_imag = ARR_ASC_RES_NOT_SET;
          double curr_src_angle = ARR_ASC_RES_NOT_SET;
          double curr_rx_angle = ARR_ASC_RES_NOT_SET;
          double curr_top_bounces = ARR_ASC_RES_NOT_SET;
          double curr_bottom_bounces = ARR_ASC_RES_NOT_SET;

          for (int i = 0; i < curr_arrivals; i++) {
            file_reader >> curr_amplitude;
            file_reader >> curr_phase;
            file_reader >> curr_delay;

            if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 ||
               bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2) {
              file_reader >> curr_delay_imag;
            }

            file_reader >> curr_src_angle;
            file_reader >> curr_rx_angle;
            file_reader >> curr_top_bounces;
            file_reader >> curr_bottom_bounces;

            assert(curr_amplitude >= 0.0);

            if ( woss_ref.usingDebug() ) {
              assert(!std::isnan(curr_amplitude));      assert(!std::isinf(curr_amplitude));
              assert(!std::isnan(curr_phase));          assert(!std::isinf(curr_phase));
              assert(!std::isnan(curr_delay));          assert(!std::isinf(curr_delay));       //assert(curr_delay >= 0.0);
              if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 
                 ||bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2) {
                assert(!std::isnan(curr_delay_imag));   assert(!std::isinf(curr_delay_imag));  //assert(curr_delay_imag >= 0.0);
              }
              assert(!std::isnan(curr_src_angle));      assert(!std::isinf(curr_src_angle));
              assert(!std::isnan(curr_rx_angle));       assert(!std::isinf(curr_rx_angle));
              assert(!std::isnan(curr_top_bounces));    assert(!std::isinf(curr_top_bounces)); assert(curr_top_bounces >= 0.0);
              assert(!std::isnan(curr_bottom_bounces)); assert(!std::isinf(curr_bottom_bounces)); assert(curr_bottom_bounces >= 0.0);
            }

            // GLITCH RECOVERY FROM VERTICAL CHANNEL SIMULATIONS ( HORIZ RANGE == 0, ONLY VERTICAL DEPTH )
            if ( curr_delay <= 0.0 || arr_file.rx_ranges[irr] <= 0.0 )
              curr_delay = ( std::abs( arr_file.rx_depths[ird] - arr_file.tx_depths[isd] ) ) / 1500.0;
            if ( curr_delay <= 0.0 ) curr_delay = std::abs( curr_delay );

            std::unique_ptr<Pressure> curr_pressure_ptr = nullptr;

            if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_0) {
              // Legacy pre-2016 syntax: reconstruction convention not verifiable against current Bellhop (kept as-is)
              curr_pressure_ptr = SDefHandler::instance().createPressure( (curr_amplitude * cos(2.0 * M_PI * arr_file.frequency + curr_phase * M_PI / 180.0) ) ,
                                                                                 (curr_amplitude * sin(2.0 * M_PI * arr_file.frequency + curr_phase * M_PI / 180.0) ) );
            }
            else if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 ||
                    bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2 ) {
              // Exact inverse of Bellhop ApplyContribution mode-C integration:
              // Amp * exp(-i*(omega*delay - phaseInt)) = A' * exp(2*pi*f*tau_i) * exp(-i*(2*pi*f*tau_r - phi))
              curr_pressure_ptr = SDefHandler::instance().createPressure( (curr_amplitude * std::exp(2.0 * M_PI * arr_file.frequency * curr_delay_imag)
                                                                                    * cos(2.0 * M_PI * arr_file.frequency * curr_delay - curr_phase * M_PI / 180.0) ) ,
                                                                                  (-1.0 * curr_amplitude * std::exp(2.0 * M_PI * arr_file.frequency * curr_delay_imag)
                                                                                    * sin(2.0 * M_PI * arr_file.frequency * curr_delay - curr_phase * M_PI / 180.0) ) );
            }
            else
            {
              // syntax must be defined
              assert(false);
            }

            arr_file.arr_values[isd * arr_file.Nrd * arr_file.Nrr + ird * arr_file.Nrr + irr].sumValue( curr_delay,  *curr_pressure_ptr);

            if (woss_ref.usingDebug())
              std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() s_depth = " << arr_file.tx_depths[isd]
                        << "; rx depth = " << arr_file.rx_depths[ird] << "; rx range = " << arr_file.rx_ranges[irr]
                        << " freq = " << arr_file.frequency << "; delay = " << curr_delay << "; delay_imag = " << curr_delay_imag
                        << "; amplitude = " << curr_amplitude << "; phase = " << curr_phase
                        << "; exp = " << (bwoss_ref.getBellhopArrSyntax() != woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_0 ? std::exp(-2.0 * M_PI * arr_file.frequency * curr_delay_imag) : 1.0)
                        << "; Press = " << *curr_pressure_ptr
                        << "; tx loss db = " << Pressure::getTxLossDb(*curr_pressure_ptr)
                        << "; src angle = " << curr_src_angle << "; rx angle = " << curr_rx_angle
                        << "; top bounces = " << curr_top_bounces << "; bottom bounces = "
                        << curr_bottom_bounces << std::endl;

            curr_pressure_ptr.reset();
          }
        }
        else {
          arr_file.arr_values[isd * arr_file.Nrd * arr_file.Nrr + ird * arr_file.Nrr + irr].sumValue( 0.0 , *(SDefHandler::instance().createPressure( 0.0, 0.0 )) ) ;

          if ( woss_ref.usingDebug() )
            std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getAsciiArrMap() no arrivals, inserted zero value"
                      << std::endl;
        }
      }
    }
  }
  file_reader.close();
  arr_asc_file_collected = true;
  return arr_asc_file_collected;
}


std::unique_ptr<Pressure> ArrAscResReader::readPressure(double frequency, double tx_depth, double rx_depth, double rx_range ) const {
  return( SDefHandler::instance().createPressure( *readTimeArr( frequency, tx_depth, rx_depth, rx_range ) ) );
}


std::unique_ptr<TimeArr> ArrAscResReader::readTimeArr( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  if ( !arr_asc_file_collected ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

  if ( !is_3d_mode ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

  int curr_index = arr_file_3d.getTimeArrIndex( tx_depth, theta, rx_depth, rx_range );
  return( arr_file_3d.arr_values[curr_index].clone() );
}


std::unique_ptr<Pressure> ArrAscResReader::readPressure( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  return( SDefHandler::instance().createPressure( *readTimeArr( frequency, tx_depth, theta, rx_depth, rx_range ) ) );
}


std::unique_ptr<Pressure> ArrAscResReader::readAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( !arr_asc_file_collected ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  if ( !is_3d_mode ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  return( SDefHandler::instance().createPressure( readMapAvgPressure( frequency, tx_depth, theta, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range ) ) );
}


std::unique_ptr<Pressure> ArrAscResReader::readAvgPressure( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( !arr_asc_file_collected ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  if ( is_3d_mode ) {
    // Bellhop 3D mode: average of the per-theta box-average Pressure over all theta in the map
    std::complex<double> sum_press( 0.0, 0.0 );
    double cnt = 0.0;
    for ( int itheta = 0; itheta < arr_file_3d.Ntheta; itheta++ ) {
      sum_press += readMapAvgPressure( frequency, tx_depth, arr_file_3d.theta[itheta], start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );
      cnt += 1.0;
    }
    return( cnt > 0.0 ? SDefHandler::instance().createPressure(sum_press / cnt) : SDefHandler::instance().createPressure( Pressure::createNotValid() ) );
  }
  return( SDefHandler::instance().createPressure( readMapAvgPressure( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range ) ) );
}


std::unique_ptr<TimeArr> ArrAscResReader::readAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( !arr_asc_file_collected ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

  if ( is_3d_mode ) {
    auto summed = SDefHandler::instance().createTimeArr();
    double cnt = 0.0;

    for ( int itheta = 0; itheta < arr_file_3d.Ntheta; itheta++ ) {
      auto per_theta = readMapAvgTimeArr( frequency, tx_depth, arr_file_3d.theta[itheta], start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );

      if ( per_theta == nullptr || !per_theta->isValid() )
        return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

      *summed += *per_theta;
      cnt += 1.0;
    }

    if ( cnt <= 0.0 )
      return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

    *summed /= cnt;
    return summed;
  }

  return readMapAvgTimeArr( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range );
}


std::unique_ptr<TimeArr> ArrAscResReader::readTimeArr( double frequency, double source_depth, double rx_depth, double rx_range ) const {
  if ( !arr_asc_file_collected ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

  if ( is_3d_mode ) {
    // Bellhop 3D mode: average (coherent sum / Ntheta) of the per-theta TimeArr over all theta in the
    // map — consistent with the SHD reader and with the Avg-family semantics (theta slices are
    // correlated approximations of the same link; weight-1 summation overcounts by Ntheta)
    auto summed = SDefHandler::instance().createTimeArr();
    for ( int itheta = 0; itheta < arr_file_3d.Ntheta; itheta++ ) {
      *summed += *readTimeArr( frequency, source_depth, arr_file_3d.theta[itheta], rx_depth, rx_range );
    }
    if ( arr_file_3d.Ntheta <= 0 )
      return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );
    *summed /= (double) arr_file_3d.Ntheta;
    return( summed );
  }
  return( accessMap(frequency, source_depth,rx_depth,rx_range ).clone() );
}


std::complex<double> ArrAscResReader::readMapAvgPressure( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( ( last_tx_depth == tx_depth ) && ( last_start_rx_depth == start_rx_depth ) && ( last_start_rx_range == start_rx_range )
   &&  ( last_end_rx_depth == end_rx_depth ) && ( last_end_rx_range == end_rx_range ) )
     return last_ret_value;
  else {
     std::complex<double> sum_press;
     double sum_cnt = 0;

     int start_index = arr_file.getTimeArrIndex( tx_depth, start_rx_depth, start_rx_range );
     int end_index = arr_file.getTimeArrIndex( tx_depth, end_rx_depth, end_rx_range );

     for ( int i = start_index; i <= end_index; i++ ) {
       std::complex<double> curr_press = arr_file.arr_values[i];
       sum_press += curr_press;
       sum_cnt++;
     }

     last_tx_depth = tx_depth;
     last_start_rx_range = start_rx_range;
     last_end_rx_range = end_rx_range;
     last_start_rx_depth = start_rx_depth;
     last_end_rx_depth = end_rx_depth;

     if (woss_ref.usingDebug()) 
      std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getMapAvgPressure() sd = " << tx_depth
                << "; rd_s = " << start_rx_depth << "; rd_e = " << end_rx_depth << "; rr_s = " << start_rx_range << "; rr_e = " << end_rx_range
                << "; final tx loss avg = " << sum_press / sum_cnt << std::endl;

     last_ret_value = sum_press/sum_cnt;

     return(last_ret_value);
  }
}


std::unique_ptr<TimeArr> ArrAscResReader::readMapAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  int start_index = arr_file.getTimeArrIndex( tx_depth, start_rx_depth, start_rx_range );
  int end_index = arr_file.getTimeArrIndex( tx_depth, end_rx_depth, end_rx_range );

  auto sum = SDefHandler::instance().createTimeArr();
  double cnt = 0.0;

  for ( int i = start_index; i <= end_index; i++ ) {
    *sum += arr_file.arr_values[i];
    cnt++;
  }

  if ( cnt <= 0.0 )
    return SDefHandler::instance().createTimeArr( TimeArr::createNotValid() );

  *sum /= cnt;
  return sum;
}


std::complex<double> ArrAscResReader::readMapAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( ( last_3d_theta == theta ) && ( last_3d_tx_depth == tx_depth ) && ( last_3d_start_rx_depth == start_rx_depth ) && ( last_3d_start_rx_range == start_rx_range )
   &&  ( last_3d_end_rx_depth == end_rx_depth ) && ( last_3d_end_rx_range == end_rx_range ) )
     return last_3d_ret_value;
  else {
     std::complex<double> sum_press;
     double sum_cnt = 0;

     int start_index = arr_file_3d.getTimeArrIndex( tx_depth, theta, start_rx_depth, start_rx_range );
     int end_index = arr_file_3d.getTimeArrIndex( tx_depth, theta, end_rx_depth, end_rx_range );

     for ( int i = start_index; i <= end_index; i++ ) {
        std::complex<double> curr_press = arr_file_3d.arr_values[i];
        sum_press += curr_press;
        sum_cnt++;
     }

     last_3d_theta = theta;
     last_3d_tx_depth = tx_depth;
     last_3d_start_rx_range = start_rx_range;
     last_3d_end_rx_range = end_rx_range;
     last_3d_start_rx_depth = start_rx_depth;
     last_3d_end_rx_depth = end_rx_depth;

     if (woss_ref.usingDebug()) 
       std::cout << "ArrAscResReader(" << woss_ref.getWossId() << ")::getMapAvgPressure3D() sd = " << tx_depth
                 << "; theta = " << theta
                 << "; rd_s = " << start_rx_depth << "; rd_e = " << end_rx_depth << "; rr_s = " << start_rx_range << "; rr_e = " << end_rx_range
                 << "; final tx loss avg = " << sum_press / sum_cnt << std::endl;

     last_3d_ret_value = sum_press/sum_cnt;

     return(last_3d_ret_value);
  }
}


std::unique_ptr<TimeArr> ArrAscResReader::readMapAvgTimeArr( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  int start_index = arr_file_3d.getTimeArrIndex( tx_depth, theta, start_rx_depth, start_rx_range );
  int end_index = arr_file_3d.getTimeArrIndex( tx_depth, theta, end_rx_depth, end_rx_range );

  auto sum = SDefHandler::instance().createTimeArr();
  double cnt = 0.0;

  for ( int i = start_index; i <= end_index; i++ ) {
    *sum += arr_file_3d.arr_values[i];
    cnt++;
  }

  if ( cnt <= 0.0 )
    return SDefHandler::instance().createTimeArr( TimeArr::createNotValid() );

  *sum /= cnt;
  return sum;
}

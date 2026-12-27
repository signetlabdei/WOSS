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
 * @file   ac-toolbox-shd-reader.cpp
 * @author Federico Guerra
 * 
 * @brief Provides the implementation of woss::ShdResReader and woss::ShdData classes
 *
 * Provides the implementation of the woss::ShdResReader and woss::ShdData classes
 */


#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <cstdlib>
#include <definitions-handler.h>
#include "woss.h"
#include "bellhop-woss.h"
#include "ac-toolbox-shd-reader.h"


static constexpr inline double SHD_RES_NOT_SET = -4000.0;


using namespace woss;


int ShdData::getIndex( float value, float array[], int32_t array_size ) const {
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


int ShdData::getPressureIndex( double tx_depth, double rx_depth, double rx_range, double tx_theta ) const {
  int theta_index = getIndex( tx_theta, theta.get(), Ntheta );
  int tx_depth_index = getIndex( tx_depth, tx_depths.get(), Nsd );
  int rx_depth_index = getIndex( rx_depth, rx_depths.get(), Nrx_per_range );
  int rx_range_index = getIndex( rx_range/1000.0, rx_ranges.get(), Nrr );

  return( theta_index * Nsd * Nrx_per_range * Nrr + tx_depth_index * Nrx_per_range * Nrr + rx_depth_index * Nrr + rx_range_index );
}


int ShdData_v1::getIndex( float value, float array[], int32_t array_size ) const {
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


int ShdData_v1::getIndex( double value, double array[], int32_t array_size ) const {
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


int ShdData_v1::getPressureIndex( double tx_freq, double tx_depth, double rx_depth, double rx_range, double tx_theta ) const {
  int freq_index = getIndex( tx_freq, frequencies.get(), Nfreq );
  int theta_index = getIndex( tx_theta, theta.get(), Ntheta );
  int tx_depth_index = getIndex( tx_depth, tx_depths.get(), Nsd );
  int rx_depth_index = getIndex( rx_depth, rx_depths.get(), Nrx_per_range );
  // rx_ranges is float64 METERS; the query is [m] —
  // same convention as ArrData::getTimeArrIndex.
  int rx_range_index = getIndex( rx_range, rx_ranges.get(), Nrr );

  return(   freq_index * Ntheta * Nsd * Nrx_per_range * Nrr 
          + theta_index * Nsd * Nrx_per_range * Nrr 
          + tx_depth_index * Nrx_per_range * Nrr + rx_depth_index * Nrr 
          + rx_range_index );
}


ShdResReader::ShdResReader( const Woss& woss ) 
:  ResReader(woss),
   shd_header_collected(false),
   shd_file_collected(false),
   is_3d_mode(false),
   file_reader(),
   shd_file(),
   shd_file_v1(),
   last_tx_depth(SHD_RES_NOT_SET),
   last_start_rx_depth(SHD_RES_NOT_SET),
   last_start_rx_range(SHD_RES_NOT_SET),
   last_end_rx_depth(SHD_RES_NOT_SET),
   last_end_rx_range(SHD_RES_NOT_SET),
   last_theta(SHD_RES_NOT_SET),
   last_ret_value(Pressure::createNotValid())
{

}


bool ShdResReader::initialize() {
  assert(file_name.size() > 0);

  return( getShdHeader() && getShdFile() );
}


bool ShdResReader::getShdHeader() {
  if (shd_header_collected == true) return true;
  
  const BellhopWoss* bwoss_ptr = dynamic_cast<const BellhopWoss*>( &woss_ref );

  if ( bwoss_ptr == nullptr ) {
    std::cerr << "ShdResReader::getShdHeader() the woss reference is not a woss::BellhopWoss; aborting" << std::endl;
    return false;
  }

  const BellhopWoss& bwoss_ref = *bwoss_ptr;

  file_reader.open(file_name.c_str() , std::ios::binary|std::ios::in);

  if(!file_reader) {
      if (woss_ref.usingDebug()) std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() WARNING, results file " << file_name 
				<< " non existant" << std::endl;
      return false;
  }

  if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_0) {
    file_reader.read(reinterpret_cast<char*>(&shd_file.record_length),sizeof(int32_t));

    if (woss_ref.usingDebug()) 
      std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() record length = " << shd_file.record_length << std::endl;

    file_reader.seekg(4*shd_file.record_length, std::ios_base::beg); //reposition to end of first record
    shd_file.plot_type = std::move( std::make_unique<char []>(10*sizeof(char*)) );
    file_reader.read(shd_file.plot_type.get(), 10*sizeof(char*));

    if (woss_ref.usingDebug()) 
      std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() plot type : " << shd_file.plot_type.get() << std::endl;

    file_reader.seekg(2*4*shd_file.record_length, std::ios_base::beg); //reposition to end of record 2

    file_reader.read(reinterpret_cast<char*>(&shd_file.frequency),sizeof(float));
    file_reader.read(reinterpret_cast<char*>(&shd_file.Ntheta),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&shd_file.Nsd),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&shd_file.Nrd),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&shd_file.Nrr),sizeof(int32_t));

    if ( strcmp( shd_file.plot_type.get(), "rectilin  " ) == 0) {
        shd_file.Nrx_per_range = shd_file.Nrd;
    }
    else if ( strcmp( shd_file.plot_type.get(), "irregular " ) == 0) {
        shd_file.Nrx_per_range = 1;
    }
    else {
        shd_file.Nrx_per_range = shd_file.Nrd;
    }

    if (woss_ref.usingDebug()) std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Ntheta = " << shd_file.Ntheta 
            << "; Nsd = " << shd_file.Nsd << "; Nrd = " << shd_file.Nrd << "; Nrr = " << shd_file.Nrr 
            << "; Nrx_range = " << shd_file.Nrx_per_range << std::endl;

    shd_file.theta = std::move( std::make_unique<float[]>(shd_file.Ntheta) );
    shd_file.tx_depths = std::move( std::make_unique<float[]>(shd_file.Nsd) );
    shd_file.rx_depths = std::move( std::make_unique<float[]>(shd_file.Nrd) );
    shd_file.rx_ranges = std::move( std::make_unique<float[]>(shd_file.Nrr) );
    shd_file.press_values =std::move( std::make_unique< std::complex<double>[] >(shd_file.Ntheta * shd_file.Nsd * shd_file.Nrd * shd_file.Nrr) );

    file_reader.seekg(3*4*shd_file.record_length, std::ios_base::beg); //reposition to end of record 3
    file_reader.read(reinterpret_cast<char*>(shd_file.theta.get()),shd_file.Ntheta*sizeof(float));

    file_reader.seekg(4*4*shd_file.record_length, std::ios_base::beg); //reposition to end of record 4
    file_reader.read(reinterpret_cast<char*>(shd_file.tx_depths.get()),shd_file.Nsd*sizeof(float));

    file_reader.seekg(5*4*shd_file.record_length, std::ios_base::beg); //reposition to end of record 5
    file_reader.read(reinterpret_cast<char*>(shd_file.rx_depths.get()),shd_file.Nrd*sizeof(float));

    file_reader.seekg(6*4*shd_file.record_length, std::ios_base::beg); //reposition to end of record 6
    file_reader.read(reinterpret_cast<char*>(shd_file.rx_ranges.get()),shd_file.Nrr*sizeof(float));

    if (woss_ref.usingDebug()) {
      for (int i = 0; i < shd_file.Ntheta; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Ntheta(" << i << ") = " << shd_file.theta[i] << std::endl;
      }

      for (int i = 0; i < shd_file.Nsd; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Nsd(" << i << ") = " << shd_file.tx_depths[i] << std::endl;
      }

      for (int i = 0; i < shd_file.Nrd; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Nrd(" << i << ") = " << shd_file.rx_depths[i] << std::endl;
      }

      for (int i = 0; i < shd_file.Nrr; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Nrr(" << i << ") = " << shd_file.rx_ranges[i] << std::endl;
      }
    }
  }
  else if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1) {
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.record_length),sizeof(int32_t));

    if (woss_ref.usingDebug()) 
      std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() record length = " << shd_file_v1.record_length << std::endl;

    file_reader.seekg(4*shd_file_v1.record_length, std::ios_base::beg); //reposition to end of first record
    shd_file_v1.plot_type = std::move( std::make_unique<char[]>(10*sizeof(char*)) );
    file_reader.read(shd_file_v1.plot_type.get(), 10*sizeof(char*));

    if (woss_ref.usingDebug()) 
      std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() plot type : " << shd_file_v1.plot_type.get() << std::endl;

    file_reader.seekg(2*4*shd_file_v1.record_length, std::ios_base::beg); //reposition to end of record 2
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.Nfreq),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.Ntheta),sizeof(int32_t));

    // Bellhop 3D mode SHD file: more than one bearing line (Ntheta > 1). The 3D pressure data is
    // stored in ShdData_v1 with an Ntheta dimension, so the theta-aware accessMap/readMapAvgPressure
    // methods already resolve it; is_3d_mode gates the dedicated 3D read methods below.
    is_3d_mode = ( shd_file_v1.Ntheta > 1 );

    //skip NSx
    file_reader.ignore(sizeof(int32_t));
    //Skip NSy
    file_reader.ignore(sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.Nsd),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.Nrd),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.Nrr),sizeof(int32_t));
    
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.frequency),sizeof(double));
    file_reader.read(reinterpret_cast<char*>(&shd_file_v1.stabil_atten),sizeof(double));

    if ( strcmp( shd_file_v1.plot_type.get(), "rectilin  " ) == 0) {
        shd_file_v1.Nrx_per_range = shd_file_v1.Nrd;
    }
    else if ( strcmp( shd_file_v1.plot_type.get(), "irregular " ) == 0) {
        shd_file_v1.Nrx_per_range = 1;
    }
    else {
        shd_file_v1.Nrx_per_range = shd_file_v1.Nrd;
    }

    if (woss_ref.usingDebug()) std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() NFreq = " 
            << shd_file_v1.Nfreq << "; Ntheta = " << shd_file_v1.Ntheta << "; Nsd = " << shd_file_v1.Nsd 
            << "; Nrd = " << shd_file_v1.Nrd << "; Nrx_rang = " << shd_file_v1.Nrx_per_range << "; Nrr = " << shd_file_v1.Nrr 
            << "; freq0 = " << shd_file_v1.frequency << "; att = " << shd_file_v1.stabil_atten << std::endl;

    shd_file_v1.frequencies = std::move( std::make_unique<double[]>(shd_file_v1.Nfreq) );
    shd_file_v1.theta = std::move( std::make_unique<double[]>(shd_file_v1.Ntheta) );
    shd_file_v1.tx_depths = std::move( std::make_unique<float[]>(shd_file_v1.Nsd) );
    shd_file_v1.rx_depths = std::move( std::make_unique<float[]>(shd_file_v1.Nrd) );
    shd_file_v1.rx_ranges = std::move( std::make_unique<double[]>(shd_file_v1.Nrr) );
    shd_file_v1.press_values = std::move( std::make_unique< std::complex<double>[] >(shd_file_v1.Nfreq * shd_file_v1.Ntheta * shd_file_v1.Nsd * shd_file_v1.Nrx_per_range * shd_file_v1.Nrr) );

    file_reader.seekg(3*4*shd_file_v1.record_length, std::ios_base::beg); //reposition to end of record 3
    file_reader.read(reinterpret_cast<char*>(shd_file_v1.frequencies.get()),shd_file_v1.Nfreq*sizeof(double));

    file_reader.seekg(4*4*shd_file_v1.record_length, std::ios_base::beg); //reposition to end of record 4
    file_reader.read(reinterpret_cast<char*>(shd_file_v1.theta.get()),shd_file_v1.Ntheta*sizeof(double));

    file_reader.seekg(7*4*shd_file_v1.record_length, std::ios_base::beg); //reposition to end of record 7
    file_reader.read(reinterpret_cast<char*>(shd_file_v1.tx_depths.get()),shd_file_v1.Nsd*sizeof(float));

    file_reader.seekg(8*4*shd_file_v1.record_length, std::ios_base::beg); //reposition to end of record 8
    file_reader.read(reinterpret_cast<char*>(shd_file_v1.rx_depths.get()),shd_file_v1.Nrd*sizeof(float));

    file_reader.seekg(9*4*shd_file_v1.record_length, std::ios_base::beg); //reposition to end of record 9
    file_reader.read(reinterpret_cast<char*>(shd_file_v1.rx_ranges.get()),shd_file_v1.Nrr*sizeof(double));

    if (woss_ref.usingDebug()) {
      for (int i = 0; i < shd_file_v1.Nfreq; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() NFreq(" << i << ") = " 
        << shd_file_v1.frequencies[i] << std::endl;
      }

      for (int i = 0; i < shd_file_v1.Ntheta; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Ntheta(" << i << ") = " << shd_file_v1.theta[i] << std::endl;
      }

      for (int i = 0; i < shd_file_v1.Nsd; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Nsd(" << i << ") = " << shd_file_v1.tx_depths[i] << std::endl;
      }

      for (int i = 0; i < shd_file_v1.Nrd; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Nrd(" << i << ") = " << shd_file_v1.rx_depths[i] << std::endl;
      }

      for (int i = 0; i < shd_file_v1.Nrr; i++) {
        std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdHeader() Nrr(" << i << ") = " << shd_file_v1.rx_ranges[i] << std::endl;
      }
    }
  }

  file_reader.close();

  shd_header_collected = true;

  return shd_header_collected;
}


bool ShdResReader::getShdFile()
{
  file_reader.open(file_name.c_str() , std::ios::binary|std::ios::in);
  
  if(!file_reader) 
    return false;

  const BellhopWoss& bwoss_ref = dynamic_cast<const BellhopWoss&>(woss_ref);

 if (woss_ref.usingDebug())
    std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdFile() syntax " 
              << (int)bwoss_ref.getBellhopShdSyntax() << std::endl;

  if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_0) {
    auto press = std::make_unique<float[]>(2*shd_file.Nrr);

    for (int itheta = 0; itheta < shd_file.Ntheta; itheta++) {
      for (int isd = 0; isd < shd_file.Nsd; isd++) {
        if (woss_ref.usingDebug()) 
          std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdFile() Reading data for source " << isd << " of " 
                    << shd_file.Nsd << std::endl;

        for (int ird = 0; ird < shd_file.Nrd; ird++) {

          int recnum = itheta * shd_file.Nsd * shd_file.Nrx_per_range + isd * shd_file.Nrx_per_range + ird;

          recnum += 7;

          file_reader.seekg( recnum * 4 * shd_file.record_length, std::ios_base::beg ); //Move to end of previous record
          if ( !file_reader.good()) {
            std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdFile() Seek to specified record failed in " 
                      << file_name << std::endl;
            exit(1);
          }
          file_reader.read(reinterpret_cast<char*>(press.get()), 2*shd_file.Nrr*sizeof(float));

          for (int i = 0; i < 2*shd_file.Nrr; i += 2 ) {
            int press_index = itheta * shd_file.Nsd * shd_file.Nrx_per_range * shd_file.Nrr + isd * shd_file.Nrx_per_range * shd_file.Nrr + ird * shd_file.Nrr + (i/2);

            double real_part = press[i];
            double imag_part = press[i+1];

            if ( !std::isnan(real_part) && !std::isnan(imag_part) && !std::isinf(real_part) && !std::isinf(imag_part) ) {

              shd_file.press_values[press_index] += std::complex<double>(real_part, imag_part) ;

              if (woss_ref.usingDebug()) 
                std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdFile() tx_depth = " 
                          << shd_file.tx_depths[isd] 
                          << "; rx depth = " << shd_file.rx_depths[ird] << "; rx range = " << shd_file.rx_ranges[(i/2)] 
                          << "; pressure = " << shd_file.press_values[press_index] << "; tx loss db = " 
                          << Pressure::getTxLossDb( std::complex<double>( real_part, imag_part ) ) << std::endl;
            }
            else {
              shd_file.press_values[press_index] += std::complex<double>( 0.0, 0.0 ) ;
            }
          }
        }
      }
    }
  }
  else if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1) {
    auto press = std::make_unique<float[]>(2*shd_file_v1.Nrr);

    for (int ifreq = 0; ifreq < shd_file_v1.Nfreq; ifreq++) {
      for (int itheta = 0; itheta < shd_file_v1.Ntheta; itheta++) {
        for (int isd = 0; isd < shd_file_v1.Nsd; isd++) {
          if (woss_ref.usingDebug()) 
            std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdFile() Reading data: f = "
                      << ifreq << "; th = " << itheta << "; sd = " << isd << std::endl;

          for (int ird = 0; ird < shd_file_v1.Nrd; ird++) {

            int recnum = 10 + ifreq * shd_file_v1.Ntheta * shd_file_v1.Nsd * shd_file_v1.Nrx_per_range 
                            + itheta * shd_file_v1.Nsd * shd_file_v1.Nrx_per_range 
                            + isd * shd_file_v1.Nrx_per_range 
                            + ird;

            file_reader.seekg( recnum * 4 * shd_file_v1.record_length, std::ios_base::beg ); //Move to end of previous record
            if ( !file_reader.good()) {
              std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getShdFile() Seek to specified record failed in " 
                        << file_name << std::endl;
              exit(1);
            }
            file_reader.read(reinterpret_cast<char*>(press.get()), 2*shd_file_v1.Nrr*sizeof(float));

            for (int i = 0; i < 2*shd_file_v1.Nrr; i += 2 ) {
              int press_index = ifreq * shd_file_v1.Ntheta * shd_file_v1.Nsd * shd_file_v1.Nrx_per_range * shd_file_v1.Nrr
                              + itheta * shd_file_v1.Nsd * shd_file_v1.Nrx_per_range * shd_file_v1.Nrr 
                              + isd * shd_file_v1.Nrx_per_range * shd_file_v1.Nrr + ird * shd_file_v1.Nrr 
                              + (i/2);

              double real_part = press[i];
              double imag_part = press[i+1];

              if ( !std::isnan(real_part) && !std::isnan(imag_part) && !std::isinf(real_part) && !std::isinf(imag_part) ) {
                shd_file_v1.press_values[press_index] += std::complex<double>(real_part, imag_part) ;

                if (woss_ref.usingDebug()) 
                  std::cout << "ShdResReader(" << woss_ref.getWossId() 
                            << ")::getShdFile() tx_depth = " << shd_file_v1.tx_depths[isd] 
                            << "; rx depth = " << shd_file_v1.rx_depths[ird] << "; rx range = " << shd_file_v1.rx_ranges[(i/2)] 
                            << "; pressure = " << shd_file_v1.press_values[press_index] << "; tx loss db = " 
                            << Pressure::getTxLossDb( std::complex<double>( real_part, imag_part ) ) << std::endl;
              }
              else {
                shd_file_v1.press_values[press_index] += std::complex<double>( 0.0, 0.0 ) ;
              }
            }
          }
        }
      }
    }
  }

  file_reader.close();

  shd_file_collected = true;
  return shd_file_collected;
}


std::unique_ptr<Pressure> ShdResReader::readAvgPressure(double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if (!shd_file_collected) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  if ( is_3d_mode ) {
    // Bellhop 3D mode: average of the per-theta box-average Pressure over all theta in the map
    std::complex<double> sum_press( 0.0, 0.0 );
    double cnt = 0.0;
    for ( int itheta = 0; itheta < shd_file_v1.Ntheta; itheta++ ) {
      sum_press += readMapAvgPressure( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range, shd_file_v1.theta[itheta] );
      cnt += 1.0;
    }
    return( cnt > 0.0 ? SDefHandler::instance().createPressure(sum_press / cnt) : SDefHandler::instance().createPressure( Pressure::createNotValid() ) );
  }
  return( SDefHandler::instance().createPressure( readMapAvgPressure(frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range ) ) ) ;
}


std::unique_ptr<TimeArr> ShdResReader::readAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if (!shd_file_collected) 
    return SDefHandler::instance().createTimeArr( Pressure::createNotValid() );

  return SDefHandler::instance().createTimeArr( *readAvgPressure( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range ) );
}


std::unique_ptr<Pressure> ShdResReader::readPressure(double frequency, double tx_depth, double rx_depth, double rx_range ) const {
  if (!shd_file_collected) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  if ( is_3d_mode ) {
    // Bellhop 3D mode: average of the per-theta Pressure over all theta in the map
    std::complex<double> sum_press( 0.0, 0.0 );
    double cnt = 0.0;
    for ( int itheta = 0; itheta < shd_file_v1.Ntheta; itheta++ ) {
      sum_press += accessMap( frequency, tx_depth, rx_depth, rx_range, shd_file_v1.theta[itheta] );
      cnt += 1.0;
    }
    return( cnt > 0.0 ? SDefHandler::instance().createPressure(sum_press / cnt) : SDefHandler::instance().createPressure( Pressure::createNotValid() ) );
  }
  return( SDefHandler::instance().createPressure( accessMap(frequency, tx_depth, rx_depth, rx_range) ) );
}


std::unique_ptr<TimeArr> ShdResReader::readTimeArr(double frequency, double tx_depth, double rx_depth, double rx_range ) const {
  if (!shd_file_collected )
    return SDefHandler::instance().createTimeArr( Pressure::createNotValid() );

  if ( is_3d_mode ) {
    // Bellhop 3D mode: average of the per-theta Pressure over all theta, then built into a TimeArr
    std::complex<double> sum_press( 0.0, 0.0 );
    double cnt = 0.0;
    for ( int itheta = 0; itheta < shd_file_v1.Ntheta; itheta++ ) {
      sum_press += accessMap( frequency, tx_depth, rx_depth, rx_range, shd_file_v1.theta[itheta] );
      cnt += 1.0;
    }
    return( SDefHandler::instance().createTimeArr( cnt > 0.0 ? sum_press / cnt : Pressure::createNotValid() ) );
  }
  return( SDefHandler::instance().createTimeArr( accessMap(frequency, tx_depth, rx_depth, rx_range) ) );
}


std::unique_ptr<TimeArr> ShdResReader::readTimeArr( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  if ( !shd_file_collected ) 
    return SDefHandler::instance().createTimeArr( TimeArr::createNotValid() );
  
  if ( !is_3d_mode ) 
    return SDefHandler::instance().createTimeArr( TimeArr::createNotValid() );
  
  return( SDefHandler::instance().createTimeArr( accessMap( frequency, tx_depth, rx_depth, rx_range, theta ) ) ); 
}


std::unique_ptr<Pressure> ShdResReader::readPressure( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  if ( !shd_file_collected ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  if ( !is_3d_mode ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  return( SDefHandler::instance().createPressure( accessMap( frequency, tx_depth, rx_depth, rx_range, theta ) ) );
}


std::unique_ptr<Pressure> ShdResReader::readAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( !shd_file_collected ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  if ( !is_3d_mode ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  return( SDefHandler::instance().createPressure( readMapAvgPressure( frequency, tx_depth, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range, theta ) ) );
}


std::complex<double> ShdResReader::accessMap(double frequency, double tx_depth, double rx_depth, double rx_range, double theta ) const {
  const BellhopWoss& bwoss_ref = dynamic_cast<const BellhopWoss&>(woss_ref);

  if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_0) {
    return( shd_file.press_values[ shd_file.getPressureIndex( tx_depth, rx_depth, rx_range, theta ) ] ); 
  }
  else if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1) {
    return( shd_file_v1.press_values[ shd_file_v1.getPressureIndex( frequency, tx_depth, rx_depth, rx_range, theta ) ] ); 
  }
  else {
    std::cerr << "ShdResReader(" << woss_ref.getWossId() << ")::accessMap() unkown Shd syntax " << std::endl;
    exit(1);
  }
}


std::complex<double> ShdResReader::readMapAvgPressure(double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range, double theta ) {
  if ( ( last_tx_depth == tx_depth ) && ( last_start_rx_depth == start_rx_depth ) && ( last_start_rx_range == start_rx_range ) 
   &&  ( last_end_rx_depth == end_rx_depth ) && ( last_end_rx_range == end_rx_range ) && ( last_theta == theta ) ) {
     return last_ret_value;
  } 
  else {
    const BellhopWoss& bwoss_ref = dynamic_cast<const BellhopWoss&>(woss_ref);

    std::complex<double> sum_press ( 0.0 , 0.0 );
    double sum_cnt = 0;

    int start_index;
    int end_index;

    if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_0) {
      start_index = shd_file.getPressureIndex( tx_depth, start_rx_depth, start_rx_range, theta );
      end_index = shd_file.getPressureIndex( tx_depth, end_rx_depth, end_rx_range, theta );

      for ( int i = start_index; i <= end_index; i++ ) {
        sum_press += shd_file.press_values[i];
        sum_cnt++;
      }
    }
    else if (bwoss_ref.getBellhopShdSyntax() == woss::BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_SYNTAX_1) {
      start_index = shd_file_v1.getPressureIndex( frequency, tx_depth, start_rx_depth, start_rx_range, theta );
      end_index = shd_file_v1.getPressureIndex( frequency, tx_depth, end_rx_depth, end_rx_range, theta );

      for ( int i = start_index; i <= end_index; i++ ) {
        sum_press += shd_file_v1.press_values[i];
        sum_cnt++;
      }
    }
    else {
      std::cerr << "ShdResReader(" << woss_ref.getWossId() << ")::accessMap() unkown Shd syntax " << std::endl;
      exit(1);
    }

    last_tx_depth = tx_depth;
    last_start_rx_range = start_rx_range;
    last_end_rx_range = end_rx_range;
    last_start_rx_depth = start_rx_depth;
    last_end_rx_depth = end_rx_depth;
    last_theta = theta;

    if (woss_ref.usingDebug()) 
      std::cout << "ShdResReader(" << woss_ref.getWossId() << ")::getMapAvgPressure() sd = " << tx_depth 
                << "; rd_s = " << start_rx_depth << "; rd_e = " << end_rx_depth << "; rr_s = " << start_rx_range << "; rr_e = " << end_rx_range  
                << "; final tx loss avg = " << sum_press / sum_cnt << std::endl;

    last_ret_value = sum_press / sum_cnt;

    return(last_ret_value);
  }
}


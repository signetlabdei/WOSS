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
 * @file   ac-toolbox-arr-bin-reader.cpp
 * @author Federico Guerra
 *
 * @brief Provides the implementation of woss::ArrBinResReader class
 *
 * Provides the implementation of the woss::ArrBinResReader class
 */


#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <cstdlib>
#include <definitions-handler.h>
#include "ac-toolbox-arr-bin-reader.h"
#include "bellhop-woss.h"

static constexpr inline double ARR_BIN_RES_NOT_SET = (-4000.0);


using namespace woss;


ArrBinResReader::ArrBinResReader( const Woss& woss )
: ResReader(woss),
   arr_file_3d(),
   is_3d_mode(false),
   arr_bin_header_collected(false),
   arr_bin_file_collected(false),
   file_reader(),
   skip_header(0),
   arr_file(),
   last_tx_depth(ARR_BIN_RES_NOT_SET),
   last_start_rx_depth(ARR_BIN_RES_NOT_SET),
   last_start_rx_range(ARR_BIN_RES_NOT_SET),
   last_end_rx_depth(ARR_BIN_RES_NOT_SET),
   last_end_rx_range(ARR_BIN_RES_NOT_SET),
   last_ret_value(Pressure::createNotValid()),
   last_3d_theta(ARR_BIN_RES_NOT_SET),
   last_3d_tx_depth(ARR_BIN_RES_NOT_SET),
   last_3d_start_rx_depth(ARR_BIN_RES_NOT_SET),
   last_3d_start_rx_range(ARR_BIN_RES_NOT_SET),
   last_3d_end_rx_depth(ARR_BIN_RES_NOT_SET),
   last_3d_end_rx_range(ARR_BIN_RES_NOT_SET),
   last_3d_ret_value(Pressure::createNotValid())
{

}


bool ArrBinResReader::initialize() {
  if ( file_name.size() == 0 )
  {
    if (woss_ref.usingDebug()) {
      std::cout << "ArrBinResReader(" << woss_ref.getWossId()
                << ")::initialize() ERROR, file_name " << file_name 
                << " size == 0" << std::endl;
    }
    assert(false);
    return false;
  }

  return( getArrBinHeader() && getArrBinFile() );
}


bool ArrBinResReader::getArrBinHeader() {
  if (arr_bin_header_collected == true) 
    return true;

  file_reader.open(file_name.c_str() , std::ios::binary|std::ios::in);
  if(!file_reader) {
      if (woss_ref.usingDebug()) 
        std::cout << "ArrBinResReader(" << woss_ref.getWossId()
                  << ")::getArrBinHeader() WARNING, can't open " << file_name << std::endl;
      return false;
  }

  std::cout.precision(WOSS_DECIMAL_PRECISION);

  const BellhopWoss* bwoss_ptr = dynamic_cast<const BellhopWoss*>( &woss_ref );

  if ( bwoss_ptr == nullptr ) {
    std::cerr << "ArrBinResReader::getArrBinHeader() the woss reference is not a woss::BellhopWoss; aborting" << std::endl;
    return false;
  }

  const BellhopWoss& bwoss_ref = *bwoss_ptr;

  if (woss_ref.usingDebug())
    std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinHeader() syntax = "
              << (int) bwoss_ref.getBellhopArrSyntax() << std::endl;

  file_reader.seekg(4, std::ios_base::beg);

  if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2)
  {
    char sim_type[4] = {0}; // '2D' or '3D'
    file_reader.read(sim_type, 4);

    if (woss_ref.usingDebug())
      std::cout << "ArrBinResReader(" << woss_ref.getWossId()
                << ")::getArrBinHeader() sim_type = " << sim_type << std::endl;

    file_reader.ignore(8); // std::ios_base::beg;

    if(strncmp(sim_type, "'2D'", sizeof(sim_type)) == 0)
    {
      file_reader.read(reinterpret_cast<char*>(&arr_file.frequency),sizeof(float));
      file_reader.ignore(8);
  
      //Read in num sources and source depths
      file_reader.read(reinterpret_cast<char*>(&arr_file.Nsd),sizeof(int32_t));
      arr_file.tx_depths = std::move( std::make_unique< float[] >(arr_file.Nsd) );
      file_reader.read( reinterpret_cast<char*>(arr_file.tx_depths.get()), arr_file.Nsd * sizeof(float) );

      file_reader.ignore(8);
      //Read in num receivers depths and receiver depths
      file_reader.read(reinterpret_cast<char*>(&arr_file.Nrd),sizeof(int32_t));
      arr_file.rx_depths = std::move( std::make_unique< float[] >(arr_file.Nrd) );
      file_reader.read( reinterpret_cast<char*>(arr_file.rx_depths.get()), arr_file.Nrd * sizeof(float) );
      file_reader.ignore(8);

      //Read in num receivers ranges and receiver ranges
      file_reader.read(reinterpret_cast<char*>(&arr_file.Nrr),sizeof(int32_t));
      arr_file.rx_ranges = std::move( std::make_unique< double[] >(arr_file.Nrr) );
      file_reader.read( reinterpret_cast<char*>(arr_file.rx_ranges.get()), arr_file.Nrr * sizeof(double) );
    }
    else {
      // Bellhop 3D mode ARR file: detect from the header and read the 3D-specific fields.
      is_3d_mode = true;

      // freq (float32).
      file_reader.read(reinterpret_cast<char*>(&arr_file_3d.frequency),sizeof(float));
      file_reader.ignore(8);   /* skip end-marker of '3D' record + start-marker of freq record */

      // Source Cartesian x positions (Bellhop 3D writes NSx + Sx[]): read and discarded.
      int32_t NSx = 0;
      file_reader.read(reinterpret_cast<char*>(&NSx),sizeof(int32_t));
      {
        auto NSx_tmp = std::make_unique< double[]>(NSx);
        file_reader.read( reinterpret_cast<char*>(NSx_tmp.get()), NSx * sizeof(double) );
      }
      file_reader.ignore(8);   /* before NSy record */

      // Source Cartesian y positions (Bellhop 3D writes NSy + Sy[]): read and discarded.
      int32_t NSy = 0;
      file_reader.read(reinterpret_cast<char*>(&NSy),sizeof(int32_t));
      {
        auto NSy_tmp = std::make_unique< double[]>(NSy);
        file_reader.read( reinterpret_cast<char*>(NSy_tmp.get()), NSy * sizeof(double) );
      }
      file_reader.ignore(8);   /* before NSz record */

      // Source depth (Bellhop 3D writes NSz + Sz[]): maps to Nsd / tx_depths.
      int32_t NSz = 0;
      file_reader.read(reinterpret_cast<char*>(&NSz),sizeof(int32_t));
      arr_file_3d.Nsd = NSz;
      arr_file_3d.tx_depths = std::move( std::make_unique< float[] >(NSz) );
      file_reader.read( reinterpret_cast<char*>(arr_file_3d.tx_depths.get()), NSz * sizeof(float) );
      file_reader.ignore(8);   /* before NRz record */

      // Receiver depths (Bellhop 3D writes NRz + Rz[]): maps to Nrd / rx_depths.
      int32_t NRz = 0;
      file_reader.read(reinterpret_cast<char*>(&NRz),sizeof(int32_t));
      arr_file_3d.Nrd = NRz;
      arr_file_3d.rx_depths = std::move( std::make_unique< float[] >(NRz) );
      file_reader.read( reinterpret_cast<char*>(arr_file_3d.rx_depths.get()), NRz * sizeof(float) );
      file_reader.ignore(8);   /* before NRr record */

      // Receiver ranges (Bellhop 3D writes NRr + Rr[]): maps to Nrr / rx_ranges.
      int32_t NRr = 0;
      file_reader.read(reinterpret_cast<char*>(&NRr),sizeof(int32_t));
      arr_file_3d.Nrr = NRr;
      arr_file_3d.rx_ranges = std::move( std::make_unique< double[] >(NRr) );
      file_reader.read( reinterpret_cast<char*>(arr_file_3d.rx_ranges.get()), NRr * sizeof(double) );
      file_reader.ignore(8);   /* before Ntheta record */

      // Bearing angles (Bellhop 3D writes Ntheta + theta[]): read as float64, stored as float64.
      int32_t Ntheta = 0;
      file_reader.read(reinterpret_cast<char*>(&Ntheta),sizeof(int32_t));
      arr_file_3d.Ntheta = Ntheta;
      arr_file_3d.theta = std::move( std::make_unique< double[] >(Ntheta) );
      file_reader.read( reinterpret_cast<char*>(arr_file_3d.theta.get()), Ntheta * sizeof(double) );

      // Skip the trailing record marker so skip_header points at the arrival-data section.
      file_reader.seekg(8, std::ios_base::cur);

      if (woss_ref.usingDebug())
        std::cout << "ArrBinResReader(" << woss_ref.getWossId()
                  << ")::getArrBinHeader() 3D: Nsd=" << arr_file_3d.Nsd
                  << "; Ntheta=" << arr_file_3d.Ntheta << "; Nrd=" << arr_file_3d.Nrd
                  << "; Nrr=" << arr_file_3d.Nrr << " [m]" << std::endl;

      arr_file_3d.arr_values = SDefHandler::instance().createTimeArrArray( arr_file_3d.Nsd * arr_file_3d.Ntheta * arr_file_3d.Nrd * arr_file_3d.Nrr );

      skip_header = file_reader.tellg();
      file_reader.close();

      arr_bin_header_collected = true;
      return arr_bin_header_collected;
    }
  }
  else
  {
    file_reader.read(reinterpret_cast<char*>(&arr_file.Nsd),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&arr_file.Nrd),sizeof(int32_t));
    file_reader.read(reinterpret_cast<char*>(&arr_file.Nrr),sizeof(int32_t));

    arr_file.tx_depths = std::move( std::make_unique< float[] >(arr_file.Nsd) );
    arr_file.rx_depths = std::move( std::make_unique< float[] >(arr_file.Nrd) );
    arr_file.rx_ranges = std::move( std::make_unique< double[] >(arr_file.Nrr) );

    file_reader.seekg(8, std::ios_base::cur);
    file_reader.read( reinterpret_cast<char*>(arr_file.tx_depths.get()), arr_file.Nsd * sizeof(float) );

    file_reader.seekg(8, std::ios_base::cur);
    file_reader.read( reinterpret_cast<char*>(arr_file.rx_depths.get()), arr_file.Nrd * sizeof(float) );

    file_reader.seekg(8, std::ios_base::cur);
    {
      auto rx_ranges_tmp = std::make_unique< float[] >(arr_file.Nrr);
      file_reader.read( reinterpret_cast<char*>(rx_ranges_tmp.get()), arr_file.Nrr * sizeof(float) );
      for (int i = 0; i < arr_file.Nrr; i++) {
        arr_file.rx_ranges[i] = (double)rx_ranges_tmp[i];
      }
    }
  }

  if (woss_ref.usingDebug())
    std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinHeader() freq = " << arr_file.frequency << "; Nsd = " << arr_file.Nsd << "; Nrd = "
              << arr_file.Nrd << "; Nrr = " << arr_file.Nrr << std::endl;

  file_reader.seekg(8, std::ios_base::cur);

  if (woss_ref.usingDebug()) {
    for (int i = 0; i < arr_file.Nsd; i++) {
      std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinHeader() Nsd(" << i << ") = " << arr_file.tx_depths[i] << std::endl;
    }

    for (int i = 0; i < arr_file.Nrd; i++) {
      std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinHeader() Nrd(" << i << ") = " << arr_file.rx_depths[i] << std::endl;
    }

    for (int i = 0; i < arr_file.Nrr; i++) {
      std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinHeader() Nrr(" << i << ") = " << arr_file.rx_ranges[i] << std::endl;
    }
  }

  arr_file.arr_values = SDefHandler::instance().createTimeArrArray(arr_file.Nsd * arr_file.Nrd * arr_file.Nrr);

  skip_header = file_reader.tellg();
  file_reader.close();

  arr_bin_header_collected = true;
  return arr_bin_header_collected;
}


bool ArrBinResReader::getArrBinFile() {
  if ( !arr_bin_header_collected ) 
    return false;

  assert(skip_header > 0);

  if (woss_ref.usingDebug())
      std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() skip_header = "
                << skip_header << std::endl;

  file_reader.open(file_name.c_str() , std::ios::binary|std::ios::in);
  file_reader.seekg(skip_header);

  const BellhopWoss* bwoss_ptr = dynamic_cast<const BellhopWoss*>( &woss_ref );

  if ( bwoss_ptr == nullptr ) {
    std::cerr << "ArrBinResReader::getArrBinFile() the woss reference is not a woss::BellhopWoss; aborting" << std::endl;
    return false;
  }

  const BellhopWoss& bwoss_ref = *bwoss_ptr;

  if ( is_3d_mode ) {
    // Bellhop 3D binary .arr layout: one max-arrivals int, then per (theta, rx_depth, rx_range)
    // a per-cell arrival count followed by 10 REALs per arrival
    // (A, Phase, delay, delay_imag, SrcDecl, SrcAzim, RcvrDecl, RcvrAzim, NTopBnc, NBotBnc).
    for (int isd = 0; isd < arr_file_3d.Nsd ; isd++) {
      int32_t max_arrivals;

      file_reader.read( reinterpret_cast<char*>(&max_arrivals) , sizeof(int32_t));
      file_reader.seekg(8, std::ios_base::cur);

      if (woss_ref.usingDebug())
        std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() Reading 3D data, source "
                  << isd << " of " << arr_file_3d.Nsd << "; max arrivals = " << max_arrivals << std::endl;

      for (int itheta = 0; itheta < arr_file_3d.Ntheta ; itheta++) {
        for (int ird = 0; ird < arr_file_3d.Nrd ; ird++) {
          for (int irr = 0; irr < arr_file_3d.Nrr ; irr++) {
            int32_t curr_arrivals;

            file_reader.read( reinterpret_cast<char*>(&curr_arrivals) , sizeof(int32_t));
            file_reader.seekg(8, std::ios_base::cur);

            if (woss_ref.usingDebug())
              std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() 3D curr_arrivals = "
                        << curr_arrivals << std::endl;

            if (curr_arrivals > 0) {
              float curr_amplitude;
              float curr_phase;
              float curr_delay;
              float curr_delay_imag;
              float curr_src_decl;
              float curr_src_azim;
              float curr_rx_decl;
              float curr_rx_azim;
              float curr_top_bounces;
              float curr_bottom_bounces;

              for (int i = 0; i < curr_arrivals; i++) {
                // Bellhop 3D writes exactly 10 REALs per arrival (A, Phase, delay, AIMAG,
                // SrcDecl, SrcAzim, RcvrDecl, RcvrAzim, NTopBnc, NBotBnc), 40 B total.
                // The two 4B record-length markers wrapping this record are consumed by the
                // preceding seekg(8) (cell count) and this one, so the cursor lands on the
                // next record's data -- mirroring the 2D SYNTAX_2 path below.
                file_reader.read( reinterpret_cast<char*>(&curr_amplitude), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_phase), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_delay), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_delay_imag), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_src_decl), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_src_azim), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_rx_decl), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_rx_azim), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_top_bounces), sizeof(float) );
                file_reader.read( reinterpret_cast<char*>(&curr_bottom_bounces), sizeof(float) );
                file_reader.seekg(2*sizeof(float), std::ios_base::cur);

                if ( woss_ref.usingDebug() ) {
                  assert(!std::isnan(curr_amplitude)); assert(!std::isinf(curr_amplitude));
                  assert(!std::isnan(curr_phase));      assert(!std::isinf(curr_phase));
                  assert(!std::isnan(curr_delay));      assert(!std::isinf(curr_delay));
                  assert(!std::isnan(curr_delay_imag)); assert(!std::isinf(curr_delay_imag));
                }

                // GLITCH RECOVERY FROM VERTICAL CHANNEL SIMULATIONS ( HORIZ RANGE == 0, ONLY VERTICAL DEPTH )
                if ( curr_delay <= 0.0 || arr_file_3d.rx_ranges[irr] <= 0.0 )
                  curr_delay = ( std::abs( arr_file_3d.rx_depths[ird] - arr_file_3d.tx_depths[isd] ) ) / 1500.0;
                if ( curr_delay <= 0.0 ) {
                  curr_delay = std::abs( curr_delay );
                }

                double exp_term = curr_amplitude * std::exp( 2.0 * M_PI * arr_file_3d.frequency * curr_delay_imag );
                // Exact inverse of Bellhop ApplyContribution mode-C integration
                double phase_term = 2.0 * M_PI * arr_file_3d.frequency * curr_delay - curr_phase * M_PI / 180.0;
                std::unique_ptr<Pressure> curr_pressure_ptr = SDefHandler::instance().createPressure(
                  exp_term * cos( phase_term ),
                  -exp_term * sin( phase_term ) );

                int curr_index = ((isd * arr_file_3d.Ntheta + itheta) * arr_file_3d.Nrd + ird) * arr_file_3d.Nrr + irr;
                arr_file_3d.arr_values[curr_index].sumValue( curr_delay, *curr_pressure_ptr );

                if ( woss_ref.usingDebug() ) {
                  std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() 3D arrival " << i << " (theta=" << itheta << ")" << std::endl;
                }

                curr_pressure_ptr.reset();
              }
            }
            else {
              int curr_index = ((isd * arr_file_3d.Ntheta + itheta) * arr_file_3d.Nrd + ird) * arr_file_3d.Nrr + irr;
              arr_file_3d.arr_values[curr_index].sumValue( 0.0 , *(SDefHandler::instance().createPressure( 0.0, 0.0 )) ) ;

              if ( woss_ref.usingDebug() )
                std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() 3D: no arrivals, inserted zero value" << std::endl;
            }
          }
        }
      }
    }
    file_reader.close();

    arr_bin_file_collected = true;
    return arr_bin_file_collected;
  }

  for (int isd = 0; isd < arr_file.Nsd ; isd++) {
    int32_t max_arrivals;

    file_reader.read( reinterpret_cast<char*>(&max_arrivals) , sizeof(int32_t));
    file_reader.seekg(8, std::ios_base::cur);

    if (woss_ref.usingDebug())
      std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() Reading data for source "
                << isd << " of " << arr_file.Nsd << "; max arrivals = " << max_arrivals << std::endl;

    for (int ird = 0; ird < arr_file.Nrd; ird++) {
      for (int irr = 0; irr < arr_file.Nrr; irr++ ) {
        int32_t curr_arrivals;

        file_reader.read( reinterpret_cast<char*>(&curr_arrivals) , sizeof(int32_t));
        file_reader.seekg(8, std::ios_base::cur);

        if ( woss_ref.usingDebug() )
          std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() curr_arrivals = "
                    << curr_arrivals << std::endl;

        if (curr_arrivals > 0) {
          float curr_amplitude;
          float curr_phase;
          float curr_delay;
          float curr_delay_imag;
          float curr_src_angle;
          float curr_rx_angle;
          float curr_top_bounces;
          float curr_bottom_bounces;

          for (int i = 0; i < curr_arrivals; i++) {
            file_reader.read( reinterpret_cast<char*>(&curr_amplitude), sizeof(float) );
            file_reader.read( reinterpret_cast<char*>(&curr_phase), sizeof(float) );
            file_reader.read( reinterpret_cast<char*>(&curr_delay), sizeof(float) );
            if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 ||
                bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2) {
              file_reader.read( reinterpret_cast<char*>(&curr_delay_imag), sizeof(float) );
            }
            file_reader.read( reinterpret_cast<char*>(&curr_src_angle), sizeof(float) );
            file_reader.read( reinterpret_cast<char*>(&curr_rx_angle), sizeof(float) );
            file_reader.read( reinterpret_cast<char*>(&curr_top_bounces), sizeof(float) );
            file_reader.read( reinterpret_cast<char*>(&curr_bottom_bounces), sizeof(float) );
            file_reader.seekg(2*sizeof(float), std::ios_base::cur);

            assert(curr_amplitude >= 0.0);

            if ( woss_ref.usingDebug() ) {
              assert(!std::isnan(curr_amplitude));      assert(!std::isinf(curr_amplitude));
              assert(!std::isnan(curr_phase));          assert(!std::isinf(curr_phase));
              assert(!std::isnan(curr_delay));          assert(!std::isinf(curr_delay));       //assert(curr_delay >= 0.0);
              if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 
                || bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2) {
                assert(!std::isnan(curr_delay_imag));   assert(!std::isinf(curr_delay_imag));  //assert(curr_delay_imag >= 0.0);
              }
              assert(!std::isnan(curr_src_angle));      assert(!std::isinf(curr_src_angle));
              assert(!std::isnan(curr_rx_angle));       assert(!std::isinf(curr_rx_angle));
              assert(!std::isnan(curr_top_bounces));    assert(!std::isinf(curr_top_bounces)); assert(curr_top_bounces >= 0.0);
              assert(!std::isnan(curr_bottom_bounces)); assert(!std::isinf(curr_top_bounces)); assert(curr_top_bounces >= 0.0);
            }

            // GLITCH RECOVERY FROM VERTICAL CHANNEL SIMULATIONS ( HORIZ RANGE == 0, ONLY VERTICAL DEPTH )
            if ( curr_delay <= 0.0 || arr_file.rx_ranges[irr] <= 0.0 ) {
              curr_delay = ( std::abs( arr_file.rx_depths[ird] - arr_file.tx_depths[isd] ) ) / 1500.0;
            }
            if ( curr_delay <= 0.0 ) {
              curr_delay = std::abs( curr_delay );
            }

            std::unique_ptr<Pressure> curr_pressure_ptr = nullptr;

            if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_0) {
              // Legacy pre-2016 syntax: reconstruction convention not verifiable against current Bellhop (kept as-is)
              curr_pressure_ptr = SDefHandler::instance().createPressure( (curr_amplitude * cos(2.0 * M_PI * arr_file.frequency + curr_phase * M_PI / 180.0) ) ,
                                                                                 (curr_amplitude * sin(2.0 * M_PI * arr_file.frequency + curr_phase * M_PI / 180.0) ) );
            }
            else if (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 ||
                     bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_2) {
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
              std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() s_depth = " << arr_file.tx_depths[isd]
                        << "; rx depth = " << arr_file.rx_depths[ird] << "; rx range = " << arr_file.rx_ranges[irr]
                        << " freq = " << arr_file.frequency << "; delay = " << curr_delay
                        << "; delay_imag = " << (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 ? curr_delay_imag : 0.0)
                        << "; amplitude = " << curr_amplitude << "; phase = " << curr_phase
                        << "; exp = " << (bwoss_ref.getBellhopArrSyntax() == woss::BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_SYNTAX_1 ? std::exp(-2.0 * M_PI * arr_file.frequency * curr_delay_imag) : 1.0)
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
            std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() no arrivals, inserted zero value"
                      << std::endl;

        }
        if (woss_ref.usingDebug())
          std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getArrBinFile() chan = " 
                    << arr_file.arr_values[isd * arr_file.Nrd * arr_file.Nrr + ird * arr_file.Nrr + irr] << std::endl;
      }
    }
  }
  file_reader.close();

  arr_bin_file_collected = true;
  return arr_bin_file_collected;
}


std::unique_ptr<Pressure> ArrBinResReader::readPressure( double frequency, double tx_depth, double rx_depth, double rx_range ) const {
  return( SDefHandler::instance().createPressure( *readTimeArr( frequency, tx_depth, rx_depth, rx_range ) ) );
}


std::unique_ptr<Pressure> ArrBinResReader::readAvgPressure( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( !arr_bin_file_collected ) 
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


std::unique_ptr<TimeArr> ArrBinResReader::readAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( !arr_bin_file_collected ) 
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


std::unique_ptr<TimeArr> ArrBinResReader::readTimeArr(double frequency, double source_depth, double rx_depth, double rx_range) const {
  if ( !arr_bin_file_collected ) 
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
  return( accessMap( frequency, source_depth,rx_depth,rx_range ).clone() );
}


std::complex<double> ArrBinResReader::readMapAvgPressure(double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if (     ( last_tx_depth == tx_depth ) && ( last_start_rx_depth == start_rx_depth ) && ( last_start_rx_range == start_rx_range )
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
    std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getMapAvgPressure() sd = " << tx_depth
              << "; rd_s = " << start_rx_depth << "; rd_e = " << end_rx_depth << "; rr_s = " << start_rx_range << "; rr_e = " << end_rx_range
              << "; final tx loss avg = " << sum_press / sum_cnt << std::endl;

    last_ret_value = sum_press/sum_cnt;

    return(last_ret_value);
  }
}


std::unique_ptr<TimeArr> ArrBinResReader::readMapAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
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


std::unique_ptr<TimeArr> ArrBinResReader::readTimeArr( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  if ( !arr_bin_file_collected ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

  if ( !is_3d_mode ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );

  int curr_index = arr_file_3d.getTimeArrIndex( tx_depth, theta, rx_depth, rx_range );
  return( arr_file_3d.arr_values[curr_index].clone() );
}


std::unique_ptr<Pressure> ArrBinResReader::readPressure( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const {
  return( SDefHandler::instance().createPressure( *readTimeArr( frequency, tx_depth, theta, rx_depth, rx_range ) ) );
}


std::unique_ptr<Pressure> ArrBinResReader::readAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
  if ( !arr_bin_file_collected ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );
  
  if ( !is_3d_mode ) 
    return SDefHandler::instance().createPressure( Pressure::createNotValid() );

  return( SDefHandler::instance().createPressure( readMapAvgPressure( frequency, tx_depth, theta, start_rx_depth, start_rx_range, end_rx_depth, end_rx_range ) ) );
}


std::complex<double> ArrBinResReader::readMapAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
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
       std::cout << "ArrBinResReader(" << woss_ref.getWossId() << ")::getMapAvgPressure3D() sd = " << tx_depth
                 << "; theta = " << theta
                 << "; rd_s = " << start_rx_depth << "; rd_e = " << end_rx_depth << "; rr_s = " << start_rx_range << "; rr_e = " << end_rx_range
                 << "; final tx loss avg = " << sum_press / sum_cnt << std::endl;

     last_3d_ret_value = sum_press/sum_cnt;

     return(last_3d_ret_value);
  }
}


std::unique_ptr<TimeArr> ArrBinResReader::readMapAvgTimeArr( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) {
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



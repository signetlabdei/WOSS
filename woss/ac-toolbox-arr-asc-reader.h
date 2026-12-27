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
 * @file   ac-toolbox-arr-asc-reader.h
 * @author Federico Guerra
 * 
 * @brief Provides the interface for woss::ArrAscResReader and woss::ArrData classes
 *
 * Provides the interface for the woss::ArrAscResReader and woss::ArrData classes
 */


#ifndef AC_TOOLBOX_ARR_ASC_READER_DEFINITIONS_H
#define AC_TOOLBOX_ARR_ASC_READER_DEFINITIONS_H


#include <fstream>
#include <cstdint>
#include <memory>
#include <time-arrival-definitions.h>
#include "res-reader.h"


namespace woss {

  /**
  * @brief class for storing data of any acoustic toolbox ARR file
  *
  * class ArrData stores TimeArr values provided by any acoustic toolbox ARR file
  */
  class ArrData {

    public: 

    ArrData() = default;

    ~ArrData() = default;

    /**
    * Frequency value [Hz]
    */
    float frequency = 0.0;

    /**
    * Total number of transmitter depths
    */
    int32_t Nsd = 0;

    /**
    * Pointer to an array of transmitter depths [m]
    */
    std::unique_ptr< float[] > tx_depths = nullptr;

    /**
    * Total number of receiver depths
    */
    int32_t Nrd = 0;

    /**
    * Pointer to an array of receiver depths [m]
    */
    std::unique_ptr< float[] > rx_depths = nullptr;

    /**
    * Total number of receiver ranges
    */
    int32_t Nrr = 0;

    /**
    * Pointer to an array of receiver ranges [m] (float64: native precision of the .arr Rr record)
    */
    std::unique_ptr< double[] > rx_ranges = nullptr;

    /**
    * Pointer to an array of TimeArr values [m]
    */
    std::unique_ptr< TimeArr[] > arr_values = nullptr;

    /**
    * Initializes the struct 
    */
    void initialize() { tx_depths.reset(); rx_depths.reset(); rx_ranges.reset(); arr_values.reset();
                        Nrr = 0; Nrd = 0; Nsd = 0; frequency = 0.0; }

    /**
    * Returns the arr_values index associated to given parameters
    * @param tx_depth transmitter depth [m]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @returns valid arr_values index value
    */
    int getTimeArrIndex( double tx_depth, double rx_depth, double rx_range ) const;

    /**
    * Returns the index of given array associated to given value
    * @param value test value
    * @param array valid pointer to an array 
    * @param array_size size of passed array
    * @returns valid array index value
    * @note Technical: indexes float32-native grids (tx_depths, rx_depths; legacy SYNTAX_0 arrays); 
    *       nearest-cell quantizer (span/(size-1), midpoint ties up, clamped ends). 
    *       Float64-native grids (rx_ranges, theta) use the double overload.
    */
    int getIndex( float value, float array[], int array_size ) const;

    /**
     * Returns the index of given double array associated to given value
     * @param value test value
     * @param array valid pointer to an array
     * @param array_size size of passed array
     * @returns valid array index value
     * @note Technical: indexes float64-native grids (.arr Rr/theta, .shd v1 Rr); 
     *       same nearest-cell quantizer as the float overload. 
     *       Both overloads keep every reader quantizing each query in its array native precision 
     *       (cross-reader parity at cell boundaries).
     */
    int getIndex( double value, double array[], int array_size ) const;

  };

  /**
  * @brief class for storing data of any acoustic toolbox 3D ARR file
  *
  * class ArrData3D stores TimeArr values provided by any acoustic toolbox 3D ARR file
  * (Bellhop 3D mode with bearing angle theta dimension)
  */
  class ArrData3D {
    public:
    ArrData3D() = default;
    ~ArrData3D() = default;

    /**
    * Frequency value [Hz]
    */
    float frequency = 0.0;

    /**
    * Total number of transmitter depths
    */
    int32_t Nsd = 0;

    /**
    * Pointer to an array of transmitter depths [m]
    */
    std::unique_ptr<float[]> tx_depths = nullptr;

    /**
    * Total number of bearing angles (theta)
    */
    int32_t Ntheta = 0;

    /**
    * Pointer to an array of bearing angles [degrees] (float64: native precision of the .arr theta record)
    */
    std::unique_ptr<double[]> theta = nullptr;

    /**
    * Total number of receiver depths
    */
    int32_t Nrd = 0;

    /**
    * Pointer to an array of receiver depths [m]
    */
    std::unique_ptr<float[]> rx_depths = nullptr;

    /**
    * Total number of receiver ranges
    */
    int32_t Nrr = 0;

    /**
    * Pointer to an array of receiver ranges [m]
    */
    std::unique_ptr<double[]> rx_ranges = nullptr;

    /**
    * Pointer to an array of TimeArr values [m]
    */
    std::unique_ptr<TimeArr[]> arr_values = nullptr;

    /**
    * Initializes the struct
    */
    void initialize();

    /**
    * Returns the arr_values index associated to given parameters
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @returns valid arr_values index value
    */
    int getTimeArrIndex( double tx_depth, double theta, double rx_depth, double rx_range ) const;

    /**
    * Returns the index of given array associated to given value
    * @param value test value
    * @param array valid pointer to an array
    * @param array_size size of passed array
    * @returns valid array index value
     * @note Technical: indexes float32-native grids (tx_depths, rx_depths; legacy SYNTAX_0 arrays); 
     *       nearest-cell quantizer (span/(size-1), midpoint ties up, clamped ends). 
     *       Float64-native grids (rx_ranges, theta) use the double overload.
    */
    int getIndex( float value, float array[], int array_size ) const;

    /**
     * Returns the index of given double array associated to given value
     * @param value test value
     * @param array valid pointer to an array
     * @param array_size size of passed array
     * @returns valid array index value
     * @note Technical: indexes float64-native grids (.arr Rr/theta, .shd v1 Rr); 
     *       same nearest-cell quantizer as the float overload. 
     *       Both overloads keep every reader quantizing each query in its array native precision 
     *       (cross-reader parity at cell boundaries).
     */
    int getIndex( double value, double array[], int array_size ) const;

  };

  /**
  * @brief Class for reading and manipulating results provided by any acoustic toolbox textual ARR file
  *
  * Class ArrAscResReader stores TimeArr provided by any acoustic toolbox textual ARR file in a ArrData. It also offers
  * TimeArr manipulation and Pressure conversion methods.
  */
  class ArrAscResReader : public ResReader {

    public:

    /**
    * ArrAscResReader constructor
    * @param woss const pointer to a const Woss object
    */
    ArrAscResReader( const Woss& woss );

    virtual ~ArrAscResReader() override = default;

    /**
    * Initializes the ArrAscResReader object, reads ARR file, and stores read TimeArr values
    * @return <i>true</i> if method was successful, <i>false</i> otherwise
    **/
    virtual bool initialize() override;

    /**
    * Gets the average Pressure value in given rx range-depth box. Returned Pressure is the coherent sum of the computed 
    * average TimeArr
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a std::unique_ptr to valid woss::Pressure value; a not valid woss::Pressure if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> readAvgPressure( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) override;

    /**
    * Gets the average TimeArr value in the given rx range-depth box: delay-aligned coherent sum of
    * the per-cell TimeArrs divided by the cell count (over theta as well when in 3D mode)
    * @param frequency frequency [Hz]
    * @param tx_depth transmitter depth [m]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a std::unique_ptr to a valid TimeArr object; a not valid TimeArr if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<TimeArr> readAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) override;

    /**
    * Gets a Pressure value for given range, depths. Returned Pressure is the coherent sum of the computed 
    * TimeArr
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to valid woss::Pressure value; a not valid woss::Pressure if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> readPressure( double frequency, double tx_depth, double rx_depth, double rx_range ) const override; 

    /**
    * Gets a TimeArr value for given range, depths
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to valid woss::TimeArr value; a not valid woss::TimeArr if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<TimeArr> readTimeArr( double frequency, double tx_depth, double rx_depth, double rx_range ) const override;

    /**
    * Gets a TimeArr value for given range, depths and bearing angle theta (Bellhop 3D mode)
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to valid woss::TimeArr value; a not valid woss::TimeArr if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<TimeArr> readTimeArr( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const override;

    /**
    * Gets a Pressure value for given range, depths and bearing angle theta (Bellhop 3D mode). Returned Pressure is the coherent sum of the computed TimeArr
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param rx_depth receiver depth [m]
    * @param rx_range receiver range [m]
    * @return a std::unique_ptr to valid woss::Pressure value; a not valid woss::Pressure if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> readPressure( double frequency, double tx_depth, double theta, double rx_depth, double rx_range ) const override;

    /**
    * Gets the average Pressure value in given rx range-depth box and bearing angle theta (Bellhop 3D mode) converted from ArrData TimeArr array
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a valid Pressure value; a not valid Pressure if arr_file hasn't been read yet
    **/
    virtual std::unique_ptr<Pressure> readAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range ) override;

    protected:

    /**
    * Struct holding TimeArr data read from a Bellhop 3D mode ARR file
    */
    ArrData3D arr_file_3d;

    /**
    * Boolean true when the ARR file is a Bellhop 3D mode file (detected from the header)
    */
    bool is_3d_mode;

    /**
    * Boolean associated to the reading of ARR file header
    */
    bool arr_asc_header_collected;

    /**
    * Boolean associated to the reading of ARR file data
    */
    bool arr_asc_file_collected;

    /**
    * Input file stream 
    */
    std::ifstream file_reader;

    /**
    * Total lines to skip if ARR file header has already been read
    */
    std::streampos skip_header;

    /**
    * Struct that holds TimeArr data read from ARR file
    */
    ArrData arr_file;

    double last_tx_depth;

    double last_start_rx_depth;

    double last_start_rx_range;

    double last_end_rx_depth;

    double last_end_rx_range;

    std::complex<double> last_ret_value;

    /**
    * 3D-specific cache of the last read parameters used by readMapAvgPressure()
    */
    double last_3d_theta;

    double last_3d_tx_depth;

    double last_3d_start_rx_depth;

    double last_3d_start_rx_range;

    double last_3d_end_rx_depth;

    double last_3d_end_rx_range;

    std::complex<double> last_3d_ret_value;

    /**
    * Gets the TimeArr value from ArrData TimeArr array associated to given parameters
    * @param frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param rx_depth start receiver depth [m]
    * @param rx_range start receiver range [m]
    * @return a valid TimeArr value; a not valid TimeArr if arr_file hasn't been read yet
    **/
    const TimeArr& accessMap( double frequency, double tx_depth, double rx_depth, double rx_range ) const {
      return( (arr_file.arr_values[arr_file.getTimeArrIndex( tx_depth, rx_depth, rx_range )] ) );
    }

    /**
    * Gets the average Pressure value in given rx range-depth box converted from ArrData TimeArr array
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a valid Pressure value; a not valid Pressure if arr_file hasn't been read yet
    **/
    std::complex<double> readMapAvgPressure( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range );

    /**
    * Gets the average Pressure value in given rx range-depth box and bearing angle theta (Bellhop 3D mode) converted from ArrData3D TimeArr array, with last-value caching
    * @param frequency frequency [hZ]
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @return a std::complex<double> valid Pressure value; a not valid Pressure if arr_file hasn't been read yet
    **/
    std::complex<double> readMapAvgPressure( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range );

    /**
    * Computes the average TimeArr in the given rx range-depth box (2D)
    * @param frequency frequency [Hz] (accepted for signature symmetry with readMapAvgPressure; the ARR file holds a single frequency)
    * @param tx_depth transmitter depth [m]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @returns a std::unique_ptr to the average TimeArr; a not valid TimeArr if the box selects no cell
    **/
    std::unique_ptr<TimeArr> readMapAvgTimeArr( double frequency, double tx_depth, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range );

    /**
    * Computes the average TimeArr in the given rx range-depth box and bearing angle (3D)
    * @param frequency frequency [Hz] (accepted for signature symmetry with readMapAvgPressure; the ARR file holds a single frequency)
    * @param tx_depth transmitter depth [m]
    * @param theta bearing angle [degrees]
    * @param start_rx_depth start receiver depth [m]
    * @param start_rx_range start receiver range [m]
    * @param end_rx_depth end receiver depth [m]
    * @param end_rx_range end receiver range [m]
    * @returns a std::unique_ptr to the average TimeArr; a not valid TimeArr if the box selects no cell
    **/
    std::unique_ptr<TimeArr> readMapAvgTimeArr( double frequency, double tx_depth, double theta, double start_rx_depth, double start_rx_range, double end_rx_depth, double end_rx_range );

    /**
    * Process the ARR file header
    * @return <i>true</i> if method was successful, <i>false</i> otherwise
    **/
    bool getArrAscHeader();

    /**
    * Process the ARR file data
    * @return <i>true</i> if method was successful, <i>false</i> otherwise
    **/
    bool getArrAscFile();

  };


}

#endif /* AC_TOOLBOX_ARR_ASC_READER_DEFINITIONS_H */ 

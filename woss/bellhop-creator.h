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
 * @file   bellhop-creator.h
 * @author Federico Guerra
 * 
 * @brief Provides the interface for woss::BellhopCreator class
 *
 * Provides the interface for the woss::BellhopCreator class
 */


#ifndef WOSS_BELLHOP_CREATOR_DEFINITIONS_H
#define WOSS_BELLHOP_CREATOR_DEFINITIONS_H


#include <memory>
#include <ostream>
#include <iostream>
#include "woss-creator-container.h"
#include "woss-creator.h"
#include "bellhop-woss.h"


namespace woss {

  /**
  * @brief Bellhop min max angles
  *
  * Struct that stores Bellhop minimum and maximum ray launching angle
  **/
  struct CustomAngles {

    /**
    * Default constructor
    * @param min minimum angle [signed degrees]
    * @param max maximum angle [signed degrees]
    **/
    CustomAngles( double min = double(), double max = double() ) : min_angle(min), max_angle(max) { }

    friend std::ostream& operator<<( std::ostream& os, const CustomAngles& instance ) {
      os << "min angle = " << instance.min_angle << "; max_angle = " << instance.max_angle;
      return os;
    }

    /**
    * minimum angle [signed degrees]
    **/
    double min_angle;

    /**
    * maximum angle [signed degrees]
    **/    
    double max_angle;

  };

  /**
  * @brief class that provides correctly initialized BellhopWoss objects
  *
  * BellhopCreator implements WossCreator and provides interface for creation and initializiation of BellhopWoss object
  */
  class BellhopCreator : public WossCreator {

    public:

    /**
    * BellhopCreator default constructor
    */
    BellhopCreator();
    
    virtual ~BellhopCreator() override = default;

    /**
    * Returns a pointer to valid BellhopWoss for given parameters
    * @param tx const reference to a valid CoordZ object ( transmitter )
    * @param rx const reference to a valid CoordZ object ( receiver )
    * @param start_frequency start frequency [Hz]
    * @param end_frequency end frequency [Hz]
    * @returns a std::unique_ptr to a properly initialized woss::Woss object
    **/
    virtual std::unique_ptr<Woss> const createWoss( const CoordZ& tx, const CoordZ& rx, double start_frequency, double end_frequency ) const override;

    /**
    * Sets the Thorpe attenuation flag for all bellhop instances
    * @param flag boolean flag
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setThorpeAttFlag( bool flag ) { use_thorpe_att = flag; return *this; }

    /**
    * Gets the Thorpe attenuation flag for all bellhop instances
    * @return boolean flag
    */
    bool getThorpeAttFlag() const { return use_thorpe_att; }

    /**
    * Sets the total range steps of bellhop simulation for given transmitter, receiver woss::CoordZ.
    * This is the number of range intervals of the [-D, +D] grid and must be a positive even number,
    * so that range 0.0 (the tx position) is a grid point; a positive odd value is rounded up to the
    * next even number and a warning is printed (see ACToolboxWoss::normalizeRangeSteps()).
    * @param steps total range steps (positive, even)
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTotalRangeSteps( int steps, const CoordZ& tx, const CoordZ& rx ) { 
      const int eff_steps = ACToolboxWoss::normalizeRangeSteps( steps );
      warnStepsNormalized( "BellhopCreator::setTotalRangeSteps", steps, eff_steps );
      cctotal_range_steps.replace(eff_steps, tx, rx); return *this; }

    /**
    * Sets the total range steps of bellhop simulation for given transmitter, receiver woss::Location.
    * This is the number of range intervals of the [-D, +D] grid and must be a positive even number,
    * so that range 0.0 (the tx position) is a grid point; a positive odd value is rounded up to the
    * next even number and a warning is printed (see ACToolboxWoss::normalizeRangeSteps()).
    * @param steps total range steps (positive, even)
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTotalRangeSteps( int steps, const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      const int eff_steps = ACToolboxWoss::normalizeRangeSteps( steps );
      warnStepsNormalized( "BellhopCreator::setTotalRangeSteps", steps, eff_steps );
      cctotal_range_steps.replace(eff_steps, tx, rx); return *this; }

    /**
    * Erases the total range steps of bellhop simulation for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTotalRangeSteps( const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_range_steps.erase(tx, rx); return *this; }

    /**
    * Erases the total range steps of bellhop simulation for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTotalRangeSteps( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_range_steps.erase(tx, rx); return *this; }

    /**
    * Returns the total range steps of bellhop simulation for given transmitter, receiver woss::CoordZ.
    * The value returned is the effective one: the parity-normalized number of range intervals of the
    * [-D, +D] grid that the simulation will use (see setTotalRangeSteps()).
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return int value
    */
    double getTotalRangeSteps( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctotal_range_steps.get(tx, rx); }

    /**
    * Returns the total range steps of bellhop simulation for given transmitter, receiver woss::Location.
    * The value returned is the effective one: the parity-normalized number of range intervals of the
    * [-D, +D] grid that the simulation will use (see setTotalRangeSteps()).
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return int value
    */
    double getTotalRangeSteps( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { 
      return cctotal_range_steps.get(tx, rx); }

    /**
    * Sets mimimum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMinDepthOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      cctx_min_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets mimimum depth offset [m] for given transmitter, receiver woss::Location
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMinDepthOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_min_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases mimimum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMinDepthOffset( const CoordZ& tx, const CoordZ& rx ) { 
      cctx_min_depth_offset.erase(tx, rx); return *this; }

    /**
    * Erases mimimum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMinDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_min_depth_offset.erase(tx, rx); return *this; }

    /**
    * Returns mimimum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in meters
    */
    double getTxMinDepthOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctx_min_depth_offset.get(tx, rx); }

    /**
    * Returns mimimum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in meters
    */
    double getTxMinDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return cctx_min_depth_offset.get(tx, rx); }

    /**
    * Sets the transmitter x offset min [km]
    * @param offset 0 <= offset <= box_x_3d/1000.0 [km]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMinXOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      cctx_min_x_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the transmitter x offset min [km] for given transmitter, receiver woss::Location
    * @param offset 0 <= offset <= box_x_3d/1000.0 [km]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMinXOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_min_x_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the transmitter x offset min [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMinXOffset( const CoordZ& tx, const CoordZ& rx ) { 
      cctx_min_x_offset.erase(tx, rx); return *this; }

    /**
    * Erases the transmitter x offset min [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMinXOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_min_x_offset.erase(tx, rx); return *this; }

    /**
    * Returns the transmitter x offset min [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in km
    */
    double getTxMinXOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctx_min_x_offset.get(tx, rx); }

    /**
    * Returns the transmitter x offset min [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in km
    */
    double getTxMinXOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return cctx_min_x_offset.get(tx, rx); }

    /**
    * Sets the transmitter x offset max [km]
    * @param offset 0 <= offset <= box_x_3d/1000.0 [km]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMaxXOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      cctx_max_x_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the transmitter x offset max [km] for given transmitter, receiver woss::Location
    * @param offset 0 <= offset <= box_x_3d/1000.0 [km]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMaxXOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_max_x_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the transmitter x offset max [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMaxXOffset( const CoordZ& tx, const CoordZ& rx ) { 
      cctx_max_x_offset.erase(tx, rx); return *this; }

    /**
    * Erases the transmitter x offset max [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMaxXOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_max_x_offset.erase(tx, rx); return *this; }

    /**
    * Returns the transmitter x offset max [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in km
    */
    double getTxMaxXOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctx_max_x_offset.get(tx, rx); }

    /**
    * Returns the transmitter x offset max [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in km
    */
    double getTxMaxXOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return cctx_max_x_offset.get(tx, rx); }

    /**
    * Sets the transmitter y offset min [km]
    * @param offset 0 <= offset <= box_y_3d/1000.0 [km]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMinYOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      cctx_min_y_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the transmitter y offset min [km] for given transmitter, receiver woss::Location
    * @param offset 0 <= offset <= box_y_3d/1000.0 [km]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMinYOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_min_y_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the transmitter y offset min [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMinYOffset( const CoordZ& tx, const CoordZ& rx ) { 
      cctx_min_y_offset.erase(tx, rx); return *this; }

    /**
    * Erases the transmitter y offset min [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMinYOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_min_y_offset.erase(tx, rx); return *this; }

    /**
    * Returns the transmitter y offset min [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in km
    */
    double getTxMinYOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctx_min_y_offset.get(tx, rx); }

    /**
    * Returns the transmitter y offset min [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in km
    */
    double getTxMinYOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return cctx_min_y_offset.get(tx, rx); }

    /**
    * Sets the transmitter y offset max [km]
    * @param offset 0 <= offset <= box_y_3d/1000.0 [km]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMaxYOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      cctx_max_y_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the transmitter y offset max [km] for given transmitter, receiver woss::Location
    * @param offset 0 <= offset <= box_y_3d/1000.0 [km]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMaxYOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_max_y_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the transmitter y offset max [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMaxYOffset( const CoordZ& tx, const CoordZ& rx ) { 
      cctx_max_y_offset.erase(tx, rx); return *this; }

    /**
    * Erases the transmitter y offset max [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMaxYOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_max_y_offset.erase(tx, rx); return *this; }

    /**
    * Returns the transmitter y offset max [km] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in km
    */
    double getTxMaxYOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctx_max_y_offset.get(tx, rx); }

    /**
    * Returns the transmitter y offset max [km] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in km
    */
    double getTxMaxYOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return cctx_max_y_offset.get(tx, rx); }

    /**
    * Sets the transmitter maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMaxDepthOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      cctx_max_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the transmitter maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTxMaxDepthOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_max_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the transmitter maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMaxDepthOffset( const CoordZ& tx, const CoordZ& rx ) { 
      cctx_max_depth_offset.erase(tx, rx); return *this; }

    /**
    * Erases the transmitter maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTxMaxDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      cctx_max_depth_offset.erase(tx, rx); return *this; }

    /**
    * Gets the transmitter maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in meters
    */
    double getTxMaxDepthOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctx_max_depth_offset.get(tx, rx); }

    /**
    * Gets the transmitter maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in meters
    */
    double getTxMaxDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return cctx_max_depth_offset.get(tx, rx); }

    /**
    * Sets the number of transmitters for given transmitter, receiver woss::CoordZ
    * @param sources number of transmitters
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTotalTransmitters( int sources, const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_transmitters.replace(sources, tx, rx); return *this; }

    /**
    * Sets the number of transmitters for given transmitter, receiver woss::Location
    * @param sources number of transmitters
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setTotalTransmitters( int sources, const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_transmitters.replace(sources, tx, rx); return *this; }

    /**
    * Erases the number of transmitters for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTotalTransmitters( const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_transmitters.erase(tx, rx); return *this; }

    /**
    * Erases the number of transmitters for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseTotalTransmitters( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_transmitters.erase(tx, rx); return *this; }

    /**
    * Returns the number of transmitters for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return total number of transmitter sources
    */
    int getTotalTransmitters( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctotal_transmitters.get(tx, rx); }

    /**
    * Returns the number of transmitters for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return total number of transmitter sources
    */
    int getTotalTransmitters( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { 
      return cctotal_transmitters.get(tx, rx); }


    /**
    * Sets the receiver mimimum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxMinDepthOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_min_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the receiver mimimum depth offset [m] for given transmitter, receiver woss::Location
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxMinDepthOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_min_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the receiver mimimum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxMinDepthOffset( const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_min_depth_offset.erase(tx, rx); return *this; }

    /**
    * Erases the receiver mimimum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxMinDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_min_depth_offset.erase(tx, rx); return *this; }

    /**
    * Returns the receiver mimimum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return value in meters
    */
    double getRxMinDepthOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccrx_min_depth_offset.get(tx, rx); }

    /**
    * Sets the receiver mimimum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return value in meters
    */
    double getRxMinDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return ccrx_min_depth_offset.get(tx, rx); }


    /**
    * Sets the receiver maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxMaxDepthOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_max_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the receiver maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param offset 0 <= depth offset <= box_depth [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxMaxDepthOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_max_depth_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the receiver maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxMaxDepthOffset( const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_max_depth_offset.erase(tx, rx); return *this; }

    /**
    * Erases the receiver maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxMaxDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_max_depth_offset.erase(tx, rx); return *this; }

    /**
    * Returns the receiver maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return value in meters
    */
    double getRxMaxDepthOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccrx_max_depth_offset.get(tx, rx); }

    /**
    * Returns the receiver maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return value in meters
    */
    double getRxMaxDepthOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return ccrx_max_depth_offset.get(tx, rx); }

    /**
    * Sets the receiver mimimum range offset [m] for given transmitter, receiver woss::CoordZ
    * @param offset -total_distance <= range offset <= total_distance [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& setRxMinRangeOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_min_range_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the receiver mimimum range offset [m] for given transmitter, receiver woss::Location
    * @param offset -total_distance <= range offset <= total_distance [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& setRxMinRangeOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_min_range_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the receiver mimimum range offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& eraseRxMinRangeOffset( const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_min_range_offset.erase(tx, rx); return *this; }

    /**
    * Erases the receiver mimimum range offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& eraseRxMinRangeOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_min_range_offset.erase(tx, rx); return *this; }

    /**
    * Returns the receiver mimimum range offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return value in meters
    */   
    double getRxMinRangeOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccrx_min_range_offset.get(tx, rx); }

    /**
    * Returns the receiver mimimum range offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return value in meters
    */   
    double getRxMinRangeOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return ccrx_min_range_offset.get(tx, rx); }       

    /**
    * Sets the receiver maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param offset -total_distance <= range offset <= total_distance [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return value in meters
    */
    BellhopCreator& setRxMaxRangeOffset( double offset, const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_max_range_offset.replace(offset, tx, rx); return *this; }

    /**
    * Sets the receiver maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param offset -total_distance <= range offset <= total_distance [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxMaxRangeOffset( double offset, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_max_range_offset.replace(offset, tx, rx); return *this; }

    /**
    * Erases the receiver maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxMaxRangeOffset( const CoordZ& tx, const CoordZ& rx ) { 
      ccrx_max_range_offset.erase(tx, rx); return *this; }

    /**
    * Erases the receiver maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxMaxRangeOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccrx_max_range_offset.erase(tx, rx); return *this; }

    /**
    * Returns the receiver maximum depth offset [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return value in meters
    */   
    double getRxMaxRangeOffset( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccrx_max_range_offset.get(tx, rx); }

    /**
    * Returns the receiver maximum depth offset [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return value in meters
    */
    double getRxMaxRangeOffset( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return ccrx_max_range_offset.get(tx, rx); }       

    /**
    * Sets the number of receiver depths for given transmitter, receiver woss::CoordZ
    * @param number number of receiver depths
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxTotalDepths( int number, const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_rx_depths.replace(number, tx, rx); return *this; }

    /**
    * Sets the number of receiver depths for given transmitter, receiver woss::Location
    * @param number number of receiver depths
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxTotalDepths( int number, const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_rx_depths.replace(number, tx, rx); return *this; }

    /**
    * Erases the number of receiver depths for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxTotalDepths( const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_rx_depths.erase(tx, rx); return *this; }

    /**
    * Erases the number of receiver depths for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxTotalDepths( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_rx_depths.erase(tx, rx); return *this; }

    /**
    * Gets the number of receiver depths for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return number of receiver depths
    */
    int getRxTotalDepths( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctotal_rx_depths.get(tx, rx); }

    /**
    * Sets the number of receiver depths for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return number of receiver depths
    */
    int getRxTotalDepths( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { 
      return cctotal_rx_depths.get(tx, rx); }   

    /**
    * Sets the number of receiver ranges for given transmitter, receiver woss::CoordZ
    * @param number number of receiver ranges
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxTotalRanges( int number, const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_rx_ranges.replace(number, tx, rx); return *this; }

    /**
    * Sets the number of receiver ranges for given transmitter, receiver woss::Location
    * @param number number of receiver ranges
    * @param tx const reference to a valid woss::Location instance
    * @param rx const reference to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRxTotalRanges( int number, const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_rx_ranges.replace(number, tx, rx); return *this; }

    /**
    * Erases the number of receiver ranges for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxTotalRanges( const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_rx_ranges.erase(tx, rx); return *this; }

    /**
    * Erases the number of receiver ranges for given transmitter, receiver woss::Location
    * @param tx const reference to a valid woss::Location instance
    * @param rx const reference to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRxTotalRanges( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_rx_ranges.erase(tx, rx); return *this; }

    /**
    * Returns the number of receiver ranges for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return number of receiver ranges
    */
    int getRxTotalRanges( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctotal_rx_ranges.get(tx, rx); }

    /**
    * Returns the number of receiver ranges for given transmitter, receiver woss::Location
    * @param tx const reference to a valid woss::Location instance
    * @param rx const reference to a valid woss::Location instance 
    * @return number of receiver ranges
    */
    int getRxTotalRanges( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { 
      return cctotal_rx_ranges.get(tx, rx); }  

    /**
    * Sets the number of launched rays for given transmitter, receiver woss::CoordZ
    * @param number number of launched rays (>= 0)
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRaysNumber( int number, const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_rays.replace(number, tx, rx); return *this; }

    /**
    * Sets the number of launched rays for given transmitter, receiver woss::Location
    * @param number number of launched rays (>= 0)
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setRaysNumber( int number, const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_rays.replace(number, tx, rx); return *this; }

    /**
    * Erases the number of launched rays for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRaysNumber( const CoordZ& tx, const CoordZ& rx ) { 
      cctotal_rays.erase(tx, rx); return *this; }

    /**
    * Erases the number of launched rays for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseRaysNumber( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      cctotal_rays.erase(tx, rx); return *this; }

    /**
    * Returns the number of launched rays for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return number of launched rays
    */
    int getRaysNumber( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctotal_rays.get(tx, rx); }

    /**
    * Returns the number of launched rays for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return number of launched rays
    */
    int getRaysNumber( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { 
      return cctotal_rays.get(tx, rx); }  

    /**
    * Sets the path of bellhop program
    * @param path filesystem path
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBellhopPath( const std::string& path ) { bellhop_path = path; return *this; }

    /**
    * Sets the Bellhop binary name
    * @param name Bellhop binary name
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBellhopBinName( const std::string& name ) { bellhop_bin_name = name; return *this; }

    /**
    * Gets the path of bellhop program
    * @return path string
    */
    std::string getBellhopPath() const { return bellhop_path; }

    /** Gets the Bellhop binary name
    * @return Bellhop binary name
    */
    std::string getBellhopBinName() const { return bellhop_bin_name; }

    /**
    * Sets the .arr file syntax to be used during file parsing
    * @param syntax .arr file syntax
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBellhopArrSyntax( BellhopArrSyntax syntax ) { 
      bellhop_arr_syntax = syntax; return *this; }

    /**
    * Gets the .arr file syntax
    * @return bellhop_arr_syntax
    */
    BellhopArrSyntax getBellhopArrSyntax() const { return bellhop_arr_syntax; }

    /**
    * Sets the .shd file syntax to be used during file parsing
    * @param syntax .arr file syntax
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBellhopShdSyntax( BellhopShdSyntax syntax ) { 
      bellhop_shd_syntax = syntax; return *this; }

    /**
    * Gets the .shd file syntax
    * @return bellhop_shd_syntax
    */
    BellhopShdSyntax getBellhopShdSyntax() const { return bellhop_shd_syntax; }

    /**
    * Sets the beam option string for given transmitter, receiver woss::CoordZ. 
    * See Bellhop documentation for more info
    * @param options beam options ( G, C, R , B)
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBeamOptions( const std::string& options, const CoordZ& tx, const CoordZ& rx ) { 
      ccbeam_options.replace(options, tx, rx); return *this; }

    /**
    * Sets the beam option string for given transmitter, receiver woss::Location. 
    * See Bellhop documentation for more info
    * @param options beam options ( G, C, R , B)
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBeamOptions( const std::string& options, const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbeam_options.replace(options, tx, rx); return *this; }

    /**
    * Erases the beam option string for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBeamOptions( const CoordZ& tx, const CoordZ& rx ) { 
      ccbeam_options.erase(tx, rx); return *this; }

    /**
    * Erases the beam option string for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBeamOptions( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbeam_options.erase(tx, rx); return *this; }

    /**
    * Returns the beam option string for given transmitter, receiver woss::CoordZ
    * @param rx const reference to a valid woss::CoordZ instance
    * @param tx const reference to a valid woss::CoordZ instance 
    * @return beam options
    */
    std::string getBeamOptions( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccbeam_options.get(tx, rx); }

    /**
    * Returns the beam option string for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return beam options
    */
    std::string getBeamOptions( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) const { 
      return ccbeam_options.get(tx, rx); }  

    /**
    * Sets the Bellhop run mode string for given transmitter, receiver woss::CoordZ. 
    * See Bellhop documentation for more info
    * @param options Bellhop run mode ( A, a , C, I , S) 
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBhMode( const std::string& options, const CoordZ& tx, const CoordZ& rx ) { 
      ccbellhop_mode.replace(options, tx, rx); return *this; }

    /**
    * Sets the Bellhop run mode string for given transmitter, receiver woss::Location. 
    * See Bellhop documentation for more info
    * @param options Bellhop run mode ( A, a , C, I , S) 
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBhMode( const std::string& options, const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbellhop_mode.replace(options, tx, rx); return *this; }

    /**
    * Erases the Bellhop run mode string for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBhMode( const CoordZ& tx, const CoordZ& rx ) { 
      ccbellhop_mode.erase(tx, rx); return *this; }

    /**
    * Erases the Bellhop run mode string for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBhMode( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbellhop_mode.erase(tx, rx); return *this; }

    /**
    * Returns the Bellhop run mode string for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return Bellhop run mode
    */
    std::string getBhMode( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccbellhop_mode.get(tx, rx); }

    /**
    * Returns the Bellhop run mode string for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return Bellhop run mode
    */
    std::string getBhMode( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) const { 
      return ccbellhop_mode.get(tx, rx); } 

    /**
    * Sets the bathymetry type ( L, C ) for given transmitter, receiver woss::CoordZ. 
    * See Bellhop documentation for more info
    * @param options bathymetry type
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& setBathymetryType( const std::string& options, const CoordZ& tx, const CoordZ& rx ) { 
      ccbathymetry_type.replace(options, tx, rx); return *this; }

    /**
    * Sets the bathymetry type ( L, C ) for given transmitter, receiver woss::Location. 
    * See Bellhop documentation for more info
    * @param options  bathymetry types
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBathymetryType( const std::string& options, const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbathymetry_type.replace(options, tx, rx); return *this; }

    /**
    * Erases the bathymetry type ( L, C ) for given transmitter, receiver woss::CoordZ 
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& eraseBathymetryType( const CoordZ& tx, const CoordZ& rx ) { 
      ccbathymetry_type.erase(tx, rx); return *this; }

    /**
    * Erases the bathymetry type ( L, C ) for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBathymetryType( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbathymetry_type.erase(tx, rx); return *this; }

    /**
    * Returns the bathymetry type ( L, C ) for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return bathymetry type
    */   
    std::string getBathymetryType( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccbathymetry_type.get(tx, rx); }

    /**
    * Sets the bathymetry type ( L, C ) for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return  bathymetry type
    */
    std::string getBathymetryType( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) const { 
      return ccbathymetry_type.get(tx, rx); }    

    /**
    * Sets the bathymetry write method ( S, D ) for given transmitter, receiver woss::CoordZ. 
    * See Bellhop documentation for more info
    * @param options bathymetry write method
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& setBathymetryMethod( const std::string& options, const CoordZ& tx, const CoordZ& rx ) { 
      ccbathymetry_method.replace(options, tx, rx); return *this; }

    /**
    * Sets the bathymetry write method ( S, D ) for given transmitter, receiver woss::Location. 
    * See Bellhop documentation for more info
    * @param options  bathymetry types
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBathymetryMethod( const std::string& options, const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbathymetry_method.replace(options, tx, rx); return *this; }

    /**
    * Erases the bathymetry write method ( S, D ) for given transmitter, receiver woss::CoordZ 
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& eraseBathymetryMethod( const CoordZ& tx, const CoordZ& rx ) { 
      ccbathymetry_method.erase(tx, rx); return *this; }

    /**
    * Erases the bathymetry write method ( S, D ) for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBathymetryMethod( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccbathymetry_method.erase(tx, rx); return *this; }

    /**
    * Returns the bathymetry write method ( S, D ) for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return bathymetry type
    */   
    std::string getBathymetryMethod( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccbathymetry_method.get(tx, rx); }

    /**
    * Sets the bathymetry write method ( S, D ) for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return  bathymetry type
    */
    std::string getBathymetryMethod( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) const { 
      return ccbathymetry_method.get(tx, rx); }   

    /**
    * Sets the altimetry type for given transmitter, receiver woss::CoordZ. The value is a 1-2
    * character code: the first character is the geometry ('R' regular or 'C' curvilinear) and the
    * optional second character is the line format ('L' long format with geoacoustic parameters,
    * 'S' short format with range only). In 3D mode the first character is mandatory and must be
    * 'R' or 'C'; in 2D mode an omitted second character defaults to 'S'. See Bellhop documentation
    * for more info
    * @param options altimetry type
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& setAltimetryType( const std::string& options, const CoordZ& tx, const CoordZ& rx ) { 
      ccaltimetry_type.replace(options, tx, rx); return *this; }
    
    /**
    * Sets the altimetry type for given transmitter, receiver woss::Location. The value is a 1-2
    * character code: the first character is the geometry ('R' regular or 'C' curvilinear) and the
    * optional second character is the line format ('L' long format with geoacoustic parameters,
    * 'S' short format with range only). In 3D mode the first character is mandatory and must be
    * 'R' or 'C'; in 2D mode an omitted second character defaults to 'S'. See Bellhop documentation
    * for more info
    * @param options  altimetry types
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance 
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setAltimetryType( const std::string& options, const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccaltimetry_type.replace(options, tx, rx); return *this; }
      
    /**
     * Erases the altimetry type ( L, C ) for given transmitter, receiver woss::CoordZ 
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    */   
    BellhopCreator& eraseAltimetryType( const CoordZ& tx, const CoordZ& rx ) { 
      ccaltimetry_type.erase(tx, rx); return *this; }
      
    /**
     * Erases the altimetry type ( L, C ) for given transmitter, receiver woss::Location
      * @param tx const pointer to a valid woss::Location instance
      * @param rx const pointer to a valid woss::Location instance 
      * @return reference to <b>*this</b>
      */
    BellhopCreator& eraseAltimetryType( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) { 
      ccaltimetry_type.erase(tx, rx); return *this; }
        
    /**
     * Returns the altimetry type ( L, C ) for given transmitter, receiver woss::CoordZ
      * @param tx const reference to a valid woss::CoordZ instance
      * @param rx const reference to a valid woss::CoordZ instance 
      * @return altimetry type
      */
    std::string getAltimetryType( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccaltimetry_type.get(tx, rx); }

    /**
     * Sets the altimetry type ( L, C ) for given transmitter, receiver woss::Location
      * @param tx const pointer to a valid woss::Location instance
      * @param rx const pointer to a valid woss::Location instance 
      * @return  altimetry type
      */
    std::string getAltimetryType( const std::shared_ptr<Location>& tx = CCString::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCString::ALL_LOCATIONS ) const { 
      return ccaltimetry_type.get(tx, rx); }    

    /**
    * Sets the CustomAngles for given transmitter CoordZ, receiver woss::CoordZ
    * @param angles const reference to a valid CustomAngles
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    **/
    BellhopCreator& setAngles( const CustomAngles& angles, const CoordZ& tx, const CoordZ& rx ) { 
      ccangles_map.replace(angles, tx, rx); return *this; }

    /**
    * Sets the CustomAngles for given transmitter CoordZ, receiver woss::Location
    * @param angles const reference to a valid CustomAngles
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance  
    * @return reference to <b>*this</b>
    **/
    BellhopCreator& setAngles( const CustomAngles& angles, const std::shared_ptr<Location>& tx = CCAngles::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCAngles::ALL_LOCATIONS ) { 
      ccangles_map.replace(angles, tx, rx); return *this; }    

    /**
    * Returns the CustomAngles for given transmitter CoordZ, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return a valid CustomAngles
    **/
    CustomAngles getAngles( const CoordZ& tx, const CoordZ& rx ) const { return ccangles_map.get(tx, rx); }

    /**
    * Returns the CustomAngles for given transmitter CoordZ, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance  
    * @return a valid CustomAngles
    **/
    CustomAngles getAngles( const std::shared_ptr<Location>& tx = CCAngles::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCAngles::ALL_LOCATIONS ) const { 
      return ccangles_map.get(tx, rx); }

    /**
    * Erases the CustomAngles for given transmitter CoordZ, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    **/
    BellhopCreator& eraseAngles( const CoordZ& tx, const CoordZ& rx ) { ccangles_map.erase(tx, rx); return *this; }

    /**
    * Erases the CustomAngles for given transmitter CoordZ, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance  
    * @return reference to <b>*this</b>
    **/    
    BellhopCreator& eraseAngles( const std::shared_ptr<Location>& tx = CCAngles::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCAngles::ALL_LOCATIONS ) {
      ccangles_map.erase(tx, rx); return *this;
    }

    /**
    * Sets the maximum Bellhop ray depth [m] for given transmitter, receiver woss::CoordZ
    * @param box_depth [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBoxDepth( double box_depth, const CoordZ& tx, const CoordZ& rx ) {
      ccbox_depth.replace(box_depth, tx, rx); return *this; }

  /**
    * Sets the maximum Bellhop ray depth [m] for given transmitter, receiver woss::Location
    * @param box_depth [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in meters
    */
    BellhopCreator& setBoxDepth( double box_depth, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccbox_depth.replace(box_depth, tx, rx); return *this; }

    /**
    * Erases the maximum box depth [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxDepth( const CoordZ& tx, const CoordZ& rx ) {
      ccbox_depth.erase(tx, rx); return *this; }

    /**
    * Erases the receiver box depth [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxDepth( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccbox_depth.erase(tx, rx); return *this; }

    /**
    * Returns the maximum box depth [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in meters
    */
    double getBoxDepth( const CoordZ& tx, const CoordZ& rx ) const {
      return ccbox_depth.get(tx, rx); }

    /**
    * Returns the maximum box depth [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in meters
    */
    double getBoxDepth( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const {
      return ccbox_depth.get(tx, rx); }

    /**
    * Sets the maximum Bellhop ray range [m] for given transmitter, receiver woss::CoordZ
    * @param box_range [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBoxRange( double box_range, const CoordZ& tx, const CoordZ& rx ) {
      ccbox_range.replace(box_range, tx, rx); return *this; }

    /**
    * Sets the maximum Bellhop ray depth [m] for given transmitter, receiver woss::Location
    * @param box_range [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in meters
    */
    BellhopCreator& setBoxRange( double box_range, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccbox_range.replace(box_range, tx, rx); return *this; }

    /**
    * Erases the maximum box depth [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxRange( const CoordZ& tx, const CoordZ& rx ) {
      ccbox_range.erase(tx, rx); return *this; }

    /**
    * Erases the receiver box depth [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxRange( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
    ccbox_range.erase(tx, rx); return *this; }

    /**
    * Returns the maximum box depth [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return value in meters
    */
    double getBoxRange( const CoordZ& tx, const CoordZ& rx ) const {
      return ccbox_range.get(tx, rx); }

    /**
    * Returns the maximum box depth [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return value in meters
    */
    double getBoxRange( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const {
      return ccbox_range.get(tx, rx); }

    /**
    * Sets the Bellhop model (2D, 3D or N2D)
    * @param mode Bellhop mode
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBellhopModel( BellhopModel mode ) { bellhop_model_type = mode; return *this; }

    /**
    * Gets the Bellhop model (2D, 3D or N2D)
    * @return Bellhop model
    */
    BellhopModel getBellhopModel() const { return bellhop_model_type; }

    /**
    * Sets the minimum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param value minimum receiver bearing angle [degrees]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMinThetaRx3D( double value, const CoordZ& tx, const CoordZ& rx ) { ccmin_theta_rx_3d.replace(value, tx, rx); return *this; }

    /**
    * Sets the minimum 3D receiver bearing angle [degrees] for all locations
    * @param value minimum receiver bearing angle [degrees]
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMinThetaRx3D( double value ) { ccmin_theta_rx_3d.accessAllLocations() = value; return *this; }

    /**
    * Sets the maximum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param value maximum receiver bearing angle [degrees]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMaxThetaRx3D( double value, const CoordZ& tx, const CoordZ& rx ) { ccmax_theta_rx_3d.replace(value, tx, rx); return *this; }

    /**
    * Sets the maximum 3D receiver bearing angle [degrees] for all locations
    * @param value maximum receiver bearing angle [degrees]
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMaxThetaRx3D( double value ) { ccmax_theta_rx_3d.accessAllLocations() = value; return *this; }

    /**
    * Sets the total 3D receiver bearing angle steps for given transmitter, receiver woss::CoordZ.
    * Must be a positive odd number, so that the line-of-sight bearing theta 0.0 is always included;
    * a positive even value is rounded up to the next odd number and a warning is printed
    * (see ACToolboxWoss::normalizeThetaSteps3D()).
    * @param value number of bearing steps (positive, odd)
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setThetaStepsRx3D( int value, const CoordZ& tx, const CoordZ& rx ) { const int eff_value = ACToolboxWoss::normalizeThetaSteps3D( value ); warnStepsNormalized( "BellhopCreator::setThetaStepsRx3D", value, eff_value ); cctotal_theta_steps_rx_3d.replace(eff_value, tx, rx); return *this; }

    /**
    * Sets the total 3D receiver bearing angle steps for all locations.
    * Must be a positive odd number, so that the line-of-sight bearing theta 0.0 is always included;
    * a positive even value is rounded up to the next odd number and a warning is printed
    * (see ACToolboxWoss::normalizeThetaSteps3D()).
    * @param value number of bearing steps (positive, odd)
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setThetaStepsRx3D( int value ) { const int eff_value = ACToolboxWoss::normalizeThetaSteps3D( value ); warnStepsNormalized( "BellhopCreator::setThetaStepsRx3D", value, eff_value ); cctotal_theta_steps_rx_3d.accessAllLocations() = eff_value; return *this; }

    /**
    * Sets the 3D box x extent [m] for given transmitter, receiver woss::CoordZ
    * @param value box x extent [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBoxX3D( double value, const CoordZ& tx, const CoordZ& rx ) { ccbox_x_3d.replace(value, tx, rx); return *this; }

    /**
    * Sets the 3D box x extent [m] for all locations
    * @param value box x extent [m]
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBoxX3D( double value ) { ccbox_x_3d.accessAllLocations() = value; return *this; }

    /**
    * Sets the 3D box y extent [m] for given transmitter, receiver woss::CoordZ
    * @param value box y extent [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBoxY3D( double value, const CoordZ& tx, const CoordZ& rx ) { ccbox_y_3d.replace(value, tx, rx); return *this; }

    /**
    * Sets the 3D box y extent [m] for all locations
    * @param value box y extent [m]
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBoxY3D( double value ) { ccbox_y_3d.accessAllLocations() = value; return *this; }

    /**
    * Gets the minimum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return minimum receiver bearing angle [degrees]
    */
    double getMinThetaRx3D( const CoordZ& tx, const CoordZ& rx ) const { return ccmin_theta_rx_3d.get(tx, rx); }

    /**
    * Gets the minimum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return minimum receiver bearing angle [degrees]
    */
    double getMinThetaRx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { return ccmin_theta_rx_3d.get(tx, rx); }

    /**
    * Erases the minimum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMinThetaRx3D( const CoordZ& tx, const CoordZ& rx ) {
      ccmin_theta_rx_3d.erase(tx, rx); return *this; }

    /**
    * Erases the minimum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMinThetaRx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccmin_theta_rx_3d.erase(tx, rx); return *this; }

    /**
    * Gets the maximum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return maximum receiver bearing angle [degrees]
    */
    double getMaxThetaRx3D( const CoordZ& tx, const CoordZ& rx ) const { return ccmax_theta_rx_3d.get(tx, rx); }

    /**
    * Gets the maximum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return maximum receiver bearing angle [degrees]
    */
    double getMaxThetaRx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { return ccmax_theta_rx_3d.get(tx, rx); }

    /**
    * Erases the maximum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMaxThetaRx3D( const CoordZ& tx, const CoordZ& rx ) {
      ccmax_theta_rx_3d.erase(tx, rx); return *this; }

    /**
    * Erases the maximum 3D receiver bearing angle [degrees] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMaxThetaRx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccmax_theta_rx_3d.erase(tx, rx); return *this; }

    /**
    * Gets the total 3D receiver bearing angle steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return number of bearing steps
    */
    int getThetaStepsRx3D( const CoordZ& tx, const CoordZ& rx ) const { return cctotal_theta_steps_rx_3d.get(tx, rx); }

    /**
    * Gets the total 3D receiver bearing angle steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return number of bearing steps
    */
    int getThetaStepsRx3D( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { return cctotal_theta_steps_rx_3d.get(tx, rx); }

    /**
    * Erases the total 3D receiver bearing angle steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseThetaStepsRx3D( const CoordZ& tx, const CoordZ& rx ) {
      cctotal_theta_steps_rx_3d.erase(tx, rx); return *this; }

    /**
    * Erases the total 3D receiver bearing angle steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseThetaStepsRx3D( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) {
      cctotal_theta_steps_rx_3d.erase(tx, rx); return *this; }

    /**
    * Sets the minimum source bearing take-off angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param value minimum source bearing angle [degrees]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMinBetaTx3D( double value, const CoordZ& tx, const CoordZ& rx ) { ccmin_beta_tx_3d.replace(value, tx, rx); return *this; }

    /**
    * Sets the minimum source bearing take-off angle [degrees] for all locations
    * @param value minimum source bearing angle [degrees]
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMinBetaTx3D( double value ) { ccmin_beta_tx_3d.accessAllLocations() = value; return *this; }

    /**
    * Sets the maximum source bearing take-off angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param value maximum source bearing angle [degrees]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMaxBetaTx3D( double value, const CoordZ& tx, const CoordZ& rx ) { ccmax_beta_tx_3d.replace(value, tx, rx); return *this; }

    /**
    * Sets the maximum source bearing take-off angle [degrees] for all locations
    * @param value maximum source bearing angle [degrees]
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setMaxBetaTx3D( double value ) { ccmax_beta_tx_3d.accessAllLocations() = value; return *this; }

    /**
    * Sets the total source bearing take-off steps for given transmitter, receiver woss::CoordZ.
    * Must be a positive odd number, so that the beam set stays symmetric about the line-of-sight;
    * a positive even value is rounded up to the next odd number and a warning is printed
    * (see ACToolboxWoss::normalizeThetaSteps3D()).
    * @param value number of bearing steps (positive, odd)
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBetaStepsTx3D( int value, const CoordZ& tx, const CoordZ& rx ) { const int eff_value = ACToolboxWoss::normalizeThetaSteps3D( value ); warnStepsNormalized( "BellhopCreator::setBetaStepsTx3D", value, eff_value ); cctotal_beta_steps_3d.replace(eff_value, tx, rx); return *this; }

    /**
    * Sets the total source bearing take-off steps for all locations.
    * Must be a positive odd number, so that the beam set stays symmetric about the line-of-sight;
    * a positive even value is rounded up to the next odd number and a warning is printed
    * (see ACToolboxWoss::normalizeThetaSteps3D()).
    * @param value number of bearing steps (positive, odd)
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setBetaStepsTx3D( int value ) { const int eff_value = ACToolboxWoss::normalizeThetaSteps3D( value ); warnStepsNormalized( "BellhopCreator::setBetaStepsTx3D", value, eff_value ); cctotal_beta_steps_3d.accessAllLocations() = eff_value; return *this; }

    /**
    * Gets the minimum source bearing take-off angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return minimum source bearing angle [degrees]
    */
    double getMinBetaTx3D( const CoordZ& tx, const CoordZ& rx ) const { return ccmin_beta_tx_3d.get(tx, rx); }

    /**
    * Gets the minimum source bearing take-off angle [degrees] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return minimum source bearing angle [degrees]
    */
    double getMinBetaTx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { return ccmin_beta_tx_3d.get(tx, rx); }

    /**
    * Erases the minimum source bearing take-off angle for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMinBetaTx3D( const CoordZ& tx, const CoordZ& rx ) {
      ccmin_beta_tx_3d.erase(tx, rx); return *this; }

    /**
    * Erases the minimum source bearing take-off angle for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMinBetaTx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccmin_beta_tx_3d.erase(tx, rx); return *this; }

    /**
    * Gets the maximum source bearing take-off angle [degrees] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return maximum source bearing angle [degrees]
    */
    double getMaxBetaTx3D( const CoordZ& tx, const CoordZ& rx ) const { return ccmax_beta_tx_3d.get(tx, rx); }

    /**
    * Gets the maximum source bearing take-off angle [degrees] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return maximum source bearing angle [degrees]
    */
    double getMaxBetaTx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { return ccmax_beta_tx_3d.get(tx, rx); }

    /**
    * Erases the maximum source bearing take-off angle for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMaxBetaTx3D( const CoordZ& tx, const CoordZ& rx ) {
      ccmax_beta_tx_3d.erase(tx, rx); return *this; }

    /**
    * Erases the maximum source bearing take-off angle for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseMaxBetaTx3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccmax_beta_tx_3d.erase(tx, rx); return *this; }

    /**
    * Gets the total source bearing take-off steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return number of bearing steps
    */
    int getBetaStepsTx3D( const CoordZ& tx, const CoordZ& rx ) const { return cctotal_beta_steps_3d.get(tx, rx); }

    /**
    * Gets the total source bearing take-off steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return number of bearing steps
    */
    int getBetaStepsTx3D( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { return cctotal_beta_steps_3d.get(tx, rx); }

    /**
    * Erases the total source bearing take-off steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBetaStepsTx3D( const CoordZ& tx, const CoordZ& rx ) {
      cctotal_beta_steps_3d.erase(tx, rx); return *this; }

    /**
    * Erases the total source bearing take-off steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBetaStepsTx3D( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) {
      cctotal_beta_steps_3d.erase(tx, rx); return *this; }

    /**
    * Gets the 3D box x extent [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return box x extent [m]
    */
    double getBoxX3D( const CoordZ& tx, const CoordZ& rx ) const { return ccbox_x_3d.get(tx, rx); }

    /**
    * Gets the 3D box x extent [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return box x extent [m]
    */
    double getBoxX3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { return ccbox_x_3d.get(tx, rx); }

    /**
    * Erases the 3D box x extent [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxX3D( const CoordZ& tx, const CoordZ& rx ) {
      ccbox_x_3d.erase(tx, rx); return *this; }

    /**
    * Erases the 3D box x extent [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxX3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccbox_x_3d.erase(tx, rx); return *this; }

    /**
    * Gets the 3D box y extent [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return box y extent [m]
    */
    double getBoxY3D( const CoordZ& tx, const CoordZ& rx ) const { return ccbox_y_3d.get(tx, rx); }

    /**
    * Gets the 3D box y extent [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return box y extent [m]
    */
    double getBoxY3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { return ccbox_y_3d.get(tx, rx); }

    /**
    * Erases the 3D box y extent [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxY3D( const CoordZ& tx, const CoordZ& rx ) {
      ccbox_y_3d.erase(tx, rx); return *this; }

    /**
    * Erases the 3D box y extent [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseBoxY3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccbox_y_3d.erase(tx, rx); return *this; }

    /**
    * Sets the 3D y range extent [m] for given transmitter, receiver woss::CoordZ
    * @param value y range extent [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setYRange3D( double value, const CoordZ& tx, const CoordZ& rx ) { ccy_range_3d.replace(value, tx, rx); return *this; }

    /**
    * Sets the 3D y range extent [m] for all locations
    * @param value y range extent [m]
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setYRange3D( double value ) { ccy_range_3d.accessAllLocations() = value; return *this; }

    /**
    * Sets the total 3D y steps for given transmitter, receiver woss::CoordZ.
    * Must be a positive odd number of y points, so that the centre row y == 0.0 (the tx row, where
    * the tx bathymetry is sampled) is always present; a positive even value is rounded up to the next
    * odd number and a warning is printed (see ACToolboxWoss::normalizeYSteps3D()).
    * @param value total number of y steps (positive, odd)
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setYSteps3D( int value, const CoordZ& tx, const CoordZ& rx ) { const int eff_value = ACToolboxWoss::normalizeYSteps3D( value ); warnStepsNormalized( "BellhopCreator::setYSteps3D", value, eff_value ); ccy_steps_3d.replace(eff_value, tx, rx); return *this; }

    /**
    * Sets the total 3D y steps for all locations.
    * Must be a positive odd number of y points, so that the centre row y == 0.0 (the tx row, where
    * the tx bathymetry is sampled) is always present; a positive even value is rounded up to the next
    * odd number and a warning is printed (see ACToolboxWoss::normalizeYSteps3D()).
    * @param value total number of y steps (positive, odd)
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setYSteps3D( int value ) { const int eff_value = ACToolboxWoss::normalizeYSteps3D( value ); warnStepsNormalized( "BellhopCreator::setYSteps3D", value, eff_value ); ccy_steps_3d.accessAllLocations() = eff_value; return *this; }

    /**
    * Gets the 3D y range extent [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return y range extent [m]
    */
    double getYRange3D( const CoordZ& tx, const CoordZ& rx ) const { return ccy_range_3d.get(tx, rx); }

    /**
    * Gets the 3D y range extent [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return y range extent [m]
    */
    double getYRange3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { return ccy_range_3d.get(tx, rx); }

    /**
    * Erases the 3D y range extent [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseYRange3D( const CoordZ& tx, const CoordZ& rx ) {
      ccy_range_3d.erase(tx, rx); return *this; }

    /**
    * Erases the 3D y range extent [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseYRange3D( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) {
      ccy_range_3d.erase(tx, rx); return *this; }

    /**
    * Gets the total 3D y steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return total number of y steps
    */
    int getYSteps3D( const CoordZ& tx, const CoordZ& rx ) const { return ccy_steps_3d.get(tx, rx); }

    /**
    * Gets the total 3D y steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return total number of y steps
    */
    int getYSteps3D( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { return ccy_steps_3d.get(tx, rx); }

    /**
    * Erases the total 3D y steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseYSteps3D( const CoordZ& tx, const CoordZ& rx ) {
      ccy_steps_3d.erase(tx, rx); return *this; }

    /**
    * Erases the total 3D y steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseYSteps3D( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) {
      ccy_steps_3d.erase(tx, rx); return *this; }

    /**
    * Sets the SSP depth precision [m] for given transmitter, receiver woss::CoordZ
    * @param ssp_precision depth_precision [m]
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return value in meters
    */
    BellhopCreator& setSspDepthPrecision( double ssp_precision, const CoordZ& tx, const CoordZ& rx ) { 
      ccssp_depth_precision.replace(ssp_precision, tx, rx); return *this; }

    /**
    * Sets the SSP depth precision [m] for given transmitter, receiver woss::Location
    * @param ssp_precision depth_precision [m]
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setSspDepthPrecision( double ssp_precision, const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccssp_depth_precision.replace(ssp_precision, tx, rx); return *this; }

    /**
    * Erases the SSP depth precision [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseSspDepthPrecision( const CoordZ& tx, const CoordZ& rx ) { 
      ccssp_depth_precision.erase(tx, rx); return *this; }

    /**
    * Erases the SSP depth precision [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseSspDepthPrecision( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) { 
      ccssp_depth_precision.erase(tx, rx); return *this; }

    /**
    * Returns the SSP depth precision [m] for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return value in meters
    */   
    double getSspDepthPrecision( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccssp_depth_precision.get(tx, rx); }

    /**
    * Returns the SSP depth precision [m] for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return value in meters
    */
    double getSspDepthPrecision( const std::shared_ptr<Location>& tx = CCDouble::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCDouble::ALL_LOCATIONS ) const { 
      return ccssp_depth_precision.get(tx, rx); }       

    /**
    * Sets the SSP depth steps for given transmitter, receiver woss::CoordZ: the number of
    * equally-spaced depth points of the normalized SSP grid written to Bellhop (one SSP
    * entry per step; see BellhopWoss::setTransformSSPDepthSteps). Use a REALISTIC number
    * (tens to a few hundreds for typical profiles; ~2 m resolution on a 5500 m-deep ocean
    * profile needs 10000, the maximum accepted value): larger values are clamped to
    * BellhopWoss::MAX_TRANSFORM_SSP_DEPTH_STEPS (debug warning), values <= 0 disable the
    * normalization transform (an already-normalized SSP matrix keeps its original depth
    * nodes; a non-normalized map degrades to a single-profile grid).
    * @param ssp_depth_steps depth steps
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setSspDepthSteps( int ssp_depth_steps, const CoordZ& tx, const CoordZ& rx ) { 
      ccnormalized_ssp_depth_steps.replace(ssp_depth_steps, tx, rx); return *this; }

    /**
    * Sets the SSP depth steps for given transmitter, receiver woss::Location: the number of
    * equally-spaced depth points of the normalized SSP grid written to Bellhop (one SSP
    * entry per step; see BellhopWoss::setTransformSSPDepthSteps). Use a REALISTIC number
    * (tens to a few hundreds for typical profiles; ~2 m resolution on a 5500 m-deep ocean
    * profile needs 10000, the maximum accepted value): larger values are clamped to
    * BellhopWoss::MAX_TRANSFORM_SSP_DEPTH_STEPS (debug warning), values <= 0 disable the
    * normalization transform (an already-normalized SSP matrix keeps its original depth
    * nodes; a non-normalized map degrades to a single-profile grid).
    * @param ssp_depth_steps depth steps
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance
    * @return reference to <b>*this</b>
    */
    BellhopCreator& setSspDepthSteps( int ssp_depth_steps, const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      ccnormalized_ssp_depth_steps.replace(ssp_depth_steps, tx, rx); return *this; }

    /**
    * Erases depth steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseSspDepthSteps( const CoordZ& tx, const CoordZ& rx ) { 
      ccnormalized_ssp_depth_steps.erase(tx, rx); return *this; }

    /**
    * Erases depth steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return reference to <b>*this</b>
    */
    BellhopCreator& eraseSspDepthSteps( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) { 
      ccnormalized_ssp_depth_steps.erase(tx, rx); return *this; }

    /**
    * Returns depth steps for given transmitter, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance    
    * @return integer value
    */   
    int getSspDepthSteps( const CoordZ& tx, const CoordZ& rx ) const { 
      return ccnormalized_ssp_depth_steps.get(tx, rx); }

    /**
    * Returns depth steps for given transmitter, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance    
    * @return integer value
    */
    int getSspDepthSteps( const std::shared_ptr<Location>& tx = CCInt::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCInt::ALL_LOCATIONS ) const { 
      return ccnormalized_ssp_depth_steps.get(tx, rx); }      

    /**
    * Sets the woss::Transducer for given transmitter woss::CoordZ, receiver woss::CoordZ
    * @param type const reference to a valid woss::CustomTransducer
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    **/
    BellhopCreator& setCustomTransducer( const CustomTransducer& type, const CoordZ& tx, const CoordZ& rx ) { 
      cctransducer.replace(type, tx, rx); return *this; }

    /**
    * Sets the woss::Transducer for given transmitter woss::CoordZ, receiver woss::Location
    * @param type const reference to a valid woss::CustomTransducer
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance  
    * @return reference to <b>*this</b>
    **/
    BellhopCreator& setCustomTransducer( const CustomTransducer& type, const std::shared_ptr<Location>& tx = CCTransducer::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCTransducer::ALL_LOCATIONS ) { 
      cctransducer.replace(type, tx, rx); return *this; }    
   
    /**
    * Returns the woss::Transducer for given transmitter CoordZ, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return a valid woss::Transducer
    **/
    CustomTransducer getCustomTransducer( const CoordZ& tx, const CoordZ& rx ) const { 
      return cctransducer.get(tx, rx); }

    /**
    * Returns the woss::Transducer for given transmitter woss::CoordZ, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance  
    * @return a valid woss::Transducer
    **/
    CustomTransducer getCustomTransducer( const std::shared_ptr<Location>& tx = CCTransducer::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCTransducer::ALL_LOCATIONS ) const { 
      return cctransducer.get(tx, rx); }

    /**
    * Erases the woss::Transducer for given transmitter woss::CoordZ, receiver woss::CoordZ
    * @param tx const reference to a valid woss::CoordZ instance
    * @param rx const reference to a valid woss::CoordZ instance 
    * @return reference to <b>*this</b>
    **/
    BellhopCreator& eraseCustomTransducer( const CoordZ& tx, const CoordZ& rx ) { ccangles_map.erase(tx, rx); return *this; }
    
    /**
    * Erases the woss::Transducer for given transmitter woss::CoordZ, receiver woss::Location
    * @param tx const pointer to a valid woss::Location instance
    * @param rx const pointer to a valid woss::Location instance  
    * @return reference to <b>*this</b>
    **/    
    BellhopCreator& eraseCustomTransducer( const std::shared_ptr<Location>& tx = CCTransducer::ALL_LOCATIONS, const std::shared_ptr<Location>& rx = CCTransducer::ALL_LOCATIONS ) {
      cctransducer.erase(tx, rx); return *this;
    }

    /**
    * CustomAngles container. A map that links a valid CoordZ (transmitter) with its CustomAngles
    */
    using CCAngles = WossCreatorContainer< CustomAngles >;
    
    using CCTransducer = WossCreatorContainer< CustomTransducer >;

    using CCString = WossCreatorContainer< std::string >;

    protected:

    /**
     * flag that control bellhop's thorpe calculation
     */
    bool use_thorpe_att;

    /**
    * Pathname of Bellhop program
    **/
    std::string bellhop_path;

    /**
    * Bellhop binary name
    **/
    std::string bellhop_bin_name;

    /**
     * Bellhop .arr file syntax to be used during parsing, factory value = invalid
     */
    BellhopArrSyntax bellhop_arr_syntax;

    /**
     * Bellhop .shd file syntax to be used during parsing, factory value = invalid
     */
    BellhopShdSyntax bellhop_shd_syntax;

    /**
    * Bellhop run mode ( A, a, C, I, S )
    **/
    CCString ccbellhop_mode;

    /**
    * Bellhop beam options ( G, C, R, B )
    **/
    CCString ccbeam_options; 

    /**
    * Bathymetry type ( L, C )
    **/
    CCString ccbathymetry_type;
    
    /**
     * Bathymetry write method ( S (slope), D (discrete )
     */
    CCString ccbathymetry_method;
       
    /**
    * Bellhop Altimetry type. The value is a 1-2 character code: the first character is the
    * geometry ('R' regular or 'C' curvilinear) and the optional second character is the line
    * format ('L' long format with geoacoustic parameters, 'S' short format with range only).
    * In 3D mode the first character is mandatory and must be 'R' or 'C'; in 2D mode an omitted
    * second character defaults to 'S'. See Bellhop documentation for more info     
    **/
    CCString ccaltimetry_type;

    /**
    * CustomAngles containter for user-given transmitter CoordZ
    **/
    CCAngles ccangles_map;

    /**
    * Number ot range steps
    **/
    CCInt cctotal_range_steps;

    /**
    * Number of transmitter
    **/  
    CCInt cctotal_transmitters;
  
    /**
    * Transmitter minimum depth offset [m]
    **/  
    CCDouble cctx_min_depth_offset;

    /**
    * Transmitter maximum depth offset [m]
    **/ 
    CCDouble cctx_max_depth_offset;

    /**
    * Transmitter x offset min [km]
    **/  
    CCDouble cctx_min_x_offset;

    /**
    * Transmitter x offset max [km]
    **/    
    CCDouble cctx_max_x_offset;

    /**
    * Transmitter y offset min [km]
    **/  
    CCDouble cctx_min_y_offset;

    /**
    * Transmitter y offset max [km]
    **/    
    CCDouble cctx_max_y_offset;

    /**
    * Number of receiver depths
    **/  
    CCInt cctotal_rx_depths;

    /**
    * Receiver minimum depth offset [m]
    **/
    CCDouble ccrx_min_depth_offset;

    /**
    * Receiver maximum depth offset [m]
    **/
    CCDouble ccrx_max_depth_offset;

    /**
    * Number of receiver ranges.
    *
    * On some configuration (linux distribution / cpu ) bellhop will output an empty file
    * with a value of <i>total_rx_ranges</i> = 1.
    **/  
    CCInt cctotal_rx_ranges;

    /**
    * Receiver minimum range offset [m]
    **/
    CCDouble ccrx_min_range_offset;

    /**
    * Receiver maximum range offset [m]
    **/
    CCDouble ccrx_max_range_offset;

    /**
    * Number of launched rays
    **/ 
    CCInt cctotal_rays;

    /**
    * SSP depth precision [m]
    **/ 
    CCDouble ccssp_depth_precision;

    /**
    * Depth steps of all SSP involved
    **/ 
    CCInt ccnormalized_ssp_depth_steps;

    /**
    * Transmitter beam pattern
    **/    
    CCTransducer cctransducer;

    /**
    * Maximum Bellhop ray depth [m]
    **/
    CCDouble ccbox_depth;

    /**
    * Maximum Bellhop ray range [m]
    **/
    CCDouble ccbox_range;

    /**
    * Bellhop mode selection (2D or 3D)
    **/
    BellhopModel bellhop_model_type;

    /**
    * Minimum 3D receiver bearing angle [degrees]
    **/
    CCDouble ccmin_theta_rx_3d;

    /**
    * Maximum 3D receiver bearing angle [degrees]
    **/
    CCDouble ccmax_theta_rx_3d;

    /**
    * Total 3D receiver bearing angle steps
    **/
    CCInt cctotal_theta_steps_rx_3d;

    /**
    * Minimum source bearing take-off angle [degrees]
    **/
    CCDouble ccmin_beta_tx_3d;

    /**
    * Maximum source bearing take-off angle [degrees]
    **/
    CCDouble ccmax_beta_tx_3d;

    /**
    * Total source bearing take-off steps
    **/
    CCInt cctotal_beta_steps_3d;

    /**
    * 3D box x extent [m]
    **/
    CCDouble ccbox_x_3d;

    /**
    * 3D box y extent [m]
    **/
    CCDouble ccbox_y_3d;

    /**
    * 3D y range extent [m]
    **/
    CCDouble ccy_range_3d;

    /**
    * Total 3D y steps
    **/
    CCInt ccy_steps_3d;

    /**
    * Initializes given BellhopWoss object
    * @param woss_ref ref to an unitialized BellhopWoss
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    virtual bool initializeWoss( Woss& woss_ref ) const override;

    /**
    * Initializes given BellhopWoss object
    * @param woss_ref ref to an unitialized BellhopWoss
    * @returns <i>true</i> if method succeeded, <i>false</i> otherwise
    **/
    bool initializeBhWoss( BellhopWoss& woss_ref ) const;

    virtual void updateDebugFlag() override;

    /**
     * Reports a step count that the user requested but that WOSS cannot use as-is (a range steps
     * count must be positive and even, a y/theta steps count positive and odd, see
     * ACToolboxWoss::isValidRangeSteps() / isValidYSteps() / isValidThetaSteps()). The caller
     * stores the normalized value, so the matching getter always reports what the grid will
     * actually use and the substitution is never silent.
     *
     * @param name name of the calling setter, for the warning
     * @param requested value set by the user
     * @param normalized effective value that is stored instead
     **/
    static void warnStepsNormalized( const char* name, int requested, int normalized ) {
      if ( requested != normalized )
        std::cerr << "WARNING: " << name << "() value " << requested
                  << " is not usable, using " << normalized << " instead" << std::endl;
    }

  };

}

#endif /* WOSS_BELLHOP_CREATOR_DEFINITIONS_H */


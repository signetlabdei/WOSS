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
 * @file   uw-woss-position.h
 * @author Federico Guerra
 *
 * @brief  Provides the interface for WossWpPosition class 
 *
 * Provides the interface for WossWpPosition class
 */


#ifndef UNDERWATER_WOSS_POSITION_H
#define UNDERWATER_WOSS_POSITION_H


#include <location-definitions.h>
#include <node-core.h>


class WossPosition : public Position, public woss::Location {


  public:

  /**
  * Builds the position from latitude/longitude/depth.
  *
  * @param latitude latitude [decimal degrees]
  * @param longitude longitude [decimal degrees]
  * @param depth depth [m]
  * @param dist comparison distance for fuzzy equivalence [m]
  **/
  WossPosition( double latitude, double longitude, double depth = 0, double dist = woss::LOCATION_COMPARISON_DISTANCE );

  /**
  * Builds the position from a CoordZ.
  *
  * @param coordz valid coordinate
  * @param dist comparison distance for fuzzy equivalence [m]
  **/
  WossPosition( const woss::CoordZ& coordz = woss::CoordZ(), double dist = woss::LOCATION_COMPARISON_DISTANCE );

  virtual ~WossPosition() override = default;

  /**
  * Virtual factory: heap-allocated WossPosition from latitude/longitude/depth (forwards all arguments).
  *
  * @param latitude latitude [decimal degrees]
  * @param longitude longitude [decimal degrees]
  * @param depth depth [m]
  * @param dist comparison distance for fuzzy equivalence [m]
  * @returns unique pointer to the new Location
  **/
  virtual std::unique_ptr<Location> create( double latitude, double longitude, double depth = 0, double dist = woss::LOCATION_COMPARISON_DISTANCE ) const { 
    return std::make_unique<WossPosition>(latitude, longitude, depth, dist); }
  
  /**
  * Virtual factory: heap-allocated WossPosition from a CoordZ (forwards all arguments).
  *
  * @param coordz valid coordinate
  * @param dist comparison distance for fuzzy equivalence [m]
  * @returns unique pointer to the new Location
  **/
  virtual std::unique_ptr<Location> create( const woss::CoordZ& coordz = woss::CoordZ(), double dist = woss::LOCATION_COMPARISON_DISTANCE ) const { 
    return std::make_unique<WossPosition>( coordz, dist ); }

  /**
  * Virtual factory: heap-allocated copy of <b>this</b>.
  *
  * @returns unique pointer to the new Location
  **/
  virtual std::unique_ptr<Location> clone() const { return std::make_unique<WossPosition>(*this); } 

  /**
  * Tcl command interpreter.
  * <ul>
  *  <li><b>setDepth_ &lt;depth&gt;</b>: sets the depth [m]</li>
  *  <li><b>getDepth_</b>: returns the depth [m]</li>
  * </ul>
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters (note that argv[0] is the name of the object)
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command(int argc, const char*const* argv) override;

  /** Sets the latitude [decimal degrees]. **/
  virtual void setLatitude( double val ); 
  
  /** Sets the longitude [decimal degrees]. **/
  virtual void setLongitude( double val );
  
  /** Sets the depth [m] (altitude becomes -depth). **/
  virtual void setDepth( double val );
  
  /** Sets the altitude [m] (negative below sea level; depth = abs(val)). **/
  virtual void setAltitude( double val );
  
  
  /** Sets the minimum vertical orientation clamping bound [decimal degrees]. **/
  virtual void setMinVerticalOrientation( double val );
  
  /** Sets the maximum vertical orientation clamping bound [decimal degrees]. **/
  virtual void setMaxVerticalOrientation( double val );
  
  
  /** Sets the cartesian X — NOT supported (warns on cerr). **/
  virtual void setX( double val ); 
  
  /** Sets the cartesian Y — NOT supported (warns on cerr). **/
  virtual void setY( double val ); 
  
  /** Sets the cartesian Z — NOT supported (warns on cerr). **/
  virtual void setZ( double val ); 
  
  
  /** Gets the cartesian X. **/
  virtual double getX(); 
  
  /** Gets the cartesian Y. **/
  virtual double getY(); 

  /** Gets the cartesian Z. **/
  virtual double getZ();
  
  
  /** Gets the latitude [decimal degrees]. **/
  virtual double getLatitude();
  
  /** Gets the longitude [decimal degrees]. **/
  virtual double getLongitude();
  
  /** Gets the depth [m]. **/
  virtual double getDepth();
  
  /** Gets the altitude [m] (-depth). **/
  virtual double getAltitude();


  /** Gets the minimum vertical orientation clamping bound [decimal degrees]. **/
  virtual double getMinVerticalOrientation();
  
  /** Gets the maximum vertical orientation clamping bound [decimal degrees]. **/
  virtual double getMaxVerticalOrientation();


  protected:
    
 
  /** Minimum vertical orientation [decimal degrees] toward the surface (negative direction), clamping bound **/
  double min_vertical_orientation;
  
  /** Maximum vertical orientation [decimal degrees] toward the bottom (positive direction), clamping bound **/
  double max_vertical_orientation;

};

#endif /* UNDERWATER_WOSS_POSITION_H */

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
 * @file   uw-woss-waypoint-position.h
 * @author Federico Guerra
 *
 * @brief  Provides the interface for WossWpPosition class 
 *
 * Provides the interface for WossWpPosition class
 */


#ifndef UNDERWATER_WOSS_WAYPOINT_POSITION_H
#define UNDERWATER_WOSS_WAYPOINT_POSITION_H


#include <map>
#include <utility>
#include <climits>
#include <uw-woss-position.h>


/**
* @brief Waypoint mobility position (Tcl class WOSS/Position/WayPoint)
*
* Extends WossPosition with waypoint tracks: cumulative arrival times, great-circle
* interpolation, vertical orientation and bearing updates, loops and waiting times.
**/
class WossWpPosition : public WossPosition {

  public:

  /** Default constructor: time_threshold = 1e-5 [s] **/
  WossWpPosition();

  virtual ~WossWpPosition() override = default;
  
  /**
  * Tcl command interpreter: addWayPoint, addLoopPoint, addStartWayPoint,
  * getWaypoint*_/getWpLast*_/getDepth_ accessors.
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command(int argc, const char*const* argv) override;  
  
  /** Fuzzy equivalence check against the last-updated position (no update triggered) **/
  virtual bool isEquivalentTo( const woss::CoordZ& coordz ) override;

  /** Gets the current position, updating the track lazily if stale **/
  virtual woss::CoordZ getLocation() override;

  /** Gets the current vertical orientation [decimal degrees] **/
  virtual double getVerticalOrientation() override;
  
  /** Gets the current bearing [radians] **/
  virtual double getBearing() override;
  
  /** Gets the current speed [m/s] of the active leg **/
  virtual double getSpeed();
  
  
  protected:
  
  
/**
* @brief Single leg of a waypoint track: destination, speed, waiting time and loop control
**/
  class WayPoint {

    public:

    /** Builds a waypoint leg **/
    WayPoint( const woss::CoordZ& destination, double speed = 0.0, double time = HUGE_VAL, int loop_id = INT_MAX, int total_loops = 0 );

    /** Sets the destination coordinate **/
    void setDestination( const woss::CoordZ& dest ) { destination = dest; }
   
    /** Sets the speed [m/s] used to travel this leg **/
    void setSpeed( double s ) { speed = s; }

    /** Sets the waiting time [s] before departing this leg **/
    void setTimeToWait( double t ) { time_to_wait = t; }
    
    /** Sets the loop start waypoint id **/
    void setLoopId( int id ) { loop_to_waypoint_id = id; }
    
    /** Sets the total number of loops **/
    void setTotalLoops( int loops ) { total_loops = loops; }
    
    
    /** Gets the destination coordinate **/
    const woss::CoordZ& getDestination() const { return destination; }  
       
    /** Gets the speed [m/s] used to travel this leg **/
    double getSpeed() const { return speed; }
        
    /** Gets the waiting time [s] **/
    double getTimeToWait() const { return time_to_wait; }
    
    /** Gets the loop start waypoint id **/
    int getLoopId() const { return loop_to_waypoint_id; }
    
    /** Gets the total number of loops **/
    int getTotalLoops() const { return total_loops; }


    /** Validity check: destination valid and leg not (speed 0 with wait 0) **/
    bool isValid() const { return( destination.isValid() && !( speed == 0.0 && time_to_wait == 0.0 ) ); }

    /** <i>true</i> if this waypoint starts a loop **/
    bool hasToLoop() const { return( loop_to_waypoint_id != INT_MAX && total_loops != 0.0 ); }

    /** <i>true</i> if the node waits (speed 0, finite positive wait) **/
    bool hasToWait() const { return( speed == 0.0 && time_to_wait > 0 && time_to_wait != HUGE_VAL ); }
    
    /** <i>true</i> if the node stops here indefinitely (speed 0, infinite wait) **/
    bool hasToStop() const { return( speed == 0.0 && time_to_wait == HUGE_VAL ); } 


    /**
    * Time of arrival [s] at the given destination waypoint, from this leg's departure.
    *
    * @param dest_waypoint the waypoint to reach
    * @returns time of arrival [s] (HUGE_VAL on zero-speed error)
    **/
    virtual double getTimeOfArrival( const WayPoint& dest_waypoint ) const;
    
    /**
    * Interpolated position [CoordZ] along the great circle toward the destination.
    *
    * @param dest_waypoint the waypoint to reach
    * @param time_elapsed elapsed time [s] since departure
    * @returns current position
    **/
    virtual woss::CoordZ getCurrentPosition( const WayPoint& dest_waypoint, double time_elapsed ) const;


    /** Stream output of a waypoint leg **/
    friend std::ostream& operator<<( std::ostream& os, const WayPoint& instance ) {
      os << instance.destination << "; speed = " << instance.speed << "; time to wait = " << instance.time_to_wait
         << "; loop id = " << instance.loop_to_waypoint_id <<"; total loops = " << instance.total_loops;
      return os;
    }
    
    protected:

    /** Destination coordinate of the leg **/
    woss::CoordZ destination;
        
    /** Speed [m/s] used to travel this leg **/
    double speed;
    
    /** Waiting time [s] before departing **/
    double time_to_wait;

    /** Loop start waypoint id (INT_MAX = no loop) **/
    int loop_to_waypoint_id;

    /** Total number of loops (0 = no loop) **/
    int total_loops;

  };
   
  using WayPointVect = std::vector< WayPoint >;
  
  using TimeIdMap = std::map< double, int >;
  using TIMIter = TimeIdMap::iterator;
  using TIMRIter = TimeIdMap::reverse_iterator;
  
  
  /** Update threshold [s]: tracks refresh only when clock advanced more than this **/
  double time_threshold;
  
  /** Simulation time [s] of the last track update **/
  double last_time_update;
  
  /** Current speed [m/s] of the active leg **/
  double current_speed;
  
  /** Waypoint legs in insertion order **/
  WayPointVect waypoint_vect;
  
  /** Cumulative time of arrival [s] → waypoint index map **/
  TimeIdMap timeid_map;
  
  
  /** Updates the position/orientation/speed at simulation time [s] **/
  virtual void update( double now );
  
  /** Recomputes the vertical orientation [decimal degrees] between two positions, clamped **/
  virtual void updateVerticalOrientation( const woss::CoordZ& prev, const woss::CoordZ& curr );
  
  /** Recomputes the bearing [radians] (initial bearing prev→curr) **/
  virtual void updateBearing( const woss::CoordZ& prev, const woss::CoordZ& curr );
  
  
  /**
  * Appends a waypoint leg; returns the cumulative time of arrival [s].
  *
  * @param waypoint the leg to append
  * @returns cumulative time of arrival [s]
  **/
  virtual double addWayPoint( const WayPoint& waypoint );
  
  /**
  * Appends a looping waypoint (repeats the sub-path total_loops times).
  *
  * @param waypoint the loop leg
  * @returns cumulative time of arrival [s]
  **/
  virtual double addLoopPoint( const WayPoint& waypoint );
  
};

#endif /* UNDERWATER_WOSS_WAYPOINT_POSITION_H */

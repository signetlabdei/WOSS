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
 * @file   uw-woss-channel-estimator.h
 * @author Federico Guerra
 *
 * @brief  Provides the interfaces for ChannelEstimator and ChEstimatorPlugIn classes
 *
 * Provides the interfaces for ChannelEstimator and ChEstimatorPlugIn classes
 */


#ifndef CHANNEL_ESTIMATOR_H
#define CHANNEL_ESTIMATOR_H

#include <map>
#include <memory>
#include <plugin.h>
#include <coordinates-definitions.h>
#include <time-arrival-definitions.h>
#include <uw-woss-position.h>


/**
 * @brief Class for channel estimation and averaging
 *
 * ChannelEstimator provides extensible estimation and averaging methods. 
 */
class ChannelEstimator : public TclObject {

  public:

  using RxMap = std::map< woss::CoordZ, std::unique_ptr<woss::TimeArr>, woss::CoordComparator< ChannelEstimator, woss::CoordZ > >;
  using RxMIter = RxMap::iterator;
  using RxMCIter = RxMap::const_iterator;
  using RxMRIter = RxMap::reverse_iterator;
  
  using ChannelMap = std::map< woss::CoordZ, RxMap, woss::CoordComparator< ChannelEstimator, woss::CoordZ > >;
  using ChMapIter = ChannelMap::iterator;
  using ChMapRIter = ChannelMap::reverse_iterator;
    
  using MacToPosMap = std::map< int, WossPosition* >;
  using MacMapIter = MacToPosMap::iterator;
  using MacMapRIter = MacToPosMap::reverse_iterator;
  
  /**
  * Default constructor: binds debug_, avg_coeff_, space_sampling_
  **/
  ChannelEstimator();
  
  virtual ~ChannelEstimator() override = default;
  
  /**
  * Tcl command interpreter.
  * <ul>
  *  <li><b>resetEstimator</b>: clears all channel estimations</li>
  * </ul>
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters (note that argv[0] is the name of the object)
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command(int argc, const char*const* argv) override;
  
  /**
  * Gets the static spatial sampling [m].
  *
  * @returns spatial sampling [m]
  **/
  static double getSpaceSampling() { return space_sampling; }
  
  /**
  * Updates channel estimation for the given tx-rx couple
  *
  * @param tx ns address type of transmitter node
  * @param rx ns address type of receiver node
  * @param curr_channel pointer to new channel value
  */
  virtual void updateEstimation( const woss::CoordZ& tx, const woss::CoordZ& rx, const woss::TimeArr& curr_channel );
 
  /**
  * Returns channel estimation for the given tx-rx couple
  *
  * @param tx ns address type of transmitter node
  * @param rx ns address type of receiver node
  * @returns pointer to a heap-allocated woss::TimeArr channel
  */
  std::unique_ptr<woss::TimeArr> getEstimation( const woss::CoordZ& tx, const woss::CoordZ& rx );

  /**
  * Registers the WossPosition of a node under the given ns-2 MAC address.
  *
  * @param addr ns-2 MAC address
  * @param pos position of the node (owned by Tcl)
  **/
  void addMacAddress( int addr, WossPosition* pos ) { mac_to_pos_map[addr] = pos; }
  
  /**
  * Finds the WossPosition registered under the given ns-2 MAC address.
  *
  * @param addr ns-2 MAC address
  * @returns pointer to the WossPosition, or <i>nullptr</i> if not registered
  **/
  virtual WossPosition* findMacAddress( int addr );
  
  /**
  * Clears all channel estimations.
  *
  * @returns <i>true</i> on success
  **/
  virtual bool resetEstimator();
  
  protected:
  
  /**
  * Static spatial sampling [m] (Tcl space_sampling_): map keys are space-sampled when > 0
  **/
  static double space_sampling;

  /**
  * Map of channel estimations: tx CoordZ → (rx CoordZ → estimated TimeArr)
  **/
  ChannelMap channel_map;

  /**
  * Map of registered nodes: ns-2 MAC address → WossPosition (insertNode)
  **/
  MacToPosMap mac_to_pos_map;

  /**
  * Debug flag mirror (Tcl debug_)
  **/
  double debug_;
  
  /**
  * Exponential averaging coefficient (Tcl avg_coeff_): stored = avg_coeff·stored + (1-avg_coeff)·new; ≤ 0 → replace
  **/
  double avg_coeff;

};

/**
 * @brief Service class for attaching a ChannelEstimator to the node bus
 *
 * ChEstimatorPlugIn allows attaching of a ChannelEstimator instance to the node bus, permitting 
 * cross-layer communications 
 */
class ChEstimatorPlugIn : public PlugIn {

  public:

  /**
  * Default constructor: binds debug_
  **/
  ChEstimatorPlugIn();
  
  virtual ~ChEstimatorPlugIn() override = default;
  
  /**
  * Tcl command interpreter.
  * <ul>
  *  <li><b>setChannelEstimator &lt;tcl object&gt;</b>: links the ChannelEstimator</li>
  *  <li><b>insertNode &lt;mac addr&gt; &lt;WossPosition&gt;</b>: registers a node MAC → position mapping in the estimator</li>
  * </ul>
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters (note that argv[0] is the name of the object)
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command(int argc, const char*const* argv) override;
  
  /**
  * Handles synchronous cross-layer messages: CLMSG_CHANNEL_ESTIMATION (query/update
  * of channel estimations, keyed by MAC addresses) and CLMSG_POSITION_GET_DIST
  * (cartesian distance between two registered nodes).
  *
  * @param m the received ClMessage
  * @returns 0 if handled, otherwise delegates to PlugIn::recvSyncClMsg
  **/
  virtual int recvSyncClMsg(ClMessage* m) override;
  
  protected:
    
  /**
  * Estimator instance attached to the node bus; owned by Tcl (setChannelEstimator)
  **/
  ChannelEstimator* channel_estimator;
  
  /**
  * Debug flag mirror (Tcl debug_)
  **/
  double debug_;

};

#endif /* CHANNEL_ESTIMATOR_H */

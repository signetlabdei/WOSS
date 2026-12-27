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
 * @file   uw-woss-channel.h
 * @author Federico Guerra
 *
 * @brief  Provides the interface for WossChannelModule class 
 *
 * Provides the interface for WossChannelModule class
 */


#ifndef UW_WOSS_CHANNEL_H
#define UW_WOSS_CHANNEL_H


#include <channel-module.h>
#include <underwater.h>
#include <woss-manager.h>


class ChannelEstimator;


/**
 * @brief  WossChannelModule class for channel calculations with WOSS
 *
 * WossChannelModule extends ChannelModule for channel calculations with WOSS
 */
class  WossChannelModule : public ChannelModule {

  public:

  /**
  * Default constructor: binds the Tcl variables; negative defaults of
  * channel_eq_time / channel_max_distance are normalized to HUGE_VAL in the body
  **/
  WossChannelModule();
  
  virtual ~WossChannelModule() override = default;

  /**
  * Tcl command interpreter.
  * <ul>
  *  <li><b>setWossManager &lt;tcl object&gt;</b>: links the woss::WossManager used for the channel queries</li>
  *  <li><b>setChannelEstimator &lt;tcl object&gt;</b>: links the ChannelEstimator updated with each computed channel</li>
  * </ul>
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters (note that argv[0] is the name of the object)
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command(int argc, const char*const* argv) override;

  /**
  * Processes the packet: computes the WOSS channels toward all reachable destination
  * ChSAPs and schedules one packet copy per arrival tap. Frees the packet at the end.
  *
  * @param p pointer to the current Packet being processed
  * @param chsap ChSAP the packet is coming from (skipped among the destinations)
  **/
  virtual void recv(Packet* p, ChSAP* chsap) override;

  protected:

  /**
  * Vector of destination ChSAPs collected by computeCoordZPairVect (same order as
  * the returned CoordZ pair vector)
  **/
  using ChSAPVector = std::vector< ChSAP* >;

  /**
  * SNR equalization threshold [dB] (Tcl channel_eq_snr_threshold_db_)
  **/
  double channel_eq_snr_threshold_db;

  /**
  * Symbol resolution [s] for the coherent sampling (Tcl channel_symbol_resolution_); <= 0 → no sampling
  **/
  double channel_symbol_resolution;

  /**
  * Equalization time window [s] (Tcl channel_eq_time_); negative → HUGE_VAL (no equalization split)
  **/
  double channel_eq_time;

  /**
  * Equalization attenuation [dB] computed in recv() from the threshold, Pt and noise power
  **/
  double channel_eq_attenuation_db;

  /**
  * Maximum receiver distance [m] (Tcl channel_max_distance_); negative → HUGE_VAL (no limit)
  **/
  double channel_max_distance; // [m]

  /**
  * WOSS manager used for the channel queries; owned by Tcl (setWossManager)
  **/
  woss::WossManager* woss_manager;
  
  /**
  * Channel estimator updated with each computed channel; owned by Tcl (setChannelEstimator)
  **/
  ChannelEstimator* channel_estimator;

  /**
  * Underwater noise/propagation model (windspeed, shipping, practical_spreading, prop_speed)
  **/
  Underwater uw;
 
  /**
  * Destination ChSAPs reachable within channel_max_distance
  **/
  ChSAPVector chsap_vector;

  /**
  * Computes the propagation delay [s] between two coordinates using the underwater model.
  *
  * @param s source coordinate
  * @param d destination coordinate
  * @returns propagation delay [s]
  **/
  double getPropDelay( const woss::CoordZ& s, const woss::CoordZ& d);

  /**
  * Builds the (tx, rx) CoordZ pair vector of all reachable destination ChSAPs
  * (within channel_max_distance), skipping the source; fills chsap_vector in the same order.
  *
  * @param dest ChSAP the packet is coming from
  * @returns pair vector for the WOSS query
  **/
  woss::CoordZPairVect computeCoordZPairVect( ChSAP* dest );
  
  /**
  * Computes the simulation frequency pair [Hz] (geometric mean of the spectral mask edges).
  *
  * @param p pointer to the current Packet
  * @returns (f0, f1) pair, both equal to the geometric-mean frequency [Hz]
  **/
  woss::SimFreq computeSimFreq( Packet* p );
  
  /**
  * Queries the WOSS manager for the TimeArr channels of all (tx, rx) pairs.
  *
  * @param coords pair vector from computeCoordZPairVect
  * @param sim_freq simulation frequency pair [Hz]
  * @returns one TimeArr per pair (same order)
  **/
  woss::TimeArrVector computeTimeArrVector( const woss::CoordZPairVect& coords, const woss::SimFreq& sim_freq );
  
  /**
  * Samples/equalizes each channel in place (symbol resolution, attenuation cropping,
  * equalization window) and updates the channel estimator when present.
  *
  * @param coords pair vector (parallel to channels)
  * @param channels channel vector processed in place
  **/
  void checkTimeArrVector( const woss::CoordZPairVect& coords, woss::TimeArrVector& channels );

  /**
  * Schedules one packet copy per arrival tap toward each destination ChSAP, filling
  * hdr_woss (attenuation, frequency, already_processed).
  *
  * @param coords pair vector
  * @param channels processed channels (parallel to coords and chsap_vector)
  * @param sim_freq simulation frequency pair [Hz]
  * @param p packet being processed (copied per tap)
  **/
  void schedulePacketCopies( const woss::CoordZPairVect& coords, const woss::TimeArrVector& channels, const woss::SimFreq& sim_freq, Packet* p );

  /**
  * Releases the channel vector.
  *
  * @param channels channel vector to clear
  **/
  void deleteChannels( woss::TimeArrVector& channels );

};

#endif /* UW_WOSS_CHANNEL_H */

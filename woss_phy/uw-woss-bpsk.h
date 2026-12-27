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


#ifndef UNDERWATER_WOSS_BPSK_H
#define UNDERWATER_WOSS_BPSK_H


/**
 * @file   uw-woss-bpsk.h
 * @author Federico Guerra
 *
 * @brief  Provides the interface for WossMPhyBpsk class 
 *
 * Provides the interface for WossMPhyBpsk class
 */

#include <memory>
#include <underwater-bpsk.h>


static constexpr inline const char* UWWOSSMPHYBPSK_MODNAME = "UWWOSSBPSK";


namespace woss {

  class Transducer;

}


/**
 * @brief  BPSK modulation class with woss::Transducer tx power control
 *
 * UwMPhyBpskTransducer  extends UnderwaterMPhyBpsk adding transducer power computations capabilities.
 */
class UwMPhyBpskTransducer :  public UnderwaterMPhyBpsk {

  public:
    
  /**
  * Default constructor
  **/
  UwMPhyBpskTransducer() = default;

  virtual ~UwMPhyBpskTransducer() override = default;

  /**
  * Tcl command interpreter.
  * <ul>
  *  <li><b>setTransducerType &lt;low freq&gt; &lt;high freq&gt; &lt;type&gt;</b>:
  *      associates the transducer prototype <i>type</i> (taken from the controller's
  *      TransducerHandler) to the frequency interval [low freq, high freq] [Hz]</li>
  * </ul>
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters (note that argv[0] is the name of the object)
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command( int argc, const char*const* argv ) override;

  protected:

  /**
  * Map of transducer prototypes keyed by the frequency interval [Hz] they cover:
  * (low freq, high freq) → transducer
  **/
  using FreqTransducerMap = std::map< std::pair< double, double >, std::shared_ptr<woss::Transducer> >;
  using FTMIter = FreqTransducerMap::iterator;
  using FTMCIter = FreqTransducerMap::const_iterator;
  using FTMRIter = FreqTransducerMap::reverse_iterator;
  using FTMRCIter = FreqTransducerMap::const_reverse_iterator;

  /**
  * Transducer prototypes registered through setTransducerType
  **/
  FreqTransducerMap freq_transd_map;

  /**
  * Computes the energy consumed during transmission: when a valid transducer covers
  * the transmit frequency, adds its electrical power (SPL → power conversion) plus a
  * fixed 2.0 [W] receiver overhead; otherwise falls back to the base implementation.
  *
  * @param Ptx transmit power [uPa]
  * @param duration transmission duration [s]
  * @return consumed energy [J]
  **/
  virtual double consumedEnergyTx( double Ptx, double duration ) override;

  /**
  * Returns the transducer prototype covering the given frequency.
  *
  * @param frequency frequency [Hz]
  * @returns shared pointer to the covering transducer, or <i>nullptr</i> if none
  **/
  virtual std::shared_ptr<woss::Transducer> getTransducer( double frequency ) const;

};


/**
 * @brief  BPSK modulation class with woss::Transducer power control
 *
 * WossMPhyBpsk  extends UwMPhyBpskTransducer replacing old tx power control based on distance.
 */
class WossMPhyBpsk :  public UwMPhyBpskTransducer {

  public:

  /**
  * Default constructor: mac_addr = -1, warn_once = false
  **/
  WossMPhyBpsk();

  virtual ~WossMPhyBpsk() override = default;

  protected:

  /**
  * MAC address [ns-2 address] of this instance, pulled from the MAC layer on demand; -1 until first fetch
  **/
  int mac_addr;

  /**
  * Flag: <i>true</i> once the estimated-SPL-greater-than-max warning has been emitted for this instance
  **/
  bool warn_once;

  /**
  * It sends a synchronous cross-layer message asking for the current channel estimation. Upon valid answer
  * it provides optimal power calculations.
  *
  * @param p pointer to the current Packet being processed
  * @return Tx power in uPa
  */
  virtual double getTxPower( Packet* p ) override;
 
};

#endif /* UNDERWATER_WOSS_BPSK_H */

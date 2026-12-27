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
 * @file   uw-woss-pkt-hdr.h
 * @author Federico Guerra
 *
 * @brief  Definition of hdr_woss, WOSS pkt header
 *
 * Definition of hdr_woss, WOSS pkt header
 */


#ifndef UW_WOSS_PKT_H 
#define UW_WOSS_PKT_H


#define HDR_WOSS(P)      (hdr_woss::access(P))


#include <packet.h>
#include <complex>


/**
 * @brief WOSS packet header
 *
 * struct hdr_woss extends Miracle MPhy header adding new information
 */
typedef struct hdr_woss {


  /**
  * complex attenuation of current Packet, calculated by woss::WossManager
  */
  std::complex<double> attenuation;
  
  /**
  * frequency of calculations
  */
  double frequency;
  
  /**
  * bool that informs WossMPropagation that WossChannelModule has already processed this Packet
  */
  bool already_processed;

  /**
  * Tcl packet-header offset binding slot
  **/
  static int offset_;
   /**
   * Gets a reference to the header offset.
   *
   * @returns the header offset reference
   **/
   static int& offset() { return offset_; }
   /**
   * Accesses the header of a packet.
   *
   * @param p pointer to the Packet
   * @returns pointer to the hdr_woss header
   **/
   static struct hdr_woss* access(const Packet* p) {
    return (struct hdr_woss*)p->access(offset_);
  }
  
} hdr_woss;


#endif /* UW_WOSS_PKT_H */

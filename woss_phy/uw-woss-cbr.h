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
 * @file   uw-woss-cbr.h
 * @author Federico Guerra
 *
 * @brief  Provides the interface for WossCbrModule class 
 *
 * Provides the interface for WossCbrModule class
 */


#ifndef UNDERWATER_WOSS_CBR_H 
#define UNDERWATER_WOSS_CBR_H


#include <cbr-module.h>


class WossCbrModule :  public CbrModule {
  
  public:

  /**
  * Default constructor: first_time_rx = HUGE_VAL, last_time_rx = 0
  **/
  WossCbrModule();
  
  virtual ~WossCbrModule() override = default;
  
  /**
  * Receives a packet, records its rx time (hdr_MPhy::rxtime [s]) as first/last
  * reception instant, then delegates to CbrModule::recv.
  *
  * @param p pointer to the current Packet being processed
  **/
  virtual void recv(Packet*) override;
  
  /**
  * Tcl command interpreter.
  * <ul>
  *  <li><b>getFirstTimeRx</b>: returns the first reception time [s]</li>
  *  <li><b>getLastTimeRx</b>: returns the last reception time [s]</li>
  * </ul>
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters (note that argv[0] is the name of the object)
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command(int argc, const char*const* argv) override;


  protected:
    
  /**
  * First packet reception time [s]; HUGE_VAL until the first reception
  **/
  double first_time_rx;
  
  /**
  * Last packet reception time [s]; 0 until the first reception
  **/
  double last_time_rx;

  /**
  * Updates first_time_rx to the minimum between the given time and the current value.
  *
  * @param time reception time [s]
  **/
  void updateFirstTimeRx(double time);
  
  /**
  * Updates last_time_rx to the maximum between the given time and the current value.
  *
  * @param time reception time [s]
  **/
  void updateLastTimeRx(double time);
  
  /**
  * Gets the first packet reception time.
  *
  * @returns first reception time [s]
  **/
  double getFirstTimeRx() const { return first_time_rx; }
  
  /**
  * Gets the last packet reception time.
  *
  * @returns last reception time [s]
  **/
  double getLastTimeRx() const { return last_time_rx; }

};

#endif /* UNDERWATER_WOSS_CBR_H */

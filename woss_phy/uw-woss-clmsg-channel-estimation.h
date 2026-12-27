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
 * @file   uw-woss-clmsg-channel-estimation.h
 * @author Federico Guerra
 *
 * @brief  Provides the interface for ClMsgChannelEstimation class 
 *
 * Provides the interface for ClMsgChannelEstimation class
 */


#ifndef UW_WOSS_CLMSG_CHANNEL_ESTIMATION_H
#define UW_WOSS_CLMSG_CHANNEL_ESTIMATION_H

#include <memory>
#include <clmessage.h>
#include <time-arrival-definitions.h>


static constexpr inline int CLMSG_CH_ESTIMATION_VERBOSITY = 2;  // verbosity of this message


extern ClMessage_t CLMSG_CHANNEL_ESTIMATION;

/**
 * @brief Class for channel estimation synchronous cross-layer messaging 
 *
 * ClMsgChannelEstimation provides synchronous cross-layer communication for updating and requests 
 * of channel estimation
 */
class ClMsgChannelEstimation : public ClMessage {

  public:

  /**
  * Builds a query message when time_arr is <i>nullptr</i>, otherwise an update message carrying the estimation.
  *
  * @param i transmitter ns-2 MAC address
  * @param j receiver ns-2 MAC address
  * @param time_arr optional channel estimation payload (moved into the message)
  **/
  ClMsgChannelEstimation( int i, int j, std::unique_ptr<woss::TimeArr> time_arr = nullptr );
  
  virtual ~ClMsgChannelEstimation() override = default;
  
  /**
  * Not supported: this message is synchronous-only.
  *
  * @returns <i>nullptr</i> (asserts in debug builds)
  **/
  virtual ClMessage* copy() override;  // copy the message
  

  /**
  * Gets the transmitter ns-2 MAC address.
  *
  * @returns transmitter MAC address
  **/
  int getTx() const { return tx; }
  
  /**
  * Gets the receiver ns-2 MAC address.
  *
  * @returns receiver MAC address
  **/
  int getRx() const { return rx; }
  
  
  /**
  * Sets (moves in) the channel estimation payload; turns the message into an update.
  *
  * @param time_arr channel estimation payload
  **/
  void setTimeArr( std::unique_ptr<woss::TimeArr> time_arr ) { ch_estimation = std::move(time_arr); }
  
  /**
  * Moves out the channel estimation payload (query answer or update).
  *
  * @returns owned TimeArr payload, or <i>nullptr</i> if the message carries none
  **/
  std::unique_ptr<woss::TimeArr> getTimeArr() { return std::move(ch_estimation); }


  /**
  * Checks whether the message is a query (no payload) rather than an update.
  *
  * @returns <i>true</i> if the message is a query
  **/
  bool isQuery() const {return query; }


  protected:
  
    
  /**
  * <i>true</i> for query messages (no payload), <i>false</i> for updates
  **/
  bool query;
   
  /**
  * Transmitter ns-2 MAC address
  **/
  int tx;
  
  /**
  * Receiver ns-2 MAC address
  **/
  int rx;

  /**
  * Channel estimation payload (update messages only)
  **/
  std::unique_ptr<woss::TimeArr> ch_estimation;

};

#endif /* UW_WOSS_CLMSG_CHANNEL_ESTIMATION_H */

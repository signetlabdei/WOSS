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
 * @file   uw-woss-bpsk.cpp
 * @author Federico Guerra
 *
 * @brief  Provides the implementation of WossMPhyBpsk class 
 *
 * Provides the implementation of WossMPhyBpsk class 
 */


#include <iostream>
#include "uw-woss-bpsk.h"
#include <mac.h>
#include <uwlib.h>
#include <woss-manager.h>
#include <definitions-handler.h>
#include <transducer-definitions.h>
#include <transducer-handler.h>
#include <woss-controller.h>
#include <phymac-clmsg.h> 
#include "uw-woss-clmsg-channel-estimation.h"
#include "uw-woss-channel-estimator.h"


static class UwMPhyBpskTransducerClass : public TclClass {
public:
  UwMPhyBpskTransducerClass() : TclClass("Module/MPhy/BPSK/Underwater/Transducer") {}
  TclObject* create(int, const char*const*) {
    return (new UwMPhyBpskTransducer);
  }
} class_UwMPhyBpskTransducer;


static class WossMPhyBpskClass : public TclClass {
public:
  WossMPhyBpskClass() : TclClass("WOSS/Module/MPhy/BPSK") {}
  TclObject* create(int, const char*const*) {
    return (new WossMPhyBpsk);
  }
} class_WossMPhyBpsk;


int UwMPhyBpskTransducer::command(int argc, const char*const* argv) {
  if( argc == 5 ) {
    if(strcasecmp(argv[1], "setTransducerType") == 0) {
       
      if (debug_)
        std::cout << NOW << "  UwMPhyBpskTransducer::command() setTransducerType called, low freq " << argv[2]
                  << "; high freq " << argv[3] << "; type " << argv[4] << std::endl;

      freq_transd_map[std::make_pair( atof(argv[2]), atof(argv[3]) )] = 
              std::move( woss::SWossController::instance().getTransducerHandler()->getValue( argv[4] ) );

      return TCL_OK;
    }
  }
  return UnderwaterMPhyBpsk::command(argc, argv);
}

std::shared_ptr<woss::Transducer> UwMPhyBpskTransducer::getTransducer( double frequency ) const {
  if ( freq_transd_map.empty() ) 
    return nullptr;

  for ( const auto&  it : freq_transd_map ) {
    if ( frequency >= it.first.first && frequency <= it.first.second ) {

      if (debug_) 
        std::cout << NOW << "  UwMPhyBpskTransducer::getTransducer() frequency " << frequency << " is in " 
             << it.first.first << ", " << it.first.second << "; transducer = " 
             << it.second->getTypeName() << std::endl;

      return it.second;
    }
  }
  return nullptr;
}

double UwMPhyBpskTransducer::consumedEnergyTx( double Ptx, double duration ) {
  double frequency = spectralmask_->getFreq();
//   double bwidth = spectralmask_->getBandwidth();

  if ( CentralFreqOptimization_ ) 
    frequency = txsmask.getFreq();

//   if ( BandwidthOptimization_ ) 
//     bwidth = txsmask.getBandwith();

  auto transducer = getTransducer( frequency );

  if ( transducer != nullptr && transducer->isValid() ) {
    double fixed_rx = 2.0;

    double Power = transducer->getPowerFromSPL( frequency, 10.0 * std::log10( Ptx ) );

    if (debug_) 
      std::cout << NOW << "  UwMPhyBpskTransducer::consumedEnergyTx() transducer = " << transducer->getTypeName()
           << "; SPL = " << 10.0 * std::log10( Ptx ) << "; power = " << Power << std::endl;

    return ( (Power + fixed_rx) * duration );
  }
  else return UnderwaterMPhyBpsk::consumedEnergyTx(Ptx, duration);
}


WossMPhyBpsk::WossMPhyBpsk()
: mac_addr(-1),
  warn_once(false)
{
}


double WossMPhyBpsk::getTxPower(Packet* p) {
  if ( SPLOptimization_ ) {
    if (debug_) {
      ClMsgPhy2MacAddr msg;
      sendSyncClMsg(&msg);
      mac_addr = msg.getAddr();
    }

    double frequency = spectralmask_->getFreq();
//     double bwidth = spectralmask_->getBandwidth();

    if ( CentralFreqOptimization_ ) 
      frequency = txsmask.getFreq();

//     if ( BandwidthOptimization_ ) 
//       bwidth = txsmask.getBandwith();
    
    auto transducer = getTransducer( frequency );

    double max_SPL = MaxTxSPL_dB_;
    if ( transducer != nullptr && transducer->isValid() ) {
      max_SPL = std::min( MaxTxSPL_dB_, transducer->getMaxSPL( frequency ) );

      if (debug_)
        std::cout << NOW << "  WossMPhyBpsk(" << mac_addr << ")::getTxPower() MaxTxSPL_dB_ = " << MaxTxSPL_dB_
             << "; max transducer SPL = " << transducer->getMaxSPL( frequency ) << std::endl;
    }
    
//     hdr_cmn* ch = HDR_CMN(p);
    hdr_mac* mach = HDR_MAC(p);
  
    ClMsgChannelEstimation m ( mach->macSA(), mach->macDA() );
    sendSyncClMsg(&m);
    auto channel = m.getTimeArr();

    if (channel == nullptr) {  
      if (debug_) 
        std::cout << NOW << "  WossMPhyBpsk(" << mac_addr << ")::getTxPower() no estimation info, tx at max power = " 
             << max_SPL << std::endl;

      return std::pow( 10.0, max_SPL / 10.0 );
    }
    else {
      hdr_cmn* ch = HDR_CMN(p);

      auto press_temp = woss::SDefHandler::instance().createPressure( *channel );

      double attenuation = std::pow( press_temp->abs(), 2.0 );

      if ( attenuation <= 0.0 ) {
        if (debug_) 
          std::cout << NOW << "  WossMPhyBpsk(" << mac_addr << ")::getTxPower() no reception possible, tx at max power = " 
               << max_SPL << std::endl;

        return std::pow( 10.0, max_SPL / 10.0 );
      }
      
      double Ptx = woss_uwlib_Ptx_for_PER( spectralmask_->getFreq() / 1000.0, spectralmask_->getBandwidth() / 1000.0, attenuation, PER_target_, 8.0*ch->size(), RxSnrPenalty_dB_ );
      Ptx = Ptx * std::pow(10.0, TxSPLMargin_dB_ / 10.0);

     if (debug_) 
      std::cout << NOW << "  WossMPhyBpsk(" << mac_addr << ")::getTxPower() SPL from formula and after SPL margin = " 
           << 10.0*std::log10(Ptx) << std::endl;
  //     //sanity check
  //     double per = uwlib_PER(dist/1000.0, 10*log10(Ptx), 8*ch->size(), RxSnrPenalty_dB_);
  //     std::cerr << " per= " << per
  //     << " pertarget= " << PER_target_
  //     << " Ptx= " << Ptx
  //     << std::endl;
      
      if ( (10.0*log10(Ptx) > max_SPL) && !warn_once ) {
        if (!debug_) {
          ClMsgPhy2MacAddr msg;
          sendSyncClMsg(&msg);
          mac_addr = msg.getAddr();
        }

        std::cerr << NOW << "  WossMPhyBpsk(" << mac_addr << ")::getTxPower() WARNING estimated SPL = " 
             << 10.0 * std::log10( Ptx ) << " dB for PER = " << PER_target_ 
             << " is greater than Max Tx SPL = " << max_SPL << " dB" << std::endl;

        warn_once = true;
      }

      Ptx = std::min(Ptx, pow( 10.0, max_SPL / 10.0 ) );
      Ptx = std::max(Ptx, pow( 10.0, MinTxSPL_dB_ / 10.0 ) );

      if (debug_) 
        std::cout << NOW << "  WossMPhyBpsk(" << mac_addr << ")::getTxPower() final spl = " 
             << 10.0 * std::log10( Ptx ) << std::endl;

      return Ptx;
    }
  }
  return std::pow( 10.0, MaxTxSPL_dB_ / 10.0 );
}

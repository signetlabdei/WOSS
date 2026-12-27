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
 * @file   bellhop-creator-tcl.cpp
 * @author Federico Guerra
 * 
 * @brief Provides the implementation of woss::BellhopCreator class
 *
 * Provides the implementation of the woss::BellhopCreator class
 */


#ifdef WOSS_NS_MIRACLE_SUPPORT  

#include <memory>
#include "bellhop-creator-tcl.h"


using namespace woss;


static class BellhopCreatorClass : public TclClass {
public:
  BellhopCreatorClass() : TclClass("WOSS/Creator/Bellhop") {}
  TclObject* create(int, const char*const*) {
    return (new BellhopCreatorTcl());
  }
} class_BellhopCreatorClass;


BellhopCreatorTcl::BellhopCreatorTcl() 
: BellhopCreator(),
  debug_(0.0),
  woss_debug_(0.0),
  woss_clean_workdir_(0.0),
  bellhop_arr_syntax_(0),
  bellhop_shd_syntax_(0)
{ 
  bind( "total_range_steps", &cctotal_range_steps.accessAllLocations() );
  bind( "tx_min_depth_offset", &cctx_min_depth_offset.accessAllLocations() );
  bind( "tx_max_depth_offset", &cctx_max_depth_offset.accessAllLocations() );
  bind( "tx_min_x_offset", &cctx_min_x_offset.accessAllLocations() );
  bind( "tx_max_x_offset", &cctx_max_x_offset.accessAllLocations() );
  bind( "tx_min_y_offset", &cctx_min_y_offset.accessAllLocations() );
  bind( "tx_max_y_offset", &cctx_max_y_offset.accessAllLocations() );
  bind( "total_transmitters", &cctotal_transmitters.accessAllLocations() );
  bind( "total_rx_depths", &cctotal_rx_depths.accessAllLocations() );
  bind( "rx_min_depth_offset", &ccrx_min_depth_offset.accessAllLocations() );
  bind( "rx_max_depth_offset", &ccrx_max_depth_offset.accessAllLocations() );
  bind( "total_rx_ranges", &cctotal_rx_ranges.accessAllLocations() );
  bind( "rx_min_range_offset", &ccrx_min_range_offset.accessAllLocations() );
  bind( "rx_max_range_offset", &ccrx_max_range_offset.accessAllLocations() );
  bind( "total_rays", &cctotal_rays.accessAllLocations() );
  bind( "min_angle", &ccangles_map.accessAllLocations().min_angle );
  bind( "max_angle", &ccangles_map.accessAllLocations().max_angle );
  bind( "ssp_depth_precision", &ccssp_depth_precision.accessAllLocations() );
  bind( "normalized_ssp_depth_steps", &ccnormalized_ssp_depth_steps.accessAllLocations() );
  bind( "box_depth", &ccbox_depth.accessAllLocations() );
  bind( "box_range", &ccbox_range.accessAllLocations() );
  bind( "box_x_3d",       &ccbox_x_3d.accessAllLocations() );
  bind( "box_y_3d",       &ccbox_y_3d.accessAllLocations() );
  bind( "y_range_3d",     &ccy_range_3d.accessAllLocations() );
  bind( "y_steps_3d",     &ccy_steps_3d.accessAllLocations() );
  bind( "min_theta_rx_3d",   &ccmin_theta_rx_3d.accessAllLocations() );
  bind( "max_theta_rx_3d",   &ccmax_theta_rx_3d.accessAllLocations() );
  bind( "theta_steps_rx_3d",    &cctotal_theta_steps_rx_3d.accessAllLocations() );
  bind( "min_beta_tx_3d",   &ccmin_beta_tx_3d.accessAllLocations() );
  bind( "max_beta_tx_3d",   &ccmax_beta_tx_3d.accessAllLocations() );
  bind( "beta_steps_3d",    &cctotal_beta_steps_3d.accessAllLocations() );
  bind( "woss_debug", &woss_debug_);
  bind( "debug", &debug_);  
  bind( "woss_clean_workdir", &woss_clean_workdir_);  
  bind( "frequency_step", &ccfrequency_step.accessAllLocations());
  bind( "evolution_time_quantum", &ccevolution_time_quantum.accessAllLocations());
  bind( "total_runs", &cctotal_runs.accessAllLocations());
  bind( "bellhop_arr_syntax", &bellhop_arr_syntax_);
  bind( "bellhop_shd_syntax", &bellhop_shd_syntax_); 
  
  if ( ccfrequency_step.accessAllLocations() <= 0.0 ) 
    ccfrequency_step.accessAllLocations() = WOSS_CREATOR_MAX_FREQ_STEP;
  
  woss_debug = (bool) woss_debug_;
  debug = (bool) debug_;
  woss_clean_workdir = (bool) woss_clean_workdir_;
  bellhop_arr_syntax = (BellhopArrSyntax) bellhop_arr_syntax_;
  bellhop_shd_syntax = (BellhopShdSyntax) bellhop_shd_syntax_;
  updateDebugFlag();  
}


int BellhopCreatorTcl::command( int argc, const char*const* argv ) {
  Tcl& tcl = Tcl::instance();

 if ( argc == 16 ) {
    if(strcasecmp(argv[1], "setSimulationTimes") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCSimTime::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {}); // we supply a custom deleter that does nothing since ownership is within TCL object

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCSimTime::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccsimtime_map.replace( SimTime( Time( atoi(argv[4]), atoi(argv[5]), atoi(argv[6]), atoi(argv[7]), atoi(argv[8]), atoi(argv[9]) ),
                                      Time( atoi(argv[10]), atoi(argv[11]), atoi(argv[12]), atoi(argv[13]), atoi(argv[14]), atoi(argv[15]) ) ), 
                             tx_shr, rx_shr);
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setSimulationTimes called, " << "; start day = " << atoi(argv[4]) << "; start month = "
                    << atoi(argv[5]) << "; start year = " << atoi(argv[6]) << "; start hours = " << atoi(argv[7]) << "; start mins = " 
                    << atoi(argv[8]) << "; start secs = " << atoi(argv[9]) << "; end day = " << atoi(argv[10]) << "; end month = " 
                    << atoi(argv[11]) << "; end year = " << atoi(argv[12]) << "; end hours = " << atoi(argv[13]) << "; end mins = "
                    << atoi(argv[14]) << "; end secs = " << atoi(argv[15]) << std::endl;

      return TCL_OK;
    }
  }
  if ( argc == 9 ) {
    if(strcasecmp(argv[1], "setCustomTransducerType") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCTransducer::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

  
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCTransducer::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctransducer.replace( CustomTransducer(argv[4], 0.0, atof(argv[5]), atof(argv[6]), atof(argv[7]), atof(argv[8]) ) , tx_shr, rx_shr );
    
      return TCL_OK; 
    }
  }
  else if ( argc == 6 ) {
    if(strcasecmp(argv[1], "setCustomAngles") == 0) {  
      if (debug)
        std::cout << "BellhopCreatorTcl::command() setCustomAngles called "
                    << "; min angle = " << atof(argv[4]) << "; max_angle = " << atof(argv[5]) 
                    << std::endl;

      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCAngles::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCAngles::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});

      ccangles_map.replace( CustomAngles(atof(argv[4]), atof(argv[5])), tx_shr, rx_shr );

      return TCL_OK;
    }
  }  
  else if ( argc == 5 ) {
    if(strcasecmp(argv[1], "setBellhopMode") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCString::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCString::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});

      ccbellhop_mode.replace( argv[4], tx_shr, rx_shr );

      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBeamOptions") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCString::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCString::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccbeam_options.replace( argv[4], tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBathymetryType") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCString::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCString::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccbathymetry_type.replace( argv[4], tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBathymetryMethod") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCString::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCString::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccbathymetry_method.replace( argv[4], tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setAltimetryType") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCString::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCString::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccaltimetry_type.replace( argv[4], tx_shr, rx_shr );
      
      return TCL_OK;
    }    
    else if(strcasecmp(argv[1], "setRangeSteps") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      const int req_value = atoi(argv[4]);
      const int eff_value = ACToolboxWoss::normalizeRangeSteps( req_value );
      warnStepsNormalized( "BellhopCreatorTcl::setRangeSteps", req_value, eff_value );

      cctotal_range_steps.replace( eff_value, tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setTotalTransmitters") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctotal_transmitters.replace( atoi(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }    
    else if(strcasecmp(argv[1], "setTxMinDepthOffset") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctx_min_depth_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setTxMaxDepthOffset") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctx_max_depth_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    } 
    else if(strcasecmp(argv[1], "setRxTotalDepths") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctotal_rx_depths.replace( atoi(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }    
    else if(strcasecmp(argv[1], "setRxMinDepthOffset") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});

      ccrx_min_depth_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    } 
    else if(strcasecmp(argv[1], "setRxMaxDepthOffset") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccrx_max_depth_offset.replace( atof(argv[4]), tx_shr, rx_shr );

      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setRxTotalRanges") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctotal_rx_ranges.replace( atoi(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setRxMinRangeOffset") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccrx_min_range_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setRxMaxRangeOffset") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccrx_max_range_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setRaysNumber") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctotal_rays.replace( atoi(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setSSPDepthPrecision") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccssp_depth_precision.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }    
    else if(strcasecmp(argv[1], "setNormalizedSSPDepthSteps") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccnormalized_ssp_depth_steps.replace( atoi(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    } 
    else if(strcasecmp(argv[1], "setBoxDepth") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccbox_depth.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBoxRange") == 0) { 
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccbox_range.replace( atof(argv[4]), tx_shr, rx_shr );
      
      return TCL_OK;
    }       

    else if(strcasecmp(argv[1], "setBoxX3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccbox_x_3d.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setBoxX3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBoxY3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccbox_y_3d.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setBoxY3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setYRange3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccy_range_3d.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setYRange3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setMinThetaRx3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccmin_theta_rx_3d.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setMinThetaRx3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setMaxThetaRx3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccmax_theta_rx_3d.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setMaxThetaRx3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setThetaStepsRx3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      const int req_value = atoi(argv[4]);
      const int eff_value = ACToolboxWoss::normalizeThetaSteps3D( req_value );
      warnStepsNormalized( "BellhopCreatorTcl::setThetaStepsRx3D", req_value, eff_value );

      cctotal_theta_steps_rx_3d.replace( eff_value, tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setThetaStepsRx3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setMinBetaTx3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccmin_beta_tx_3d.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setMinBetaTx3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setMaxBetaTx3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccmax_beta_tx_3d.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setMaxBetaTx3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBetaStepsTx3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      const int req_value = atoi(argv[4]);
      const int eff_value = ACToolboxWoss::normalizeThetaSteps3D( req_value );
      warnStepsNormalized( "BellhopCreatorTcl::setBetaStepsTx3D", req_value, eff_value );

      cctotal_beta_steps_3d.replace( eff_value, tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setBetaStepsTx3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }

    else if(strcasecmp(argv[1], "setYSteps3D") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      const int req_value = atoi(argv[4]);
      const int eff_value = ACToolboxWoss::normalizeYSteps3D( req_value );
      warnStepsNormalized( "BellhopCreatorTcl::setYSteps3D", req_value, eff_value );

      ccy_steps_3d.replace( eff_value, tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setYSteps3D called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setTxMinXOffset") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctx_min_x_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setTxMinXOffset called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setTxMaxXOffset") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctx_max_x_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setTxMaxXOffset called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setTxMinYOffset") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctx_min_y_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setTxMinYOffset called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setTxMaxYOffset") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;
      
      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});
      
      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctx_max_y_offset.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setTxMaxYOffset called, value = " << argv[4] << std::endl;
      
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setTotalRuns") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCInt::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCInt::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      cctotal_runs.replace( atoi(argv[4]), tx_shr, rx_shr );
      
      if (debug) std::cout << "BellhopCreatorTcl::command() setTotalRuns called, value = " << argv[4] << std::endl;
      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setEvolutionTimeQuantum") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccevolution_time_quantum.replace( atof(argv[4]), tx_shr, rx_shr );

      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setEvolutionTimeQuantum called, value = " << argv[4] << std::endl;

      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setFrequencyStep") == 0) {
      Location* tx = nullptr;
      std::shared_ptr<Location> tx_shr;
      Location* rx = nullptr;
      std::shared_ptr<Location> rx_shr;

      tx = dynamic_cast< Location* >( tcl.lookup(argv[2]) );
      if (!tx ) 
        tx_shr = CCDouble::ALL_LOCATIONS;
      else
        tx_shr = std::shared_ptr<Location> (tx, [](Location* ptr) {});

      rx = dynamic_cast< Location* >( tcl.lookup(argv[3]) );
      if (!rx ) 
        rx_shr = CCDouble::ALL_LOCATIONS;
      else
        rx_shr = std::shared_ptr<Location> (rx, [](Location* ptr) {});
      
      ccfrequency_step.replace( atof(argv[4]), tx_shr, rx_shr );
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setFrequencyStep called, value = " << argv[4] << std::endl;

      return TCL_OK;
    }
  }
  else if ( argc == 3 ) {
    if(strcasecmp(argv[1], "setWorkDirPath") == 0) {
      
      work_dir_path = argv[2];
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setWorkDirPath called, work dir path = " << work_dir_path << std::endl;

      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBellhopPath") == 0) { 

      bellhop_path = argv[2];
      if (bellhop_path != "" ) 
        bellhop_path += "/";
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setBellhopPath called, path = " << argv[2] << std::endl;

      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBellhopBinName") == 0) { 

      bellhop_bin_name = argv[2];
      
      if (debug) 
        std::cout << "BellhopCreatorTcl::command() setBellhopBinName called, bin name = " << argv[2] << std::endl;

      return TCL_OK;
    }
    else if(strcasecmp(argv[1], "setBellhopModel") == 0) {
      if (strcasecmp(argv[2], "2D") == 0)
        setBellhopModel( BellhopModel::BELLHOP_2D );
      else if (strcasecmp(argv[2], "3D") == 0)
        setBellhopModel( BellhopModel::BELLHOP_3D );
      else if (strcasecmp(argv[2], "N2D") == 0)
        setBellhopModel( BellhopModel::BELLHOP_N2D );
      else {
        std::cerr << "BellhopCreatorTcl::command() setBellhopModel() ERROR: invalid mode '" << argv[2]
                  << "' (use 2D, 3D or N2D)" << std::endl;
        return TCL_ERROR;
      }
      if (debug)
        std::cout << "BellhopCreatorTcl::command() setBellhopModel called, mode = " << argv[2] << std::endl;
      return TCL_OK;
    }
  }
  return( TclObject::command(argc,argv) );
}

#endif // WOSS_NS_MIRACLE_SUPPORT

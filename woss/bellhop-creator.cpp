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
 * @file   bellhop-creator.cpp
 * @author Federico Guerra
 * 
 * @brief Provides the implementation of woss::BellhopCreator class
 *
 * Provides the implementation of the woss::BellhopCreator class
 */


#include <definitions-handler.h>
#include <transducer-handler.h>
#include "bellhop-creator.h"


using namespace woss;


BellhopCreator::BellhopCreator() 
: WossCreator(),
  use_thorpe_att(true),
  bellhop_path(),
  bellhop_bin_name(BellhopWoss::WOSS_BELLHOP_BIN_NAME),
  bellhop_arr_syntax(BellhopArrSyntax::BELLHOP_CREATOR_ARR_FILE_INVALID),
  bellhop_shd_syntax(BellhopShdSyntax::BELLHOP_CREATOR_SHD_FILE_INVALID),
  ccbellhop_mode(),
  ccbeam_options(),
  ccbathymetry_type(),
  ccbathymetry_method(),
  ccaltimetry_type(),
  ccangles_map(),
  cctotal_range_steps(),
  cctotal_transmitters(),
  cctx_min_depth_offset(),
  cctx_max_depth_offset(),
  cctx_min_x_offset(),
  cctx_max_x_offset(),
  cctx_min_y_offset(),
  cctx_max_y_offset(),
  cctotal_rx_depths(),
  ccrx_min_depth_offset(),
  ccrx_max_depth_offset(),
  cctotal_rx_ranges(),
  ccrx_min_range_offset(),
  ccrx_max_range_offset(),
  cctotal_rays(),
  ccssp_depth_precision(),
  ccnormalized_ssp_depth_steps(),
  cctransducer(),
  ccbox_depth(),
  ccbox_range(),
  bellhop_model_type(BellhopModel::BELLHOP_2D),
  ccmin_theta_rx_3d(),
  ccmax_theta_rx_3d(),
  cctotal_theta_steps_rx_3d(),
  ccmin_beta_tx_3d(),
  ccmax_beta_tx_3d(),
  cctotal_beta_steps_3d(),
  ccbox_x_3d(),
  ccbox_y_3d(),
  ccy_range_3d(),
  ccy_steps_3d()
{ 
  BellhopCreator::updateDebugFlag();
  cctransducer.accessAllLocations() = CustomTransducer();
  ccmin_theta_rx_3d.accessAllLocations() = 0.0;
  ccmax_theta_rx_3d.accessAllLocations() = 360.0;
  // 3 = the Tcl creator default (uw-woss-phy-defaults.tcl) and the smallest odd bearing fan the
  // Dec-2026 Bellhop release accepts for field calculations (see ACToolboxWoss::normalizeThetaSteps3D).
  cctotal_theta_steps_rx_3d.accessAllLocations() = 3;
  ccmin_beta_tx_3d.accessAllLocations() = 0.0;
  ccmax_beta_tx_3d.accessAllLocations() = 360.0;
  cctotal_beta_steps_3d.accessAllLocations() = 3;
  ccbox_x_3d.accessAllLocations() = -1.0;
  ccbox_y_3d.accessAllLocations() = -1.0;
  ccy_range_3d.accessAllLocations() = 0.0;
  ccy_steps_3d.accessAllLocations() = 1;
}


void BellhopCreator::updateDebugFlag() {
  ccangles_map.setDebug(debug);
  ccbellhop_mode.setDebug(debug);
  ccbeam_options.setDebug(debug);
  ccbathymetry_type.setDebug(debug);
  ccbathymetry_method.setDebug(debug);
  ccaltimetry_type.setDebug(debug);
  cctotal_range_steps.setDebug(debug);
  cctotal_transmitters.setDebug(debug);
  cctx_min_depth_offset.setDebug(debug);
  cctx_max_depth_offset.setDebug(debug);
  cctx_min_x_offset.setDebug(debug);
  cctx_max_x_offset.setDebug(debug);
  cctx_min_y_offset.setDebug(debug);
  cctx_max_y_offset.setDebug(debug);
  cctotal_rx_depths.setDebug(debug);
  ccrx_min_depth_offset.setDebug(debug);
  ccrx_max_depth_offset.setDebug(debug);
  cctotal_rx_ranges.setDebug(debug);
  ccrx_min_range_offset.setDebug(debug);
  ccrx_max_range_offset.setDebug(debug);
  cctotal_rays.setDebug(debug);
  ccssp_depth_precision.setDebug(debug);
  ccnormalized_ssp_depth_steps.setDebug(debug);
  cctransducer.setDebug(debug);  

  ccmin_theta_rx_3d.setDebug(debug);
  ccmax_theta_rx_3d.setDebug(debug);
  cctotal_theta_steps_rx_3d.setDebug(debug);
  ccmin_beta_tx_3d.setDebug(debug);
  ccmax_beta_tx_3d.setDebug(debug);
  cctotal_beta_steps_3d.setDebug(debug);
  ccbox_x_3d.setDebug(debug);
  ccbox_y_3d.setDebug(debug);
  ccy_range_3d.setDebug(debug);
  ccy_steps_3d.setDebug(debug);
    
  WossCreator::updateDebugFlag();
}


std::unique_ptr<Woss> const BellhopCreator::createWoss( const CoordZ& tx, const CoordZ& rx, double start_frequency, double end_frequency ) const {
  SimTime time = getSimTime( tx, rx );
  assert( time.start_time.isValid() && time.end_time.isValid() );

  auto ret_value = std::make_unique<BellhopWoss>( tx, rx, time.start_time, time.end_time, start_frequency, end_frequency, getFrequencyStep() );
  if (initializeBhWoss(*ret_value) == false) {
    assert(false);
  }
  return ret_value;
}


bool BellhopCreator::initializeWoss( Woss& woss_ref ) const {
  return( WossCreator::initializeWoss(woss_ref) && woss_ref.initialize() );
}


bool BellhopCreator::initializeBhWoss( BellhopWoss& woss_ref ) const {
  assert( !ccbellhop_mode.isEmpty() && !ccbathymetry_type.isEmpty() && !ccbeam_options.isEmpty() 
          && !ccaltimetry_type.isEmpty() );

  const CoordZ& tx = woss_ref.getTxCoordZ(); 
  const CoordZ& rx = woss_ref.getRxCoordZ();
  CustomTransducer transducer_params = cctransducer.get( tx, rx );

  /*
   * The step counts can also arrive through the generic TCL variable binding
   * ("WOSS/Creator/Bellhop set total_range_steps ...", "set y_steps_3d ...", "set theta_steps_rx_3d
   * ..."), which writes the containers directly and therefore bypasses the validating setters.
   * Normalize them here, at the single point where every configuration path converges, so the
   * grid always gets a usable value and any substitution is reported.
   */
  const int req_range_steps = cctotal_range_steps.get( tx, rx );
  const int eff_range_steps = ACToolboxWoss::normalizeRangeSteps( req_range_steps );
  warnStepsNormalized( "BellhopCreator::initializeBhWoss()->setRangeSteps", req_range_steps, eff_range_steps );

  const int req_y_steps = ccy_steps_3d.get( tx, rx );
  const int eff_y_steps = ACToolboxWoss::normalizeYSteps3D( req_y_steps );
  warnStepsNormalized( "BellhopCreator::initializeBhWoss()->setYSteps3D", req_y_steps, eff_y_steps );

  const int req_theta_steps = cctotal_theta_steps_rx_3d.get( tx, rx );
  const int eff_theta_steps = ACToolboxWoss::normalizeThetaSteps3D( req_theta_steps );
  warnStepsNormalized( "BellhopCreator::initializeBhWoss()->setThetaStepsRx3D", req_theta_steps, eff_theta_steps );

  const int req_beta_steps = cctotal_beta_steps_3d.get( tx, rx );
  const int eff_beta_steps = ACToolboxWoss::normalizeThetaSteps3D( req_beta_steps );
  warnStepsNormalized( "BellhopCreator::initializeBhWoss()->setBetaStepsTx3D", req_beta_steps, eff_beta_steps );
      
  woss_ref.setThorpeAttFlag(use_thorpe_att)
          .setTotalTransmitters(cctotal_transmitters.get( tx, rx ))
          .setTxMinDepthOffset(cctx_min_depth_offset.get( tx, rx ))
          .setTxMaxDepthOffset(cctx_max_depth_offset.get( tx, rx ))
          .setTxMinXOffset(cctx_min_x_offset.get( tx, rx ))
          .setTxMaxXOffset(cctx_max_x_offset.get( tx, rx ))
          .setTxMinYOffset(cctx_min_y_offset.get( tx, rx ))
          .setTxMaxYOffset(cctx_max_y_offset.get( tx, rx ))
          .setRxTotalDepths(cctotal_rx_depths.get( tx, rx ))
          .setRxMinDepthOffset(ccrx_min_depth_offset.get( tx, rx ))
          .setRxMaxDepthOffset(ccrx_max_depth_offset.get( tx, rx ))
          .setRxTotalRanges(cctotal_rx_ranges.get( tx, rx ))
          .setRxMinRangeOffset(ccrx_min_range_offset.get( tx, rx ))
          .setRxMaxRangeOffset(ccrx_max_range_offset.get( tx, rx ))
          .setRaysNumber(cctotal_rays.get( tx, rx ))
          .setBoxDepth(ccbox_depth.get(tx, rx))
          .setBoxRange(ccbox_range.get(tx, rx))
          .setMinAngle(ccangles_map.get( tx, rx ).min_angle)
          .setMaxAngle(ccangles_map.get( tx, rx ).max_angle)
          .setTransducer(transducer_handler->getValue(transducer_params.type))
          .setBeamPatternParam(transducer_params.initial_bearing, transducer_params.initial_vert_rotation,
                              transducer_params.initial_horiz_rotation,
                                transducer_params.multiply_costant, transducer_params.add_costant )
          .setTransformSSPDepthSteps(ccnormalized_ssp_depth_steps.get( tx, rx ))
          .setBellhopPath(bellhop_path)
          .setBellhopBinName(bellhop_bin_name)
          .setBellhopArrSyntax(bellhop_arr_syntax)
          .setBellhopShdSyntax(bellhop_shd_syntax)
          .setBathymetryType(ccbathymetry_type.get( tx, rx ))
          .setBathymetryMethod(ccbathymetry_method.get( tx, rx))
          .setAltimetryType(ccaltimetry_type.get( tx, rx ))
          .setBhMode(ccbellhop_mode.get( tx, rx ))
          .setBeamOptions(ccbeam_options.get( tx, rx ))
          .setBellhopModel(bellhop_model_type)
          .setBoxX3D(ccbox_x_3d.get(tx, rx))
          .setBoxY3D(ccbox_y_3d.get(tx, rx))
          .setYRange3D(ccy_range_3d.get(tx, rx))
          .setYSteps3D(eff_y_steps)
          .setSSPDepthPrecision(ccssp_depth_precision.get( tx, rx ))
          .setRangeSteps(eff_range_steps)
          .setMinThetaRx3D(ccmin_theta_rx_3d.get(tx, rx))
          .setMaxThetaRx3D(ccmax_theta_rx_3d.get(tx, rx))
          .setThetaStepsRx3D(eff_theta_steps)
          .setMinBetaTx3D(ccmin_beta_tx_3d.get(tx, rx))
          .setMaxBetaTx3D(ccmax_beta_tx_3d.get(tx, rx))
          .setBetaStepsTx3D(eff_beta_steps);

  return( initializeWoss( woss_ref ) );
}

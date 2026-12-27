# WOSS - World Ocean Simulation System -
#
# Copyright (C) 2009 2027 Federico Guerra 
# and regents of the SIGNET lab, University of Padova
#
# Author: Federico Guerra - WOSS@guerra-tlc.com
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation;
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

# @file     test_aloha_no_dbs_cave.tcl
# @author   Federico Guerra
# @brief    2D/3D ALOHA cave sample: 4 nodes inside a cave, sink in open sea

# Module libraries

load libMiracle.so
load libmiraclecbr.so
load libmphy.so
load libmmac.so
load libMiracleBasicMovement.so
load libMiracleIp.so
load libMiracleIpRouting.so
load libmiracleport.so
load libmll.so

load libUwmStd.so
load libWOSS.so
load libWOSSPhy.so


# load libmlltracer.so
load libcbrtracer.so
load libUwmStdPhyBpskTracer.so

#############################

#######################

set ns [new Simulator]
$ns use-Miracle

######################################
# global allocations & misc options
######################################

set opt(start_clock) [clock seconds]

set opt(start_lat)     42.59 
set opt(start_long)    10.125
set opt(nn)            4
set opt(pktsize)       512
set opt(cbr_period)    400
set opt(stoptime)      100000.0
set opt(rep_num)       10

#sink depth [m]
set opt(sink_depth)           5.5
set opt(sink_min_angle)       0.0
set opt(sink_max_angle)       90.0

set opt(node_min_angle)       -89.0
set opt(node_max_angle)       89.0

set opt(starttime)         0.1
set opt(txduration) [expr $opt(stoptime) - $opt(starttime)]

set opt(maxinterval_)   10.0

set opt(freq)           11500.0
set opt(bw)             5000.0
set opt(bitrate)        4800.0

set opt(tracefilename) "/tmp/${argv0}.tr"
# set opt(tracefilename) "/dev/null"
set opt(tracefile) [open $opt(tracefilename) w]

#set opt(cltracefilename) "/tmp/${argv0}.cltr"
set opt(cltracefilename) "/dev/null"
set opt(cltracefile) [open $opt(cltracefilename) w]


set opt(db_res_path) "."

set opt(min_theta_rx_3d)      -10;        # min receiver bearing angle 3D [deg]
set opt(max_theta_rx_3d)       10;        # max receiver bearing angle 3D [deg]
set opt(theta_steps_rx_3d)      5;        # receiver bearing steps 3D
set opt(min_beta_tx_3d)       -10;        # min source bearing take-off angle 3D [deg]
set opt(max_beta_tx_3d)        10;        # max source bearing take-off angle 3D [deg]
set opt(beta_steps_3d)          5;        # source bearing take-off steps 3D

######################################
# 3D cave-scenario options
# Single cave-centered (P0), circle-symmetric world map. All geometry is radial from P0.
# cave_ref_lat/long: reference (lat,long) [deg] of the cave origin P0 (grid center)
# cave_radius     : cave rim radius [m] (distance from P0 to the rim)
# rim_shelf_width : flat rim extent [m]; rim shelf = [cave_radius - rim_shelf_width, cave_radius]
# max_req         : map half-extent [m]; bathymetry/altimetry lines span [-max_req, +max_req]
# n_steps         : number of range steps on the symmetric grid (resolution)
# bathy_*         : interior floor depth [m] profile (open sea -> rim -> center)
# ceiling_*       : interior ceiling altitude [m] profile (open sea -> rim -> center)
# roughness_*     : deterministic sinusoidal floor/ceiling roughness [m]
# node_*          : common node placement (bearing [deg], radii [m], depth [m])
# sink_*          : sink placement in open sea (bearing [deg], radius [m], depth [m])
# y_range_3d      : cross-track (y) span [m] of the 3D domain (= 2*max_req)
# hard_/clay_/air_: bottom/top sediment material + geoacoustic params (see SPEC)
######################################
set opt(cave_ref_lat)   $opt(start_lat)
set opt(cave_ref_long)  $opt(start_long)
#### cave geometry [m]
set opt(cave_radius)        450.0;     # rim radius from P0
set opt(rim_shelf_width)     5.0;      # flat rim extent
set opt(max_req)           900.0;      # map half-extent (lines span [-max_req, +max_req])
set opt(n_steps)            64;        # range steps on the symmetric grid
#### interior floor (bathymetry) depths [m]
set opt(bathy_open_start_depth)   300.0;   # depth at r = max_req (open sea)
set opt(bathy_open_end_depth)     30.0;    # depth at the rim (r = cave_radius)
set opt(cave_floor_center_depth)  42.0;    # interior floor depth at r = 0
#### interior ceiling (altimetry) altitudes [m]
set opt(ceiling_rim_depth)      10.0;    # interior ceiling depth at the rim shelf
set opt(ceiling_center_depth)    7.5;    # interior ceiling depth at r = 0
#### deterministic sinusoidal roughness [m]
set opt(roughness_amp)    1.5;   # peak roughness amplitude
set opt(roughness_wl1)   120.0;  # roughness primary wavelength
set opt(roughness_wl2)    45.0;  # roughness secondary wavelength
set opt(roughness_phase)  0.7;   # roughness secondary phase [rad]
#### node placement (nodes float inside the cave)
set opt(node_bearing)     0.0;   # common bearing of nodes from P0 [deg]
set opt(node_radii)      "100.0 200.0 300.0 400.0";   # node radii from P0 [m]
set opt(node_depth)      20.0;    # fixed depth of every node [m]
#### sink placement (sink in open sea at the surface) [sink_depth is set earlier, line ~68]
set opt(sink_bearing)     0.0;   # bearing of sink from P0 [deg]
set opt(sink_radius)      800.0;  # sink distance from P0 [m]
#### 3D cross-track span [m] (= 2*max_req)
set opt(y_range_3d)      [expr 2.0 * $opt(max_req)]
#### HARD_BOTTOM (cave floor/ceiling) geoacoustic params + layer depths [m]
set opt(hard_vp)      5250.0
set opt(hard_vd)      2500.0
set opt(hard_dens)      3.5
set opt(hard_ap)       0.1
set opt(hard_as)       0.2
set opt(hard_bottom_depth)  50.0
set opt(hard_top_depth)      1.0
#### CLAY (open-sea floor) geoacoustic params + depth [m]
set opt(clay_vp)      1510.0
set opt(clay_vd)        95.0
set opt(clay_dens)       1.51
set opt(clay_ap)        0.17
set opt(clay_as)         1.0
set opt(clay_bottom_depth) 1.0
#### AIR (open-sea ceiling) geoacoustic params + depth [m]
set opt(air_vp)      343.0
set opt(air_vd)        0.0
set opt(air_dens)    0.0012
set opt(air_ap)        0.0
set opt(air_as)        0.0
set opt(air_top_depth) 1.0
#### opt(mode) : "2D" (1D radial slice) or "3D" (3D radial volume). Default "2D".
set opt(mode)           "3D"


set woss_utilities [new "WOSS/Utilities"]


WOSS/Definitions/RandomGenerator/NS2 set rep_number_ $opt(rep_num)
WOSS/Definitions/RandomGenerator/C   set seed_       $opt(rep_num)

#### we create the mandatory prototype objects that will be used by the whole framework.
#### We also do the mandatory intialization of the chosen random generator.
set ssp_creator         [new "WOSS/Definitions/SSP"]
set sediment_creator    [new "WOSS/Definitions/Sediment"]
set pressure_creator    [new "WOSS/Definitions/Pressure"]
set time_arr_creator    [new "WOSS/Definitions/TimeArr"]
set altimetry_creator   [new "WOSS/Definitions/Altimetry/Flat"]
set transducer_creator  [new "WOSS/Definitions/Transducer"]
set time_reference      [new "WOSS/Definitions/TimeReference/NS2"]
set rand_generator      [new "WOSS/Definitions/RandomGenerator/NS2"]
set location_generator  [new "WOSS/Position"]
$rand_generator initialize

#### we plug the chosen prototypes into the woss::DefinitionHandler
set def_handler [new "WOSS/Definitions/Handler"]
$def_handler setSSPCreator                $ssp_creator
$def_handler setSedimentCreator           $sediment_creator
$def_handler setPressureCreator           $pressure_creator
$def_handler setTimeArrCreator            $time_arr_creator
$def_handler setTransducerCreator         $transducer_creator
$def_handler setTimeReferenceCreator      $time_reference
$def_handler setRandomGeneratorCreator    $rand_generator
$def_handler setAltimetryCreator          $altimetry_creator
$def_handler setLocationCreator           $location_generator

WOSS/Definitions/Altimetry/Parametric set evolution_time_quantum   -1
WOSS/Definitions/Altimetry/Parametric set range                    -1
WOSS/Definitions/Altimetry/Parametric set total_range_steps        -1
WOSS/Definitions/Altimetry/Parametric set depth                    0.0
set cust_altimetry   [new "WOSS/Definitions/Altimetry/Parametric"]

$cust_altimetry setDebug 0

#### We create the mandatory woss::WossDbManager and we plug the cave SSP: two 19-point profiles
#### (mirrors woss-bellhop-test.cpp doInit()) stored under the cave-origin P0 generator
#### (all-bearings/all-times sentinels), so every lookup resolves the range from P0
#### (generator-relative) — consistent with the bathymetry/altimetry/sediment plugs below —
#### and the inside/outside switch circle follows the cave geometry for any link.
#### (All-keys storage resolves the range from the querying tx by design, which distorts
#### the field for off-center links — the 3d-ati-check-bis D3 defect.)
#### The ranges are the explicit positive keys in each file's first column; no range <= 0 row,
#### whose all-ranges key would win every lookup and mask the outside profile.
####  - ssp-cave-inside.txt (surface 1515 m/s): range line {150, 300, 450} m covering
####    [0, cave_radius]; the cave interior resolves to the inside profile.
####  - ssp-cave-outside.txt (surface 1525 m/s): range 537.5 m = cave_radius + 0.25*(sink_radius - cave_radius)
####    at the default opts (450, 800); the nearest-range boundary sits at midpoint(450, 537.5) =
####    493.75 m, just outside the rim — the boundary is P0-centered. If opt(sink_radius) changes,
####    update that file's range.
WOSS/Database/Manager set debug 0
set db_manager [new "WOSS/Database/Manager"]
$db_manager setCustomSSP        $opt(cave_ref_lat) $opt(cave_ref_long) -190 0 "./ssp-cave-inside.txt"
$db_manager setCustomSSP        $opt(cave_ref_lat) $opt(cave_ref_long) -190 0 "./ssp-cave-outside.txt"

WOSS/Creator/Bellhop set debug                        0.0
WOSS/Creator/Bellhop set woss_debug                   0.0
WOSS/Creator/Bellhop set woss_clean_workdir           1.0
WOSS/Creator/Bellhop set bellhop_arr_syntax           2
WOSS/Creator/Bellhop set bellhop_shd_syntax           1
WOSS/Creator/Bellhop set evolution_time_quantum      -1.0
WOSS/Creator/Bellhop set total_runs                   2
WOSS/Creator/Bellhop set frequency_step               0.0
WOSS/Creator/Bellhop set total_range_steps            500
WOSS/Creator/Bellhop set tx_min_depth_offset          0.0
WOSS/Creator/Bellhop set tx_max_depth_offset          0.0
WOSS/Creator/Bellhop set tx_min_x_offset              0.0
WOSS/Creator/Bellhop set tx_max_x_offset              0.0
WOSS/Creator/Bellhop set tx_min_y_offset              0.0
WOSS/Creator/Bellhop set tx_max_y_offset              0.0
WOSS/Creator/Bellhop set total_transmitters           1
WOSS/Creator/Bellhop set total_rx_depths              2
WOSS/Creator/Bellhop set rx_min_depth_offset          -0.1
WOSS/Creator/Bellhop set rx_max_depth_offset          0.1
WOSS/Creator/Bellhop set total_rx_ranges              2
WOSS/Creator/Bellhop set rx_min_range_offset          -0.1
WOSS/Creator/Bellhop set rx_max_range_offset          0.1
WOSS/Creator/Bellhop set total_rays                   0.0
WOSS/Creator/Bellhop set min_angle                    -180.0
WOSS/Creator/Bellhop set max_angle                    180.0
WOSS/Creator/Bellhop set ssp_depth_precision          1.0e-8
WOSS/Creator/Bellhop set normalized_ssp_depth_steps   61
WOSS/Creator/Bellhop set box_depth                    -3000.0
WOSS/Creator/Bellhop set box_range                    -3000.0
#### 3D box: box_x_3d/box_y_3d = -1 => automatic; y_range_3d/y_steps_3d define the y grid.
WOSS/Creator/Bellhop set box_x_3d                     -1.0
WOSS/Creator/Bellhop set box_y_3d                     -1.0
WOSS/Creator/Bellhop set y_range_3d                   -1.0; #$opt(y_range_3d)
WOSS/Creator/Bellhop set y_steps_3d                   $opt(n_steps)
WOSS/Creator/Bellhop set min_theta_rx_3d              $opt(min_theta_rx_3d)
WOSS/Creator/Bellhop set max_theta_rx_3d               $opt(max_theta_rx_3d)
WOSS/Creator/Bellhop set theta_steps_rx_3d            $opt(theta_steps_rx_3d)
WOSS/Creator/Bellhop set min_beta_tx_3d               $opt(min_beta_tx_3d)
WOSS/Creator/Bellhop set max_beta_tx_3d                $opt(max_beta_tx_3d)
WOSS/Creator/Bellhop set beta_steps_3d                $opt(beta_steps_3d)

#### We set values for BellhopCreator. note the 0 0 in some commands: this means we're setting params 
#### for all tx and rx woss::Location
set woss_creator [new "WOSS/Creator/Bellhop"]
$woss_creator setWorkDirPath        "/tmp/woss/aloha_no_dbs_cave_$opt(mode)/"
$woss_creator setBellhopPath        ""
$woss_creator setBellhopBinName     "bellhop.exe"
$woss_creator setBellhopMode        0 0 "A"
$woss_creator setBeamOptions        0 0 "B"
$woss_creator setBathymetryType     0 0 "LL"
$woss_creator setSimulationTimes    0 0 1 12 2009 0 0 1 1 12 2009 0 0 1

#### WOSS creator bathymetry/altimetry method depends on the sample mode (opt(mode)).
if { $opt(mode) eq "2D" } {
  $woss_creator setBellhopModel           "2D"
  $woss_creator setBathymetryMethod   0 0 "D"
  $woss_creator setAltimetryType      0 0 "LL"
} else {
  $woss_creator setBellhopModel           "3D"
  $woss_creator setBathymetryMethod   0 0 "R"
  $woss_creator setAltimetryType      0 0 "RL"
  $woss_creator setMinThetaRx3D       0 0  $opt(min_theta_rx_3d)
  $woss_creator setMaxThetaRx3D       0 0  $opt(max_theta_rx_3d)
  $woss_creator setThetaStepsRx3D     0 0  $opt(theta_steps_rx_3d)
  $woss_creator setMinBetaTx3D        0 0  $opt(min_beta_tx_3d)
  $woss_creator setMaxBetaTx3D        0 0  $opt(max_beta_tx_3d)
  $woss_creator setBetaStepsTx3D      0 0  $opt(beta_steps_3d)
  $woss_creator setBoxX3D             0 0 -1.0
  $woss_creator setBoxY3D             0 0 -1.0
  $woss_creator setYRange3D           0 0 -1.0; #$opt(y_range_3d)
  $woss_creator setYSteps3D           0 0  $opt(n_steps)
}


#### We now allocate a ResTimeArrBinDbCreator that will properly create and initialize
#### a Database that will store (in a binary file) all the channel responses
WOSS/Creator/Database/Binary/Results/TimeArr set debug           0
WOSS/Creator/Database/Binary/Results/TimeArr set woss_db_debug   0
WOSS/Creator/Database/Binary/Results/TimeArr set space_sampling  0.0

set db_res_arr [new "WOSS/Creator/Database/Binary/Results/TimeArr"]
$db_res_arr setDbPathName "${opt(db_res_path)}/test_aloha_no_dbs_$opt(mode)_cave_res_arr.dat"


#WOSS/Manager/Simple set debug                       0
#WOSS/Manager/Simple set is_time_evolution_active  -1.0
#WOSS/Manager/Simple set space_sampling              0.0
#WOSS/Manager/Simple set is_time_arr_avg             1.0
#WOSS/Manager/Simple set is_pressure_avg             1.0
#set woss_manager [new "WOSS/Manager/Simple"]

WOSS/Manager/Simple/MultiThread set debug                     0
WOSS/Manager/Simple/MultiThread set is_time_evolution_active  -1.0
WOSS/Manager/Simple/MultiThread set space_sampling            0.0
WOSS/Manager/Simple/MultiThread set is_time_arr_avg           1.0
WOSS/Manager/Simple/MultiThread set is_pressure_avg           1.0
set woss_manager [new "WOSS/Manager/Simple/MultiThread"]
$woss_manager setConcurrentThreads 0
$woss_manager setThreadPoolUsage   1

#### we create the mandatory woss::TransducerHandler
WOSS/Definitions/TransducerHandler set debug 0
set transducer_handler [new "WOSS/Definitions/TransducerHandler"]


#### we connect everything to the woss::WossController and we initialize it
WOSS/Controller set debug 0
set woss_controller [new "WOSS/Controller"]
$woss_controller setWossDbManager            $db_manager
$woss_controller setWossManager              $woss_manager
$woss_controller setWossCreator              $woss_creator
$woss_controller setTransducerhandler        $transducer_handler
$woss_controller initialize


WOSS/PlugIn/ChannelEstimator set debug_ 0


WOSS/ChannelEstimator set debug_           0.0
WOSS/ChannelEstimator set space_sampling_  0.0
WOSS/ChannelEstimator set avg_coeff_       0.5
set channel_estimator [ new "WOSS/ChannelEstimator"]

WOSS/Module/Channel set channel_eq_snr_threshold_db_   0
WOSS/Module/Channel set channel_symbol_resolution_     5e-3
WOSS/Module/Channel set channel_max_distance_          -1.0
###
### a negative value means we use only a channel tap
WOSS/Module/Channel set channel_eq_time_               -1
WOSS/Module/Channel set debug_                         0
WOSS/Module/Channel set windspeed_                     0.0
WOSS/Module/Channel set shipping_                      0.0
WOSS/Module/Channel set practical_spreading_           1.75
WOSS/Module/Channel set prop_speed_                    1500.0

set channel [new "WOSS/Module/Channel"]
$channel setWossManager      $woss_manager
$channel setChannelEstimator $channel_estimator


WOSS/MPropagation set debug_ 0
set propagation [new "WOSS/MPropagation"]
$propagation setWossManager $woss_manager


set data_mask [new "MSpectralMask/Rect"]
$data_mask setFreq       $opt(freq)
$data_mask setBandwidth  $opt(bw)


Module/CBR set packetSize_          $opt(pktsize)
Module/CBR set period_              $opt(cbr_period)
Module/CBR set PoissonTraffic_      1


WOSS/Module/MPhy/BPSK  set debug_                     0
WOSS/Module/MPhy/BPSK  set AcquisitionThreshold_dB_   10.0 
WOSS/Module/MPhy/BPSK  set BitRate_                   $opt(bitrate)
WOSS/Module/MPhy/BPSK  set MaxTxSPL_dB_               190
WOSS/Module/MPhy/BPSK  set MinTxSPL_dB_               10
WOSS/Module/MPhy/BPSK  set MaxTxRange_                10000
WOSS/Module/MPhy/BPSK  set PER_target_                0.01
WOSS/Module/MPhy/BPSK  set TxSPLMargin_dB_            10
WOSS/Module/MPhy/BPSK  set RxSnrPenalty_dB_           -10.0
WOSS/Module/MPhy/BPSK  set SPLOptimization_           1
WOSS/Module/MPhy/BPSK  set CentralFreqOptimization_   0
WOSS/Module/MPhy/BPSK  set BandwidthOptimization_     0

########################################
# Random Number Generators
########################################

global def_rng
set def_rng [new RNG]
$def_rng default

for {set k 0} {$k < $opt(rep_num)} {incr k} {
     $def_rng next-substream
}


###############################
# Procedures
###############################

#### normalize0to360(b): keep b in [0, 360) so it addresses a single bearing, never the
#### "all bearings" sentinel (a bearing outside [0,360) would). This matches the C++
#### BearingOperator range [0, 2*pi) returned by Coord::getInitialBearing.
proc normalize0to360 { b } {
    while { $b < 0.0 } { set b [ expr $b + 360.0 ] }
    while { $b >= 360.0 } { set b [ expr $b - 360.0 ] }
    return $b
}

#### rough {a}: deterministic sinusoidal floor/ceiling roughness [m] at radial distance a [m].
proc rough { a } {
    global opt
    set pi    [expr 3.14159265358979323846]
    set amp   $opt(roughness_amp)
    set wl1   $opt(roughness_wl1)
    set wl2   $opt(roughness_wl2)
    set phase $opt(roughness_phase)
    return [expr $amp * ( sin(2.0 * $pi * $a / $wl1) + 0.5 * sin(2.0 * $pi * $a / $wl2 + $phase) )]
}

#### bathyValue {r}: interior floor depth [m] for signed range r [m] (radially symmetric, a = |r|).
proc bathyValue { r } {
    global opt
    set a [expr abs($r)]
    if { $a > $opt(cave_radius) } {
        #### open-sea approach: rim depth -> open depth toward r = max_req
        return [expr $opt(bathy_open_end_depth) + ( $opt(bathy_open_start_depth) - $opt(bathy_open_end_depth) ) * ( $a - $opt(cave_radius) ) / ( $opt(max_req) - $opt(cave_radius) )]
    } elseif { $a >= [expr $opt(cave_radius) - $opt(rim_shelf_width)] } {
        #### flat rim shelf
        return $opt(bathy_open_end_depth)
    } else {
        #### interior floor trend toward center + roughness
        set rim [expr $opt(cave_radius) - $opt(rim_shelf_width)]
        set trend [expr $opt(bathy_open_end_depth) + ( $opt(cave_floor_center_depth) - $opt(bathy_open_end_depth) ) * ( $rim - $a ) / $rim]
        return [expr $trend + [rough $a]]
    }
}

#### ceilingValue {r}: interior ceiling altitude [m] for signed range r [m] (radially symmetric, a = |r|).
#### Mirrors bathyValue: ceiling is shallowest (ceiling_center_depth) at the center and deepest
#### (ceiling_rim_depth) at the rim shelf, so the trend uses (rim - a)/rim.
proc ceilingValue { r } {
    global opt
    set a [expr abs($r)]
    if { $a > $opt(cave_radius) } {
        #### open sea: free surface
        return 0.0
    } elseif { $a >= [expr $opt(cave_radius) - $opt(rim_shelf_width)] } {
        #### flat rim shelf ceiling
        return $opt(ceiling_rim_depth)
    } else {
        #### interior ceiling trend toward center + roughness
        set rim [expr $opt(cave_radius) - $opt(rim_shelf_width)]
        set trend [expr $opt(ceiling_rim_depth) + ( $opt(ceiling_center_depth) - $opt(ceiling_rim_depth) ) * ( $rim - $a ) / $rim]
        return [expr $trend + [rough $a]]
    }
}
#### sedimentValue {a}: sediment material name at radial distance a [m] (HARD_BOTTOM inside, else CLAY).
proc sedimentValue { a } {
    if { $a <= $opt(cave_radius) } {
        return "HARD_BOTTOM"
    } else {
        return "CLAY"
    }
}

#### localOffset {lat long bearing radius}: child (lat long) of (lat long) at bearing [deg] and radius [m].
#### bearing follows the compass convention of woss_utilities (0=N, 90=E, 180=S, 270=W).
proc localOffset { lat long bearing radius } {
    global woss_utilities
    set child_lat [ $woss_utilities getLatfromDistBearing $lat $long $bearing $radius ]
    set child_lon [ $woss_utilities getLongfromDistBearing $lat $long $bearing $radius ]
    return "$child_lat $child_lon"
}

#### buildRadialLine {max_req n_steps f}: builds a "total_ranges|r_0|v_0|...|r_N|v_N" line for the
#### radial function f(r) sampled on the symmetric grid r_i = -max_req + (2*max_req/n_steps)*i,
#### N = n_steps (so total_ranges = n_steps + 1). f is a proc name taking one signed numeric arg.
proc buildRadialLine { max_req n_steps f } {
    set line [format "%d" [expr $n_steps + 1]]
    for { set i 0 } { $i <= $n_steps } { incr i } {
        set r [expr -1.0 * $max_req + ( 2.0 * $max_req / $n_steps ) * $i]
        set v [uplevel 1 $f $r]
        append line "|$r|$v"
    }
    return $line
}

#### buildCaveWorldMap {}: single cave-centered (P0), circle-symmetric world map for bathymetry,
#### altimetry and bottom/top sediment, stored once at P0 with the all-bearings bearing (-190.0).
#### The WossDbManager resolves the stored radial profile for every tx->rx link (2D slice or 3D volume).
proc buildCaveWorldMap {} {
    global opt db_manager

    set p0lat   $opt(cave_ref_lat)
    set p0long  $opt(cave_ref_long)
    set bearing -190.0;        # all-bearings sentinel (C++ normalizes bearing < 0.0 to this key)

    set max_req $opt(max_req)
    set n_steps $opt(n_steps)

    #### bathymetry (floor) and altimetry (ceiling) radial lines: "total_ranges|r0|v0|...|rN|vN".
    set bathy_line [buildRadialLine $max_req $n_steps bathyValue]
    set alt_line   [buildRadialLine $max_req $n_steps ceilingValue]

    #### store the bathymetry line as inline "range value" pairs (hook: lat long bearing total_ranges r v ...).
    eval [list $db_manager setCustomBathymetry $p0lat $p0long $bearing] [split $bathy_line "|"]

    #### store the altimetry line as inline "range value" pairs (hook: lat long bearing total_values r alt ...).
    eval [list $db_manager setCustomAltimetryValues $p0lat $p0long $bearing] [split $alt_line "|"]

    #### bottom/top sediment at each signed range of the symmetric grid; resolution reads |r|.
    for { set i 0 } { $i <= $n_steps } { incr i } {
        set r [expr -1.0 * $max_req + ( 2.0 * $max_req / $n_steps ) * $i]
        set a [expr abs($r)]

        puts "buildCaveWorldMa r = $r, a = $a"

        if { $a <= $opt(cave_radius) } {
            $db_manager setCustomSediment $p0lat $p0long $bearing $r "HARD_BOTTOM" $opt(hard_vp) $opt(hard_vd) $opt(hard_dens) $opt(hard_ap) $opt(hard_as) $opt(hard_bottom_depth) "BOTTOM"
            $db_manager setCustomSediment $p0lat $p0long $bearing $r "HARD_BOTTOM" $opt(hard_vp) $opt(hard_vd) $opt(hard_dens) $opt(hard_ap) $opt(hard_as) $opt(hard_top_depth) "TOP"
        } else {
            $db_manager setCustomSediment $p0lat $p0long $bearing $r "CLAY" $opt(clay_vp) $opt(clay_vd) $opt(clay_dens) $opt(clay_ap) $opt(clay_as) $opt(clay_bottom_depth) "BOTTOM"
            $db_manager setCustomSediment $p0lat $p0long $bearing $r "AIR" $opt(air_vp) $opt(air_vd) $opt(air_dens) $opt(air_ap) $opt(air_as) $opt(air_top_depth) "TOP"
        }
    }
}

#### nodeGeo {id}: "lat long depth" [m] for cave node $id, at node_radii(id) from P0 along node_bearing.
#### Returns the child (lat long) of P0 plus the negative depth (below surface).
proc nodeGeo { id } {
    global opt
    set radius [lindex $opt(node_radii) $id]
    set geo [localOffset $opt(cave_ref_lat) $opt(cave_ref_long) $opt(node_bearing) $radius]
    set lat [lindex $geo 0]
    set lon [lindex $geo 1]
    return "$lat $lon [expr -1.0 * $opt(node_depth)]"
}

###############################
# Procedure for creating nodes
###############################

proc createNode { id }  {

     global channel propagation data_mask ns cbr position node port portnum ipr ipif channel_estimator ipr
     global phy_data posdb opt rvposx rvposy rvposz mhrouting mll mac woss_utilities woss_creator db_manager

     set node($id) [$ns create-M_Node $opt(tracefile) $opt(cltracefile)] 

     #### we don't need the IP routing anymore layer for basic sample.
     #### ChannelEstimatorPlugin now expects as input MAC addresses.
     #### MLL is therefore needed to properly map IP to MAC addresses.
     set cbr($id)       [new "Module/CBR"] 
     set port($id)      [new "Module/Port/Map"]
     set ipif($id)      [new "Module/IP/Interface"]
     set mll($id)       [new "Module/MLL"] 
     set mac($id)       [new "Module/MMac/ALOHA"] 
     set phy_data($id)  [new "WOSS/Module/MPhy/BPSK"]

     $node($id) addModule 6 $cbr($id)       0 "CBR"
     $node($id) addModule 5 $port($id)      0 "PRT"
     $node($id) addModule 4 $ipif($id)      0 "IPF"   
     $node($id) addModule 3 $mll($id)       0 "MLL"
     $node($id) addModule 2 $mac($id)       0 "MAC"
     $node($id) addModule 1 $phy_data($id)  0 "DPHY"

     $node($id) setConnection $cbr($id)  $port($id)       1
     $node($id) setConnection $port($id) $ipif($id)       0
     $node($id) setConnection $ipif($id) $mll($id)        0 
     $node($id) setConnection $mll($id)  $mac($id)        0
     $node($id) setConnection $mac($id)  $phy_data($id)   0
     $node($id) addToChannel $channel    $phy_data($id)   1

     set portnum($id) [$port($id) assignPort $cbr($id)]
     if {$id > 254} {
      puts "hostnum > 254!!! exiting"
      exit
     }

     $ipif($id) addr "1.0.0.${id}"
     #interface can reach directly all nodes if needed
     $ipif($id) subnet "0.0.0.0"

     set position($id) [new "WOSS/Position"]
     $node($id) addPosition $position($id)
  
     #### cave placement: node at node_radii(id) from P0 along node_bearing, at node_depth [m].
     #### nodeGeo returns the child (lat long) of P0 plus the negative depth (below surface).
     set geo [nodeGeo $id]
     set curr_lat [lindex $geo 0]
     set curr_lon [lindex $geo 1]
     set z_node   [lindex $geo 2]

     #### please Note: if you want to use the legacy underwatermiracle, you should use standard Position class and
     #### setX_ , setY_ , setZ_ ( negative values ) for space positioning!
     $position($id) setLatitude_  $curr_lat
     $position($id) setLongitude_ $curr_lon
     $position($id) setAltitude_  $z_node

     #### we create the ChannelEstimatorPlugIn, we set the global ChannelEstimator and we map the MAC address
     #### to the WossPosition
     set ch_estimator_plugin($id) [ new "WOSS/PlugIn/ChannelEstimator"]
     $ch_estimator_plugin($id) setChannelEstimator $channel_estimator
     $ch_estimator_plugin($id) insertNode [$mac($id) addr] $position($id)
     $node($id) addPlugin $ch_estimator_plugin($id) 19 "CHE"

     puts  "node $id at ([$position($id) getLatitude_], [$position($id) getLongitude_], [$position($id) getAltitude_])\n"

     #### we set custom angles for this particular woss::Location and all rx woss::Location
     $woss_creator setCustomAngles $position($id) 0 $opt(node_min_angle) $opt(node_max_angle)

     set interf_data($id) [new "MInterference/MIV"]
     $interf_data($id) set maxinterval_ $opt(maxinterval_)
     $interf_data($id) set debug_       0

     $phy_data($id) setSpectralMask       $data_mask
     $phy_data($id) setPropagation        $propagation
     $phy_data($id) setInterference       $interf_data($id)
}


proc createSink { } {

     global channel propagation tone_mask data_mask ns cbr_sink position_sink node_sink port_sink portnum_sink 
     global phy_data_sink posdb_sink opt rvposx rvposy rvposz mhrouting mll_sink mac_sink ipr_sink ipif_sink 
     global woss_creator woss_utilities channel db_manager channel_estimator

     set node_sink [$ns create-M_Node $opt(tracefile) $opt(cltracefile)] 

     set port_sink      [new "Module/Port/Map"]
     set ipif_sink      [new "Module/IP/Interface"]
     set mll_sink       [new "Module/MLL"] 
     set mac_sink       [new "Module/MMac/ALOHA"] 
     set phy_data_sink  [new "WOSS/Module/MPhy/BPSK"]

     $node_sink addModule 5 $port_sink      0 "PRT"
     $node_sink addModule 4 $ipif_sink      0 "IPF"   
     $node_sink addModule 3 $mll_sink       0 "MLL"
     $node_sink addModule 2 $mac_sink       0 "MAC"
     $node_sink addModule 1 $phy_data_sink  0 "DPHY"

     for { set cnt 0} {$cnt < $opt(nn)} {incr cnt} {
       set cbr_sink($cnt)  [new "Module/CBR"] 

       $node_sink addModule 6 $cbr_sink($cnt) 0 "CBR"

       $node_sink setConnection $cbr_sink($cnt)  $port_sink     1

       set portnum_sink($cnt) [$port_sink assignPort $cbr_sink($cnt)]
       if {$cnt > 254} {
        puts "hostnum > 254!!! exiting"
        exit
       }
     }

     $node_sink setConnection $port_sink $ipif_sink       0
     $node_sink setConnection $ipif_sink $mll_sink        0 
     $node_sink setConnection $mll_sink  $mac_sink        0
     $node_sink setConnection $mac_sink  $phy_data_sink   0
     $node_sink addToChannel  $channel   $phy_data_sink   1

     $ipif_sink addr "1.0.0.253"
     #interface can reach directly all nodes if needed
     $ipif_sink subnet "0.0.0.0"

     set position_sink [new "WOSS/Position"]
     $node_sink addPosition $position_sink

     #### cave placement: sink at sink_radius from P0 along sink_bearing, at sink_depth [m]
     set sgeo [localOffset $opt(cave_ref_lat) $opt(cave_ref_long) $opt(sink_bearing) $opt(sink_radius)]
     set curr_lat [lindex $sgeo 0]
     set curr_lon [lindex $sgeo 1]

     $position_sink setLatitude_  $curr_lat
     $position_sink setLongitude_ $curr_lon
     $position_sink setAltitude_  [expr -1.0 * $opt(sink_depth)]

     set ch_estimator_plugin_sink [ new "WOSS/PlugIn/ChannelEstimator"]
     $ch_estimator_plugin_sink setChannelEstimator $channel_estimator
     $ch_estimator_plugin_sink insertNode [$mac_sink addr] $position_sink
     $node_sink addPlugin $ch_estimator_plugin_sink 19 "CHE"

     puts  "node_sink at ([$position_sink getLatitude_], [$position_sink getLongitude_], [$position_sink getAltitude_])"

     $woss_creator setCustomAngles $position_sink 0 $opt(sink_min_angle) $opt(sink_max_angle)

     set interf_data_sink [new "MInterference/MIV"]
     $interf_data_sink set maxinterval_ $opt(maxinterval_)
     $interf_data_sink set debug_       0

     $phy_data_sink setSpectralMask       $data_mask
     $phy_data_sink setPropagation        $propagation
     $phy_data_sink setInterference       $interf_data_sink

}

proc connectNodes {id1} {
    global ipif ipr portnum cbr cbr_sink ipif_sink portnum_sink ipr_sink

    $cbr($id1) set destAddr_ [$ipif_sink addr]
    $cbr($id1) set destPort_ $portnum_sink($id1)
    $cbr_sink($id1) set destAddr_ [$ipif($id1) addr]
    $cbr_sink($id1) set destPort_ $portnum($id1)  
}
###############################
# create nodes
###############################

#### build the single cave-centered world map once, before any node/sink is created.
buildCaveWorldMap

for {set id 0} {$id < $opt(nn)} {incr id}  {
    createNode $id
}

createSink

###############################
# fill ARP tables
###############################

### we create the ARP table. mandatory it we want ChannelEstimator to work
for {set id1 0} {$id1 < $opt(nn)} {incr id1}  {
    for {set id2 0} {$id2 < $opt(nn)} {incr id2}  {
      $mll($id1) addentry [$ipif($id2) addr] [$mac($id2) addr]
    }   
    $mll($id1) addentry [$ipif_sink addr] [ $mac_sink addr]
    $mll_sink addentry [$ipif($id1) addr] [ $mac($id1) addr]
}

###############################
# setup flows
###############################


for {set id1 0} {$id1 < $opt(nn)} {incr id1}  {
    connectNodes $id1
}

###############################
# finish 
###############################

proc finish {} {
    global ns opt cbr mac propagation cbr_sink mac_sink phy_data phy_data_sink channel propagation
    global woss_manager db_manager

    puts "\n"

    for {set id3 0} {$id3 < $opt(nn)} {incr id3}  {

      set cbr_throughput   [$cbr_sink($id3) getthr]
      set cbr_delay        [$cbr_sink($id3) getftt]
      set cbr_per          [$cbr_sink($id3) getper]
      set cbr_pkts         [$cbr($id3) getsentpkts]
      set cbr_rxpkts       [$cbr_sink($id3) getrecvpkts]

      puts "cbr($id3)      app data pkts created       : $cbr_pkts"
      puts "cbr_sink($id3) app data pkts received      : $cbr_rxpkts"
      puts "cbr_sink($id3) throughput                  : $cbr_throughput"
      puts "cbr_sink($id3) normalized throughput       : [expr $cbr_throughput / (($opt(pktsize) * 8.0) / $opt(cbr_period))]"
      puts "cbr_sink($id3) delay                       : $cbr_delay"
      puts "cbr_sink($id3) packet error rate           : $cbr_per"
      puts ""
    }

    set opt(end_clock) [clock seconds]

    puts  "done in [expr $opt(end_clock) - $opt(start_clock)] seconds!"
    puts  "tracefile: $opt(tracefilename)"

    $ns flush-trace
    close $opt(tracefile)
    
    puts "Delete WOSS objects to force file operations"
    $db_manager closeAllConnections
    delete $db_manager
    delete $woss_manager
}

###################
# start CBR(s)
###################

for {set id1 0} {$id1 < $opt(nn)} {incr id1}  {
    $ns at $opt(starttime)   "$cbr($id1) start"
    $ns at $opt(stoptime)    "$cbr($id1) stop"
}

###################
# start simulation
###################

puts "\nSimulating...\n"

$ns at [expr $opt(stoptime) + 1000.0]  " finish; $ns halt"
$ns run

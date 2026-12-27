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

# @file     test_aloha_no_dbs_underwater_cave.tcl
# @author   Federico Guerra
# @brief    2D/3D ALOHA underwater cave sample: 2 nodes inside an underwater cave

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
set opt(nn)            2
set opt(pktsize)       512
set opt(cbr_period)    400
set opt(stoptime)      100000.0
set opt(rep_num)       10

set opt(node_min_angle)       -89.0
set opt(node_max_angle)       89.0

set opt(starttime)         0.1
set opt(txduration) [expr $opt(stoptime) - $opt(starttime)]

set opt(maxinterval_)   10.0

#### BPSK bandwidth/bitrate for the 25 kHz carrier (short-range UAC band):
#### bitrate follows the uwm/mphy standard BPSK relation B = 2/T => R = B/2.
#### bw 8000 Hz (mask 21000-29000 Hz, BPSK null-to-null width B fits).
#### The interference model requires the packet airtime 8*pktsize/R < maxinterval_
#### (10 s, interference_miv.cc:216): R = 4000 bps gives ~1.0 s airtime.
#### Bellhop center = sqrt(29000*21000) = 24678 Hz. Link budget:
#### SPL est ~152 dB, well under the 190 dB MaxTxSPL cap (~99% delivery, PER ~1%).
set opt(bw)             8000.0
set opt(bitrate)        4000.0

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
# Underwater two-chamber cave scenario options.
# Sealed two-chamber cave at origin P1: room 1 (upper) + chamber 2 (lower), sand
# bottom, rock ceiling, rough elliptical rooms. All geometry is radial from P1.
######################################
set opt(uc_ref_lat)    42.60
set opt(uc_ref_long)   10.135
set opt(uc_p1_depth)   50.0
#### map extent / resolution [m]
set opt(uc_max_req)    600.0
set opt(uc_n_steps)    64
#### room 1 (upper): spans a in [0, uc_room1_width], centre at uc_room1_width/2
set opt(uc_room1_width)        200.0
set opt(uc_room1_ceil_center)  10.0
set opt(uc_room1_floor_center) 110.0
set opt(uc_room1_ceil_edge)    30.0
set opt(uc_room1_floor_edge)   60.0
#### right-end drop + ceiling continuation + diagonal ramp
set opt(uc_ch2_floor_edge)     160.0
set opt(uc_ceil_continuation)  20.0
set opt(uc_ch2_ceil_end)       110.0
#### chamber 2 (lower): spans a in [uc_room1_width, uc_room1_width + uc_ch2_width]
set opt(uc_ch2_width)          300.0
set opt(uc_ch2_floor_center)   210.0
#### deterministic sinusoidal roughness [m]
set opt(uc_rough_amp)   1.5
set opt(uc_rough_wl1)   120.0
set opt(uc_rough_wl2)    45.0
set opt(uc_rough_phase)  0.7
#### node placement (radii snap to grid keys)
set opt(uc_link_bearing)  0.0
set opt(uc_tx_radius)     93.75
#### RX at the chamber-2 centre grid key: the direct path exists there at the 25 kHz carrier
set opt(uc_rx_radius)    356.25
#### simulation
#### Carrier 25 kHz (standard short-range UAC band for a ~300 m link): the cave channel
#### decay is only ~1.9 dB at this frequency (Bellhop scan: tau_i ~ -1.3e-6 s).
#### With the BPSK SPL formula (SPL_est = TL + noise + SNR + margin) both directions
#### estimate ~152 dB, well under the 190 dB MaxTxSPL cap.
set opt(uc_freq)       25000.0
set opt(freq)          $opt(uc_freq)
set opt(uc_y_steps_3d)   15
#### SAND bottom sediment geoacoustics (mirror SedimentSand)
set opt(sand_vp) 1650.0
set opt(sand_vd)  110.0
set opt(sand_dens)  1.9
set opt(sand_ap)    0.8
set opt(sand_as)    2.5
set opt(sand_bottom_depth) 1.0
set opt(sand_top_depth)    1.0
#### ROCKS top sediment geoacoustics (mirror SedimentRocks)
set opt(rock_vp) 2400.0
set opt(rock_vd) 1000.0
set opt(rock_dens)  2.2
set opt(rock_ap)    0.1
set opt(rock_as)    0.2
set opt(rock_top_depth)    1.0
set opt(rock_bottom_depth) 1.0
#### opt(mode) : "2D" (1D radial slice) or "3D" (3D radial volume). Default "3D".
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

#### We create the mandatory woss::WossDbManager and we plug the single uniform cave SSP:
#### one 19-point profile (mirrors woss-bellhop-test.cpp setupUnderwaterCaveSsp) stored under
#### the P1 generator with the all-bearings sentinel (-190) and range key 0.0 — the only key,
#### so it resolves every query (the sealed cave is fully water-filled, no inside/outside split).
WOSS/Database/Manager set debug 0
set db_manager [new "WOSS/Database/Manager"]
$db_manager setCustomSSP        $opt(uc_ref_lat) $opt(uc_ref_long) -190 0 "./ssp-underwater-cave.txt"

WOSS/Creator/Bellhop set debug                        0.0
WOSS/Creator/Bellhop set woss_debug                   0.0
WOSS/Creator/Bellhop set woss_clean_workdir           0.0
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
WOSS/Creator/Bellhop set y_steps_3d                   $opt(uc_y_steps_3d)
WOSS/Creator/Bellhop set min_theta_rx_3d              $opt(min_theta_rx_3d)
WOSS/Creator/Bellhop set max_theta_rx_3d               $opt(max_theta_rx_3d)
WOSS/Creator/Bellhop set theta_steps_rx_3d            $opt(theta_steps_rx_3d)
WOSS/Creator/Bellhop set min_beta_tx_3d               $opt(min_beta_tx_3d)
WOSS/Creator/Bellhop set max_beta_tx_3d                $opt(max_beta_tx_3d)
WOSS/Creator/Bellhop set beta_steps_3d                $opt(beta_steps_3d)

#### We set values for BellhopCreator. note the 0 0 in some commands: this means we're setting params 
#### for all tx and rx woss::Location
set woss_creator [new "WOSS/Creator/Bellhop"]
$woss_creator setWorkDirPath        "/tmp/woss/underwater_cave_$opt(mode)/"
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
  $woss_creator setAltimetryType      0 0 "L"
} else {
  $woss_creator setBellhopModel           "3D"
  $woss_creator setBathymetryMethod   0 0 "R"
  $woss_creator setAltimetryType      0 0 "RS"
  $woss_creator setMinThetaRx3D       0 0  $opt(min_theta_rx_3d)
  $woss_creator setMaxThetaRx3D       0 0  $opt(max_theta_rx_3d)
  $woss_creator setThetaStepsRx3D     0 0  $opt(theta_steps_rx_3d)
  $woss_creator setMinBetaTx3D        0 0  $opt(min_beta_tx_3d)
  $woss_creator setMaxBetaTx3D        0 0  $opt(max_beta_tx_3d)
  $woss_creator setBetaStepsTx3D      0 0  $opt(beta_steps_3d)
  $woss_creator setBoxX3D             0 0 -1.0
  $woss_creator setBoxY3D             0 0 -1.0
  $woss_creator setYRange3D           0 0 -1.0; #$opt(y_range_3d)
  $woss_creator setYSteps3D           0 0  $opt(uc_y_steps_3d)
}


#### We now allocate a ResTimeArrBinDbCreator that will properly create and initialize
#### a Database that will store (in a binary file) all the channel responses
WOSS/Creator/Database/Binary/Results/TimeArr set debug           0
WOSS/Creator/Database/Binary/Results/TimeArr set woss_db_debug   0
WOSS/Creator/Database/Binary/Results/TimeArr set space_sampling  0.0

set db_res_arr [new "WOSS/Creator/Database/Binary/Results/TimeArr"]
$db_res_arr setDbPathName "${opt(db_res_path)}/test_aloha_no_dbs_underwater_cave_res_arr.dat"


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

#### ucRough {a}: deterministic sinusoidal floor/ceiling roughness [m] at distance a [m] from P1.
proc ucRough { a } {
    global opt
    set pi 3.14159265358979323846
    return [expr $opt(uc_rough_amp) * ( sin(2.0*$pi*$a/$opt(uc_rough_wl1)) + 0.5*sin(2.0*$pi*$a/$opt(uc_rough_wl2) + $opt(uc_rough_phase)) )]
}

#### ucBathyValue {r}: two-chamber floor depth [m] for signed range r [m] (circle-symmetric, a = |r|).
#### Room-1 elliptical bowl [0, uc_room1_width], immediate drop at uc_room1_width to the chamber-2
#### elliptical bowl [uc_room1_width, uc_room1_width+uc_ch2_width], flat continuation beyond; + roughness.
proc ucBathyValue { r } {
    global opt
    set a [expr abs($r)]
    set room1_half [expr $opt(uc_room1_width)/2.0]
    set room1_centre $room1_half
    set ch2_start $opt(uc_room1_width)
    set ch2_half [expr $opt(uc_ch2_width)/2.0]
    set ch2_centre [expr $opt(uc_room1_width) + $ch2_half]
    set ch2_end [expr $opt(uc_room1_width) + $opt(uc_ch2_width)]
    set rough [ucRough $a]
    if { $a >= $ch2_end } {
        return [expr $opt(uc_ch2_floor_edge) + $rough]
    } elseif { $a >= $ch2_start } {
        set x [expr ($a - $ch2_centre) / $ch2_half]
        set s2 [expr sqrt((1.0 - $x*$x) > 0.0 ? (1.0 - $x*$x) : 0.0)]
        return [expr $opt(uc_ch2_floor_edge) + ($opt(uc_ch2_floor_center) - $opt(uc_ch2_floor_edge)) * $s2 + $rough]
    } else {
        set x [expr ($a - $room1_centre) / $room1_half]
        set s1 [expr sqrt((1.0 - $x*$x) > 0.0 ? (1.0 - $x*$x) : 0.0)]
        return [expr $opt(uc_room1_floor_edge) + ($opt(uc_room1_floor_center) - $opt(uc_room1_floor_edge)) * $s1 + $rough]
    }
}

#### ucCeilingValue {r}: two-chamber ceiling depth [m] for signed range r [m] (circle-symmetric, a = |r|).
#### Room-1 elliptical dome, flat continuation (uc_ceil_continuation) then diagonal ramp to
#### uc_ch2_ceil_end at the chamber-2 far end, flat beyond; + roughness.
proc ucCeilingValue { r } {
    global opt
    set a [expr abs($r)]
    set room1_half [expr $opt(uc_room1_width)/2.0]
    set room1_centre $room1_half
    set ch2_start $opt(uc_room1_width)
    set ch2_end [expr $opt(uc_room1_width) + $opt(uc_ch2_width)]
    set ramp_start [expr $opt(uc_room1_width) + $opt(uc_ceil_continuation)]
    set ramp_span [expr $opt(uc_ch2_width) - $opt(uc_ceil_continuation)]
    set rough [ucRough $a]
    if { $a >= $ch2_end } {
        return [expr $opt(uc_ch2_ceil_end) + $rough]
    } elseif { $a >= $ramp_start } {
        return [expr $opt(uc_room1_ceil_edge) + ($opt(uc_ch2_ceil_end) - $opt(uc_room1_ceil_edge)) * ($a - $ramp_start) / $ramp_span + $rough]
    } elseif { $a >= $ch2_start } {
        return [expr $opt(uc_room1_ceil_edge) + $rough]
    } else {
        set x [expr ($a - $room1_centre) / $room1_half]
        set s1 [expr sqrt((1.0 - $x*$x) > 0.0 ? (1.0 - $x*$x) : 0.0)]
        return [expr $opt(uc_room1_ceil_edge) - ($opt(uc_room1_ceil_edge) - $opt(uc_room1_ceil_center)) * $s1 + $rough]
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

#### buildUnderwaterCaveWorldMap {}: two-chamber cave world map (bathymetry, altimetry, uniform
#### SAND bottom / ROCKS top sediment) stored once at P1 with the all-bearings bearing (-190.0).
#### The WossDbManager resolves the stored radial profile for every tx->rx link (2D slice or 3D volume).
proc buildUnderwaterCaveWorldMap {} {
    global opt db_manager

    set p1lat   $opt(uc_ref_lat)
    set p1long  $opt(uc_ref_long)
    set bearing -190.0;        # all-bearings sentinel (C++ normalizes bearing < 0.0 to this key)

    #### bathymetry (floor) and altimetry (ceiling) radial lines: "total_ranges|r0|v0|...|rN|vN".
    set bathy_line [buildRadialLine $opt(uc_max_req) $opt(uc_n_steps) ucBathyValue]
    set alt_line   [buildRadialLine $opt(uc_max_req) $opt(uc_n_steps) ucCeilingValue]

    #### store the bathymetry/altimetry lines as inline "range value" pairs.
    eval [list $db_manager setCustomBathymetry $p1lat $p1long $bearing] [split $bathy_line "|"]
    eval [list $db_manager setCustomAltimetryValues $p1lat $p1long $bearing] [split $alt_line "|"]

    #### uniform two-chamber sediment: SAND bottom + ROCKS/CHALK top at EVERY range key (no
    #### conditional), so the 3D bottom grid is one SAND province and the 3D top grid is one CHALK
    #### type -> the single-sediment top-BC 'A' record path is exercised.
    for { set i 0 } { $i <= $opt(uc_n_steps) } { incr i } {
        set r [expr -1.0*$opt(uc_max_req) + (2.0*$opt(uc_max_req)/$opt(uc_n_steps))*$i]

        $db_manager setCustomSediment $p1lat $p1long $bearing $r "SAND" $opt(sand_vp) $opt(sand_vd) $opt(sand_dens) $opt(sand_ap) $opt(sand_as) $opt(sand_bottom_depth) "BOTTOM"
        $db_manager setCustomSediment $p1lat $p1long $bearing $r "ROCKS" $opt(rock_vp) $opt(rock_vd) $opt(rock_dens) $opt(rock_ap) $opt(rock_as) $opt(rock_top_depth) "TOP"
    }
}

#### ucNodeGeo {radius}: "lat long depth" [m] for a node at $radius from P1 along uc_link_bearing.
#### depth = mid-chamber depth ((ceiling + floor) / 2, negative = below surface): the node sits
#### halfway between the local ceiling and the resolved seafloor at its position.
proc ucNodeGeo { radius } {
    global opt woss_utilities
    set geo [localOffset $opt(uc_ref_lat) $opt(uc_ref_long) $opt(uc_link_bearing) $radius]
    set lat [lindex $geo 0]
    set lon [lindex $geo 1]
    set floor [ucBathyValue $radius]
    set ceiling [ucCeilingValue $radius]
    return "$lat $lon [expr -1.0 * (($ceiling + $floor) / 2.0)]"
}

proc ucNodeGeoTx { radius } {
    global opt woss_utilities
    set geo [localOffset $opt(uc_ref_lat) $opt(uc_ref_long) $opt(uc_link_bearing) $radius]
    set lat [lindex $geo 0]
    set lon [lindex $geo 1]
    set floor [ucBathyValue $radius]
    set ceiling [ucCeilingValue $radius]
    return "$lat $lon [expr -1.0 * ($ceiling * 0.85 + $floor * 0.15)]"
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
  
     #### underwater-cave placement: node0 at uc_tx_radius (room 1), node1 at uc_rx_radius
     #### (chamber 2), each at the mid-chamber depth of its local water column; ucNodeGeo returns
     #### the child (lat long) of P1 plus the negative depth (below surface).
     set node_radius [expr {$id == 0 ? $opt(uc_tx_radius) : $opt(uc_rx_radius)}]
     
    if {$id == 0} {
        set geo [ucNodeGeoTx $node_radius]
    } else {
        set geo [ucNodeGeo $node_radius]
    }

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

     #### we set custom angles for this particular woss::Location and all rx woss::Location.
     #### both nodes use the SAME full fan (-89..89). The acoustic
     #### channel is reciprocal, so both Bellhop runs must excite the same path set:
     #### with symmetric full fans both directions show the same dome-bounce multipath.
     set uc_min_angle $opt(node_min_angle)
     set uc_max_angle $opt(node_max_angle)
     $woss_creator setCustomAngles $position($id) 0 $uc_min_angle $uc_max_angle

     set interf_data($id) [new "MInterference/MIV"]
     $interf_data($id) set maxinterval_ $opt(maxinterval_)
     $interf_data($id) set debug_       0

     $phy_data($id) setSpectralMask       $data_mask
     $phy_data($id) setPropagation        $propagation
     $phy_data($id) setInterference       $interf_data($id)
}



proc connectNodes {id1} {
    global ipif portnum cbr

    #### node0 <-> node1 bidirectional: id1's CBR -> the peer node (peer = 1 - id1 for nn=2).
    #### The destination port is the peer's port assigned for its own CBR, so each node's CBR
    #### receives the peer's traffic (mirrors the sample's port-routing pattern).
    set peer [expr 1 - $id1]
    $cbr($id1) set destAddr_ [$ipif($peer) addr]
    $cbr($id1) set destPort_ $portnum($peer)
}
###############################
# create nodes
###############################

#### build the two-chamber cave world map once, before any node is created.
buildUnderwaterCaveWorldMap

for {set id 0} {$id < $opt(nn)} {incr id}  {
    createNode $id
}

###############################
# fill ARP tables
###############################

### we create the ARP table. mandatory it we want ChannelEstimator to work
for {set id1 0} {$id1 < $opt(nn)} {incr id1}  {
    for {set id2 0} {$id2 < $opt(nn)} {incr id2}  {
      $mll($id1) addentry [$ipif($id2) addr] [$mac($id2) addr]
    }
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

    #### node0 -> node1: cbr(0) sends, node1's cbr(1) receives (receiver-side metrics on cbr(1)).
    set fwd_throughput   [$cbr(1) getthr]
    set fwd_delay        [$cbr(1) getftt]
    set fwd_per          [$cbr(1) getper]
    puts "node0->node1  app data pkts created       : [$cbr(0) getsentpkts]"
    puts "node0->node1  app data pkts received      : [$cbr(1) getrecvpkts]"
    puts "node0->node1  throughput                  : $fwd_throughput"
    puts "node0->node1  normalized throughput       : [expr $fwd_throughput / (($opt(pktsize) * 8.0) / $opt(cbr_period))]"
    puts "node0->node1  delay                       : $fwd_delay"
    puts "node0->node1  packet error rate           : $fwd_per"
    puts ""

    #### node1 -> node0: cbr(1) sends, node0's cbr(0) receives (receiver-side metrics on cbr(0)).
    set rev_throughput   [$cbr(0) getthr]
    set rev_delay        [$cbr(0) getftt]
    set rev_per          [$cbr(0) getper]
    puts "node1->node0  app data pkts created       : [$cbr(1) getsentpkts]"
    puts "node1->node0  app data pkts received      : [$cbr(0) getrecvpkts]"
    puts "node1->node0  throughput                  : $rev_throughput"
    puts "node1->node0  normalized throughput       : [expr $rev_throughput / (($opt(pktsize) * 8.0) / $opt(cbr_period))]"
    puts "node1->node0  delay                       : $rev_delay"
    puts "node1->node0  packet error rate           : $rev_per"
    puts ""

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

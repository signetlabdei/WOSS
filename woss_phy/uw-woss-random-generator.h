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
 * @file   uw-woss-random-generator.h
 * @author Federico Guerra
 *
 * @brief  Provides the interface for WossRandomGenerator and WossRandomGeneratorTcl classes
 *
 * Provides the interface for WossRandomGenerator and WossRandomGenerator classes
 */


#ifndef UNDERWATER_WOSS_RANDOM_GENERATOR_H
#define UNDERWATER_WOSS_RANDOM_GENERATOR_H

#include <memory>
#include <random-generator-definitions.h>
#include <rng.h>
#include <tclcl.h>


/**
* @brief ns-2 RNG wrapper for woss::RandomGenerator
*
* Maps the woss seed to an ns-2 RNG substream: initialize() resets <i>seed</i> substreams
* (ns-2 rep_number_ convention); getRand()/getRandInt() abort when not initialized.
*/
class WossRandomGenerator : public woss::RandomGenerator {
  
  
    public:
      
       
    /** Default ctor: creates the RNG; seed selects the substream-reset count **/
    WossRandomGenerator( int seed = 0 ); 
    
    
    /** Copy ctor: deep-copies the RNG state **/
    WossRandomGenerator( const WossRandomGenerator& copy );

    WossRandomGenerator( WossRandomGenerator&& tmp ) = default;
    
    /** Copy assignment: deep-copies the RNG state **/
    WossRandomGenerator& operator=( const WossRandomGenerator& copy );

    WossRandomGenerator& operator=( WossRandomGenerator&& tmp ) = default;

    
    virtual ~WossRandomGenerator() override = default;
    
    
    /** Virtual factory: new WossRandomGenerator seeded with s **/
    virtual std::unique_ptr<woss::RandomGenerator> create( int s ) const override { return std::make_unique<WossRandomGenerator>(s); }
    
    /** Virtual factory: heap-allocated copy of this **/
    virtual std::unique_ptr<woss::RandomGenerator> clone() const override { return std::make_unique<WossRandomGenerator>(*this); }

    /**
    * Gets a uniform random double in [0,1); aborts if not initialized.
    *
    * @returns random value
    **/
    virtual double getRand() const;

    /**
    * Gets a uniform positive int; aborts if not initialized.
    *
    * @returns random int
    **/
    virtual int getRandInt() const;
    
    /** Initializes the RNG: resets <i>seed</i> substreams (once). **/
    virtual void initialize();

    
    protected:

    /** ns-2 RNG instance (created in the ctor initializer list) **/
    std::unique_ptr<RNG> rng;

};


/**
* @brief Tcl-attached WossRandomGenerator (Tcl class WOSS/Definitions/RandomGenerator/NS2)
*
* Binds the Tcl variable rep_number_ to the seed (ns-2 replication-number convention).
*/
class WossRandomGeneratorTcl : public WossRandomGenerator, public TclObject { 

  
  public:
    
    
  /** Default ctor: binds rep_number_ to seed **/
  WossRandomGeneratorTcl();

  virtual ~WossRandomGeneratorTcl() override = default;

  
  /**
  * Tcl command interpreter: <b>initialize</b> initializes the RNG.
  *
  * @param argc number of arguments in <i>argv</i>
  * @param argv array of strings which are the command parameters
  * @return TCL_OK or TCL_ERROR
  **/
  virtual int command(int argc, const char*const* argv) override;

  
};


#endif /* UNDERWATER_WOSS_RANDOM_GENERATOR_H */


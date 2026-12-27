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
 * @file   definitions-handler-tcl.cpp
 * @author Federico Guerra
 * 
 * @brief Provides the implementation of woss::DefHandlerTcl class
 *
 * Provides the implementation of the woss::DefHandlerTcl class
 */


#ifdef WOSS_NS_MIRACLE_SUPPORT


#include <iostream>
#include <sediment-definitions.h>
#include <time-definitions.h>
#include <time-arrival-definitions.h>
#include <ssp-definitions.h>
#include <transducer-definitions.h>
#include <altimetry-definitions.h>
#include <definitions-handler.h>
#include "definitions-handler-tcl.h"


using namespace woss;

/**
* @brief Singleton implementation of DefHandler class
*
* Singleton implementation of DefHandler class
*/
using SDefHandlerTcl = woss::Singleton< DefHandlerTcl >;


static class DefHandlerClass : public TclClass {
  public:
  DefHandlerClass() : TclClass("WOSS/Definitions/Handler") {}
  TclObject* create(int, const char*const*) {
    return( SDefHandlerTcl::instance_ptr() );
  }
} class_DefHandler;


DefHandlerTcl::DefHandlerTcl()
: debug(0)
{ 
  bind("debug", &debug);
  
  if ( debug > 0 ) 
    SDefHandler::instance().setDebug(true);
}


int DefHandlerTcl::command( int argc, const char*const* argv ) {
  Tcl& tcl = Tcl::instance();

  if ( argc == 3) {
    if(strcasecmp(argv[1], "setPressureCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setPressureCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< Pressure* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setPressureCreator error, object " << argv[2] 
                  << " is not a Pressure instance" << std::endl;
        return TCL_ERROR;
      }

      auto pressure_creator = looked_up_object->clone();

      if ( pressure_creator ) {
        SDefHandler::instance().setPressure(std::move(pressure_creator));
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
    else if(strcasecmp(argv[1], "setTimeArrCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setTimeArrCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< TimeArr* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setTimeArrCreator error, object " << argv[2] 
                  << " is not a TimeArr instance" << std::endl;
        return TCL_ERROR;
      }

      auto time_arr_creator = looked_up_object->clone();

      if ( time_arr_creator ) {
        SDefHandler::instance().setTimeArr(std::move(time_arr_creator));
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
    else if(strcasecmp(argv[1], "setSedimentCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setSedimentCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< Sediment* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setSedimentCreator error, object " << argv[2] 
                  << " is not a Sediment instance" << std::endl;
        return TCL_ERROR;
      }

      auto sediment_creator = looked_up_object->clone();

      if ( sediment_creator ) { 
        SDefHandler::instance().setSediment(std::move(sediment_creator)); 
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
    else if(strcasecmp(argv[1], "setSSPCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setSSPCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< SSP* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setSSPCreator error, object " << argv[2] 
                  << " is not a SSP instance" << std::endl;
        return TCL_ERROR;
      }

      auto ssp_creator = looked_up_object->clone();

      if ( ssp_creator ) { 
        SDefHandler::instance().setSSP(std::move(ssp_creator)); 
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
    else if(strcasecmp(argv[1], "setAltimetryCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setAltimetryCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< Altimetry* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setAltimetryCreator error, object " << argv[2] 
                  << " is not a Altimetry instance" << std::endl;
        return TCL_ERROR;
      }

      auto altimetry_creator = looked_up_object->clone();

      if ( altimetry_creator ) {
        SDefHandler::instance().setAltimetry(std::move(altimetry_creator));
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }    
    else if(strcasecmp(argv[1], "setTimeReferenceCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setTimeReferenceCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< TimeReference* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setTimeReferenceCreator error, object " << argv[2] 
                  << " is not a TimeReference instance" << std::endl;
        return TCL_ERROR;
      }

      auto time_reference = looked_up_object->clone();

      if ( time_reference ) {
        SDefHandler::instance().setTimeReference(std::move(time_reference));
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
    else if(strcasecmp(argv[1], "setRandomGeneratorCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setRandomGeneratorCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< RandomGenerator* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setRandomGeneratorCreator error, object " << argv[2] 
                  << " is not a RandomGenerator instance" << std::endl;
        return TCL_ERROR;
      }

      auto rand_generator = looked_up_object->clone();

      if ( rand_generator ) {
        SDefHandler::instance().setRandGenerator(std::move(rand_generator));
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
    else if(strcasecmp(argv[1], "setTransducerCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setTransducerCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< Transducer* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setTransducerCreator error, object " << argv[2] 
                  << " is not a Transducer instance" << std::endl;
        return TCL_ERROR;
      }

      auto transducer = looked_up_object->clone();

      if ( transducer ) {
        SDefHandler::instance().setTransducer(std::move(transducer));
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
    else if(strcasecmp(argv[1], "setLocationCreator") == 0) {
      if (debug) 
        std::cout << "DefHandlerTcl::command() setLocationCreator called"  << std::endl;

      auto looked_up_object = dynamic_cast< Location* >( tcl.lookup(argv[2]) );

      if ( looked_up_object == nullptr ) {
        std::cerr << "DefHandlerTcl::command() setLocationCreator error, object " << argv[2] 
                  << " is not a Location instance" << std::endl;
        return TCL_ERROR;
      }

      auto location = looked_up_object->clone();

      if ( location ) {
        SDefHandler::instance().setLocation(std::move(location));
        
        return TCL_OK;
      }
      else return TCL_ERROR;
    }
  }
  return TclObject::command(argc, argv);
}


#endif // WOSS_NS_MIRACLE_SUPPORT
 

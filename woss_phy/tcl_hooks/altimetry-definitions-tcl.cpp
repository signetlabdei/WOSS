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
 * @file   altimetry-definitions-tcl.cpp
 * @author Federico Guerra
 *
 * @brief  Implementations and library for woss::Altimetry Tcl class 
 *
 * Implementations and library for woss::Altimetry Tcl class
 */

#ifdef WOSS_NS_MIRACLE_SUPPORT

#include "altimetry-definitions-tcl.h"


using namespace woss;


static class AltimetryClass : public TclClass {
public:
  AltimetryClass() : TclClass("WOSS/Definitions/Altimetry/Flat") {}
  TclObject* create(int, const char*const*) {
    return( new AltimetryTcl() );
  }
} class_Altimetry;


static class AltimetryBretschneiderClass : public TclClass {
public:
  AltimetryBretschneiderClass() : TclClass("WOSS/Definitions/Altimetry/Bretschneider") {}
  TclObject* create(int, const char*const*) {
    return( new AltimBretschneiderTcl() );
  }
} class_Altimetry_Bretschneider;


static class AltimetryParametricClass : public TclClass {
public:
  AltimetryParametricClass() : TclClass("WOSS/Definitions/Altimetry/Parametric") {}
  TclObject* create(int, const char*const*) {
    return( new AltimetryParametricTcl() );
  }
} class_Altimetry_Parametric;


AltimetryTcl::AltimetryTcl()
: Altimetry()
{
  bind("evolution_time_quantum", &evolution_time_quantum); 
  bind("range", &range);
  bind("total_range_steps", &total_range_steps);
  bind("depth", &depth);
  
//   if ( evolution_time_quantum < 0 ) 
//      evolution_time_quantum = HUGE_VAL;
}

int AltimetryTcl::command( int argc, const char*const* argv ) {

  if ( argc == 3) {
    if(strcasecmp(argv[1], "setDebug") == 0) {
      int tmp_int = atoi(argv[2]);
      bool tmp_debug = tmp_int > 0 ? true : false;
      woss::Altimetry::setDebug(tmp_debug);

      if (debug) 
        std::cout << "AltimetryTcl::command() setDebug called = " << tmp_debug << std::endl;

      return TCL_OK;
    }
  }
  return TclObject::command(argc, argv);
}

AltimBretschneiderTcl::AltimBretschneiderTcl()
: AltimBretschneider()
{
  bind("evolution_time_quantum", &evolution_time_quantum);
  bind("range", &range);
  bind("total_range_steps", &total_range_steps);
  bind("depth", &depth);
  bind("characteristic_height",&char_height);
  bind("average_period",&average_period);
  
//   if ( evolution_time_quantum < 0 ) 
//     evolution_time_quantum = HUGE_VAL;
}

int AltimBretschneiderTcl::command( int argc, const char*const* argv ) {

  if ( argc == 3) {
    if(strcasecmp(argv[1], "setDebug") == 0) {
      int tmp_int = atoi(argv[2]);
      bool tmp_debug = tmp_int > 0 ? true : false;
      woss::Altimetry::setDebug(tmp_debug);

      if (debug) 
        std::cout << "AltimBretschneiderTcl::command() setDebug called = " << tmp_debug << std::endl;

      return TCL_OK;
    }
  }
  return TclObject::command(argc, argv);
}

AltimetryParametricTcl::AltimetryParametricTcl()
: AltimetryTcl()
{
}

int AltimetryParametricTcl::command( int argc, const char*const* argv ) {

  if ( argc == 4) {
    if(strcasecmp(argv[1], "insertValue") == 0) {
      double v_range = atof(argv[2]);
      double v_alt = atof(argv[3]);
      insertValue( v_range, v_alt );

      if (debug) 
        std::cout << "AltimetryParametricTcl::command() insertValue called = " << v_range << " " << v_alt << std::endl;

      return TCL_OK;
    }
  } else if ( argc == 3) {
    if(strcasecmp(argv[1], "removeValue") == 0) {
      double v_range = atof(argv[2]);
      eraseValue( v_range );

      if (debug) 
        std::cout << "AltimetryParametricTcl::command() removeValue called = " << v_range << std::endl;

      return TCL_OK;
    } else if(strcasecmp(argv[1], "setDebug") == 0) {
      int tmp_int = atoi(argv[2]);
      bool tmp_debug = tmp_int > 0 ? true : false;
      woss::Altimetry::setDebug(tmp_debug);

      if (debug) 
        std::cout << "AltimetryParametricTcl::command() setDebug called = " << tmp_debug << std::endl;

      return TCL_OK;
    }
  }
  return AltimetryTcl::command(argc, argv);
}

#endif // WOSS_NS_MIRACLE_SUPPORT

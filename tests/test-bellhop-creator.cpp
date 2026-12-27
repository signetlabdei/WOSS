/* WOSS - World Ocean Simulation System -
 *
 * Copyright (C) 2026 2027 Federico Guerra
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
 * @file   test-bellhop-creator.cpp
 * @author Federico Guerra
 *
 * @brief Provides the implementation of woss::TestBellhopCreator class
 *
 * Provides the implementation of the woss::TestBellhopCreator class
 */


#include <cassert>
#include "test-bellhop-creator.h"

using namespace woss;


TestBellhopCreator::TestBellhopCreator()
: BellhopCreator()
{
}


std::unique_ptr<Woss> const TestBellhopCreator::createWoss( const CoordZ& tx, const CoordZ& rx, double start_frequency, double end_frequency ) const {
  SimTime time = getSimTime( tx, rx );
  assert( time.start_time.isValid() && time.end_time.isValid() );

  auto ret_value = std::make_unique<TestBellhopWoss>( tx, rx, time.start_time, time.end_time, start_frequency, end_frequency, getFrequencyStep() );
  if ( initializeBhWoss(*ret_value) == false) {
    assert(false);
  }
  return ret_value;
}
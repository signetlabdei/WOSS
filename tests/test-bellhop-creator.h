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
 * @file   test-bellhop-creator.h
 * @author Federico Guerra
 *
 * @brief Provides the interface for TestBellhopCreator class
 *
 * Provides the interface for the TestBellhopCreator class: a test-only
 * woss::BellhopCreator subclass whose only override creates
 * TestBellhopWoss instances instead of BellhopWoss ones. All
 * configuration state, setters and the initialization sequence are
 * inherited unchanged.
 */


#ifndef TEST_BELLHOP_CREATOR_H
#define TEST_BELLHOP_CREATOR_H


#include <memory>
#include "bellhop-creator.h"
#include "test-bellhop-woss.h"


namespace woss {

  /**
  * @brief Test-only BellhopCreator that creates TestBellhopWoss objects
  *
  * TestBellhopCreator overrides only createWoss(): the constructed dynamic
  * type is TestBellhopWoss, while the configuration chain
  * ( initializeBhWoss() -> initializeWoss() -> BellhopWoss::initialize() )
  * is the inherited production one, unchanged.
  **/
  class TestBellhopCreator : public BellhopCreator {

    public:

    /**
    * TestBellhopCreator default constructor
    **/
    TestBellhopCreator();

    virtual ~TestBellhopCreator() override = default;

    /**
    * Returns a pointer to a valid, initialized TestBellhopWoss for given parameters
    * @param tx const reference to a valid CoordZ object ( transmitter )
    * @param rx const reference to a valid CoordZ object ( receiver )
    * @param start_frequency start frequency [Hz]
    * @param end_frequency end frequency [Hz]
    * @returns a std::unique_ptr to a properly initialized TestBellhopWoss object
    **/
    virtual std::unique_ptr<Woss> const createWoss( const CoordZ& tx, const CoordZ& rx, double start_frequency, double end_frequency ) const override;

  };

}

#endif /* TEST_BELLHOP_CREATOR_H */
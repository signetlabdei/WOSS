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
 * @file   bathymetry-utm-csv-db-creator.cpp
 * @author Federico Guerra
 *
 * @brief Provides the implementation of woss::BathyUtmCsvDbCreator class
 */

 

#include <cassert>
#include "bathymetry-utm-csv-db-creator.h"
#include "bathymetry-utm-csv-db.h"


using namespace woss;


BathyUtmCsvDbCreator::BathyUtmCsvDbCreator()
:
  separator(','),
  db_spacing(1.0),
  total_northing_values(0),
  total_easting_values(0),
  range_easting_start(0.0),
  range_easting_end(0.0),
  range_northing_start(0.0),
  range_northing_end(0.0),
  approx_land_to_sea_surface(false)
{
}


std::unique_ptr<WossDb> BathyUtmCsvDbCreator::createWossDb() const {
  assert( pathname.length() > 0 );

  auto woss_db = std::make_unique<BathyUtmCsvDb>( pathname );

  woss_db->setCSVSeparator( separator );
  woss_db->setDbSpacing( db_spacing );
  woss_db->setDbTotalValues( total_northing_values, total_easting_values );
  woss_db->setDbRangeEasting( range_easting_start, range_easting_end );
  woss_db->setDbRangeNorthing( range_northing_start, range_northing_end );
  woss_db->setLandApproximationFlag( approx_land_to_sea_surface );

  if( initializeDb( *woss_db ) == false) {
    assert(false);
  }

  return( woss_db );
}


bool BathyUtmCsvDbCreator::initializeDb( WossDb& woss_db ) const {
  return( WossDbCreator::initializeDb( woss_db ) );
}

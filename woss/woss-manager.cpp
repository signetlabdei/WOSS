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
 * @file   woss-manager.cpp
 * @author Federico Guerra
 * 
 * @brief Provides the implementation of woss::WossManager, woss::WossManagerResDb and woss::WossManagerResDbMT classes
 *
 * Provides the implementation of woss::WossManager, woss::WossManagerResDb and woss::WossManagerResDbMT classes
 */


#include <future>
#include <thread>
#include <iomanip>
#include <definitions-handler.h>
#include "woss-manager.h"

#ifdef WOSS_MULTITHREAD
#include <thread-pool-definitions.h>
#endif // WOSS_MULTITHREAD

using namespace woss;

const Time WossManager::NO_EVOLUTION_TIME = {1, 1, 1901 , 1, 1, 1};

WossManager::WossManager()
: woss_creator(nullptr),
  debug(false),
  is_time_evolution_active(false),
  is_time_arr_avg(false),
  is_pressure_avg(false)
{

}


std::unique_ptr<TimeArr> WossManager::getWossTimeArr( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createImpulse() ) ); // it is the same node!
    
  if ( debug ) 
    std::cout << "WossManager::getWossTimeArr() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) << std::endl; 

  auto curr_woss = getWoss( tx_coordz, rx_coordz, start_frequency, end_frequency );

  bool has_to_run = curr_woss->timeEvolve(time_value);
  [[maybe_unused]] bool is_ok = true;

  if ( has_to_run )
    is_ok = curr_woss->run();
  assert( is_ok );
  
  if ( start_frequency == end_frequency ) {
    if ( is_time_arr_avg )
      return( curr_woss->getAvgTimeArr( start_frequency, tx_coordz.getDepth() ) );
    return( curr_woss->getTimeArr( start_frequency, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) ) );
  }
  else {
    std::unique_ptr<TimeArr> sum = nullptr;
    auto it = curr_woss->freq_lower_bound( start_frequency );
    const auto it_stop = curr_woss->freq_lower_bound( end_frequency );
    const bool stop_in_grid = ( it_stop != curr_woss->getFrequencies().end() );

    // Inclusive iteration over [lb(f0), lb(f1)]; when the grid does not reach f1
    // (it_stop == end()), cover every grid frequency from lb(f0) to the last one.
    for ( ; ; ++it ) {
      if ( it == it_stop ) {
        if ( !stop_in_grid )
          break;
      }
      else if ( it == curr_woss->getFrequencies().end() ) {
        break;
      }

      std::unique_ptr<TimeArr> curr_time_arr = nullptr;
      if ( is_time_arr_avg )
        curr_time_arr = curr_woss->getAvgTimeArr( *it, tx_coordz.getDepth() );
      else
        curr_time_arr = curr_woss->getTimeArr( *it, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) );

      if ( sum == nullptr )
        sum = std::move( curr_time_arr );
      else {
        *sum += *curr_time_arr;
        curr_time_arr.reset();
      }
    }
    return sum;
  }
}


std::unique_ptr<TimeArr> WossManager::getWossTimeArr( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, double time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createImpulse() ) ); // it is the same node!

  SimTime sim_time = woss_creator->getSimTime(tx_coordz,rx_coordz);
  if ( sim_time.start_time.isValid() ) {
    Time time = sim_time.start_time + (time_t)time_value;
    
    if (debug) 
      std::cout << "WossManager::getWossTimeArr() time value in seconds = " << time_value
                << "; start sime time = " << sim_time.start_time << "; computed time = " << time << std::endl;
    
    return getWossTimeArr(tx_coordz, rx_coordz, start_frequency, end_frequency, time );
  }
  else {
    std::cout << "WossManager::getWossTimeArr() WARNING, invalid start time for tx = " << tx_coordz << "; rx = " 
              << rx_coordz << std::endl;
                
    return nullptr;
  }
}


std::unique_ptr<Pressure> WossManager::getWossPressure( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createPressure(1.0, 0) ); // it is the same node!
    
  if (debug) 
    std::cout << "WossManager::getWossPressure() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) << std::endl; 

  auto curr_woss = getWoss( tx_coordz, rx_coordz, start_frequency, end_frequency );
  
  bool has_to_run = curr_woss->timeEvolve(time_value);
  [[maybe_unused]] bool is_ok = true;

  if ( has_to_run )
    is_ok = curr_woss->run();
  assert( is_ok );
  
  if ( start_frequency == end_frequency ) {
    if ( is_pressure_avg )
      return( curr_woss->getAvgPressure( start_frequency, tx_coordz.getDepth() ) );
    return( curr_woss->getPressure( start_frequency, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) ) );
  }
  else {
    std::unique_ptr<Pressure> sum_avg = nullptr;
    auto it = curr_woss->freq_lower_bound( start_frequency );
    const auto it_stop = curr_woss->freq_lower_bound( end_frequency );
    const bool stop_in_grid = ( it_stop != curr_woss->getFrequencies().end() );

    // Inclusive iteration over [lb(f0), lb(f1)]; when the grid does not reach f1
    // (it_stop == end()), cover every grid frequency from lb(f0) to the last one.
    for ( ; ; ++it ) {
      if ( it == it_stop ) {
        if ( !stop_in_grid )
          break;
      }
      else if ( it == curr_woss->getFrequencies().end() ) {
        break;
      }

      std::unique_ptr<Pressure> curr_press = nullptr;
      if ( is_pressure_avg )
        curr_press = curr_woss->getAvgPressure( *it, tx_coordz.getDepth() );
      else
        curr_press = curr_woss->getPressure( *it, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) );

      if ( sum_avg == nullptr )
        sum_avg = std::move( curr_press );
      else {
        *sum_avg += *curr_press;
        curr_press.reset();
      }
    }
    return sum_avg;
  }
}


std::unique_ptr<Pressure> WossManager::getWossPressure( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, double time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createPressure(1.0, 0) ); // it is the same node!

  SimTime sim_time = woss_creator->getSimTime(tx_coordz,rx_coordz);
  if ( sim_time.start_time.isValid() ) {
    Time time = sim_time.start_time + (time_t)time_value;

    if (debug) 
      std::cout << "WossManager::getWossPressure() time value in seconds = " << time_value
                << "; start sime time = " << sim_time.start_time << "; computed time = " << time << std::endl;

    return getWossPressure(tx_coordz, rx_coordz, start_frequency, end_frequency, time );
  }
  else {
    std::cout << "WossManager::getWossPressure() WARNING, invalid start time for tx = " << tx_coordz << "; rx = " 
              << rx_coordz << std::endl;

    return nullptr;
  }
}


PressureVector WossManager::getWossPressure( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, const Time& time_value ) {
  PressureVector ret_value;

  for ( const auto& it : coordinates ) {
    ret_value.emplace_back( getWossPressure( it.first, it.second, start_frequency, end_frequency, time_value ) );
  }
  return ret_value;
}


PressureVector WossManager::getWossPressure( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, double time_value ) {
  PressureVector ret_value;

  for ( const auto& it : coordinates ) {
    SimTime sim_time = woss_creator->getSimTime(it.first, it.second);

    if ( sim_time.start_time.isValid() ) {
      Time time = sim_time.start_time + (time_t)time_value;
 
      if (debug) 
        std::cout << "WossManager::getWossPressure() time value in seconds = " << time_value
                  << "; start sime time = " << sim_time.start_time << "; computed time = " << time << std::endl;

      ret_value.emplace_back( getWossPressure( it.first, it.second, start_frequency, end_frequency, time ) );
    }
    else {
      std::cout << "WossManager::getWossPressure() WARNING, invalid start time for tx = " << it.first << "; rx = " 
                << it.second << std::endl;

      ret_value.emplace_back( SDefHandler::instance().createPressure( Pressure::createNotValid() ) );
    }
  }
  return ret_value; 
}


TimeArrVector WossManager::getWossTimeArr( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, const Time& time_value ) {
  TimeArrVector ret_value;
  
  for ( const auto& it : coordinates ) {
    ret_value.emplace_back( getWossTimeArr( it.first, it.second, start_frequency, end_frequency, time_value ) );
  }
  return ret_value;
}


TimeArrVector WossManager::getWossTimeArr( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, double time_value ) {
  TimeArrVector ret_value;

  for ( const auto& it : coordinates ) {
    SimTime sim_time = woss_creator->getSimTime(it.first, it.second);
    
    if ( sim_time.start_time.isValid() ) {
      Time time = sim_time.start_time + (time_t)time_value;
      
      if (debug) 
        std::cout << "WossManager::getWossTimeArr() time value in seconds = " << time_value
                  << "; start sime time = " << sim_time.start_time << "; computed time = " << time << std::endl;

      ret_value.emplace_back( getWossTimeArr( it.first, it.second, start_frequency, end_frequency, time ) );
    }
    else {
      std::cout << "WossManager::getWossTimeArr() WARNING, invalid start time for tx = " << it.first << "; rx = " 
                << it.second << std::endl;

      ret_value.emplace_back( SDefHandler::instance().createTimeArr( TimeArr::createNotValid() ) );
    }
  }
  return ret_value; 
}


std::shared_ptr<Woss> WossManager::getActiveWoss( const CoordZ& tx, const CoordZ& rx, double start_frequency, double end_frequency ) {
  return const_cast< woss::WossManager* >( this )->getWoss( tx, rx, start_frequency, end_frequency );
}


/////////
WossManagerResDb::WossManagerResDb()
:  woss_db_manager(nullptr)
{

}


std::unique_ptr<TimeArr> WossManagerResDb::getWossTimeArr( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createImpulse() ) ); // it is the same node!
   
  if ( debug ) 
    std::cout << "WossManagerResDb::getWossTimeArr() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) << std::endl; 

  bool valid = true;

  double freq_step = woss_creator->getFrequencyStep(tx_coordz,rx_coordz);
  int i = 0;
  const Time* time = nullptr;
  
  if ( is_time_evolution_active == false ) {
    time = &NO_EVOLUTION_TIME;
  }
  else 
    time = &time_value;
  
  auto sum = dbGetTimeArr( tx_coordz, rx_coordz, (start_frequency + ((double)i) * freq_step ), *time );
  
  if ( debug && sum != nullptr ) 
    std::cout << "WossManagerResDb::getWossTimeArr() first TimeArr in db " << *sum << std::endl; 
  
  i++;
  valid = valid && sum->isValid();
  
  for( ; i <= floor( ( end_frequency - start_frequency) / freq_step ); i++ ) {
      auto curr_time_arr = dbGetTimeArr( tx_coordz, rx_coordz, (start_frequency + ((double)i) * freq_step ), *time );
      valid = valid && curr_time_arr->isValid();

      if ( debug && curr_time_arr != nullptr ) 
        std::cout << "WossManagerResDb::getWossTimeArr() " << i << "-th TimeArr in db" << *curr_time_arr << std::endl; 

      if (!valid) { 
        break;
      }
      *sum += *curr_time_arr;

      if ( debug && sum != nullptr ) 
        std::cout << "WossManagerResDb::getWossTimeArr() sum TimeArr " << *sum << std::endl; 

      curr_time_arr.reset();
  }
  if (valid) 
    return sum;
  
  sum->clear();

  [[maybe_unused]] bool is_ok = true;
  auto curr_woss = getWoss( tx_coordz, rx_coordz, start_frequency, end_frequency );

  if ( curr_woss->timeEvolve(time_value) ) 
    is_ok = curr_woss->run();
  assert(is_ok);
  
  auto it = curr_woss->freq_lower_bound( start_frequency );
  const auto it_stop = curr_woss->freq_lower_bound( end_frequency );
  const bool stop_in_grid = ( it_stop != curr_woss->getFrequencies().end() );

  // Inclusive iteration over [lb(f0), lb(f1)]; when the grid does not reach f1
  // (it_stop == end()), cover every grid frequency from lb(f0) to the last one.
  for ( ; ; ++it ) {
    if ( it == it_stop ) {
      if ( !stop_in_grid )
        break;
    }
    else if ( it == curr_woss->getFrequencies().end() ) {
      break;
    }

    std::unique_ptr<TimeArr> curr_time_arr = nullptr;
    if ( is_time_arr_avg )
      curr_time_arr = curr_woss->getAvgTimeArr( *it, tx_coordz.getDepth() );
    else
      curr_time_arr = curr_woss->getTimeArr( *it, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) );

    assert(curr_time_arr != nullptr);

    if ( debug ) 
      std::cout << "WossManagerResDb::getWossTimeArr() " << i << "-th TimeArr " << *curr_time_arr << std::endl; 

    dbInsertTimeArr( tx_coordz, rx_coordz, *it, *time, *curr_time_arr );
    *sum += *curr_time_arr;
    curr_time_arr.reset();
  }

  if ( debug && sum != nullptr ) 
    std::cout << "WossManagerResDb::getWossTimeArr() final TimeArr " << *sum << std::endl; 

  return sum; 
}


std::unique_ptr<Pressure> WossManagerResDb::getWossPressure( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createPressure(1.0, 0) ); // it is the same node!
  
  if ( debug ) 
    std::cout << "WossManagerResDb::getWossPressure() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) << std::endl; 
  
  bool valid = true;
  double freq_step = woss_creator->getFrequencyStep(tx_coordz,rx_coordz);
  int i = 0;
 
  const Time* time = nullptr;

  if ( is_time_evolution_active == false ) {
    time = &NO_EVOLUTION_TIME;
  }
  else 
    time = &time_value;

  auto press_temp = dbGetPressure( tx_coordz, rx_coordz, (start_frequency + ((double)i) * freq_step ), *time );
  
  // create a time arr
  auto sum_avg = SDefHandler::instance().createTimeArr( *press_temp );

  valid = valid && sum_avg->isValid();

  for( ; i <= floor( ( end_frequency - start_frequency) / freq_step ); i++ ) {
    auto curr_press = dbGetPressure( tx_coordz, rx_coordz, (start_frequency + ((double)i) * freq_step), *time );
    
    valid = valid && curr_press->isValid();
    if (!valid) {
      break;
    }
    *sum_avg += TimeArr(*curr_press);
    curr_press.reset();
  }
  if (valid) {
    auto ret_val = SDefHandler::instance().createPressure( *sum_avg );
    return ret_val;
  }

  sum_avg->clear();

  [[maybe_unused]] bool is_ok = false;
  auto curr_woss = getWoss( tx_coordz, rx_coordz, start_frequency, end_frequency );
  
  if ( curr_woss->timeEvolve(time_value) ) 
    is_ok = curr_woss->run();
  assert(is_ok);
  
  auto it = curr_woss->freq_lower_bound( start_frequency );
  const auto it_stop = curr_woss->freq_lower_bound( end_frequency );
  const bool stop_in_grid = ( it_stop != curr_woss->getFrequencies().end() );

  // Inclusive iteration over [lb(f0), lb(f1)]; when the grid does not reach f1
  // (it_stop == end()), cover every grid frequency from lb(f0) to the last one.
  for ( ; ; ++it ) {
    if ( it == it_stop ) {
      if ( !stop_in_grid )
        break;
    }
    else if ( it == curr_woss->getFrequencies().end() ) {
      break;
    }

    std::unique_ptr<Pressure> curr_press = nullptr;
    if ( is_pressure_avg )
      curr_press = curr_woss->getAvgPressure( *it, tx_coordz.getDepth() );
    else
      curr_press = curr_woss->getPressure( *it, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) );
    dbInsertPressure( tx_coordz, rx_coordz, *it, *time, *curr_press );
    *sum_avg += TimeArr(*curr_press);
    curr_press.reset();
  }

  auto ret_val = SDefHandler::instance().createPressure( *sum_avg );
  return ret_val;
}

#ifdef WOSS_MULTITHREAD
WossManagerResDbMT::WossManagerResDbMT() 
: max_thread_number(0),
  concurrent_threads(0),
  request_mutex(),
  active_woss(),
  use_thread_pool(false),
  thread_pool(),
  thread_pool_mutex()
{
  // can be zero!
  max_thread_number = std::thread::hardware_concurrency();
  if ( max_thread_number > MAX_TOTAL_THREADS )
    max_thread_number = MAX_TOTAL_THREADS;

  checkConcurrentThreads();
}


void WossManagerResDbMT::checkConcurrentThreads() {
  if ( concurrent_threads == 0 ) 
    concurrent_threads = max_thread_number;
  else 
    concurrent_threads = std::min( max_thread_number, concurrent_threads );

  if (debug)
    std::cout << "WossManagerResDbMT::checkConcurrentThreads() " << concurrent_threads << std::endl;
}


PressureVector WossManagerResDbMT::getWossPressure( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( concurrent_threads == 0 ) 
    return WossManager::getWossPressure( coordinates, start_frequency, end_frequency, time_value );

  PressureVector replies;
  std::vector< std::future< std::unique_ptr<Pressure> > > futures;
  unsigned int total_queries = coordinates.size();

  if (use_thread_pool == false)
  {
    auto coord_iter = coordinates.cbegin();
    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    while (coord_iter != coordinates.cend()) {
      for ( unsigned int cnt = 0; cnt < concurrent_threads && coord_iter != coordinates.cend(); cnt++, coord_iter++) {
        futures.emplace_back( std::async( std::launch::async, [this]( const CoordZ& tx, const CoordZ& rx, double sf, double ef, const Time& tv ) 
                                                              { 
                                                                return this->getWossPressure(tx, rx, sf, ef, tv);
                                                              }, coord_iter->first, coord_iter->second, start_frequency, end_frequency, time_value) );
        total_thread_created++;
      }

      for (auto& val : futures) {
        replies.emplace_back( val.get() );
        total_thread_ended++;
      }
      futures.clear();
    }

    if (debug)
      std::cout << "WossManagerResDbMT::getWossPressure() total queries = " << total_queries 
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = " 
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl; 

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }
  else {
    if ( coordinates.size() == 0 )
      return replies;

    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    size_t pool_size = std::min<size_t>( concurrent_threads, coordinates.size() );

    {
      std::unique_lock<std::mutex> pool_lock( thread_pool_mutex );

      if ( thread_pool == nullptr || thread_pool->getNumThreads() != pool_size )
        thread_pool = std::make_unique<ThreadPool>( pool_size );
    }

    for (const auto& coord_iter : coordinates) {
      total_thread_created++;
      futures.emplace_back(
        thread_pool->submit( [this, tx = coord_iter.first, rx = coord_iter.second, time_value, start_frequency, end_frequency]() mutable {
          return this->getWossPressure( tx, rx, start_frequency, end_frequency, time_value );
        } )
      );
    }

    for (auto& val : futures) {
      replies.emplace_back( val.get() );
      total_thread_ended++;
    }
    futures.clear();

    if (debug)
      std::cout << "WossManagerResDbMT::getWossPressure() total queries = " << total_queries
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = "
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl;

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }
  return replies;
}


PressureVector WossManagerResDbMT::getWossPressure( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, double time_value ) {
  if ( concurrent_threads == 0 ) 
    return WossManager::getWossPressure( coordinates, start_frequency, end_frequency, time_value );

  PressureVector replies;
  std::vector< std::future< std::unique_ptr<Pressure> > > futures;
  unsigned int total_queries = coordinates.size();

  if (use_thread_pool == false) {
    auto coord_iter = coordinates.cbegin();
    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    while (coord_iter != coordinates.cend()) {
      for ( unsigned int cnt = 0; cnt < concurrent_threads && coord_iter != coordinates.cend(); cnt++, coord_iter++) {
        SimTime sim_time = getWossCreator()->getSimTime(coord_iter->first, coord_iter->second);
        if ( sim_time.start_time.isValid() ) {
          Time time = sim_time.start_time + (time_t)time_value;
          futures.emplace_back( std::async( std::launch::async, [this]( const CoordZ& tx, const CoordZ& rx, double sf, double ef, const Time& tv ) 
                                                                { 
                                                                  return this->getWossPressure(tx, rx, sf, ef, tv);
                                                                }, coord_iter->first, coord_iter->second, start_frequency, end_frequency, time) );
          total_thread_created++;
        }
        else {
          std::cout << "WossManagerResDbMT::getWossPressure() WARNING, invalid start time for tx = " << coord_iter->first << "; rx = " 
                    << coord_iter->second << std::endl;
          auto sentinel_press = SDefHandler::instance().createPressure( Pressure::createNotValid() );
          futures.emplace_back( std::async( std::launch::deferred, [press = std::move( sentinel_press )]() mutable { return std::move( press ); } ) );
          total_thread_created++;
        }
      }

      for (auto& val : futures) {
        replies.emplace_back( val.get() );
        total_thread_ended++;
      }
      futures.clear();
    }

    if (debug)
      std::cout << "WossManagerResDbMT::getWossPressure() total queries = " << total_queries 
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = " 
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl; 

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }
  else {
    if ( coordinates.size() == 0 )
      return replies;

    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    size_t pool_size = std::min<size_t>( concurrent_threads, coordinates.size() );

    {
      std::unique_lock<std::mutex> pool_lock( thread_pool_mutex );

      if ( thread_pool == nullptr || thread_pool->getNumThreads() != pool_size )
        thread_pool = std::make_unique<ThreadPool>( pool_size );
    }

    for (const auto& coord_iter : coordinates) {
      SimTime sim_time = getWossCreator()->getSimTime(coord_iter.first, coord_iter.second);
      if ( sim_time.start_time.isValid() ) {
        Time time = sim_time.start_time + (time_t)time_value;
        total_thread_created++;
        futures.emplace_back(
          thread_pool->submit( [this, tx = coord_iter.first, rx = coord_iter.second, time, start_frequency, end_frequency]() mutable {
            return this->getWossPressure( tx, rx, start_frequency, end_frequency, time );
          } )
        );
      }
      else {
        std::cout << "WossManagerResDbMT::getWossPressure() WARNING, invalid start time for tx = " << coord_iter.first << "; rx = "
                  << coord_iter.second << std::endl;
        auto sentinel_press = SDefHandler::instance().createPressure( Pressure::createNotValid() );
        total_thread_created++;
        futures.emplace_back( thread_pool->submit( [press = std::move( sentinel_press )]() mutable { return std::move( press ); } ) );
      }
    }

    for (auto& val : futures) {
      replies.emplace_back( val.get() );
      total_thread_ended++;
    }
    futures.clear();

    if (debug)
      std::cout << "WossManagerResDbMT::getWossPressure() total queries = " << total_queries
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = "
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl;

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }

  return replies;
}


TimeArrVector WossManagerResDbMT::getWossTimeArr( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( concurrent_threads == 0 )
    return WossManager::getWossTimeArr( coordinates, start_frequency, end_frequency, time_value );

  TimeArrVector replies;
  std::vector< std::future< std::unique_ptr<TimeArr> > > futures;
  unsigned int total_queries = coordinates.size();

  if (use_thread_pool == false) {
    auto coord_iter = coordinates.cbegin();
    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    while (coord_iter != coordinates.cend()) {
      for ( unsigned int cnt = 0; cnt < concurrent_threads && coord_iter != coordinates.cend(); cnt++, coord_iter++) {
        futures.emplace_back( std::async( std::launch::async, [this]( const CoordZ& tx, const CoordZ& rx, double sf, double ef, const Time& tv ) 
                                                              { 
                                                                return this->getWossTimeArr(tx, rx, sf, ef, tv);
                                                              }, coord_iter->first, coord_iter->second, start_frequency, end_frequency, time_value) );
        total_thread_created++;
      }

      for (auto& val : futures) {
        replies.emplace_back( val.get() );
        total_thread_ended++;
      }
      futures.clear();
    }

    if (debug)
      std::cout << "WossManagerResDbMT::getWossTimeArr() total queries = " << total_queries 
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = " 
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl; 

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }
  else {
    if ( coordinates.size() == 0 )
      return replies;

    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    size_t pool_size = std::min<size_t>( concurrent_threads, coordinates.size() );

    {
      std::unique_lock<std::mutex> pool_lock( thread_pool_mutex );

      if ( thread_pool == nullptr || thread_pool->getNumThreads() != pool_size )
        thread_pool = std::make_unique<ThreadPool>( pool_size );
    }

    for (const auto& coord_iter : coordinates) {
      total_thread_created++;
      futures.emplace_back(
        thread_pool->submit( [this, tx = coord_iter.first, rx = coord_iter.second, time_value, start_frequency, end_frequency]() mutable {
          return this->getWossTimeArr( tx, rx, start_frequency, end_frequency, time_value );
        } )
      );
    }

    for (auto& val : futures) {
      replies.emplace_back( val.get() );
      total_thread_ended++;
    }
    futures.clear();

    if (debug)
      std::cout << "WossManagerResDbMT::getWossTimeArr() total queries = " << total_queries
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = "
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl;

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }

  return replies;
}


TimeArrVector WossManagerResDbMT::getWossTimeArr( const CoordZPairVect& coordinates, double start_frequency, double end_frequency, double time_value ) {
  if ( concurrent_threads == 0 ) 
    return WossManager::getWossTimeArr( coordinates, start_frequency, end_frequency, time_value );

  TimeArrVector replies;
  std::vector< std::future< std::unique_ptr<TimeArr> > > futures;
  unsigned int total_queries = coordinates.size();

  if (use_thread_pool == false) {
    auto coord_iter = coordinates.cbegin();
    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    while (coord_iter != coordinates.cend()) {
      for ( unsigned int cnt = 0; cnt < concurrent_threads && coord_iter != coordinates.cend(); cnt++, coord_iter++) {
        SimTime sim_time = getWossCreator()->getSimTime(coord_iter->first, coord_iter->second);
        if ( sim_time.start_time.isValid() ) {
          Time time = sim_time.start_time + (time_t)time_value;
          futures.emplace_back( std::async( std::launch::async, [this]( const CoordZ& tx, const CoordZ& rx, double sf, double ef, const Time& tv ) 
                                                                { 
                                                                  return this->getWossTimeArr(tx, rx, sf, ef, tv);
                                                                }, coord_iter->first, coord_iter->second, start_frequency, end_frequency, time) );
          total_thread_created++;
        }
        else {
          std::cout << "WossManagerResDbMT::getWossTimeArr() WARNING, invalid start time for tx = " << coord_iter->first << "; rx = " 
                    << coord_iter->second << std::endl;
          auto sentinel_time_arr = SDefHandler::instance().createTimeArr( TimeArr::createNotValid() );
          futures.emplace_back( std::async( std::launch::deferred, [time_arr = std::move( sentinel_time_arr )]() mutable { return std::move( time_arr ); } ) );
          total_thread_created++;
        }
      }

      for (auto& val : futures) {
        replies.emplace_back( val.get() );
        total_thread_ended++;
      }
      futures.clear();
    }

    if (debug)
      std::cout << "WossManagerResDbMT::getWossTimeArr() total queries = " << total_queries 
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = " 
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl; 

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }
  else {
    if ( coordinates.size() == 0 )
      return replies;

    unsigned int total_thread_created = 0;
    unsigned int total_thread_ended = 0;

    size_t pool_size = std::min<size_t>( concurrent_threads, coordinates.size() );

    {
      std::unique_lock<std::mutex> pool_lock( thread_pool_mutex );

      if ( thread_pool == nullptr || thread_pool->getNumThreads() != pool_size )
        thread_pool = std::make_unique<ThreadPool>( pool_size );
    }

    for (const auto& coord_iter : coordinates) {
      SimTime sim_time = getWossCreator()->getSimTime(coord_iter.first, coord_iter.second);
      if ( sim_time.start_time.isValid() ) {
        Time time = sim_time.start_time + (time_t)time_value;
        total_thread_created++;
        futures.emplace_back(
          thread_pool->submit( [this, tx = coord_iter.first, rx = coord_iter.second, time, start_frequency, end_frequency]() mutable {
            return this->getWossTimeArr( tx, rx, start_frequency, end_frequency, time );
          } )
        );
      }
      else {
        std::cout << "WossManagerResDbMT::getWossTimeArr() WARNING, invalid start time for tx = " << coord_iter.first << "; rx = "
                  << coord_iter.second << std::endl;
        auto sentinel_time_arr = SDefHandler::instance().createTimeArr( TimeArr::createNotValid() );
        total_thread_created++;
        futures.emplace_back( thread_pool->submit( [time_arr = std::move( sentinel_time_arr )]() mutable { return std::move( time_arr ); } ) );
      }
    }

    for (auto& val : futures) {
      replies.emplace_back( val.get() );
      total_thread_ended++;
    }
    futures.clear();

    if (debug)
      std::cout << "WossManagerResDbMT::getWossTimeArr() total queries = " << total_queries
                << "; concurrent threads = " << concurrent_threads << "; total_thread_created = "
                << total_thread_created << "; total thread ended = "<< total_thread_ended << std::endl;

    assert( total_thread_ended == total_thread_created );
    assert( total_thread_ended == total_queries );
  }

  return replies;
}


std::unique_ptr<TimeArr> WossManagerResDbMT::getWossTimeArr( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createImpulse() ) ); // it is the same node!
   
  if ( concurrent_threads == 0 ) 
    return WossManagerResDb::getWossTimeArr( tx_coordz, rx_coordz, start_frequency, end_frequency, time_value );
  
  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossTimeArr() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency 
              << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) << std::flush
              << "; time_value = " << time_value << std::endl; 

  bool valid = true;

  std::unique_lock lock_request( request_mutex );

  double freq_step = woss_creator->getFrequencyStep( tx_coordz, rx_coordz );

  const Time* time = nullptr;

  if ( is_time_evolution_active == false ) {
    time = &NO_EVOLUTION_TIME;
  }
  else 
    time = &time_value;

  auto sum = dbGetTimeArr( tx_coordz, rx_coordz, start_frequency, *time );

  if ( debug && sum != nullptr ) 
    std::cout << "WossManagerResDbMT::getWossTimeArr() first TimeArr in db " << *sum << std::endl; 

  valid = valid && sum->isValid();

  for( int i = 1; i <= floor( ( end_frequency - start_frequency) / freq_step ); i++ ) {
    auto curr_time_arr = dbGetTimeArr( tx_coordz, rx_coordz, (start_frequency + ((double)i) * freq_step ), *time );
    valid = valid && curr_time_arr->isValid();

    if (valid == false) {
      break;
    }
    *sum += *curr_time_arr;
    curr_time_arr.reset();
  }
  lock_request.unlock();

  if (valid) {
    if ( debug ) 
      std::cout << "WossManagerResDbMT::getWossTimeArr() valid TimeArr in db found." << std::endl;

    return sum;
  }
  
  sum->clear();

  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossTimeArr() NO valid TimeArr in db found" 
              << ", getting a Woss object." << std::endl;

  lock_request.lock();
  auto curr_woss = getWoss( tx_coordz, rx_coordz, start_frequency, end_frequency );

  std::shared_ptr<ThreadCondSignal> signal = nullptr;

  if ( curr_woss->isRunning() ) {
    // re-check loop: the entry may be transiently absent while the Woss is
    // still reported as running; yield and look again instead of proceeding
    // without waiting.
    while ( curr_woss->isRunning() ) {
      auto it = active_woss.find( curr_woss );

      if ( it != active_woss.end() ) {
        signal = it->second; // copy under request_mutex
        break;
      }

      lock_request.unlock();
      std::this_thread::yield();
      lock_request.lock();
    }

    if ( signal != nullptr ) {
      if ( debug ) 
        std::cout << "WossManagerResDbMT::getWossTimeArr() curr Woss is running." 
                  << " Waiting for it to finish..."<< std::endl;

      lock_request.unlock();

      // take unique lock on woss-related mutex
      std::unique_lock curr_lock(signal->mutex);

      // wait for the running thread to have collected and inserted results
      signal->condition.wait(curr_lock, [signal] { return signal->finished == true; });
    }
  }
  else {
    bool has_to_run = curr_woss->timeEvolve(time_value);
    [[maybe_unused]] bool is_ok = true;
    bool claimed = false;

    if ( has_to_run ) {
      // claim-or-wait registration: emplace never overwrites an existing entry,
      // so at most one thread claims (and runs) this Woss.
      auto res = active_woss.emplace( curr_woss, std::make_shared<ThreadCondSignal>() );
      signal = res.first->second;
      claimed = res.second;
    }
    else {
      // no evolution due: another thread may have claimed this Woss between
      // the isRunning() check above and now; adopt its signal if present.
      auto it = active_woss.find( curr_woss );

      if ( it != active_woss.end() )
        signal = it->second;
    }

    if ( signal != nullptr && claimed == false ) {
      // another thread owns the run: wait for its completion
      lock_request.unlock();

      std::unique_lock curr_lock(signal->mutex);

      signal->condition.wait(curr_lock, [signal] { return signal->finished == true; });
    }
    else if ( claimed == true ) {
      // this thread claimed the Woss: run it
      lock_request.unlock();

      is_ok = curr_woss->run();
      assert( is_ok );
    }
    else {
      // nothing to run and nobody to wait for: just release the lock
      lock_request.unlock();
    }

    if ( debug ) 
      std::cout << "WossManagerResDbMT::getWossTimeArr() curr Woss was active and has now run." 
                << std::endl;
  }
  
  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossTimeArr() curr Woss object has run." << std::endl;

  lock_request.lock();

  auto it = curr_woss->freq_lower_bound( start_frequency );
  const auto it_stop = curr_woss->freq_lower_bound( end_frequency );
  const bool stop_in_grid = ( it_stop != curr_woss->getFrequencies().end() );

  // Inclusive iteration over [lb(f0), lb(f1)]; when the grid does not reach f1
  // (it_stop == end()), cover every grid frequency from lb(f0) to the last one.
  for ( ; ; ++it ) {
    if ( it == it_stop ) {
      if ( !stop_in_grid )
        break;
    }
    else if ( it == curr_woss->getFrequencies().end() ) {
      break;
    }

    std::unique_ptr<TimeArr> curr_time_arr = nullptr;
    if ( is_time_arr_avg )
      curr_time_arr = curr_woss->getAvgTimeArr( *it, tx_coordz.getDepth() );
    else
      curr_time_arr = curr_woss->getTimeArr( *it, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) );
    dbInsertTimeArr( tx_coordz, rx_coordz, *it, *time, *curr_time_arr );
    *sum += *curr_time_arr;
    curr_time_arr.reset();
  }

  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossTimeArr() TimeArr computed = " << *sum << std::endl;

  auto it_woss = active_woss.find( curr_woss ); 
  if ( it_woss != active_woss.end() ) {
    assert( it_woss->second != nullptr );

    {
      std::unique_lock signal_lock( it_woss->second->mutex );
      it_woss->second->finished = true;
    }

    it_woss->second->condition.notify_all();
    active_woss.erase(it_woss);
  }

  return sum;
}


std::unique_ptr<TimeArr> WossManagerResDbMT::getWossTimeArr( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, double time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createTimeArr( TimeArr::createImpulse() ) ); // it is the same node!

  if ( debug )
    std::cout << "WossManagerResDbMT::getWossTimeArr() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) 
              << "; time_value = " << time_value << std::endl; 

  SimTime sim_time = woss_creator->getSimTime(tx_coordz,rx_coordz);
  if ( sim_time.start_time.isValid() ) {
    Time time = sim_time.start_time + (time_t)time_value;

    if ( debug )
      std::cout << "WossManagerResDbMT::getWossTimeArr() time converted = " << time << std::endl;

    return getWossTimeArr( tx_coordz, rx_coordz, start_frequency, end_frequency, time );
  }
  else {
    std::cout << "WossManagerResDbMT::getWossTimeArr() WARNING, invalid start time for tx = " << tx_coordz << "; rx = " 
              << rx_coordz << std::endl;

    return nullptr;
  }
}


std::unique_ptr<Pressure> WossManagerResDbMT::getWossPressure( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, const Time& time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createPressure(1.0, 0) ); // it is the same node!

  if ( concurrent_threads == 0 ) 
    return WossManagerResDb::getWossPressure( tx_coordz, rx_coordz, start_frequency, end_frequency, time_value );

  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossPressure() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency 
              << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) 
              << "; time_value = " << time_value << std::endl; 

  bool valid = true;

  std::unique_lock lock_request( request_mutex );

  double freq_step = woss_creator->getFrequencyStep(tx_coordz,rx_coordz);
  const Time* time = nullptr;

  if ( is_time_evolution_active == false ) {
    time = &NO_EVOLUTION_TIME;
  }
  else 
    time = &time_value;

  auto temp = dbGetPressure( tx_coordz, rx_coordz, start_frequency, *time );
  auto sum_avg = SDefHandler::instance().createTimeArr( *temp );

  valid = valid && sum_avg->isValid();

  int i = 1;

  for( ; i <= floor( ( end_frequency - start_frequency) / freq_step ); i++ ) {
    auto curr_press = dbGetPressure( tx_coordz, rx_coordz, (start_frequency + ((double)i) * freq_step), *time );

    valid = valid && curr_press->isValid();
    if (!valid) {
      break;
    }
    *sum_avg += TimeArr(*curr_press);
    curr_press.reset();
  }
  lock_request.unlock();

  if (valid) {
    auto ret_val = SDefHandler::instance().createPressure( *sum_avg );

    if ( debug ) 
      std::cout << "WossManagerResDbMT::getWossPressure() valid Pressure in db found." << std::endl;

    return ret_val;
  }
  
  sum_avg->clear();

  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossPressure() NO valid Pressure in db found." 
              << ", getting a Woss object." << std::endl;
  
  lock_request.lock();
  auto curr_woss = getWoss( tx_coordz, rx_coordz, start_frequency, end_frequency );

  std::shared_ptr<ThreadCondSignal> signal = nullptr;

  if ( curr_woss->isRunning() ) {
    // re-check loop: the entry may be transiently absent while the Woss is
    // still reported as running; yield and look again instead of proceeding
    // without waiting.
    while ( curr_woss->isRunning() ) {
      auto it = active_woss.find( curr_woss );

      if ( it != active_woss.end() ) {
        signal = it->second; // copy under request_mutex
        break;
      }

      lock_request.unlock();
      std::this_thread::yield();
      lock_request.lock();
    }

    if ( signal != nullptr ) {
      if ( debug ) 
        std::cout << "WossManagerResDbMT::getWossPressure() curr Woss is running." 
                  << " Waiting for it to finish..."<< std::endl;

      lock_request.unlock();

      // take unique lock on woss-related mutex
      std::unique_lock curr_lock(signal->mutex);

      // wait for the running thread to have collected and inserted results
      signal->condition.wait(curr_lock, [signal] { return signal->finished == true; });
    }
  }
  else {
    bool has_to_run = curr_woss->timeEvolve(time_value);
    [[maybe_unused]] bool is_ok = true;
    bool claimed = false;

    if ( has_to_run ) {
      // claim-or-wait registration: emplace never overwrites an existing entry,
      // so at most one thread claims (and runs) this Woss.
      auto res = active_woss.emplace( curr_woss, std::make_shared<ThreadCondSignal>() );
      signal = res.first->second;
      claimed = res.second;
    }
    else {
      // no evolution due: another thread may have claimed this Woss between
      // the isRunning() check above and now; adopt its signal if present.
      auto it = active_woss.find( curr_woss );

      if ( it != active_woss.end() )
        signal = it->second;
    }

    if ( signal != nullptr && claimed == false ) {
      // another thread owns the run: wait for its completion
      lock_request.unlock();

      std::unique_lock curr_lock(signal->mutex);

      signal->condition.wait(curr_lock, [signal] { return signal->finished == true; });
    }
    else if ( claimed == true ) {
      // this thread claimed the Woss: run it
      lock_request.unlock();

      is_ok = curr_woss->run();
      assert( is_ok );
    }
    else {
      // nothing to run and nobody to wait for: just release the lock
      lock_request.unlock();
    }

    if ( debug )
      std::cout << "WossManagerResDbMT::getWossPressure() curr Woss was active and has now run." 
                << std::endl;
  } 
  
  if ( debug )
    std::cout << "WossManagerResDbMT::getWossPressure() curr Woss object has run." << std::endl;

  lock_request.lock();

  auto it = curr_woss->freq_lower_bound( start_frequency );
  const auto it_stop = curr_woss->freq_lower_bound( end_frequency );
  const bool stop_in_grid = ( it_stop != curr_woss->getFrequencies().end() );

  // Inclusive iteration over [lb(f0), lb(f1)]; when the grid does not reach f1
  // (it_stop == end()), cover every grid frequency from lb(f0) to the last one.
  for ( ; ; ++it ) {
    if ( it == it_stop ) {
      if ( !stop_in_grid )
        break;
    }
    else if ( it == curr_woss->getFrequencies().end() ) {
      break;
    }

    std::unique_ptr<Pressure> curr_press = nullptr;
    if ( is_pressure_avg )
      curr_press = curr_woss->getAvgPressure( *it, tx_coordz.getDepth() );
    else
      curr_press = curr_woss->getPressure( *it, tx_coordz.getDepth(), rx_coordz.getDepth(), tx_coordz.getGreatCircleDistance( rx_coordz ) );
    dbInsertPressure( tx_coordz, rx_coordz, *it, *time, *curr_press );
    *sum_avg += TimeArr(*curr_press);
    curr_press.reset();
  }

  auto it_woss = active_woss.find( curr_woss );
  if ( it_woss != active_woss.end() ) {
    assert( it_woss->second != nullptr );

    {
      std::unique_lock signal_lock( it_woss->second->mutex );
      it_woss->second->finished = true;
    }

    it_woss->second->condition.notify_all();
    active_woss.erase(it_woss);
  }

  auto ret_value = SDefHandler::instance().createPressure( *sum_avg );

  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossPressure() Pressure computed = " << *ret_value << std::endl;

  return( ret_value );
}


std::unique_ptr<Pressure> WossManagerResDbMT::getWossPressure( const CoordZ& tx_coordz, const CoordZ& rx_coordz, double start_frequency, double end_frequency, double time_value ) {
  if ( tx_coordz.getCartDistance( rx_coordz ) == 0 ) 
    return( SDefHandler::instance().createPressure(1.0, 0) ); // it is the same node!

  if ( debug ) 
    std::cout << "WossManagerResDbMT::getWossPressure() tx coords = " << tx_coordz << "; rx coords = " << rx_coordz
              << "; start freq = " << start_frequency << "; end freq = " << end_frequency 
              << "; distance = " << tx_coordz.getCartDistance( rx_coordz ) 
              << "; time_value = " << time_value << std::endl;

  SimTime sim_time = woss_creator->getSimTime(tx_coordz,rx_coordz);
  if ( sim_time.start_time.isValid() ) {
    Time time = sim_time.start_time + (time_t)time_value;

    if ( debug )
      std::cout << "WossManagerResDbMT::getWossPressure() time converted = " << time << std::endl;

    return getWossPressure(tx_coordz, rx_coordz, start_frequency, end_frequency, time );
  }
  else {
    std::cout << "WossManagerResDbMT::getWossPressure() WARNING, invalid start time for tx = " << tx_coordz << "; rx = " 
              << rx_coordz << std::endl;

    return nullptr;
  }
}

#endif // WOSS_MULTITHREAD

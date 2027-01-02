/*******************************************************************************
* djinterp [paradigm]                              observer_tests_connection.cpp
*
*   Connection handles (section 2): the plain connection (a shared alive flag),
* the RAII DScopedConnection (move-only, disconnects on destruction, with
* release), and DScopedConnections (bulk RAII). Connections are minted directly
* from an observer so the alive flag is real.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/observer/observer_tests_connection.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <utility>  // std::move
// djinterp
#include "observer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_connection_default
  Verifies a default-constructed connection.
  Tests the following:
  - a default connection reports not connected
*/
bool
tests_connection_default()
{
    DConnection c;

    return (!c.connected());
}

/*
tests_connection_disconnect
  Verifies connection::disconnect flips the live flag.
  Tests the following:
  - a fresh connection from an observer is connected
  - disconnect makes it report not connected
*/
bool
tests_connection_disconnect()
{
    observer<void()> o;
    DConnection c = o.connect([]()
                              {});

    bool ok = (c.connected());

    c.disconnect();
    ok = ( (ok) &&
           (!c.connected()) );

    return ok;
}

/*
tests_connection_reset
  Verifies connection::reset releases the handle without disconnecting.
  Tests the following:
  - after reset the handle reports not connected
  - the underlying slot stays live (the observer still counts it)
*/
bool
tests_connection_reset()
{
    observer<void()> o;
    DConnection c = o.connect([]()
                              {});

    c.reset();

    bool ok = true;

    ok = ( (ok) &&
           (!c.connected()) );  // handle no longer controls the slot
    ok = ( (ok) &&
           (o.count() == 1) );  // slot itself remains live

    return ok;
}

/*
tests_scoped_connection_raii
  Verifies DScopedConnection disconnects on destruction.
  Tests the following:
  - the slot is live while the guard is in scope
  - destroying the guard disconnects the slot
*/
bool
tests_scoped_connection_raii()
{
    observer<void()> o;

    {
        DScopedConnection sc = o.connect([]()
                                         {});
        if (o.count() != 1)
        {
            return false;
        }
    }

    return (o.count() == 0);
}

/*
tests_scoped_connection_move_ctor
  Verifies the DScopedConnection move constructor transfers the guard.
  Tests the following:
  - the moved-from guard no longer disconnects
  - the moved-to guard disconnects on destruction
*/
bool
tests_scoped_connection_move_ctor()
{
    observer<void()> o;

    {
        DScopedConnection a = o.connect([]()
                                        {});
        DScopedConnection b = std::move(a);   // b now owns the guard
        if (o.count() != 1)
        {
            return false;
        }
    }   // b disconnects; a (moved-from) is inert

    return (o.count() == 0);
}

/*
tests_scoped_connection_move_assign
  Verifies DScopedConnection move assignment disconnects the prior guard.
  Tests the following:
  - move-assigning over a guard disconnects the slot it held
  - the new slot survives until the guard is destroyed
*/
bool
tests_scoped_connection_move_assign()
{
    observer<void()> o;

    DConnection first = o.connect([]()
                                  {});      // tracked below
    DConnection second = o.connect([]()
                                   {});

    DScopedConnection guard{ first };
    guard = DScopedConnection{ second };        // first must be disconnected

    bool ok = true;

    ok = ( (ok) &&
           (!first.connected()) );  // prior guard's slot dropped
    ok = ( (ok) &&
           (second.connected()) );  // new slot still live

    return ok;
}

/*
tests_scoped_connection_release
  Verifies DScopedConnection::release surrenders the guard.
  Tests the following:
  - after release the slot survives the guard's destruction
*/
bool
tests_scoped_connection_release()
{
    observer<void()> o;

    {
        DScopedConnection sc = o.connect([]()
                                         {});
        DConnection kept = sc.release();
        (void)kept;
    }   // guard destroyed, but it released -> no disconnect

    return (o.count() == 1);
}

/*
tests_scoped_connection_default
  Verifies a default-constructed DScopedConnection is inert.
  Tests the following:
  - a default guard reports not connected and destructs without effect
*/
bool
tests_scoped_connection_default()
{
    DScopedConnection sc;

    return (!sc.connected());
}

/*
tests_scoped_connections_add
  Verifies DScopedConnections::add tracks connections.
  Tests the following:
  - add grows the tracked size
*/
bool
tests_scoped_connections_add()
{
    observer<void()> o;
    DScopedConnections group;

    group.add(o.connect([]()
                        {}));
    group.add(o.connect([]()
                        {}));

    return (group.size() == 2);
}

/*
tests_scoped_connections_plus_equals
  Verifies DScopedConnections::operator+= tracks connections.
  Tests the following:
  - operator+= grows the tracked size and chains
*/
bool
tests_scoped_connections_plus_equals()
{
    observer<void()> o;
    DScopedConnections group;

    group += o.connect([]()
                       {});
    group += o.connect([]()
                       {});

    return (group.size() == 2);
}

/*
tests_scoped_connections_raii
  Verifies DScopedConnections disconnects everything on destruction.
  Tests the following:
  - all tracked slots are live inside the scope
  - destroying the group disconnects them all
*/
bool
tests_scoped_connections_raii()
{
    observer<void()> o;

    {
        DScopedConnections group;
        group.add(o.connect([]()
                            {}));
        group.add(o.connect([]()
                            {}));
        group.add(o.connect([]()
                            {}));
        if (o.count() != 3)
        {
            return false;
        }
    }

    return (o.count() == 0);
}

NS_END  // testing
NS_END  // djinterp

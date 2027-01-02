/*******************************************************************************
* djinterp [paradigm]                                  memento_tests_history.cpp
*
*   The history eviction policies (section 4): DUnlimitedHistory,
* DBoundedHistory (with its compile-time cap), and DCoalescingHistory. Each is
* tested at the policy level - should_push / after_push over a plain vector of
* mementos - independent of the caretaker that composes them.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/momento/memento_tests_history.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <vector>  // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "memento_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    // small alias for a history container of int-snapshot mementos.
    typedef std::vector<DMemento<int> > int_history;
}

/*
tests_unlimited_history
  Verifies DUnlimitedHistory retains everything.
  Tests the following:
  - should_push always returns true
  - after_push leaves the container untouched
*/
bool
tests_unlimited_history()
{
    int_history h;
    h.push_back(DMemento<int>(1));
    h.push_back(DMemento<int>(2));

    bool ok = true;

    ok = ( (ok) &&
           (DUnlimitedHistory::should_push(h,
                                           3)) );
    DUnlimitedHistory::after_push(h);
    ok = ( (ok) &&
           (h.size() == 2) );

    return ok;
}

/*
tests_bounded_history_evicts
  Verifies DBoundedHistory evicts oldest entries past the cap.
  Tests the following:
  - after_push trims the container down to the cap, dropping the oldest
*/
bool
tests_bounded_history_evicts()
{
    int_history h;
    for (int i = 1; i <= 5; ++i)
    {
        h.push_back(DMemento<int>(i));
    }

    DBoundedHistory<3>::after_push(h);

    bool ok = true;

    ok = ( (ok) &&
           (h.size() == 3) );
    ok = ( (ok) &&
           (h.front().m_state == 3) );  // 1 and 2 evicted
    ok = ( (ok) &&
           (h.back().m_state == 5) );

    return ok;
}

/*
tests_bounded_history_max_size
  Verifies DBoundedHistory exposes its compile-time cap.
  Tests the following:
  - the max_size constant equals the template argument
  - the default cap equals D_MEMENTO_DEFAULT_HISTORY_CAPACITY
*/
bool
tests_bounded_history_max_size()
{
    D_STATIC_ASSERT(DBoundedHistory<8>::max_size == 8,
                    "explicit cap");
    D_STATIC_ASSERT(DBoundedHistory<>::max_size ==
                        D_MEMENTO_DEFAULT_HISTORY_CAPACITY,
                    "default cap");

    return ( (DBoundedHistory<8>::max_size == 8) &&
             (DBoundedHistory<>::max_size == 64) );
}

/*
tests_coalescing_history_suppresses
  Verifies DCoalescingHistory suppresses a duplicate of the newest snapshot.
  Tests the following:
  - should_push is true for the first entry
  - should_push is false when the candidate equals the newest stored snapshot
*/
bool
tests_coalescing_history_suppresses()
{
    int_history h;

    bool ok = DCoalescingHistory::should_push(h,
                                              7);  // empty -> true

    h.push_back(DMemento<int>(7));
    ok = ( (ok) &&
           (!DCoalescingHistory::should_push(h,
                                             7)) );  // duplicate -> false

    return ok;
}

/*
tests_coalescing_history_distinct
  Verifies DCoalescingHistory keeps a snapshot that differs from the newest.
  Tests the following:
  - should_push is true when the candidate differs from the newest stored one
*/
bool
tests_coalescing_history_distinct()
{
    int_history h;
    h.push_back(DMemento<int>(7));

    return DCoalescingHistory::should_push(h,
                                           8);  // distinct -> true
}

NS_END  // testing
NS_END  // djinterp

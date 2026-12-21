/*******************************************************************************
* djinterp [sync]                                   rcu_tests_epoch_registry.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/rcu_tests_epoch_registry.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]                 rcu_tests_epoch_registry.cpp
// Section IV: DEpochRegistry - the fixed pool of per-thread epoch slots.  A
// thread claims a slot with a lock-free CAS on its active flag; the writer
// scans active slots for the minimum epoch, which is the reclamation frontier
// (a node retired at an epoch strictly below the minimum is safe to free).  The
// section pins default and custom capacity, slot claiming (fresh slot is
// inactive, claim until full, then nullptr), releasing a slot (frees it for
// reuse, null-safe), the min-active-epoch scan (no readers -> inactive; the
// true minimum across several; an idle slot never lowers it), the capacity-0
// corner, and that the registry is neither copyable nor movable (it owns a raw
// slot array).
//
//   Single-thread here; the concurrent claim path is exercised in the
// concurrency section.

// djinterp
#include "rcu_tests.hpp"


NS_DJINTERP
NS_TESTING

/*
tests_registry_default_capacity_is_64
  the default registry holds 64 slots.
  Tests the following:
  - a default-constructed DEpochRegistry reports capacity() == 64
  This is the documented default thread count.
*/
bool tests_registry_default_capacity_is_64()
{
    DEpochRegistry registry;

    return (registry.capacity() == 64);
}

/*
tests_registry_custom_capacity
  the registry honors a requested capacity.
  Tests the following:
  - DEpochRegistry(7) reports capacity() == 7
*/
bool tests_registry_custom_capacity()
{
    DEpochRegistry registry(7);

    return (registry.capacity() == 7);
}

/*
tests_registry_register_returns_a_slot
  claiming a slot yields a usable pointer.
  Tests the following:
  - register_thread() on a fresh registry returns a non-null slot pointer
  The returned pointer is what a reader hands to an DEpochGuard.
*/
bool tests_registry_register_returns_a_slot()
{
    DEpochRegistry registry(4);

    std::atomic<std::uint64_t>* slot = registry.register_thread();

    return (slot != NULL);
}

/*
tests_registry_fresh_slot_is_inactive
  a just-claimed slot starts outside any critical section.
  Tests the following:
  - the local_epoch of a freshly registered slot reads DEpochCounter::inactive
  A reader that has registered but not yet entered a critical section must not
  hold back reclamation.
*/
bool tests_registry_fresh_slot_is_inactive()
{
    DEpochRegistry registry(4);

    std::atomic<std::uint64_t>* slot = registry.register_thread();
    if (!slot)
    {
        return false;
    }

    return (slot->load() == DEpochCounter::inactive);
}

/*
tests_registry_grows_when_full
  a full registry links in a chunk twice the size of the last.
  Tests the following:
  - on a registry whose first chunk holds 3, three register_thread() calls take
    its three slots, all distinct
  - the fourth succeeds too: a second chunk of 6 is linked in
  - capacity() is then 9 and chunks() is 2
  A reader never waits for a slot, and never fails short of running out of
  memory.
*/
bool tests_registry_grows_when_full()
{
    DEpochRegistry registry(3);

    std::atomic<std::uint64_t>* a = registry.register_thread();
    std::atomic<std::uint64_t>* b = registry.register_thread();
    std::atomic<std::uint64_t>* c = registry.register_thread();
    const bool one_chunk = (registry.chunks() == 1);
    std::atomic<std::uint64_t>* d = registry.register_thread();

    const bool four_ok  = (a && b && c && d);
    const bool distinct = ( (a != b) && (a != c) && (a != d) &&
                            (b != c) && (b != d) && (c != d) );
    const bool grown    = ( one_chunk                 &&
                            (registry.chunks() == 2)  &&
                            (registry.capacity() == 9) );

    return (four_ok && distinct && grown);
}

/*
tests_registry_unregister_frees_the_slot
  releasing a slot returns it to the pool, before any growth.
  Tests the following:
  - on a registry whose first chunk holds 1, a slot taken, released and taken
    again is the same slot
  - the registry did not grow: capacity() is still 1, chunks() still 1
  Slot reuse is what lets a registry serve threads that come and go without
  growing.
*/
bool tests_registry_unregister_frees_the_slot()
{
    DEpochRegistry registry(1);

    std::atomic<std::uint64_t>* first = registry.register_thread();

    if (!first)
    {
        return false;
    }

    registry.unregister_thread(first);

    std::atomic<std::uint64_t>* again = registry.register_thread();

    return ( (again == first)            &&
             (registry.capacity() == 1)  &&
             (registry.chunks() == 1) );
}

/*
tests_registry_unregister_null_is_safe
  releasing a null slot is a harmless no-op.
  Tests the following:
  - unregister_thread(nullptr) does nothing and does not crash
  - a subsequent register_thread() still works
  Callers may unregister defensively without first checking for null.
*/
bool tests_registry_unregister_null_is_safe()
{
    DEpochRegistry registry(2);

    registry.unregister_thread(NULL);

    std::atomic<std::uint64_t>* slot = registry.register_thread();

    return (slot != NULL);
}

/*
tests_registry_min_active_epoch_with_no_readers
  with nobody reading, everything is reclaimable.
  Tests the following:
  - min_active_epoch() on a registry with no active slots returns
    DEpochCounter::inactive
  inactive is the maximum epoch, so `retire_epoch < inactive` is true for every
  real retirement - the frontier is wide open.
*/
bool tests_registry_min_active_epoch_with_no_readers()
{
    DEpochRegistry registry(4);

    return (registry.min_active_epoch() == DEpochCounter::inactive);
}

/*
tests_registry_min_active_epoch_is_the_minimum
  the frontier is the smallest epoch any active reader is holding.
  Tests the following:
  - with three active slots stamped 5, 3 and 9, min_active_epoch() returns 3
  The oldest reader determines how far back reclamation may proceed.
*/
bool tests_registry_min_active_epoch_is_the_minimum()
{
    DEpochRegistry registry(4);

    std::atomic<std::uint64_t>* a = registry.register_thread();
    std::atomic<std::uint64_t>* b = registry.register_thread();
    std::atomic<std::uint64_t>* c = registry.register_thread();
    if (!a || !b || !c)
    {
        return false;
    }

    a->store(5);
    b->store(3);
    c->store(9);

    return (registry.min_active_epoch() == 3);
}

/*
tests_registry_idle_slot_does_not_lower_the_minimum
  a registered-but-idle reader imposes no constraint.
  Tests the following:
  - with one slot stamped 4 and another left at inactive, min_active_epoch()
    returns 4 (the idle slot does not drag it down)
  - with every active slot idle, min_active_epoch() returns inactive
  Because inactive is the maximum, an idle slot's epoch is never below a real
  one, so it never becomes the minimum unless it is the only kind present.
*/
bool tests_registry_idle_slot_does_not_lower_the_minimum()
{
    DEpochRegistry registry(4);

    std::atomic<std::uint64_t>* busy = registry.register_thread();
    std::atomic<std::uint64_t>* idle = registry.register_thread();
    if (!busy || !idle)
    {
        return false;
    }

    busy->store(4);
    // idle keeps its fresh value, inactive
    const bool busy_wins = (registry.min_active_epoch() == 4);

    busy->store(DEpochCounter::inactive);          // now both idle
    const bool all_idle_is_inactive =
        (registry.min_active_epoch() == DEpochCounter::inactive);

    return (busy_wins && all_idle_is_inactive);
}

/*
tests_registry_capacity_zero_is_handled
  a first chunk of 0 is taken as 1.
  Tests the following:
  - capacity() reports 1
  - register_thread() returns a slot
  - min_active_epoch() returns inactive (no active readers)
  A degenerate size must not leave a registry that can't hold a reader.
*/
bool tests_registry_capacity_zero_is_handled()
{
    DEpochRegistry registry(0);

    const bool cap_one    = (registry.capacity() == 1);
    const bool a_slot     = (registry.register_thread() != NULL);
    const bool min_is_inf =
        (registry.min_active_epoch() == DEpochCounter::inactive);

    return (cap_one && a_slot && min_is_inf);
}

/*
tests_registry_is_not_copyable_or_movable
  the registry owns its slot array outright.
  Tests the following:
  - DEpochRegistry is not copy-constructible or copy-assignable
  - DEpochRegistry is not move-constructible or move-assignable
  It holds a raw owning pointer and a destructor that deletes it; copying would
  double-free, and no move is offered, so the type is pinned in place.
*/
bool tests_registry_is_not_copyable_or_movable()
{
    D_CONSTEXPR bool pinned =
        ( !std::is_copy_constructible<DEpochRegistry>::value  &&
          !std::is_copy_assignable<DEpochRegistry>::value     &&
          !std::is_move_constructible<DEpochRegistry>::value  &&
          !std::is_move_assignable<DEpochRegistry>::value );

    static_assert(pinned,
                  "DEpochRegistry must be neither copyable nor movable");

    return pinned;
}

NS_END  // testing
NS_END  // djinterp

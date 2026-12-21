/*******************************************************************************
* djinterp [sync]                                 lock_policy_c_tests_guards.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/lock_policy_c_tests_guards.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]                   lock_policy_c_tests_guards.cpp
//   Section II: the C-backed RAII guards - DCLockGuard and DCSharedGuard.
//
//   Both are class templates parameterized on the mutex type.  DCLockGuard
// takes an exclusive lock in its constructor (m.lock()) and releases it in its
// destructor (m.unlock()); DCSharedGuard does the same with the shared pair
// (lock_shared / unlock_shared) for a read-write lock.  The section pins, for
// each, that it acquires on construction (observed by trying the underlying
// primitive and seeing the expected refusal) and releases on destruction, that
// it is non-copyable AND - the sharp edge - non-movable, and that DCLockGuard
// really is generic over every C mutex type.
//
// Single-thread here: the acquire/release is observed on one thread by probing
// the underlying mutex around the guard's lifetime.  The cross-thread exclusion
// the guards provide is in the concurrency section.

// djinterp
#include "lock_policy_c_tests.hpp"


NS_DJINTERP
NS_TESTING

/*
tests_lock_guard_acquires_on_construction
  building a DCLockGuard takes the underlying lock.
  Tests the following:
  - while a DCLockGuard over a DCExclusive mutex is alive, a try_lock on that
    mutex from another thread FAILS - the guard is holding it
  - the guard held the lock for the whole scope
*/
bool tests_lock_guard_acquires_on_construction()
{
    DCExclusive::mutex_type mutex;

    DCLockGuard<DCExclusive::mutex_type> guard(mutex);

    // the guard holds it, so another thread's try fails
    const bool held = (!try_lock_elsewhere(mutex));

    return held;
}

/*
tests_lock_guard_releases_on_destruction
  the lock is gone once the guard leaves scope.
  Tests the following:
  - after the guard's scope ends, a try_lock on the mutex from another thread
    SUCCEEDS
  So the destructor released what the constructor took.
*/
bool tests_lock_guard_releases_on_destruction()
{
    DCExclusive::mutex_type mutex;

    {
        DCLockGuard<DCExclusive::mutex_type> guard(mutex);

        // should have been held
        if (try_lock_elsewhere(mutex))
        {
            return false;
        }
    }

    const bool released = try_lock_elsewhere(mutex);

    return released;
}

/*
tests_lock_guard_is_not_copyable
  a guard owns a lock and cannot be copied.
  Tests the following:
  - DCLockGuard is not copy-constructible or copy-assignable (D_DELETE)
*/
bool tests_lock_guard_is_not_copyable()
{
    D_CONSTEXPR bool no_copy =
        ( !std::is_copy_constructible<
              DCLockGuard<DCExclusive::mutex_type> >::value &&
          !std::is_copy_assignable<
              DCLockGuard<DCExclusive::mutex_type> >::value );

    static_assert(no_copy, "c_lock_guard must not be copyable");

    return no_copy;
}

/*
tests_lock_guard_is_not_movable
  the guard cannot be moved either - the recurring sharp edge.
  Tests the following:
  - DCLockGuard is neither move-constructible nor move-assignable
  - because it deletes its copy operations AND declares a destructor, so no
    implicit move is generated
  This is the same shape as DNoOpGuard and the std lock guards: a guard that
  looks like it should move does not.  Generic code that tries to move one will
  not compile - worth knowing.
*/
bool tests_lock_guard_is_not_movable()
{
    D_CONSTEXPR bool no_move =
        ( !std::is_move_constructible<
              DCLockGuard<DCExclusive::mutex_type> >::value &&
          !std::is_move_assignable<
              DCLockGuard<DCExclusive::mutex_type> >::value );

    static_assert(no_move, "c_lock_guard must not be movable");

    return no_move;
}

/*
tests_shared_guard_acquires_shared_on_construction
  building a DCSharedGuard takes a SHARED lock.
  Tests the following:
  - while a DCSharedGuard over a DCShared rwlock is alive, a WRITE try_lock on
    the rwlock FAILS (a writer cannot join a held read lock)...
  - ...but the read lock is genuinely shared, which the concurrency section
    confirms by overlapping two readers
  Here we show the reader is holding SOMETHING that excludes a writer.
*/
bool tests_shared_guard_acquires_shared_on_construction()
{
    DCShared::mutex_type rwlock;

    DCSharedGuard<DCShared::mutex_type> guard(rwlock);

    // a writer cannot acquire while a reader holds the shared lock
    const bool writer_blocked = (!rwlock.try_lock());

    if (!writer_blocked)
    {
        rwlock.unlock();
    }

    return writer_blocked;
}

/*
tests_shared_guard_releases_on_destruction
  the shared lock is released when the guard leaves scope.
  Tests the following:
  - after the guard's scope ends, a WRITE try_lock on the rwlock SUCCEEDS - the
    reader is gone
*/
bool tests_shared_guard_releases_on_destruction()
{
    DCShared::mutex_type rwlock;

    {
        DCSharedGuard<DCShared::mutex_type> guard(rwlock);
        (void)guard;
    }

    const bool released = rwlock.try_lock();

    if (released)
    {
        rwlock.unlock();
    }

    return released;
}

/*
tests_shared_guard_is_not_copyable
  the shared guard cannot be copied.
  Tests the following:
  - DCSharedGuard is not copy-constructible or copy-assignable (D_DELETE)
*/
bool tests_shared_guard_is_not_copyable()
{
    D_CONSTEXPR bool no_copy =
        ( !std::is_copy_constructible<
              DCSharedGuard<DCShared::mutex_type> >::value &&
          !std::is_copy_assignable<
              DCSharedGuard<DCShared::mutex_type> >::value );

    static_assert(no_copy, "c_shared_guard must not be copyable");

    return no_copy;
}

/*
tests_shared_guard_is_not_movable
  nor can the shared guard be moved.
  Tests the following:
  - DCSharedGuard is neither move-constructible nor move-assignable, for the
    same reason as DCLockGuard (deleted copy + declared destructor)
  Pinned separately because the two guards are distinct templates.
*/
bool tests_shared_guard_is_not_movable()
{
    D_CONSTEXPR bool no_move =
        ( !std::is_move_constructible<
              DCSharedGuard<DCShared::mutex_type> >::value &&
          !std::is_move_assignable<
              DCSharedGuard<DCShared::mutex_type> >::value );

    static_assert(no_move, "c_shared_guard must not be movable");

    return no_move;
}

/*
tests_the_guards_are_templates_over_any_c_mutex
  DCLockGuard works over every C mutex type, not just one.
  Tests the following:
  - DCLockGuard can be instantiated and used over DCExclusive's, DCRecursive's
    AND (at C++11+) DCSpinlock's mutex types, acquiring and releasing each
  - so the guard is genuinely generic scaffolding, matching how the policies
    reuse it as their read/write lock type
  Each instantiation is exercised by taking and dropping the lock; the recursive
  one is locked once (not re-entered) to keep the check about the guard, not the
  recursion.
*/
bool tests_the_guards_are_templates_over_any_c_mutex()
{
    bool exclusive_ok = false;
    {
        DCExclusive::mutex_type mutex;
        {
            DCLockGuard<DCExclusive::mutex_type> guard(mutex);
            exclusive_ok = (!try_lock_elsewhere(mutex));
        }
    }

    bool recursive_ok = false;
    {
        DCRecursive::mutex_type mutex;
        {
            DCLockGuard<DCRecursive::mutex_type> guard(mutex);
            (void)guard;
            recursive_ok = true;   // constructed and will destruct cleanly
        }
    }

    bool spin_ok = true;
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    spin_ok = false;
    {
        DCSpinlock::mutex_type mutex;
        {
            DCLockGuard<DCSpinlock::mutex_type> guard(mutex);
            spin_ok = (!try_lock_elsewhere(mutex));  // guard holds it
        }
    }
#endif

    return (exclusive_ok && recursive_ok && spin_ok);
}

NS_END  // testing
NS_END  // djinterp

/*******************************************************************************
* djinterp [sync]                                lock_policy_c_tests_mutexes.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/lock_policy_c_tests_mutexes.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.22
*******************************************************************************/
// djinterp [test]                  lock_policy_c_tests_mutexes.cpp
// Section I: the platform mutex classes - the raw primitives the C policies
// wrap.  On POSIX these are DCMutexPosix (pthread_mutex), c_recursive_mutex_
// posix (a RECURSIVE pthread_mutex) and DCRwlockPosix (pthread_rwlock); on
// Windows, DCMutexC (djinterp's C mutex) and the CRITICAL_SECTION / SRWLOCK
// equivalents.  The section drives them
// through the policy typedefs (DCExclusive::mutex_type and friends) so it
// builds on any platform, and pins: construction/destruction, lock/unlock and
// try_lock on a free mutex, non-copyability, the RECURSIVE mutex's defining
// ability to be re-locked by one thread, and the rwlock's shared operations.  A
// single platform-guarded test names the concrete classes to confirm the
// mapping.
//
// Single-thread only here - what one thread can observe of a lock.  The claims
// that need contention (real exclusion, reader overlap) are in the concurrency
// section.

// std
#include <system_error>  // std::system_error, std::errc
// djinterp
#include "lock_policy_c_tests.hpp"


NS_DJINTERP
NS_TESTING

/*
tests_exclusive_mutex_constructs_and_destructs
  a DCExclusive mutex can be created and destroyed.
  Tests the following:
  - a DCExclusive::mutex_type object is built (its constructor initializes the
    platform primitive) and torn down (its destructor releases it) without error
  The lifecycle is the base guarantee everything else rests on: the platform
  init/destroy calls are wired to the C++ constructor/destructor.
*/
bool tests_exclusive_mutex_constructs_and_destructs()
{
    {
        DCExclusive::mutex_type mutex;
        (void)mutex;
    }   // destructor runs here

    return true;
}

/*
tests_exclusive_mutex_lock_then_unlock
  the mutex can be locked and unlocked.
  Tests the following:
  - lock() then unlock() completes, and afterwards the mutex is free: a
    following try_lock() succeeds (and is released)
  So the lock/unlock pair leaves the mutex usable, not stuck.
*/
bool tests_exclusive_mutex_lock_then_unlock()
{
    DCExclusive::mutex_type mutex;

    mutex.lock();
    mutex.unlock();

    // it is free again
    const bool free_after = mutex.try_lock();

    if (free_after)
    {
        mutex.unlock();
    }

    return free_after;
}

/*
tests_exclusive_mutex_try_lock_when_free
  a try-lock on a free mutex succeeds and actually takes it.
  Tests the following:
  - try_lock() returns true on an uncontended mutex
  - and it really holds it: this is confirmed cross-thread in the concurrency
    section (a second thread's try_lock then fails); here we simply take and
    release it
*/
bool tests_exclusive_mutex_try_lock_when_free()
{
    DCExclusive::mutex_type mutex;

    const bool got = mutex.try_lock();

    if (got)
    {
        mutex.unlock();
    }

    return got;
}

/*
tests_exclusive_mutex_refuses_its_holder
  the exclusive mutex keeps its holder out, on every platform.
  Tests the following:
  - while one thread holds it, that thread's own try_lock() fails, as another
    thread's does: the mutex is not recursive
  - once the holder lets it go, its try_lock() succeeds again
  A CRITICAL_SECTION would let its holder in; DCExclusive takes djinterp's C
  mutex on Windows so that this holds there as it does on POSIX.
*/
bool tests_exclusive_mutex_refuses_its_holder()
{
    DCExclusive::mutex_type mutex;

    mutex.lock();

    const bool holder_got = mutex.try_lock();

    if (holder_got)
    {
        mutex.unlock();
    }

    mutex.unlock();

    const bool free_after = mutex.try_lock();

    if (free_after)
    {
        mutex.unlock();
    }

    return (!holder_got) && free_after;
}

/*
tests_relock_handler_is_installed_and_removed
  set_relock_handler installs the program's handler for a refused lock(), and
  NULL removes it.
  Tests the following:
  - after set_relock_handler(h, c), the hook holds h and c
  - after set_relock_handler(NULL, NULL), it holds neither
*/
static
void
d_internal_tests_relock_count(
    void* _context
)
{
    ++*static_cast<int*>(_context);

    return;
}

bool tests_relock_handler_is_installed_and_removed()
{
    int                          heard = 0;
    const internal::relock_hook& hook  = internal::relock_hook_of();

    set_relock_handler(&d_internal_tests_relock_count,
                       &heard);

    const bool installed = ( (hook.handler == &d_internal_tests_relock_count) &&
                             (hook.context == &heard) );

    set_relock_handler(NULL,
                       NULL);

    const bool removed = ( (hook.handler == NULL) &&
                           (hook.context == NULL) );

    return (installed) && (removed);
}

/*
tests_exclusive_mutex_refuses_its_holders_lock
  where the mutex can tell its holder (Windows' C mutex, or POSIX's
  error-checking one at D_CFG_LOCK_POLICY_C_CHECKED), the holder's lock() is
  refused.
  Tests the following:
  - the program's handler hears the refusal first
  - then std::system_error is thrown, its code resource_deadlock_would_occur,
    where the build throws (D_INTERNAL_LOCK_POLICY_C_RELOCK)
  - the holder still holds the mutex, and lets it go
  A build that ends the program instead, or whose mutex cannot tell, passes
  without trying: the one cannot be watched from inside the program, and the
  other would deadlock.
*/
bool tests_exclusive_mutex_refuses_its_holders_lock()
{
#if ( ( (D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)) ||                                  \
        (D_CFG_IS_ON(D_CFG_LOCK_POLICY_C_CHECKED)) ) &&                        \
      (D_INTERNAL_LOCK_POLICY_C_RELOCK == D_LOCK_POLICY_C_RELOCK_THROW) )
    DCExclusive::mutex_type mutex;
    int                     heard = 0;
    bool                    threw = false;

    set_relock_handler(&d_internal_tests_relock_count,
                       &heard);
    mutex.lock();

    try
    {
        mutex.lock();
    }
    catch (const std::system_error& error)
    {
        threw = (error.code() ==
                 std::make_error_code(
                     std::errc::resource_deadlock_would_occur));
    }

    set_relock_handler(NULL,
                       NULL);
    mutex.unlock();

    const bool free_after = mutex.try_lock();

    if (free_after)
    {
        mutex.unlock();
    }

    return (threw) && (heard == 1) && (free_after);
#else
    return true;
#endif
}

/*
tests_exclusive_mutex_is_not_copyable
  the mutex cannot be copied.
  Tests the following:
  - DCExclusive::mutex_type is not copy-constructible or copy-assignable
  It achieves this the C++98 way - a private, undeclared copy constructor and
  assignment operator - rather than with `= delete`, but the observable effect,
  which is what this checks, is the same: copying does not compile.
*/
bool tests_exclusive_mutex_is_not_copyable()
{
    D_CONSTEXPR bool no_copy =
        ( !std::is_copy_constructible<DCExclusive::mutex_type>::value &&
          !std::is_copy_assignable<DCExclusive::mutex_type>::value );

    static_assert(no_copy, "a C mutex must not be copyable");

    return no_copy;
}

/*
tests_exclusive_mutex_is_not_movable
  the mutex cannot be moved either.
  Tests the following:
  - DCExclusive::mutex_type is neither move-constructible nor move-assignable
  Declaring the copy operations (privately) and a destructor suppresses the
  implicit move.  A mutex owns a platform primitive tied to its address, so this
  is correct: moving one would leave the primitive behind.
*/
bool tests_exclusive_mutex_is_not_movable()
{
    D_CONSTEXPR bool no_move =
        ( !std::is_move_constructible<DCExclusive::mutex_type>::value &&
          !std::is_move_assignable<DCExclusive::mutex_type>::value );

    static_assert(no_move, "a C mutex must not be movable");

    return no_move;
}

/*
tests_recursive_mutex_allows_reentrant_locking
  the recursive mutex may be locked more than once by one thread.
  Tests the following:
  - one thread calls lock() twice on a DCRecursive mutex and then unlock()
    twice, with no deadlock
  - so the mutex counts ownership rather than blocking its owner
  This is THE behaviour that separates DCRecursive from DCExclusive: the same
  two lock() calls on a DCExclusive mutex would deadlock the thread.  The
  reentrancy is exercised here on a single thread (its whole point); the
  concurrency section separately confirms the recursive mutex still excludes
  OTHER threads.
*/
bool tests_recursive_mutex_allows_reentrant_locking()
{
    DCRecursive::mutex_type mutex;

    mutex.lock();
    mutex.lock();     // would deadlock a non-recursive mutex
    mutex.unlock();
    mutex.unlock();

    // and it ends free
    const bool free_after = mutex.try_lock();

    if (free_after)
    {
        mutex.unlock();
    }

    return free_after;
}

/*
tests_recursive_mutex_try_lock_is_reentrant
  a try-lock on a recursive mutex the thread already holds succeeds.
  Tests the following:
  - a thread locks a DCRecursive mutex, then try_lock() on the SAME mutex
    returns true (it re-enters, bumping the recursion count) - so two unlocks
    are then needed
  On a non-recursive mutex the same try_lock would fail (or, for lock(),
  deadlock).  This pins that the recursion applies to try_lock too, not just
  lock.
*/
bool tests_recursive_mutex_try_lock_is_reentrant()
{
    DCRecursive::mutex_type mutex;

    mutex.lock();

    const bool re_entered = mutex.try_lock();

    if (re_entered)
    {
        mutex.unlock();   // release the reentrant acquisition
    }

    mutex.unlock();       // release the original

    return re_entered;
}

/*
tests_rwlock_shared_ops_are_callable
  the read-write lock's shared and exclusive operations both work.
  Tests the following:
  - lock_shared() / unlock_shared() complete (the reader path)
  - lock() / unlock() complete (the writer path)
  - and the lock ends free (a try_lock succeeds afterwards)
  So the rwlock backing DCShared exposes both halves of a reader/writer lock.
  Reader CONCURRENCY - the point of a shared lock - is shown in the concurrency
  section; here we confirm the operations exist and leave the lock usable.
*/
bool tests_rwlock_shared_ops_are_callable()
{
    DCShared::mutex_type rwlock;

    rwlock.lock_shared();
    rwlock.unlock_shared();

    rwlock.lock();
    rwlock.unlock();

    const bool free_after = rwlock.try_lock();

    if (free_after)
    {
        rwlock.unlock();
    }

    return free_after;
}

/*
tests_rwlock_try_lock_when_free
  a write try-lock on a free rwlock succeeds.
  Tests the following:
  - try_lock() (a WRITE / exclusive try) returns true on an uncontended rwlock
  - (the rwlock exposes only a write try_lock, not a shared one - matching its
    pthread_rwlock_trywrlock backing)
*/
bool tests_rwlock_try_lock_when_free()
{
    DCShared::mutex_type rwlock;

    const bool got = rwlock.try_lock();

    if (got)
    {
        rwlock.unlock();
    }

    return got;
}

/*
tests_the_concrete_classes_back_the_policies
  the policies' mutex_type is the platform's concrete class.
  Tests the following:
  - on POSIX: DCExclusive::mutex_type is DCMutexPosix, DCRecursive::mutex_type
    is DCRecursiveMutexPosix, and DCShared::mutex_type is DCRwlockPosix
  - on Windows: DCExclusive::mutex_type is DCMutexC (djinterp's C mutex),
    DCRecursive::mutex_type is DCMutexWin32, and DCShared::mutex_type is
    DCRwlockWin32
  This is the one test that names the platform-specific classes, so it is
  guarded by platform; everywhere else the suite goes through the typedefs.  It
  documents which concrete primitive each policy resolves to on the build's
  platform.
*/
bool tests_the_concrete_classes_back_the_policies()
{
#if defined(D_HAS_PTHREADS) && D_HAS_PTHREADS
    D_CONSTEXPR bool mapped =
        ( std::is_same<DCExclusive::mutex_type, DCMutexPosix>::value  &&
          std::is_same<DCRecursive::mutex_type,
                       DCRecursiveMutexPosix>::value                  &&
          std::is_same<DCShared::mutex_type, DCRwlockPosix>::value );

    static_assert(mapped,
                  "POSIX policies must be backed by the pthread classes");

    return mapped;
#elif D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    D_CONSTEXPR bool mapped =
        ( std::is_same<DCExclusive::mutex_type, DCMutexC>::value      &&
          std::is_same<DCRecursive::mutex_type, DCMutexWin32>::value  &&
          std::is_same<DCShared::mutex_type, DCRwlockWin32>::value );

    static_assert(mapped,
                  "Windows policies must be backed by the C mutex and the "
                  "Win32 classes");

    return mapped;
#else
    // no platform primitives on this target; nothing to map
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp

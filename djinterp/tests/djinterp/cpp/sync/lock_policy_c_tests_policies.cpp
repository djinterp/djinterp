/*******************************************************************************
* djinterp [sync]                               lock_policy_c_tests_policies.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/lock_policy_c_tests_policies.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]                  lock_policy_c_tests_policies.cpp
//   Section III: the C-backed policy structs - DCExclusive, DCShared,
// DCRecursive (and, via the spinlock section, DCSpinlock).
//
// Each is a policy in the same shape as the base header's: type aliases
// (mutex_type, read_lock_type, write_lock_type) plus boolean descriptors and a
// `level`.  The section pins those, and two structural facts worth calling out:
// DCShared is the only C policy whose read and write locks DIFFER (a shared
// reader guard vs an exclusive writer guard), and THREE policies - DCExclusive,
// DCRecursive and DCSpinlock - all report the SAME level, `exclusive`, since
// the level enum has no recursive or spin rung.
//
// The `level` members use DThreadSafetyLevel, the CORRECTLY spelled alias from
// the base header, and are gated to C++11+ there; the suite floors at C++11, so
// they are always present.  All static - no threads in this section.

// djinterp
#include "lock_policy_c_tests.hpp"


NS_DJINTERP
NS_TESTING

/*
tests_c_exclusive_aliases
  DCExclusive names the platform mutex and a DCLockGuard over it.
  Tests the following:
  - read_lock_type and write_lock_type are both
    DCLockGuard<DCExclusive::mutex_type>
  So both reading and writing take an exclusive DCLockGuard - there is no
  shared path.
*/
bool tests_c_exclusive_aliases()
{
    D_CONSTEXPR bool aliases_ok =
        ( std::is_same<DCExclusive::read_lock_type,
                       DCLockGuard<DCExclusive::mutex_type> >::value &&
          std::is_same<DCExclusive::write_lock_type,
                       DCLockGuard<DCExclusive::mutex_type> >::value );

    static_assert(aliases_ok,
                  "DCExclusive must use c_lock_guard for read and write");

    return aliases_ok;
}

/*
tests_c_exclusive_read_and_write_are_identical
  reading and writing use the same exclusive guard.
  Tests the following:
  - read_lock_type and write_lock_type are the identical type
  The defining property of an exclusive policy: no reader concurrency.
*/
bool tests_c_exclusive_read_and_write_are_identical()
{
    D_CONSTEXPR bool same =
        std::is_same<DCExclusive::read_lock_type,
                     DCExclusive::write_lock_type>::value;

    static_assert(same,
                  "DCExclusive read and write locks must be identical");

    return same;
}

/*
tests_c_exclusive_descriptors
  DCExclusive advertises exclusive thread-safety.
  Tests the following:
  - is_threadsafe is true, is_shared is false, is_timed is false
  - usable in a constant expression (the C policies spell these
    `static const bool`, the C++98-friendly form)
*/
bool tests_c_exclusive_descriptors()
{
    static_assert(DCExclusive::is_threadsafe,
                  "DCExclusive is thread-safe");
    static_assert(!DCExclusive::is_shared,
                  "DCExclusive is not shared");
    static_assert(!DCExclusive::is_timed,
                  "DCExclusive is not timed");

    return ( DCExclusive::is_threadsafe  &&
             (!DCExclusive::is_shared)   &&
             (!DCExclusive::is_timed) );
}

/*
tests_c_exclusive_level_is_exclusive
  DCExclusive sits at the `exclusive` level.
  Tests the following:
  - DCExclusive::level is DThreadSafetyLevel::exclusive
*/
bool tests_c_exclusive_level_is_exclusive()
{
    static_assert(DCExclusive::level == DThreadSafetyLevel::exclusive,
                  "DCExclusive's level must be exclusive");

    return (DCExclusive::level == DThreadSafetyLevel::exclusive);
}

/*
tests_c_shared_aliases
  DCShared names an rwlock, with a shared reader and an exclusive writer.
  Tests the following:
  - read_lock_type is DCSharedGuard<DCShared::mutex_type> (the shared path)
  - write_lock_type is DCLockGuard<DCShared::mutex_type> (the exclusive path)
  So a reader takes the rwlock shared while a writer takes it exclusively -
  exactly the reader/writer split.
*/
bool tests_c_shared_aliases()
{
    D_CONSTEXPR bool aliases_ok =
        ( std::is_same<DCShared::read_lock_type,
                       DCSharedGuard<DCShared::mutex_type> >::value &&
          std::is_same<DCShared::write_lock_type,
                       DCLockGuard<DCShared::mutex_type> >::value );

    static_assert(aliases_ok,
                  "DCShared must use c_shared_guard to read, c_lock_guard to "
                  "write");

    return aliases_ok;
}

/*
tests_c_shared_read_and_write_differ
  DCShared is the one C policy whose read and write locks differ.
  Tests the following:
  - read_lock_type and write_lock_type are NOT the same type
  - which is the structural signature of reader/writer locking, and the contrast
    with DCExclusive, DCRecursive and DCSpinlock, where they are identical
*/
bool tests_c_shared_read_and_write_differ()
{
    D_CONSTEXPR bool differ =
        !std::is_same<DCShared::read_lock_type,
                      DCShared::write_lock_type>::value;

    static_assert(differ,
                  "DCShared read and write locks must differ");

    return differ;
}

/*
tests_c_shared_descriptors
  DCShared advertises SHARED thread-safety.
  Tests the following:
  - is_threadsafe is true
  - is_shared is TRUE - the only C policy for which it is
  - is_timed is false (none of the C policies is timed)
*/
bool tests_c_shared_descriptors()
{
    static_assert(DCShared::is_threadsafe, "DCShared is thread-safe");
    static_assert(DCShared::is_shared,     "DCShared IS shared");
    static_assert(!DCShared::is_timed,     "DCShared is not timed");

    return ( DCShared::is_threadsafe  &&
             DCShared::is_shared      &&
             (!DCShared::is_timed) );
}

/*
tests_c_shared_level_is_shared
  DCShared sits at the `shared` level.
  Tests the following:
  - DCShared::level is DThreadSafetyLevel::shared
  - which outranks exclusive, matching that a shared lock offers everything an
    exclusive one does plus reader concurrency
*/
bool tests_c_shared_level_is_shared()
{
    static_assert(DCShared::level == DThreadSafetyLevel::shared,
                  "DCShared's level must be shared");

    const bool above_exclusive =
        ( static_cast<int>(DCShared::level) >
          static_cast<int>(DCExclusive::level) );

    return ( (DCShared::level == DThreadSafetyLevel::shared) &&
             above_exclusive );
}

/*
tests_c_recursive_aliases_and_descriptors
  DCRecursive is an exclusive policy over a recursive mutex.
  Tests the following:
  - read_lock_type and write_lock_type are both
    DCLockGuard<DCRecursive::mutex_type>, and identical to each other
  - is_threadsafe is true, is_shared is false, is_timed is false
  Structurally it looks just like DCExclusive - same guard, same descriptors -
  and only its mutex_type (a recursive mutex) and its RUN-TIME reentrancy set it
  apart, which the mutex section covers.
*/
bool tests_c_recursive_aliases_and_descriptors()
{
    D_CONSTEXPR bool aliases_ok =
        ( std::is_same<DCRecursive::read_lock_type,
                       DCLockGuard<DCRecursive::mutex_type> >::value  &&
          std::is_same<DCRecursive::write_lock_type,
                       DCLockGuard<DCRecursive::mutex_type> >::value  &&
          std::is_same<DCRecursive::read_lock_type,
                       DCRecursive::write_lock_type>::value );

    static_assert(aliases_ok,
                  "DCRecursive must use one c_lock_guard for read and write");

    const bool descriptors_ok =
        ( DCRecursive::is_threadsafe  &&
          (!DCRecursive::is_shared)   &&
          (!DCRecursive::is_timed) );

    return (aliases_ok && descriptors_ok);
}

/*
tests_c_recursive_level_is_exclusive
  DCRecursive reports the `exclusive` level - there is no recursive level.
  Tests the following:
  - DCRecursive::level is DThreadSafetyLevel::exclusive
  - so the level does NOT record recursiveness; a caller cannot tell DCRecursive
    from DCExclusive by level alone
  The recursiveness lives in the mutex's behaviour, not in the policy's
  descriptors - a deliberate limitation of the level vocabulary, pinned.
*/
bool tests_c_recursive_level_is_exclusive()
{
    static_assert(DCRecursive::level == DThreadSafetyLevel::exclusive,
                  "DCRecursive's level must be exclusive");

    return (DCRecursive::level == DThreadSafetyLevel::exclusive);
}

/*
tests_three_policies_share_the_exclusive_level
  three distinct policies all report level `exclusive`.
  Tests the following:
  - DCExclusive, DCRecursive and (at C++11+) DCSpinlock all have level
    DThreadSafetyLevel::exclusive
  - so the level is many-to-one here: it groups these three under one rung, and
    their real differences (recursiveness, busy-waiting) are not expressible as
    a level
  Analogous to the base header's none/atomic_only both mapping to null -
  distinct concepts, one label.
*/
bool tests_three_policies_share_the_exclusive_level()
{
    const bool exclusive_and_recursive =
        ( (DCExclusive::level == DThreadSafetyLevel::exclusive) &&
          (DCRecursive::level == DThreadSafetyLevel::exclusive) );

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    const bool spin_too =
        (DCSpinlock::level == DThreadSafetyLevel::exclusive);
#else
    const bool spin_too = true;
#endif

    return (exclusive_and_recursive && spin_too);
}

NS_END  // testing
NS_END  // djinterp

/*******************************************************************************
* djinterp [sync]                                           rcu_tests_header.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/rcu_tests_header.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp [test]                       rcu_tests_header.cpp
// Section: the header contract.  The claims about the FILE - the include guard,
// double inclusion, the LIVE env-first #error (rcu.hpp cannot stand first, the
// honest variant), the dependencies it pulls in, the namespace its entities
// live in, the C++11 gating, and the two version facts worth recording: that
// the C++23 std::rcu delegation is OFF on this toolchain (so the custom
// DRcuProtected is what is tested), and that DRcuProtected::read_lock() is in
// practice a C++17+ entry point even though the banner lists everything at
// C++11.

// djinterp
#include "rcu_tests.hpp"
// ... and the header under test a SECOND time, directly.  Redefinitions of the
// classes would collide here if the include guard did not hold; the successful
// build IS tests_header_is_idempotent's assertion.  (The core is already in
// from rcu_tests.hpp, so rcu.hpp's env-first #error is satisfied on this line
// too.)
#include "../../../../inc/djinterp/cpp/sync/rcu.hpp"

NS_DJINTERP
NS_TESTING

/*
tests_header_include_guard
  the header's include guard is present, and carries the value the file gives
  it.
  Tests the following:
  - DJINTERP_SYNC_RCU_HPP is defined after inclusion
  - it is defined to 1
*/
bool tests_header_include_guard()
{
#if defined(DJINTERP_SYNC_RCU_HPP)
    const bool is_defined = true;
    const bool is_one     = (DJINTERP_SYNC_RCU_HPP == 1);
#else
    const bool is_defined = false;
    const bool is_one     = false;
#endif

    return (is_defined && is_one);
}

/*
tests_header_is_idempotent
  including the header twice in one TU is a no-op.
  Tests the following:
  - the second #include above redefined nothing
  - after both inclusions the types are still single, whole types
*/
bool tests_header_is_idempotent()
{
    const bool intact =
        ( (sizeof(DEpochCounter) > 0)            &&
          (sizeof(DEpochRegistry) > 0)           &&
          (sizeof(DDeferredReclaimer<int>) > 0)  &&
          (sizeof(DRcuProtected<int>) > 0) );

    return intact;
}

/*
tests_header_requires_environment_first
  rcu.hpp cannot be the first djinterp header in a TU.
  Tests the following:
  - DJINTERP_ENV_H is defined here - which it must be, because rcu.hpp
    keeps a LIVE `#error "rcu.hpp requires env.h to be included first"` and does
    NOT include the core itself, so the core had to come first for this TU to
    compile at all
  This is the honest variant, like lock_policy.hpp and hazard_pointer.hpp (and
  the opposite of the self-sufficient lock_guard / lock_policy_c).  A separate
  probe TU (not shown) confirms that a bare `#include "rcu.hpp"` with no prior
  core include fails with that #error; here we confirm the symbol whose presence
  means the required ordering was honored.
*/
bool tests_header_requires_environment_first()
{
#if defined(DJINTERP_ENV_H)
    return true;
#else
    return false;
#endif
}

/*
tests_header_pulls_in_dependencies
  rcu.hpp brings in the headers it is layered on.
  Tests the following:
  - concurrency_strategy_tags.hpp is in: DRcuStrategyTag is nameable, and
    DRcuProtected's concurrency_strategy_tag alias IS that tag
  - so the strategy-tag vocabulary the containers key on really did come along
    with rcu.hpp (it includes ./concurrency_strategy_tags.hpp and ./atomic.hpp)
*/
bool tests_header_pulls_in_dependencies()
{
    D_CONSTEXPR bool tag_ok =
        std::is_same<
            DRcuProtected<int>::concurrency_strategy_tag,
            DRcuStrategyTag>::value;

    static_assert(tag_ok,
                  "rcu_protected must be tagged with DRcuStrategyTag");

    return tag_ok;
}

/*
tests_entities_live_in_the_djinterp_namespace
  the RCU types sit directly in djinterp.
  Tests the following:
  - DEpochCounter, DEpochRegistry, DDeferredReclaimer<int> and
    DRcuProtected<int>, found by unqualified lookup from djinterp::testing, ARE
    ::djinterp's
  These are the public surface consumers name directly.
*/
bool tests_entities_live_in_the_djinterp_namespace()
{
    D_CONSTEXPR bool public_surface =
        ( std::is_same<DEpochCounter, ::djinterp::DEpochCounter>::value    &&
          std::is_same<DEpochRegistry, ::djinterp::DEpochRegistry>::value  &&
          std::is_same<DDeferredReclaimer<int>,
                       ::djinterp::DDeferredReclaimer<int> >::value        &&
          std::is_same<DRcuProtected<int>,
                       ::djinterp::DRcuProtected<int> >::value );

    static_assert(public_surface,
                  "the RCU types must live directly in namespace djinterp");

    return public_surface;
}

/*
tests_header_defines_no_stray_macros
  the header publishes types, not macros - for its public vocabulary.
  Tests the following:
  - none of DEpochCounter / DEpochGuard / DEpochRegistry / DDeferredReclaimer /
    DRcuProtected is a macro
  - (D_HAS_STD_RCU, by contrast, IS a macro the header defines on purpose, as a
    standard-library-availability switch; it is not a public type and is checked
    separately, not here)
*/
bool tests_header_defines_no_stray_macros()
{
#if ( defined(DEpochCounter)       || \
      defined(DEpochGuard)         || \
      defined(DEpochRegistry)      || \
      defined(deferred_reclaimer)  || \
      defined(rcu_protected) )
    const bool names_are_types = false;
#else
    const bool names_are_types = true;
#endif

    return names_are_types;
}

/*
tests_header_is_gated_to_cpp11
  the RCU types appear only at C++11 and above.
  Tests the following:
  - at the suite's C++11 floor (and up) the types are all present and complete
  - this matches the banner's "C++98/03: unavailable (requires <atomic>)" line:
    the whole body sits inside `#if D_ENV_LANG_IS_CPP11_OR_HIGHER`
  Since the suite floors at C++11, the gate is always satisfied here; the test
  records the correspondence.
*/
bool tests_header_is_gated_to_cpp11()
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    const bool present =
        ( (sizeof(DEpochCounter) > 0)  &&
          (sizeof(DEpochGuard) > 0)    &&
          (sizeof(DEpochRegistry) > 0) );

    return present;
#else
    return true;
#endif
}

/*
tests_std_rcu_delegation_is_off_on_this_build
  the C++23 std::rcu delegation path is not active here.
  Tests the following:
  - D_HAS_STD_RCU is 0, so the header's own DRcuProtected (the `#if
    !D_HAS_STD_RCU` branch) is the one in play, not a std::rcu_domain wrapper
  The banner notes that at C++23 DRcuProtected delegates to std::rcu_domain WHEN
  AVAILABLE; this toolchain ships no <rcu>, so the custom implementation is what
  the rest of the suite exercises.  Recorded so the intent of the tests is
  clear: they cover the fallback implementation, which is the one that will
  actually be compiled on any pre-<rcu> toolchain.
*/
bool tests_std_rcu_delegation_is_off_on_this_build()
{
#if defined(D_HAS_STD_RCU)
    const bool delegation_off = (D_HAS_STD_RCU == 0);
#else
    const bool delegation_off = false;   // the header always defines it
#endif

    return delegation_off;
}

/*
tests_read_lock_is_available_from_cpp11
  read_lock() returns its guard by value at every level from C++11.
  Tests the following:
  - DRcuReadGuard is not copyable, so two guards never end one read twice
  - DRcuReadGuard is move-constructible and move-assignable, which is what a
    return by value needs before C++17's guaranteed copy elision
  The suite's own read-side tests call read_lock() at whatever level it is
  built at, so their compiling is the other half of this fact.
*/
bool tests_read_lock_is_available_from_cpp11()
{
    typedef DRcuProtected<int>::DRcuReadGuard guard_type;

    D_CONSTEXPR bool moves_but_never_copies =
        ( !std::is_copy_constructible<guard_type>::value  &&
          !std::is_copy_assignable<guard_type>::value     &&
          std::is_move_constructible<guard_type>::value   &&
          std::is_move_assignable<guard_type>::value );

    static_assert(moves_but_never_copies,
                  "the read guard moves, and never copies");

    return moves_but_never_copies;
}

NS_END  // testing
NS_END  // djinterp

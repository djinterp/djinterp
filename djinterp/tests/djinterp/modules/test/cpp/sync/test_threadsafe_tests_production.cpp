/*******************************************************************************
* djinterp [test.sync]                      test_threadsafe_tests_production.cpp
*
*   Section TU: the production threadsafe types the harness is built on arrive
* with the umbrella.
*
* NAMESPACE NOTE
* --------------
*   The production entities live in djinterp, not djinterp::test.  The test
* subframework re-exports exactly one of them into djinterp::test with a
* using-declaration - DAtomicSize (test_invariant). DPortableCondvar and
* DExclusiveLockPolicy are no longer re-exported: the sync primitives wait
* with c/sync's meeting points (dcoord.h) now, and test_deadlock with its C.
* Everything else must be named through djinterp directly, and this TU spells
* that out deliberately: if a re-export is ever added or removed, the mismatch
* shows up here rather than in downstream code.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_threadsafe_tests_production.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <chrono>       // std::chrono::milliseconds
#include <mutex>        // std::mutex
#include <type_traits>  // std::is_same
// djinterp
#include "test_threadsafe_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// dp names the PRODUCTION subframework, which the umbrella also pulls in.
namespace dp = ::djinterp;

bool tests_uprod_atomic_size()
{
    // re-exported into djinterp::test, so both spellings must resolve to the
    // same type
    D_HU_CHECK((std::is_same<dt::DAtomicSize, dp::DAtomicSize>::value));

    dt::DAtomicSize counter;
    D_HU_CHECK(counter.load() == 0u);

    counter.store(7);
    D_HU_CHECK(counter.load() == 7u);

    const std::size_t previous = counter.fetch_add(3);
    D_HU_CHECK(previous == 7u);
    D_HU_CHECK(counter.load() == 10u);

    // the seeded ctor is reachable too
    dt::DAtomicSize seeded(42);
    D_HU_CHECK(seeded.load() == 42u);

    return true;
}

bool tests_uprod_exclusive_lock_policy()
{
    typedef dp::DExclusiveLockPolicy policy;

    // the policy's nested vocabulary types resolve
    D_HU_CHECK((std::is_same<policy::mutex_type, std::mutex>::value));
    D_HU_CHECK(policy::is_threadsafe);
    D_HU_CHECK(!policy::is_shared);
    D_HU_CHECK(!policy::is_timed);

    // and the mutex is usable through the alias
    policy::mutex_type mx;
    {
        policy::write_lock_type lk(mx);
        D_HU_CHECK(lk.owns_lock());
    }

    return true;
}

bool tests_uprod_condvar_and_once()
{
    // DPortableCondvar is a POLICY TEMPLATE, not a plain class
    typedef dp::DPortableCondvar<dp::DExclusiveLockPolicy> condvar;
    typedef dp::DExclusiveLockPolicy                       policy;

    condvar            cv;
    policy::mutex_type mx;

    // a predicate that already holds returns true without blocking
    {
        policy::write_lock_type lk(mx);

        const bool ready = cv.wait_for(lk,
                                       std::chrono::milliseconds(1),
                                       []() { return true; });

        D_HU_CHECK(ready);
    }

    // notify on an unwaited condvar is a safe no-op
    cv.notify_one();
    cv.notify_all();

    // DPortableOnce is NOT re-exported, so it is named through djinterp
    dp::DPortableOnce once;

    int runs = 0;
    once.call([&runs]() { ++runs; });
    once.call([&runs]() { ++runs; });   // already run: must not run again

    D_HU_CHECK(runs == 1);

    return true;
}

bool tests_uprod_thread_helpers()
{
    // both helpers live in djinterp and are not re-exported into the test
    // namespace
    dp::d_thread_yield();               // callable, no observable state

    // hardware_concurrency is permitted to answer 0 when the value is not
    // computable, so only the type and callability are pinned here
    const unsigned cores = dp::hardware_concurrency();
    D_HU_CHECK(cores == cores);         // used, without asserting a floor

    return true;
}

NS_END  // testing
NS_END  // djinterp

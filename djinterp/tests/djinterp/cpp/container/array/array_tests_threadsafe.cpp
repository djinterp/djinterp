/*******************************************************************************
* djinterp [container]                                array_tests_threadsafe.cpp
*
*   DThreadsafeArray tests: construction, the lock-free queries, locked
* single operations, bulk operations, locked handles, snapshots, copy
* assignment, the policy aliases and knobs, the seqlock (which arrays it
* covers, how writes publish, how version() counts), four threads' writes
* with none lost, and optimistic reads under a writer.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/array/array_tests_threadsafe.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.14
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <atomic>       // std::atomic
#include <cstddef>      // std::size_t
#include <stdexcept>    // std::runtime_error
#include <string>       // std::string
#include <thread>       // std::thread
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include <djinterp/env/cpp/env_cpp98.h>  // D_ENV_CPP98_HAS_EXCEPTION
#include "array_tests.hpp"               // suite header (normal face)


NS_DJINTERP
NS_TESTING

// ts4_array
//   alias: the array a ts4 wraps.
using ts4_array = ts4::underlying_type;

// ts_str3
//   alias: a threadsafe array of strings, which the seqlock never covers.
using ts_str3 = DThreadsafeArray<DArrayOptType<std::string>,
                                 DArrayOptExtent<3>>;

// ts_str3_array
//   alias: the array a ts_str3 wraps.
using ts_str3_array = ts_str3::underlying_type;

/*
tests_threadsafe_construction
  The constructors.
  Tests the following:
  - default construction value-initializes
  - the value constructor forwards element values, and is explicit
  - construction from an array
  - copy from a const and from a non-const lvalue (before 2026.11.14 the
    second went to the forwarding constructor and failed to compile)
  - no move; the constants follow the array
*/
bool
tests_threadsafe_construction()
{
    ts4 d;
    D_AY_CHECK(( (d.at(0) == 0) &&
                 (d.at(3) == 0) ));

    ts4 v(1,
          2,
          3,
          4);
    D_AY_CHECK(( (v.at(0) == 1) &&
                 (v.at(3) == 4) ));
    D_AY_CHECK(!(std::is_convertible<int, ts4>::value));

    ts4 a(ts4_array(5,
                    6,
                    7,
                    8));
    D_AY_CHECK(a.at(1) == 6);

    ts4 copy_mut(v);
    D_AY_CHECK(copy_mut.at(2) == 3);

    const ts4& cv = v;
    ts4        copy_const(cv);
    D_AY_CHECK(copy_const.at(3) == 4);

    D_AY_CHECK(std::is_copy_constructible<ts4>::value);
    D_AY_CHECK(!std::is_move_constructible<ts4>::value);
    D_AY_CHECK(( (ts4::extent == 4)  &&
                 (ts4::iterable)     &&
                 (!ts4_ni::iterable) ));
    D_AY_CHECK(ts4::lifetime == DArrayLifetime::mutable_lifetime);

    return true;
}

/*
tests_threadsafe_lockfree_queries
  size_lockfree() and empty_lockfree() agree with size() and empty().
  Tests the following:
  - after default, value and copy construction: size_lockfree() is 4
  - and after assign()
  - an extent-0 array: 0 and empty, both ways
  (Before 2026.11.14 size_lockfree() read 0 until the first assign().)
*/
bool
tests_threadsafe_lockfree_queries()
{
    ts4 d;
    D_AY_CHECK(( (d.size_lockfree() == 4) &&
                 (d.size() == 4) ));
    D_AY_CHECK(( (!d.empty_lockfree()) &&
                 (!d.empty()) ));

    ts4 v(1,
          2);
    D_AY_CHECK(v.size_lockfree() == 4);

    ts4 c(v);
    D_AY_CHECK(c.size_lockfree() == 4);

    c.assign(ts4_array(1,
                       1,
                       1,
                       1));
    D_AY_CHECK(c.size_lockfree() == 4);

    DThreadsafeArray<DArrayOptType<int>, DArrayOptExtent<0>> z;
    D_AY_CHECK(( (z.size_lockfree() == 0) &&
                 (z.size() == 0) ));
    D_AY_CHECK(( (z.empty_lockfree()) &&
                 (z.empty()) ));

    return true;
}

/*
tests_threadsafe_element_access
  at() and set().
  Tests the following:
  - set then at, on two elements
  - each set advances version() by one; at() doesn't
*/
bool
tests_threadsafe_element_access()
{
    ts4        a;
    const auto v0 = a.version();

    a.set(1,
          7);
    D_AY_CHECK(a.at(1) == 7);
    D_AY_CHECK(a.version() == v0 + 1);

    a.set(3,
          9);
    D_AY_CHECK(( (a.at(3) == 9) &&
                 (a.at(1) == 7) ));
    D_AY_CHECK(a.version() == v0 + 2);

    (void)a.at(0);
    D_AY_CHECK(a.version() == v0 + 2);

    return true;
}

/*
tests_threadsafe_bulk_operations
  assign(), apply() and apply_read().
  Tests the following:
  - assign replaces every element and advances version()
  - apply runs its function on the array, returns its result, and
    advances version()
  - apply_read returns its function's result and leaves version() alone
*/
bool
tests_threadsafe_bulk_operations()
{
    ts4        a;
    const auto v0 = a.version();

    a.assign(ts4_array(1,
                       2,
                       3,
                       4));
    D_AY_CHECK(( (a.at(0) == 1) &&
                 (a.at(3) == 4) ));
    D_AY_CHECK(a.version() == v0 + 1);

    const int r = a.apply([](ts4_array& _x)
                          {
                              _x[0] = 10;

                              return _x[0] + _x[1];
                          });
    D_AY_CHECK(( (r == 12) &&
                 (a.at(0) == 10) ));
    D_AY_CHECK(a.version() == v0 + 2);

    const int sum = a.apply_read([](const ts4_array& _x)
                                 {
                                     return _x[0] + _x[1] + _x[2] + _x[3];
                                 });
    D_AY_CHECK(sum == 19);
    D_AY_CHECK(a.version() == v0 + 2);

    return true;
}

/*
tests_threadsafe_handles
  The locked handles.
  Tests the following:
  - read_access(): get(), operator* and operator-> read the array
  - write_access(): writes through each land after the handle is gone, and
    the handle is one write to version()
  - batch(): it reaches the array as write_access() does (before 2026.12.05
    it gave no access), record() and count() count, and the batch is one
    write; the lock is released at scope end
  - the same on an array of strings, whose handles refer to the array
*/
bool
tests_threadsafe_handles()
{
    ts4 a(1,
          2,
          3,
          4);

    {
        auto r = a.read_access();
        D_AY_CHECK(r->size() == 4);
        D_AY_CHECK(( ((*r)[0] == 1) &&
                     (r.get()[3] == 4) ));
    }

    const auto v0 = a.version();

    {
        auto w = a.write_access();
        (*w)[0]    = 10;
        w->at(1)   = 20;
        w.get()[2] = 30;
    }

    D_AY_CHECK(( (a.at(0) == 10)  &&
                 (a.at(1) == 20)  &&
                 (a.at(2) == 30) ));
    D_AY_CHECK(a.version() == v0 + 1);

    {
        auto g = a.batch();
        (*g)[3] = 40;
        g.record();
        g->at(0) = 11;
        g.record();
        D_AY_CHECK(g.count() == 2);
    }

    D_AY_CHECK(( (a.at(3) == 40) &&
                 (a.at(0) == 11) ));
    D_AY_CHECK(a.version() == v0 + 2);

    ts_str3 s("a",
              "b",
              "c");

    {
        auto g = s.batch();
        (*g)[1] = "bb";
        g.record();
        D_AY_CHECK(g.count() == 1);
    }

    D_AY_CHECK(( (s.at(1) == "bb") &&
                 (s.version() == 1) ));

    return true;
}

/*
tests_threadsafe_seqlock_cells
  Which arrays the seqlock covers (optimistic_is_lock_free).
  Tests the following:
  - from C++20: an int array of 4, and one of exactly
    D_CFG_CONTAINER_SEQLOCK_MAX_BYTES bytes; below C++20, neither
  - never: an array of strings, an int array one element over the bound, an
    immutable array
  - the write handle is a DPublishRef where it covers the array, a
    DLockedRef where not, and the batch handle wraps the write handle
*/
bool
tests_threadsafe_seqlock_cells()
{
    constexpr std::size_t at_bound =
        D_CFG_CONTAINER_SEQLOCK_MAX_BYTES / sizeof(int);

    using at_bound_t = DThreadsafeArray<DArrayOptType<int>,
                                        DArrayOptExtent<at_bound>>;
    using over_t     = DThreadsafeArray<DArrayOptType<int>,
                                        DArrayOptExtent<at_bound + 1>>;
    using imm4_t     = DThreadsafeArray<
        DArrayOptType<int>,
        DArrayOptExtent<4>,
        DContainerOptLifetime<DContainerLifetime::immutable>>;

#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    D_AY_CHECK(ts4::optimistic_is_lock_free);
    D_AY_CHECK(at_bound_t::optimistic_is_lock_free);
    D_AY_CHECK((std::is_same<ts4::write_handle_type,
                             DPublishRef<ts4_array,
                                         ts4::lock_policy_type>>::value));
#else
    D_AY_CHECK(!ts4::optimistic_is_lock_free);
    D_AY_CHECK(!at_bound_t::optimistic_is_lock_free);
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

    D_AY_CHECK(!ts_str3::optimistic_is_lock_free);
    D_AY_CHECK(!over_t::optimistic_is_lock_free);
    D_AY_CHECK(!imm4_t::optimistic_is_lock_free);
    D_AY_CHECK((std::is_same<ts_str3::write_handle_type,
                             DLockedRef<ts_str3_array,
                                        ts_str3::lock_policy_type>>::value));
    D_AY_CHECK((std::is_same<ts4::batch_handle_type,
                             DLockedBatch<ts4::write_handle_type>>::value));

    return true;
}

/*
tests_threadsafe_write_handle_publishes
  Under the seqlock a write handle writes a copy, published at release.
  Tests the following:
  - while the handle lives, the array is unchanged: optimistic() reads the
    old values without waiting for the lock
  - at release the handle's writes land together, and version() moves once
  - a batch publishes the same way
  (An array the seqlock doesn't cover takes the lock in optimistic(), so
  this test runs only where it covers ts4.)
*/
bool
tests_threadsafe_write_handle_publishes()
{
    // only where the seqlock covers ts4; otherwise optimistic() would
    // wait for the lock the handle holds
    if constexpr (ts4::optimistic_is_lock_free)
    {
        ts4        a(1,
                     2,
                     3,
                     4);
        const auto v0 = a.version();

        const auto sum = [](const ts4_array& _x)
        {
            return _x[0] + _x[1] + _x[2] + _x[3];
        };

        {
            auto w = a.write_access();
            (*w)[0] = 10;
            (*w)[3] = 40;

            D_AY_CHECK((*w)[0] == 10);
            D_AY_CHECK(a.optimistic(sum) == 10);
            D_AY_CHECK(a.version() == v0);
        }

        D_AY_CHECK(a.optimistic(sum) == 10 + 2 + 3 + 40);
        D_AY_CHECK(a.version() == v0 + 1);

        {
            auto g = a.batch();
            (*g)[1] = 0;
            g.record();

            D_AY_CHECK(a.optimistic(sum) == 55);
        }

        D_AY_CHECK(( (a.optimistic(sum) == 53) &&
                     (a.version() == v0 + 2) ));
    }

    return true;
}

/*
tests_threadsafe_version_counts_writes
  version() counts writes: each write path is one.
  Tests the following:
  - set, assign, apply, copy assignment, a write handle and a batch each
    move it by one; reads (at, apply_read, optimistic, snapshot) don't
  - an apply whose function throws: under the seqlock nothing is published
    and version() stays; on an array of strings the writes made before the
    throw stay, and version() moves
*/
bool
tests_threadsafe_version_counts_writes()
{
    ts4  a;
    ts4  other(9,
               9,
               9,
               9);
    auto v = a.version();

    a.set(0,
          1);
    D_AY_CHECK(a.version() == ++v);
    a.assign(ts4_array(1,
                       2,
                       3,
                       4));
    D_AY_CHECK(a.version() == ++v);
    a.apply([](ts4_array& _x)
            {
                _x[1] = 5;
            });
    D_AY_CHECK(a.version() == ++v);
    a = other;
    D_AY_CHECK(a.version() == ++v);
    (void)a.write_access();
    D_AY_CHECK(a.version() == ++v);
    (void)a.batch();
    D_AY_CHECK(a.version() == ++v);

    (void)a.at(0);
    (void)a.apply_read([](const ts4_array& _x)
                       {
                           return _x[0];
                       });
    (void)a.optimistic([](const ts4_array& _x)
                       {
                           return _x[0];
                       });
    (void)a.snapshot();
    D_AY_CHECK(a.version() == v);

#if D_ENV_CPP98_HAS_EXCEPTION
    bool thrown = false;

    try
    {
        a.apply([](ts4_array& _x)
                {
                    _x[0] = -1;

                    throw std::runtime_error("apply");
                });
    }
    catch (const std::runtime_error&)
    {
        thrown = true;
    }

    D_AY_CHECK(thrown);

    // which outcome depends on the seqlock
    if constexpr (ts4::optimistic_is_lock_free)
    {
        D_AY_CHECK(( (a.at(0) == 9) &&
                     (a.version() == v) ));
    }
    else
    {
        D_AY_CHECK(( (a.at(0) == -1) &&
                     (a.version() == v + 1) ));
    }

    ts_str3 s("a",
              "b",
              "c");

    thrown = false;

    try
    {
        s.apply([](ts_str3_array& _x)
                {
                    _x[0] = "z";

                    throw std::runtime_error("apply");
                });
    }
    catch (const std::runtime_error&)
    {
        thrown = true;
    }

    D_AY_CHECK(thrown);
    D_AY_CHECK(( (s.at(0) == "z") &&
                 (s.version() == 1) ));
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    return true;
}

/*
tests_threadsafe_lock_policy_knobs
  The lock policy when the options name none, and the two knobs.
  Tests the following:
  - has_lock_policy_option: false for a plain pack, true with
    DContainerOptLockPolicy
  - with the knobs as built (D_CFG_CONTAINER_DEFAULT_LOCK_POLICY,
    D_CFG_CONTAINER_REQUIRE_LOCK_POLICY 0), DThreadsafeArray and DCowArray
    take the default
  - resolve_lock_policy with another default takes it when the pack names
    none, and the pack's own when it names one
  (D_CFG_CONTAINER_REQUIRE_LOCK_POLICY 1 makes the first case a compile-time
  error naming DContainerOptLockPolicy, which a run can't show.)
*/
bool
tests_threadsafe_lock_policy_knobs()
{
    using plain_set  = DOptionSet<DArrayOptType<int>, DArrayOptExtent<4>>;
    using policy_set = DOptionSet<
        DArrayOptType<int>,
        DArrayOptExtent<4>,
        DContainerOptLockPolicy<DNullLockPolicy>>;

    D_AY_CHECK(!has_lock_policy_option<plain_set>::value);
    D_AY_CHECK(has_lock_policy_option<policy_set>::value);

    D_AY_CHECK((std::is_same<ts4::lock_policy_type,
                             D_CFG_CONTAINER_DEFAULT_LOCK_POLICY>::value));
    D_AY_CHECK((std::is_same<cow4::lock_policy_type,
                             D_CFG_CONTAINER_DEFAULT_LOCK_POLICY>::value));

    D_AY_CHECK((std::is_same<
        internal::resolve_lock_policy<plain_set,
                                      DExclusiveLockPolicy,
                                      false>::type,
        DExclusiveLockPolicy>::value));
    D_AY_CHECK((std::is_same<
        internal::resolve_lock_policy<policy_set,
                                      DExclusiveLockPolicy,
                                      true>::type,
        DNullLockPolicy>::value));

    return true;
}

/*
tests_threadsafe_snapshot_and_optimistic
  snapshot() copies; optimistic() reads.
  Tests the following:
  - the snapshot holds the array's values, by index and by iteration
  - a later set leaves the snapshot alone
  - optimistic(fn) returns fn's result on the current array
*/
bool
tests_threadsafe_snapshot_and_optimistic()
{
    ts4 a(1,
          2,
          3,
          4);

    auto s = a.snapshot();
    D_AY_CHECK(( (s.size() == 4) &&
                 (!s.empty()) ));
    D_AY_CHECK(( (s[0] == 1) &&
                 (s[3] == 4) ));

    int sum = 0;

    for (int v : s)
    {
        sum += v;
    }

    D_AY_CHECK(sum == 10);

    a.set(0,
          100);
    D_AY_CHECK(( (s[0] == 1) &&
                 (s.data()[0] == 1) ));

    const int first = a.optimistic([](const ts4_array& _x)
                                   {
                                       return _x[0];
                                   });
    D_AY_CHECK(first == 100);

    return true;
}

/*
tests_threadsafe_copy_assignment
  Copy assignment.
  Tests the following:
  - it copies every element and advances the target's version()
  - assigning an array to itself (through a second reference) changes
    neither its values nor its version()
*/
bool
tests_threadsafe_copy_assignment()
{
    ts4 x(1,
          2,
          3,
          4);
    ts4 y;

    const auto vy = y.version();
    y = x;
    D_AY_CHECK(( (y.at(0) == 1) &&
                 (y.at(3) == 4) ));
    D_AY_CHECK(y.version() == vy + 1);

    ts4&       same = x;
    const auto vx   = x.version();
    x = same;
    D_AY_CHECK(x.at(2) == 3);
    D_AY_CHECK(x.version() == vx);

    return true;
}

/*
tests_threadsafe_policies
  The lock policies.
  Tests the following:
  - the default is DDefaultLockPolicy
  - DMutexArray, DSharedArray and DTimedArray select exclusive, shared and
    timed policies, and each works
*/
bool
tests_threadsafe_policies()
{
    using mutex4  = DMutexArray<DArrayOptType<int>, DArrayOptExtent<4>>;
    using shared4 = DSharedArray<DArrayOptType<int>, DArrayOptExtent<4>>;
    using timed4  = DTimedArray<DArrayOptType<int>, DArrayOptExtent<4>>;

    D_AY_CHECK((std::is_same<ts4::lock_policy_type,
                             DDefaultLockPolicy>::value));
    D_AY_CHECK((std::is_same<mutex4::lock_policy_type,
                             DExclusiveLockPolicy>::value));
    D_AY_CHECK((std::is_same<shared4::lock_policy_type,
                             DSharedLockPolicy>::value));
    D_AY_CHECK((std::is_same<timed4::lock_policy_type,
                             DTimedLockPolicy>::value));

    mutex4  m(1,
              2,
              3,
              4);
    shared4 s(1,
              2,
              3,
              4);
    timed4  t(1,
              2,
              3,
              4);

    m.set(0,
          5);
    s.set(0,
          6);
    t.set(0,
          7);
    D_AY_CHECK(( (m.at(0) == 5)  &&
                 (s.at(0) == 6)  &&
                 (t.at(0) == 7) ));
    D_AY_CHECK(( (m.size_lockfree() == 4) &&
                 (t.at(3) == 4) ));

    return true;
}

/*
tests_threadsafe_concurrent_apply
  No write is lost under contention.
  Tests the following:
  - four threads each apply() an increment of every element 5000 times
  - every element ends at 20000, and version() advanced 20000 times
*/
bool
tests_threadsafe_concurrent_apply()
{
    const int threads = 4;
    const int rounds  = 5000;

    ts4                      a;
    const auto               v0 = a.version();
    std::vector<std::thread> pool;

    for (int t = 0; t < threads; ++t)
    {
        pool.emplace_back(
            [&a]()
            {
                for (int r = 0; r < rounds; ++r)
                {
                    a.apply([](ts4_array& _x)
                            {
                                for (std::size_t i = 0; i < 4; ++i)
                                {
                                    ++_x[i];
                                }
                            });
                }
            });
    }

    for (auto& th : pool)
    {
        th.join();
    }

    for (std::size_t i = 0; i < 4; ++i)
    {
        D_AY_CHECK(a.at(i) == threads * rounds);
    }

    D_AY_CHECK(a.version() == v0 + threads * rounds);

    return true;
}

/*
tests_threadsafe_optimistic_is_never_torn
  optimistic() never returns a half-written array.
  Tests the following:
  - a writer thread writes {k, k, k, k}, k = 1..20000, in turn through
    apply(), assign() and a write handle
  - the main thread's optimistic() reads meanwhile all see four equal
    elements; under the seqlock they read without the lock
  (Before 2026.11.14 optimistic() read without the lock first, and
  returned torn arrays; from then to 2026.12.05 it took the read lock.)
*/
bool
tests_threadsafe_optimistic_is_never_torn()
{
    const int rounds = 20000;

    ts4               a;
    std::atomic<bool> done(false);

    std::thread writer([&a, &done]()
                       {
                           for (int k = 1; k <= rounds; ++k)
                           {
                               // the three whole-array writes in turn
                               if ((k % 3) == 0)
                               {
                                   a.apply([k](ts4_array& _x)
                                           {
                                               _x.fill(k);
                                           });
                               }
                               else if ((k % 3) == 1)
                               {
                                   a.assign(ts4_array(k,
                                                      k,
                                                      k,
                                                      k));
                               }
                               else
                               {
                                   auto w = a.write_access();

                                   w->fill(k);
                               }
                           }

                           done.store(true);
                       });

    bool whole = true;

    while (!done.load())
    {
        whole = ( (whole) &&
                  (a.optimistic([](const ts4_array& _x)
                                {
                                    return ( (_x[0] == _x[1])  &&
                                             (_x[1] == _x[2])  &&
                                             (_x[2] == _x[3]) );
                                })) );
    }

    writer.join();

    D_AY_CHECK(whole);
    D_AY_CHECK(a.at(0) == rounds);

    return true;
}

NS_END  // testing
NS_END  // djinterp

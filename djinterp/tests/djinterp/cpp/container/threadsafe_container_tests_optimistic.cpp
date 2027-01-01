/*******************************************************************************
* djinterp [container]                 threadsafe_container_tests_optimistic.cpp
*
*   Layer 4 - optimistic_read, the seqlock read protocol.  A container the
* seqlock doesn't cover is read under the read lock; a fixed-extent array of
* trivially copyable elements (C++20) is copied without the lock and the
* function called on the copy, falling back to the lock while writes
* overlap; and a reader racing a publishing writer never sees a torn array.
* Defines the "optimistic" block.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/threadsafe_container_tests_optimistic.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <atomic>   // std::atomic
#include <cstddef>  // std::size_t
#include <thread>   // std::thread
// djinterp
#include <djinterp/cpp/container/array/array.hpp>  // a seqlock container
#include "threadsafe_container_tests.hpp"          // suite header
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TESTING

// DTcArray4
//   alias: a fixed-extent array of four ints, which the seqlock covers from
// C++20.
using DTcArray4 = DMutableIterableArray<int, 4>;

/*
tests_optimistic_read_locks_other_containers
  A container the seqlock doesn't cover is read under the read lock.
  Tests the following:
  - DTcVec (a vector) is not a seqlock container
  - the function runs once, on the container itself, while the read lock
    is held (the mutex can't be taken from inside it)
  - its result is returned, and the version is untouched
  (Before 2026.12.05 the function ran on the container without the lock,
  up to three times, while a writer could be writing it.)
*/
bool
tests_optimistic_read_locks_other_containers()
{
    DTcVec<DTcExcl> c;

    {
        DLockedRef<DTcVec<DTcExcl>, DTcExcl> w(c,
                                               c.mutex());

        w->push_(10);
        w->push_(20);
        w->push_(30);
    }

    D_TC_CHECK(!is_seqlock_container<DTcVec<DTcExcl>>::value);

    DAtomicState st{};
    int          calls  = 0;
    bool         locked = false;
    bool         same   = false;

    const int sum = optimistic_read<DTcVec<DTcExcl>, DTcExcl>(
        st,
        c,
        c.mutex(),
        [&](const DTcVec<DTcExcl>& _v)
        {
            ++calls;
            same   = (&_v == &c);
            locked = !c.mutex().try_lock();

            // the mutex taken from inside the read: unlock it again
            if (!locked)
            {
                c.mutex().unlock();
            }

            int s = 0;

            // the elements' sum
            for (std::size_t i = 0; i < _v.size(); ++i)
            {
                s += _v[i];
            }

            return s;
        });

    D_TC_CHECK(sum == 60);
    D_TC_CHECK(( (calls == 1)  &&
                 (same)        &&
                 (locked) ));
    D_TC_CHECK(st.load_version() == 0u);

    return true;
}

/*
tests_optimistic_read_seqlock_copies
  Where the seqlock covers the container, the read copies it without the
  lock.
  Tests the following:
  - from C++20 a fixed-extent int array is a seqlock container; before
    C++20 it isn't, and the read takes the lock as for any other
  - with no writer, the first copy validates: the function runs once, on a
    copy (not the container), without the lock held, and returns its result
  - seqlock_read fills a copy and reports true
*/
bool
tests_optimistic_read_seqlock_copies()
{
    DTcArray4                         a(1,
                                        2,
                                        3,
                                        4);
    DAtomicState                      st{};
    DExclusiveLockPolicy::mutex_type m{};

#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    D_TC_CHECK(is_seqlock_container<DTcArray4>::value);

    int  calls    = 0;
    bool copied   = false;
    bool unlocked = false;

    const int sum = optimistic_read<DTcArray4, DExclusiveLockPolicy>(
                        st,
                        a,
                        m,
                        [&](const DTcArray4& _x)
                        {
                            ++calls;
                            copied   = (&_x != &a);
                            unlocked = m.try_lock();

                            // the mutex was free: give it back
                            if (unlocked)
                            {
                                m.unlock();
                            }

                            return _x[0] + _x[1] + _x[2] + _x[3];
                        });

    D_TC_CHECK(sum == 10);
    D_TC_CHECK(( (calls == 1)  &&
                 (copied)      &&
                 (unlocked) ));

    DTcArray4 out{};

    D_TC_CHECK(seqlock_read(st,
                            a,
                            out,
                            1));
    D_TC_CHECK(( (out[0] == 1) &&
                 (out[3] == 4) ));
#else
    D_TC_CHECK(!is_seqlock_container<DTcArray4>::value);

    const int sum = optimistic_read<DTcArray4, DExclusiveLockPolicy>(
                        st,
                        a,
                        m,
                        [](const DTcArray4& _x)
                        {
                            return _x[0] + _x[3];
                        });

    D_TC_CHECK(sum == 5);
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

    return true;
}

/*
tests_optimistic_read_seqlock_fallback
  While a write is under way every copy fails, so the read falls back to
  the lock.
  Tests the following:
  - with the counter held odd (begin_write without end_write),
    seqlock_read gives up after its tries and reports false
  - optimistic_read then runs the function once, on the container itself,
    under the read lock
  - after end_write the counter is even and two past where it started
*/
bool
tests_optimistic_read_seqlock_fallback()
{
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    DTcArray4                         a(5,
                                        6,
                                        7,
                                        8);
    DAtomicState                      st{};
    DExclusiveLockPolicy::mutex_type m{};

    const re_std::uint64_t seq = st.begin_write();

    D_TC_CHECK((st.read_begin() & 1u) == 1u);

    DTcArray4 out{};

    D_TC_CHECK(!seqlock_read(st,
                             a,
                             out,
                             3));

    int  calls = 0;
    bool same  = false;

    const int first = optimistic_read<DTcArray4, DExclusiveLockPolicy>(
                          st,
                          a,
                          m,
                          [&](const DTcArray4& _x)
                          {
                              ++calls;
                              same = (&_x == &a);

                              return _x[0];
                          },
                          3);

    D_TC_CHECK(first == 5);
    D_TC_CHECK(( (calls == 1) &&
                 (same) ));

    st.end_write(seq);
    D_TC_CHECK(( (st.read_begin() == seq + 2) &&
                 (st.writes() == 1u) ));
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

    return true;
}

/*
tests_optimistic_read_seqlock_never_torn
  A reader racing a publishing writer never sees a torn array.
  Tests the following:
  - a writer thread publishes {k, k, k, k}, k = 1..20000, under the write
    lock with seqlock_publish
  - meanwhile every optimistic_read sees four equal elements
  - at the end the array holds the last value and the state counts every
    write
*/
bool
tests_optimistic_read_seqlock_never_torn()
{
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    const int rounds = 20000;

    DTcArray4                         a{};
    DAtomicState                      st{};
    DExclusiveLockPolicy::mutex_type m{};
    std::atomic<bool>                 done(false);

    std::thread writer([&]()
                       {
                           // one publish per round
                           for (int k = 1; k <= rounds; ++k)
                           {
                               DExclusiveLockPolicy::write_lock_type guard(m);

                               seqlock_publish(st,
                                               a,
                                               DTcArray4(k,
                                                         k,
                                                         k,
                                                         k));
                           }

                           done.store(true);
                       });

    bool whole = true;

    // read until the writer finishes
    while (!done.load())
    {
        whole = ( (whole) &&
                  (optimistic_read<DTcArray4, DExclusiveLockPolicy>(
                       st,
                       a,
                       m,
                       [](const DTcArray4& _x)
                       {
                           return ( (_x[0] == _x[1])  &&
                                    (_x[1] == _x[2])  &&
                                    (_x[2] == _x[3]) );
                       })) );
    }

    writer.join();

    D_TC_CHECK(whole);
    D_TC_CHECK(( (a[0] == rounds) &&
                 (a[3] == rounds) ));
    D_TC_CHECK(st.writes() == static_cast<re_std::uint64_t>(rounds));
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

    return true;
}

NS_END  // testing
NS_END  // djinterp

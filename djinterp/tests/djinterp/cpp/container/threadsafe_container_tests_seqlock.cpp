/*******************************************************************************
* djinterp [container]                    threadsafe_container_tests_seqlock.cpp
*
*   The seqlock's writes: DAtomicState's begin_write and end_write, a
* DLockedRef that counts its write, DPublishRef (a write handle that works on
* a copy and publishes it at release), and DLockedBatch (a write handle that
* also counts its operations).  Defines the "seqlock" block.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/threadsafe_container_tests_seqlock.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.05
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <type_traits>  // std::is_move_constructible
#include <utility>      // std::move
// djinterp
#include <djinterp/cpp/container/array/array.hpp>  // a seqlock container
#include "threadsafe_container_tests.hpp"          // suite header
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TESTING

// DTcSeqArray4
//   alias: a fixed-extent array of four ints, which the seqlock covers from
// C++20.
using DTcSeqArray4 = DMutableIterableArray<int, 4>;

/*
tests_atomic_state_seqlock_ops
  DAtomicState's seqlock operations.
  Tests the following:
  - begin_write returns the even counter and leaves it odd; a copy started
    before it, or during it, fails read_validate
  - end_write moves the counter to the next even value; a copy started
    after it validates
  - writes() counts completed writes, not one under way
  - increment_version, the older single step, still moves the raw counter
*/
bool
tests_atomic_state_seqlock_ops()
{
    DAtomicState st{};

    const re_std::uint64_t before = st.read_begin();

    D_TC_CHECK(( (before == 0u) &&
                 (st.read_validate(before)) ));

    const re_std::uint64_t seq = st.begin_write();

    D_TC_CHECK(( (seq == 0u) &&
                 (st.read_begin() == 1u) ));
    D_TC_CHECK(!st.read_validate(before));
    D_TC_CHECK(!st.read_validate(st.read_begin()));
    D_TC_CHECK(st.writes() == 0u);

    st.end_write(seq);

    D_TC_CHECK(( (st.read_begin() == 2u) &&
                 (st.writes() == 1u) ));
    D_TC_CHECK(!st.read_validate(before));
    D_TC_CHECK(st.read_validate(st.read_begin()));

    st.increment_version();
    D_TC_CHECK(st.load_version() == 3u);

    return true;
}

/*
tests_locked_ref_counts_write
  A DLockedRef built with a DAtomicState counts one write at release.
  Tests the following:
  - built without one, it counts nothing
  - built with one, the count moves by one when it is released, not before
  - a moved handle counts once, when the one it moved to is released
*/
bool
tests_locked_ref_counts_write()
{
    DTcVec<DTcExcl> c;
    DAtomicState    st{};

    {
        DLockedRef<DTcVec<DTcExcl>, DTcExcl> w(c,
                                               c.mutex());

        w->push_(1);
    }

    D_TC_CHECK(st.writes() == 0u);

    {
        DLockedRef<DTcVec<DTcExcl>, DTcExcl> w(c,
                                               c.mutex(),
                                               st);

        w->push_(2);
        D_TC_CHECK(st.writes() == 0u);
    }

    D_TC_CHECK(( (st.writes() == 1u) &&
                 (c.size() == 2u) ));

    {
        DLockedRef<DTcVec<DTcExcl>, DTcExcl> w(c,
                                               c.mutex(),
                                               st);
        DLockedRef<DTcVec<DTcExcl>, DTcExcl> moved(std::move(w));

        moved->push_(3);
    }

    D_TC_CHECK(( (st.writes() == 2u) &&
                 (c.size() == 3u) ));

    return true;
}

/*
tests_publish_ref
  DPublishRef works on a copy and publishes it at release (C++20).
  Tests the following:
  - each access spelling reaches the copy; the container is unchanged while
    the handle lives
  - at release the copy is published and the count moves by one
  - a moved handle publishes once, the one it moved to
*/
bool
tests_publish_ref()
{
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    using ref_type = DPublishRef<DTcSeqArray4, DExclusiveLockPolicy>;

    DTcSeqArray4                      a(1,
                                        2,
                                        3,
                                        4);
    DAtomicState                      st{};
    DExclusiveLockPolicy::mutex_type m{};

    {
        ref_type w(a,
                   m,
                   st);

        (*w)[0]    = 10;
        w->at(1)   = 20;
        w.get()[2] = 30;

        D_TC_CHECK(( (a[0] == 1)  &&
                     (a[1] == 2)  &&
                     (a[2] == 3) ));
        D_TC_CHECK(( ((*w)[0] == 10) &&
                     (st.writes() == 0u) ));
    }

    D_TC_CHECK(( (a[0] == 10)  &&
                 (a[1] == 20)  &&
                 (a[2] == 30)  &&
                 (a[3] == 4) ));
    D_TC_CHECK(st.writes() == 1u);

    D_TC_CHECK(std::is_move_constructible<ref_type>::value);

    {
        ref_type w(a,
                   m,
                   st);
        ref_type moved(std::move(w));

        (*moved)[3] = 40;
    }

    D_TC_CHECK(( (a[3] == 40) &&
                 (st.writes() == 2u) ));
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

    return true;
}

/*
tests_locked_batch
  DLockedBatch is a write handle that also counts operations.
  Tests the following:
  - over a DLockedRef: it reaches the container, record() and count()
    count, and releasing it is one write
  - over a DPublishRef (C++20): the same, its writes published at release
*/
bool
tests_locked_batch()
{
    DTcVec<DTcExcl> c;
    DAtomicState    st{};

    {
        DLockedBatch<DLockedRef<DTcVec<DTcExcl>, DTcExcl>> g(c,
                                                             c.mutex(),
                                                             st);

        g->push_(1);
        g.record();
        g->push_(2);
        g.record();
        D_TC_CHECK(g.count() == 2u);
    }

    D_TC_CHECK(( (c.size() == 2u) &&
                 (st.writes() == 1u) ));

#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    DTcSeqArray4                      a(1,
                                        2,
                                        3,
                                        4);
    DAtomicState                      sa{};
    DExclusiveLockPolicy::mutex_type m{};

    {
        DLockedBatch<DPublishRef<DTcSeqArray4, DExclusiveLockPolicy>> g(a,
                                                                        m,
                                                                        sa);

        (*g)[0] = 9;
        g.record();
        D_TC_CHECK(( (a[0] == 1) &&
                     (g.count() == 1u) ));
    }

    D_TC_CHECK(( (a[0] == 9) &&
                 (sa.writes() == 1u) ));
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

    return true;
}

NS_END  // testing
NS_END  // djinterp

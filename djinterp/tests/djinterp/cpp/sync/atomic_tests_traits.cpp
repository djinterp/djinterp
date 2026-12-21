/*******************************************************************************
* djinterp [sync]                                        atomic_tests_traits.cpp
*
*   Section V - the compile-time type / trait surface every atomic wrapper
* advertises.  These are the guarantees generic code (and the concurrency
* trait system) relies on, so each is enforced with a static_assert and
* mirrored into a runtime bool the report records:
*
*     - value_type aliases          (DAtomicSize -> size_t, version -> uint64_t)
*     - concurrency_strategy_tag     (both -> DAtomicStrategyTag: the tag-alias
*                                     fast path read by the trait system)
*     - copy and move deletion       (a user-declared deleted copy ctor also
*                                     suppresses the move members, so these
*                                     types are neither copyable nor movable)
*     - DAtomicStampedPtr::stamp_type == uint16_t
*     - the noexcept surface         (ctors, load/store, fetch, convenience,
*                                     CAS, conversion are all noexcept)
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/atomic_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.13
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <type_traits>
// djinterp
#include "atomic_tests.hpp"


#define D_AT_CHECK(_cond)                                                      \
    do                                                                         \
    {                                                                          \
        if (!(_cond))                                                          \
        {                                                                      \
            std::printf("      [check] FAILED: %s\n"                           \
                        "               at %s:%d\n",                           \
                        #_cond, __FILE__, __LINE__);                           \
            return false;                                                      \
        }                                                                      \
    }                                                                          \
    while (false)

NS_DJINTERP
NS_TESTING

// -------------------------------------------------------------------------
//  value_type
// -------------------------------------------------------------------------

bool tests_atomic_size_value_type()
{
    static_assert(std::is_same<DAtomicSize::value_type, std::size_t>::value,
                  "DAtomicSize::value_type must be std::size_t");

    const bool ok =
        std::is_same<DAtomicSize::value_type, std::size_t>::value;
    D_AT_CHECK(ok);

    return true;
}

bool tests_atomic_version_value_type()
{
    static_assert(std::is_same<DAtomicVersion::value_type, std::uint64_t>::value,
                  "DAtomicVersion::value_type must be std::uint64_t");

    const bool ok =
        std::is_same<DAtomicVersion::value_type, std::uint64_t>::value;
    D_AT_CHECK(ok);

    return true;
}

// -------------------------------------------------------------------------
//  concurrency_strategy_tag (the trait-system fast path)
// -------------------------------------------------------------------------

bool tests_atomic_size_strategy_tag()
{
    static_assert(
        std::is_same<DAtomicSize::concurrency_strategy_tag,
                     DAtomicStrategyTag>::value,
        "DAtomicSize must self-tag as DAtomicStrategyTag");

    const bool ok =
        std::is_same<DAtomicSize::concurrency_strategy_tag,
                     DAtomicStrategyTag>::value;
    D_AT_CHECK(ok);

    return true;
}

bool tests_atomic_version_strategy_tag()
{
    static_assert(
        std::is_same<DAtomicVersion::concurrency_strategy_tag,
                     DAtomicStrategyTag>::value,
        "DAtomicVersion must self-tag as DAtomicStrategyTag");

    const bool ok =
        std::is_same<DAtomicVersion::concurrency_strategy_tag,
                     DAtomicStrategyTag>::value;
    D_AT_CHECK(ok);

    return true;
}

// -------------------------------------------------------------------------
//  copy / move deletion
// -------------------------------------------------------------------------

bool tests_atomic_size_noncopyable()
{
    static_assert(!std::is_copy_constructible<DAtomicSize>::value,
                  "DAtomicSize must not be copy-constructible");
    static_assert(!std::is_copy_assignable<DAtomicSize>::value,
                  "DAtomicSize must not be copy-assignable");
    static_assert(!std::is_move_constructible<DAtomicSize>::value,
                  "DAtomicSize must not be move-constructible");
    static_assert(!std::is_move_assignable<DAtomicSize>::value,
                  "DAtomicSize must not be move-assignable");

    const bool ok =
        !std::is_copy_constructible<DAtomicSize>::value  &&
        !std::is_copy_assignable<DAtomicSize>::value     &&
        !std::is_move_constructible<DAtomicSize>::value  &&
        !std::is_move_assignable<DAtomicSize>::value;
    D_AT_CHECK(ok);

    return true;
}

bool tests_atomic_version_noncopyable()
{
    static_assert(!std::is_copy_constructible<DAtomicVersion>::value, "");
    static_assert(!std::is_copy_assignable<DAtomicVersion>::value,    "");
    static_assert(!std::is_move_constructible<DAtomicVersion>::value, "");
    static_assert(!std::is_move_assignable<DAtomicVersion>::value,    "");

    const bool ok =
        !std::is_copy_constructible<DAtomicVersion>::value  &&
        !std::is_copy_assignable<DAtomicVersion>::value     &&
        !std::is_move_constructible<DAtomicVersion>::value  &&
        !std::is_move_assignable<DAtomicVersion>::value;
    D_AT_CHECK(ok);

    return true;
}

bool tests_flag_guard_noncopyable()
{
    static_assert(!std::is_copy_constructible<DAtomicFlagGuard>::value, "");
    static_assert(!std::is_copy_assignable<DAtomicFlagGuard>::value,    "");
    static_assert(!std::is_move_constructible<DAtomicFlagGuard>::value, "");
    static_assert(!std::is_move_assignable<DAtomicFlagGuard>::value,    "");

    const bool ok =
        !std::is_copy_constructible<DAtomicFlagGuard>::value  &&
        !std::is_copy_assignable<DAtomicFlagGuard>::value     &&
        !std::is_move_constructible<DAtomicFlagGuard>::value  &&
        !std::is_move_assignable<DAtomicFlagGuard>::value;
    D_AT_CHECK(ok);

    return true;
}

bool tests_stamped_ptr_noncopyable()
{
    typedef DAtomicStampedPtr<int> sp_t;

    static_assert(!std::is_copy_constructible<sp_t>::value, "");
    static_assert(!std::is_copy_assignable<sp_t>::value,    "");
    static_assert(!std::is_move_constructible<sp_t>::value, "");
    static_assert(!std::is_move_assignable<sp_t>::value,    "");

    const bool ok =
        !std::is_copy_constructible<sp_t>::value  &&
        !std::is_copy_assignable<sp_t>::value     &&
        !std::is_move_constructible<sp_t>::value  &&
        !std::is_move_assignable<sp_t>::value;
    D_AT_CHECK(ok);

    return true;
}

// -------------------------------------------------------------------------
//  DAtomicStampedPtr::stamp_type
// -------------------------------------------------------------------------

bool tests_stamped_stamp_type()
{
    static_assert(
        std::is_same<DAtomicStampedPtr<int>::stamp_type,
                     std::uint16_t>::value,
        "atomic_stamped_ptr::stamp_type must be std::uint16_t");

    const bool ok =
        std::is_same<DAtomicStampedPtr<int>::stamp_type,
                     std::uint16_t>::value;
    D_AT_CHECK(ok);

    return true;
}

// -------------------------------------------------------------------------
//  noexcept surface
// -------------------------------------------------------------------------

bool tests_atomic_size_noexcept()
{
    DAtomicSize s;
    std::size_t e = 0;

    static_assert(noexcept(DAtomicSize()),                     "");
    static_assert(noexcept(DAtomicSize(std::size_t(1))),       "");
    static_assert(noexcept(s.load()),                          "");
    static_assert(noexcept(s.store(1)),                        "");
    static_assert(noexcept(s.fetch_add(1)),                    "");
    static_assert(noexcept(s.fetch_sub(1)),                    "");
    static_assert(noexcept(s.increment()),                     "");
    static_assert(noexcept(s.decrement()),                     "");
    static_assert(noexcept(s.compare_exchange_weak(e, 1)),     "");
    static_assert(noexcept(s.compare_exchange_strong(e, 1)),   "");
    static_assert(noexcept(static_cast<std::size_t>(s)),       "");

    const bool ok = noexcept(s.load())                         &&
                    noexcept(s.store(1))                       &&
                    noexcept(s.fetch_add(1))                   &&
                    noexcept(s.fetch_sub(1))                   &&
                    noexcept(s.increment())                    &&
                    noexcept(s.decrement())                    &&
                    noexcept(s.compare_exchange_weak(e, 1))    &&
                    noexcept(s.compare_exchange_strong(e, 1))  &&
                    noexcept(static_cast<std::size_t>(s));
    D_AT_CHECK(ok);

    return true;
}

bool tests_atomic_version_noexcept()
{
    DAtomicVersion v;
    std::uint64_t  e = 0;

    static_assert(noexcept(DAtomicVersion()),                   "");
    static_assert(noexcept(DAtomicVersion(std::uint64_t(1))),   "");
    static_assert(noexcept(v.load()),                           "");
    static_assert(noexcept(v.store(1)),                         "");
    static_assert(noexcept(v.fetch_add(1)),                     "");
    static_assert(noexcept(v.bump()),                           "");
    static_assert(noexcept(v.compare_exchange_weak(e, 1)),      "");
    static_assert(noexcept(v.compare_exchange_strong(e, 1)),    "");
    static_assert(noexcept(static_cast<std::uint64_t>(v)),      "");

    const bool ok = noexcept(v.load())                         &&
                    noexcept(v.store(1))                       &&
                    noexcept(v.fetch_add(1))                   &&
                    noexcept(v.bump())                         &&
                    noexcept(v.compare_exchange_weak(e, 1))    &&
                    noexcept(v.compare_exchange_strong(e, 1))  &&
                    noexcept(static_cast<std::uint64_t>(v));
    D_AT_CHECK(ok);

    return true;
}

NS_END  // testing
NS_END  // djinterp

#undef D_AT_CHECK

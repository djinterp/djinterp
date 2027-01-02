/*******************************************************************************
* djinterp [functional]                               extractor_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - c/functional/extractor.h's projections against
*                           extractor.hpp and comparator.hpp over the same
*                           sources: d_extract against from_member,
*                           d_extractor_chain_apply against then_extract,
*                           d_contramap_test against a predicate composed
*                           after the projection, and d_contramap_precedes
*                           against by_key, in both operand orders.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/extractor_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./extractor_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/cpp/functional/comparator.hpp"  // by_key
#include "../../../../inc/djinterp/c/functional/extractor.h"  // the C kernel


NS_DJINTERP
NS_TESTING

namespace
{

    // c_field
    //   helper: a C projection reading the int at the byte offset its
    // context names, so one function serves each of DPerson's members.
    bool
    c_field(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        const std::size_t off = *static_cast<const std::size_t*>(_context);

        *static_cast<int*>(_output) =
            *reinterpret_cast<const int*>(
                 static_cast<const unsigned char*>(_input) + off);

        return true;
    }

    // c_times_two
    //   function: the C face's doubling of an int.
    bool
    c_times_two(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        (void)_context;

        *static_cast<int*>(_output) = *static_cast<const int*>(_input) * 2;

        return true;
    }

    // c_is_adult
    //   function: the C face's test for an age of 18 or more.
    bool
    c_is_adult(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return *static_cast<const int*>(_element) >= 18;
    }

    // c_less
    //   function: the C face's order of two ints.
    bool
    c_less(
        const void* _a,
        const void* _b,
        void*       _context
    )
    {
        (void)_context;

        return *static_cast<const int*>(_a) < *static_cast<const int*>(_b);
    }

}   // namespace

/*
test_parity_c_kernel
  Each C projection against its C++ counterpart over the same people.
  Tests the following:
  - d_extract with a context against from_member, for each member
  - d_extractor_chain_apply against then_extract
  - d_contramap_test against the predicate applied after the projection
  - d_contramap_precedes against by_key, each pair in both orders
*/
bool
test_parity_c_kernel()
{
    const DPerson people[] = { { 1, 30, 10 },
                               { 2, 17, 20 },
                               { 3, 18, 10 },
                               { 4, 30, 30 } };
    const std::size_t n         = sizeof(people) / sizeof(people[0]);
    const std::size_t off_id    = offsetof(DPerson,
                                           m_id);
    const std::size_t off_age   = offsetof(DPerson,
                                           m_age);
    const std::size_t off_dept  = offsetof(DPerson,
                                           m_dept);

    struct dj_extractor            c_id   = d_extractor_make(&c_field,
                                                             (void*)&off_id);
    struct dj_extractor            c_age  = d_extractor_make(&c_field,
                                                             (void*)&off_age);
    struct dj_extractor            c_dept = d_extractor_make(&c_field,
                                                             (void*)&off_dept);
    struct dj_extractor_chain      chain;    // filled before it is read
    struct dj_contramap_predicate  adult;    // filled before it is read
    struct dj_contramap_comparator younger;  // filled before it is read
    int                            mid   = 0;
    int                            left  = 0;
    int                            right = 0;

    auto cpp_id    = djinterp::from_member(&DPerson::m_id);
    auto cpp_age   = djinterp::from_member(&DPerson::m_age);
    auto cpp_dept  = djinterp::from_member(&DPerson::m_dept);
    auto cpp_twice = djinterp::then_extract(cpp_age,
                                            [](int _a)
                                            {
                                                return _a * 2;
                                            });
    auto cpp_adult = djinterp::then_extract(cpp_age,
                                            [](int _a)
                                            {
                                                return _a >= 18;
                                            });
    auto cpp_younger = djinterp::by_key(cpp_age);

    D_INTERNAL_EXT_CHECK(d_extractor_is_valid(&c_age));
    D_INTERNAL_EXT_CHECK(d_extractor_chain_init(&chain,
                                                c_age,
                                                d_extractor_make(&c_times_two,
                                                                 NULL),
                                                &mid));
    D_INTERNAL_EXT_CHECK(d_contramap_predicate_init(&adult,
                                                    c_age,
                                                    &c_is_adult,
                                                    NULL,
                                                    &mid));
    D_INTERNAL_EXT_CHECK(d_contramap_comparator_init(&younger,
                                                     c_age,
                                                     &c_less,
                                                     NULL,
                                                     &left,
                                                     &right));

    for (std::size_t i = 0; i < n; ++i)
    {
        const DPerson& p   = people[i];
        int            got = -1;

        D_INTERNAL_EXT_CHECK(d_extract(&c_id,
                                       &p,
                                       &got));
        D_INTERNAL_EXT_CHECK(got == cpp_id(p));
        D_INTERNAL_EXT_CHECK(d_extract(&c_age,
                                       &p,
                                       &got));
        D_INTERNAL_EXT_CHECK(got == cpp_age(p));
        D_INTERNAL_EXT_CHECK(d_extract(&c_dept,
                                       &p,
                                       &got));
        D_INTERNAL_EXT_CHECK(got == cpp_dept(p));

        got = -1;
        D_INTERNAL_EXT_CHECK(d_extractor_chain_apply(&p,
                                                     &got,
                                                     &chain));
        D_INTERNAL_EXT_CHECK(got == cpp_twice(p));

        D_INTERNAL_EXT_CHECK(d_contramap_test(&p,
                                              &adult) == cpp_adult(p));

        for (std::size_t j = 0; j < n; ++j)
        {
            D_INTERNAL_EXT_CHECK(d_contramap_precedes(&p,
                                                      &people[j],
                                                      &younger) ==
                                 cpp_younger(p,
                                             people[j]));
        }
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp

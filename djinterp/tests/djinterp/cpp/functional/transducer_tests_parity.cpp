/*******************************************************************************
* djinterp [functional]                              transducer_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one input array through one table of pipelines,
*                           built from c/functional/transducer.h's stages and
*                           from transducer.hpp's transducers, collected and
*                           compared value for value. Only the stages both
*                           faces have: map, filter, filter_not, take, drop,
*                           take_while and drop_while, alone and two at a time
*                           (C's stage order, C++'s compose).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/transducer_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "./transducer_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/transducer.h"  // the C kernel


NS_DJINTERP
NS_TESTING

namespace
{

    const int k_xf_input[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };

    // c_add_one
    //   function: the C face's addition of one.
    bool
    c_add_one(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        (void)_context;
        *static_cast<int*>(_output) = *static_cast<const int*>(_input) + 1;

        return true;
    }

    // c_is_even
    //   function: the C face's test for an even int.
    bool
    c_is_even(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return (*static_cast<const int*>(_element) % 2) == 0;
    }

    // c_below_five
    //   function: the C face's test for an int below five.
    bool
    c_below_five(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return *static_cast<const int*>(_element) < 5;
    }

    // c_run
    //   helper: the input through C stages, in order, into a vector.
    std::vector<int>
    c_run(
        struct dj_transducer_stage* _stages,
        std::size_t                 _count
    )
    {
        int         out[32];  // filled before it is read
        std::size_t written = 0;

        (void)d_transduce_into_array(_stages,
                                     _count,
                                     k_xf_input,
                                     10,
                                     sizeof(int),
                                     out,
                                     32,
                                     &written);

        return std::vector<int>(out,
                                out + written);
    }

    // cpp_run
    //   function: the C++ face's run of a transducer over the shared input.
    template<typename Transducer>
    std::vector<int>
    cpp_run(
        const Transducer& _xf
    )
    {
        std::vector<int> in(k_xf_input,
                            k_xf_input + 10);

        return transduce_into_vector<int>(_xf,
                                          in);
    }

}   // namespace

/*
test_parity_c_kernel
  The input, 1 to 10, through each pipeline on both faces.
  Tests the following:
  - each stage alone: map (add one), filter and filter_not (even), take 3,
    drop 4, take_while and drop_while (below five)
  - two stages, in both orders where order matters: map then filter
    against filter then map, drop then take
  - every pair is compared value for value, so a reordered C stage list
    or a reversed compose would show
*/
bool
test_parity_c_kernel()
{
    int scratch_a = 0;
    int scratch_b = 0;

    auto add_one    = [](int _v)
    {
        return _v + 1;
    };
    auto is_even    = [](int _v)
    {
        return (_v % 2) == 0;
    };
    auto below_five = [](int _v)
    {
        return _v < 5;
    };

    // each stage alone
    {
        struct dj_transducer_stage s[1];  // filled before it is read

        s[0] = d_transducer_map(&c_add_one,
                                NULL,
                                &scratch_a);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   1) == cpp_run(djinterp::map(add_one)));

        s[0] = d_transducer_filter(&c_is_even,
                                   NULL);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   1) == cpp_run(djinterp::filter(is_even)));

        s[0] = d_transducer_filter_not(&c_is_even,
                                       NULL);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   1) == cpp_run(filter_not(is_even)));

        s[0] = d_transducer_take(3);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   1) == cpp_run(take_transducer(3)));

        s[0] = d_transducer_drop(4);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   1) == cpp_run(drop_transducer(4)));

        s[0] = d_transducer_take_while(&c_below_five,
                                       NULL);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   1) == cpp_run(take_while(below_five)));

        s[0] = d_transducer_drop_while(&c_below_five,
                                       NULL);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   1) == cpp_run(drop_while(below_five)));
    }

    // two stages: map then filter, filter then map, drop then take
    {
        struct dj_transducer_stage s[2];  // filled before it is read

        s[0] = d_transducer_map(&c_add_one,
                                NULL,
                                &scratch_a);
        s[1] = d_transducer_filter(&c_is_even,
                                   NULL);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   2) ==
                             cpp_run(compose(djinterp::map(add_one),
                                             djinterp::filter(is_even))));

        s[0] = d_transducer_filter(&c_is_even,
                                   NULL);
        s[1] = d_transducer_map(&c_add_one,
                                NULL,
                                &scratch_b);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   2) ==
                             cpp_run(compose(djinterp::filter(is_even),
                                             djinterp::map(add_one))));

        s[0] = d_transducer_drop(2);
        s[1] = d_transducer_take(3);
        D_INTERNAL_TRD_CHECK(c_run(s,
                                   2) ==
                             cpp_run(compose(drop_transducer(2),
                                             take_transducer(3))));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*******************************************************************************
* djinterp [functional]                                pipeline_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - the same chains of map, filter, take, skip, fold
*                           and for_each through c/functional/pipeline.h (over
*                           a borrowed view and over a copy) and through
*                           pipeline.hpp's DFunctionPipeline, over an input
*                           with repeats, a single element and the empty
*                           input, compared element for element; counts past
*                           the end included, and skip after map so that an
*                           owned block is skipped as well as a view.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/pipeline_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::size_t, std::free
#include <vector>   // std::vector
// djinterp
#include "./pipeline_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/pipeline.h"  // the C kernel


NS_DJINTERP
NS_TESTING

namespace
{

    // c_is_odd
    //   function: the C face's test for an odd int.
    bool
    c_is_odd(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return (*static_cast<const int*>(_element) % 2) != 0;
    }

    // c_times_three
    //   function: the C face's tripling of an int.
    bool
    c_times_three(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        (void)_context;

        *static_cast<int*>(_output) = *static_cast<const int*>(_input) * 3;

        return true;
    }

    // c_plus_one
    //   function: the C face's addition of one.
    bool
    c_plus_one(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        (void)_context;

        *static_cast<int*>(_output) = *static_cast<const int*>(_input) + 1;

        return true;
    }

    // c_add
    //   function: the C face's addition of an int to what was accumulated.
    bool
    c_add(
        void*       _accumulated,
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        *static_cast<int*>(_accumulated) += *static_cast<const int*>(_element);

        return true;
    }

    // c_record
    //   function: the C face's visit, which appends the element to the vector
    // it is given.
    void
    c_record(
        void* _element,
        void* _context
    )
    {
        static_cast<std::vector<int>*>(_context)->push_back(
            *static_cast<const int*>(_element));

        return;
    }

    // c_begin
    //   helper: a C pipeline over the input, borrowed or copied.
    struct dj_functional_pipeline
    c_begin(
        bool        _copy,
        int*        _data,
        std::size_t _count
    )
    {
        return _copy ? d_functional_pipeline_begin_copy(_data,
                                                        _count,
                                                        sizeof(int))
                     : d_functional_pipeline_begin(_data,
                                                   _count,
                                                   sizeof(int));
    }

    // c_end
    //   helper: ends a C pipeline and hands back its elements as a vector;
    // the block end hands over is released here. A failed pipeline clears
    // ok.
    std::vector<int>
    c_end(
        struct dj_functional_pipeline _pipe,
        bool&                         _ok
    )
    {
        std::vector<int> out;
        std::size_t      count = 0;

        if (_pipe.error_code != 0)
        {
            _ok = false;
        }

        int* data = static_cast<int*>(d_functional_pipeline_end(_pipe,
                                                                &count));

        if (data)
        {
            out.assign(data,
                       data + count);
            std::free(data);
        }

        return out;
    }

}   // namespace

/*
test_parity_c_kernel
  Each chain over each input on both faces, the C one begun over a view and
  over a copy.
  Tests the following:
  - filter, map and take in one chain; skip, filter and map in another
  - take and skip past the end
  - skip after map, so over an owned block
  - fold of the odd elements' triples from zero
  - for_each visits the elements in order
*/
bool
test_parity_c_kernel()
{
    typedef DFunctionPipeline<int> P;

    const int        a1[] = { 5, 3, 8, 3, 1, 8, 9, 2, 5 };
    const int        a2[] = { 4 };
    std::vector<int> inputs[3];
    bool             verdict = true;
    bool             ok      = true;

    auto odd   = [](int _v)
    {
        return (_v % 2) != 0;
    };
    auto three = [](int _v)
    {
        return _v * 3;
    };
    auto plus1 = [](int _v)
    {
        return _v + 1;
    };

    inputs[0].assign(a1,
                     a1 + 9);
    inputs[1].assign(a2,
                     a2 + 1);

    for (std::size_t i = 0; i < 3; ++i)
    {
        std::vector<int>  work = inputs[i];
        int               none = 0;
        int* const        data = work.empty() ? &none : &work[0];
        const std::size_t n    = work.size();
        const P           cpp  = P::from(inputs[i]);

        for (bool copy : { false, true })
        {
            D_PIPELINE_CHECK(c_end(d_functional_pipeline_take(
                                       d_functional_pipeline_map(
                                           d_functional_pipeline_filter(
                                               c_begin(copy,
                                                       data,
                                                       n),
                                               &c_is_odd,
                                               NULL),
                                           &c_times_three,
                                           NULL),
                                       3),
                                   ok) ==
                             cpp.filter(odd).map(three).take(3).to_vector());
            D_PIPELINE_CHECK(c_end(d_functional_pipeline_map(
                                       d_functional_pipeline_filter(
                                           d_functional_pipeline_skip(
                                               c_begin(copy,
                                                       data,
                                                       n),
                                               2),
                                           &c_is_odd,
                                           NULL),
                                       &c_plus_one,
                                       NULL),
                                   ok) ==
                             cpp.skip(2).filter(odd).map(plus1).to_vector());
            D_PIPELINE_CHECK(c_end(d_functional_pipeline_take(c_begin(copy,
                                                                      data,
                                                                      n),
                                                              20),
                                   ok) ==
                             cpp.take(20).to_vector());
            D_PIPELINE_CHECK(c_end(d_functional_pipeline_skip(c_begin(copy,
                                                                      data,
                                                                      n),
                                                              20),
                                   ok) ==
                             cpp.skip(20).to_vector());
            D_PIPELINE_CHECK(c_end(d_functional_pipeline_skip(
                                       d_functional_pipeline_map(c_begin(copy,
                                                                         data,
                                                                         n),
                                                                 &c_times_three,
                                                                 NULL),
                                       3),
                                   ok) ==
                             cpp.map(three).skip(3).to_vector());
            D_PIPELINE_CHECK(c_end(d_functional_pipeline_fold(
                                       d_functional_pipeline_map(
                                           d_functional_pipeline_filter(
                                               c_begin(copy,
                                                       data,
                                                       n),
                                               &c_is_odd,
                                               NULL),
                                           &c_times_three,
                                           NULL),
                                       NULL,
                                       sizeof(int),
                                       &c_add,
                                       NULL),
                                   ok) ==
                             std::vector<int>(1,
                                              cpp.filter(odd).map(three).fold(
                                                  0,
                                                  [](int _a, int _b)
                                                  {
                                                      return _a + _b;
                                                  })));

            {
                std::vector<int> c_seen;
                std::vector<int> cpp_seen;

                struct dj_functional_pipeline pipe =
                    d_functional_pipeline_for_each(c_begin(copy,
                                                           data,
                                                           n),
                                                   &c_record,
                                                   &c_seen);

                (void)c_end(pipe,
                            ok);
                (void)cpp.for_each([&cpp_seen](int _v)
                                   {
                                       cpp_seen.push_back(_v);
                                   });

                D_PIPELINE_CHECK(c_seen == cpp_seen);
            }

            // the view was only read
            D_PIPELINE_CHECK(work == inputs[i]);
        }
    }

    D_PIPELINE_CHECK(ok);

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

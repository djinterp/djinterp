/*******************************************************************************
* djinterp [container]                             buffer_types_tests_limits.cpp
*
*   Sizes near the largest a std::size_t holds. A growth policy once doubled
* past it and never returned, and a length added to what was written once
* wrapped to a small one, which a write then took for room.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/buffer/buffer_types_tests_limits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <new>      // std::bad_alloc
#include <string>   // std::string
// djinterp
#include "buffer_types_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    namespace dc = ::djinterp::container;

    // k_most
    //   constant: the largest std::size_t.
    constexpr std::size_t k_most = (std::numeric_limits<std::size_t>::max)();

    // refuses
    //   function: true when a call throws std::bad_alloc.
    template<typename Function>
    bool
    refuses(
        Function _function
    )
    {
        try
        {
            _function();
        }
        catch (const std::bad_alloc&)
        {
            return true;
        }

        return false;
    }
}

/*
tests_buffer_growth_saturates
  Tests the following:
  - each policy gives what was asked where it cannot round it up, and what it
    always gave below that
*/
bool
tests_buffer_growth_saturates()
{
    return ( (DExponentialGrowthPolicy::compute(0u,
                                                k_most) == k_most)  &&
             (DExponentialGrowthPolicy::compute(64u,
                                                k_most - 1u) ==
              (k_most - 1u))                                        &&
             (DLinearGrowthPolicy<10u>::compute(3u,
                                                k_most) == k_most)  &&
             (DPageGrowthPolicy<4096u>::compute(0u,
                                                k_most) == k_most)  &&
             (DExponentialGrowthPolicy::compute(64u,
                                                65u) == 128u)       &&
             (DLinearGrowthPolicy<10u>::compute(3u,
                                                24u) == 33u)        &&
             (DLinearGrowthPolicy<10u>::compute(3u,
                                                23u) == 23u)        &&
             (DLinearGrowthPolicy<10u>::compute(30u,
                                                5u) == 30u)         &&
             (DPageGrowthPolicy<4096u>::compute(0u,
                                                4097u) == 8192u) );
}

/*
tests_buffer_reserve_too_much
  Tests the following:
  - reserve of more than there can be returns false, and the text stays
  - a length that wraps when it is added to what was written is refused, and so
    is not written past the end
*/
bool
tests_buffer_reserve_too_much()
{
    dc::DTextBuffer<> text("kept");
    DByteBuffer<>     bytes(4u);

    bytes.append_fill(static_cast<DByte>(1),
                      4u);

    if ( (text.reserve(k_most))        ||
         (text.reserve(k_most / 2u))   ||
         (bytes.reserve(k_most / 2u))  ||
         (text.to_text() != "kept")    ||
         (bytes.size() != 4u) )
    {
        return false;
    }

    // 4 + (2^64 - 2) wraps to 2
    return ( (bytes.append_fill(static_cast<DByte>(1),
                                k_most - 1u) == 0u) &&
             (bytes.size() == 4u) );
}

/*
tests_buffer_no_memory
  Tests the following:
  - a constructor that cannot have its capacity throws std::bad_alloc rather
    than give a buffer without it
*/
bool
tests_buffer_no_memory()
{
    return ( (refuses([]
                      {
                          dc::DTextBuffer<> buffer(k_most / 2u);
                      })) &&
             (refuses([]
                      {
                          DByteBuffer<> buffer(k_most / 2u);
                      })) );
}

NS_END  // testing
NS_END  // djinterp

/*******************************************************************************
* djinterp [re_std]                                      ranges_memory_tests.cpp
*
*   ranges' algorithms of raw memory: objects made in it of nothing, of a value
* and of another range's elements, and ended; what was made is ended again where
* the next one throws; and all of them in constant expressions.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/memory/ranges_memory_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <list>    // std::list
#include <memory>  // std::allocator
#include <vector>  // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/memory/memory.hpp"  // tested here
#include "../../../../inc/re_std/cpp/ranges/ranges"      // ranges::subrange


NS_DJINTERP
NS_TESTING

namespace
{
    namespace ranges = re_std::ranges;

    // living, left
    //   variables: how many objects there are, and after how many making one
    // throws.
    int living = 0;
    int left   = 1000;

    // counted
    //   class: an object that is counted.
    class counted
    {
    public:
        int value;

        counted()
            : value(5)
        {
            m_made();
        }

        explicit
        counted(
            int _value
        )
            : value(_value)
        {
            m_made();
        }

        counted(
            const counted& _other
        )
            : value(_other.value)
        {
            m_made();
        }

        counted(
            counted&& _other
        )
            : value(_other.value)
        {
            m_made();
            _other.value = -1;
        }

        ~counted()
        {
            --living;
        }

    private:
        static
        void
        m_made()
        {
        #if RE_STD_HAS_EXCEPTIONS
            if (left == 0)
            {
                throw 1;
            }
        #endif
            --left;
            ++living;

            return;
        }
    };

    // raw
    //   struct: room for five of them.
    struct raw
    {
        alignas(counted) unsigned char bytes[5u * sizeof(counted)];

        counted*
        begin()
        {
            return reinterpret_cast<counted*>(bytes);
        }

        counted*
        end()
        {
            return this->begin() + 5;
        }
    };

    // takes_back
    //   function: whether nothing is left of what was made before one throws,
    // whichever of the first ones it is.
    template<typename Make>
    bool
    takes_back(
        Make _make,
        int  _count
    )
    {
        bool right = true;
    #if RE_STD_HAS_EXCEPTIONS
        const int before = living;
        for (int i = 0; i < _count; ++i)
        {
            bool thrown = false;
            left = i;
            try
            {
                _make();
            }
            catch (int)
            {
                thrown = true;
            }
            right = ( (right)   &&
                      (thrown)  &&
                      (living == before) );
        }
        left = 1000;
    #else
        static_cast<void>(_make);
        static_cast<void>(_count);
    #endif

        return right;
    }

    bool
    tests_memory_of_nothing()
    {
        raw room;
        D_TEST_REQUIRE(ranges::uninitialized_default_construct(room) ==
                       room.end());
        D_TEST_REQUIRE(living == 5);
        D_TEST_REQUIRE(ranges::destroy(room) == room.end());
        D_TEST_REQUIRE(living == 0);
        ranges::uninitialized_value_construct(room.begin(), room.end());
        D_TEST_REQUIRE(living == 5);
        ranges::destroy(room.begin(), room.end());
        D_TEST_REQUIRE(
            ranges::uninitialized_default_construct_n(room.begin(), 3) ==
            (room.begin() + 3));
        D_TEST_REQUIRE(living == 3);
        D_TEST_REQUIRE(ranges::destroy_n(room.begin(), 3) ==
                       (room.begin() + 3));
        ranges::uninitialized_value_construct_n(room.begin(), 2);
        ranges::destroy_n(room.begin(), 2);
        D_TEST_REQUIRE(living == 0);

        // a number keeps what was there, or is nought
        int numbers[3] = { 7, 7, 7 };
        ranges::uninitialized_value_construct(numbers);
        D_TEST_REQUIRE(numbers[2] == 0);

        const auto make = [&room]()
                          { ranges::uninitialized_default_construct(room); };
        const auto some = [&room]()
        {
            ranges::uninitialized_value_construct_n(room.begin(), 4);
        };
        D_TEST_REQUIRE(takes_back(make, 5));
        D_TEST_REQUIRE(takes_back(some, 4));

        return true;
    }

    bool
    tests_memory_of_others()
    {
        raw                  room;
        std::vector<counted> v;
        v.reserve(5u);
        for (int i = 0; i < 5; ++i)
        {
            v.emplace_back(i);
        }
        const auto copied = ranges::uninitialized_copy(v, room);
        D_TEST_REQUIRE(copied.in == v.end());
        D_TEST_REQUIRE(copied.out == room.end());
        D_TEST_REQUIRE((room.begin() + 3)->value == 3);
        D_TEST_REQUIRE(living == 10);
        ranges::destroy(room);

        // as far as the shorter one goes
        const auto moved = ranges::uninitialized_move(v.begin(),
                                                      v.end(),
                                                      room.begin(),
                                                      room.begin() + 3);
        D_TEST_REQUIRE(moved.in == (v.begin() + 3));
        D_TEST_REQUIRE(moved.out == (room.begin() + 3));
        D_TEST_REQUIRE( (v[2].value == -1) && (v[3].value == 3) );
        ranges::destroy_n(room.begin(), 3);
        const auto four = ranges::uninitialized_copy_n(v.begin(),
                                                       4,
                                                       room.begin(),
                                                       room.end());
        D_TEST_REQUIRE(four.out == (room.begin() + 4));
        ranges::destroy_n(room.begin(), 4);
        const auto two = ranges::uninitialized_move_n(v.begin() + 3,
                                                      2,
                                                      room.begin(),
                                                      room.end());
        D_TEST_REQUIRE( (two.in == v.end()) && (v[4].value == -1) );
        ranges::destroy_n(room.begin(), 2);

        const auto copy = [&]() { ranges::uninitialized_copy(v, room); };
        const auto move = [&]()
        {
            ranges::uninitialized_move_n(v.begin(), 5, room.begin(),
                                         room.end());
        };
        D_TEST_REQUIRE(takes_back(copy, 5));
        D_TEST_REQUIRE(takes_back(move, 5));

        return true;
    }

    bool
    tests_memory_of_a_value()
    {
        D_TEST_REQUIRE(living == 0);
        raw           room;
        const counted nine(9);
        D_TEST_REQUIRE(ranges::uninitialized_fill(room, nine) == room.end());
        D_TEST_REQUIRE((room.begin() + 4)->value == 9);
        ranges::destroy(room);
        ranges::uninitialized_fill_n(room.begin(), 2, nine);
        D_TEST_REQUIRE(living == 3);
        ranges::destroy_n(room.begin(), 2);
        const auto fill = [&]() { ranges::uninitialized_fill(room, nine); };
        D_TEST_REQUIRE(takes_back(fill, 5));

        // one alone
        counted* one = ranges::construct_at(room.begin(), 7);
        D_TEST_REQUIRE( (one == room.begin()) && (one->value == 7) );
        ranges::destroy_at(one);
        D_TEST_REQUIRE(living == 1);

        // places that are not next to one another
        std::list<int> l(3u, 1);
        ranges::uninitialized_fill(l, 4);
        D_TEST_REQUIRE(l.back() == 4);

        return true;
    }

    bool
    tests_memory_constant()
    {
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        constexpr auto lots = []()
        {
            std::allocator<int> memory;
            int* const          p = memory.allocate(4u);
            ranges::uninitialized_default_construct(p, p + 4);
            ranges::destroy(p, p + 4);
            ranges::uninitialized_fill(p, p + 4, 3);
            bool right = (p[3] == 3);
            ranges::destroy_n(p, 4);
            const int from[] = { 1, 2, 3, 4 };
            ranges::uninitialized_copy(from, from + 4, p, p + 4);
            right = ( (right) && (p[2] == 3) );
            ranges::destroy(p, p + 4);
            memory.deallocate(p, 4u);

            return right;
        };
        static_assert(lots(), "each of them in a constant expression");
        D_TEST_REQUIRE(lots());
    #endif

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_memory_of_nothing, "objects made of nothing"),
        D_TEST_CASE(tests_memory_of_others, "of another range's elements"),
        D_TEST_CASE(tests_memory_of_a_value, "of a value, and one alone"),
        D_TEST_CASE(tests_memory_constant, "in constant expressions")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "ranges_memory",
          "ranges' algorithms of raw memory",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ranges_memory",
        "ranges' algorithms of raw memory",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's ranges_memory",
                              modules,
                              1);
}

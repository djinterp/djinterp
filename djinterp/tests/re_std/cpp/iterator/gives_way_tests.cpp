/*******************************************************************************
* djinterp [re_std]                                          gives_way_tests.cpp
*
*   What std has too and is called without its namespace: swap, and begin, end
* and the rest of their family. A call may find both, and must take one: for
* what is re_std's, for what is std's, for a std::vector of what is re_std's,
* and for a type with a function of its own. Until 2026-12-25 most of these
* calls were ambiguous, and std's algorithms could not swap a re_std::complex.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/iterator/gives_way_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <algorithm>  // std::reverse, std::rotate, std::sort ...
#include <complex>    // std::complex, which has no swap of its own
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <iterator>   // std::begin, std::size ...
#include <string>     // std::string, which has one
#include <utility>    // std::swap, std::pair
#include <vector>     // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/complex/complex"  // without a swap too
#include "../../../../inc/re_std/cpp/iterator/range_access.hpp"  // tested here
#include "../../../../inc/re_std/cpp/utility/swap.hpp"           // and here
#include "../../../../inc/re_std/cpp/vector/vector"  // a container

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <initializer_list>  // std::initializer_list
    #include <type_traits>       // std::is_same, std::true_type
#endif

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    // re_std
    #include "../../../../inc/re_std/cpp/chrono/duration_typedefs.hpp"  // units
    #include "../../../../inc/re_std/cpp/span/span"  // span
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    // number
    //   type: what is re_std's, and has no swap of its own.
    typedef re_std::complex<double> number;

    // coin
    //   struct: what has a swap of its own, which can be told from others.
    struct coin
    {
        int side;
        int swaps;
    };

    void
    swap(
        coin& _left,
        coin& _right
    )
    {
        const int side = _left.side;

        _left.side  = _right.side;
        _right.side = side;
        ++_left.swaps;
        ++_right.swaps;

        return;
    }

    /**
     * @brief Swaps two, as generic code does that knows std alone.
     *
     * @param[in,out] _left   one.
     * @param[in,out] _right  the other.
     */
    template<typename Type>
    void
    swap_by_std(
        Type& _left,
        Type& _right
    )
    {
        using std::swap;

        swap(_left, _right);

        return;
    }

    /**
     * @brief Swaps two, as generic code does that knows re_std alone.
     *
     * @param[in,out] _left   one.
     * @param[in,out] _right  the other.
     */
    template<typename Type>
    void
    swap_by_re_std(
        Type& _left,
        Type& _right
    )
    {
        using re_std::swap;

        swap(_left, _right);

        return;
    }

    /*
    tests_gives_way_swap
      Two of a type, and two arrays of them, by each way of calling swap.
    */
    bool
    tests_gives_way_swap()
    {
        number               one(1.0, 2.0);
        number               two(3.0, 4.0);
        std::complex<double> three(5.0, 6.0);
        std::complex<double> four(7.0, 8.0);

        // re_std's
        swap_by_std(one, two);
        D_TEST_REQUIRE( (one.real() == 3.0) && (two.imag() == 2.0) );
        swap_by_re_std(one, two);
        D_TEST_REQUIRE( (one.real() == 1.0) && (two.imag() == 4.0) );
        swap(one, two);
        D_TEST_REQUIRE( (one.real() == 3.0) && (two.imag() == 2.0) );
        re_std::swap(one, two);
        D_TEST_REQUIRE( (one.real() == 1.0) && (two.imag() == 4.0) );

        // std's
        swap_by_std(three, four);
        D_TEST_REQUIRE( (three.real() == 7.0) && (four.imag() == 6.0) );
        swap_by_re_std(three, four);
        D_TEST_REQUIRE( (three.real() == 5.0) && (four.imag() == 8.0) );
        re_std::swap(three, four);
        D_TEST_REQUIRE( (three.real() == 7.0) && (four.imag() == 6.0) );

        // arrays
        number some[2]   = { one, two };
        number others[2] = { two, two };

        swap_by_std(some, others);
        D_TEST_REQUIRE( (some[0].real() == 3.0) && (others[0].real() == 1.0) );
        swap_by_re_std(some, others);
        D_TEST_REQUIRE( (some[0].real() == 1.0) && (others[0].real() == 3.0) );

        // those with a swap of their own
        std::string text("one");
        std::string other("other");
        coin        left  = { 1, 0 };
        coin        right = { 2, 0 };

        swap_by_re_std(text, other);
        D_TEST_REQUIRE( (text == "other") && (other == "one") );
        swap_by_std(left, right);
        swap_by_re_std(left, right);
        D_TEST_REQUIRE( (left.side == 1) && (left.swaps == 2) );

        // and those of no namespace
        int left_int  = 1;
        int right_int = 2;

        swap_by_re_std(left_int, right_int);
        D_TEST_REQUIRE( (left_int == 2) && (right_int == 1) );

        return true;
    }

    // is_less
    //   function: an order for numbers, which have none.
    bool is_less(
        const number& _left,
        const number& _right
    )
    {
        return (_left.real() < _right.real());
    }

    /*
    tests_gives_way_algorithms
      std's algorithms call swap without a namespace, for elements of any type.
    */
    bool
    tests_gives_way_algorithms()
    {
        std::vector<number> list;

        for (int i = 0; i < 20; ++i)
        {
            list.push_back(number((i * 7) % 20, 1.0));
        }

        std::sort(list.begin(), list.end(), is_less);
        D_TEST_REQUIRE( (list[0].real() == 0.0) && (list[19].real() == 19.0) );
        std::reverse(list.begin(), list.end());
        D_TEST_REQUIRE( (list[0].real() == 19.0) && (list[1].real() == 18.0) );
        std::rotate(list.begin(), list.begin() + 1, list.end());
        D_TEST_REQUIRE( (list[0].real() == 18.0) && (list[19].real() == 19.0) );
        std::iter_swap(list.begin(), list.begin() + 19);
        D_TEST_REQUIRE( (list[0].real() == 19.0) && (list[19].real() == 18.0) );
        std::swap_ranges(list.begin(), list.begin() + 5, list.begin() + 5);
        D_TEST_REQUIRE( (list[5].real() == 19.0) && (list[0].real() == 13.0) );

        std::pair<number, int> one(number(1.0), 1);
        std::pair<number, int> two(number(2.0), 2);

        swap_by_std(one, two);
        D_TEST_REQUIRE( (one.first.real() == 2.0) && (two.second == 1) );

        return true;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Finds the start of a range, as generic code does that knows std
     *        alone.
     *
     * @param[in,out] _range  the range.
     * @return its start.
     */
    template<typename Range>
    auto
    start_by_std(
        Range& _range
    ) -> decltype(re_std::begin(_range))
    {
        using std::begin;

        return begin(_range);
    }

    /**
     * @brief Finds the start of a range, as generic code does that knows re_std
     *        alone.
     *
     * @param[in,out] _range  the range.
     * @return its start.
     */
    template<typename Range>
    auto
    start_by_re_std(
        Range& _range
    ) -> decltype(std::begin(_range))
    {
        using re_std::begin;

        return begin(_range);
    }

    /**
     * @brief Finds the start of a range by what its type brings with it.
     *
     * @param[in,out] _range  the range.
     * @return its start.
     */
    template<typename Range>
    auto
    start_by_type(
        Range& _range
    ) -> decltype(std::begin(_range))
    {
        return begin(_range);
    }

    // is_at
    //   function: whether every way there is to call begin gives the start.
    template<typename Range,
             typename Type>
    bool is_at(
        Range& _range,
        Type*  _start
    )
    {
        using std::begin;
        using re_std::begin;

        return ( (&*start_by_std(_range) == _start)     &&
                 (&*start_by_re_std(_range) == _start)  &&
                 (&*start_by_type(_range) == _start)    &&
                 (&*re_std::begin(_range) == _start)    &&
                 (&*re_std::cbegin(_range) == _start)   &&
                 (&*begin(_range) == _start)            &&
                 (re_std::end(_range) != re_std::begin(_range)) );
    }

    // heir
    //   struct: a class made of a container.
    struct heir
        : re_std::vector<int>
    {};

    // shelf
    //   struct: what has a begin of its own that is no member; it leaves the
    // first out, so that it can be told from others.
    struct shelf
    {
        int books[3];
    };

    int*
    begin(
        shelf& _shelf
    )
    {
        return _shelf.books + 1;
    }

    /*
    tests_gives_way_begin
      The start of containers, of arrays and of lists in braces, by each way of
    calling begin.
    */
    bool
    tests_gives_way_begin()
    {
        re_std::vector<int>           own(3, 7);
        const re_std::vector<int>     fixed(3, 7);
        std::vector<number>           theirs(3);
        const std::vector<number>     theirs_fixed(3);
        number                        array[3];
        std::initializer_list<number> braces = { 1.0, 2.0 };
        heir                          child;
        shelf                         books  = { { 1, 2, 3 } };

        child.push_back(4);
        D_TEST_REQUIRE(is_at(own, own.data()));
        D_TEST_REQUIRE(is_at(fixed, fixed.data()));
        D_TEST_REQUIRE(is_at(theirs, theirs.data()));
        D_TEST_REQUIRE(is_at(theirs_fixed, theirs_fixed.data()));
        D_TEST_REQUIRE(is_at(array, array + 0));
        D_TEST_REQUIRE(is_at(braces, braces.begin()));
        D_TEST_REQUIRE(is_at(child, child.data()));

        // what is neither's
        int numbers[3] = { 1, 2, 3 };

        D_TEST_REQUIRE(start_by_re_std(numbers) == numbers);
        D_TEST_REQUIRE(start_by_std(numbers) == numbers);

        // one's own comes before both
        {
            using std::begin;
            using re_std::begin;

            D_TEST_REQUIRE(*begin(books) == 2);
        }

        // and a list that is nothing but braces, until the end of the line
        D_TEST_REQUIRE(*re_std::begin({ 4, 5 }) == 4);
        D_TEST_REQUIRE(*(re_std::end({ 4, 5 }) - 1) == 5);

        return true;
    }

    /*
    tests_gives_way_family
      The others of the family, with their namespace and without.
    */
    bool
    tests_gives_way_family()
    {
        re_std::vector<int>        own    = { 1, 2, 3 };
        std::vector<number>        theirs = { 1.0, 2.0 };
        int                        array[] = { 4, 5, 6 };
        std::initializer_list<int> braces  = { 7, 8 };

        D_TEST_REQUIRE( (re_std::size(own) == 3)     &&
                        (re_std::size(theirs) == 2)  &&
                        (re_std::size(array) == 3)   &&
                        (re_std::ssize(own) == 3)    &&
                        (re_std::ssize(array) == 3)  &&
                        (re_std::ssize(theirs) - 3 == -1) );
        D_TEST_REQUIRE( (!re_std::empty(own))     &&
                        (!re_std::empty(array))   &&
                        (!re_std::empty(braces))  &&
                        (re_std::empty(re_std::vector<int>())) );
        D_TEST_REQUIRE( (re_std::data(own) == &own[0])        &&
                        (re_std::data(theirs) == &theirs[0])  &&
                        (re_std::data(array) == array)        &&
                        (re_std::data(braces) == braces.begin()) );
        D_TEST_REQUIRE( (*re_std::rbegin(own) == 3)      &&
                        (*re_std::crbegin(own) == 3)     &&
                        (*re_std::rbegin(array) == 6)    &&
                        (*re_std::rbegin(braces) == 8)   &&
                        (*(re_std::rend(own) - 1) == 1)  &&
                        (*(re_std::crend(array) - 1) == 4) );
        D_TEST_REQUIRE( (re_std::cend(own) == own.end())       &&
                        (re_std::cend(array) == array + 3)     &&
                        (re_std::end(braces) == braces.end())  &&
                        (re_std::end(theirs) == theirs.end()) );

    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        {
            using std::cbegin;
            using std::cend;
            using std::crbegin;
            using std::data;
            using std::empty;
            using std::rbegin;
            using std::rend;
            using std::size;

            D_TEST_REQUIRE( (size(own) == 3) && (size(theirs) == 2) );
            D_TEST_REQUIRE( (!empty(own)) && (!empty(theirs)) );
            D_TEST_REQUIRE( (data(own) == own.data()) &&
                            (data(theirs) == theirs.data()) );
            D_TEST_REQUIRE( (cbegin(own) == own.begin())        &&
                            (cend(own) == own.end())            &&
                            (cbegin(theirs) == theirs.begin())  &&
                            (*rbegin(own) == 3)                 &&
                            (*crbegin(own) == 3)                &&
                            (rend(own) - rbegin(own) == 3) );
        }

        {
            using re_std::data;
            using re_std::empty;
            using re_std::rbegin;
            using re_std::size;

            D_TEST_REQUIRE( (size(theirs) == 2) && (!empty(theirs)) );
            D_TEST_REQUIRE( (data(theirs) == theirs.data()) &&
                            (rbegin(theirs)->real() == 2.0) );
        }

        // by the type alone
        D_TEST_REQUIRE( (size(own) == 3)              &&
                        (size(theirs) == 2)           &&
                        (data(theirs) == &theirs[0])  &&
                        (!empty(own)) );
    #endif

        return true;
    }

    // takes_more
    //   trait: whether begin takes a second argument: not here.
    template<typename Range,
             typename Void = void>
    struct takes_more
        : std::false_type
    {};

    // takes_more<Range, void>
    //   trait: it does, if this is well-formed.
    template<typename Range>
    struct takes_more
    <
        Range,
        typename std::conditional
        <
            true,
            void,
            decltype(re_std::begin(std::declval<Range&>(), 1))
        >::type
    >
        : std::true_type
    {};

    // tiny
    //   struct: what counts in less than an int.
    struct tiny
    {
        constexpr unsigned char size() const
        {
            return 200;
        }
    };

    constexpr int FIXED[4] = { 1, 2, 3, 4 };

    static_assert(!takes_more<re_std::vector<int> >::value,
                  "nothing more than it has names for");
    static_assert(re_std::size(FIXED) == 4,
                  "in a constant expression");
    static_assert( (*re_std::begin(FIXED) == 1) &&
                   (re_std::cend(FIXED) - re_std::cbegin(FIXED) == 4),
                  "an array's ends too");
    static_assert(re_std::ssize(tiny()) == 200,
                  "in a type that holds it");
    static_assert(std::is_same<decltype(re_std::ssize(FIXED)),
                               std::ptrdiff_t>::value,
                  "and one with a sign");

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    static_assert( (std::is_swappable_v<number>)                   &&
                   (std::is_swappable_v<re_std::span<int> >)       &&
                   (std::is_swappable_v<re_std::chrono::seconds>)  &&
                   (std::is_swappable_v<number[3]>),
                  "std knows that they can be swapped");
    static_assert( (re_std::is_swappable_v<std::complex<double> >)  &&
                   (re_std::is_swappable_v<re_std::span<std::string> >),
                  "and re_std of its");
    static_assert(!std::is_swappable_v<const number>,
                  "but none that cannot");

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec SWAPS[] =
    {
        D_TEST_CASE(tests_gives_way_swap, "swap, by every call"),
        D_TEST_CASE(tests_gives_way_algorithms, "std's algorithms")
    };
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static const struct dj_test_case_spec FAMILY[] =
        {
            D_TEST_CASE(tests_gives_way_begin, "begin, by every call"),
            D_TEST_CASE(tests_gives_way_family, "the rest of the family")
        };
    #endif
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "swap",
          "what two values are exchanged by",
          SWAPS,
          sizeof(SWAPS) / sizeof(SWAPS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL }
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        ,
        { "range access",
          "begin, end, size and the like",
          FAMILY,
          sizeof(FAMILY) / sizeof(FAMILY[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL }
    #endif
    };
    static const struct dj_test_module_spec MODULE =
    {
        "gives_way",
        "calls that find std's function and re_std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's functions beside std's",
                              modules,
                              1);
}

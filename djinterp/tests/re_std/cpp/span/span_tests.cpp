/*******************************************************************************
* djinterp [re_std]                                               span_tests.cpp
*
*   re_std's span: what it is made of, a pointer or an iterator with a count or
* an end, an array, a container of re_std's, of std's and of a program's own,
* and another span, and what it is not made of; its elements, its parts and its
* iterators; that it is a view, whose iterators outlive it; and that it is a
* pointer alone where its type says how many elements there are.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/span/span_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <list>         // std::list
#include <string>       // std::string
#include <type_traits>  // std::is_constructible, is_convertible
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/array/array_umbrella"  // re_std::array
#include "../../../../inc/re_std/cpp/deque/deque"           // no span's
#include "../../../../inc/re_std/cpp/ranges/ranges"         // the views
#include "../../../../inc/re_std/cpp/span/span"             // tested here
#include "../../../../inc/re_std/cpp/string/string"         // a container
#include "../../../../inc/re_std/cpp/vector/vector"         // another

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <stdexcept>  // std::out_of_range
#endif


NS_DJINTERP
NS_TESTING

namespace
{
    using re_std::span;

    // makes
    //   constant: whether a type is made of another as one passes an argument.
    template<typename From,
             typename To>
    struct makes
        : std::is_convertible<From, To>
    {};

    // sum_of
    //   function: the elements of a span, one after another as digits.
    int
    sum_of(
        span<const int> _numbers
    )
    {
        int out = 0;
        for (int x : _numbers)
        {
            out = out * 10 + x;
        }

        return out;
    }

    // four
    //   fixture: a container of a program's own, whose elements lie side by
    // side.
    struct four
    {
        int elements[4];

        int*
        begin()
        {
            return elements;
        }

        int*
        end()
        {
            return elements + 4;
        }

        const int*
        begin() const
        {
            return elements;
        }

        const int*
        end() const
        {
            return elements + 4;
        }
    };

    // family
    //   fixture: a class that sees more of itself, before its end is reached.
    struct family
    {
        int                age;
        span<const family> children;
    };

    /*
    tests_span_made
      Of what one is made.
    */
    bool
    tests_span_made()
    {
        int                      a[]  = { 1, 2, 3 };
        const re_std::array<int, 3> b = {{ 4, 5, 6 }};
        std::vector<int>         v(a, a + 3);
        const re_std::vector<int> w(a, a + 2);
        four                     f    = { { 7, 8, 9, 1 } };

        D_TEST_REQUIRE(sum_of(a) == 123);
        D_TEST_REQUIRE(sum_of(b) == 456);
        D_TEST_REQUIRE(sum_of(v) == 123);
        D_TEST_REQUIRE(sum_of(w) == 12);
        D_TEST_REQUIRE(sum_of(f) == 7891);
        D_TEST_REQUIRE(sum_of({ a, 2 }) == 12);
        D_TEST_REQUIRE(sum_of({ a + 1, a + 3 }) == 23);
        D_TEST_REQUIRE(sum_of(span<int>(a)) == 123);
        D_TEST_REQUIRE(sum_of(span<int, 3>(a)) == 123);

        // read only, one that is gone after the call will do
        D_TEST_REQUIRE(sum_of(std::vector<int>(3, 2)) == 222);
        D_TEST_REQUIRE(sum_of(a | re_std::views::drop(1)
                                | re_std::views::as_const) == 23);

        // of none
        D_TEST_REQUIRE(span<int>().empty());
        D_TEST_REQUIRE(span<int>().data() == nullptr);
        D_TEST_REQUIRE((span<int, 0>().empty()));

        // written through
        span<int> seen(v);
        seen[1]      = 7;
        seen.front() = 0;
        seen.back()  = 9;
        D_TEST_REQUIRE((v[0] == 0) && (v[1] == 7) && (v[2] == 9));

        return true;
    }

    /*
    tests_span_refused
      Of what one is not made, or only by name.
    */
    bool
    tests_span_refused()
    {
        // no room for an answer, elements that lie apart, letters for numbers
        D_TEST_REQUIRE((!makes<std::vector<int>, span<int> >::value));
        D_TEST_REQUIRE((!makes<std::list<int>&, span<int> >::value));
        D_TEST_REQUIRE((!makes<re_std::deque<int>&, span<int> >::value));
        D_TEST_REQUIRE((!makes<std::string&, span<int> >::value));
        D_TEST_REQUIRE((!makes<std::vector<bool>&, span<bool> >::value));

        // const is added, and not taken away
        D_TEST_REQUIRE((!makes<const std::vector<int>&, span<int> >::value));
        D_TEST_REQUIRE((!makes<span<const int>, span<int> >::value));
        D_TEST_REQUIRE((makes<span<int>, span<const int> >::value));

        // nor is an array of what derives from another one of that
        struct one
        {
            int number;
        };
        struct other
            : one
        {};
        D_TEST_REQUIRE((!makes<span<other>, span<one> >::value));
        D_TEST_REQUIRE((!makes<other(&)[2], span<one> >::value));

        // how many there are is told by name where the type is to say it
        D_TEST_REQUIRE((!makes<span<int>, span<int, 3> >::value));
        D_TEST_REQUIRE((std::is_constructible<span<int, 3>,
                                              span<int> >::value));
        D_TEST_REQUIRE((!makes<std::vector<int>&, span<int, 3> >::value));
        D_TEST_REQUIRE((std::is_constructible<span<int, 3>,
                                              std::vector<int>&>::value));
        D_TEST_REQUIRE((makes<span<int, 3>, span<int> >::value));
        D_TEST_REQUIRE((!std::is_constructible<span<int, 3>,
                                               span<int, 2> >::value));
        D_TEST_REQUIRE((!std::is_constructible<span<int, 3>,
                                               int(&)[2]>::value));
        D_TEST_REQUIRE((!std::is_default_constructible<span<int, 3> >::value));

        return true;
    }

    /*
    tests_span_parts
      The first ones, the last ones, and some between.
    */
    bool
    tests_span_parts()
    {
        int             a[] = { 1, 2, 3, 4, 5 };
        const span<int> all(a);
        const auto      fixed = span<int, 5>(a);

        D_TEST_REQUIRE(sum_of(all.first(2)) == 12);
        D_TEST_REQUIRE(sum_of(all.last(2)) == 45);
        D_TEST_REQUIRE(sum_of(all.subspan(1)) == 2345);
        D_TEST_REQUIRE(sum_of(all.subspan(1, 3)) == 234);
        D_TEST_REQUIRE(sum_of(all.subspan(5)) == 0);
        D_TEST_REQUIRE(all.size_bytes() == (5u * sizeof(int)));

        // where the type says how many, so does that of a part
        D_TEST_REQUIRE((std::is_same<decltype(fixed.first<2>()),
                                     span<int, 2> >::value));
        D_TEST_REQUIRE((std::is_same<decltype(fixed.subspan<1>()),
                                     span<int, 4> >::value));
        D_TEST_REQUIRE((std::is_same<decltype(all.subspan<1>()),
                                     span<int> >::value));
        D_TEST_REQUIRE((std::is_same<decltype(all.subspan<1, 2>()),
                                     span<int, 2> >::value));
        D_TEST_REQUIRE(sum_of(fixed.last<3>()) == 345);
        D_TEST_REQUIRE(sum_of(fixed.subspan<1, 2>()) == 23);

        // the pointer alone
        D_TEST_REQUIRE(sizeof(fixed) == sizeof(int*));

        return true;
    }

    /*
    tests_span_walked
      Its iterators, there and back, to read and to write.
    */
    bool
    tests_span_walked()
    {
        int       a[] = { 1, 2, 3 };
        span<int> s(a);

        int back = 0;
        for (auto it = s.rbegin(); it != s.rend(); ++it)
        {
            back = back * 10 + *it;
            *it += 1;
        }
        D_TEST_REQUIRE(back == 321);
        D_TEST_REQUIRE(sum_of(s) == 234);

        int read = 0;
        for (auto it = s.cbegin(); it != s.cend(); ++it)
        {
            read = read * 10 + *it;
        }
        for (auto it = s.crbegin(); it != s.crend(); ++it)
        {
            read = read * 10 + *it;
        }
        D_TEST_REQUIRE(read == 234432);
        D_TEST_REQUIRE((std::is_same<decltype(*s.cbegin()),
                                     const int&>::value));
        D_TEST_REQUIRE((std::is_same<decltype(*s.crbegin()),
                                     const int&>::value));

        // a view, whose iterators outlive it
        D_TEST_REQUIRE((re_std::view<span<int> >::value));
        D_TEST_REQUIRE((re_std::borrowed_range<span<int> >::value));
        D_TEST_REQUIRE((re_std::contiguous_range<span<int> >::value));
        D_TEST_REQUIRE((std::is_same<decltype(re_std::views::all(s)),
                                     span<int> >::value));
        D_TEST_REQUIRE((std::is_same<decltype(s | re_std::views::take(2)),
                                     span<int> >::value));

        // of a class within itself
        const family young[] = { { 3, span<const family>() },
                                 { 5, span<const family>() } };
        const family old     = { 40, span<const family>(young) };
        D_TEST_REQUIRE(old.children[1].age == 5);
        D_TEST_REQUIRE(old.children[1].children.empty());

        return true;
    }

#if RE_STD_HAS_EXCEPTIONS

    /*
    tests_span_at
      An element that is there, and one that is not.
    */
    bool
    tests_span_at()
    {
        int             a[] = { 1, 2 };
        const span<int> s(a);

        D_TEST_REQUIRE(s.at(1) == 2);
        bool thrown = false;
        try
        {
            (void)s.at(2);
        }
        catch (const std::out_of_range&)
        {
            thrown = true;
        }
        D_TEST_REQUIRE(thrown);

        return true;
    }

#endif

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    /*
    tests_span_deduced
      What the name of the template alone makes of what it is given.
    */
    bool
    tests_span_deduced()
    {
        int                       a[] = { 1, 2, 3 };
        std::vector<int>          v(a, a + 3);
        const re_std::vector<int> w(a, a + 3);
        re_std::array<long, 2>    b = {{ 4, 5 }};

        span of_array(a);
        span of_vector(v);
        span of_const(w);
        span of_ends(a, a + 2);
        span of_count(a, 2);
        span of_known(a, re_std::integral_constant<std::size_t, 2>());
        span of_ours(b);
        static_assert(std::is_same_v<decltype(of_array), span<int, 3> >, "");
        static_assert(std::is_same_v<decltype(of_vector), span<int> >, "");
        static_assert(std::is_same_v<decltype(of_const), span<const int> >, "");
        static_assert(std::is_same_v<decltype(of_ends), span<int> >, "");
        static_assert(std::is_same_v<decltype(of_count), span<int> >, "");
        static_assert(std::is_same_v<decltype(of_known), span<int, 2> >, "");
        static_assert(std::is_same_v<decltype(of_ours), span<long, 2> >, "");
        D_TEST_REQUIRE(sum_of(of_known) == 12);
        D_TEST_REQUIRE(sum_of(of_const) == 123);

        // and its bytes
        D_TEST_REQUIRE(re_std::as_bytes(of_ours).size() == (2u * sizeof(long)));
        re_std::as_writable_bytes(of_array)[0] = std::byte(0);
        re_std::as_writable_bytes(of_array.first<1>())[sizeof(int) - 1u] =
            std::byte(0);
        D_TEST_REQUIRE(a[0] == 0);

        return true;
    }

    // of what is in a constant expression
    constexpr int numbers[] = { 1, 2, 3 };
    static_assert(span<const int>(numbers).size() == 3u, "how many");
    static_assert(span<const int>(numbers).last(1)[0] == 3, "the last");
    static_assert(*span<const int>(numbers).rbegin() == 3, "from behind");

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // namespace

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_span_made, "of what one is made"),
        D_TEST_CASE(tests_span_refused, "of what one is not"),
        D_TEST_CASE(tests_span_parts, "its parts"),
        D_TEST_CASE(tests_span_walked, "its iterators")
    #if RE_STD_HAS_EXCEPTIONS
        ,
        D_TEST_CASE(tests_span_at, "an element that is not there")
    #endif
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        ,
        D_TEST_CASE(tests_span_deduced, "by the name alone")
    #endif
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "span",
          "elements side by side",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "span",
        "elements side by side",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's span",
                              modules,
                              1);
}

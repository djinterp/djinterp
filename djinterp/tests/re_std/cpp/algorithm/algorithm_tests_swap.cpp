/*******************************************************************************
* djinterp [re_std]                                     algorithm_tests_swap.cpp
*
* re_std's way to exchange two values. For a type of namespace std that has no
* swap of its own, std's generic swap and re_std's are equally good, and a call
* that argument-dependent lookup gives both is none; and a type's own swap is
* used where it has one.
*
*
* requires:  C++98 <--> C++23
* path:      /tests/re_std/cpp/algorithm/algorithm_tests_swap.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#include "./algorithm_tests.hpp"  // corresponding header
// std
#include <complex>  // std::complex, a std type with no swap of its own
#include <string>   // std::string, one with
#include <utility>  // std::pair, std::make_pair
#include <vector>   // std::vector<bool>, whose elements are proxies
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <memory>       // std::unique_ptr, which only moves
    #include <type_traits>  // std::is_swappable, from C++17
#endif
// re_std
#include "../../../../inc/re_std/cpp/algorithm/iter_swap.hpp"
#include "../../../../inc/re_std/cpp/utility/pair.hpp"
#include "../../../../inc/re_std/cpp/utility/swap.hpp"
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include "../../../../inc/re_std/cpp/array/array.hpp"
    #include "../../../../inc/re_std/cpp/array/array_swap.hpp"
    #include "../../../../inc/re_std/cpp/expected/expected.hpp"
    #include "../../../../inc/re_std/cpp/optional/optional.hpp"
    #include "../../../../inc/re_std/cpp/tuple/tuple.hpp"
    #include "../../../../inc/re_std/cpp/tuple/tuple_get.hpp"
    #include "../../../../inc/re_std/cpp/tuple/tuple_swap.hpp"
    #include "../../../../inc/re_std/cpp/type_traits/is_nothrow_swappable.hpp"
    #include "../../../../inc/re_std/cpp/type_traits/is_swappable.hpp"
    #include "../../../../inc/re_std/cpp/type_traits/is_swappable_with.hpp"
    #include "../../../../inc/re_std/cpp/variant/variant.hpp"
    #include "../../../../inc/re_std/cpp/variant/variant_get.hpp"
#endif


NS_DJINTERP
NS_TESTING

// DOwnSwap
//   struct: a value with a swap of its own, which counts its calls.
struct DOwnSwap
{
    explicit
    DOwnSwap(
        int _value
    )
        : value(_value)
    {}

    int value;

    static int s_calls;
};

int DOwnSwap::s_calls = 0;

inline
void swap(
    DOwnSwap& _left,
    DOwnSwap& _right
)
{
    const int held = _left.value;

    _left.value  = _right.value;
    _right.value = held;
    ++DOwnSwap::s_calls;

    return;
}

namespace
{
    // exchanged
    //   function: true when iter_swap and swap_values each exchange two values.
    template<typename Type>
    bool
    exchanged(
        const Type& _first,
        const Type& _second
    )
    {
        Type both[2] = { _first, _second };

        re_std::iter_swap(both, both + 1);

        if ( (!(both[0] == _second)) ||
             (!(both[1] == _first)) )
        {
            return false;
        }

        re_std::internal::swap_values(both[0], both[1]);

        return ( (both[0] == _first) &&
                 (both[1] == _second) );
    }
}

/*
tests_swap_values
  Two values, by every way there is to exchange them.
  Tests the following:
  - a built-in type, a std type with a swap of its own, and std::complex and
    std::pair of one
  - a type with its own swap is exchanged by it, once
  - the proxies std::vector<bool> gives
  - arrays, and arrays of arrays, element by element
*/
bool
tests_swap_values()
{
    typedef std::complex<double> number_type;

    D_TEST_REQUIRE(exchanged(1, 2));
    D_TEST_REQUIRE(exchanged(std::string("one"), std::string("two")));
    D_TEST_REQUIRE(exchanged(number_type(1.0, 2.0), number_type(3.0, 4.0)));
    D_TEST_REQUIRE(exchanged(std::make_pair(1, number_type(1.0)),
                             std::make_pair(2, number_type(2.0))));

    DOwnSwap own[2] = { DOwnSwap(1), DOwnSwap(2) };

    DOwnSwap::s_calls = 0;
    re_std::iter_swap(own, own + 1);
    D_TEST_REQUIRE( (own[0].value == 2) &&
                    (DOwnSwap::s_calls == 1) );

    std::vector<bool> bits(3u, false);

    bits[0] = true;
    re_std::iter_swap(bits.begin(), bits.begin() + 2);
    D_TEST_REQUIRE( (!bits[0]) &&
                    (bits[2]) );

    int         grids[2][2][2] = { { { 1, 2 }, { 3, 4 } },
                                   { { 5, 6 }, { 7, 8 } } };
    std::string words[2][2]    = { { "a", "b" }, { "c", "d" } };

    re_std::iter_swap(grids, grids + 1);
    re_std::swap(words[0], words[1]);
    D_TEST_REQUIRE( (grids[0][1][1] == 8)  &&
                    (grids[1][0][0] == 1)  &&
                    (words[0][0] == "c")   &&
                    (words[1][1] == "b") );

    return true;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/*
tests_swap_members
  What each of re_std's types exchanges, from C++11.
  Tests the following:
  - a pair, a tuple, an array, an optional, an expected and a variant of a std
    type with no swap of its own
  - a tuple of references exchanges what they refer to
  - an array of what only moves
*/
bool
tests_swap_members()
{
    typedef std::complex<double> number_type;

    const number_type one(1.0);
    const number_type two(2.0);

    re_std::pair<number_type, int> pair_a(one, 1);
    re_std::pair<number_type, int> pair_b(two, 2);

    pair_a.swap(pair_b);
    D_TEST_REQUIRE( (pair_a.first == two) &&
                    (pair_b.second == 1) );

    re_std::tuple<number_type, std::string> tuple_a(one, "a");
    re_std::tuple<number_type, std::string> tuple_b(two, "b");

    swap(tuple_a, tuple_b);
    D_TEST_REQUIRE( (re_std::get<0>(tuple_a) == two) &&
                    (re_std::get<1>(tuple_b) == "a") );

    int                       n[4] = { 1, 2, 3, 4 };
    re_std::tuple<int&, int&> refers_a(n[0], n[1]);
    re_std::tuple<int&, int&> refers_b(n[2], n[3]);

    refers_a.swap(refers_b);
    D_TEST_REQUIRE( (n[0] == 3)  &&
                    (n[1] == 4)  &&
                    (n[2] == 1)  &&
                    (n[3] == 2) );

    re_std::array<std::unique_ptr<int>, 2> moves_a{};
    re_std::array<std::unique_ptr<int>, 2> moves_b{};

    moves_a[0].reset(new int(5));
    moves_a.swap(moves_b);
    D_TEST_REQUIRE( (!moves_a[0]) &&
                    (*moves_b[0] == 5) );

    re_std::optional<number_type> maybe_a(one);
    re_std::optional<number_type> maybe_b(two);
    re_std::optional<number_type> none;

    maybe_a.swap(maybe_b);
    maybe_b.swap(none);
    D_TEST_REQUIRE( (*maybe_a == two)       &&
                    (!maybe_b.has_value())  &&
                    (*none == one) );

    re_std::expected<number_type, std::string> result_a(one);
    re_std::expected<number_type, std::string> result_b(two);

    result_a.swap(result_b);
    D_TEST_REQUIRE(*result_a == two);

    re_std::variant<number_type, int> either_a(one);
    re_std::variant<number_type, int> either_b(two);

    either_a.swap(either_b);
    D_TEST_REQUIRE(re_std::get<0>(either_a) == two);

    return true;
}

namespace
{
    // DNoMove
    //   struct: neither moved nor copied, and with no swap.
    struct DNoMove
    {
        DNoMove(const DNoMove&) = delete;

        DNoMove& operator=(const DNoMove&) = delete;
    };

    // DMayThrow
    //   struct: moved by what may throw.
    struct DMayThrow
    {
        DMayThrow(DMayThrow&&)
        {}

        DMayThrow& operator=(DMayThrow&&)
        {
            return *this;
        }
    };

    // agrees
    //   function: true when re_std's two traits are what is said, and from
    // C++17 what std's are.
    template<typename Type>
    bool
    agrees(
        bool _swappable,
        bool _nothrow
    )
    {
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
        if ( (std::is_swappable<Type>::value != _swappable) ||
             (std::is_nothrow_swappable<Type>::value != _nothrow) )
        {
            return false;
        }
#endif

        return ( (re_std::is_swappable<Type>::value == _swappable) &&
                 (re_std::is_nothrow_swappable<Type>::value == _nothrow) );
    }
}

/*
tests_swap_traits
  What is_swappable and is_nothrow_swappable say, from C++11.
  Tests the following:
  - they say what std's do, from C++17, where std has them, and the same
    before it
  - of what cannot be moved, no; and so of an array of it
  - is_swappable_with, of two types and of two rvalues
*/
bool
tests_swap_traits()
{
    D_TEST_REQUIRE((agrees<int>(true, true)));
    D_TEST_REQUIRE((agrees<const int>(false, false)));
    D_TEST_REQUIRE((agrees<void>(false, false)));
    D_TEST_REQUIRE((agrees<int[3][2]>(true, true)));
    D_TEST_REQUIRE((agrees<std::string>(true, true)));
    D_TEST_REQUIRE((agrees<std::string[2]>(true, true)));
    D_TEST_REQUIRE((agrees<std::complex<double> >(true, true)));
    D_TEST_REQUIRE((agrees<std::unique_ptr<int> >(true, true)));
    D_TEST_REQUIRE((agrees<DOwnSwap>(true, false)));
    D_TEST_REQUIRE((agrees<DOwnSwap[2]>(true, false)));
    D_TEST_REQUIRE((agrees<DNoMove>(false, false)));
    D_TEST_REQUIRE((agrees<DNoMove[2]>(false, false)));
    D_TEST_REQUIRE((agrees<DMayThrow>(true, false)));
    D_TEST_REQUIRE( (re_std::is_swappable_with<int&, int&>::value)    &&
                    (!re_std::is_swappable_with<int&, long&>::value)  &&
                    (!re_std::is_swappable_with<int, int>::value) );

    return true;
}
#else
/*
tests_swap_members
  Skipped below C++11, where re_std has pair alone of these types.
*/
bool
tests_swap_members()
{
    D_TEST_SKIP("the types are from C++11");
}

/*
tests_swap_traits
  Skipped below C++11, where re_std has no is_swappable.
*/
bool
tests_swap_traits()
{
    D_TEST_SKIP("the traits are from C++11");
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // testing
NS_END  // djinterp

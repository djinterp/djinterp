/*******************************************************************************
* djinterp [re_std]                                            numbers_tests.cpp
*
*   re_std's numbers against std's, over random values and the ends of each type:
* <numeric> and <bit>, the integer comparisons, saturation, <limits>, <ratio>
* and <chrono>; and a span over what it can view.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/re_std/cpp/numbers/numbers_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <bit>          // std::popcount
#include <chrono>       // std::chrono
#include <cmath>        // std::ldexp
#include <functional>   // std::minus
#include <limits>       // std::numeric_limits
#include <numeric>      // std::midpoint, std::gcd
#include <random>       // std::mt19937_64
#include <ratio>        // std::ratio
#include <string>       // std::string
#include <type_traits>  // std::make_unsigned_t
#include <utility>      // std::cmp_less
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/bit/bit"
#include "../../../../inc/re_std/cpp/chrono/chrono"
#include "../../../../inc/re_std/cpp/limits/limits"
#include "../../../../inc/re_std/cpp/numeric/numeric.hpp"
#include "../../../../inc/re_std/cpp/ratio/ratio"
#include "../../../../inc/re_std/cpp/span/span"
#include "../../../../inc/re_std/cpp/utility/cmp.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
    using generator = std::mt19937_64;

    // some
    //   function: a value of the type: any, a small one, or one of its ends.
    template<typename Type>
    Type some(
        generator& _random
    )
    {
        switch (_random() % 6u)
        {
            case 0u: { return std::numeric_limits<Type>::min(); }
            case 1u: { return std::numeric_limits<Type>::max(); }
            case 2u: { return static_cast<Type>(_random() % 5u); }
            case 3u: { return static_cast<Type>(0u - (_random() % 5u)); }
            default: { return static_cast<Type>(_random()); }
        }
    }

    // clamped
    //   function: the nearest value of Type, worked out in a wider one.
    template<typename Type,
             typename Wide>
    Type clamped(
        Wide _value
    )
    {
        const Wide low  = std::numeric_limits<Type>::min();
        const Wide high = std::numeric_limits<Type>::max();

        return static_cast<Type>((_value < low)    ? low
                                 : (_value > high) ? high
                                                   : _value);
    }

    template<typename Type>
    bool integers_agree(
        generator& _random
    )
    {
        using bits = std::make_unsigned_t<Type>;

        const Type a = some<Type>(_random);
        const Type b = some<Type>(_random);
        const bits u = static_cast<bits>(a);
        const int  s = static_cast<int>(_random() % 200u) - 100;
        const bool least = ( (std::is_signed_v<Type>) &&
                             ( (a == std::numeric_limits<Type>::min()) ||
                               (b == std::numeric_limits<Type>::min()) ) );

        return ( (re_std::midpoint(a, b) == std::midpoint(a, b))        &&
                 ( (least) || (re_std::gcd(a, b) == std::gcd(a, b)) )   &&
                 (re_std::popcount(u) == std::popcount(u))              &&
                 (re_std::countl_zero(u) == std::countl_zero(u))        &&
                 (re_std::countr_zero(u) == std::countr_zero(u))        &&
                 (re_std::countl_one(u) == std::countl_one(u))          &&
                 (re_std::countr_one(u) == std::countr_one(u))          &&
                 (re_std::bit_width(u) == std::bit_width(u))            &&
                 (re_std::bit_floor(u) == std::bit_floor(u))            &&
                 (re_std::has_single_bit(u) == std::has_single_bit(u))  &&
                 (re_std::rotl(u, s) == std::rotl(u, s))                &&
                 (re_std::rotr(u, s) == std::rotr(u, s)) );
    }

    // for a type half as wide as the widest, whose results fit in that
    template<typename Type>
    bool saturation_agrees(
        generator& _random
    )
    {
        const Type      a = some<Type>(_random);
        const Type      b = some<Type>(_random);
        const long long x = a;
        const long long y = b;

        return ( (re_std::add_sat(a, b) == clamped<Type>(x + y))      &&
                 (re_std::sub_sat(a, b) == clamped<Type>(x - y))      &&
                 (re_std::mul_sat(a, b) == clamped<Type>(x * y))      &&
                 ( (b == 0) ||
                   (re_std::div_sat(a, b) == clamped<Type>(x / y)) )  &&
                 (re_std::saturate_cast<signed char>(a) ==
                  clamped<signed char>(x)) );
    }

    template<typename Left,
             typename Right>
    bool comparisons_agree(
        generator& _random
    )
    {
        const Left  a = some<Left>(_random);
        const Right b = some<Right>(_random);

        return ( (re_std::cmp_equal(a, b) == std::cmp_equal(a, b))  &&
                 (re_std::cmp_less(a, b) == std::cmp_less(a, b))    &&
                 (re_std::cmp_greater_equal(a, b) ==
                  std::cmp_greater_equal(a, b))                     &&
                 (re_std::in_range<Right>(a) == std::in_range<Right>(a)) );
    }

    bool tests_numbers_integers()
    {
        generator random(2032u);
        for (int round = 0; round < 4000; ++round)
        {
            D_TEST_REQUIRE(integers_agree<signed char>(random));
            D_TEST_REQUIRE(integers_agree<unsigned short>(random));
            D_TEST_REQUIRE(integers_agree<int>(random));
            D_TEST_REQUIRE(integers_agree<unsigned>(random));
            D_TEST_REQUIRE(integers_agree<long long>(random));
            D_TEST_REQUIRE(integers_agree<unsigned long long>(random));
            D_TEST_REQUIRE(saturation_agrees<signed char>(random));
            D_TEST_REQUIRE(saturation_agrees<unsigned short>(random));
            D_TEST_REQUIRE(saturation_agrees<int>(random));
            D_TEST_REQUIRE((comparisons_agree<int, unsigned>(random)));
            D_TEST_REQUIRE((comparisons_agree<unsigned char,
                                              long long>(random)));
            D_TEST_REQUIRE((comparisons_agree<unsigned long long,
                                              short>(random)));
        }

        return true;
    }

    template<typename Type>
    bool halves_agree(
        generator& _random
    )
    {
        const auto any = [&_random]
        {
            using limits = std::numeric_limits<Type>;
            const Type ends[] = { Type(0), limits::max(), limits::lowest(),
                                  limits::min(), limits::denorm_min(),
                                  Type(1) };
            const int  power  = static_cast<int>(_random() % 120u) - 60;
            const Type value  = static_cast<Type>(
                std::ldexp(static_cast<double>(_random() % 9999u), power));

            return ((_random() % 3u) == 0u) ? ends[_random() % 6u]
                   : ((_random() % 2u) == 0u) ? value
                                              : -value;
        };
        const Type a = any();
        const Type b = any();

        return re_std::midpoint(a, b) == std::midpoint(a, b);
    }

    template<typename Type>
    bool limits_agree()
    {
        using ours   = re_std::numeric_limits<Type>;
        using theirs = std::numeric_limits<Type>;

        return ( (ours::digits == theirs::digits)              &&
                 (ours::digits10 == theirs::digits10)          &&
                 (ours::max_digits10 == theirs::max_digits10)  &&
                 (ours::is_signed == theirs::is_signed)        &&
                 (ours::is_integer == theirs::is_integer)      &&
                 (ours::is_modulo == theirs::is_modulo)        &&
                 (ours::max_exponent == theirs::max_exponent)  &&
                 (ours::min_exponent == theirs::min_exponent)  &&
                 (ours::min() == theirs::min())                &&
                 (ours::max() == theirs::max())                &&
                 (ours::lowest() == theirs::lowest())          &&
                 (ours::epsilon() == theirs::epsilon())        &&
                 (ours::infinity() == theirs::infinity())      &&
                 (ours::denorm_min() == theirs::denorm_min()) );
    }

    bool tests_numbers_floating()
    {
        generator random(2033u);
        for (int round = 0; round < 4000; ++round)
        {
            D_TEST_REQUIRE(halves_agree<float>(random));
            D_TEST_REQUIRE(halves_agree<double>(random));
            D_TEST_REQUIRE(halves_agree<long double>(random));
        }
        D_TEST_REQUIRE(limits_agree<bool>());
        D_TEST_REQUIRE(limits_agree<char>());
        D_TEST_REQUIRE(limits_agree<wchar_t>());
        D_TEST_REQUIRE(limits_agree<int>());
        D_TEST_REQUIRE(limits_agree<unsigned long long>());
        D_TEST_REQUIRE(limits_agree<float>());
        D_TEST_REQUIRE(limits_agree<double>());
        D_TEST_REQUIRE(limits_agree<long double>());

        return true;
    }

    // writes_alike
    //   function: whether two folds write the same, beside their source and
    // over it.
    template<typename Ours,
             typename Theirs>
    bool writes_alike(
        const std::vector<int>& _values,
        const Ours&             _ours,
        const Theirs&           _theirs
    )
    {
        const auto       first = _values.begin();
        const auto       last  = _values.end();
        std::vector<int> wanted(_values.size());
        std::vector<int> written(_values.size());
        std::vector<int> over = _values;
        const auto       length =
            _theirs(first, last, wanted.begin()) - wanted.begin();

        return ( ((_ours(first, last, written.begin()) -
                   written.begin()) == length)  &&
                 (written == wanted)            &&
                 ((_ours(over.begin(), over.end(), over.begin()) -
                   over.begin()) == length)     &&
                 (over == wanted) );
    }

    #define D_WRITES_ALIKE(fold, ...)                                         \
        writes_alike(                                                         \
            v,                                                                \
            [&](auto _f, auto _l, auto _o)                                    \
            { return re_std::fold(_f, _l, _o __VA_OPT__(,) __VA_ARGS__); },   \
            [&](auto _f, auto _l, auto _o)                                    \
            { return std::fold(_f, _l, _o __VA_OPT__(,) __VA_ARGS__); })

    bool tests_numbers_folds()
    {
        generator    random(2034u);
        const auto   less   = std::minus<int>();
        const auto   sum    = std::plus<int>();
        const auto   square = [](int _x) { return _x * _x; };
        for (int round = 0; round < 500; ++round)
        {
            std::vector<int> v(random() % 12u);
            for (int& value : v)
            {
                value = static_cast<int>(random() % 9u) - 4;
            }
            const auto f = v.begin();
            const auto l = v.end();

            D_TEST_REQUIRE(re_std::accumulate(f, l, 3, less) ==
                           std::accumulate(f, l, 3, less));
            D_TEST_REQUIRE(re_std::reduce(f, l) == std::reduce(f, l));
            D_TEST_REQUIRE(re_std::inner_product(f, l, f, 1) ==
                           std::inner_product(f, l, f, 1));
            D_TEST_REQUIRE(re_std::transform_reduce(f, l, 1, sum, square) ==
                           std::transform_reduce(f, l, 1, sum, square));
            D_TEST_REQUIRE(D_WRITES_ALIKE(partial_sum));
            D_TEST_REQUIRE(D_WRITES_ALIKE(partial_sum, less));
            D_TEST_REQUIRE(D_WRITES_ALIKE(adjacent_difference));
            D_TEST_REQUIRE(D_WRITES_ALIKE(adjacent_difference, sum));
            D_TEST_REQUIRE(D_WRITES_ALIKE(inclusive_scan));
            D_TEST_REQUIRE(D_WRITES_ALIKE(inclusive_scan, sum, 5));
            D_TEST_REQUIRE(D_WRITES_ALIKE(exclusive_scan, 5));
            D_TEST_REQUIRE(D_WRITES_ALIKE(exclusive_scan, 5, sum));
            D_TEST_REQUIRE(D_WRITES_ALIKE(transform_inclusive_scan, sum,
                                          square));
            D_TEST_REQUIRE(D_WRITES_ALIKE(transform_exclusive_scan, 2, sum,
                                          square));
        }

        return true;
    }

    bool tests_numbers_durations()
    {
        namespace ours   = re_std::chrono;
        namespace theirs = std::chrono;

        generator random(2035u);
        for (int round = 0; round < 4000; ++round)
        {
            const long a = static_cast<long>(random() % 2000000u) - 1000000;
            const long b = static_cast<long>(random() % 5000u) + 1;
            // as often as not half way between two seconds
            const long c = ((random() % 2u) == 0u) ? a
                                                   : (a / 1000) * 1000 + 500;
            const ours::milliseconds   x(c);
            const theirs::milliseconds y(c);
            const ours::seconds        s(b);
            const theirs::seconds      t(b);

            D_TEST_REQUIRE((x + s).count() == (y + t).count());
            D_TEST_REQUIRE((x % s).count() == (y % t).count());
            D_TEST_REQUIRE((x / s) == (y / t));
            D_TEST_REQUIRE((x < s) == (y < t));
            D_TEST_REQUIRE(ours::duration_cast<ours::minutes>(x).count() ==
                           theirs::duration_cast<theirs::minutes>(y).count());
            D_TEST_REQUIRE(ours::floor<ours::seconds>(x).count() ==
                           theirs::floor<theirs::seconds>(y).count());
            D_TEST_REQUIRE(ours::ceil<ours::seconds>(x).count() ==
                           theirs::ceil<theirs::seconds>(y).count());
            D_TEST_REQUIRE(ours::round<ours::seconds>(x).count() ==
                           theirs::round<theirs::seconds>(y).count());
            D_TEST_REQUIRE(ours::abs(x).count() == theirs::abs(y).count());
        }

        const auto before = ours::steady_clock::now();
        D_TEST_REQUIRE(before <= ours::steady_clock::now());

        using ours_third   = re_std::ratio_add<re_std::ratio<1, 6>,
                                               re_std::ratio<-3, 10> >;
        using theirs_third = std::ratio_add<std::ratio<1, 6>,
                                            std::ratio<-3, 10> >;
        D_TEST_REQUIRE(ours_third::num == theirs_third::num);
        D_TEST_REQUIRE(ours_third::den == theirs_third::den);

        return true;
    }

    int total(
        re_std::span<const int> _values
    )
    {
        return re_std::accumulate(_values.begin(), _values.end(), 0);
    }

    bool tests_numbers_span()
    {
        std::vector<int>       v = { 1, 2, 3, 4, 5 };
        const std::vector<int> w = { 6, 7 };
        re_std::span<int>      all(v);
        re_std::array<int, 2>  held = {{ 8, 9 }};

        // what it can view, and what it cannot
        D_TEST_REQUIRE(total(v) == 15);
        D_TEST_REQUIRE(total(w) == 13);
        D_TEST_REQUIRE(total(held) == 17);
        D_TEST_REQUIRE(total(std::vector<int>{ 3, 4 }) == 7);
        D_TEST_REQUIRE((!std::is_constructible_v<re_std::span<int>,
                                                 const std::vector<int>&>));
        D_TEST_REQUIRE((!std::is_constructible_v<re_std::span<int>,
                                                 std::vector<int> >));
        D_TEST_REQUIRE((!std::is_constructible_v<re_std::span<long>,
                                                 std::vector<int>&>));
        D_TEST_REQUIRE((!std::is_convertible_v<std::vector<int>&,
                                               re_std::span<int, 5> >));

        all[0] = 10;
        D_TEST_REQUIRE(v[0] == 10);
        D_TEST_REQUIRE(all.first(2).back() == 2);
        D_TEST_REQUIRE(all.last(2).front() == 4);
        D_TEST_REQUIRE(total(all.subspan(1, 3)) == 9);
        D_TEST_REQUIRE((re_std::span<int, 5>(v).size() == 5u));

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

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_numbers_integers, "integers, their bits and ends"),
        D_TEST_CASE(tests_numbers_floating, "floating-point halves and limits"),
        D_TEST_CASE(tests_numbers_folds, "the folds and scans"),
        D_TEST_CASE(tests_numbers_durations, "durations and ratios"),
        D_TEST_CASE(tests_numbers_span, "what a span can view")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "numbers",
          "re_std's numbers against std's",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "numbers",
        "numbers, durations and spans, as std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's numbers",
                              modules,
                              1);
}

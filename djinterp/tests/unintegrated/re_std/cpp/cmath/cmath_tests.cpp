/*******************************************************************************
* djinterp [re_std]                                              cmath_tests.cpp
*
* Tests of re_std's <cmath>.
*
*   The functions re_std owns have two halves: arithmetic for a constant
* expression, and the C library at run time. The central tests hold the first to
* the second: bit for bit for what is exact, on the values where such functions
* go wrong, and to a few last places for the elementary functions. The rest
* checks the types calls compute in, the back-ports, and the functions that are
* the C library's.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/cmath/cmath_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <cstddef>  // size_t
#include <cstdio>   // printf
#include <math.h>   // the C library's names in the global namespace
// re_std
#include "../../../../../inc/re_std/cpp/cmath/cmath"  // <cmath>, tested
#include "../../../../../inc/re_std/cpp/limits/limits"  // numeric_limits
#include "../../../../../inc/re_std/cpp/type_traits/is_same.hpp"  // is_same


// RE_STD_TEST_CONSTANT
//   constant: 1 where the functions re_std owns are constant expressions: from
// C++14, on a compiler that tells constant evaluation from run time.
#if ( (RE_STD_LANG_IS_CPP14_OR_HIGHER) &&                                      \
      (RE_STD_HAS_IS_CONSTANT_EVALUATED) )
    #define RE_STD_TEST_CONSTANT 1
#else
    #define RE_STD_TEST_CONSTANT 0
#endif

namespace
{
    // to_double
    //   struct: a class that converts to double, for overload resolution.
    struct to_double
    {
        operator double() const
        {
            return 2.5;
        }
    };

    // has_type
    //   function: whether a value's type is the one named.
    template<typename Expected,
             typename Type>
    bool
    has_type(
        Type _value
    )
    {
        (void)_value;

        return re_std::is_same<Expected, Type>::value;
    }

    // two_bytes
    //   struct: what takes gives for arguments no function takes.
    struct two_bytes
    {
        char m_byte[2];
    };

    // takes
    //   function: declared alone; its result has one byte if two types can be
    // the arguments of one of the functions, and two if they cannot.
    template<typename First,
             typename Second>
    char
    takes(
        typename re_std::internal::promoted<First, Second>::type* _computed
    );

    template<typename First,
             typename Second>
    two_bytes
    takes(
        ...
    );

    // same_value
    //   function: whether two values are the same: equal and of one sign, or
    // both NaNs.
    template<typename Float>
    bool
    same_value(
        Float _first,
        Float _second
    )
    {
        // a NaN is the same as any other
        if ( (_first != _first) ||
             (_second != _second) )
        {
            return ( (_first != _first) &&
                     (_second != _second) );
        }

        return ( (_first == _second) &&
                 (re_std::signbit(_first) == re_std::signbit(_second)) );
    }

    // near_value
    //   function: whether a value is within a few units in the last place of
    // another, for results the C library rounds as it likes.
    template<typename Float>
    bool
    near_value(
        Float _value,
        Float _expected
    )
    {
        const Float room = re_std::numeric_limits<Float>::epsilon() *
                               static_cast<Float>(8);

        return re_std::fabs(_value - _expected) <=
                   (room * re_std::fabs(_expected));
    }

    // hard_values
    //   struct: the values where rounding, scaling and taking apart go wrong,
    // for one type.
    template<typename Float>
    struct hard_values
    {
        hard_values()
            : m_count(0)
        {
            const Float one      = static_cast<Float>(1);
            const Float epsilon  = re_std::numeric_limits<Float>::epsilon();
            const Float least    = re_std::numeric_limits<Float>::denorm_min();
            const Float normal   = (re_std::numeric_limits<Float>::min)();
            const Float largest  = (re_std::numeric_limits<Float>::max)();
            const Float integral = one / epsilon;

            add(static_cast<Float>(0));
            add(least);
            add(least * static_cast<Float>(3));
            add(normal - least);
            add(normal);
            add(normal + least);
            add(static_cast<Float>(0.25));

            // the value next below one half, which a careless round takes to 1
            add(static_cast<Float>(0.5) - (epsilon / static_cast<Float>(4)));
            add(static_cast<Float>(0.5));
            add(one - (epsilon / static_cast<Float>(2)));
            add(one);
            add(one + epsilon);
            add(static_cast<Float>(1.5));
            add(static_cast<Float>(2.5));
            add(static_cast<Float>(3));
            add(static_cast<Float>(1073741823.5));

            // where the last fraction and the last odd integer are
            add((integral / static_cast<Float>(2)) - static_cast<Float>(0.5));
            add(integral - one);
            add(integral);
            add(integral * static_cast<Float>(2));
            add(largest);
            add(re_std::numeric_limits<Float>::infinity());
            add(re_std::numeric_limits<Float>::quiet_NaN());
        }

        // add
        //   function: keeps a value and its negative.
        void add(
            Float _value
        )
        {
            m_value[m_count]     = _value;
            m_value[m_count + 1] = -_value;
            m_count             += 2;

            return;
        }

        Float       m_value[64];
        std::size_t m_count;
    };

    // library_neighbour
    //   function: the C library's nextafter, asked about the positive value of
    // the two that mirror each other: musl's nextafterl goes the wrong way from
    // the least normal value's negative.
    template<typename Float>
    Float
    library_neighbour(
        Float _from,
        Float _toward
    )
    {
        return re_std::signbit(_from)
            ? -re_std::internal::libm::nextafter(-_from,
                                                 -_toward)
            : re_std::internal::libm::nextafter(_from,
                                                _toward);
    }

    // library_divides
    //   function: whether the C library's remainder is right in a case with a
    // plain answer: the least normal value over the one below it leaves the
    // least value of all. musl's is not, for a 113-bit long double.
    template<typename Float>
    bool
    library_divides()
    {
        const Float least  = re_std::numeric_limits<Float>::denorm_min();
        const Float normal = (re_std::numeric_limits<Float>::min)();

        return re_std::internal::libm::remainder(normal,
                                                 normal - least) == least;
    }

    // quotient_agrees
    //   function: whether remquo's quotient is right in its low three bits,
    // by arithmetic: fmod by eight divisors leaves the quotient modulo eight
    // divisors, and the remainder.
    template<typename Float>
    bool
    quotient_agrees(
        Float _dividend,
        Float _divisor,
        Float _remainder,
        int   _quotient
    )
    {
        const bool  negative  = re_std::signbit(_dividend);
        const Float dividend  = re_std::fabs(_dividend);
        const Float divisor   = re_std::fabs(_divisor);
        const Float eightfold = divisor * static_cast<Float>(8);

        // without eight divisors in range there is nothing to compare
        if ( (!re_std::isfinite(eightfold))  ||
             (!re_std::isfinite(dividend))   ||
             (divisor == static_cast<Float>(0)) )
        {
            return true;
        }

        const Float left = re_std::fmod(dividend, eightfold) -
                               (negative ? -_remainder : _remainder);
        const int   low  =
            static_cast<int>(re_std::lround(left / divisor)) % 8;

        return (_quotient ==
                    ((negative != re_std::signbit(_divisor)) ? -low : low));
    }

    // check_unary
    //   function: whether the constant-expression half of each function of one
    // value agrees with the C library, bit for bit, on every hard value.
    template<typename Float>
    bool
    check_unary()
    {
        namespace constant = re_std::internal;
        namespace runtime  = re_std::internal::libm;

        const hard_values<Float> hard;
        bool                     passed = true;

        // each value through each function
        for (std::size_t i = 0; i < hard.m_count; ++i)
        {
            const Float value = hard.m_value[i];
            const Float up    = re_std::numeric_limits<Float>::infinity();
            int         first_exponent  = 0;
            int         second_exponent = 0;
            Float       first_whole     = static_cast<Float>(0);
            Float       second_whole    = static_cast<Float>(0);

            passed = ( (passed)                                     &&
                       (same_value(constant::constant_ceil(value),
                                   Float(runtime::ceil(value))))    &&
                       (same_value(constant::constant_floor(value),
                                   Float(runtime::floor(value))))   &&
                       (same_value(constant::constant_round(value),
                                   Float(runtime::round(value))))   &&
                       (same_value(constant::constant_trunc(value),
                                   Float(runtime::trunc(value))))   &&
                       (same_value(constant::constant_fabs(value),
                                   Float(runtime::fabs(value))))    &&
                       (same_value(constant::constant_nextafter(value, up),
                                   library_neighbour(value, up)))   &&
                       (same_value(constant::constant_nextafter(value, -up),
                                   library_neighbour(value, -up)))  &&
                       (constant::constant_ilogb(value) ==
                            runtime::ilogb(value))                  &&
                       (constant::constant_fpclassify(value) ==
                            runtime::fpclassify(value)) );

            passed = ( (passed)                              &&
                       (same_value(constant::constant_split(
                                       value,
                                       &first_exponent),
                                   Float(runtime::frexp(
                                       value,
                                       &second_exponent))))  &&
                       ( (first_exponent == second_exponent) ||
                         (!re_std::isfinite(value)) )        &&
                       (same_value(constant::constant_modf(
                                       value,
                                       &first_whole),
                                   Float(runtime::modf(
                                       value,
                                       &second_whole))))     &&
                       (same_value(first_whole,
                                   second_whole)) );

            // a zero is logb's pole, which raises a flag and not a doubt
            passed = ( (passed) &&
                       (same_value(constant::constant_logb(value),
                                   Float(runtime::logb(value)))) );
        }

        return passed;
    }

    // check_binary
    //   function: as check_unary, for the functions of two values, on every
    // pair of hard values.
    template<typename Float>
    bool
    check_binary()
    {
        namespace constant = re_std::internal;
        namespace runtime  = re_std::internal::libm;

        const hard_values<Float> hard;
        const bool               divides = library_divides<Float>();
        bool                     passed  = true;

        // every pair, by one number
        for (std::size_t i = 0; i < (hard.m_count * hard.m_count); ++i)
        {
            const Float first  = hard.m_value[i / hard.m_count];
            const Float second = hard.m_value[i % hard.m_count];
            int         first_quotient  = 0;
            int         second_quotient = 0;

            // two zeros of opposite signs, where either is a right answer
            const bool zeros = ( (first == static_cast<Float>(0)) &&
                                 (second == static_cast<Float>(0)) );

            const Float exact = constant::constant_remquo(first,
                                                          second,
                                                          &first_quotient);
            const Float given = runtime::remquo(first,
                                                second,
                                                &second_quotient);

            passed = ( (passed)                                           &&
                       (same_value(constant::constant_fmod(first, second),
                                   Float(runtime::fmod(first, second))))  &&
                       (same_value(constant::constant_remainder(first,
                                                                second),
                                   exact))                                &&
                       ( (!divides) ||
                         (same_value(exact, given)) )                     &&
                       (quotient_agrees(first,
                                        second,
                                        exact,
                                        first_quotient))                  &&
                       (same_value(constant::constant_copysign(first,
                                                               second),
                                   Float(runtime::copysign(first,
                                                           second))))     &&
                       (same_value(constant::constant_nextafter(first,
                                                                second),
                                   library_neighbour(first,
                                                     second))) );

            passed = ( (passed)                                            &&
                       ( (zeros) ||
                         ( (same_value(constant::constant_fmax(first,
                                                               second),
                                       Float(runtime::fmax(first,
                                                           second))))  &&
                           (same_value(constant::constant_fmin(first,
                                                               second),
                                       Float(runtime::fmin(first,
                                                           second)))) ) )  &&
                       (same_value(constant::constant_fdim(first, second),
                                   Float(runtime::fdim(first, second))))   &&
                       (constant::constant_isless(first, second) ==
                            runtime::isless(first, second))                &&
                       (constant::constant_islessgreater(first, second) ==
                            runtime::islessgreater(first, second))         &&
                       (constant::constant_isunordered(first, second) ==
                            runtime::isunordered(first, second)) );
        }

        return passed;
    }

    // check_scaling
    //   function: whether scaling by every power of two in reach of the type
    // agrees with the C library, where a subnormal result rounds too.
    template<typename Float>
    bool
    check_scaling()
    {
        const hard_values<Float> hard;
        const int                reach =
            (re_std::numeric_limits<Float>::max_exponent * 2) + 200;
        bool                     passed = true;

        // coprime with both ranges, so that values and powers mix
        for (int i = 0; i < 20000; ++i)
        {
            const int   power = ((i * 7919) % (2 * reach)) - reach;
            const Float value = hard.m_value[static_cast<std::size_t>(i) %
                                             hard.m_count];

            passed = ( (passed) &&
                       (same_value(re_std::internal::constant_ldexp(
                                       value,
                                       static_cast<long>(power)),
                                   Float(re_std::internal::libm::ldexp(
                                       value,
                                       power)))) );
        }

        return passed;
    }

#if RE_STD_TEST_CONSTANT
    // elementary_values
    //   struct: each elementary function at two arguments, for one type.
    template<typename Float>
    struct elementary_values
    {
        Float m_value[48];
    };

    // constant_elementary
    //   function: the table, for a constexpr object: every entry comes from
    // the functions' constant-expression half.
    template<typename Float>
    constexpr elementary_values<Float>
    constant_elementary()
    {
        elementary_values<Float> table = { { 0 } };

        // a small argument and a large one, by turns
        for (int i = 0; i < 2; ++i)
        {
            const Float small = (i == 0) ? static_cast<Float>(0.375)
                                         : static_cast<Float>(-0.8125);
            const Float large = (i == 0) ? static_cast<Float>(3.25)
                                         : static_cast<Float>(77.5);
            Float* const entry = table.m_value + (24 * i);

            entry[0]  = re_std::sin(large);
            entry[1]  = re_std::cos(large);
            entry[2]  = re_std::tan(small);
            entry[3]  = re_std::asin(small);
            entry[4]  = re_std::acos(small);
            entry[5]  = re_std::atan(large);
            entry[6]  = re_std::atan2(small, large);
            entry[7]  = re_std::sinh(small);
            entry[8]  = re_std::cosh(small);
            entry[9]  = re_std::tanh(small);
            entry[10] = re_std::asinh(large);
            entry[11] = re_std::acosh(large);
            entry[12] = re_std::atanh(small);
            entry[13] = re_std::exp(small);
            entry[14] = re_std::exp2(large);
            entry[15] = re_std::expm1(small);
            entry[16] = re_std::log(large);
            entry[17] = re_std::log2(large);
            entry[18] = re_std::log10(large);
            entry[19] = re_std::log1p(small);
            entry[20] = re_std::cbrt(small);
            entry[21] = re_std::pow(large, small);
            entry[22] = re_std::sqrt(large);
            entry[23] = re_std::hypot(small, large);
        }

        return table;
    }

    // check_elementary
    //   function: whether the constant table agrees with the C library, which
    // may differ in its last places, and exactly where sqrt is concerned.
    template<typename Float>
    bool
    check_elementary()
    {
        namespace runtime = re_std::internal::libm;

        static constexpr elementary_values<Float> table =
            constant_elementary<Float>();
        bool passed = true;

        for (int i = 0; i < 2; ++i)
        {
            const Float small = (i == 0) ? static_cast<Float>(0.375)
                                         : static_cast<Float>(-0.8125);
            const Float large = (i == 0) ? static_cast<Float>(3.25)
                                         : static_cast<Float>(77.5);
            const Float* const entry = table.m_value + (24 * i);
            const Float library[24]  =
            {
                runtime::sin(large),
                runtime::cos(large),
                runtime::tan(small),
                runtime::asin(small),
                runtime::acos(small),
                runtime::atan(large),
                runtime::atan2(small, large),
                runtime::sinh(small),
                runtime::cosh(small),
                runtime::tanh(small),
                runtime::asinh(large),
                runtime::acosh(large),
                runtime::atanh(small),
                runtime::exp(small),
                runtime::exp2(large),
                runtime::expm1(small),
                runtime::log(large),
                runtime::log2(large),
                runtime::log10(large),
                runtime::log1p(small),
                runtime::cbrt(small),
                runtime::pow(large, small),
                runtime::sqrt(large),
                runtime::hypot(small, large)
            };

            // each function by its place, to eight last places; where a long
            // double has 113 bits, of a double, for musl computes no better
            for (int k = 0; k < 24; ++k)
            {
                passed = ( (passed) &&
                           ( (near_value(entry[k], library[k])) ||
                             ( (re_std::numeric_limits<Float>::digits > 64) &&
                               (near_value(
                                   static_cast<double>(entry[k]),
                                   static_cast<double>(library[k]))) ) ) );
            }

            passed = ( (passed) &&
                       (entry[22] == library[22]) );
        }

        return passed;
    }
#endif  // RE_STD_TEST_CONSTANT

}  // unnamed

/*
tests_cmath_promotion
  The type each call computes in.
  Tests the following:
  - an integer counts as double, and the widest type wins
  - a class converts as overload resolution over the three types would have it
  - a function that returns an integer or a truth value returns that
  - an argument that is no number, first or second, leaves the function out
*/
static
bool
tests_cmath_promotion()
{
    int exponent = 0;

    return ( (has_type<float>(re_std::floor(2.5f)))                 &&
             (has_type<double>(re_std::floor(2.5)))                 &&
             (has_type<long double>(re_std::floor(2.5L)))           &&
             (has_type<double>(re_std::floor(2)))                   &&
             (has_type<double>(re_std::floor('a')))                 &&
             (has_type<double>(re_std::floor(to_double())))         &&
             (re_std::floor(to_double()) == 2.0)                    &&
             (has_type<float>(re_std::fmod(5.0f, 3.0f)))            &&
             (has_type<double>(re_std::fmod(5, 3.0f)))              &&
             (has_type<long double>(re_std::fmod(5.0f, 3.0L)))      &&
             (has_type<double>(re_std::hypot(3, 4)))                &&
             (has_type<long double>(re_std::hypot(3, 4.0f, 1.0L)))  &&
             (has_type<double>(re_std::lerp(1, 3.0f, 0.5f)))        &&
             (has_type<float>(re_std::frexp(8.0f, &exponent)))      &&
             (has_type<int>(re_std::ilogb(8.0)))                    &&
             (has_type<long>(re_std::lround(2.5f)))                 &&
             (has_type<bool>(re_std::isnan(1)))                     &&
             (sizeof(takes<double, int>(0)) == 1u)                  &&
             (sizeof(takes<double, const char*>(0)) == 2u)          &&
             (sizeof(takes<const char*, double>(0)) == 2u) );
}

/*
tests_cmath_names
  re_std's names beside the C library's in the global namespace.
  Tests the following:
  - under a using-directive, a call that finds both is not ambiguous
  - a function's address can be taken for one type
*/
static
bool
tests_cmath_names()
{
    using namespace re_std;

    double (*rounding)(double) = &re_std::floor;

    return ( (floor(2.5) == 2.0)      &&
             (::floor(2.5) == 2.0)    &&
             (fmod(5.0, 3.0) == 2.0)  &&
             (fabs(-1.5) == 1.5)      &&
             (sqrt(4.0) == 2.0)       &&
             (rounding(2.5) == 2.0) );
}

/*
tests_cmath_agreement
  The constant-expression half against the C library.
  Tests the following:
  - every function of one value, on zeros, subnormals, halves, the last
    fraction, the last odd integer, the greatest value, infinities and NaNs
  - every function of two, on each pair of those
  - ldexp over every power in reach, subnormal results included
  - each for float, double and long double
*/
static
bool
tests_cmath_agreement()
{
    return ( (check_unary<float>())         &&
             (check_unary<double>())        &&
             (check_unary<long double>())   &&
             (check_binary<float>())        &&
             (check_binary<double>())       &&
             (check_binary<long double>())  &&
             (check_scaling<float>())       &&
             (check_scaling<double>())      &&
             (check_scaling<long double>()) );
}

/*
tests_cmath_constant
  The functions re_std owns, in constant expressions.
  Tests the following:
  - each compiles as one and gives what the standard says
  - signs of zeros, halves, and a subnormal rounded once
  - below C++14 nothing is asserted here
*/
static
bool
tests_cmath_constant()
{
#if RE_STD_TEST_CONSTANT
    static_assert(re_std::floor(-0.5) == -1.0, "floor rounds down");
    static_assert(re_std::signbit(re_std::ceil(-0.5)), "ceil keeps the sign");
    static_assert(re_std::trunc(-2.75f) == -2.0f, "trunc rounds to zero");
    static_assert(re_std::round(2.5L) == 3.0L, "round takes halves away");
    static_assert(re_std::round(0.49999999999999994) == 0.0,
                  "the value below a half rounds to zero");
    static_assert(re_std::lround(-2.5) == -3L, "lround as round");
    static_assert(re_std::llround(1.0e18) == 1000000000000000000LL,
                  "llround beyond a 32-bit long");
    static_assert(re_std::fmod(-7, 4) == -3.0, "fmod keeps the sign");
    static_assert(re_std::fmod(1.0e300, 7.0) == 1.0, "fmod is exact");
    static_assert(re_std::remainder(5.0, 3.0) == -1.0, "the nearer multiple");
    static_assert(re_std::remainder(2.5, 1.0) == 0.5, "a tie goes to even");
    static_assert(re_std::ldexp(3.0, 4) == 48.0, "ldexp");
    static_assert(re_std::scalbn(3.0f, -1) == 1.5f, "scalbn");
    static_assert(re_std::scalbln(3.0L, 2L) == 12.0L, "scalbln");
    static_assert(re_std::ldexp(1.5, -1074) ==
                      (re_std::numeric_limits<double>::denorm_min() * 2),
                  "a subnormal result rounds once, to even");
    static_assert(re_std::ilogb(1.0e-310) == -1030, "ilogb of a subnormal");
    static_assert(re_std::logb(10.0) == 3.0, "logb");
    static_assert(re_std::nextafter(1.0, 0.0) ==
                      (1.0 - (re_std::numeric_limits<double>::epsilon() / 2)),
                  "the gap below one is half the gap above");
    static_assert(re_std::nexttoward(1.0f, 2.0L) ==
                      (1.0f + re_std::numeric_limits<float>::epsilon()),
                  "nexttoward moves by the first argument's type");
    static_assert(re_std::copysign(3.0, -0.0) == -3.0, "a zero has a sign");
    static_assert(re_std::fmax(re_std::numeric_limits<double>::quiet_NaN(),
                               2.0) == 2.0,
                  "a NaN is a missing value");
    static_assert(re_std::fmin(1, 2.0f) == 1.0, "fmin");
    static_assert(re_std::fdim(1.0, 2.0) == 0.0, "fdim");
    static_assert(re_std::fabs(-2.0f) == 2.0f, "fabs");
    static_assert(re_std::isnormal(1.0) && !re_std::isnormal(1.0e-310),
                  "a subnormal is not normal");
    static_assert(re_std::fpclassify(0) == FP_ZERO, "an integer zero");
    static_assert(re_std::isunordered(
                      1.0,
                      re_std::numeric_limits<double>::quiet_NaN()),
                  "a NaN has no order");
    static_assert(re_std::lerp(1.0, 3.0, 0.5) == 2.0, "lerp");
    static_assert(re_std::exp(1.0) == 2.7182818284590452, "exp");
    static_assert(re_std::sin(1.0e22) == -0.85220084976718880,
                  "a far argument is reduced exactly");
    static_assert(re_std::pow(2, 0.5) == 1.4142135623730951, "pow");
    static_assert(re_std::pow(3.0, 5) == 243.0, "an exact power is exact");
    static_assert(re_std::sqrt(2.0f) == 1.41421356f, "a float's own rounding");
    static_assert(re_std::log(1.0) == 0.0, "log");
    static_assert(re_std::hypot(3, 4, 12) == 13.0, "hypot of three");
#endif  // RE_STD_TEST_CONSTANT

    return true;
}

/*
tests_cmath_elementary
  The elementary functions' constant-expression half against the C library.
  Tests the following:
  - twenty-four functions, each at two arguments, evaluated by the compiler
    and compared at run time with the library's to a few last places
  - sqrt, which both round correctly, exactly
  - each for float, double and long double; below C++14 there is no such half
*/
static
bool
tests_cmath_elementary()
{
#if RE_STD_TEST_CONSTANT
    return ( (check_elementary<float>())   &&
             (check_elementary<double>())  &&
             (check_elementary<long double>()) );
#else
    return true;
#endif  // RE_STD_TEST_CONSTANT
}

/*
tests_cmath_library
  The functions that are the C library's, and re_std's back-ports of them.
  Tests the following:
  - each family is there and gives its known values
  - rint and nearbyint take halves to even in the default mode
*/
static
bool
tests_cmath_library()
{
    const double pi = 3.14159265358979323846;
    const double e  = 2.71828182845904523536;

    return ( (near_value(re_std::exp(1.0), e))                    &&
             (re_std::exp2(10.0) == 1024.0)                       &&
             (near_value(re_std::expm1(1.0e-20), 1.0e-20))        &&
             (near_value(re_std::log(e), 1.0))                    &&
             (near_value(re_std::log10(1000.0), 3.0))             &&
             (re_std::log2(8) == 3.0)                             &&
             (near_value(re_std::log1p(1.0e-20), 1.0e-20))        &&
             (re_std::pow(2.0, 10.0) == 1024.0)                   &&
             (re_std::sqrt(2.25L) == 1.5L)                        &&
             (near_value(re_std::cbrt(-27.0f), -3.0f))            &&
             (near_value(re_std::acos(-1.0), pi))                 &&
             (near_value(re_std::atan2(1.0, 1.0), pi / 4.0))      &&
             (near_value(re_std::sin(pi / 6.0), 0.5))             &&
             (near_value(re_std::cosh(re_std::acosh(2.0)), 2.0))  &&
             (near_value(re_std::sinh(re_std::asinh(2.0)), 2.0))  &&
             (near_value(re_std::tanh(re_std::atanh(0.5)), 0.5))  &&
             (near_value(re_std::erf(0.5) + re_std::erfc(0.5),
                         1.0))                                    &&
             (near_value(re_std::tgamma(5.0), 24.0))              &&
             (near_value(re_std::lgamma(5.0),
                         re_std::log(24.0)))                      &&
             (re_std::rint(2.5) == 2.0)                           &&
             (re_std::nearbyint(3.5f) == 4.0f)                    &&
             (re_std::lrint(-2.5) == -2L)                         &&
             (re_std::fma(3.0, 4.0, 5.0) == 17.0)                 &&
             (re_std::isnan(re_std::nan("")))                     &&
             (re_std::abs(-2.5) == 2.5)                           &&
             (sizeof(re_std::float_t) >= sizeof(float))           &&
             (sizeof(re_std::double_t) >= sizeof(double)) );
}

/*
tests_cmath_hypot
  The three-argument length.
  Tests the following:
  - known values, in each type and a mixture
  - no overflow and no underflow on the way
  - an infinite side is an infinite length, though another be a NaN
*/
static
bool
tests_cmath_hypot()
{
    const double infinite = re_std::numeric_limits<double>::infinity();
    const double nan      = re_std::numeric_limits<double>::quiet_NaN();

    return ( (re_std::hypot(2.0, 3.0, 6.0) == 7.0)             &&
             (re_std::hypot(2, 3.0f, -6.0L) == 7.0L)           &&
             (re_std::hypot(3.0f, 4.0f) == 5.0f)               &&
             (re_std::isfinite(re_std::hypot(1.0e308,
                                             1.0e308,
                                             1.0e308)))        &&
             (re_std::hypot(3.0e-320, 4.0e-320, 0.0) > 0.0)    &&
             (re_std::hypot(nan, 1.0, -infinite) == infinite)  &&
             (re_std::hypot(infinite, nan, 1.0) == infinite)   &&
             (re_std::isnan(re_std::hypot(nan, 1.0, 1.0))) );
}

/*
tests_cmath_lerp
  Linear interpolation.
  Tests the following:
  - the ends, exactly, for ends of like and unlike signs
  - no step back as the parameter grows past 1
  - equal ends give themselves for any parameter
*/
static
bool
tests_cmath_lerp()
{
    const double low      = 0.1;
    const double high     = 0.7;
    double       previous = low;
    bool         passed   = true;

    // from 0 to 1 and beyond, by a step that is no power of two
    for (int i = 0; i < 1200; ++i)
    {
        const double next = re_std::lerp(low, high, i * 0.001);

        passed   = ( (passed) &&
                     (next >= previous) );
        previous = next;
    }

    return ( (passed)                                 &&
             (re_std::lerp(low, high, 0) == low)      &&
             (re_std::lerp(low, high, 1) == high)     &&
             (re_std::lerp(-high, low, 1) == low)     &&
             (re_std::lerp(high, high, 0.3) == high)  &&
             (re_std::lerp(1.0f, 3.0f, 2.0f) == 5.0f) );
}

/*
tests_cmath_special
  The special functions, where the library has them.
  Tests the following:
  - a known value of each kind
*/
static
bool
tests_cmath_special()
{
#if RE_STD_HAS_MATH_SPECIAL_FUNCTIONS
    const double pi = 3.14159265358979323846;

    return ( (near_value(re_std::beta(2.0, 3.0), 1.0 / 12.0))        &&
             (near_value(re_std::riemann_zeta(2.0), pi * pi / 6.0))  &&
             (near_value(re_std::legendre(2u, 0.5), -0.125))         &&
             (near_value(re_std::hermite(3u, 1.0), -4.0))            &&
             (near_value(re_std::laguerre(1u, 3.0), -2.0))           &&
             (near_value(re_std::comp_ellint_1(0.0), pi / 2.0))      &&
             (near_value(re_std::sph_besself(0u, 1.0f),
                         re_std::sin(1.0f))) );
#else
    return true;
#endif  // RE_STD_HAS_MATH_SPECIAL_FUNCTIONS
}

/*
main
  Runs each test and prints its result.
*/
int
main()
{
    typedef bool (*test_fn)();

    // test_entry
    //   struct: a test and the name its line prints.
    struct test_entry
    {
        const char* m_name;
        test_fn     m_test;
    };

    const test_entry tests[] =
    {
        { "promotion",         &tests_cmath_promotion },
        { "names",             &tests_cmath_names },
        { "agreement",         &tests_cmath_agreement },
        { "constant",          &tests_cmath_constant },
        { "elementary",        &tests_cmath_elementary },
        { "library",           &tests_cmath_library },
        { "hypot",             &tests_cmath_hypot },
        { "lerp",              &tests_cmath_lerp },
        { "special functions", &tests_cmath_special }
    };

    const std::size_t count  = sizeof(tests) / sizeof(tests[0]);
    int               failed = 0;

    // each test stands alone
    for (std::size_t i = 0; i < count; ++i)
    {
        const bool passed = tests[i].m_test();

        std::printf("%-20s %s\n",
                    tests[i].m_name,
                    passed ? "passed" : "FAILED");
        failed += passed ? 0 : 1;
    }

    return failed;
}

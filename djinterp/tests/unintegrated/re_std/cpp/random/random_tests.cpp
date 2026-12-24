/*******************************************************************************
* djinterp [re_std]                                             random_tests.cpp
*
* Tests of re_std's <random>.
*
*   The engines are held to the numbers the standard gives for their 10,000th
* draws, and Philox to its authors' own; seed_seq to words worked out by the
* standard's text; generate_canonical to its exact definition, by a generator
* whose range is no power of two. A distribution's algorithm is re_std's, so
* its first numbers from one engine are written down here, and hold for every
* compiler, level and machine; and its mean and variance over fifty thousand
* draws are held to the formulas, to six standard errors.
*   From C++14 the engines and the distributions but the weighted ones are run
* in constant expressions too.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/random/random_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// std
#include <cstddef>    // size_t
#include <cstdio>     // printf
#include <sstream>    // ostringstream, istringstream
#include <stdexcept>  // runtime_error
#include <string>     // string
#include <vector>     // vector


// what windows.h defines, for the headers to meet: a program may include it
// first
#define near
#define far
#define small     char
#define interface struct

// re_std
#include "../../../../../inc/re_std/cpp/cmath/cmath"    // fabs, sqrt
#include "../../../../../inc/re_std/cpp/random/random"  // tested here

#undef near
#undef far
#undef small
#undef interface

// RE_STD_TEST_CONSTANT
//   constant: 1 where the functions are constant expressions: from C++14, on a
// compiler that tells constant evaluation from run time.
#if ( (RE_STD_LANG_IS_CPP14_OR_HIGHER) &&                                      \
      (RE_STD_HAS_IS_CONSTANT_EVALUATED) )
    #define RE_STD_TEST_CONSTANT 1
#else
    #define RE_STD_TEST_CONSTANT 0
#endif

namespace
{
    // of_three
    //   class: a generator of 5, 6 and 7 in turn, and so of a range that is no
    // power of two.
    class of_three
    {
    public:
        typedef unsigned int result_type;

        of_three()
            : m_next(0u)
        {}

        static RE_STD_CONSTEXPR result_type (min)() { return 5u; }
        static RE_STD_CONSTEXPR result_type (max)() { return 7u; }

        result_type
        operator()()
        {
            m_next = (m_next + 1u) % 3u;

            return 5u + m_next;
        }

    private:
        unsigned int m_next;
    };

    // all_ones
    //   class: a generator that gives its largest number every time.
    class all_ones
    {
    public:
        typedef unsigned int result_type;

        static RE_STD_CONSTEXPR result_type (min)() { return 0u; }
        static RE_STD_CONSTEXPR result_type (max)() { return 0xffffffffu; }

        result_type
        operator()()
        {
            return 0xffffffffu;
        }
    };

    // square
    //   struct: the function x^2.
    struct square
    {
        double
        operator()(
            double _value
        ) const
        {
            return _value * _value;
        }
    };

    // tenth_thousand
    //   function: whether an engine's 10,000th number is the one the standard
    // gives, drawn and jumped to; and whether its state is read back as
    // written, wherever it was, and equality follows it.
    template<typename Engine>
    bool
    tenth_thousand(
        const char* _expected
    )
    {
        Engine             drawn;
        Engine             jumped;
        Engine             read(static_cast<typename Engine::result_type>(7u));
        std::ostringstream number;
        std::stringstream  text;
        bool               same = true;

        for (int i = 0; i < 9999; ++i)
        {
            static_cast<void>(drawn());
        }

        jumped.discard(9999u);
        same = ( (drawn == jumped) &&
                 (read != drawn) );
        text << std::hex << drawn;
        text >> read;
        same = ( (same)           &&
                 (!text.fail())   &&
                 (read == drawn)  &&
                 ((text.flags() & std::ios_base::hex) != 0) );
        number << drawn();
        same = ( (same)                       &&
                 (number.str() == _expected)  &&
                 (read != drawn) );

        for (int i = 0; i < 1000; ++i)
        {
            const typename Engine::result_type next = jumped();

            same = ( (same)            &&
                     (next == read()) );
        }

        return same;
    }

    // whole_numbers
    //   function: whether a distribution's first eight numbers from mt19937(42)
    // are the ones written down.
    template<typename Distribution>
    bool
    whole_numbers(
        Distribution _distribution,
        const long*  _expected
    )
    {
        re_std::mt19937 engine(42u);
        bool            same = true;

        for (int i = 0; i < 8; ++i)
        {
            same = ( (static_cast<long>(_distribution(engine)) ==
                      _expected[i]) &&
                     (same) );
        }

        return same;
    }

    // real_numbers
    //   function: the same of a distribution's first four, to what the C
    // library's logarithm and an x87's registers may change.
    template<typename Distribution>
    bool
    real_numbers(
        Distribution  _distribution,
        const double* _expected
    )
    {
        re_std::mt19937 engine(42u);
        bool            same = true;

        for (int i = 0; i < 4; ++i)
        {
            const double value = _distribution(engine);

            same = ( (re_std::fabs(value - _expected[i]) <=
                      (1.0e-12 * re_std::fabs(_expected[i]))) &&
                     (same) );
        }

        return same;
    }

    // is_streamed
    //   function: whether std's own stream writes a number of a type and reads
    // it back. With Clang on Windows it does not for a long double, which the C
    // library there takes for a double.
    template<typename Type>
    bool
    is_streamed()
    {
        const Type        written = static_cast<Type>(3);
        Type              read    = static_cast<Type>(0);
        std::stringstream text;

        text << written;
        text >> read;

        return ( (!text.fail())       &&
                 (!(read < written))  &&
                 (!(written < read)) );
    }

    // moments
    //   function: whether the mean and the variance of fifty thousand draws are
    // as the formulas say, to six standard errors, the variance's taken for a
    // kurtosis of _kurtosis; whether no draw leaves min() to max(); and whether
    // the parameters are kept, given out, compared and read back.
    template<typename Distribution>
    bool
    moments(
        Distribution _distribution,
        double       _mean,
        double       _variance,
        double       _kurtosis
    )
    {
        const int          count = 50000;
        re_std::minstd_rand engine(2026u);
        Distribution       other;
        std::stringstream  text;
        double             mean   = 0.0;
        double             spread = 0.0;
        bool               passed = true;

        for (int i = 1; i <= count; ++i)
        {
            const typename Distribution::result_type drawn =
                _distribution(engine);
            const double value = static_cast<double>(drawn);
            const double step  = value - mean;

            mean   += step / i;
            spread += step * (value - mean);
            passed  = ( (passed)                            &&
                        (!(drawn < (_distribution.min)()))  &&
                        (!((_distribution.max)() < drawn)) );
        }

        spread /= count;
        text << _distribution;
        text >> other;
        passed = ( (passed)                                     &&
                   (re_std::fabs(mean - _mean) <=
                    (6.0 * re_std::sqrt(_variance / count)))    &&
                   (re_std::fabs(spread - _variance) <=
                    (6.0 * _variance *
                     re_std::sqrt((_kurtosis - 1.0) / count)))  &&
                   ( (!is_streamed<
                          typename Distribution::result_type>()) ||
                     ( (!text.fail())            &&
                       (other == _distribution)  &&
                       (other.param() == _distribution.param()) ) ) );

        {
            // a draw with parameters given is one with the same kept
            re_std::mt19937 first(5u);
            re_std::mt19937 second(5u);
            Distribution    plain;

            plain.reset();
            passed = ( (passed)                 &&
                       (plain(first, _distribution.param()) ==
                        _distribution(second))  &&
                       (first == second) );
            plain.param(_distribution.param());
            passed = ( (passed) &&
                       (!(plain != _distribution)) );
        }

        if (!passed)
        {
            std::printf("    mean %.6g for %.6g, variance %.6g for %.6g\n",
                        mean,
                        _mean,
                        spread,
                        _variance);
        }

        return passed;
    }
}  // namespace

/*
tests_random_engines
  Every engine and adaptor the standard names.
  Tests the following:
  - the 10,000th number of each, drawn and jumped to
  - a state read back from text, in the stream's own format or not
  - a state that is not one, which leaves the engine as it was
*/
static
bool
tests_random_engines()
{
    re_std::mt19937    engine(3u);
    re_std::mt19937    before(engine);
    std::istringstream broken("1 2 three");

    broken >> engine;

    return ( (broken.fail())                                              &&
             (engine == before)                                           &&
             (tenth_thousand<re_std::minstd_rand0>("1043618065"))         &&
             (tenth_thousand<re_std::minstd_rand>("399268537"))           &&
             (tenth_thousand<re_std::mt19937>("4123659995"))              &&
             (tenth_thousand<re_std::ranlux24_base>("7937952"))           &&
             (tenth_thousand<re_std::ranlux24>("9901578"))                &&
#ifdef UINT_FAST64_MAX
             (tenth_thousand<re_std::mt19937_64>("9981545732273789042"))  &&
             (tenth_thousand<re_std::ranlux48_base>("61839128582725"))    &&
             (tenth_thousand<re_std::ranlux48>("249142670248501"))        &&
#endif
             (tenth_thousand<re_std::knuth_b>("1112339016"))              &&
             (tenth_thousand<re_std::default_random_engine>("4123659995")) );
}

/*
tests_random_philox
  philox_engine, from C++11.
  Tests the following:
  - the 10,000th numbers of the standard's two
  - the authors' first numbers, of the key 0 and the counter 0
  - a counter set, and one run past its last word into the first
*/
static
bool
tests_random_philox()
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    typedef re_std::philox4x32          engine_type;
    typedef engine_type::result_type    word;

    engine_type                   engine(0u);
    engine_type                   set(0u);
    engine_type                   wrapped(0u);
    const re_std::array<word, 4u> ones =
        { { 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu } };
    const re_std::array<word, 4u> five = { { 0u, 0u, 0u, 5u } };
    bool passed = ( (engine() == 0x6627e8d5u)  &&
                    (engine() == 0xe169c58du)  &&
                    (engine() == 0xbc57ac4cu)  &&
                    (engine() == 0x9b00dbd8u) );

    // five counters of four numbers each
    engine.discard(16u);
    set.set_counter(five);
    passed = ( (passed) &&
               (engine() == set()) );

    // past the last counter is the first
    wrapped.set_counter(ones);
    wrapped.discard(4u);
    passed = ( (passed)                                      &&
               (wrapped() == 0x6627e8d5u)                    &&
               (engine_type::multipliers[0] == 0xcd9e8d57u)  &&
               (engine_type::round_consts[1] == 0xbb67ae85u) );

    return ( (passed)                                                     &&
    #ifdef UINT_FAST64_MAX
             (tenth_thousand<re_std::philox4x64>("3409172418970261260"))  &&
    #endif
             (tenth_thousand<engine_type>("1955073260")) );
#else
    return true;
#endif
}

/*
tests_random_seeds
  seed_seq, and starting an engine.
  Tests the following:
  - the words of three numbers, and of none
  - the numbers given back
  - an engine started from a sequence, made or seeded, and from a number
  - a zero that would stay one
*/
static
bool
tests_random_seeds()
{
    const int           numbers[3] = { 1, 2, 3 };
    re_std::seed_seq    sequence(numbers, numbers + 3);
    re_std::seed_seq    empty;
    re_std::uint_least32_t words[4] = { 0u, 0u, 0u, 0u };
    unsigned long       wide[4]     = { 0u, 0u, 0u, 0u };
    std::vector<int>    back;
    re_std::mt19937     made(sequence);
    re_std::mt19937     seeded;
    re_std::mt19937     numbered(42u);
    re_std::minstd_rand zero(0u);
    re_std::minstd_rand one(1u);
    bool                passed = true;

    sequence.generate(words, words + 4);
    sequence.generate(wide, wide + 4);
    sequence.generate(words, words);
    sequence.param(std::back_inserter(back));
    seeded.seed(sequence);
    passed = ( (words[0] == 2494033729u)    &&
               (words[1] == 3915881101u)    &&
               (words[2] == 1602617867u)    &&
               (words[3] == 764004082u)     &&
               (wide[3] == 764004082u)      &&
               (sequence.size() == 3u)      &&
               (empty.size() == 0u)         &&
               (back.size() == 3u)          &&
               (back[2] == 3)               &&
               (made == seeded)             &&
               (made() == 1710881851u)      &&
               (numbered() == 1608637542u)  &&
               (zero == one) );
    seeded.seed(42u);
    static_cast<void>(seeded());
    passed = ( (passed) &&
               (seeded == numbered) );
    seeded.seed();

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    re_std::seed_seq listed = { 1, 2, 3 };
    re_std::mt19937  from_list(listed);

    static_cast<void>(from_list());
    passed = ( (passed) &&
               (from_list == made) );
#endif

    return ( (passed) &&
             (seeded == re_std::mt19937()) );
}

/*
tests_random_adaptors
  The three adaptors with parameters of their own.
  Tests the following:
  - independent_bits_engine, of a range that is no power of two, stays within
    its bits, and of a power of two gives the engine's own
  - discard_block_engine gives the first of every block
  - shuffle_order_engine of one place gives the engine's numbers in order
  - base, and each made from an engine
*/
static
bool
tests_random_adaptors()
{
    typedef re_std::independent_bits_engine<re_std::minstd_rand, 16u,
                                            unsigned int> bits_type;
    typedef re_std::independent_bits_engine<re_std::mt19937, 32u,
                                            unsigned int> same_type;
    typedef re_std::discard_block_engine<re_std::minstd_rand, 5u, 2u>
        block_type;
    typedef re_std::shuffle_order_engine<re_std::minstd_rand, 1u> order_type;

    re_std::mt19937     twister(9u);
    re_std::minstd_rand small(9u);
    re_std::minstd_rand behind(9u);
    bits_type           bits;
    same_type           same(twister);
    block_type          block(small);
    order_type          order(small);
    unsigned int        all    = 0u;
    bool                passed = ( (same.base() == twister)  &&
                                   (block.base() == small)   &&
                                   ((bits_type::max)() == 65535u) );

    for (int i = 0; i < 2000; ++i)
    {
        all    |= bits();
        passed  = ( (passed) &&
                    (same() == twister()) );
    }

    for (int i = 0; i < 100; ++i)
    {
        passed = ( (passed)              &&
                   (block() == small())  &&
                   (block() == small()) );
        small.discard(3u);
    }

    // the table's one number is the engine's next but one
    static_cast<void>(behind());

    for (int i = 0; i < 100; ++i)
    {
        static_cast<void>(order());
    }

    return ( (passed)         &&
             (all == 65535u)  &&
             (order.base() != behind) );
}

/*
tests_random_canonical
  generate_canonical.
  Tests the following:
  - the values of minstd_rand, whose range is no power of two, in one word and
    in more
  - a range of three, with a draw past the last whole part
  - no result is 1, though every draw is the largest
  - fewer digits than the type has, and none
*/
static
bool
tests_random_canonical()
{
    re_std::minstd_rand small;
    re_std::minstd_rand wide;
    of_three            three;
    all_ones            ones;
    // variables, which round to a double where a literal may not: x87
    const double        small_first  = 0.085198852567970107;
    const double        small_second = 0.89335611179996144;
    const double        first  = re_std::generate_canonical<double, 53>(small);
    const double        second = re_std::generate_canonical<double, 53>(small);
    const long double   whole  =
        re_std::generate_canonical<long double, 64>(wide);
    const double        few    = re_std::generate_canonical<double, 2>(three);
    const float         top    = re_std::generate_canonical<float, 99>(ones);
    const double        most   = re_std::generate_canonical<double, 53>(ones);

    return ( (first == small_first)                    &&
             (second == small_second)                  &&
             ( (re_std::numeric_limits<long double>::digits < 64)  ||
               (whole == (11092997615986103340.0L /
                          18446744073709551616.0L)) )  &&
             // draws 1 and 2, 1 + 2 3 = 7 of 9, over 9 / 4 = 2 parts
             (few == 0.75)                             &&
             (top < 1.0f)                              &&
             (top > 0.9999999f)                        &&
             (most < 1.0)                              &&
             (re_std::generate_canonical<double, 0>(small) == 0.0) );
}

/*
tests_random_sequences
  What each distribution makes of one engine, the same everywhere.
  Tests the following:
  - eight numbers of each that gives whole ones
  - four of each that gives real ones
*/
static
bool
tests_random_sequences()
{
    typedef re_std::uniform_int_distribution<int>           die;
    typedef re_std::geometric_distribution<int>             geometric;
    typedef re_std::binomial_distribution<int>              binomial;
    typedef re_std::negative_binomial_distribution<int>     negative;
    typedef re_std::poisson_distribution<int>               poisson;
    typedef re_std::discrete_distribution<int>              discrete;
    typedef re_std::uniform_real_distribution<double>       uniform;
    typedef re_std::piecewise_constant_distribution<double> steps;
    typedef re_std::piecewise_linear_distribution<double>   lines;

    const double weights[4] = { 5.0, 0.0, 3.0, 2.0 };
    const double bounds[4]  = { 0.0, 18.0, 65.0, 100.0 };
    const double heights[4] = { 20.0, 60.0, 20.0, 5.0 };

    const long dice[8]      = { 3, 5, 6, 2, 5, 5, 4, 4 };
    const long rain[8]      = { 0, 1, 0, 0, 0, 1, 0, 0 };
    const long misses[8]    = { 15, 1, 14, 8, 5, 0, 5, 3 };
    const long few[8]       = { 3, 7, 2, 7, 4, 3, 3, 5 };
    const long many[8]      = { 686, 687, 702, 702, 718, 730, 704, 723 };
    const long failures[8]  = { 9, 7, 9, 9, 5, 11, 10, 3 };
    const long rare[8]      = { 4, 7, 1, 7, 4, 5, 7, 8 };
    const long often[8]     = { 109, 109, 98, 99, 88, 79, 97, 84 };
    const long prizes[8]    = { 2, 0, 2, 2, 0, 0, 0, 0 };

    const double even[4]    = { 2.1861719371513835, -0.26626084842652631,
                                2.1187639904506446, 1.3874006463202257 };
    const double wait[4]    = { 0.79615026070616479, 0.10132425095109057,
                                0.75636208089512202, 0.45422348932253775 };
    const double gamma[4]   = { 8.1951939055311396, 5.0836377518983484,
                                6.381756404034804, 7.1417012473295785 };
    const double small[4]   = { 2.6944864160208231, 0.032069745511367147,
                                2.8332248694231388, 1.7226680325326822 };
    const double life[4]    = { 1261.8639076431061, 450.16497187384664,
                                1229.9285189758973, 953.12484945314247 };
    const double flood[4]   = { 2.7674100803306048, 3.7981411592365553,
                                2.7930439469581376, 3.0480093771371743 };
    const double bell[4]    = { 0.7541958585723858, -1.2384041743047756,
                                -0.52758006349078246, 0.30201171692277246 };
    const double size[4]    = { 1.4580470878905654, 0.53837384166346225,
                                0.76813480665029576, 1.1630034714727919 };
    const double misfit[4]  = { 5.6844809473150075, 3.1367640211827901,
                                4.1755121862833127, 4.8006877412238014 };
    const double hit[4]     = { 1.3454086701062189, -1.538790997076849,
                                1.2064059368260029, 0.3140141981814854 };
    const double ratio[4]   = { 1.545130022613165, 0.90580336205388323,
                                1.5100736953538498, 0.85422612537172438 };
    const double error[4]   = { 1.0999676759676986, -0.84935390582128978,
                                0.064590648227672368, -1.0892578295546427 };
    const double age[4]     = { 26.621435030988316, 46.051957594262653,
                                22.698821265560515, 33.684304741376607 };
    const double curve[4]   = { 24.003216304321825, 40.195072858565339,
                                21.205417743793731, 29.373649239018661 };

    // the whole ones, and then the real
    bool same = ( (whole_numbers(die(1, 6), dice))             &&
                  (whole_numbers(re_std::bernoulli_distribution(0.3),
                                 rain))                        &&
                  (whole_numbers(geometric(0.1), misses))      &&
                  (whole_numbers(binomial(20, 0.2), few))      &&
                  (whole_numbers(binomial(1000, 0.7), many))   &&
                  (whole_numbers(negative(5, 0.5), failures))  &&
                  (whole_numbers(poisson(4.5), rare))          &&
                  (whole_numbers(poisson(100.0), often))       &&
                  (whole_numbers(discrete(weights, weights + 4), prizes)) );

    same = ( (same)                                    &&
             (real_numbers(uniform(-1.0, 3.0), even))  &&
             (real_numbers(re_std::exponential_distribution<double>(2.0),
                           wait))                      &&
             (real_numbers(re_std::gamma_distribution<double>(3.0, 2.0),
                           gamma))                     &&
             (real_numbers(re_std::gamma_distribution<double>(0.3, 2.0),
                           small))                     &&
             (real_numbers(re_std::weibull_distribution<double>(2.0,
                                                                1000.0),
                           life))                      &&
             (real_numbers(re_std::extreme_value_distribution<double>(
                               3.0, 0.5),
                           flood)) );
    same = ( (same)                                                       &&
             (real_numbers(re_std::normal_distribution<double>(), bell))  &&
             (real_numbers(re_std::lognormal_distribution<double>(0.0,
                                                                  0.5),
                           size))                                         &&
             (real_numbers(re_std::chi_squared_distribution<double>(4.0),
                           misfit))                                       &&
             (real_numbers(re_std::cauchy_distribution<double>(), hit))   &&
             (real_numbers(re_std::fisher_f_distribution<double>(5.0,
                                                                 10.0),
                           ratio))                                        &&
             (real_numbers(re_std::student_t_distribution<double>(9.0),
                           error)) );

    return ( (same)                                                   &&
             (real_numbers(steps(bounds, bounds + 4, heights), age))  &&
             (real_numbers(lines(bounds, bounds + 4, heights), curve)) );
}

/*
tests_random_moments
  The distributions' means and variances, from another engine, and the members
  each has.
*/
static
bool
tests_random_moments()
{
    typedef re_std::uniform_int_distribution<short>     narrow;
    typedef re_std::uniform_int_distribution<unsigned>  every;
    typedef re_std::binomial_distribution<long>         binomial;
    typedef re_std::negative_binomial_distribution<int> negative;
    typedef re_std::gamma_distribution<float>           gamma;

    // of whole numbers, of times and sizes, and about the normal
    const bool whole = (
        (moments(narrow(-3, 3), 0.0, 4.0, 1.8))                           &&
        (moments(every(), 2147483647.5, 1537228672809129301.25, 1.8))     &&
        (moments(re_std::bernoulli_distribution(0.3), 0.3, 0.21, 1.77))   &&
        (moments(re_std::geometric_distribution<int>(0.25), 3.0, 12.0,
                 9.1))                                                    &&
        (moments(binomial(12, 0.9), 10.8, 1.08, 3.5))                     &&
        (moments(binomial(5000, 0.4), 2000.0, 1200.0, 3.0))               &&
        (moments(negative(5, 0.5), 5.0, 10.0, 4.3))                       &&
        (moments(re_std::poisson_distribution<int>(2.5), 2.5, 2.5, 3.4))  &&
        (moments(re_std::poisson_distribution<long>(1.0e6), 1.0e6, 1.0e6,
                 3.0)) );
    const bool times = (
        (moments(re_std::uniform_real_distribution<float>(-1.0f, 3.0f),
                 1.0, 16.0 / 12.0, 1.8))                          &&
        (moments(re_std::exponential_distribution<double>(2.0), 0.5,
                 0.25, 9.0))                                      &&
        (moments(gamma(0.5f, 2.0f), 1.0, 2.0, 15.0))              &&
        (moments(re_std::weibull_distribution<double>(2.0, 1.0),
                 0.88622692545275801, 0.21460183660255169, 3.3))  &&
        (moments(re_std::extreme_value_distribution<double>(3.0, 0.5),
                 3.2886078324507664, 0.41123351671205661, 5.4)) );
    const bool normal = (
        (moments(re_std::normal_distribution<long double>(-1.0L, 3.0L),
                 -1.0, 9.0, 3.0))                                &&
        (moments(re_std::lognormal_distribution<double>(0.0, 0.5),
                 1.1331484530668263, 0.36469513600553494, 8.9))  &&
        (moments(re_std::chi_squared_distribution<double>(4.0), 4.0, 8.0,
                 6.0))                                           &&
        (moments(re_std::fisher_f_distribution<double>(10.0, 30.0),
                 30.0 / 28.0, 0.33553388364694637, 5.0))         &&
        (moments(re_std::student_t_distribution<double>(12.0), 0.0, 1.2,
                 3.8)) );

    return ( (whole)  &&
             (times)  &&
             (normal) );
}

/*
tests_random_weights
  The three distributions made of weights.
  Tests the following:
  - a weight of 0, at the end and the beginning, is never drawn
  - weights scaled, and none
  - a function's values as weights
  - bounds and densities given out, and too few bounds
  - a text that is no distribution
*/
static
bool
tests_random_weights()
{
    typedef re_std::discrete_distribution<int>              discrete;
    typedef re_std::piecewise_constant_distribution<double> steps;
    typedef re_std::piecewise_linear_distribution<double>   lines;

    const double        weights[4] = { 0.0, 0.1, 0.2, 0.0 };
    const double        bounds[3]  = { 1.0, 2.0, 4.0 };
    const double        heights[3] = { 1.0, 3.0, 0.0 };
    const double        three_fifths = 0.6;
    all_ones            ones;
    re_std::mt19937     engine;
    discrete            choice(weights, weights + 4);
    const discrete      none(weights, weights);
    const discrete      squares(4u, 0.0, 4.0, square());
    steps               stair(bounds, bounds + 3, heights);
    const steps         plain(bounds, bounds + 1, heights);
    lines               curve(bounds, bounds + 3, heights);
    const lines         parabola(2u, 0.0, 2.0, square());
    std::istringstream  broken("0");
    discrete            kept(choice);
    bool                passed = ( (choice.probabilities().size() == 4u)  &&
                                   (choice.probabilities()[0] == 0.0)     &&
                                   ((choice.max)() == 3)                  &&
                                   // the last that can be, for the largest unit
                                   (choice(ones) == 2)                    &&
                                   (none.probabilities().size() == 1u)    &&
                                   (none.probabilities()[0] == 1.0)       &&
                                   (none == discrete()) );

    broken >> kept;

    for (int i = 0; i < 2000; ++i)
    {
        const int    drawn = choice(engine);
        const double step  = stair(engine);
        const double line  = curve(engine);

        passed = ( (passed)       &&
                   (drawn >= 1)   &&
                   (drawn <= 2)   &&
                   (step >= 1.0)  &&
                   (step < 4.0)   &&
                   (line >= 1.0)  &&
                   (line < 4.0) );
    }

    return ( (passed)                                &&
             (broken.fail())                         &&
             (kept == choice)                        &&
             // the squares of 1/2, 3/2, 5/2 and 7/2 sum to 21
             (re_std::fabs(squares.probabilities()[3] - (12.25 / 21.0)) <
              1.0e-15)                               &&
             (stair.intervals().size() == 3u)        &&
             (stair.densities().size() == 2u)        &&
             (stair.densities()[0] == 0.25)          &&
             (stair.densities()[1] == 0.375)         &&
             ((stair.min)() == 1.0)                  &&
             ((stair.max)() == 4.0)                  &&
             (plain == steps())                      &&
             (plain.densities()[0] == 1.0)           &&
             (curve.densities().size() == 3u)        &&
             // the area is (1 + 3) / 2 + 2 (3 + 0) / 2
             (curve.densities()[1] == three_fifths)  &&
             (parabola.intervals()[1] == 1.0)        &&
             (re_std::fabs(parabola.densities()[2] - (4.0 / 3.0)) <
              1.0e-15) );
}

/*
tests_random_edges
  Parameters at the ends of what is allowed.
  Tests the following:
  - a range of one number, and of every number of a type
  - a bound that a + (b - a) u would round up to
  - probabilities of 0 and 1
  - a number the type cannot hold, drawn again
*/
static
bool
tests_random_edges()
{
    typedef re_std::numeric_limits<long>              limits;
    typedef re_std::uniform_int_distribution<long>    whole;
    typedef re_std::uniform_real_distribution<float>  real;
    typedef re_std::geometric_distribution<short>     geometric;
    typedef re_std::binomial_distribution<int>        binomial;

    re_std::mt19937 engine;
    const float     next     = 1.0f + re_std::numeric_limits<float>::epsilon();
    whole           one(5L, 5L);
    whole           all((limits::min)(), (limits::max)());
    real            tight(1.0f, next);
    real            point(2.0f, 2.0f);
    geometric       rare(1.0e-6);
    binomial        never(1000000, 0.0);
    binomial        always(1000000, 1.0);
    re_std::bernoulli_distribution no(0.0);
    re_std::bernoulli_distribution yes(1.0);
    bool            negative = false;
    bool            positive = false;
    bool            passed   = true;

    for (int i = 0; i < 500; ++i)
    {
        const long drawn = all(engine);

        negative = ( (negative) ||
                     (drawn < 0L) );
        positive = ( (positive) ||
                     (drawn > 0L) );
        passed   = ( (passed)                     &&
                     (one(engine) == 5L)          &&
                     (tight(engine) == 1.0f)      &&
                     (point(engine) == 2.0f)      &&
                     (rare(engine) >= 0)          &&
                     (never(engine) == 0)         &&
                     (always(engine) == 1000000)  &&
                     (!no(engine))                &&
                     (yes(engine)) );
    }

    return ( (passed)    &&
             (negative)  &&
             (positive) );
}

/*
tests_random_device
  random_device, where there is one.
  Tests the following:
  - eight numbers that are not all the same
  - a source by name, and one that does not exist
*/
static
bool
tests_random_device()
{
#if RE_STD_HAS_RANDOM_DEVICE
    re_std::random_device device;
    const unsigned int    first  = device();
    bool                  varied = false;
    bool                  thrown = false;

    for (int i = 0; i < 7; ++i)
    {
        varied = ( (device() != first) ||
                   (varied) );
    }

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            re_std::random_device missing("no such device");

            // Windows has one source, by any name
            #ifdef _WIN32
                thrown = true;
            #endif
        }
        catch (const std::runtime_error&)
        {
            thrown = true;
        }
    #else
        thrown = true;
    #endif

    return ( (varied)                  &&
             (thrown)                  &&
             (device.entropy() > 0.0)  &&
             ((re_std::random_device::min)() == 0u) );
#else
    return true;
#endif
}

/*
tests_random_ranges
  ranges::generate_random, from C++11.
  Tests the following:
  - a range, and one between two places, from an engine
  - the same from a distribution
  - a generator with a generate_random of its own
*/
static
bool
tests_random_ranges()
{
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // filler
    //   class: a generator that fills a range itself, with sevens.
    struct filler : re_std::mt19937
    {
        void
        generate_random(
            std::vector<unsigned long>& _range
        )
        {
            _range.assign(_range.size(), 7u);
        }
    };

    std::vector<unsigned long>            words(5u);
    int                                   dice[4] = { 0, 0, 0, 0 };
    re_std::mt19937                       engine(42u);
    re_std::mt19937                       alone(42u);
    re_std::uniform_int_distribution<int> die(1, 6);
    filler                                own;
    bool passed = (re_std::ranges::generate_random(words, engine) ==
                   words.end());

    for (std::size_t i = 0u; i < words.size(); ++i)
    {
        passed = ( (passed) &&
                   (words[i] == alone()) );
    }

    engine.seed(42u);
    re_std::ranges::generate_random(dice, dice + 2, engine, die);
    re_std::ranges::generate_random(words.begin(), words.begin() + 1, alone);
    engine.seed(42u);
    re_std::ranges::generate_random(dice, engine, die);
    re_std::ranges::generate_random(words, own);

    return ( (passed)        &&
             (dice[0] == 3)  &&
             (dice[3] == 2)  &&
             (words[4] == 7u) );
#else
    return true;
#endif
}

#if RE_STD_TEST_CONSTANT

    // tenth_of
    //   function: an engine's _count-th number, for a constant expression.
    template<typename Engine>
    constexpr
    typename Engine::result_type
    number_of(
        int _count
    )
    {
        Engine engine;

        for (int i = 1; i < _count; ++i)
        {
            static_cast<void>(engine());
        }

        return engine();
    }

    // draw_of
    //   function: a distribution's first number from mt19937(42), the same.
    template<typename Distribution>
    constexpr
    typename Distribution::result_type
    draw_of(
        Distribution _distribution
    )
    {
        re_std::mt19937 engine(42u);

        return _distribution(engine);
    }

    static_assert(number_of<re_std::minstd_rand>(3) == 1291394886u,
                  "minstd_rand in a constant expression");
    static_assert(number_of<re_std::mt19937>(2) == 581869302u,
                  "mt19937 in a constant expression");
    static_assert(number_of<re_std::philox4x32>(1) != 0u,
                  "philox4x32 in a constant expression");
    static_assert(number_of<re_std::ranlux24>(24) < 16777216u,
                  "ranlux24 in a constant expression");
    static_assert(number_of<re_std::knuth_b>(2) > 0u,
                  "knuth_b in a constant expression");
    static_assert(draw_of(re_std::uniform_int_distribution<int>(1, 6)) == 3,
                  "a die in a constant expression");
    static_assert(draw_of(re_std::poisson_distribution<int>(4.5)) == 4,
                  "a Poisson number in a constant expression");
    static_assert(draw_of(re_std::poisson_distribution<int>(100.0)) == 109,
                  "a larger one in a constant expression");
    static_assert(draw_of(re_std::binomial_distribution<int>(1000, 0.7)) == 686,
                  "a binomial number in a constant expression");

#endif  // RE_STD_TEST_CONSTANT

/*
tests_random_constant
  Constant expressions, from C++14.
  Tests the following:
  - each distribution's first number as a constant, against run time's
*/
static
bool
tests_random_constant()
{
#if RE_STD_TEST_CONSTANT
    constexpr double wait =
        draw_of(re_std::exponential_distribution<double>(2.0));
    constexpr double bell = draw_of(re_std::normal_distribution<double>());
    constexpr double gamma =
        draw_of(re_std::gamma_distribution<double>(0.3, 2.0));
    constexpr double hit = draw_of(re_std::cauchy_distribution<double>());

    return ( (re_std::fabs(wait - 0.79615026070616479) < 1.0e-14)  &&
             (re_std::fabs(bell - 0.7541958585723858) < 1.0e-14)   &&
             (re_std::fabs(gamma - 2.6944864160208231) < 1.0e-14)  &&
             (re_std::fabs(hit - 1.3454086701062189) < 1.0e-14) );
#else
    return true;
#endif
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
        { "engines",   &tests_random_engines },
        { "philox",    &tests_random_philox },
        { "seeds",     &tests_random_seeds },
        { "adaptors",  &tests_random_adaptors },
        { "canonical", &tests_random_canonical },
        { "sequences", &tests_random_sequences },
        { "moments",   &tests_random_moments },
        { "weights",   &tests_random_weights },
        { "edges",     &tests_random_edges },
        { "device",    &tests_random_device },
        { "ranges",    &tests_random_ranges },
        { "constant",  &tests_random_constant }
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

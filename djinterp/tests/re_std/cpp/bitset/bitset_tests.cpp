/*******************************************************************************
* djinterp [re_std]                                             bitset_tests.cpp
*
*   re_std::bitset against std::bitset: the same operations on both, at widths
* that are less than a word, a word, one more, and several, and the same bits,
* counts, conversions and exceptions wanted after each. In DTest's C face, so
* that it runs at each level the header has code for.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/bitset/bitset_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <bitset>     // std::bitset
#include <cstddef>    // std::size_t
#include <random>     // std::mt19937
#include <stdexcept>  // std::overflow_error, std::invalid_argument
#include <string>     // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/bitset/bitset.hpp"  // re_std::bitset


NS_DJINTERP
NS_TESTING

namespace
{
    // same
    //   function: whether the two hold the same bits, and say the same of them.
    template<std::size_t N>
    bool
    same(
        const re_std::bitset<N>& _ours,
        const std::bitset<N>&    _theirs
    )
    {
        for (std::size_t i = 0u; i < N; ++i)
        {
            if (_ours[i] != _theirs[i])
            {
                return false;
            }
        }

        return ( (_ours.count() == _theirs.count())  &&
                 (_ours.any() == _theirs.any())      &&
                 (_ours.none() == _theirs.none())    &&
                 (_ours.all() == _theirs.all()) );
    }

    // outcome
    //   function: what a conversion gives: the value as text, or which
    // exception it threw.
    template<typename Bits>
    std::string
    outcome(
        const Bits& _bits,
        bool        _wide
    )
    {
        try
        {
            return _wide
                   ? std::to_string(_bits.to_ullong())
                   : std::to_string(_bits.to_ulong());
        }
        catch (const std::overflow_error&)
        {
            return "overflow";
        }
        catch (...)
        {
            return "another";
        }
    }

    // operated
    //   function: a thousand random operations on both, compared after each.
    template<std::size_t N>
    bool
    operated()
    {
        std::mt19937      random(static_cast<unsigned int>(N));
        re_std::bitset<N> ours;
        std::bitset<N>    theirs;

        for (int step = 0; step < 1000; ++step)
        {
            const std::size_t        at    = random() % N;
            const std::size_t        shift = random() % (N + 3u);
            const unsigned long long value =
                (static_cast<unsigned long long>(random()) << 32) | random();
            const re_std::bitset<N>  our_mask(value);
            const std::bitset<N>     their_mask(value);

            switch (random() % 11u)
            {
                case 0u:
                    ours.set(at);
                    theirs.set(at);
                    break;
                case 1u:
                    ours.reset(at);
                    theirs.reset(at);
                    break;
                case 2u:
                    ours.flip(at);
                    theirs.flip(at);
                    break;
                case 3u:
                    ours.flip();
                    theirs.flip();
                    break;
                case 4u:
                    ours   <<= shift;
                    theirs <<= shift;
                    break;
                case 5u:
                    ours   >>= shift;
                    theirs >>= shift;
                    break;
                case 6u:
                    ours   |= our_mask;
                    theirs |= their_mask;
                    break;
                case 7u:
                    ours   ^= our_mask;
                    theirs ^= their_mask;
                    break;
                case 8u:
                    ours   = ours & ~our_mask;
                    theirs = theirs & ~their_mask;
                    break;
                case 9u:
                    ours[at]   = !ours[at];
                    theirs[at] = !theirs[at];
                    break;
                default:
                    ours   = (ours << shift) | (our_mask >> (at / 2u));
                    theirs = (theirs << shift) | (their_mask >> (at / 2u));
                    break;
            }

            if ( (!same(ours, theirs))                           ||
                 (outcome(ours, true) != outcome(theirs, true))  ||
                 (outcome(ours, false) != outcome(theirs, false)) )
            {
                return false;
            }
        }

        return true;
    }

    // read
    //   function: strings of every length up to twice the width, read by both.
    template<std::size_t N>
    bool
    read()
    {
        std::mt19937 random(static_cast<unsigned int>(N) + 1u);

        for (std::size_t length = 0u; length <= (2u * N); ++length)
        {
            std::string text;

            for (std::size_t i = 0u; i < length; ++i)
            {
                text += ((random() % 2u) == 0u) ? '0' : '1';
            }

            if (!same(re_std::bitset<N>(text.c_str()), std::bitset<N>(text)))
            {
                return false;
            }
        }

        return true;
    }
}

/*
tests_bitset_operations
  Tests the following:
  - set, reset, flip, the shifts and the bitwise operators, and a bit's
    reference, at six widths
  - to_ulong and to_ullong give the same value, or throw overflow_error where
    std's do
*/
bool
tests_bitset_operations()
{
    D_TEST_REQUIRE(operated<1u>());
    D_TEST_REQUIRE(operated<7u>());
    D_TEST_REQUIRE(operated<64u>());
    D_TEST_REQUIRE(operated<65u>());
    D_TEST_REQUIRE(operated<128u>());
    D_TEST_REQUIRE(operated<200u>());

    return true;
}

/*
tests_bitset_strings
  Tests the following:
  - a string shorter than the width, as long, and longer, of which the first
    characters are read
  - a character that is neither digit is refused, past the width too
*/
bool
tests_bitset_strings()
{
    int refused = 0;

    D_TEST_REQUIRE(read<1u>());
    D_TEST_REQUIRE(read<8u>());
    D_TEST_REQUIRE(read<64u>());
    D_TEST_REQUIRE(read<70u>());

    for (const char* const text : { "1021", "x", "00001x" })
    {
        try
        {
            (void)re_std::bitset<4u>(text);
        }
        catch (const std::invalid_argument&)
        {
            ++refused;
        }
    }

    D_TEST_REQUIRE(refused == 3);

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_bitset_operations,
                    "each operation on both, at six widths"),
        D_TEST_CASE(tests_bitset_strings,
                    "strings shorter than the width, as long, and longer")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "bitset",
          "re_std::bitset against std::bitset",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "bitset",
        "a set of N bits, as std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std::bitset",
                              modules,
                              1);
}

/*******************************************************************************
* djinterp [re_std]                                             bitset_tests.cpp
*
* Tests of what re_std's <bitset> has to do with text.
*
*   A bitset is made from strings, views and arrays, longer than it and shorter,
* with characters of their own for the bits, and is written and read again.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/bitset/bitset_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// std
#include <cstdio>     // printf
#include <iomanip>    // setw
#include <sstream>    // istringstream, ostringstream
#include <stdexcept>  // invalid_argument, out_of_range, overflow_error
// re_std
#include "../../../../../inc/re_std/cpp/bitset/bitset"  // tested here


namespace
{
    // bits
    //   type: the bitset most tests use.
    typedef re_std::bitset<6> bits;

    /**
     * @brief Tests the bitsets made from text.
     *
     * @return true if each has the bits the text says.
     */
    bool from_text()
    {
        const re_std::string      text("xx101101");
        const re_std::string_view view("0110");
        bool                      passed = true;

        passed = passed && (bits(text, 2u).to_ulong() == 45u);
        passed = passed && (bits(text, 2u, 3u).to_ulong() == 5u);
        passed = passed && (bits(view).to_ulong() == 6u);
        passed = passed && (bits(view, 1u, 1u).to_ulong() == 1u);
        passed = passed && (bits("10").to_ulong() == 2u);
        passed = passed && (bits("10x", 2u).to_ulong() == 2u);
        passed = passed && (bits(".#.#", 4u, '.', '#').to_ulong() == 5u);
        passed = passed && (bits(L"11").to_ulong() == 3u);

        // of a text too long, the characters it begins with
        passed = passed && (bits("11110000").to_ulong() == 60u);
        passed = passed && (re_std::bitset<70>("1").test(0u));
        passed = passed && (bits(0).none());

        return passed;
    }

    /**
     * @brief Tests the text of a bitset.
     *
     * @return true if it is right, and reads as the same bitset.
     */
    bool to_text()
    {
        const bits           a(45u);
        re_std::bitset<130u> b;
        bool                 passed = true;

        b.set(129u).set(64u).set(0u);
        passed = passed && (a.to_string() == "101101");
        passed = passed && (a.to_string('.', '#') == "#.##.#");
        passed = passed && (a.to_string<wchar_t>() == L"101101");
        passed = passed && (b.to_string().size() == 130u);
        passed = passed && (re_std::bitset<130u>(b.to_string()) == b);

        return passed;
    }

    /**
     * @brief Tests a bitset with std's streams.
     *
     * @return true if what is written and read is right.
     */
    bool streams()
    {
        std::ostringstream out;
        std::istringstream in(" 10110111 01x");
        bits               a;
        bool               passed = true;

        out << std::setw(8) << bits(5u) << '|';
        passed = passed && (out.str() == "  000101|");
        in >> a;
        passed = passed && (a.to_ulong() == 45u);
        in >> a;
        passed = passed && (a.to_ulong() == 3u) && (in.good());
        in >> a;
        passed = passed && (a.to_ulong() == 1u) && (in.good());
        in >> a;
        passed = passed && (in.fail()) && (a.none()) && (in.peek() == EOF);
        in.clear();
        passed = passed && (in.get() == 'x');

        return passed;
    }

    /**
     * @brief Tests what is thrown.
     *
     * @return true if each error is the standard's.
     */
    bool errors()
    {
        int thrown = 0;

#if RE_STD_HAS_EXCEPTIONS
        try
        {
            static_cast<void>(bits("0120"));
        }
        catch (const std::invalid_argument&)
        {
            ++thrown;
        }

        // looked at, though it is past the bits
        try
        {
            static_cast<void>(bits("000000x"));
        }
        catch (const std::invalid_argument&)
        {
            ++thrown;
        }

        try
        {
            static_cast<void>(bits(re_std::string("01"), 3u));
        }
        catch (const std::out_of_range&)
        {
            ++thrown;
        }

        try
        {
            re_std::bitset<80> wide;

            wide.set(70u);
            static_cast<void>(wide.to_ullong());
        }
        catch (const std::overflow_error&)
        {
            ++thrown;
        }
#else
        thrown = 4;
#endif

        return (thrown == 4);
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    static_assert(re_std::bitset<4>("0110").to_string() == "0110",
                  "a bitset's text may be used in a constant expression");
#endif

    /**
     * @brief Reports a test.
     *
     * @param[in] _name    its name.
     * @param[in] _passed  whether it passed.
     * @return 1 if it failed, 0 if not.
     */
    int report(
        const char* _name,
        bool        _passed
    )
    {
        std::printf("%-12s %s\n", _name, _passed ? "passed" : "FAILED");

        return _passed ? 0 : 1;
    }
}

int main()
{
    int failed = 0;

    failed += report("from_text", from_text());
    failed += report("to_text", to_text());
    failed += report("streams", streams());
    failed += report("errors", errors());

    return failed;
}

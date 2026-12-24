/*******************************************************************************
* djinterp [re_std]                                           charconv_tests.cpp
*
* Tests of re_std's <charconv>.
*
*   The characters expected are written out, among them the values that are hard
* to write or to read: the greatest, the least, a half between two, and those
* other libraries have had wrong. Then values from all over the three types go
* out and come back, the fast paths are held to the exact ones, and each text is
* written into every room there may be, from none to enough.
*
*   Standalone until re_std's C++ suites have a home of their own: it has a
* main, prints one line a test, and returns the number that failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/re_std/cpp/charconv/charconv_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// std
#include <climits>  // INT_MAX, INT_MIN, LONG_MIN, UCHAR_MAX
#include <cstddef>  // size_t
#include <cstdio>   // printf
#include <cstring>  // memcmp, memset, strlen
#include <string>   // string
// re_std
#include "../../../../../inc/re_std/cpp/charconv/charconv"  // tested here
#include "../../../../../inc/re_std/cpp/limits/limits"      // numeric_limits


namespace
{
    // format
    //   type: a notation's short name.
    typedef re_std::chars_format format;

    /**
     * @brief Writes a value with room enough.
     *
     * @param[in] _value  the value.
     * @return the text.
     */
    template<typename Number>
    std::string text_of(
        Number _value
    )
    {
        char                          text[64];
        const re_std::to_chars_result end =
            re_std::to_chars(text, text + 64, _value);

        return (end.ec == re_std::errc()) ? std::string(text, end.ptr)
                                          : std::string("too long");
    }

    /**
     * @brief Writes a value in one notation, with room enough.
     *
     * @param[in] _value   the value.
     * @param[in] _format  the notation.
     * @return the text.
     */
    template<typename Float>
    std::string text_of(
        Float  _value,
        format _format
    )
    {
        static char                   text[2000];
        const re_std::to_chars_result end =
            re_std::to_chars(text, text + 2000, _value, _format);

        return (end.ec == re_std::errc()) ? std::string(text, end.ptr)
                                          : std::string("too long");
    }

    /**
     * @brief Writes a value with a precision, with room enough.
     *
     * @param[in] _value      the value.
     * @param[in] _format     the notation.
     * @param[in] _precision  the precision.
     * @return the text.
     */
    template<typename Float>
    std::string text_of(
        Float  _value,
        format _format,
        int    _precision
    )
    {
        static char                   text[2000];
        const re_std::to_chars_result end =
            re_std::to_chars(text, text + 2000, _value, _format, _precision);

        return (end.ec == re_std::errc()) ? std::string(text, end.ptr)
                                          : std::string("too long");
    }

    /**
     * @brief Reads a text, and tells whether all went as expected.
     *
     * @param[in] _text      the text.
     * @param[in] _expected  the value to come of it.
     * @param[in] _length    how much of the text is the number.
     * @param[in] _format    the notation.
     * @return true if so.
     */
    template<typename Float>
    bool reads(
        const char* _text,
        Float       _expected,
        std::size_t _length,
        format      _format = format::general
    )
    {
        Float                           value = static_cast<Float>(77);
        const re_std::from_chars_result end  =
            re_std::from_chars(_text, _text + std::strlen(_text), value,
                               _format);

        return ( (end.ec == re_std::errc())      &&
                 (end.ptr == (_text + _length))  &&
                 (value == _expected) );
    }

    /**
     * @brief Tests that a text is refused, and the value left alone.
     *
     * @param[in] _text    the text.
     * @param[in] _format  the notation.
     * @return true if it is.
     */
    bool refuses(
        const char* _text,
        format      _format = format::general
    )
    {
        double                          value = 77.0;
        const re_std::from_chars_result end   =
            re_std::from_chars(_text, _text + std::strlen(_text), value,
                               _format);

        return ( (end.ec == re_std::errc::invalid_argument)  &&
                 (end.ptr == _text)                          &&
                 (value == 77.0) );
    }

#if RE_STD_HAS_LONG_LONG

    RE_STD_LONG_LONG_DIAG_PUSH

    /**
     * @brief Tests the writing of the widest integers.
     *
     * @return true if each text is right.
     */
    bool widest_out()
    {
        const unsigned long long most = ~static_cast<unsigned long long>(0u);
        const long long          half = static_cast<long long>(most / 2u);

        return ( (text_of(most) == "18446744073709551615")  &&
                 (text_of(half) == "9223372036854775807")   &&
                 (text_of(-half - 1) == "-9223372036854775808") );
    }

    RE_STD_LONG_LONG_DIAG_POP

#endif  // RE_STD_HAS_LONG_LONG

    /**
     * @brief Tests the writing of integers.
     *
     * @return true if each text is right.
     */
    bool integers_out()
    {
        char text[80];
        bool passed = true;

        passed = passed && (text_of(0) == "0") && (text_of(-1) == "-1");
        passed = passed && (text_of(1234567890L) == "1234567890");
        passed = passed && (text_of(static_cast<short>(-300)) == "-300");
        passed = passed && (text_of(static_cast<unsigned char>(200)) == "200");
        passed = passed && (text_of('\0') == "0");

        if ((INT_MAX / 65536) == 32767)
        {
            passed = passed && (text_of(INT_MIN) == "-2147483648");
            passed = passed && (text_of(UINT_MAX) == "4294967295");
            *re_std::to_chars(text, text + 80, INT_MIN, 2).ptr = '\0';
            passed = passed &&
                     (std::string(text) ==
                      "-10000000000000000000000000000000");
            *re_std::to_chars(text, text + 80, UINT_MAX, 36).ptr = '\0';
            passed = passed && (std::string(text) == "1z141z3");
            *re_std::to_chars(text, text + 80, -255, 16).ptr = '\0';
            passed = passed && (std::string(text) == "-ff");
        }

#if RE_STD_HAS_LONG_LONG
        passed = passed && widest_out();
#endif

        // no room, and just enough
        const re_std::to_chars_result none = re_std::to_chars(text, text + 2,
                                                              -12);
        const re_std::to_chars_result all  = re_std::to_chars(text, text + 3,
                                                              -12);

        passed = passed && (none.ec == re_std::errc::value_too_large);
        passed = passed && (none.ptr == (text + 2));
        passed = passed && (all.ec == re_std::errc());

        return passed && (all.ptr == (text + 3));
    }

    /**
     * @brief Tests the reading of integers.
     *
     * @return true if each value, end and error is right.
     */
    bool integers_in()
    {
        const char                text[]  = "-42 apples";
        const char                large[] = "256x";
        const char                least[] = "-128";
        int                       number  = 7;
        unsigned int              natural = 7u;
        unsigned char             small   = 7u;
        signed char               tiny    = 7;
        bool                      passed  = true;
        re_std::from_chars_result end     =
            re_std::from_chars(text, text + 10, number);

        passed  = passed && (end.ec == re_std::errc()) && (number == -42);
        passed  = passed && (end.ptr == (text + 3));
        end     = re_std::from_chars(text, text + 10, natural);
        passed  = passed && (end.ec == re_std::errc::invalid_argument);
        passed  = passed && (end.ptr == text) && (natural == 7u);
        end     = re_std::from_chars(text, text + 1, number);
        passed  = passed && (end.ec == re_std::errc::invalid_argument);
        passed  = passed && (end.ptr == text) && (number == -42);
        end     = re_std::from_chars(large, large + 4, small);
        passed  = passed && (end.ec == re_std::errc::result_out_of_range);
        passed  = passed && (end.ptr == (large + 3)) && (small == 7u);
        end     = re_std::from_chars(least, least + 4, tiny);
        passed  = passed && (end.ec == re_std::errc()) && (tiny == -128);
        end     = re_std::from_chars(least + 1, least + 4, tiny);
        passed  = passed && (end.ec == re_std::errc::result_out_of_range);

        // letters of either case, up to the base
        const char letters[] = "7fFg";

        end    = re_std::from_chars(letters, letters + 4, number, 16);
        passed = passed && (number == 0x7FF) && (end.ptr == (letters + 3));
        end    = re_std::from_chars(letters, letters + 4, number, 8);
        passed = passed && (number == 7) && (end.ptr == (letters + 1));

        return passed;
    }

    /**
     * @brief Tests the shortest texts.
     *
     * @return true if each is right.
     */
    bool shortest()
    {
        bool passed = true;

        passed = passed && (text_of(0.0) == "0") && (text_of(-0.0) == "-0");
        passed = passed && (text_of(0.1) == "0.1");
        passed = passed && (text_of(0.1f) == "0.1");
        passed = passed && (text_of(1.0 / 3.0) == "0.3333333333333333");
        passed = passed && (text_of(1.0f / 3.0f) == "0.33333334");
        passed = passed && (text_of(10000.0) == "10000");
        passed = passed && (text_of(100000.0) == "1e+05");
        passed = passed && (text_of(123456.0) == "123456");
        passed = passed && (text_of(0.001) == "0.001");
        passed = passed && (text_of(0.0001) == "1e-04");
        passed = passed && (text_of(1e23) == "1e+23");
        passed = passed && (text_of(9007199254740993.0) == "9007199254740992");
        passed = passed && (text_of(123456789012345678.0) ==
                            "123456789012345680");
        passed = passed && (text_of(5e-324) == "5e-324");
        passed = passed && (text_of(2.2250738585072014e-308) ==
                            "2.2250738585072014e-308");
        passed = passed && (text_of(1.7976931348623157e308) ==
                            "1.7976931348623157e+308");
        passed = passed && (text_of(9.5367431640625e-07) ==
                            "9.5367431640625e-07");
        passed = passed && (text_of(2.98023223876953125e-8) ==
                            "2.9802322387695312e-08");
        passed = passed && (text_of(16777216.0f) == "16777216");
        passed = passed && (text_of(3.4028235e38f) == "3.4028235e+38");
        passed = passed && (text_of(1.4e-45f) == "1e-45");
        passed = passed && (text_of(8388608.5f) == "8388608");
        passed = passed && (text_of(0.5L) == "0.5");

        return passed && (text_of(-1024.0L) == "-1024");
    }

    /**
     * @brief Tests each notation without a precision.
     *
     * @return true if each text is right.
     */
    bool notations()
    {
        bool passed = true;

        passed = passed && (text_of(1234.5, format::fixed) == "1234.5");
        passed = passed && (text_of(1234.5, format::scientific) ==
                            "1.2345e+03");
        passed = passed && (text_of(1234.5, format::general) == "1234.5");
        passed = passed && (text_of(1234.5, format::hex) == "1.34ap+10");
        passed = passed && (text_of(1e6, format::general) == "1e+06");
        passed = passed && (text_of(999999.0, format::general) == "999999");
        passed = passed && (text_of(1e-4, format::general) == "0.0001");
        passed = passed && (text_of(1e-5, format::general) == "1e-05");
        passed = passed && (text_of(1e23, format::fixed) ==
                            "99999999999999991611392");
        passed = passed && (text_of(1e-7, format::fixed) == "0.0000001");
        passed = passed && (text_of(4294967296.0f, format::fixed) ==
                            "4294967296");
        passed = passed && (text_of(-0.0, format::scientific) == "-0e+00");
        passed = passed && (text_of(0.0, format::hex) == "0p+0");
        passed = passed && (text_of(5e-324, format::hex) == "1p-1074");
        passed = passed && (text_of(0.1f, format::hex) == "1.99999ap-4");
        passed = passed && (text_of(1.0L, format::hex) == "1p+0");

        passed = passed && (text_of(1.5L, format::hex) == "1.8p+0");

        // the enumerator itself, which at C++98 could be taken for a base
        char text[8];

        passed = passed  &&
                 (std::string(text, re_std::to_chars(text, text + 8, 1e5,
                                                     format::fixed).ptr) ==
                  "100000");
        passed = passed  &&
                 (std::string(text, re_std::to_chars(text, text + 8, 1.5f,
                                                     format::hex).ptr) ==
                  "1.8p+0");

        return passed    &&
               (std::string(text, re_std::to_chars(text, text + 8, 0.5L,
                                                   format::general).ptr) ==
                "0.5");
    }

    /**
     * @brief Tests texts with a precision, halves and carries among them.
     *
     * @return true if each is right.
     */
    bool precisions()
    {
        bool passed = true;

        passed = passed && (text_of(0.5, format::fixed, 0) == "0");
        passed = passed && (text_of(1.5, format::fixed, 0) == "2");
        passed = passed && (text_of(2.5, format::fixed, 0) == "2");
        passed = passed && (text_of(0.51, format::fixed, 0) == "1");
        passed = passed && (text_of(0.05, format::fixed, 0) == "0");
        passed = passed && (text_of(0.125, format::fixed, 2) == "0.12");
        passed = passed && (text_of(0.375, format::fixed, 2) == "0.38");
        passed = passed && (text_of(0.1, format::fixed, 2) == "0.10");
        passed = passed && (text_of(9.995, format::fixed, 2) == "9.99");
        passed = passed && (text_of(9.999, format::fixed, 2) == "10.00");
        passed = passed && (text_of(0.0999, format::fixed, 1) == "0.1");
        passed = passed && (text_of(-1e-9, format::fixed, 3) == "-0.000");
        passed = passed && (text_of(0.1, format::fixed, 30) ==
                            "0.100000000000000005551115123126");
        passed = passed && (text_of(1e22, format::fixed, 1) ==
                            "10000000000000000000000.0");
        passed = passed && (text_of(9.9999e99, format::scientific, 2) ==
                            "1.00e+100");
        passed = passed && (text_of(9.9999e-100, format::scientific, 2) ==
                            "1.00e-99");
        passed = passed && (text_of(1.0, format::scientific, 0) == "1e+00");
        passed = passed && (text_of(0.0, format::scientific, 3) ==
                            "0.000e+00");
        passed = passed && (text_of(0.1, format::scientific, 25) ==
                            "1.0000000000000000555111512e-01");
        passed = passed && (text_of(1234567.0, format::general, 6) ==
                            "1.23457e+06");
        passed = passed && (text_of(123456.0, format::general, 6) == "123456");
        passed = passed && (text_of(0.5, format::general, 100) == "0.5");
        passed = passed && (text_of(100.0, format::general, 0) == "1e+02");
        passed = passed && (text_of(999999.5, format::general, 6) == "1e+06");
        passed = passed && (text_of(1.0, format::fixed, -1) == "1.000000");
        passed = passed && (text_of(1.9999, format::hex, 1) == "2.0p+0");
        passed = passed && (text_of(1.0, format::hex, 3) == "1.000p+0");
        passed = passed && (text_of(1.03125, format::hex, 1) == "1.0p+0");

        // the least double has 751 digits, the first at the 324th place
        const std::string least = text_of(5e-324, format::fixed, 1100);

        passed = passed && (least.size() == 1102u);
        passed = passed && (least.substr(320u, 12u) == "000004940656");
        passed = passed && (least.substr(1066u, 16u) == "3447265625000000");

        return ( passed &&
                 (text_of(5e-324, format::scientific, 750).substr(740u) ==
                  "533447265625e-324") );
    }

    /**
     * @brief Tests infinities and NaNs, out and in.
     *
     * @return true if each is right.
     */
    bool special_values()
    {
        const double infinity = re_std::numeric_limits<double>::infinity();
        const double nan      = re_std::numeric_limits<double>::quiet_NaN();
        const char   letters[] = "-NaN(x_1)!";
        double       value    = 0.0;
        bool         passed   = true;

        passed = passed && (text_of(infinity) == "inf");
        passed = passed && (text_of(-infinity, format::fixed, 3) == "-inf");
        passed = passed && (text_of(nan) == "nan");
        passed = passed && reads("inf", infinity, 3u);
        passed = passed && reads("-InFiNiTyx", -infinity, 9u);
        passed = passed && reads("infinit", infinity, 3u);

        const re_std::from_chars_result end =
            re_std::from_chars(letters, letters + 10, value);

        passed = passed && (end.ec == re_std::errc()) && (value != value);
        passed = passed && (end.ptr == (letters + 9));
        passed = passed && refuses("in") && refuses("-") && refuses("");

        return passed;
    }

    /**
     * @brief Tests the reading of decimal numbers.
     *
     * @return true if each value and end is right.
     */
    bool decimals_in()
    {
        const std::string zeros(400u, '0');
        const std::string nines(900u, '9');
        bool              passed = true;

        passed = passed && reads("0", 0.0, 1u) && reads("1.", 1.0, 2u);
        passed = passed && reads(".5", 0.5, 2u) && reads("-2.50", -2.5, 5u);
        passed = passed && reads("1e3", 1000.0, 3u);
        passed = passed && reads("1e", 1.0, 1u) && reads("1e+", 1.0, 1u);
        passed = passed && reads("1E-2x", 0.01, 4u);
        passed = passed && reads("1.5.5", 1.5, 3u);
        passed = passed && reads("0x10", 0.0, 1u);
        passed = passed && reads("1e5", 1.0, 1u, format::fixed);
        passed = passed && reads("1e5", 100000.0, 3u, format::scientific);
        passed = passed && refuses("1.5", format::scientific);
        passed = passed && refuses("+1") && refuses(" 1") && refuses(".");
        passed = passed && refuses(".e1") && refuses("e1");

        // a half between two values goes to the even one, and anything more or
        // less to its side
        passed = passed && reads("9007199254740993", 9007199254740992.0, 16u);
        passed = passed && reads("9007199254740995", 9007199254740996.0, 16u);
        passed = passed && reads("9007199254740993.00000000000000000000001",
                                 9007199254740994.0, 40u);
        passed = passed && reads("9007199254740992.99999999999999999999999",
                                 9007199254740992.0, 40u);
        passed = passed && reads("16777217", 16777216.0f, 8u);
        passed = passed && reads("16777217.0000001", 16777218.0f, 16u);

        // those other readers have had wrong
        passed = passed && reads("2.2250738585072011e-308",
                                 2.225073858507201e-308, 23u);
        passed = passed && reads("2.2250738585072012e-308",
                                 2.2250738585072014e-308, 23u);
        passed = passed && reads("6929495644600919.5", 6929495644600920.0, 18u);
        passed = passed && reads("1.7976931348623158e308",
                                 1.7976931348623157e308, 22u);

        // long texts
        passed = passed && reads(("0." + zeros + "1e401").c_str(), 1.0, 407u);
        passed = passed && reads(("1" + zeros + "e-400").c_str(), 1.0, 406u);
        passed = passed && reads(("0." + nines).c_str(), 1.0, 902u);

        return passed;
    }

    /**
     * @brief Tests the reading of hexadecimal numbers.
     *
     * @return true if each value and end is right.
     */
    bool hexadecimals_in()
    {
        bool passed = true;

        passed = passed && reads("1.8p+1", 3.0, 6u, format::hex);
        passed = passed && reads("Ap-1", 5.0, 4u, format::hex);
        passed = passed && reads("-.8", -0.5, 3u, format::hex);
        passed = passed && reads("1p", 1.0, 1u, format::hex);
        passed = passed && reads("1p-1074", 5e-324, 7u, format::hex);
        passed = passed && reads("1.fffffffffffff7p0",
                                 1.9999999999999998, 18u, format::hex);
        passed = passed && reads("1.fffffffffffff8p0", 2.0, 18u, format::hex);
        passed = passed && reads("1.00000000000008p0", 1.0, 18u, format::hex);
        passed = passed && reads("1.000000000000080001p0",
                                 1.0000000000000002, 22u, format::hex);
        passed = passed && refuses("p1", format::hex);

        return passed && refuses("x", format::hex);
    }

    /**
     * @brief Tests numbers no value is near to.
     *
     * @return true if the error is right, and the value an infinity or a zero.
     */
    bool out_of_range()
    {
        const char* const text[8]   = { "1e309", "-1e400", "1e-400",
                                        "-1e-999999999999",
                                        "1.7976931348623159e308",
                                        "2.4703282292062327e-324",
                                        "1p1024", "1p-1076" };
        bool              passed    = true;

        for (int i = 0; i < 8; ++i)
        {
            const std::size_t               size  = std::strlen(text[i]);
            const bool                      great = ( (i < 2) || (i == 4) ||
                                                      (i == 6) );
            double                          value = 77.0;
            const re_std::from_chars_result end   =
                re_std::from_chars(text[i], text[i] + size, value,
                                   (i < 6) ? format(format::general)
                                           : format(format::hex));

            passed = passed && (end.ec == re_std::errc::result_out_of_range);
            passed = passed && (end.ptr == (text[i] + size));
            value  = (text[i][0] == '-') ? -value : value;
            passed = passed && (great ? (value > 1.7976931348623157e308)
                                      : (value == 0.0));
        }

        return passed && reads("2.4703282292062328e-324", 5e-324, 23u);
    }

    /**
     * @brief Writes one value into every room from none to more than enough.
     *
     * @param[in] _value      the value.
     * @param[in] _format     the notation.
     * @param[in] _precision  the precision.
     * @return true if it fits just when there is enough, and nothing is written
     *         past the room.
     */
    bool fits_when_it_should(
        double _value,
        format _format,
        int    _precision
    )
    {
        const std::string whole  = text_of(_value, _format, _precision);
        bool              passed = true;
        char              text[64];

        for (std::size_t room = 0u; room < (whole.size() + 3u); ++room)
        {
            std::memset(text, '#', sizeof(text));

            const re_std::to_chars_result end =
                re_std::to_chars(text, text + room, _value, _format,
                                 _precision);
            const bool                    fits = (room >= whole.size());

            passed = passed && (text[room] == '#');
            passed = passed && (fits
                ? ( (end.ec == re_std::errc()) &&
                    (std::string(text, end.ptr) == whole) )
                : ( (end.ec == re_std::errc::value_too_large) &&
                    (end.ptr == (text + room)) ));
        }

        return passed;
    }

    /**
     * @brief Tests the room of every kind of text.
     *
     * @return true if each fits just when it should.
     */
    bool rooms()
    {
        const double value[9] = { 0.0, -0.5, 9.9996, 99999.99, 1.25e-7, 1e22,
                                  9.9996e99, 9.9996e-100, -0.00099996 };
        bool         passed   = true;

        for (int i = 0; i < 9; ++i)
        {
            for (int precision = 0; precision < 5; ++precision)
            {
                passed = passed && ( (i == 6) ||
                                     fits_when_it_should(value[i],
                                                         format::fixed,
                                                         precision) );
                passed = passed && fits_when_it_should(value[i],
                                                       format::scientific,
                                                       precision);
                passed = passed && fits_when_it_should(value[i],
                                                       format::general,
                                                       precision);
                passed = passed && fits_when_it_should(value[i],
                                                       format::hex,
                                                       precision);
            }
        }

        return passed;
    }

    // mixed
    //   class: numbers that look random, the same everywhere.
    class mixed
    {
    public:
        /**
         * @brief Starts the numbers.
         */
        mixed()
            : m_state(1u)
        {}

        /**
         * @brief Draws one.
         *
         * @param[in] _most  one more than the greatest.
         * @return a number less than _most.
         */
        unsigned long next(
            unsigned long _most
        )
        {
            m_state = ((m_state * 1103515245ul) + 12345ul) & 0x7FFFFFFFul;

            return (m_state >> 8) % _most;
        }

    private:
        unsigned long m_state;
    };

    /**
     * @brief Makes a value of any size.
     *
     * @param[in,out] _random  where it comes from.
     * @return the value; finite and greater than 0.
     */
    template<typename Float>
    Float any_value(
        mixed& _random
    )
    {
        const int least    = re_std::numeric_limits<Float>::min_exponent -
                             re_std::numeric_limits<Float>::digits;
        const int most     = re_std::numeric_limits<Float>::max_exponent;
        const int length   = (_random.next(4ul) == 0ul)
                                 ? static_cast<int>(_random.next(20ul))
                                 : re_std::numeric_limits<Float>::digits;
        Float     mantissa = static_cast<Float>(1);

        for (int i = 1; i < length; ++i)
        {
            mantissa = (mantissa * static_cast<Float>(2)) +
                       static_cast<Float>(_random.next(2ul));
        }

        int exponent = static_cast<int>(
            _random.next(static_cast<unsigned long>((most - least) - 1))) +
            least;

        if ( (_random.next(3ul) != 0ul) &&
             (most > 200) )
        {
            exponent = static_cast<int>(_random.next(120ul)) - 100;
        }

        exponent = ((exponent + length) > most) ? (most - length) : exponent;

        const Float value = static_cast<Float>(
            re_std::ldexp(mantissa, exponent));

        return (value > Float()) ? value : static_cast<Float>(1);
    }

    /**
     * @brief Writes values of one type every way that keeps them, and reads
     *        them back.
     *
     * @param[in] _count  how many values.
     * @return true if every one comes back.
     */
    template<typename Float>
    bool comes_back(
        int _count
    )
    {
        const format way[4] = { format::scientific, format::general,
                                format::hex, format::fixed };
        mixed        random;
        static char  text[12000];
        bool         passed = true;

        for (int i = 0; ( passed && (i < _count) ); ++i)
        {
            const Float               value = any_value<Float>(random);
            Float                     back  = Float();
            re_std::to_chars_result   end   =
                re_std::to_chars(text, text + 12000, value);
            re_std::from_chars_result read  =
                re_std::from_chars(text, end.ptr, back);

            passed = passed && (end.ec == re_std::errc());
            passed = passed && (read.ptr == end.ptr) && (back == value);
            end    = re_std::to_chars(text, text + 12000, value, way[i % 4]);
            read   = re_std::from_chars(text, end.ptr, back,
                                        ((i % 4) == 2) ? way[2] : way[1]);
            passed = passed && (end.ec == re_std::errc());
            passed = passed && (read.ptr == end.ptr) && (back == value);
        }

        return passed;
    }

    /**
     * @brief Tests that what is written reads back, for all three types.
     *
     * @return true if it does.
     */
    bool round_trips()
    {
        return ( comes_back<float>(20000)   &&
                 comes_back<double>(20000)  &&
                 comes_back<long double>(2000) );
    }

    /**
     * @brief Holds the fast paths of one type to the exact conversions.
     *
     * @param[in] _count  how many values.
     * @return true if they agree wherever the fast ones answer.
     */
    template<typename Float>
    bool agrees(
        int _count
    )
    {
        bool passed = true;

#if RE_STD_INTERNAL_CHARCONV_IS_WIDE
        namespace internal = re_std::internal;

        mixed random;

        for (int i = 0; ( passed && (i < _count) ); ++i)
        {
            const Float               value = any_value<Float>(random);
            const int                 count = static_cast<int>(
                random.next(17ul)) + 1;
            internal::charconv_digits found = { "", 0, 0 };
            char                      quick[40];
            char                      exact[40];
            int                       exponent = 0;

            // the fewest digits
            internal::charconv_find_shortest(found, value);

            const int length =
                internal::charconv_shortest_exact(exact, &exponent, value);

            passed = passed && (found.count == length);
            passed = passed && (found.exponent == exponent);
            passed = passed && (std::memcmp(found.figure, exact,
                                            static_cast<std::size_t>(length)) ==
                                0);

            // the first digits
            const internal::charconv_rounded<Float> rounded(value);
            internal::charconv_exact<Float>         number(value);

            passed = passed && (rounded.exponent() == number.exponent());
            passed = passed && (rounded.write(quick, count) ==
                                number.write(exact, count));
            passed = passed && (std::memcmp(quick, exact,
                                            static_cast<std::size_t>(count)) ==
                                0);

            // and the value nearest to them
            internal::charconv_scanned scanned =
                { { exact, exact + count, count, exponent - (count - 1) },
                  0u, count, false };

            for (int k = 0; k < count; ++k)
            {
                scanned.value = (scanned.value * 10u) +
                    static_cast<internal::charconv_wide>(exact[k] - '0');
            }

            passed = passed &&
                     (internal::charconv_nearest<Float>(scanned) ==
                      internal::charconv_nearest_exact<Float>(scanned.number));
        }
#else
        static_cast<void>(_count);
#endif

        return passed;
    }

    /**
     * @brief Tests the fast paths against the exact ones, for all three types.
     *
     * @return true if they agree.
     */
    bool fast_paths()
    {
        return ( agrees<float>(20000)   &&
                 agrees<double>(20000)  &&
                 agrees<long double>(2000) );
    }

    /**
     * @brief Tests the notations as sets, and the results as conditions.
     *
     * @return true if all is right.
     */
    bool types()
    {
        format                          both   = format::fixed;
        const char                      text[] = "1";
        int                             value  = 0;
        const re_std::from_chars_result good   =
            re_std::from_chars(text, text + 1, value);
        const re_std::from_chars_result bad    =
            re_std::from_chars(text, text, value);
        bool                            passed = true;

        both   |= format::scientific;
        passed = passed && (both == format::general);
        both   &= format::fixed;
        passed = passed && (both == format::fixed);
        both   ^= format::general;
        passed = passed && (both == format::scientific);
        passed = passed && ((format::general & format::hex) == format());
        passed = passed && ((~format::hex) == format::general);
        passed = passed && (good != bad) && (good == good);

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        passed = passed && (good ? true : false) && !bad;
#endif

        return passed;
    }

#if ( RE_STD_LANG_IS_CPP14_OR_HIGHER &&                                        \
      RE_STD_HAS_IS_CONSTANT_EVALUATED )

    /**
     * @brief Writes a value in a constant expression, and compares the text.
     *
     * @param[in] _value     the value.
     * @param[in] _expected  the text.
     * @return true if it is the same.
     */
    template<typename Number>
    constexpr bool writes(
        Number      _value,
        const char* _expected
    )
    {
        char                          text[40] = {};
        const re_std::to_chars_result end      =
            re_std::to_chars(text, text + 40, _value);
        const char*                   at       = text;

        while ( (at != end.ptr) &&
                (*at == *_expected) )
        {
            ++at;
            ++_expected;
        }

        return ( (at == end.ptr) && (*_expected == '\0') );
    }

    /**
     * @brief Reads a value in a constant expression.
     *
     * @param[in] _text  the text.
     * @return the value.
     */
    template<typename Number,
             std::size_t Size>
    constexpr Number read(
        const char (&_text)[Size]
    )
    {
        Number value = Number();

        re_std::from_chars(_text, _text + (Size - 1u), value);

        return value;
    }

    static_assert(writes(-1234, "-1234"),
                  "an integer is written in a constant expression");
    static_assert(writes(0.1, "0.1") && writes(-2.5e-300, "-2.5e-300"),
                  "and a double");
    static_assert(writes(0.1f, "0.1") && writes(0.1L, "0.1"),
                  "and a float and a long double");
    static_assert(read<int>("-77") == -77,
                  "an integer is read in a constant expression");
    static_assert(read<double>("0.1") == static_cast<double>(0.1),
                  "and a double");
    static_assert(read<double>("9007199254740993") == 9007199254740992.0,
                  "exactly");
    static_assert(read<long double>("1.5e3") == 1500.0L,
                  "and a long double");

#endif  // constant expressions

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
        std::printf("%-20s %s\n", _name, _passed ? "passed" : "FAILED");

        return _passed ? 0 : 1;
    }
}

int main()
{
    int failed = 0;

    failed += report("integers_out", integers_out());
    failed += report("integers_in", integers_in());
    failed += report("shortest", shortest());
    failed += report("notations", notations());
    failed += report("precisions", precisions());
    failed += report("special_values", special_values());
    failed += report("decimals_in", decimals_in());
    failed += report("hexadecimals_in", hexadecimals_in());
    failed += report("out_of_range", out_of_range());
    failed += report("rooms", rooms());
    failed += report("round_trips", round_trips());
    failed += report("fast_paths", fast_paths());
    failed += report("types", types());

    return failed;
}

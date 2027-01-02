/*******************************************************************************
* djinterp [re_std]                                             format_tests.cpp
*
*   re_std's <format>: every type and every option of a field, the strings that
* are refused, ranges, pairs and tuples, formatters of a program's own, the
* functions that write elsewhere, a locale, and the check of a format string as
* the program compiles. Where the library has a <format> too, random fields are
* written by both.
*   What is expected here is what both libstdc++ and libc++ write, where they
* have the facility; the few things they differ on are said beside them.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/format/format_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <cstddef>      // std::size_t
#include <iterator>     // std::back_inserter
#include <limits>       // std::numeric_limits
#include <list>         // std::list
#include <locale>       // std::locale, std::numpunct
#include <map>          // std::map
#include <set>          // std::set
#include <string>       // std::string
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_default_constructible
#include <utility>      // std::pair
#include <vector>       // std::vector
#if (__cplusplus >= 202002L)
    #include <version>  // __cpp_lib_format
#endif
#if defined(__cpp_lib_format)
    #include <format>  // std::vformat
    #include <random>  // std::mt19937
#endif
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/format/format"             // the module
#include "../../../../inc/re_std/cpp/format/format_locale.hpp"  // with a locale
#include "../../../../inc/re_std/cpp/optional/optional.hpp"     // optional
#include "../../../../inc/re_std/cpp/tuple/tuple"               // tuple
#include "../../../../inc/re_std/cpp/utility/make_pair.hpp"     // make_pair


NS_DJINTERP
NS_TESTING

namespace
{
    // color, point, celsius, rope
    //   types of a program's own, whose formatters are below.
    enum class color
    {
        red,
        green
    };

    struct point
    {
        int x;
        int y;
    };

    struct celsius
    {
        double degrees;
    };

    struct rope
    {
        std::string text;

        std::string::const_iterator begin() const
        {
            return text.begin();
        }

        std::string::const_iterator end() const
        {
            return text.end();
        }
    };

    // counter
    //   struct: a range that is walked when it is not const alone.
    struct counter
    {
        int  numbers[3];
        int* begin()
        {
            return numbers;
        }

        int* end()
        {
            return numbers + 3;
        }
    };

    // no_text
    //   struct: a type that has no formatter.
    struct no_text
    {
    };

}  // namespace

NS_END  // testing
NS_END  // djinterp

// a formatter that derives from that of a string, and takes its options
template<>
struct re_std::formatter<djinterp::testing::color>
    : re_std::formatter<re_std::string_view>
{
    re_std::format_context::iterator format(
        djinterp::testing::color _color,
        re_std::format_context&  _context
    ) const
    {
        return re_std::formatter<re_std::string_view>::format(
            (_color == djinterp::testing::color::red) ? "red" : "green",
            _context);
    }
};

// one that has an option of its own, and writes by format_to
template<typename CharT>
struct re_std::formatter<djinterp::testing::point, CharT>
{
    bool m_is_polar = false;

    RE_STD_CONSTEXPR_CPP14
    typename re_std::basic_format_parse_context<CharT>::iterator parse(
        re_std::basic_format_parse_context<CharT>& _context
    )
    {
        typename re_std::basic_format_parse_context<CharT>::iterator at =
            _context.begin();

        if ( (at != _context.end()) &&
             (*at == '@') )
        {
            m_is_polar = true;
            ++at;
        }

        return at;
    }

    template<typename Context>
    typename Context::iterator format(
        const djinterp::testing::point& _point,
        Context&                        _context
    ) const
    {
        const CharT plain[] = { '<', '{', '}', ',', '{', '}', '>', 0 };
        const CharT polar[] = { '@', '{', '}', ';', '{', '}', 0 };

        return re_std::vformat_to(
            _context.out(),
            m_is_polar ? polar : plain,
            re_std::make_format_args<Context>(_point.x, _point.y));
    }
};

// one that takes the options of a number, and has a member of it
template<>
struct re_std::formatter<djinterp::testing::celsius>
{
    re_std::formatter<double> m_number;

    RE_STD_CONSTEXPR_CPP20
    re_std::format_parse_context::iterator parse(
        re_std::format_parse_context& _context
    )
    {
        return m_number.parse(_context);
    }

    re_std::format_context::iterator format(
        const djinterp::testing::celsius& _value,
        re_std::format_context&           _context
    ) const
    {
        _context.advance_to(m_number.format(_value.degrees,
                                            _context));

        return re_std::format_to(_context.out(),
                                 " C");
    }
};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
    // a range that is written as a string
    template<>
    constexpr re_std::range_format
        re_std::format_kind<djinterp::testing::rope> =
            re_std::range_format::string;
#endif

NS_DJINTERP
NS_TESTING

namespace
{
    // is
    //   function: tells whether a text is what is expected.
    bool is(
        const re_std::string& _text,
        const char*           _expected
    )
    {
        return _text == _expected;
    }

    // refuses
    //   function: tells whether vformat throws at a format string.
    template<typename... Args>
    bool refuses(
        re_std::string_view _format,
        Args...             _args
    )
    {
        try
        {
            const re_std::string text =
                re_std::vformat(_format,
                                re_std::make_format_args(_args...));

            return false;
        }
        catch (const re_std::format_error&)
        {
            return true;
        }
    }

    // -------------------------------------------------------------------------
    // the format string
    // -------------------------------------------------------------------------
    bool tests_format_fields()
    {
        D_TEST_REQUIRE(is(re_std::format(""), ""));
        D_TEST_REQUIRE(is(re_std::format("text"), "text"));
        D_TEST_REQUIRE(is(re_std::format("{{{}}} }}{{", 1), "{1} }{"));
        D_TEST_REQUIRE(is(re_std::format("{}{}{}", 1, 'a', "b"), "1ab"));
        D_TEST_REQUIRE(is(re_std::format("{1}{0}{1}", 1, 2), "212"));
        D_TEST_REQUIRE(is(re_std::format("{0:}", 7), "7"));
        // an argument that no field takes is no fault
        D_TEST_REQUIRE(is(re_std::format("{}", 1, 2), "1"));
        D_TEST_REQUIRE(is(re_std::format("{:>{}}|{:.{}f}", 1, 3, 2.0, 1),
                          "  1|2.0"));
        D_TEST_REQUIRE(is(re_std::format("{0:>{1}.{2}}", "abcdef", 5, 3),
                          "  abc"));

        return true;
    }

    bool tests_format_refused()
    {
        D_TEST_REQUIRE(refuses("{"));
        D_TEST_REQUIRE(refuses("}"));
        D_TEST_REQUIRE(refuses("{}"));
        D_TEST_REQUIRE(refuses("{", 1));
        D_TEST_REQUIRE(refuses("{0", 1));
        D_TEST_REQUIRE(refuses("{:", 1));
        D_TEST_REQUIRE(refuses("{:5", 1));
        D_TEST_REQUIRE(refuses("{}}", 1));
        D_TEST_REQUIRE(refuses("{1}", 1));
        D_TEST_REQUIRE(refuses("{0}{}", 1, 2));
        D_TEST_REQUIRE(refuses("{}{0}", 1, 2));
        D_TEST_REQUIRE(refuses("{01}", 1, 2));
        D_TEST_REQUIRE(refuses("{a}", 1));
        D_TEST_REQUIRE(refuses("{ }", 1));
        D_TEST_REQUIRE(refuses("{99999999999}", 1));
        D_TEST_REQUIRE(refuses("{:99999999999}", 1));
        D_TEST_REQUIRE(refuses("{:{<5}", 1));
        D_TEST_REQUIRE(refuses("{:.}", 1.0));
        D_TEST_REQUIRE(refuses("{:dd}", 1));
        D_TEST_REQUIRE(refuses("{:d5}", 1));
        D_TEST_REQUIRE(refuses("{:0+d}", 1));

        // widths and precisions that are arguments
        D_TEST_REQUIRE(refuses("{:{}}", 1));
        D_TEST_REQUIRE(refuses("{:{}}", 1, -1));
        D_TEST_REQUIRE(refuses("{:{}}", 1, 'a'));
        D_TEST_REQUIRE(refuses("{:{}}", 1, true));
        D_TEST_REQUIRE(refuses("{:{}}", 1, 1.0));
        D_TEST_REQUIRE(refuses("{:{}}", 1, "2"));
        D_TEST_REQUIRE(refuses("{:{}}", 1, 1ULL << 40));
        D_TEST_REQUIRE(refuses("{:.{}}", 1.0, -1LL));
        D_TEST_REQUIRE(refuses("{0:{}}", 1, 2));
        D_TEST_REQUIRE(refuses("{:{:}}", 1, 2));

        // options that a type has not
        D_TEST_REQUIRE(refuses("{:s}", 1));
        D_TEST_REQUIRE(refuses("{:.2}", 1));
        D_TEST_REQUIRE(refuses("{:f}", 1));
        D_TEST_REQUIRE(refuses("{:d}", 1.0));
        D_TEST_REQUIRE(refuses("{:d}", "a"));
        D_TEST_REQUIRE(refuses("{:+}", "a"));
        D_TEST_REQUIRE(refuses("{:#}", "a"));
        D_TEST_REQUIRE(refuses("{:05}", "a"));
        D_TEST_REQUIRE(refuses("{:L}", "a"));
        D_TEST_REQUIRE(refuses("{:+}", 'a'));
        D_TEST_REQUIRE(refuses("{:s}", 'a'));
        D_TEST_REQUIRE(refuses("{:.1}", 'a'));
        D_TEST_REQUIRE(refuses("{:+}", true));
        D_TEST_REQUIRE(refuses("{:c}", true));
        D_TEST_REQUIRE(refuses("{:?}", 1));
        D_TEST_REQUIRE(refuses("{:?}", 1.0));
        D_TEST_REQUIRE(refuses("{:x}", static_cast<const void*>(nullptr)));
        D_TEST_REQUIRE(refuses("{:+}", static_cast<const void*>(nullptr)));
        // libstdc++ takes a sign here and writes none; libc++ refuses it
        // (LWG 3644)
        D_TEST_REQUIRE(refuses("{:+c}", 65));
        D_TEST_REQUIRE(refuses("{:c}", 300));
        D_TEST_REQUIRE(refuses("{}", static_cast<const char*>(nullptr)));

        return true;
    }

    // -------------------------------------------------------------------------
    // the types
    // -------------------------------------------------------------------------
    bool tests_format_integers()
    {
        typedef std::numeric_limits<long long>          wide;
        typedef std::numeric_limits<unsigned long long> widest;

        D_TEST_REQUIRE(is(re_std::format("{} {} {}", 0, -1, 42U), "0 -1 42"));
        D_TEST_REQUIRE(is(re_std::format("{} {}",
                                         (wide::min)(),
                                         (wide::max)()),
                          "-9223372036854775808 9223372036854775807"));
        D_TEST_REQUIRE(is(re_std::format("{:b}", (widest::max)()),
                          re_std::string(64, '1').c_str()));
        D_TEST_REQUIRE(is(re_std::format("{}|{}|{}|{}",
                                         static_cast<signed char>(-65),
                                         static_cast<unsigned char>(65),
                                         static_cast<short>(-3),
                                         static_cast<unsigned short>(9)),
                          "-65|65|-3|9"));
        D_TEST_REQUIRE(is(re_std::format("{:d} {:x} {:X} {:o} {:b} {:B}",
                                         42, 42, 42, 42, 5, 5),
                          "42 2a 2A 52 101 101"));
        D_TEST_REQUIRE(is(re_std::format("{:#x} {:#X} {:#o} {:#b} {:#B} {:#d}",
                                         42, 42, 42, 5, 5, 42),
                          "0x2a 0X2A 052 0b101 0B101 42"));
        D_TEST_REQUIRE(is(re_std::format("{:#o} {:#x} {:#x}", 0, 0, -255),
                          "0 0x0 -0xff"));
        D_TEST_REQUIRE(is(re_std::format("{0:+}|{0:-}|{0: }|{1:+}|{1: }",
                                         7, -7),
                          "+7|7| 7|-7|-7"));
        D_TEST_REQUIRE(is(re_std::format("{:5}|{:<5}|{:^5}|{:>5}", 42, 42, 42,
                                         42),
                          "   42|42   | 42  |   42"));
        D_TEST_REQUIRE(is(re_std::format("{:*^6}|{:#06x}|{:+05d}|{:<05}", 42,
                                         10, 42, 42),
                          "**42**|0x000a|+0042|42   "));
        D_TEST_REQUIRE(is(re_std::format("{:c}{:3c}|", 72, 105), "Hi  |"));

        return true;
    }

    bool tests_format_bool_and_characters()
    {
        D_TEST_REQUIRE(is(re_std::format("{} {} {:s}", true, false, true),
                          "true false true"));
        D_TEST_REQUIRE(is(re_std::format("{:6}|{:>6}|{:d}|{:#x}|{:3b}|",
                                         true, true, true, true, false),
                          "true  |  true|1|0x1|  0|"));
        D_TEST_REQUIRE(is(re_std::format("{} {:c} {:3}|{:>3}|{:d}|{:#x}",
                                         'a', 'a', 'a', 'a', 'a', 'a'),
                          "a a a  |  a|97|0x61"));
        // a character is an integer that is not less than 0
        D_TEST_REQUIRE(is(re_std::format("{:d}", static_cast<char>(-1)),
                          "255"));

        return true;
    }

    bool tests_format_floating()
    {
        typedef std::numeric_limits<double> limits;

        const double infinite = limits::infinity();
        const double none     = limits::quiet_NaN();

        D_TEST_REQUIRE(is(re_std::format("{} {} {} {}", 0.0, -0.0, 1.0, 0.1),
                          "0 -0 1 0.1"));
        D_TEST_REQUIRE(is(re_std::format("{} {} {}", 1e100, 1e-7, 123456789.0),
                          "1e+100 1e-07 123456789"));
        D_TEST_REQUIRE(is(re_std::format("{} {}", 0.1F, 0.1L), "0.1 0.1"));
        D_TEST_REQUIRE(is(re_std::format("{:f} {:F} {:.0f} {:.2f}",
                                         1.5, 1.5, 2.5, 3.14159),
                          "1.500000 1.500000 2 3.14"));
        D_TEST_REQUIRE(is(re_std::format("{:e} {:E} {:.0e} {:.2e}",
                                         1.5, 1.5, 2.5, 31415.9),
                          "1.500000e+00 1.500000E+00 2e+00 3.14e+04"));
        D_TEST_REQUIRE(is(re_std::format("{:g} {:G} {:g} {:.3g}",
                                         1e10, 1e10, 0.0001, 31415.9),
                          "1e+10 1E+10 0.0001 3.14e+04"));
        D_TEST_REQUIRE(is(re_std::format("{:a} {:A} {:.1a} {:a}",
                                         1.5, 0.15625, 1.0, 0.0),
                          "1.8p+0 1.4P-3 1.0p+0 0p+0"));
        D_TEST_REQUIRE(is(re_std::format("{:.3} {:.3} {:.10}",
                                         3.14159, 31415.9, 0.1),
                          "3.14 3.14e+04 0.1"));
        // # keeps the point, and with g the zeros
        D_TEST_REQUIRE(is(re_std::format("{:#} {:#.0f} {:#.0e} {:#g} {:#.3g}",
                                         1.0, 1.0, 1.0, 1.0, 0.0),
                          "1. 1. 1.e+00 1.00000 0.00"));
        D_TEST_REQUIRE(is(re_std::format("{:#.3} {:#.8g} {:#a}",
                                         1.0, 0.00749075, 1.0),
                          "1. 0.0074907500 1.p+0"));
        D_TEST_REQUIRE(is(re_std::format("{:8.2f}|{:<8.2f}|{:^8.2f}|{:08.2f}",
                                         -1.5, -1.5, -1.5, -1.5),
                          "   -1.50|-1.50   | -1.50  |-0001.50"));
        D_TEST_REQUIRE(is(re_std::format("{:+} {: } {:+}", 1.0, 1.0, -1.0),
                          "+1  1 -1"));

        // no zeros before what is no number
        D_TEST_REQUIRE(is(re_std::format("{} {:F} {:06} {:+} {:<5}|",
                                         infinite, infinite, -infinite,
                                         infinite, infinite),
                          "inf INF   -inf +inf inf  |"));
        D_TEST_REQUIRE(is(re_std::format("{} {:E} {:06}", none, none, none),
                          "nan NAN    nan"));

        return true;
    }

    // more places than any number has, and more than the room there is at first
    bool tests_format_long_numbers()
    {
        const re_std::string third =
            re_std::format("{:.3000f}", 0.5);
        const re_std::string great =
            re_std::format("{:f}", (std::numeric_limits<double>::max)());
        const re_std::string least =
            re_std::format("{:.1074f}",
                           std::numeric_limits<double>::denorm_min());
        const re_std::string power =
            re_std::format("{:.2000e}", 1.0);

        D_TEST_REQUIRE(third.size() == 3002);
        D_TEST_REQUIRE(third.substr(0, 4) == "0.50");
        D_TEST_REQUIRE(third.find_first_not_of('0', 3) == re_std::string::npos);
        D_TEST_REQUIRE(great.size() == 316);
        D_TEST_REQUIRE(great.substr(0, 10) == "1797693134");
        D_TEST_REQUIRE(least.size() == 1076);
        D_TEST_REQUIRE(least.substr(1074) == "25");
        D_TEST_REQUIRE(power.size() == 2006);
        D_TEST_REQUIRE(power.substr(2002) == "e+00");

        return true;
    }

    bool tests_format_strings()
    {
        const std::string    text  = "std's";
        const re_std::string other = "re_std's";
        const char           array[8] = "array";
        char                 writable[4] = "wri";
        char*                pointer     = writable;

        D_TEST_REQUIRE(is(re_std::format("{} {} {} {} {}",
                                         text, other, array, pointer,
                                         re_std::string_view("view")),
                          "std's re_std's array wri view"));
        D_TEST_REQUIRE(is(re_std::format("{:s}|{:7}|{:>7}|{:-^7}|{:.2}|{:4.2}|",
                                         "abc", "abc", "abc", "abc", "abc",
                                         "abc"),
                          "abc|abc    |    abc|--abc--|ab|ab  |"));
        D_TEST_REQUIRE(is(re_std::format("{:.0}|{:.9}|", "abc", "abc"),
                          "|abc|"));
        // a null in a string is one of its characters
        D_TEST_REQUIRE(re_std::format("{}", std::string(3, '\0')).size() == 3);

        return true;
    }

    // a width is one in columns, and a precision too
    bool tests_format_columns()
    {
        // U+65E5 and U+672C, two columns each
        const char* const wide = "\xE6\x97\xA5\xE6\x9C\xAC";
        // e and U+0301, which are one character
        const char* const joined = "e\xCC\x81";
        // U+1F468 U+200D U+1F469 U+200D U+1F467, a family that is one emoji
        const char* const family =
            "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D"
            "\xF0\x9F\x91\xA7";

        if (!re_std::internal::format_is_unicode<char>::value)
        {
            return true;
        }

        D_TEST_REQUIRE(re_std::format("{:>6}", wide) ==
                       re_std::string("  ") + wide);
        D_TEST_REQUIRE(re_std::format("{:.3}|", wide) == "\xE6\x97\xA5|");
        D_TEST_REQUIRE(re_std::format("{:.1}|", wide) == "|");
        D_TEST_REQUIRE(re_std::format("{:3}|", joined) ==
                       re_std::string(joined) + "  |");
        D_TEST_REQUIRE(re_std::format("{:.1}|", joined) ==
                       re_std::string(joined) + "|");
        D_TEST_REQUIRE(re_std::format("{:4}|", family) ==
                       re_std::string(family) + "  |");
        // a character fills that is more than one code unit
        D_TEST_REQUIRE(re_std::format("{:\xC3\xA9>3}", 1) ==
                       "\xC3\xA9\xC3\xA9" "1");
        D_TEST_REQUIRE(re_std::format(L"{:.2}|{:\x4E00^3}", L"\x65E5\x672C", 1)
                       == L"\x65E5|\x4E00" L"1\x4E00");

        return true;
    }

    // the type ?, C++23's
    bool tests_format_escapes()
    {
        D_TEST_REQUIRE(is(re_std::format("{:?} {:?}", "a", 'b'), "\"a\" 'b'"));
        D_TEST_REQUIRE(is(re_std::format("{:?}", "\t\n\r\"'\\"),
                          "\"\\t\\n\\r\\\"'\\\\\""));
        D_TEST_REQUIRE(is(re_std::format("{:?} {:?} {:?}", '\'', '"', '\n'),
                          "'\\'' '\"' '\\n'"));
        D_TEST_REQUIRE(is(re_std::format("{:?}", "\x01 \x7F"),
                          "\"\\u{1} \\u{7f}\""));
        D_TEST_REQUIRE(is(re_std::format("{:>7?}|{:.3?}|", "ab", "abcd"),
                          "   \"ab\"|\"ab|"));

        if (re_std::internal::format_is_unicode<char>::value)
        {
            // what is no character, by its code units
            D_TEST_REQUIRE(is(re_std::format("{:?}", "\xC3("),
                              "\"\\x{c3}(\""));
            // U+0301 alone, after an escape, and after a letter
            D_TEST_REQUIRE(is(re_std::format("{:?} {:?} {:?}", "\xCC\x81",
                                             "\\\xCC\x81", "e\xCC\x81"),
                              "\"\\u{301}\" \"\\\\\\u{301}\" \"e\xCC\x81\""));
            // U+200D is of a class that is not seen
            D_TEST_REQUIRE(is(re_std::format("{:?}", "a\xE2\x80\x8D"),
                              "\"a\\u{200d}\""));
        }

        return true;
    }

    bool tests_format_pointers()
    {
        const void* const pointer = reinterpret_cast<const void*>(
            static_cast<std::size_t>(0xABC));

        D_TEST_REQUIRE(is(re_std::format("{} {:p} {:P}", pointer, pointer,
                                         pointer),
                          "0xabc 0xabc 0XABC"));
        D_TEST_REQUIRE(is(re_std::format("{:8}|{:<8}|{:08}", pointer, pointer,
                                         pointer),
                          "   0xabc|0xabc   |0x000abc"));
        D_TEST_REQUIRE(is(re_std::format("{} {}", nullptr,
                                         static_cast<void*>(nullptr)),
                          "0x0 0x0"));

        return true;
    }

    bool tests_format_wide()
    {
        const std::wstring text = L"wide";

        D_TEST_REQUIRE(re_std::format(L"{} {} {} {}", 1, 'a', L'b', text) ==
                       L"1 a b wide");
        D_TEST_REQUIRE(re_std::format(L"{:*>6}|{:#x}|{:.2f}|{}", L"ab", 255,
                                      1.0, true) == L"****ab|0xff|1.00|true");
        // a char keeps the value it has as unsigned
        D_TEST_REQUIRE(re_std::format(L"{:d}", static_cast<char>(-1)) ==
                       L"255");
        D_TEST_REQUIRE(re_std::format(L"{} {:?}",
                                      std::vector<int>{1, 2},
                                      L"a\n") == L"[1, 2] \"a\\n\"");
        D_TEST_REQUIRE(re_std::format(L"{}", point{1, 2}) == L"<1,2>");
        D_TEST_REQUIRE(re_std::formatted_size(L"{:5}", 1) == 5);

        return true;
    }

    // -------------------------------------------------------------------------
    // ranges and tuples
    // -------------------------------------------------------------------------
    bool tests_format_ranges()
    {
        const std::vector<int>             numbers = {1, 20, 3};
        const std::map<int, std::string>   map     = {{1, "a"}, {2, "b"}};
        const std::set<char>               set     = {'x', 'y'};
        const std::vector<char>            letters = {'a', '"'};
        const std::vector<bool>            bits    = {true, false};
        const std::vector<std::vector<int> > nested = {{1}, {}, {10, 11}};
        const std::list<std::string>       words   = {"a", "b\n"};
        const int                          array[] = {7, 8};
        counter                            counts  = {{1, 2, 3}};

        D_TEST_REQUIRE(is(re_std::format("{} {} {}", numbers, array,
                                         std::vector<int>()),
                          "[1, 20, 3] [7, 8] []"));
        D_TEST_REQUIRE(is(re_std::format("{} {}", map, set),
                          "{1: \"a\", 2: \"b\"} {'x', 'y'}"));
        D_TEST_REQUIRE(is(re_std::format("{} {}", bits, words),
                          "[true, false] [\"a\", \"b\\n\"]"));
        D_TEST_REQUIRE(is(re_std::format("{} {}", nested, counts),
                          "[[1], [], [10, 11]] [1, 2, 3]"));

        // the options of the range, and of its elements after a colon
        D_TEST_REQUIRE(is(re_std::format("{:n}|{:14}|{:->14}|{:*^14n}|",
                                         numbers, numbers, numbers, numbers),
                          "1, 20, 3|[1, 20, 3]    |----[1, 20, 3]|"
                          "***1, 20, 3***|"));
        D_TEST_REQUIRE(is(re_std::format("{::#x}|{::>3}|{:n:02}", numbers,
                                         numbers, numbers),
                          "[0x1, 0x14, 0x3]|[  1,  20,   3]|01, 20, 03"));
        // the second colon does not fill
        D_TEST_REQUIRE(is(re_std::format("{::<4}", numbers),
                          "[1   , 20  , 3   ]"));
        D_TEST_REQUIRE(is(re_std::format("{::}|{::d}", letters, letters),
                          "[a, \"]|[97, 34]"));
        D_TEST_REQUIRE(is(re_std::format("{:::x}|{:n:n}", nested, nested),
                          "[[1], [], [a, b]]|1, , 10, 11"));
        D_TEST_REQUIRE(is(re_std::format("{}|{:s}|{:?s}|{:6s}|", letters,
                                         letters, letters, letters),
                          "['a', '\"']|a\"|\"a\\\"\"|a\"    |"));

        const std::vector<std::pair<int, int> > pairs = {{1, 2}, {3, 4}};

        // libc++ 18 writes these pairs in parentheses
        D_TEST_REQUIRE(is(re_std::format("{}|{:m}|{:nm}|{::n}", pairs, pairs,
                                         pairs, pairs),
                          "[(1, 2), (3, 4)]|{1: 2, 3: 4}|1: 2, 3: 4|"
                          "[1, 2, 3, 4]"));

        D_TEST_REQUIRE(refuses("{:s}", numbers));
        D_TEST_REQUIRE(refuses("{:m}", numbers));
        D_TEST_REQUIRE(refuses("{:d}", numbers));
        D_TEST_REQUIRE(refuses("{::s}", numbers));
        D_TEST_REQUIRE(refuses("{:ns}", letters));
        D_TEST_REQUIRE(refuses("{:s:}", letters));

        // an optional is a range, and is not written as one
        D_TEST_REQUIRE((std::is_default_constructible<
                            re_std::formatter<std::vector<int>,
                                              char> >::value));
        D_TEST_REQUIRE((!std::is_default_constructible<
                            re_std::formatter<re_std::optional<int>,
                                              char> >::value));

        return true;
    }

    bool tests_format_tuples()
    {
        const std::pair<int, const char*>          pair(1, "a");
        const std::tuple<int, char, double>        tuple(1, 'b', 2.5);
        const re_std::tuple<int, re_std::string>   own(2, "c");
        const std::pair<std::pair<int, int>, char> nested(
            std::pair<int, int>(1, 2), 'x');

        D_TEST_REQUIRE(is(re_std::format("{} {} {}", pair, tuple, own),
                          "(1, \"a\") (1, 'b', 2.5) (2, \"c\")"));
        D_TEST_REQUIRE(is(re_std::format("{} {} {}", re_std::make_pair(1, 2),
                                         std::tuple<>(), std::tuple<int>(3)),
                          "(1, 2) () (3)"));
        D_TEST_REQUIRE(is(re_std::format("{:n}|{:m}|{:m}|{:12}|{:->12n}|{}",
                                         tuple, pair, own, pair, pair, nested),
                          "1, 'b', 2.5|1: \"a\"|2: \"c\"|(1, \"a\")    |"
                          "------1, \"a\"|((1, 2), 'x')"));

        D_TEST_REQUIRE(refuses("{:m}", tuple));
        D_TEST_REQUIRE(refuses("{:d}", pair));
        D_TEST_REQUIRE(refuses("{::d}", pair));

        return true;
    }

    // -------------------------------------------------------------------------
    // a program's own
    // -------------------------------------------------------------------------
    bool tests_format_own_types()
    {
        const std::vector<color> colors = {color::red, color::green};

        D_TEST_REQUIRE(is(re_std::format("{}|{:>7}|{:.1}", color::red,
                                         color::green, color::green),
                          "red|  green|g"));
        D_TEST_REQUIRE(is(re_std::format("{} {:@} {}", point{1, 2},
                                         point{3, 4}, 5),
                          "<1,2> @3;4 5"));
        D_TEST_REQUIRE(is(re_std::format("{:.1f}|{}", celsius{21.55},
                                         celsius{-3}),
                          "21.6 C|-3 C"));
        D_TEST_REQUIRE(is(re_std::format("{}|{::>6}|{::@}", colors, colors,
                                         std::vector<point>{{5, 6}}),
                          "[\"red\", \"green\"]|[   red,  green]|[@5;6]"));
    #if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        D_TEST_REQUIRE(is(re_std::format("{}|{:5}|", rope{"abc"}, rope{"abc"}),
                          "abc|abc  |"));
        D_TEST_REQUIRE(re_std::format_kind<std::vector<int> > ==
                       re_std::range_format::sequence);
        D_TEST_REQUIRE((re_std::format_kind<std::map<int, int> > ==
                        re_std::range_format::map));
        D_TEST_REQUIRE(re_std::enable_nonlocking_formatter_optimization<int>);
        D_TEST_REQUIRE(
            !re_std::enable_nonlocking_formatter_optimization<point>);
    #else
        D_TEST_REQUIRE(is(re_std::format("{}", rope{"ab"}), "['a', 'b']"));
    #endif

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        D_TEST_REQUIRE((re_std::formattable<int, char>));
        D_TEST_REQUIRE((re_std::formattable<const char*, char>));
        D_TEST_REQUIRE((!re_std::formattable<const char*, wchar_t>));
        D_TEST_REQUIRE((!re_std::formattable<wchar_t, char>));
        D_TEST_REQUIRE((!re_std::formattable<std::string, wchar_t>));
        D_TEST_REQUIRE((re_std::formattable<std::vector<int>, char>));
        D_TEST_REQUIRE((re_std::formattable<counter, char>));
        D_TEST_REQUIRE((!re_std::formattable<const counter, char>));
        D_TEST_REQUIRE((re_std::formattable<point, char>));
        D_TEST_REQUIRE((re_std::formattable<point, wchar_t>));
        D_TEST_REQUIRE((!re_std::formattable<color, wchar_t>));
        D_TEST_REQUIRE((!re_std::formattable<no_text, char>));
        D_TEST_REQUIRE((!re_std::formattable<int*, char>));
        D_TEST_REQUIRE((!re_std::formattable<std::vector<no_text>, char>));
        D_TEST_REQUIRE((!re_std::formattable<std::pair<int, no_text>, char>));
    #endif

        return true;
    }

    // -------------------------------------------------------------------------
    // where it is written
    // -------------------------------------------------------------------------
    bool tests_format_to()
    {
        char              room[8] = "-------";
        std::string       text;
        re_std::string    own;
        std::list<char>   list;
        const std::string longer(1000, 'x');

        D_TEST_REQUIRE(re_std::format_to(room, "{}", 123) == (room + 3));
        D_TEST_REQUIRE(std::string(room) == "123----");

        re_std::format_to(std::back_inserter(text), "{}-{}", longer, 1);
        D_TEST_REQUIRE(text == (longer + "-1"));
        re_std::format_to(re_std::back_insert_iterator<re_std::string>(own),
                          "{:4}|",
                          1);
        D_TEST_REQUIRE(own == "   1|");
        re_std::format_to(std::back_inserter(list), "{}", "abc");
        D_TEST_REQUIRE(std::string(list.begin(), list.end()) == "abc");

        const re_std::format_to_n_result<char*> part =
            re_std::format_to_n(room, 4, "{}", 987654);

        D_TEST_REQUIRE(part.out == (room + 4));
        D_TEST_REQUIRE(part.size == 6);
        D_TEST_REQUIRE(std::string(room) == "9876---");
        D_TEST_REQUIRE(re_std::format_to_n(room, 0, "{}", 1).size == 1);
        D_TEST_REQUIRE(re_std::format_to_n(room, -1, "{}", 1).out == room);
        D_TEST_REQUIRE(std::string(room) == "9876---");

        text.clear();
        D_TEST_REQUIRE(re_std::format_to_n(std::back_inserter(text), 600, "{}",
                                           longer).size == 1000);
        D_TEST_REQUIRE(text.size() == 600);

        D_TEST_REQUIRE(re_std::formatted_size("{:>300}{}", 1, longer) == 1300);
        D_TEST_REQUIRE(re_std::format("{0}{0}", longer).size() == 2000);

        return true;
    }

    // what_is
    //   struct: tells what an argument is kept as.
    struct what_is
    {
        int operator()(re_std::monostate) const    { return 0; }
        int operator()(bool) const                 { return 1; }
        int operator()(char) const                 { return 2; }
        int operator()(int) const                  { return 3; }
        int operator()(unsigned int) const         { return 4; }
        int operator()(long long) const            { return 5; }
        int operator()(unsigned long long) const   { return 6; }
        int operator()(float) const                { return 7; }
        int operator()(double) const               { return 8; }
        int operator()(long double) const          { return 9; }
        int operator()(const char*) const          { return 10; }
        int operator()(re_std::string_view) const  { return 11; }
        int operator()(const void*) const          { return 12; }
        int operator()(
            re_std::basic_format_arg<re_std::format_context>::handle
        ) const                                    { return 13; }
    };

    template<typename Type>
    int kept(
        Type _value
    )
    {
        return re_std::visit_format_arg(
            what_is(),
            re_std::format_args(re_std::make_format_args(_value)).get(0));
    }

    bool tests_format_arguments()
    {
        D_TEST_REQUIRE(kept(true) == 1);
        D_TEST_REQUIRE(kept('a') == 2);
        D_TEST_REQUIRE(kept(static_cast<signed char>(1)) == 3);
        D_TEST_REQUIRE(kept(static_cast<short>(1)) == 3);
        D_TEST_REQUIRE(kept(1) == 3);
        D_TEST_REQUIRE(kept(static_cast<unsigned char>(1)) == 4);
        D_TEST_REQUIRE(kept(1U) == 4);
        D_TEST_REQUIRE(kept(1L) == ((sizeof(long) == sizeof(int)) ? 3 : 5));
        D_TEST_REQUIRE(kept(1LL) == 5);
        D_TEST_REQUIRE(kept(1ULL) == 6);
        D_TEST_REQUIRE(kept(1.0F) == 7);
        D_TEST_REQUIRE(kept(1.0) == 8);
        D_TEST_REQUIRE(kept(1.0L) == 9);
        D_TEST_REQUIRE(kept("a") == 10);
        D_TEST_REQUIRE(kept(std::string("a")) == 11);
        D_TEST_REQUIRE(kept(re_std::string("a")) == 11);
        D_TEST_REQUIRE(kept(nullptr) == 12);
        D_TEST_REQUIRE(kept(point{1, 2}) == 13);
        D_TEST_REQUIRE(kept(std::vector<int>()) == 13);

        int                     number = 5;
        const re_std::format_args none;
        const re_std::string    text =
            re_std::vformat("{0}{0}", re_std::make_format_args(number));

        D_TEST_REQUIRE(text == "55");
        D_TEST_REQUIRE(!none.get(0));
        D_TEST_REQUIRE(none.get(0).visit(what_is()) == 0);
        D_TEST_REQUIRE(re_std::format_args(re_std::make_format_args(number))
                           .get(0)
                           .visit<long>(what_is()) == 3L);

        // a string that is known as the program runs
        const std::string late = "{:03}";

        D_TEST_REQUIRE(is(re_std::format(re_std::dynamic_format(late), 7),
                          "007"));
        D_TEST_REQUIRE(is(re_std::format(re_std::runtime_format(late), 7),
                          "007"));

        return true;
    }

    // -------------------------------------------------------------------------
    // a locale
    // -------------------------------------------------------------------------

    // marks
    //   class: a locale's numbers, as no locale of a system has them.
    class marks
        : public std::numpunct<char>
    {
    protected:
        char do_decimal_point() const override
        {
            return ',';
        }

        char do_thousands_sep() const override
        {
            return '\'';
        }

        std::string do_grouping() const override
        {
            return "\2\3";
        }

        std::string do_truename() const override
        {
            return "ja";
        }

        std::string do_falsename() const override
        {
            return "nein";
        }
    };

    bool tests_format_locale()
    {
        // the C locale, which is set as a program begins, parts nothing off
        D_TEST_REQUIRE(is(re_std::format("{:L} {:L} {:.1Lf}", 1234567, true,
                                         1234.5),
                          "1234567 true 1234.5"));

        // a locale takes a facet of a program's own by its run-time type
    #if RE_STD_HAS_RTTI
        const std::locale odd(std::locale::classic(), new marks);
        char              room[16] = "";

        D_TEST_REQUIRE(is(re_std::format(odd, "{:L} {:L} {:L}", 1234567, true,
                                         false),
                          "12'345'67 ja nein"));
        D_TEST_REQUIRE(is(re_std::format(odd, "{} {} {}", 1234567, true, 0.5),
                          "1234567 true 0.5"));
        D_TEST_REQUIRE(is(re_std::format(odd, "{:.2Lf}|{:L}|{:#Lx}|{:+L}",
                                         -12345.678, 0.5, 0xABCDEF, 100),
                          "-123'45,68|0,5|0xa'bcd'ef|+1'00"));
        D_TEST_REQUIRE(is(re_std::format(odd, "{:9L}|{:<9L}|{:09L}", 12345,
                                         12345, 12345),
                          "   123'45|123'45   |000123'45"));
        D_TEST_REQUIRE(re_std::formatted_size(odd, "{:L}", 12345) == 6);
        D_TEST_REQUIRE(re_std::format_to(room, odd, "{:L}", 12345) ==
                       (room + 6));
        D_TEST_REQUIRE(re_std::format_to_n(room, 2, odd, "{:L}", 12345).size ==
                       6);
    #endif

        return true;
    }

    // -------------------------------------------------------------------------
    // as the program compiles, and against std's
    // -------------------------------------------------------------------------
    bool tests_format_constant()
    {
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        static_assert(re_std::format("{:>5}|{:#x}|{}|{:.2f}", 42, 255, true,
                                     1.005) == "   42|0xff|true|1.00");
        static_assert(re_std::format("{:?} {}", "a\n", 0.1) ==
                      "\"a\\n\" 0.1");
        static_assert(re_std::formatted_size("{:{}}", 1, 300) == 300);
        static_assert(re_std::format(L"{:*^6}", L"ab") == L"**ab**");
    #endif

        return true;
    }

    bool tests_format_against_std()
    {
    #if defined(__cpp_lib_format)
        std::mt19937 random(20261223U);
        const auto   some = [&random](const char* _from)
        {
            return _from[random() % std::string(_from).size()];
        };

        for (int round = 0; round < 20000; ++round)
        {
            std::string spec = "{:";

            if ((random() % 4U) == 0U)
            {
                spec += some("*x0-+ #");
                spec += some("<>^");
            }

            const bool is_number = ((random() % 3U) != 0U);

            if (is_number)
            {
                spec += ((random() % 4U) == 0U) ? std::string(1, some("+- "))
                                                : "";
                spec += ((random() % 4U) == 0U) ? "#" : "";
                spec += ((random() % 4U) == 0U) ? "0" : "";
            }

            if ((random() % 2U) == 0U)
            {
                spec += some("123456789");
                spec += ((random() % 4U) == 0U) ? some("0123") : some("}");
            }

            if (spec.back() == '}')
            {
                spec.pop_back();
            }

            std::string mine;
            std::string std_s;
            const char  kind = is_number ? some("if") : 's';

            if (kind == 'i')
            {
                const long long value =
                    static_cast<long long>(random()) *
                        static_cast<int>(random() % 2000U) - 1000000;

                spec += ((random() % 2U) == 0U) ? some("dxXobB") : some("}");
                spec += (spec.back() == '}') ? "" : "}";
                std_s = std::vformat(spec, std::make_format_args(value));
                mine.assign(re_std::vformat(spec,
                                            re_std::make_format_args(value))
                                .c_str());
            }
            else if (kind == 'f')
            {
                const double value =
                    static_cast<double>(static_cast<int>(random())) /
                        static_cast<double>(1U << (random() % 32U));

                spec += '.';
                spec += some("0123456789");
                spec += some("eEfF");
                spec += '}';
                std_s = std::vformat(spec, std::make_format_args(value));
                mine.assign(re_std::vformat(spec,
                                            re_std::make_format_args(value))
                                .c_str());
            }
            else
            {
                const std::string value(random() % 12U, some("abc "));

                spec += ((random() % 2U) == 0U) ? ".3" : "";
                spec += "s}";
                std_s = std::vformat(spec, std::make_format_args(value));
                mine.assign(re_std::vformat(spec,
                                            re_std::make_format_args(value))
                                .c_str());
            }

            D_TEST_REQUIRE(mine == std_s);
        }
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

    static const struct dj_test_case_spec STRINGS[] =
    {
        D_TEST_CASE(tests_format_fields, "texts, fields and their numbers"),
        D_TEST_CASE(tests_format_refused, "strings that are wrong"),
        D_TEST_CASE(tests_format_constant, "constant expressions"),
        D_TEST_CASE(tests_format_against_std, "random fields, as std's")
    };
    static const struct dj_test_case_spec TYPES[] =
    {
        D_TEST_CASE(tests_format_integers, "integers"),
        D_TEST_CASE(tests_format_bool_and_characters, "bool and characters"),
        D_TEST_CASE(tests_format_floating, "floating-point numbers"),
        D_TEST_CASE(tests_format_long_numbers, "numbers of many places"),
        D_TEST_CASE(tests_format_strings, "strings, std's and re_std's"),
        D_TEST_CASE(tests_format_columns, "widths in columns"),
        D_TEST_CASE(tests_format_escapes, "the type ?"),
        D_TEST_CASE(tests_format_pointers, "pointers"),
        D_TEST_CASE(tests_format_wide, "wchar_t"),
        D_TEST_CASE(tests_format_ranges, "ranges"),
        D_TEST_CASE(tests_format_tuples, "pairs and tuples"),
        D_TEST_CASE(tests_format_own_types, "types of a program's own")
    };
    static const struct dj_test_case_spec PLACES[] =
    {
        D_TEST_CASE(tests_format_to, "arrays, containers and counts"),
        D_TEST_CASE(tests_format_arguments, "arguments that are kept"),
        D_TEST_CASE(tests_format_locale, "a locale's numbers")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "strings",
          "the format string",
          STRINGS,
          sizeof(STRINGS) / sizeof(STRINGS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "types",
          "what is written, and how",
          TYPES,
          sizeof(TYPES) / sizeof(TYPES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "places",
          "where it is written, and by whose rules",
          PLACES,
          sizeof(PLACES) / sizeof(PLACES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "format",
        "text made of values",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <format>",
                              modules,
                              1);
}

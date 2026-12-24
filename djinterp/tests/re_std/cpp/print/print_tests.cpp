/*******************************************************************************
* djinterp [re_std]                                              print_tests.cpp
*
*   re_std's <print>: what goes into a file and into a stream, that it goes out
* in one piece and in its place among what printf writes, what a failure does,
* and the UTF-16 that a console of Windows is given.
*   Nothing here is for the eye: the files are temporary ones, read back.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/print/print_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <cstddef>       // std::size_t
#include <cstdio>        // std::FILE, std::fputs, std::tmpfile
#include <locale>        // std::locale, std::numpunct
#include <sstream>       // std::ostringstream
#include <stdexcept>     // std::runtime_error
#include <streambuf>     // std::streambuf
#include <string>        // std::string
#include <system_error>  // std::system_error
#include <vector>        // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uint_least16_t
#include "../../../../inc/re_std/cpp/print/print"          // the module
#include "../../../../inc/re_std/cpp/print/print_ostream.hpp"  // to a stream


NS_DJINTERP
NS_TESTING

namespace
{
    // nosy, faulty
    //   types whose formatters are below: one prints while it writes, and one
    // throws.
    struct nosy
    {
        std::FILE* file;
    };

    struct faulty
    {
    };

    // scratch
    //   class: a temporary file, closed at its end.
    class scratch
    {
        std::FILE* m_file;

        scratch(const scratch&);
        scratch& operator=(const scratch&);

    public:
        scratch()
            : m_file(nullptr)
        {
        #if defined(_MSC_VER)
            if (::tmpfile_s(&m_file) != 0)
            {
                m_file = nullptr;
            }
        #else
            m_file = std::tmpfile();
        #endif
        }

        ~scratch()
        {
            if (m_file != nullptr)
            {
                std::fclose(m_file);
            }
        }

        std::FILE* get() const
        {
            return m_file;
        }

        // text
        //   function: everything that is in it.
        std::string text() const
        {
            std::string text;

            std::rewind(m_file);

            for (int at = std::fgetc(m_file); at != EOF;
                 at = std::fgetc(m_file))
            {
                text.push_back(static_cast<char>(at));
            }

            return text;
        }
    };

    // refusing, throwing
    //   class: a stream's buffer that takes three characters, and one that
    // takes none and throws.
    class refusing
        : public std::streambuf
    {
    protected:
        std::streamsize xsputn(
            const char*,
            std::streamsize _count
        ) override
        {
            return (_count < 3) ? _count : 3;
        }
    };

    class throwing
        : public std::streambuf
    {
    protected:
        std::streamsize xsputn(
            const char*,
            std::streamsize
        ) override
        {
            throw std::runtime_error("no room");
        }
    };

    // marks
    //   class: a locale's numbers, as no locale of a system has them.
    class marks
        : public std::numpunct<char>
    {
    protected:
        char do_thousands_sep() const override
        {
            return '\'';
        }

        std::string do_grouping() const override
        {
            return "\3";
        }
    };

}  // namespace

NS_END  // testing
NS_END  // djinterp

template<>
struct re_std::formatter<djinterp::testing::nosy>
    : re_std::formatter<re_std::string_view>
{
    re_std::format_context::iterator format(
        const djinterp::testing::nosy& _nosy,
        re_std::format_context&        _context
    ) const
    {
        re_std::println(_nosy.file, "inner");

        return re_std::formatter<re_std::string_view>::format("nosy",
                                                              _context);
    }
};

template<>
struct re_std::formatter<djinterp::testing::faulty>
    : re_std::formatter<re_std::string_view>
{
    re_std::format_context::iterator format(
        const djinterp::testing::faulty&,
        re_std::format_context&
    ) const
    {
        throw std::runtime_error("faulty");
    }
};

NS_DJINTERP
NS_TESTING

namespace
{
    // -------------------------------------------------------------------------
    // a file
    // -------------------------------------------------------------------------
    bool tests_print_file()
    {
        const scratch     file;
        const std::string name = "teer";

        D_TEST_REQUIRE(file.get() != nullptr);
        re_std::print(file.get(), "{} is {:.2f}", name, 1.5);
        re_std::print(file.get(), "{{}}|");
        re_std::println(file.get(), "{:>4}", 7);
        re_std::println(file.get());
        re_std::println(file.get(), "{}", std::vector<int>{1, 2});
        re_std::println(file.get(), "");
        re_std::print(file.get(), "");
        D_TEST_REQUIRE(file.text() ==
                       "teer is 1.50{}|   7\n\n[1, 2]\n\n");

        return true;
    }

    bool tests_print_vprint()
    {
        const scratch file;
        int           value = 5;

        D_TEST_REQUIRE(file.get() != nullptr);
        re_std::vprint_unicode(file.get(),
                               "{0}{0}",
                               re_std::make_format_args(value));
        re_std::vprint_unicode_buffered(file.get(),
                                        "|{:02}",
                                        re_std::make_format_args(value));
        re_std::vprint_nonunicode(file.get(),
                                  "|{:#x}",
                                  re_std::make_format_args(value));
        re_std::vprint_nonunicode_buffered(file.get(),
                                           "|{}\xE9",
                                           re_std::make_format_args(value));
        D_TEST_REQUIRE(file.text() == "55|05|0x5|5\xE9");

        return true;
    }

    // stdout is not to be read back: these write nothing to it
    bool tests_print_stdout()
    {
        const std::string late = "{}";

        re_std::print("");
        re_std::print("{}", "");
        re_std::print(re_std::dynamic_format(late), "");
        re_std::vprint_unicode("", re_std::make_format_args());
        re_std::vprint_unicode_buffered("", re_std::make_format_args());
        re_std::vprint_nonunicode("", re_std::make_format_args());
        re_std::vprint_nonunicode_buffered("", re_std::make_format_args());

        return true;
    }

    // among printf's, and longer than any room there is
    bool tests_print_order()
    {
        const scratch     file;
        const std::string longer(100000, 'x');

        D_TEST_REQUIRE(file.get() != nullptr);
        std::fputs("a", file.get());
        re_std::print(file.get(), "{}", 'b');
        std::fputs("c", file.get());
        re_std::println(file.get(), "{}", longer);
        std::fputs("d", file.get());
        D_TEST_REQUIRE(file.text() == ("abc" + longer + "\nd"));

        return true;
    }

    // a text is made before any of it is written
    bool tests_print_whole()
    {
        const scratch file;
        bool          thrown = false;

        D_TEST_REQUIRE(file.get() != nullptr);
        re_std::print(file.get(), "outer {} outer|", nosy{file.get()});

        try
        {
            re_std::print(file.get(), "never {}", faulty());
        }
        catch (const std::runtime_error&)
        {
            thrown = true;
        }

        D_TEST_REQUIRE(thrown);

        try
        {
            int value = 1;

            thrown = false;
            re_std::vprint_unicode(file.get(),
                                   "never {:s}",
                                   re_std::make_format_args(value));
        }
        catch (const re_std::format_error&)
        {
            thrown = true;
        }

        D_TEST_REQUIRE(thrown);
        D_TEST_REQUIRE(file.text() == "inner\nouter nosy outer|");

        return true;
    }

    // stdin takes no text
    bool tests_print_failure()
    {
        bool thrown = false;

        try
        {
            re_std::println(stdin, "{}", 1);
        }
        catch (const std::system_error& error)
        {
            thrown = (error.code().value() != 0);
        }

        D_TEST_REQUIRE(thrown);
        std::clearerr(stdin);

        return true;
    }

    // -------------------------------------------------------------------------
    // a stream
    // -------------------------------------------------------------------------
    bool tests_print_stream()
    {
        std::ostringstream stream;
        int                value = 5;

        // no width of the stream's, and no flag of it
        stream.width(20);
        stream << std::hex;
        re_std::print(stream, "{} {:.1f}|", 255, 2.0);
        re_std::println(stream, "{}", "line");
        re_std::println(stream);
        re_std::vprint_unicode(stream, "{}", re_std::make_format_args(value));
        re_std::vprint_nonunicode(stream,
                                  "{:03}",
                                  re_std::make_format_args(value));
        D_TEST_REQUIRE(stream.str() == "255 2.0|line\n\n5005");
        D_TEST_REQUIRE(stream.good());

    #if RE_STD_HAS_RTTI
        // a stream's own locale, which is not the one that is set
        stream.str("");
        stream.imbue(std::locale(std::locale::classic(), new marks));
        re_std::print(stream, "{:L} {}", 1234567, 1234567);
        D_TEST_REQUIRE(stream.str() == "1'234'567 1234567");
    #endif

        // nothing goes to one that has failed
        stream.str("");
        stream.setstate(std::ios_base::failbit);
        re_std::print(stream, "{}", 1);
        D_TEST_REQUIRE(stream.str().empty());

        return true;
    }

    bool tests_print_stream_failure()
    {
        refusing     few;
        throwing     none;
        std::ostream stream(&few);
        bool         thrown = false;

        re_std::print(stream, "{}", "ab");
        D_TEST_REQUIRE(stream.good());
        re_std::print(stream, "{}", "abcd");
        D_TEST_REQUIRE(stream.bad());

        // what the buffer throws is kept, unless the stream is to throw
        stream.rdbuf(&none);
        D_TEST_REQUIRE(stream.good());
        re_std::print(stream, "{}", "abcd");
        D_TEST_REQUIRE(stream.bad());
        stream.clear();
        stream.exceptions(std::ios_base::badbit);

        try
        {
            re_std::print(stream, "{}", "abcd");
        }
        catch (const std::runtime_error& error)
        {
            thrown = (std::string(error.what()) == "no room");
        }

        D_TEST_REQUIRE(thrown);
        D_TEST_REQUIRE(stream.bad());

        // what a formatter throws goes on, and is no fault of the stream's
        std::ostringstream sound;

        sound.exceptions(std::ios_base::badbit | std::ios_base::failbit);
        thrown = false;

        try
        {
            re_std::print(sound, "never {}", faulty());
        }
        catch (const std::runtime_error&)
        {
            thrown = true;
        }

        D_TEST_REQUIRE(thrown);
        D_TEST_REQUIRE(sound.good());
        D_TEST_REQUIRE(sound.str().empty());

        return true;
    }

    // -------------------------------------------------------------------------
    // UTF-16
    // -------------------------------------------------------------------------

    // widened
    //   function: a text in UTF-16, made in rooms of a few units.
    template<std::size_t Room>
    std::vector<unsigned> widened(
        const std::string& _text
    )
    {
        const char*            at  = _text.data();
        const char* const      end = at + _text.size();
        re_std::uint_least16_t room[Room];
        std::vector<unsigned>  units;

        while (at != end)
        {
            const std::size_t size =
                re_std::internal::print_widen(at, end, room, Room);

            for (std::size_t i = 0; i < size; ++i)
            {
                units.push_back(room[i]);
            }
        }

        return units;
    }

    bool tests_print_widen()
    {
        // a, U+E9, U+20AC, U+1F600, U+10FFFF
        const std::string text =
            "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80\xF4\x8F\xBF\xBF";
        const std::vector<unsigned> units =
            {0x61, 0xE9, 0x20AC, 0xD83D, 0xDE00, 0xDBFF, 0xDFFF};

        D_TEST_REQUIRE(widened<64>(text) == units);
        D_TEST_REQUIRE(widened<2>(text) == units);
        D_TEST_REQUIRE(widened<3>(text) == units);
        D_TEST_REQUIRE(widened<4>("").empty());

        // a byte that begins nothing, a character cut off, and a surrogate
        D_TEST_REQUIRE((widened<8>("a\x80" "b") ==
                        std::vector<unsigned>{0x61, 0xFFFD, 0x62}));
        D_TEST_REQUIRE((widened<8>("\xE2\x82" "b") ==
                        std::vector<unsigned>{0xFFFD, 0x62}));
        D_TEST_REQUIRE(widened<8>("\xED\xA0\x80").front() == 0xFFFD);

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

    static const struct dj_test_case_spec FILES[] =
    {
        D_TEST_CASE(tests_print_file, "print and println"),
        D_TEST_CASE(tests_print_vprint, "arguments that are kept"),
        D_TEST_CASE(tests_print_stdout, "stdout"),
        D_TEST_CASE(tests_print_order, "in its place, at any length"),
        D_TEST_CASE(tests_print_whole, "whole or not at all"),
        D_TEST_CASE(tests_print_failure, "a file that takes nothing")
    };
    static const struct dj_test_case_spec STREAMS[] =
    {
        D_TEST_CASE(tests_print_stream, "print and println"),
        D_TEST_CASE(tests_print_stream_failure, "a stream that fails")
    };
    static const struct dj_test_case_spec CONSOLES[] =
    {
        D_TEST_CASE(tests_print_widen, "from UTF-8 to UTF-16")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "files",
          "a file of the C library",
          FILES,
          sizeof(FILES) / sizeof(FILES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "streams",
          "a std::ostream",
          STREAMS,
          sizeof(STREAMS) / sizeof(STREAMS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "consoles",
          "what a console of Windows is given",
          CONSOLES,
          sizeof(CONSOLES) / sizeof(CONSOLES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "print",
        "text made of values, printed",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <print>",
                              modules,
                              1);
}

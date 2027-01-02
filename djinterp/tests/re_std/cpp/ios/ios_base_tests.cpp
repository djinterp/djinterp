/*******************************************************************************
* djinterp [re_std]                                           ios_base_tests.cpp
*
*   re_std's ios_base: its flags; the words and pointers of a stream's own, by
* the numbers that xalloc gives; the functions that are called for its events;
* and failure, with the code and the category of the stream classes.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/ios/ios_base_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <cstring>  // std::strstr
#include <string>   // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/ios/ios"                    // tested here
#include "../../../../inc/re_std/cpp/string/string"              // string
#include "../../../../inc/re_std/cpp/system_error/system_error"  // errc


NS_DJINTERP
NS_TESTING

namespace
{
    // stream
    //   class: an ios_base that can be made.
    class stream
        : public re_std::ios_base
    {
    public:
        stream()
        {}

        using re_std::ios_base::call_back;
        using re_std::ios_base::has_lost_words;
    };

    // calls, call_count
    //   variable: what called_back was called with, ten times the event and the
    // index, and how often.
    int calls[4];
    int call_count = 0;

    void
    called_back(
        re_std::ios_base::event _event,
        re_std::ios_base&,
        int                     _index
    )
    {
        if (call_count < 4)
        {
            calls[call_count] = (10 * static_cast<int>(_event)) + _index;
        }

        ++call_count;

        return;
    }

    /*
    tests_ios_base_flags
      The flags in their groups, the precision and the width.
    */
    bool
    tests_ios_base_flags()
    {
        typedef re_std::ios_base base;

        stream made;

        D_TEST_REQUIRE( (made.flags() == (base::skipws | base::dec))  &&
                        (made.precision() == 6)                       &&
                        (made.width() == 0) );
        made.setf(base::hex, base::basefield);
        D_TEST_REQUIRE( (made.flags() & base::basefield) == base::hex );
        made.unsetf(base::skipws);
        D_TEST_REQUIRE( (made.flags() == base::hex)  &&
                        (made.width(7) == 0)         &&
                        (made.width() == 7) );

        return true;
    }

    /*
    tests_ios_base_words
      Every number has a word and a pointer in every stream, 0 and null until
    they are assigned; a number that cannot be has a spare one.
    */
    bool
    tests_ios_base_words()
    {
        const int one = re_std::ios_base::xalloc();
        const int two = re_std::ios_base::xalloc();
        stream    made;

        D_TEST_REQUIRE(two == one + 1);
        D_TEST_REQUIRE( (made.iword(one) == 0) && (!made.pword(two)) );
        made.iword(one) = 3;
        made.pword(two) = &made;
        made.iword(200) = 9;
        D_TEST_REQUIRE( (made.iword(one) == 3)      &&
                        (made.pword(two) == &made)  &&
                        (made.iword(two) == 0)      &&
                        (made.iword(200) == 9)      &&
                        (made.iword(199) == 0) );
        D_TEST_REQUIRE(!made.has_lost_words());
        made.iword(-1) = 5;
        D_TEST_REQUIRE( (made.iword(-1) == 0)    &&
                        (made.has_lost_words())  &&
                        (!made.has_lost_words()) );

        return true;
    }

    /*
    tests_ios_base_callbacks
      The last registered is called first, and all of them as the stream goes.
    */
    bool
    tests_ios_base_callbacks()
    {
        call_count = 0;

        {
            stream made;

            made.register_callback(called_back, 1);
            made.register_callback(called_back, 2);
            made.call_back(re_std::ios_base::copyfmt_event);
            D_TEST_REQUIRE( (call_count == 2)  &&
                            (calls[0] == 22)   &&
                            (calls[1] == 21) );
        }

        D_TEST_REQUIRE( (call_count == 4) && (calls[2] == 2) &&
                        (calls[3] == 1) );

        return true;
    }

    /*
    tests_ios_base_failure
      failure is a system_error whose code is io_errc::stream unless given, of
    a text in either library's string.
    */
    bool
    tests_ios_base_failure()
    {
        typedef re_std::ios_base::failure failure;

        const failure plain("no such stream");
        const failure own(re_std::string("read"),
                          re_std::make_error_code(re_std::errc::io_error));
        const failure stds(std::string("written"));

        D_TEST_REQUIRE( (std::strstr(plain.what(), "no such stream"))  &&
                        (std::strstr(own.what(), "read"))              &&
                        (std::strstr(stds.what(), "written")) );
        D_TEST_REQUIRE( (plain.code() == re_std::io_errc::stream)  &&
                        (stds.code() == plain.code())              &&
                        (own.code() == re_std::errc::io_error)     &&
                        (own.code() != plain.code()) );
        D_TEST_REQUIRE(
            (plain.code().category() == re_std::iostream_category())       &&
            (std::string(re_std::iostream_category().name()) == "iostream") );

    #if RE_STD_HAS_EXCEPTIONS
        bool is_caught = false;

        try
        {
            throw failure("thrown");
        }
        catch (const re_std::system_error& _error)
        {
            is_caught = (_error.code() == re_std::io_errc::stream);
        }

        D_TEST_REQUIRE(is_caught);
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

    static const struct dj_test_case_spec CASES[] =
    {
        D_TEST_CASE(tests_ios_base_flags, "its flags"),
        D_TEST_CASE(tests_ios_base_words, "words of a stream's own"),
        D_TEST_CASE(tests_ios_base_callbacks, "functions that it calls"),
        D_TEST_CASE(tests_ios_base_failure, "what a stream throws")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "ios_base",
          "what every stream has",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "ios_base",
        "what every stream has",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's ios_base",
                              modules,
                              1);
}

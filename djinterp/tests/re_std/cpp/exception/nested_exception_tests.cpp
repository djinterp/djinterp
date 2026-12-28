/*******************************************************************************
* djinterp [re_std]                                   nested_exception_tests.cpp
*
*   re_std's throw_with_nested and rethrow_if_nested: an exception that keeps
* the one in flight, and gives it back; which types cannot keep one; and that
* what std throws re_std gives back, and the other way round.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/exception/nested_exception_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <exception>    // std::throw_with_nested, std::rethrow_if_nested
#include <stdexcept>    // std::runtime_error
#include <string>       // std::string
#include <type_traits>  // std::decay
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/exception/exception"  // tested here


NS_DJINTERP
NS_TESTING

namespace
{
    // last
    //   struct: an exception that nothing derives from.
    struct last final
    {
        int value;
    };

    // keeper
    //   struct: an exception that keeps one of itself.
    struct keeper
        : std::runtime_error,
          re_std::nested_exception
    {
        keeper()
            : std::runtime_error("keeper")
        {}
    };

    // closed
    //   struct: an exception whose nested one nobody may ask for.
    struct closed
        : std::runtime_error,
          private re_std::nested_exception
    {
        closed()
            : std::runtime_error("closed")
        {}
    };

    /*
    kept_in
      The int that was in flight as _thrown was thrown with it, as a handler of
    _thrown's own type gets it back; -1 where there is none.
    */
    template<typename Type>
    int
    kept_in(
        Type&& _thrown,
        int    _in_flight
    )
    {
        // exception_type
        //   type: what is caught.
        typedef typename std::decay<Type>::type exception_type;

        try
        {
            try
            {
                throw _in_flight;
            }
            catch (int)
            {
                re_std::throw_with_nested(static_cast<Type&&>(_thrown));
            }
        }
        catch (const exception_type& _exception)
        {
            try
            {
                re_std::rethrow_if_nested(_exception);
            }
            catch (int _kept)
            {
                return _kept;
            }
        }

        return -1;
    }

    /*
    tests_nested_exception_kept
      A class that can be derived from keeps the exception in flight; what is
    final and what is no class is thrown as it is.
    */
    bool
    tests_nested_exception_kept()
    {
        const std::runtime_error constant("constant");
        const last               end = { 3 };

    #if RE_STD_HAS_RTTI
        D_TEST_REQUIRE( (kept_in(std::runtime_error("one"), 7) == 7) &&
                        (kept_in(constant, 8) == 8) );
    #endif
        D_TEST_REQUIRE( (kept_in(end, 7) == -1) && (kept_in(5L, 7) == -1) );
        D_TEST_REQUIRE(std::string(constant.what()) == "constant");

        return true;
    }

    /*
    tests_nested_exception_own
      One that keeps an exception of itself is thrown as it is, with the one it
    had; one whose nested exception is private gives nothing.
    */
    bool
    tests_nested_exception_own()
    {
        try
        {
            throw 9;
        }
        catch (int)
        {
            const keeper own;

            D_TEST_REQUIRE(kept_in(own, 10) == 9);

            re_std::rethrow_if_nested(closed());
        }

        return true;
    }

    /*
    tests_nested_exception_std
      What the one library throws the other gives back.
    */
    bool
    tests_nested_exception_std()
    {
        int kept = 0;

    #if RE_STD_HAS_RTTI
        try
        {
            try
            {
                throw 1;
            }
            catch (int)
            {
                std::throw_with_nested(std::runtime_error("std's"));
            }
        }
        catch (const std::exception& _exception)
        {
            try
            {
                re_std::rethrow_if_nested(_exception);
            }
            catch (int _kept)
            {
                kept += _kept;
            }
        }

        try
        {
            try
            {
                throw 2;
            }
            catch (int)
            {
                re_std::throw_with_nested(std::runtime_error("re_std's"));
            }
        }
        catch (const std::exception& _exception)
        {
            try
            {
                std::rethrow_if_nested(_exception);
            }
            catch (int _kept)
            {
                kept += _kept;
            }
        }

        D_TEST_REQUIRE(kept == 3);
    #else
        D_TEST_REQUIRE(kept == 0);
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
        D_TEST_CASE(tests_nested_exception_kept, "which types keep one"),
        D_TEST_CASE(tests_nested_exception_own, "one that keeps its own"),
        D_TEST_CASE(tests_nested_exception_std, "std's and re_std's together")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "nested_exception",
          "an exception that keeps another",
          CASES,
          sizeof(CASES) / sizeof(CASES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "nested_exception",
        "an exception that keeps another",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's nested_exception",
                              modules,
                              1);
}

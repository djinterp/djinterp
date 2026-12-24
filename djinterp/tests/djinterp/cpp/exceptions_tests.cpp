/*******************************************************************************
* djinterp [core]                                           exceptions_tests.cpp
*
* What the framework does where exceptions are on and where they are off, in
* DTest's C face, which uses none: D_TRY and its handlers (c/djinterp_cpp.h 2.5),
* and headers that catch at a boundary. The file is built twice, with exceptions
* and without, so that a header with a bare try, or one that throws, stops the
* build here.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/exceptions_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <new>      // std::bad_alloc
#include <string>   // std::string
// djinterp
#include "../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../inc/djinterp/cpp/container/buffer/text_buffer.hpp"
#include "../../../inc/djinterp/cpp/container/tree/nary/nary_tree.hpp"
#include "../../../inc/djinterp/cpp/util/output/output_stream_std.hpp"
#include "../../../inc/djinterp/modules/parse/cpp/expr/parse.hpp"
#include "../../../inc/djinterp/modules/parse/cpp/expr/render.hpp"
#include "../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../inc/djinterp/modules/test/cpp/sync/test_sync.hpp"
#include "../../../inc/djinterp/modules/test/cpp/sync/test_thread.hpp"
#include "../../../inc/djinterp/modules/test/cpp/test_exception.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    // raise
    //   function: throws what it is asked: 1 a std::bad_alloc, 2 an int.
    void
    raise(
        int _what
    )
    {
        if (_what == 1)
        {
            throw std::bad_alloc();
        }

        if (_what == 2)
        {
            throw 2;
        }

        return;
    }
#else
    // raise
    //   function: nothing: where exceptions are off nothing throws.
    void
    raise(
        int
    )
    {
        return;
    }
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    // THROWS
    //   constant: what a handler reached is worth: 1 where there are any.
    const int THROWS = D_ENV_CPP98_HAS_EXCEPTION;

    // outcome
    //   function: 0 when raise returned, 1 when it threw a std::bad_alloc, and
    // 3 when it threw something else.
    int
    outcome(
        int _what
    )
    {
        D_TRY
        {
            raise(_what);
        }
        D_CATCH(const std::bad_alloc&)
        {
            return 1;
        }
        D_CATCH_ALL
        {
            return 3;
        }

        return 0;
    }

    // passed_on
    //   function: outcome, through a handler that throws what it caught on.
    int
    passed_on(
        int _what
    )
    {
        D_TRY
        {
            D_TRY
            {
                raise(_what);
            }
            D_CATCH_ALL
            {
                D_RETHROW;
            }
        }
        D_CATCH_ALL
        {
            return 1;
        }

        return 0;
    }
}

/*
tests_exceptions_guard
  D_TRY, D_CATCH, D_CATCH_ALL and D_RETHROW.
  Tests the following:
  - the guarded block runs, and no handler, when nothing is thrown
  - what is thrown reaches the handler for its type, or the last one
  - a handler throws on what it caught
*/
static bool
tests_exceptions_guard()
{
    D_TEST_REQUIRE( (outcome(0) == 0)       &&
                    (outcome(1) == THROWS)  &&
                    (outcome(2) == (3 * THROWS)) );
    D_TEST_REQUIRE( (passed_on(0) == 0) &&
                    (passed_on(2) == THROWS) );

    return true;
}

/*
tests_exceptions_text
  What DTest reads of an exception it caught.
  Tests the following:
  - no text for none captured
  - the text of what a handler holds, by hand and captured, where there are any
*/
static bool
tests_exceptions_text()
{
    std::string        text;
    std::exception_ptr captured;

    D_TEST_REQUIRE(test::internal::captured_what(captured).empty());

    D_TRY
    {
        raise(2);
    }
    D_CATCH_ALL
    {
        text     = test::internal::caught_what();
        captured = std::current_exception();
    }

    D_TEST_REQUIRE(text == ((THROWS == 1) ? "unknown exception" : ""));
    D_TEST_REQUIRE(test::internal::captured_what(captured) == text);

    return true;
}

/*
tests_exceptions_headers
  Headers that catch, or that report a refused resource, at work.
  Tests the following:
  - text written to a std::string through the output stream
  - a buffer, a tree and a thread of DTest's, made and used
*/
static bool
tests_exceptions_headers()
{
    std::string   written;
    DOutputStream stream;

    D_TEST_REQUIRE(attach_std_string(stream, written));
    D_TEST_REQUIRE( (stream.write("abc", 3u))  &&
                    (stream.flush())           &&
                    (written == "abc") );

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    container::DTextBuffer<> buffer("abc");
    DNaryTree<int>           tree;

    buffer.append(buffer.view());
    tree.append_child(tree.emplace_root(1), 2);
    D_TEST_REQUIRE( (buffer.to_text() == "abcabc") &&
                    (tree.size() == 2u) );
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    test::DTestLatch latch(1u);

    latch.count_down();
    latch.wait();
    D_TEST_REQUIRE(latch.try_wait());

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  The runner: one module of one block.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_exceptions_guard,
                    "a guarded block and its handlers"),
        D_TEST_CASE(tests_exceptions_text,
                    "the text of what was caught"),
        D_TEST_CASE(tests_exceptions_headers,
                    "headers that catch, at work")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "exceptions",
          "D_TRY and what is built on it, with exceptions and without",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "exceptions",
        "the framework where exceptions are on, and where they are off",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "exceptions, on and off",
                              modules,
                              1);
}

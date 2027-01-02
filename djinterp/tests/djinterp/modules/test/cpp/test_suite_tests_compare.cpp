/*******************************************************************************
* djinterp [test]                                   test_suite_tests_compare.cpp
*
* test_suite.h from C++, section 8: the checks of cpp/test_compare.hpp that
* keep both values. to_test_text for each kind and a type's own; the untyped
* names by template; D_TEST_REQUIRE_THAT's comparison and its labels; what
* the C++ face's run_test says; and the CHECK forms in a suite given.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_compare.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <cstddef>      // std::size_t
#include <ostream>      // std::ostream
#include <string>       // std::string
#include <type_traits>  // std::true_type, std::false_type
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "djinterp/modules/test/cpp/test_compare.hpp"   // under test
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


// the inner tests' types: one shown by its own to_test_text, one by a
// specialisation, one by operator<<, one by nothing
//------------------------------------------------------------------------------
namespace compare_shop
{
    // money
    //   struct: shown by a to_test_text beside it.
    struct money
    {
        long cents;
    };

    inline
    bool
    operator==(
        const money& _a,
        const money& _b
    )
    {
        return (_a.cents == _b.cents);
    }

    inline
    std::string
    to_test_text(
        const money& _m
    )
    {
        return "$" + std::to_string(_m.cents / 100) + "." +
               std::to_string(_m.cents % 100);
    }

    // weight
    //   struct: shown by a specialisation of DTestText.
    struct weight
    {
        int grams;
    };

    // point
    //   struct: shown by its operator<<.
    struct point
    {
        int x;
        int y;
    };

    inline
    std::ostream&
    operator<<(
        std::ostream& _out,
        const point&  _p
    )
    {
        return _out << '(' << _p.x << ", " << _p.y << ')';
    }

    // plain
    //   struct: shown by nothing, as {?}; ordered by <.
    struct plain
    {
        int x;
    };

    inline
    bool
    operator<(
        const plain& _a,
        const plain& _b
    )
    {
        return (_a.x < _b.x);
    }

    // colour
    //   enum: shown by its integer.
    enum class colour
    {
        red  = 1,
        blue = 4
    };
}

NS_DJINTERP
NS_TEST

// DTestText<compare_shop::weight>
//   struct: a weight in grams.
template<>
struct DTestText<compare_shop::weight>
{
    static
    std::string
    make(
        const compare_shop::weight& _w
    )
    {
        return std::to_string(_w.grams) + " g";
    }
};

NS_END  // test
NS_END  // djinterp

NS_DJINTERP
NS_TESTING

// compare_and_refused
//   struct: whether `that && x` compiles for a piece of REQUIRE_THAT's
// expression: it must not.
template<typename T,
         typename = void>
struct compare_and_refused
    : std::true_type
{};

template<typename T>
struct compare_and_refused<T,
                           decltype((void)(std::declval<const T&>() && true))>
    : std::false_type
{};

static_assert(compare_and_refused<
                  ::djinterp::test::internal::DTestLeft<int> >::value,
              "a bare && after REQUIRE_THAT's first operand is refused");
static_assert(compare_and_refused<
                  ::djinterp::test::internal::DTestBinary<D_TEST_OP_EQ,
                                                          int,
                                                          int> >::value,
              "a bare && after REQUIRE_THAT's comparison is refused");

/*
suite_inner_compare_fail
  An inner test whose value checks fail, each a different way; it goes on.
*/
static bool
suite_inner_compare_fail()
{
    const std::vector<int>    v(3);
    const unsigned            u     = 7u;
    const int                 neg   = -1;
    const char*               name  = "beta";
    const compare_shop::money m{ 240 };
    std::string               label = "alpha";

    (void)D_TEST_EXPECT_EQ(v.size(), 4u);
    (void)D_TEST_EXPECT_EQ(u, neg);
    (void)D_TEST_EXPECT_EQ(name, "bets");
    (void)D_TEST_EXPECT_EQ(label, std::string("alphb"));
    (void)D_TEST_EXPECT_THAT(m == compare_shop::money{ 250 });
    (void)D_TEST_EXPECT_THAT(v.size() > 5u);
    (void)D_TEST_EXPECT_THAT(v.empty());
    (void)D_TEST_EXPECT_THAT(compare_shop::plain{ 3 } <
                             compare_shop::plain{ 2 });

    return true;
}

/*
suite_inner_compare_pass
  An inner test whose value checks hold.
*/
static bool
suite_inner_compare_pass()
{
    const char  a[4] = "abc";
    const char* b    = "abc";

    D_TEST_REQUIRE_EQ(a, b);
    D_TEST_REQUIRE_NE(1, 2);
    D_TEST_REQUIRE_LT(-1, 1);
    D_TEST_REQUIRE_THAT(std::string("b") > std::string("a"));
    D_TEST_REQUIRE_THAT(b);

    return true;
}

/*
tests_suite_compare_text
  to_test_text.
  Tests the following:
  - a bool as a word, an integer as C shows it, a character quoted with its
    code, a double by the fewest digits, an enumerator by its integer
  - a C string, a char array and a std::string quoted; nullptr by name; a
    null pointer as NULL
  - a type's own to_test_text, found beside it; a specialisation of
    DTestText; operator<<; and {?} for a type with none
*/
bool
tests_suite_compare_text()
{
    using ::djinterp::test::internal::shown;

    const char  word[6] = "hello";
    const int*  none    = nullptr;

    D_TEST_EXPECT(shown(true) == "true");
    D_TEST_EXPECT(shown(-42) == "-42");
    D_TEST_EXPECT(shown(300u) == "300 (0x12c)");
    D_TEST_EXPECT(shown('a') == "'a' (97)");
    D_TEST_EXPECT(shown(0.1 + 0.2) == "0.30000000000000004");
    D_TEST_EXPECT(shown(compare_shop::colour::blue) == "4");
    D_TEST_EXPECT(shown("a\"b") == "\"a\\\"b\"");
    D_TEST_EXPECT(shown(word) == "\"hello\"");
    D_TEST_EXPECT(shown(std::string("x\ny")) == "\"x\\ny\"");
    D_TEST_EXPECT(shown(nullptr) == "nullptr");
    D_TEST_EXPECT(shown(none) == "NULL");
    D_TEST_EXPECT(shown(compare_shop::money{ 1205 }) == "$12.5");
    D_TEST_EXPECT(shown(compare_shop::weight{ 12 }) == "12 g");
    D_TEST_EXPECT(shown(compare_shop::point{ 1, 2 }) == "(1, 2)");
    D_TEST_EXPECT(shown(compare_shop::plain{ 1 }) == "{?}");

    return true;
}

/*
tests_suite_compare_fail
  Value checks that fail, and what the report shows beneath each.
  Tests the following:
  - the untyped names compare with the operator, an unsigned and a signed
    side as the expression would, and show each side's value
  - two C strings compare by strcmp, both shown, and a caret marks where
    they differ; so do two std::string
  - REQUIRE_THAT labels each side as written, by its own to_test_text
  - a bool alone shows no value; a type with no text shows {?}
*/
bool
tests_suite_compare_fail()
{
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_compare_fail,
                                                     "checks that fail");

    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_REQUIRE(summary.checks == 8);
    D_TEST_REQUIRE(summary.checks_failed == 8);
    D_TEST_EXPECT(report.find("v.size() == 4u\n"
                              "               v.size(): 3\n"
                              "               4u:       4\n") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("u == neg\n"
                              "               u:   7\n"
                              "               neg: -1\n") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("name == \"bets\"\n"
                              "               name:   \"beta\"\n"
                              "               \"bets\": \"bets\"\n"
                              "                           ^\n") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("label:") != std::string::npos);
    D_TEST_EXPECT(report.find(" \"alpha\"\n") != std::string::npos);
    D_TEST_EXPECT(report.find("m == compare_shop::money{ 250 }\n"
                              "               m: ") != std::string::npos);
    D_TEST_EXPECT(report.find(" $2.40\n") != std::string::npos);
    D_TEST_EXPECT(report.find("compare_shop::money{ 250 }: $2.50\n") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("v.size() > 5u\n"
                              "               v.size(): 3\n") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("v.empty()\n          FAIL") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("compare_shop::plain{ 3 }: {?}\n") !=
                  std::string::npos);

    return true;
}

/*
tests_suite_compare_pass
  Value checks that hold.
  Tests the following:
  - a char array and a C string compare equal by strcmp
  - REQUIRE_THAT holds for a comparison of std::string, and for a pointer
    that is not null
  - five checks, none failed
*/
bool
tests_suite_compare_pass()
{
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_compare_pass,
                                                     "checks that hold");

    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_EXPECT(summary.checks == 5);
    D_TEST_EXPECT(summary.checks_failed == 0);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);

    return true;
}

/*
tests_suite_compare_split
  REQUIRE_THAT's labels, from its text.
  Tests the following:
  - the one place the operator stands outside brackets and quotes splits
    the text, the spaces around it dropped
  - an operator inside parentheses, brackets, braces or a string is passed
    over; `<<` and `->` are not `<` or `>`
  - two places, as a template's `<` and the comparison's, split nowhere
*/
bool
tests_suite_compare_split()
{
    using ::djinterp::test::internal::split_text;

    std::string left;
    std::string right;

    D_TEST_EXPECT(split_text("f(a == b) == c[i == j]",
                             D_TEST_OP_EQ,
                             left,
                             right));
    D_TEST_EXPECT( (left == "f(a == b)") &&
                   (right == "c[i == j]") );
    D_TEST_EXPECT(split_text("s == \"x == y\"",
                             D_TEST_OP_EQ,
                             left,
                             right));
    D_TEST_EXPECT(right == "\"x == y\"");
    D_TEST_EXPECT(split_text("(a << 2) < p->n",
                             D_TEST_OP_LT,
                             left,
                             right));
    D_TEST_EXPECT( (left == "(a << 2)") &&
                   (right == "p->n") );
    D_TEST_EXPECT(!split_text("std::less<int>()(a, b) < c",
                              D_TEST_OP_LT,
                              left,
                              right));
    D_TEST_EXPECT(!split_text("a",
                              D_TEST_OP_EQ,
                              left,
                              right));

    return true;
}

/*
tests_suite_compare_cpp_run
  The checks under the C++ face's runner, through its check sink.
  Tests the following:
  - run_test fails the failing test with its eight checks, and what it
    said holds each value's line beneath its check
  - the passing test's five checks are counted
*/
bool
tests_suite_compare_cpp_run()
{
    ::djinterp::test::DTestSpec pass;
    ::djinterp::test::DTestSpec fail;

    pass.name = "pass";
    pass.fn   = &suite_inner_compare_pass;
    fail.name = "fail";
    fail.fn   = &suite_inner_compare_fail;

    const ::djinterp::test::DTestRun held = ::djinterp::test::run_test(pass);
    const ::djinterp::test::DTestRun lost = ::djinterp::test::run_test(fail);
    bool                             said = false;

    // a value's line, after its check's
    for (std::size_t i = 1; i < lost.said.size(); ++i)
    {
        if ( (lost.said[i - 1].find("u == neg") != std::string::npos) &&
             (lost.said[i] == "     u:   7") )
        {
            said = true;
        }
    }

    D_TEST_EXPECT(held.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT(held.checks == 5);
    D_TEST_EXPECT(lost.status == ::djinterp::test::DTestStatus::failed);
    D_TEST_EXPECT( (lost.checks == 8) &&
                   (lost.checks_failed == 8) );
    D_TEST_EXPECT(said);

    return true;
}

/*
tests_suite_compare_in_suite
  The CHECK forms, recorded in a suite given.
  Tests the following:
  - D_TEST_CHECK_EQ and D_TEST_CHECK_THAT record in that suite, giving
    their results: four checks, two failed
*/
bool
tests_suite_compare_in_suite()
{
    struct dj_test_suite* const  suite   = d_test_suite_new();
    std::FILE* const             stream  = suite_scratch();
    struct dj_test_suite_options options = {};
    struct dj_test_summary       summary = {};
    const std::string            name    = "x";

    D_TEST_REQUIRE( (suite) &&
                    (stream) );

    d_test_suite_options_init(&options);
    options.table  = false;
    options.stream = stream;
    d_test_suite_set_options(suite,
                             &options);
    (void)d_test_suite_test(suite,
                            "in a suite");

    const bool a = D_TEST_CHECK_EQ(suite, name, std::string("x"));
    const bool b = D_TEST_CHECK_GT(suite, 1, 2);
    const bool c = D_TEST_CHECK_THAT(suite, name.size() == 1u);
    const bool d = D_TEST_CHECK_THAT(suite, name.empty());

    (void)d_test_suite_run(suite,
                           &summary);
    d_test_suite_free(suite);
    std::fclose(stream);

    D_TEST_EXPECT( (a) && (!b) && (c) && (!d) );
    D_TEST_EXPECT(summary.checks == 4);
    D_TEST_EXPECT(summary.checks_failed == 2);

    return true;
}

NS_END  // testing
NS_END  // djinterp

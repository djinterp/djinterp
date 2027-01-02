/*******************************************************************************
* djinterp [test]                                      test_suite_tests_mock.cpp
*
* test_suite.h from C++, section 19: test_mock.h's mocks from C++, made of the
* C macros' fakes, and the C++ face's runner, which gives each test a frame of
* mocks of its own, checked as the test's body returns, and the run's choice
* for an uninteresting call; and test_mock.hpp's mock classes: methods
* D_TEST_MOCK_METHOD writes, of each kind of argument and result, their
* expectations' matchers, counts, answers and sequences, each failure's
* words, the mocks' kinds, and their checks as a mock goes, as the test's
* body returns and when the test asks.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_mock.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <memory>     // std::unique_ptr
#include <stdexcept>  // std::runtime_error, std::logic_error
#include <string>     // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests
#include "djinterp/modules/test/cpp/test_mock.hpp"      // under test


// the fakes, at file scope, as the C macros make them
D_TEST_FAKE_VALUE(int, tests_suite_mock_get, int*)
D_TEST_FAKE_VOID(tests_suite_mock_put, const char*)
D_TEST_FAKE_VOID(tests_suite_mock_idle)

NS_DJINTERP
NS_TESTING

// the interface the mock classes are of
//------------------------------------------------------------------------------

// DTestsTurtle
//   class: an interface of each kind of method a mock writes.
class DTestsTurtle
{
public:
    virtual ~DTestsTurtle() = default;

    virtual int         forward(int _distance)                     = 0;
    virtual void        turn(double _degrees)                      = 0;
    virtual std::string name() const                               = 0;
    virtual bool        fill(int* _into)                           = 0;
    virtual void        refer(int& _to)                            = 0;
    virtual int         take(std::unique_ptr<int> _owned)          = 0;
    virtual const std::string& label() const                       = 0;
    virtual int         say(const std::string& _line, int _times)  = 0;
    virtual int         move(int _x)                               = 0;
    virtual int         move(double _x)                            = 0;
};

// DTestsMockTurtle
//   class: its mock.
class DTestsMockTurtle : public DTestsTurtle
{
public:
    D_TEST_MOCK_METHOD(int, forward, (int), (override));
    D_TEST_MOCK_METHOD(void, turn, (double), (override));
    D_TEST_MOCK_METHOD(std::string, name, (), (const, override));
    D_TEST_MOCK_METHOD(bool, fill, (int*), (override));
    D_TEST_MOCK_METHOD(void, refer, (int&), (override));
    D_TEST_MOCK_METHOD(int, take, (std::unique_ptr<int>), (override));
    D_TEST_MOCK_METHOD(const std::string&, label, (), (const, override));
    D_TEST_MOCK_METHOD(int, say, (const std::string&, int), (override));
    D_TEST_MOCK_METHOD(int, move, (int), (override));
    D_TEST_MOCK_METHOD(int, move, (double), (override));
};

// DTestsPosition
//   struct: a result with no default.
struct DTestsPosition
{
    explicit DTestsPosition(int _x)
        : x(_x)
    {}

    int x;
};

// DTestsMockPlace
//   class: a mock of no interface, a method of a result with no default.
class DTestsMockPlace
{
public:
    D_TEST_MOCK_METHOD(DTestsPosition, where, ());
    D_TEST_MOCK_METHOD(void, ping, ());
};

// the inner tests
//------------------------------------------------------------------------------

// an expectation the test's body never meets
static bool
suite_inner_mock_unmet()
{
    struct dj_test_mock_expect* const put =
        D_TEST_MOCK_EXPECT(tests_suite_mock_put);

    D_TEST_MOCK_ARG_STR(put, 0, "line");
    D_TEST_EXPECT(true);

    return true;
}

// a call its mock has no expectation of
static bool
suite_inner_mock_stray()
{
    struct dj_test_mock* const board = D_TEST_MOCK(tests_suite_mock_idle);

    (void)board;
    tests_suite_mock_idle();
    D_TEST_EXPECT(true);

    return true;
}

// a call the outer test's expectation would meet, which this one does not
// see
static bool
suite_inner_mock_unseen()
{
    tests_suite_mock_put("outer");
    D_TEST_EXPECT(tests_suite_mock_put_fake.call_count == 1u);

    return true;
}

// a call none meets, one past the most, and one short of its least as the
// mock goes
static bool
suite_inner_mock_class_failures()
{
    DTestsMockTurtle turtle;

    D_TEST_EXPECT_CALL(turtle, forward(10)).returns(1);
    D_TEST_EXPECT_CALL(turtle, turn(::djinterp::test::gt(0.0))).times(2);
    (void)turtle.forward(3);
    (void)turtle.forward(10);
    (void)turtle.forward(10);
    turtle.turn(1.0);

    return true;
}

// a call out of its sequence
static bool
suite_inner_mock_class_order()
{
    DTestsMockTurtle                 turtle;
    ::djinterp::test::DTestMockSequence order;

    D_TEST_EXPECT_CALL(turtle, forward(1)).returns(1).in(order);
    D_TEST_EXPECT_CALL(turtle, turn(90.0)).in(order);
    turtle.turn(90.0);
    (void)turtle.forward(1);

    return true;
}

// the mocks' kinds: a strict one's uninteresting call, a nice one's
static bool
suite_inner_mock_class_kinds()
{
    ::djinterp::test::DTestStrictMock<DTestsMockTurtle> strict;
    ::djinterp::test::DTestNiceMock<DTestsMockTurtle>   nice;
    ::djinterp::test::DTestNaggyMock<DTestsMockTurtle>  naggy;
    DTestsMockTurtle                                    plain;

    strict.turn(5.0);
    nice.turn(5.0);
    naggy.turn(6.0);
    plain.turn(7.0);
    D_TEST_EXPECT(nice.forward(2) == 0);

    return true;
}

// checked before the test ends; a result with no default
static bool
suite_inner_mock_class_verify()
{
    DTestsMockPlace place;
    bool            threw = false;

    D_TEST_EXPECT_CALL(place, ping()).times(2);
    place.ping();
    D_TEST_EXPECT(::djinterp::test::verify_mock(place) == 1u);
    place.ping();

    try
    {
        (void)place.where();
    }
    catch (const std::logic_error&)
    {
        threw = true;
    }

    D_TEST_EXPECT(threw);

    return true;
}

// a mock that outlives the test: checked as the test's body returns
static bool
suite_inner_mock_class_outlives()
{
    static DTestsMockPlace kept;

    D_TEST_EXPECT_CALL(kept, ping());
    D_TEST_EXPECT(true);

    return true;
}

/**
 * @brief The mock classes' inner tests, run under the C++ face's runner.
 *
 * @param[in] _calls  the run's D_TEST_MOCK_CALLS_*.
 * @return the run.
 */
static ::djinterp::test::DModuleRun
suite_inner_mock_class_run(
    int _calls
)
{
    static const ::djinterp::test::DModuleSpec module = []()
    {
        ::djinterp::test::DBlockSpec  block;
        ::djinterp::test::DModuleSpec made;

        block.name  = "c";
        block.tests = { D_TEST_CASE(suite_inner_mock_class_failures,
                                    "a call none meets, one past the most"),
                        D_TEST_CASE(suite_inner_mock_class_order,
                                    "an order broken"),
                        D_TEST_CASE(suite_inner_mock_class_kinds,
                                    "a mock of each kind"),
                        D_TEST_CASE(suite_inner_mock_class_verify,
                                    "a check before the end"),
                        D_TEST_CASE(suite_inner_mock_class_outlives,
                                    "a mock that outlives its test") };
        made.name   = "mc";
        made.blocks = { block };

        return made;
    }();
    ::djinterp::test::DTestOptionSet           opts   =
        ::djinterp::test::default_test_options();
    ::djinterp::test::DTestRunControl          control;

    opts.mock_calls = _calls;

    return ::djinterp::test::run_module_tests(module,
                                              opts,
                                              control);
}

/**
 * @brief The inner tests' module.
 *
 * @return the module.
 */
static ::djinterp::test::DModuleSpec
suite_inner_mock_module()
{
    ::djinterp::test::DBlockSpec  block;
    ::djinterp::test::DModuleSpec module;

    block.name    = "b";
    block.tests   = { D_TEST_CASE(suite_inner_mock_unmet,
                                  "an expectation never met"),
                      D_TEST_CASE(suite_inner_mock_stray,
                                  "a call with none"),
                      D_TEST_CASE(suite_inner_mock_unseen,
                                  "a call the outer one would meet") };
    module.name   = "m";
    module.blocks = { block };

    return module;
}

/**
 * @brief Runs the inner tests as a module under the C++ face's runner.
 *
 * @param[in] _calls  the run's D_TEST_MOCK_CALLS_*.
 * @return the run.
 */
static ::djinterp::test::DModuleRun
suite_inner_mock_run(
    int _calls
)
{
    static const ::djinterp::test::DModuleSpec module =
        suite_inner_mock_module();
    ::djinterp::test::DTestOptionSet           opts   =
        ::djinterp::test::default_test_options();
    ::djinterp::test::DTestRunControl          control;

    opts.mock_calls = _calls;

    return ::djinterp::test::run_module_tests(module,
                                              opts,
                                              control);
}

/**
 * @brief Whether a run said a line holding `_part`.
 *
 * @param[in] _run   the run.
 * @param[in] _part  the text.
 * @return `true` when a line holds it.
 */
static bool
suite_inner_mock_said(
    const ::djinterp::test::DTestRun& _run,
    const std::string&                _part
)
{
    for (const std::string& line : _run.said)
    {
        if (line.find(_part) != std::string::npos)
        {
            return true;
        }
    }

    return false;
}

/*
tests_suite_mock_cpp_calls
  The C macros' mocks from C++.
  Tests the following:
  - an expectation met answers with its result and sets what an argument
    points to; the fake still records the call
  - a test's own function of the fake's kind answers
*/
bool
tests_suite_mock_cpp_calls()
{
    struct dj_test_mock_expect* const got =
        D_TEST_MOCK_EXPECT(tests_suite_mock_get);
    int                               value = 0;

    D_TEST_REQUIRE(got != nullptr);
    D_TEST_MOCK_ARG_NOT_NULL(got, 0);
    D_TEST_MOCK_SETS(got, 0, int, 11);
    D_TEST_MOCK_RETURNS(got, int, 3);
    D_TEST_EXPECT(tests_suite_mock_get(&value) == 3);
    D_TEST_EXPECT(value == 11);
    D_TEST_EXPECT(tests_suite_mock_get_fake.call_count == 1u);

    return true;
}

/*
tests_suite_mock_cpp_runner
  The C++ face's runner and the mocks.
  Tests the following:
  - an expectation a test's body leaves short fails the test as its body
    returns
  - an uninteresting call is noted by default, and fails the test when the
    run's mock_calls is fail
  - a test run inside another sees none of the outer test's expectations,
    which meet the outer test's calls after it
*/
bool
tests_suite_mock_cpp_runner()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestStatus;

    struct dj_test_mock_expect* const outer =
        D_TEST_MOCK_EXPECT(tests_suite_mock_put);

    D_TEST_MOCK_ARG_STR(outer, 0, "outer");

    const DModuleRun noted = suite_inner_mock_run(D_TEST_MOCK_CALLS_NOTE);

    D_TEST_REQUIRE(noted.blocks.size() == 1u);
    D_TEST_REQUIRE(noted.blocks[0].size() == 3u);
    D_TEST_EXPECT(noted.blocks[0][0].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(noted.blocks[0][0],
                                        "tests_suite_mock_put(arg0 == "
                                        "\"line\") was called less often "
                                        "than expected - 0 calls of its 1"));
    D_TEST_EXPECT(noted.blocks[0][1].passed());
    D_TEST_EXPECT(suite_inner_mock_said(noted.blocks[0][1],
                                        "an uninteresting call: "
                                        "tests_suite_mock_idle()"));
    D_TEST_EXPECT(noted.blocks[0][2].passed());

    const DModuleRun failed = suite_inner_mock_run(D_TEST_MOCK_CALLS_FAIL);

    D_TEST_REQUIRE( (failed.blocks.size() == 1u) &&
                    (failed.blocks[0].size() == 3u) );
    D_TEST_EXPECT(failed.blocks[0][1].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(failed.blocks[0][1],
                                        "tests_suite_mock_idle() was "
                                        "called, uninteresting - its mock "
                                        "has no expectation of it, and the "
                                        "run fails such calls"));

    // the outer test's own, met after the inner runs
    tests_suite_mock_put("outer");

    return true;
}

/*
tests_suite_mock_cpp_class_met
  A mock class's methods, their expectations met and answered.
  Tests the following:
  - a value matches an equal argument, a C string a string's text; a
    matcher of test_match.hpp's, anything() and that() theirs
  - returns: a result each call in turn, the last again; as many calls as
    results; does: a function's result; throws
  - sets<N>: what a pointer points to, what a reference refers to
  - a move-only argument; a reference's result; a const method; overloads
    by their matchers' types
  - of the expectations a call meets, the last made answers it
*/
bool
tests_suite_mock_cpp_class_met()
{
    using ::djinterp::test::anything;
    using ::djinterp::test::that;

    DTestsMockTurtle  turtle;
    const std::string label = "the turtle";
    int               into  = 0;
    int               to    = 0;
    bool              threw = false;

    // results in turn, the last again
    D_TEST_EXPECT_CALL(turtle, forward(10)).times(3).returns(5).returns(6);
    D_TEST_EXPECT(turtle.forward(10) == 5);
    D_TEST_EXPECT(turtle.forward(10) == 6);
    D_TEST_EXPECT(turtle.forward(10) == 6);

    // the last made answers: a function's result
    D_TEST_EXPECT_CALL(turtle, forward(anything()))
        .does([](int _distance) { return _distance * 2; });
    D_TEST_EXPECT(turtle.forward(21) == 42);

    // matchers
    D_TEST_EXPECT_CALL(turtle, turn(::djinterp::test::near_abs(90.0, 1e-9)));
    D_TEST_EXPECT_CALL(turtle, say("hello",
                                   that([](int _n) { return _n > 1; },
                                        "is more than once")))
        .returns(2);
    turtle.turn(90.0 + 1e-12);
    D_TEST_EXPECT(turtle.say(std::string("hello"), 3) == 2);

    // a const method, and a reference's result
    D_TEST_EXPECT_CALL(turtle, name()).returns(std::string("leo"));
    D_TEST_EXPECT_CALL(turtle, label()).returns(label);
    D_TEST_EXPECT(static_cast<const DTestsMockTurtle&>(turtle).name() ==
                  "leo");
    D_TEST_EXPECT(&turtle.label() == &label);

    // what an argument points and refers to
    D_TEST_EXPECT_CALL(turtle, fill(anything())).sets<0>(42).returns(true);
    D_TEST_EXPECT_CALL(turtle, refer(anything())).sets<0>(7);
    D_TEST_EXPECT(turtle.fill(&into));
    turtle.refer(to);
    D_TEST_EXPECT( (into == 42) &&
                   (to == 7) );

    // a move-only argument, given on to a function
    D_TEST_EXPECT_CALL(turtle, take(anything()))
        .does([](std::unique_ptr<int> _owned) { return *_owned; });
    D_TEST_EXPECT(turtle.take(std::unique_ptr<int>(new int(9))) == 9);

    // overloads, by their matchers' types
    D_TEST_EXPECT_CALL(turtle, move(::djinterp::test::DTestMockArg<int>(1)))
        .returns(10);
    D_TEST_EXPECT_CALL(turtle,
                       move(::djinterp::test::DTestMockArg<double>(1.5)))
        .returns(20);
    D_TEST_EXPECT( (turtle.move(1) == 10) &&
                   (turtle.move(1.5) == 20) );

    // throws
    D_TEST_EXPECT_CALL(turtle, forward(-1))
        .throws(std::runtime_error("backwards"));

    try
    {
        (void)turtle.forward(-1);
    }
    catch (const std::runtime_error&)
    {
        threw = true;
    }

    D_TEST_EXPECT(threw);

    return true;
}

/*
tests_suite_mock_cpp_class_runner
  A mock class's failures, under the C++ face's runner.
  Tests the following:
  - a call none of its method's expectations meets, the call by its
    arguments and each expectation as written; one past its most; one
    short of its least, as the mock goes
  - a call out of its sequence
  - a strict mock's uninteresting call fails, a nice one's passes quietly,
    a naggy one's is noted; the run's fail fails a mock that has not chosen
  - verify_mock checks before the test ends and lets them go; a result
    with no default fails and throws
  - a mock that outlives its test is checked as the test's body returns
*/
bool
tests_suite_mock_cpp_class_runner()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestStatus;

    const DModuleRun run = suite_inner_mock_class_run(D_TEST_MOCK_CALLS_NOTE);

    D_TEST_REQUIRE( (run.blocks.size() == 1u) &&
                    (run.blocks[0].size() == 5u) );

    // the failures' words
    D_TEST_EXPECT(run.blocks[0][0].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][0],
                                        "forward(3) was not expected - its "
                                        "expectations: forward(10) at "
                                        "line "));
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][0],
                                        "forward(10) was called more often "
                                        "than expected - forward(10) takes "
                                        "at most 1 call"));
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][0],
                                        "was called less often than "
                                        "expected - 1 call of its 2"));

    // the order
    D_TEST_EXPECT(run.blocks[0][1].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][1],
                                        "turn(90.0) met a call out of its "
                                        "sequence - before it, forward(1)"));

    // the kinds
    D_TEST_EXPECT(run.blocks[0][2].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][2],
                                        "its mock, a strict one, has no "
                                        "expectation of it"));
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][2],
                                        "an uninteresting call: turn(6"));
    D_TEST_EXPECT(!suite_inner_mock_said(run.blocks[0][2],
                                         "an uninteresting call: turn(5"));

    // a check before the end, and a result with no default
    D_TEST_EXPECT(run.blocks[0][3].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][3],
                                        "ping() was called less often than "
                                        "expected - 1 call of its 2"));
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][3],
                                        "its result's type has no "
                                        "default"));

    // a mock that outlives its test
    D_TEST_EXPECT(run.blocks[0][4].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(run.blocks[0][4],
                                        "ping() was called less often than "
                                        "expected - 0 calls of its 1"));

    // the run's choice, where the mock has none
    const DModuleRun failing =
        suite_inner_mock_class_run(D_TEST_MOCK_CALLS_FAIL);

    D_TEST_REQUIRE( (failing.blocks.size() == 1u) &&
                    (failing.blocks[0].size() == 5u) );
    D_TEST_EXPECT(suite_inner_mock_said(failing.blocks[0][2],
                                        "its mock has no expectation of it, "
                                        "and the run fails such calls"));

    return true;
}

NS_END  // testing
NS_END  // djinterp

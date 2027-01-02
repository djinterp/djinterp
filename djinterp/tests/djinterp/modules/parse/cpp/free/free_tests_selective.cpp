/*******************************************************************************
* djinterp [parse]                                      free_tests_selective.cpp
*
*   Section VI of the parser/free.hpp suite: the selective stratum
* (DFreeSelParser) and its factories, sel_pure, sel_lift, sel_select and
* sel_branch. select turns on a parsed discriminant, a DEither, and keeps both
* branches static; branch runs one of two static handlers, by the
* discriminant's side. The protocol under them has a suite of its own
* (parse/cpp/protocol).
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/free/free_tests_selective.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2026.12.30
*******************************************************************************/

// djinterp
#include "free_tests.hpp"  // the strata, the fixtures, the blocks


NS_DJINTERP
NS_TESTING

namespace dt = ::djinterp::test;
namespace dp = ::djinterp::parse;

// make_plus100 : produces a (L -> R) handler that maps a Left payload; used as
// the handler-effect for sel_select.
struct make_plus100
{
    std::function<int(int)> operator()() const
    {
        return std::function<int(int)>([](int _l) { return _l + 100; });
    }
};

/*
tests_sel_pure
  Tests the following:
  - sel_pure injects a value, consuming no input.
*/
static
bool tests_sel_pure()
{
    return ( (run(dp::sel_pure<int>(9), "abc").value() == 9) &&
             (run_pos(dp::sel_pure<int>(9), "abc") == 0) );
}

/*
tests_sel_lift
  Tests the following:
  - sel_lift wraps an atomic parser, parsing + consuming as it does.
*/
static
bool tests_sel_lift()
{
    return ( (run(dp::sel_lift(atom_char('a')), "abc").value() == 'a') &&
             (run_pos(dp::sel_lift(atom_char('a')), "abc") == 1) );
}

/*
tests_sel_select_right
  Tests the following:
  - when the discriminant is Right r, select short-circuits to r and the handler
    is never applied.
*/
static
bool tests_sel_select_right()
{
    dp::DParser< ::djinterp::DEither<int, int>, char> disc =
        atom_val(::djinterp::DEither<int, int>::right(5));
    dp::DParser<std::function<int(int)>, char> handler =
        atom_val(make_plus100{}());

    const dp::DFreeSelParser<int, char> s =
        dp::sel_select<int, int, char>(disc,
                                       handler);

    return (run(s, "").value() == 5);
}

/*
tests_sel_select_left
  Tests the following:
  - when the discriminant is Left l, select runs the handler and applies it to
    l (3 -> 103).
*/
static
bool tests_sel_select_left()
{
    dp::DParser< ::djinterp::DEither<int, int>, char> disc =
        atom_val(::djinterp::DEither<int, int>::left(3));
    dp::DParser<std::function<int(int)>, char> handler =
        atom_val(make_plus100{}());

    const dp::DFreeSelParser<int, char> s =
        dp::sel_select<int, int, char>(disc,
                                       handler);

    return (run(s, "").value() == 103);
}

/*
tests_sel_select_disc_fail
  Tests the following:
  - if the discriminant parser fails, select fails.
*/
static
bool tests_sel_select_disc_fail()
{
    dp::DParser< ::djinterp::DEither<int, int>, char> disc =
        atom_fail< ::djinterp::DEither<int, int> >();
    dp::DParser<std::function<int(int)>, char> handler =
        atom_val(make_plus100{}());

    const dp::DFreeSelParser<int, char> s =
        dp::sel_select<int, int, char>(disc,
                                       handler);

    return (!run(s, "abc").ok());
}

/*
tests_sel_branch_left
  Tests the following:
  - branch on a Left runs the left handler (3 -> 1003).
*/
static
bool tests_sel_branch_left()
{
    dp::DParser< ::djinterp::DEither<int, int>, char> disc =
        atom_val(::djinterp::DEither<int, int>::left(3));
    dp::DParser<std::function<int(int)>, char> fl =
        atom_val(std::function<int(int)>([](int _l) { return _l + 1000; }));
    dp::DParser<std::function<int(int)>, char> fr =
        atom_val(std::function<int(int)>([](int _r) { return _r + 1; }));

    const dp::DFreeSelParser<int, char> b =
        dp::sel_branch<int, int, int, char>(disc,
                                            fl,
                                            fr);

    return (run(b, "").value() == 1003);
}

/*
tests_sel_branch_right
  Tests the following:
  - branch on a Right runs the right handler (5 -> 6).
*/
static
bool tests_sel_branch_right()
{
    dp::DParser< ::djinterp::DEither<int, int>, char> disc =
        atom_val(::djinterp::DEither<int, int>::right(5));
    dp::DParser<std::function<int(int)>, char> fl =
        atom_val(std::function<int(int)>([](int _l) { return _l + 1000; }));
    dp::DParser<std::function<int(int)>, char> fr =
        atom_val(std::function<int(int)>([](int _r) { return _r + 1; }));

    const dp::DFreeSelParser<int, char> b =
        dp::sel_branch<int, int, int, char>(disc,
                                            fl,
                                            fr);

    return (run(b, "").value() == 6);
}

///////////////////////////////////////////////////////////////////////////////
///                BLOCK PROVIDER                                            ///
///////////////////////////////////////////////////////////////////////////////

dt::DBlockSpec free_selective_block()
{
    dt::DBlockSpec block;

    block.name       = "VI selective stratum";
    block.descriptor = "sel_pure / sel_lift / sel_select / sel_branch";

    block.tests.push_back(dt::DTestSpec{
        "sel_pure",
        "inject a value, no consumption",
        &tests_sel_pure });
    block.tests.push_back(dt::DTestSpec{
        "sel_lift",
        "wrap an atom",
        &tests_sel_lift });
    block.tests.push_back(dt::DTestSpec{
        "sel_select: Right",
        "Right short-circuits",
        &tests_sel_select_right });
    block.tests.push_back(dt::DTestSpec{
        "sel_select: Left",
        "Left runs handler",
        &tests_sel_select_left });
    block.tests.push_back(dt::DTestSpec{
        "sel_select: disc fail",
        "discriminant failure",
        &tests_sel_select_disc_fail });
    block.tests.push_back(dt::DTestSpec{
        "sel_branch: Left",
        "left handler",
        &tests_sel_branch_left });
    block.tests.push_back(dt::DTestSpec{
        "sel_branch: Right",
        "right handler",
        &tests_sel_branch_right });

    return block;
}

NS_END  // testing
NS_END  // djinterp

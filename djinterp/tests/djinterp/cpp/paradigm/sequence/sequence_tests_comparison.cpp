/*******************************************************************************
* djinterp [paradigm]                              sequence_tests_comparison.cpp
*
*   Comparison: the friend operator== (same size AND element-wise equal) and
* operator!=, which is defined as its negation. Both size mismatch and element
* mismatch are checked separately, since the implementation short-circuits on
* size before ever touching an element.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/sequence/sequence_tests_comparison.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <string>  // std::string
// djinterp
#include "sequence_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_equality
  Verifies equality of two sequences with the same contents.
  Tests the following:
  - equal contents compare equal, and not unequal
  - the same holds for a class element type
  - order matters: a permutation is not equal
*/
bool
tests_equality()
{
    DIntSequence a{ 1, 2, 3 };
    DIntSequence b{ 1, 2, 3 };

    bool ok = true;

    ok = ( (ok) &&
           (a == b) );
    ok = ( (ok) &&
           (!(a != b)) );

    DStringSequence sa(std::string("x"),
                       std::string("y"));
    DStringSequence sb(std::string("x"),
                       std::string("y"));

    ok = ( (ok) &&
           (sa == sb) );

    DIntSequence permuted{ 3, 2, 1 };
    ok = ( (ok) &&
           (!(a == permuted)) );  // order is part of the value

    return ok;
}

/*
tests_equality_self
  Verifies a sequence equals itself.
  Tests the following:
  - comparison with itself is true, for both a populated and an empty sequence
*/
bool
tests_equality_self()
{
    DIntSequence s{ 1, 2, 3 };
    DIntSequence none;

    bool ok = true;

    ok = ( (ok) &&
           (s == s) );
    ok = ( (ok) &&
           (!(s != s)) );
    ok = ( (ok) &&
           (none == none) );

    return ok;
}

/*
tests_equality_different_size
  Verifies a size mismatch compares unequal - the short-circuit path, taken
  before any element is examined.
  Tests the following:
  - a prefix is not equal to the longer sequence it prefixes
  - an empty sequence is not equal to a populated one, in either order
*/
bool
tests_equality_different_size()
{
    DIntSequence three{ 1, 2, 3 };
    DIntSequence two{ 1, 2 };
    DIntSequence none;

    bool ok = true;

    ok = ( (ok) &&
           (!(three == two)) );  // a common prefix is not enough
    ok = ( (ok) &&
           (three != two) );
    ok = ( (ok) &&
           (!(none == three)) );
    ok = ( (ok) &&
           (!(three == none)) );

    return ok;
}

/*
tests_equality_different_elements
  Verifies an element mismatch compares unequal - the element-wise path, with
  the sizes agreeing.
  Tests the following:
  - a difference in the last element is detected
  - a difference in the first element is detected
*/
bool
tests_equality_different_elements()
{
    DIntSequence a{ 1, 2, 3 };
    DIntSequence last_differs{ 1, 2, 4 };
    DIntSequence first_differs{ 9, 2, 3 };

    bool ok = true;

    ok = ( (ok) &&
           (!(a == last_differs)) );
    ok = ( (ok) &&
           (a != last_differs) );
    ok = ( (ok) &&
           (!(a == first_differs)) );
    ok = ( (ok) &&
           (a != first_differs) );

    return ok;
}

/*
tests_equality_empty
  Verifies comparison of empty sequences.
  Tests the following:
  - two empty sequences are equal
  - a cleared sequence equals a never-populated one
*/
bool
tests_equality_empty()
{
    DIntSequence a;
    DIntSequence b;

    bool ok = true;

    ok = ( (ok) &&
           (a == b) );
    ok = ( (ok) &&
           (!(a != b)) );

    DIntSequence cleared{ 1, 2, 3 };
    cleared.clear();

    ok = ( (ok) &&
           (cleared == a) );

    return ok;
}

/*
tests_inequality
  Verifies operator!= is exactly the negation of operator==.
  Tests the following:
  - for every pairing, (a != b) equals !(a == b)
*/
bool
tests_inequality()
{
    DIntSequence a{ 1, 2, 3 };
    DIntSequence same{ 1, 2, 3 };
    DIntSequence shorter{ 1, 2 };
    DIntSequence differing{ 1, 2, 4 };
    DIntSequence none;

    bool ok = true;

    ok = ( (ok) &&
           ((a != same)      == !(a == same)) );
    ok = ( (ok) &&
           ((a != shorter)   == !(a == shorter)) );
    ok = ( (ok) &&
           ((a != differing) == !(a == differing)) );
    ok = ( (ok) &&
           ((a != none)      == !(a == none)) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp

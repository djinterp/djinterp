/*******************************************************************************
* djinterp [functional]                                     curry_tests_flip.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/curry_tests_flip.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.31
*                                                            revised: 2026.12.28
*******************************************************************************/
// djinterp
// djinterp [test] - curry.hpp Section 5 (argument transformations)
#include "./curry_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
test_flip
  Exercises flip() and both operator() overloads of DFlipHelper.
  Tests the following:
  - the two-argument overload swaps its arguments (order-sensitive subtraction)
  - the documented example flip(sub)(3, 10) == 7
  - the three-or-more overload swaps only the first two, passing the rest
    through unchanged (ternary callable, empty remainder pack)
  - the same overload with a non-empty remainder pack (quaternary callable)
  - flipping is involutive: flip(flip(f))(a, b) == f(a, b)
*/
bool
test_flip()
{
    bool verdict = true;

    sub2 sub;

    // two-argument swap (documented example: 10 - 3)
    record_assertion(verdict,
                     (flip(sub)(3, 10) == 7),
                     "flip: swaps two args (10 - 3 == 7)");
    record_assertion(verdict,
                     (flip(sub)(10, 3) == -7),
                     "flip: swaps two args (3 - 10 == -7)");

    // three-argument: swap first two only, empty remainder pack
    record_assertion(verdict,
                     (flip(DDigits3{})(1, 2, 3) == 213),
                     "flip: ternary swaps first two only");

    // four-argument: swap first two, non-empty remainder pack passes through
    auto digits4 = [](int _a, int _b, int _c, int _d)
    {
        return (_a * 1000) + (_b * 100) + (_c * 10) + _d;
    };
    record_assertion(verdict,
                     (flip(digits4)(1, 2, 3, 4) == 2134),
                     "flip: quaternary swaps first two, rest pass through");

    // involution: flipping twice restores original order
    record_assertion(verdict,
                     (flip(flip(sub))(10, 3) == 7),
                     "flip: flip(flip(f)) restores argument order");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

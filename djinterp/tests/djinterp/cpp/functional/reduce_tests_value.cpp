/*******************************************************************************
* djinterp [functional]                                   reduce_tests_value.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/reduce_tests_value.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.12
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  reduce_tests_value.cpp
//   2.  reduce_ct over a DValueList - the VALUE domain. The unified entry
//       point;
//   the recursion itself lives in DValueList's own fold.

// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "reduce_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_ct_value_list_folds
  The compile-time driver folds an NTTP sequence, feeding each element to the
  reducer as a val_t carrier.
  Tests the following:
  - a sum over a short and a longer list
  - the seed participates as the leftmost accumulator
  - the count reducer gives the length
*/
bool
tests_ct_value_list_folds()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              0,
                              DValueList<1, 2, 3>{}) == 6,
                    "1 + 2 + 3");
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              0,
                              DValueList<1, 2, 3, 4, 5>{}) == 15,
                    "longer");
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              10,
                              DValueList<1, 2, 3>{}) == 16,
                    "the seed counts");

    D_STATIC_ASSERT(reduce_ct(count_all(),
                              0,
                              DValueList<9, 9, 9, 9>{}) == 4,
                    "counted");

    ok = ( (ok) &&
           (reduce_ct(DSumWith<DValLeaf>(),
                      0,
                      DValueList<1, 2, 3>{}) == 6) );
#endif

    return ok;
}

/*
tests_ct_value_list_empty_returns_the_seed
  The empty list folds to the accumulator, untouched.
  Tests the following:
  - the seed comes back, by value and by type
  - it holds for a carrier-shaped accumulator too
*/
bool
tests_ct_value_list_empty_returns_the_seed()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              42,
                              DValueList<>{}) == 42,
                    "the seed, unchanged");
    D_STATIC_ASSERT((std::is_same<decltype(reduce_ct(DSumWith<DValLeaf>(),
                                                     42,
                                                     DValueList<>{})),
                                  int>::value),
                    "and its type");

    // a list-shaped accumulator comes back untouched too.
    D_STATIC_ASSERT((std::is_same<decltype(reduce_ct(DAppendVal(),
                                                     DValueList<7>{},
                                                     DValueList<>{})),
                                  DValueList<7> >::value),
                    "list seed");

    ok = ( (ok) &&
           (reduce_ct(count_all(),
                      0,
                      DValueList<>{}) == 0) );
#endif

    return ok;
}

/*
tests_ct_value_list_is_a_left_fold
  The elements arrive first-to-last, which the non-commutative reducer pins:
  (acc * 10) + v over 1, 2, 3 from a seed of 0 gives 123 under a left fold and
  could not under any other.
  Tests the following:
  - the digits reducer yields 123 and 1234
  - the seed sits at the far left
  - it is not a right fold
*/
bool
tests_ct_value_list_is_a_left_fold()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT(reduce_ct(DDigitsVal(),
                              0,
                              DValueList<1, 2, 3>{}) == 123,
                    "((0*10 + 1)*10 + 2)*10 + 3");
    D_STATIC_ASSERT(reduce_ct(DDigitsVal(),
                              0,
                              DValueList<1, 2, 3, 4>{}) == 1234,
                    "four digits");
    D_STATIC_ASSERT(reduce_ct(DDigitsVal(),
                              1,
                              DValueList<2, 3>{}) == 123,
                    "seed 1, then 2, then 3");
    D_STATIC_ASSERT(reduce_ct(DDigitsVal(),
                              0,
                              DValueList<1, 2, 3>{}) != 321,
                    "not a right fold");

    ok = ( (ok) &&
           (reduce_ct(DDigitsVal(),
                      0,
                      DValueList<1, 2, 3>{}) == 123) );
#endif

    return ok;
}

/*
tests_ct_value_list_delegates_to_fold
  The value-domain recursion lives in DValueList's own fold; reduce_ct is purely
  the unified entry point. Note the argument order is NOT the same - reduce_ct
  takes (rf, acc, list) and fold takes (list, acc, rf) - so the delegation has
  to put them back in the right places.
  Tests the following:
  - reduce_ct(rf, acc, list) equals fold(list, acc, rf), in value and in TYPE
  - it holds for a plain accumulator and for an evolving one
*/
bool
tests_ct_value_list_delegates_to_fold()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // the same answer, with the arguments in each function's own order.
    D_STATIC_ASSERT(reduce_ct(DDigitsVal(),
                              0,
                              DValueList<1, 2, 3>{}) ==
                    fold(DValueList<1, 2, 3>{},
                         0,
                         DDigitsVal()),
                    "delegates to fold");
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              5,
                              DValueList<1, 2>{}) ==
                    fold(DValueList<1, 2>{},
                         5,
                         DSumWith<DValLeaf>()),
                    "and with a seed");

    // and the same TYPE, including where the accumulator evolves.
    D_STATIC_ASSERT((std::is_same<decltype(reduce_ct(DAppendVal(),
                                                     DValueList<>{},
                                                     DValueList<1, 2, 3>{})),
                                  decltype(fold(DValueList<1, 2, 3>{},
                                                DValueList<>{},
                                                DAppendVal()))>::value),
                    "the same result type");

    ok = ( (ok) &&
           (reduce_ct(DDigitsVal(),
                      0,
                      DValueList<1, 2, 3>{}) ==
            fold(DValueList<1, 2, 3>{},
                 0,
                 DDigitsVal())) );
#endif

    return ok;
}

/*
tests_ct_value_list_accumulator_may_evolve
  Unlike reduce_rt, the compile-time driver does not fix the accumulator type:
  the reducer's result becomes the next accumulator, so its TYPE may change at
  every step.
  Tests the following:
  - folding with append grows a DValueList - a different type at each step -
    ending as the copied list
  - folding with prepend REVERSES it, which pins the traversal order a second
    way
  - the empty case still yields the seed's type
*/
bool
tests_ct_value_list_accumulator_may_evolve()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // the accumulator's TYPE grows at every step.
    D_STATIC_ASSERT((std::is_same<decltype(reduce_ct(DAppendVal(),
                                                     DValueList<>{},
                                                     DValueList<1, 2, 3>{})),
                                  DValueList<1, 2, 3> >::value),
                    "append rebuilds the list");

    // prepend reverses it - so the elements really did arrive left-to-right.
    D_STATIC_ASSERT((std::is_same<decltype(reduce_ct(DPrependVal(),
                                                     DValueList<>{},
                                                     DValueList<1, 2, 3>{})),
                                  DValueList<3, 2, 1> >::value),
                    "prepend REVERSES");

    // a seeded prefix.
    D_STATIC_ASSERT((std::is_same<decltype(reduce_ct(DAppendVal(),
                                                     DValueList<0>{},
                                                     DValueList<1, 2>{})),
                                  DValueList<0, 1, 2> >::value),
                    "seeded");

    ok = ( (ok) &&
           (decltype(reduce_ct(DAppendVal(),
                               DValueList<>{},
                               DValueList<1, 2, 3>{}))::size() == 3u) );
#endif

    return ok;
}

/*
tests_ct_value_list_heterogeneous
  The pack is auto..., so the elements need not share a type; the reducer sees
  each one as a val_t over its own type.
  Tests the following:
  - a mixed int / char / bool list folds
  - the count is right, and the leaf sees each value at its own type
*/
bool
tests_ct_value_list_heterogeneous()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    using mixed = DValueList<1, '\x02', true>;      // 1, 2, 1

    D_STATIC_ASSERT(reduce_ct(count_all(),
                              0,
                              mixed{}) == 3,
                    "three elements");
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              0,
                              mixed{}) == 4,
                    "1 + 2 + 1");

    // the carried types survive into the fold.
    D_STATIC_ASSERT((std::is_same<decltype(value_list_at_v<1, mixed>),
                                  const char>::value),
                    "still a char");

    ok = ( (ok) &&
           (reduce_ct(count_all(),
                      0,
                      mixed{}) == 3) );
#endif

    return ok;
}

/*
tests_ct_value_list_single_element
  The one-element case: exactly one turn of the recursion before the base case.
  Tests the following:
  - the reducer is applied once, to the seed and the sole element
*/
bool
tests_ct_value_list_single_element()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              0,
                              DValueList<5>{}) == 5,
                    "0 + 5");
    D_STATIC_ASSERT(reduce_ct(DSumWith<DValLeaf>(),
                              10,
                              DValueList<5>{}) == 15,
                    "10 + 5");
    D_STATIC_ASSERT(reduce_ct(count_all(),
                              0,
                              DValueList<5>{}) == 1,
                    "one step");
    D_STATIC_ASSERT((std::is_same<decltype(reduce_ct(DAppendVal(),
                                                     DValueList<>{},
                                                     DValueList<5>{})),
                                  DValueList<5> >::value),
                    "a singleton rebuilds to itself");

    ok = ( (ok) &&
           (reduce_ct(count_all(),
                      0,
                      DValueList<5>{}) == 1) );
#endif

    return ok;
}

/*
tests_ct_value_list_visits_each_element_once
  The recursion peels exactly one head per step - no element is skipped and none
  is folded twice. (reduce_ct is constexpr but perfectly runnable at runtime, so
  a recording reducer can observe the visits.)
  Tests the following:
  - the reducer is called once per element, for several lengths
  - an empty list calls it not at all
*/
bool
tests_ct_value_list_visits_each_element_once()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    int          calls = 0;
    DCountingAny counter{ &calls };

    reduce_ct(counter,
              0,
              DValueList<1, 2, 3>{});
    ok = ( (ok) &&
           (calls == 3) );

    calls = 0;
    reduce_ct(counter,
              0,
              DValueList<0, 1, 2, 3, 4, 5, 6, 7>{});
    ok = ( (ok) &&
           (calls == 8) );

    calls = 0;
    reduce_ct(counter,
              0,
              DValueList<>{});
    ok = ( (ok) &&
           (calls == 0) );
#endif

    return ok;
}

NS_END  // testing
NS_END  // djinterp

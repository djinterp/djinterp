/*******************************************************************************
* djinterp [functional]                               monad_tests_operations.cpp
*
*   Tests for monad.hpp Section 2 core operations: monad_unit,
* monad_bind, monad_map, and monad_join.  Covers the success path and
* the short-circuit (none) path for each, type-changing maps, the
* functor identity and composition laws for map, and the left/right
* identity monad laws for unit/bind.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/monad_tests_operations.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
// djinterp
#include "./monad_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
monad_tests_operations
  Exercises monad.hpp Section 2 core operations.
  Tests the following:
  - monad_unit lifts a value (explicit monad type argument)
  - monad_bind on some applies the arrow; on none short-circuits
  - monad_bind chains and propagates a mid-chain failure
  - monad_map on some applies the transform; on none short-circuits
  - monad_map changes the inner type (int -> string)
  - monad_map obeys the functor identity law (map id == id)
  - monad_map obeys the functor composition law
  - monad_join flattens some(some(x)); none and some(none) stay empty
  - left identity:  bind(unit(a), f) == f(a)
  - right identity: bind(m, unit) == m
*/
bool
monad_tests_operations()
{
    bool verdict = true;

    DUnitTestTally tally;

    // monad_unit
    run_unit_test(
        verdict,
        tally,
        "monad_unit lifts a value into the named monad",
        [&]()
        {
            auto m = ::djinterp::monad_unit<DTestMaybe<int> >(5);

            record_assertion(verdict,
                             ( (m.is_some()) &&
                               (m.value() == 5) ),
                             "monad_unit<test_maybe<int>>(5) is some(5)");
        });

    // monad_bind on some
    run_unit_test(verdict,
                  tally,
                  "monad_bind applies the arrow on a some value",
                  [&]()
                  {
                      auto m = ::djinterp::monad_bind(some(5),
                                                      arrow_inc());

                      record_assertion(verdict,
                                       ( (m.is_some()) &&
                                         (m.value() == 6) ),
                                       "bind(some(5), inc) is some(6)");
                  });

    // monad_bind on none
    run_unit_test(verdict,
                  tally,
                  "monad_bind short-circuits on a none value",
                  [&]()
                  {
                      auto m = ::djinterp::monad_bind(DTestMaybe<int>::none(),
                                                      arrow_inc());

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "bind(none, inc) is none");
                  });

    // monad_bind chains with a mid-chain failure
    run_unit_test(
        verdict,
        tally,
        "monad_bind propagates a failure introduced mid-chain",
        [&]()
        {
            // some(5) -> inc -> some(6) -> to_none -> none -> inc -> none
            auto m = ::djinterp::monad_bind(
                ::djinterp::monad_bind(::djinterp::monad_bind(some(5),
                                                              arrow_inc()),
                                       DArrowToNone()),
                arrow_inc());

            record_assertion(
                verdict,
                (!m.is_some()),
                "a none introduced mid-chain propagates to the end");
        });

    // monad_map on some
    run_unit_test(verdict,
                  tally,
                  "monad_map applies the transform on a some value",
                  [&]()
                  {
                      auto m = ::djinterp::monad_map(some(5),
                                                     plain_double());

                      record_assertion(verdict,
                                       ( (m.is_some()) &&
                                         (m.value() == 10) ),
                                       "map(some(5), double) is some(10)");
                  });

    // monad_map on none
    run_unit_test(verdict,
                  tally,
                  "monad_map short-circuits on a none value",
                  [&]()
                  {
                      auto m = ::djinterp::monad_map(DTestMaybe<int>::none(),
                                                     plain_double());

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "map(none, double) is none");
                  });

    // monad_map changes the inner type
    run_unit_test(verdict,
        tally,
        "monad_map can change the inner type",
        [&]()
        {
            auto m = ::djinterp::monad_map(some(42),
                                           DPlainToString());

            const bool type_ok =
                std::is_same<decltype(m), DTestMaybe<std::string> >::value;

            record_assertion(
                verdict,
                (type_ok && m.is_some() && m.value() == "42"),
                "map(some(42), to_string) is some(\"42\") : test_maybe<string>");
        });

    // functor identity law: map(m, id) == m
    run_unit_test(verdict,
                  tally,
                  "monad_map obeys the functor identity law",
                  [&]()
                  {
                      struct identity
                      {
                          int operator()(
                              const int& _x
                          ) const
                          {
                              return _x;
                          }
                      };

                      auto m = ::djinterp::monad_map(some(9),
                                                     identity());

                      record_assertion(verdict,
                                       (m == some(9)),
                                       "map(some(9), id) == some(9)");
                  });

    // functor composition law: map(map(m, f), g) == map(m, g . f)
    run_unit_test(
        verdict,
        tally,
        "monad_map obeys the functor composition law",
        [&]()
        {
            struct add_one
            {
                int operator()(
                    const int& _x
                ) const
                {
                    return _x + 1;
                }
            };
            struct times_three
            {
                int operator()(
                    const int& _x
                ) const
                {
                    return _x * 3;
                }
            };
            struct composed
            {
                int operator()(
                    const int& _x
                ) const
                {
                    return (_x + 1) * 3;
                }
            };

            auto lhs = ::djinterp::monad_map(::djinterp::monad_map(some(4),
                                                                   add_one()),
                                             times_three());
            auto rhs = ::djinterp::monad_map(some(4),
                                             composed());

            record_assertion(verdict,
                             ( (lhs == rhs) &&
                               (lhs.value() == 15) ),
                             "map(map(m, f), g) == map(m, g.f)");
        });

    // monad_join: some(some(x))
    run_unit_test(
        verdict,
        tally,
        "monad_join flattens a nested some",
        [&]()
        {
            DTestMaybe<DTestMaybe<int> > nested = some(DTestMaybe<int>(9));
            auto m = ::djinterp::monad_join(nested);

            record_assertion(verdict,
                             ( (m.is_some()) &&
                               (m.value() == 9) ),
                             "join(some(some(9))) is some(9)");
        });

    // monad_join: outer none
    run_unit_test(verdict,
                  tally,
                  "monad_join keeps an outer none empty",
                  [&]()
                  {
                      DTestMaybe<DTestMaybe<int> > outer_none =
                          DTestMaybe<DTestMaybe<int> >::none();
                      auto m = ::djinterp::monad_join(outer_none);

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "join(none) is none");
                  });

    // monad_join: inner none
    run_unit_test(verdict,
                  tally,
                  "monad_join propagates an inner none",
                  [&]()
                  {
                      DTestMaybe<DTestMaybe<int> > some_none =
                          some(DTestMaybe<int>::none());
                      auto m = ::djinterp::monad_join(some_none);

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "join(some(none)) is none");
                  });

    // left identity law: bind(unit(a), f) == f(a)
    run_unit_test(
        verdict,
        tally,
        "monad obeys the left identity law",
        [&]()
        {
            auto lhs = ::djinterp::monad_bind(
                           ::djinterp::monad_unit<DTestMaybe<int> >(5),
                           arrow_inc());
            auto rhs = arrow_inc()(5);

            record_assertion(verdict,
                             (lhs == rhs),
                             "bind(unit(5), inc) == inc(5)");
        });

    // right identity law: bind(m, unit) == m
    run_unit_test(
        verdict,
        tally,
        "monad obeys the right identity law",
        [&]()
        {
            struct unit_arrow
            {
                DTestMaybe<int> operator()(
                    const int& _x
                ) const
                {
                    return ::djinterp::monad_unit<DTestMaybe<int> >(_x);
                }
            };

            auto m   = some(5);
            auto lhs = ::djinterp::monad_bind(m,
                                              unit_arrow());

            record_assertion(verdict,
                             (lhs == m),
                             "bind(some(5), unit) == some(5)");
        });

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

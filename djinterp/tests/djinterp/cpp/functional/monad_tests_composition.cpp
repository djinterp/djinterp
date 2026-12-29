/*******************************************************************************
* djinterp [functional]                              monad_tests_composition.cpp
*
*   Tests for monad.hpp Section 2 sequencing/composition operations:
* monad_then (sequence, discard the first value), kleisli_compose
* (>=> - compose two monadic arrows), and lift_m2 (binary applicative
* lift).  Covers success and short-circuit paths, value-discarding
* semantics, Kleisli associativity, type-changing lifts, and the
* left-bias of lift_m2.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/monad_tests_composition.cpp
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
monad_tests_composition
  Exercises monad.hpp Section 2 sequencing/composition.
  Tests the following:
  - monad_then sequences and yields the second monad on a some first
  - monad_then short-circuits to none when the first monad is none
  - monad_then discards the first value but keeps the second's value
  - monad_then can change the monad's inner type across the sequence
  - kleisli_compose threads a value through two arrows (f >=> g)
  - kleisli_compose short-circuits when the first arrow fails
  - kleisli_compose short-circuits when the second arrow fails
  - kleisli_compose can change types across the two arrows
  - kleisli_compose is associative ((f>=>g)>=>h == f>=>(g>=>h))
  - lift_m2 combines two some values with a binary function
  - lift_m2 short-circuits if either argument monad is none
  - lift_m2 can produce a different inner type (int,int -> string)
*/
bool
monad_tests_composition()
{
    bool verdict = true;

    DUnitTestTally tally;

    // monad_then: some first -> second
    run_unit_test(verdict,
                  tally,
                  "monad_then yields the second monad after a some first",
                  [&]()
                  {
                      auto m = ::djinterp::monad_then(some(1),
                                                      some(99));

                      record_assertion(verdict,
                                       ( (m.is_some()) &&
                                         (m.value() == 99) ),
                                       "then(some(1), some(99)) is some(99)");
                  });

    // monad_then: none first short-circuits
    run_unit_test(verdict,
                  tally,
                  "monad_then short-circuits when the first monad is none",
                  [&]()
                  {
                      auto m = ::djinterp::monad_then(DTestMaybe<int>::none(),
                                                      some(99));

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "then(none, some(99)) is none");
                  });

    // monad_then: discards first value, changes type
    run_unit_test(
        verdict,
        tally,
        "monad_then discards the first value and may change type",
        [&]()
        {
            auto m = ::djinterp::monad_then(some(7),
                                            some(std::string("kept")));

            const bool type_ok =
                std::is_same<decltype(m), DTestMaybe<std::string> >::value;

            record_assertion(verdict,
                             ( (type_ok)      &&
                               (m.is_some())  &&
                               (m.value() == "kept") ),
                             "then(some(7), some(\"kept\")) is some(\"kept\")");
        });

    // kleisli_compose: success
    run_unit_test(verdict,
                  tally,
                  "kleisli_compose threads a value through two arrows",
                  [&]()
                  {
                      auto k = ::djinterp::kleisli_compose(arrow_inc(),
                                                           DArrowTimesTen());
                      auto m = k(4);   // (4 + 1) * 10 = 50

                      record_assertion(verdict,
                                       ( (m.is_some()) &&
                                         (m.value() == 50) ),
                                       "(inc >=> times_ten)(4) is some(50)");
                  });

    // kleisli_compose: first arrow fails
    run_unit_test(verdict,
                  tally,
                  "kleisli_compose short-circuits when the first arrow fails",
                  [&]()
                  {
                      auto k = ::djinterp::kleisli_compose(DArrowToNone(),
                                                           DArrowTimesTen());
                      auto m = k(4);

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "(to_none >=> times_ten)(4) is none");
                  });

    // kleisli_compose: second arrow fails
    run_unit_test(verdict,
                  tally,
                  "kleisli_compose short-circuits when the second arrow fails",
                  [&]()
                  {
                      auto k = ::djinterp::kleisli_compose(arrow_inc(),
                                                           DArrowToNone());
                      auto m = k(4);

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "(inc >=> to_none)(4) is none");
                  });

    // kleisli_compose: type-changing
    run_unit_test(
        verdict,
        tally,
        "kleisli_compose can change types across arrows",
        [&]()
        {
            auto k = ::djinterp::kleisli_compose(arrow_inc(),
                                                 DArrowToString());
            auto m = k(4);   // inc -> 5 -> to_string -> "5"

            const bool type_ok =
                std::is_same<decltype(m), DTestMaybe<std::string> >::value;

            record_assertion(verdict,
                             ( (type_ok)      &&
                               (m.is_some())  &&
                               (m.value() == "5") ),
                             "(inc >=> to_string)(4) is some(\"5\")");
        });

    // kleisli associativity
    run_unit_test(
        verdict,
        tally,
        "kleisli_compose is associative",
        [&]()
        {
            // (inc >=> DTimesTen) >=> inc   vs   inc >=> (DTimesTen >=> inc)
            auto left = ::djinterp::kleisli_compose(
                            ::djinterp::kleisli_compose(arrow_inc(),
                                                        DArrowTimesTen()),
                            arrow_inc());
            auto right = ::djinterp::kleisli_compose(
                             arrow_inc(),
                             ::djinterp::kleisli_compose(DArrowTimesTen(),
                                                         arrow_inc()));

            auto lm = left(4);    // ((4+1)*10)+1 = 51
            auto rm = right(4);

            record_assertion(verdict,
                             ( (lm == rm) &&
                               (lm.value() == 51) ),
                             "(f>=>g)>=>h == f>=>(g>=>h)");
        });

    // lift_m2: both some
    run_unit_test(
        verdict,
        tally,
        "lift_m2 combines two some values",
        [&]()
        {
            auto m = ::djinterp::lift_m2(some(3),
                                         some(4),
                                         DBinaryAdd());

            record_assertion(verdict,
                             ( (m.is_some()) &&
                               (m.value() == 7) ),
                             "lift_m2(some(3), some(4), add) is some(7)");
        });

    // lift_m2: first none
    run_unit_test(verdict,
                  tally,
                  "lift_m2 short-circuits when the first monad is none",
                  [&]()
                  {
                      auto m = ::djinterp::lift_m2(DTestMaybe<int>::none(),
                                                   some(4),
                                                   DBinaryAdd());

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "lift_m2(none, some(4), add) is none");
                  });

    // lift_m2: second none
    run_unit_test(verdict,
                  tally,
                  "lift_m2 short-circuits when the second monad is none",
                  [&]()
                  {
                      auto m = ::djinterp::lift_m2(some(3),
                                                   DTestMaybe<int>::none(),
                                                   DBinaryAdd());

                      record_assertion(verdict,
                                       (!m.is_some()),
                                       "lift_m2(some(3), none, add) is none");
                  });

    // lift_m2: type-changing
    run_unit_test(
        verdict,
        tally,
        "lift_m2 can produce a different inner type",
        [&]()
        {
            auto m = ::djinterp::lift_m2(some(2),
                                         some(5),
                                         DBinaryConcatSum());

            const bool type_ok =
                std::is_same<decltype(m), DTestMaybe<std::string> >::value;

            record_assertion(
                verdict,
                ( (type_ok)      &&
                  (m.is_some())  &&
                  (m.value() == "7") ),
                "lift_m2(some(2), some(5), concat_sum) is some(\"7\")");
        });

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

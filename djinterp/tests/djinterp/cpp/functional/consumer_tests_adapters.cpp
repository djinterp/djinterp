/*******************************************************************************
* djinterp [functional]                              consumer_tests_adapters.cpp
*
*   Tests for consumer.hpp Section 2 adapters: filtered (predicate
* gate) and mapped (contramap / input transform).  Covers pass-through
* and rejection by the predicate, the always-true / always-false
* boundary predicates, same-type and type-changing maps, and the
* composition of filtered with mapped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/consumer_tests_adapters.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.31
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <sstream>  // std::ostringstream
#include <vector>   // std::vector
// djinterp
#include "consumer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
consumer_tests_adapters
  Exercises consumer.hpp Section 2 adapters (filtered, mapped).
  Tests the following:
  - filtered forwards only inputs for which the predicate is true
  - filtered with an always-true predicate forwards everything
  - filtered with an always-false predicate forwards nothing
  - mapped applies a same-type transform before the inner consumer
  - mapped applies a type-changing transform (int -> string)
  - mapped composes with filtered (filter, then transform)
  - filtered composes with mapped (transform, then filter on result)
*/
bool
consumer_tests_adapters()
{
    bool verdict = true;

    DUnitTestTally tally;

    // filtered: predicate gate
    run_unit_test(
        verdict,
        tally,
        "filtered forwards only inputs passing the predicate",
        [&]()
        {
            std::vector<int> log;
            auto f = djinterp::filtered(probe_sink(log),
                                        is_even());

            for (int i = 0; i < 6; ++i)
            {
                f(i);
            }

            const std::vector<int> expected = { 0, 2, 4 };

            record_assertion(verdict,
                             (log == expected),
                             "filtered(even) kept {0, 2, 4} from 0..5");
        });

    // filtered: always-true forwards everything
    run_unit_test(
        verdict,
        tally,
        "filtered with always-true forwards every input",
        [&]()
        {
            std::vector<int> log;
            auto f = djinterp::filtered(probe_sink(log),
                                        always_true());

            f(1);
            f(2);
            f(3);

            const std::vector<int> expected = { 1, 2, 3 };

            record_assertion(verdict,
                             (log == expected),
                             "filtered(always_true) forwarded all inputs");
        });

    // filtered: always-false forwards nothing
    run_unit_test(
        verdict,
        tally,
        "filtered with always-false forwards no input",
        [&]()
        {
            std::vector<int> log;
            auto f = djinterp::filtered(probe_sink(log),
                                        always_false());

            f(1);
            f(2);
            f(3);

            record_assertion(verdict,
                             (log.empty()),
                             "filtered(always_false) forwarded nothing");
        });

    // mapped: same-type transform
    run_unit_test(verdict,
                  tally,
                  "mapped applies a same-type transform before the consumer",
                  [&]()
                  {
                      std::vector<int> log;
                      auto m = djinterp::mapped(probe_sink(log),
                                                doubler());

                      m(3);
                      m(5);

                      const std::vector<int> expected = { 6, 10 };

                      record_assertion(verdict,
                                       (log == expected),
                                       "mapped(double) forwarded {6, 10}");
                  });

    // mapped: type-changing transform (int -> string), into a stream
    run_unit_test(
        verdict,
        tally,
        "mapped applies a type-changing transform (int -> string)",
        [&]()
        {
            std::ostringstream os;
            auto m = djinterp::mapped(djinterp::print_to(os,
                                                         '|'),
                                      to_string_fn());

            m(12);
            m(34);

            record_assertion(verdict,
                             (os.str() == "12|34|"),
                             "mapped(to_string) -> print yielded \"12|34|\"");
        });

    // mapped over filtered: filter first, then transform survivors
    run_unit_test(
        verdict,
        tally,
        "mapped composes over filtered (filter then transform)",
        [&]()
        {
            std::vector<int> log;

            // build: filtered( mapped(sink, double), even )
            //   - only even inputs pass; survivors are doubled.
            auto inner = djinterp::mapped(probe_sink(log),
                                          doubler());
            auto f     = djinterp::filtered(inner,
                                            is_even());

            for (int i = 0; i < 6; ++i)
            {
                f(i);
            }

            // evens 0,2,4 -> doubled 0,4,8
            const std::vector<int> expected = { 0, 4, 8 };

            record_assertion(
                verdict,
                (log == expected),
                "filtered(even) then mapped(double) yielded {0, 4, 8}");
        });

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

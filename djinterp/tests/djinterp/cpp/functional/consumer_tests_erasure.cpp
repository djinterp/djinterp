/*******************************************************************************
* djinterp [functional]                               consumer_tests_erasure.cpp
*
*   Tests for consumer.hpp Section 3 type erasure: DBoxedConsumer<T>
* and box<T>(consumer).  Covers boxing each kind of consumer (primitive,
* adapter, broadcast), storing heterogeneous boxed consumers in a single
* container, reassigning a boxed consumer at runtime, and round-tripping
* values through the erased call.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/consumer_tests_erasure.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.31
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <sstream>  // std::ostringstream
#include <vector>   // std::vector
// djinterp
#include "consumer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
consumer_tests_erasure
  Exercises consumer.hpp Section 3 (DBoxedConsumer, box).
  Tests the following:
  - box wraps a primitive consumer (write_to) and forwards correctly
  - box wraps an adapter chain (filtered) and preserves its behavior
  - box wraps a broadcast (tee) and preserves multi-sink delivery
  - a DBoxedConsumer can be stored and invoked through the erased type
  - heterogeneous boxed consumers share one container type
  - a DBoxedConsumer can be reassigned to a different target at runtime
  - a default-constructed-then-assigned DBoxedConsumer works
*/
bool
consumer_tests_erasure()
{
    bool verdict = true;

    DUnitTestTally tally;

    // box a primitive consumer
    run_unit_test(verdict,
                  tally,
                  "box wraps a primitive consumer and forwards inputs",
                  [&]()
                  {
                      std::vector<int> v;
                      ::djinterp::DBoxedConsumer<int> bc =
                          ::djinterp::box<int>(djinterp::write_to(v));

                      bc(11);
                      bc(22);

                      const std::vector<int> expected = { 11, 22 };

                      record_assertion(verdict,
                                       (v == expected),
                                       "boxed write_to forwarded {11, 22}");
                  });

    // box an adapter chain (filtered)
    run_unit_test(verdict,
                  tally,
                  "box wraps a filtered adapter and preserves its gate",
                  [&]()
                  {
                      std::vector<int> v;
                      ::djinterp::DBoxedConsumer<int> bc =
                          ::djinterp::box<int>(djinterp::filtered(probe_sink(v),
                                                                  is_even()));

                      for (int i = 0; i < 6; ++i)
                      {
                          bc(i);
                      }

                      const std::vector<int> expected = { 0, 2, 4 };

                      record_assertion(verdict,
                                       (v == expected),
                                       "boxed filtered(even) kept {0, 2, 4}");
                  });

    // box a broadcast (tee)
    run_unit_test(verdict,
                  tally,
                  "box wraps a tee broadcast and preserves multi-delivery",
                  [&]()
                  {
                      std::vector<int> a;
                      std::vector<int> b;
                      ::djinterp::DBoxedConsumer<int> bc =
                          ::djinterp::box<int>(djinterp::tee(probe_sink(a),
                                                             probe_sink(b)));

                      bc(7);

                      record_assertion(verdict,
                                       ( (a.size() == 1)  &&
                                         (b.size() == 1)  &&
                                         (a[0] == 7)      &&
                                         (b[0] == 7) ),
                                       "boxed tee delivered 7 to both sinks");
                  });

    // heterogeneous boxed consumers in one container
    run_unit_test(
        verdict,
        tally,
        "boxed consumers of different targets share one type",
        [&]()
        {
            std::vector<int>   v;
            std::ostringstream os;

            std::vector<::djinterp::DBoxedConsumer<int>> sinks;
            sinks.push_back(::djinterp::box<int>(djinterp::write_to(v)));
            sinks.push_back(::djinterp::box<int>(djinterp::print_to(os,
                                                                    ',')));

            for (std::size_t i = 0; i < sinks.size(); ++i)
            {
                sinks[i](3);
            }

            record_assertion(verdict,
                             ( (v.size() == 1)  &&
                               (v[0] == 3)      &&
                               (os.str() == "3,") ),
                             "heterogeneous boxed consumers each received 3");
        });

    // reassign a boxed consumer at runtime
    run_unit_test(
        verdict,
        tally,
        "a boxed_consumer can be reassigned to a new target",
        [&]()
        {
            std::vector<int> first;
            std::vector<int> second;

            ::djinterp::DBoxedConsumer<int> bc =
                ::djinterp::box<int>(djinterp::write_to(first));

            bc(1);

            // rebind to a different sink
            bc = ::djinterp::box<int>(djinterp::write_to(second));

            bc(2);

            const std::vector<int> expected_first  = { 1 };
            const std::vector<int> expected_second = { 2 };

            record_assertion(
                verdict,
                ( (first == expected_first) &&
                  (second == expected_second) ),
                "reassigned boxed_consumer routed 1 then 2 to new sink");
        });

    // assign into a default-constructed DBoxedConsumer
    run_unit_test(
        verdict,
        tally,
        "a default-constructed boxed_consumer accepts assignment",
        [&]()
        {
            std::vector<int> v;

            ::djinterp::DBoxedConsumer<int> bc;       // empty target
            bc = ::djinterp::box<int>(djinterp::write_to(v));

            bc(99);

            record_assertion(
                verdict,
                ( (v.size() == 1)  &&
                  (v[0] == 99)     &&
                  (static_cast<bool>(bc)) ),
                "assigned boxed_consumer is non-empty and forwarded 99");
        });

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

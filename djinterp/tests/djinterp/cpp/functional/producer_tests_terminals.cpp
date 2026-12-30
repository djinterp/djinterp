/*******************************************************************************
* djinterp [functional]                             producer_tests_terminals.cpp
*
*   Tests for the free terminal conveniences: collect, for_each, and fold.
* These differ from the inherited DProducerBase::collect() in that they take
* the producer by lvalue reference and drive it externally.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/producer_tests_terminals.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <vector>  // std::vector
// djinterp
#include "./producer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
test_producer_terminals
  Tests the free collect / for_each / fold terminals.
  Tests the following:
  - free collect drains a finite producer (held by lvalue) into a vector
  - free collect of an exhausted/empty producer yields an empty vector
  - for_each forwards every produced value to the consumer in order
  - for_each over an empty producer invokes the consumer zero times
  - fold threads an accumulator through every value (sum), returning the
    final accumulation
  - fold over an empty producer returns the initial accumulator unchanged
  - the free collect and the inherited collect() agree on the same source
*/
bool
test_producer_terminals()
{
    bool verdict = true;

    // ---- free collect drains a finite producer ----
    {
        auto p = range(1,
                       5);  // 1,2,3,4
        std::vector<int> got = collect(p);
        std::vector<int> want;
        want.push_back(1); want.push_back(2);
        want.push_back(3); want.push_back(4);

        D_PRODUCER_CHECK(got == want);
    }

    // ---- free collect of an empty producer ----
    {
        auto p = empty<int>();
        std::vector<int> got = collect(p);

        D_PRODUCER_CHECK(got.empty());
    }

    // ---- for_each forwards every value in order ----
    {
        auto p = range(1,
                       4);  // 1,2,3
        std::vector<int> sink;
        for_each(p,
                 DPushConsumer(&sink));

        std::vector<int> want;
        want.push_back(1); want.push_back(2); want.push_back(3);

        D_PRODUCER_CHECK(sink == want);
    }

    // ---- for_each over an empty producer calls the consumer zero times ---
    {
        auto p = empty<int>();
        std::vector<int> sink;
        for_each(p,
                 DPushConsumer(&sink));

        D_PRODUCER_CHECK(sink.empty());
    }

    // ---- fold sums the produced values ----
    {
        auto p = range(1,
                       5);  // 1+2+3+4 = 10
        int total = fold(p,
                         0,
                         DSumStep());

        D_PRODUCER_CHECK(total == 10);
    }

    // ---- fold over an empty producer returns the initial value ----
    {
        auto p = empty<int>();
        int total = fold(p,
                         42,
                         DSumStep());

        D_PRODUCER_CHECK(total == 42);
    }

    // ---- free collect and inherited collect() agree ----
    {
        auto p = range(0,
                       6);
        std::vector<int> via_free = collect(p);
        std::vector<int> via_crtp = range(0,
                                          6).collect();

        D_PRODUCER_CHECK(via_free == via_crtp);
    }

    // ---- fold can build a product as well as a sum ----
    {
        struct mul_step
        {
            // operator()
            //   method: the product so far, times the value.
            int operator()(
                int _acc,
                int _v
            ) const
            {
                return _acc * _v;
            }
        };

        auto p = range(1,
                       5);  // 1*2*3*4 = 24
        int product = fold(p,
                           1,
                           mul_step());

        D_PRODUCER_CHECK(product == 24);
    }

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

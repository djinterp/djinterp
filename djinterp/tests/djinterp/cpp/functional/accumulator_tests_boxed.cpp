/*******************************************************************************
* djinterp [functional]                              accumulator_tests_boxed.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/accumulator_tests_boxed.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.30
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <list>  // std::list
#include <vector>  // std::vector
// djinterp
#include "accumulator_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
test_boxed_run_container
  Folds a container through a type-erased accumulator.
  Tests the following:
  - box_accumulator wraps an unboxed sum
  - run(container) reproduces the unboxed result
*/
bool test_boxed_run_container()
{
    std::vector<int> values;
    values.push_back(1);
    values.push_back(2);
    values.push_back(3);

    DBoxedAccumulator<int, int> boxed = box_accumulator(accumulate_sum<int>());

    D_INTERNAL_ACC_CHECK(boxed.run(values) == 6);

    return true;
}

/*
test_boxed_step_finalize
  Drives a boxed accumulator one value at a time.
  Tests the following:
  - step() forwards through the erased interface and chains
  - finalize() produces the erased output
*/
bool test_boxed_step_finalize()
{
    DBoxedAccumulator<int, int> boxed = box_accumulator(accumulate_sum<int>());

    boxed.step(5).step(7);

    D_INTERNAL_ACC_CHECK(boxed.finalize() == 12);

    return true;
}

/*
test_boxed_run_non_vector_container
  Folds a non-vector container through the boxed run path.
  Tests the following:
  - run() copies an arbitrary range (std::list) into its working buffer
  - the fold result is unaffected by the source container type
*/
bool test_boxed_run_non_vector_container()
{
    std::list<int> values;
    values.push_back(4);
    values.push_back(8);
    values.push_back(15);

    DBoxedAccumulator<int, int> boxed = box_accumulator(accumulate_sum<int>());

    D_INTERNAL_ACC_CHECK(boxed.run(values) == 27);

    return true;
}

/*
test_boxed_factory_deduction
  Confirms box_accumulator carries the inner accumulator's types.
  Tests the following:
  - box_accumulator deduces (input, output) from the inner typedefs
  - a double-producing inner (mean) survives erasure with its output type
  - direct construction of DBoxedAccumulator works equivalently
*/
bool test_boxed_factory_deduction()
{
    std::vector<int> values;
    values.push_back(2);
    values.push_back(4);
    values.push_back(6);

    DBoxedAccumulator<int, double> boxed_mean = box_accumulator(mean<int>());

    D_INTERNAL_ACC_CHECK(approx_eq(boxed_mean.run(values), 4.0));

    DBoxedAccumulator<int, int> direct(accumulate_sum<int>());

    D_INTERNAL_ACC_CHECK(direct.run(values) == 12);

    return true;
}

/*
run_boxed_tests
  Aggregates every boxed-section test.
  Tests the following:
  - all DBoxedAccumulator/box_accumulator tests pass
*/
bool run_boxed_tests()
{
    return ( test_boxed_run_container()             &&
             test_boxed_step_finalize()             &&
             test_boxed_run_non_vector_container()  &&
             test_boxed_factory_deduction() );
}

NS_END  // testing
NS_END  // djinterp

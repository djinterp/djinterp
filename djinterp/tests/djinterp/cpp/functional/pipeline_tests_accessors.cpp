/*******************************************************************************
* djinterp [functional]                             pipeline_tests_accessors.cpp
*
* Accessor / status / iteration tests (section iv):
*   test_accessors - size, empty, has_error, error_code, data, operator[],
*                     and the two to_vector overloads (const& and &&).
*   test_iteration - begin/end range-for support.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/pipeline_tests_accessors.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <vector>  // std::vector
// djinterp
#include "./pipeline_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using pi = DFunctionPipeline<int>;

/*
test_accessors
  Size, empty, has_error, error_code, data, operator[], and the two to_vector
overloads (const& and &&).
*/
bool
test_accessors()
{
    bool verdict = true;

    pi p = pi::from({ 10, 20, 30 });

    record_assertion(verdict,
                     ( (p.size() == 3u) &&
                       (!p.empty()) ),
                     "accessors: size and empty report the element count");

    record_assertion(verdict,
                     ( (!p.has_error()) &&
                       (p.error_code() == 0) ),
                     "accessors: a normal pipeline has no error and code 0");

    // data() exposes the underlying vector
    record_assertion(verdict,
                     p.data() == std::vector<int>({ 10, 20, 30 }),
                     "accessors: data() exposes the underlying vector");

    // operator[]
    record_assertion(verdict,
                     ( (p[0] == 10)  &&
                       (p[1] == 20)  &&
                       (p[2] == 30) ),
                     "accessors: operator[] indexes elements");

    // empty pipeline
    pi e = pi::from(std::vector<int>());
    record_assertion(verdict,
                     ( (e.empty()) &&
                       (e.size() == 0u) ),
                     "accessors: an empty pipeline reports size 0");

    // to_vector() const& copies (leaves the source intact)
    std::vector<int> copy = p.to_vector();
    record_assertion(
        verdict,
        ( (copy == std::vector<int>({ 10, 20, 30 })) &&
          (p.size() == 3u) ),
        "accessors: to_vector() const& returns a copy, source intact");

    // to_vector() && moves out
    std::vector<int> moved = pi::from({ 7, 8 }).to_vector();
    record_assertion(
        verdict,
        moved == std::vector<int>({ 7, 8 }),
        "accessors: to_vector() && moves the data out of a temporary");

    return verdict;
}

/*
test_iteration
  Begin/end range-for support.
*/
bool
test_iteration()
{
    bool verdict = true;

    pi p = pi::from({ 1, 2, 3, 4 });

    // range-for via begin()/end()
    long sum = 0;
    for (int x : p)
    {
        sum += x;
    }
    record_assertion(
        verdict,
        sum == 10,
        "iterate: range-for over begin()/end() visits every element");

    // begin == end for an empty pipeline
    pi e = pi::from(std::vector<int>());
    record_assertion(verdict,
                     e.begin() == e.end(),
                     "iterate: begin() == end() for an empty pipeline");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

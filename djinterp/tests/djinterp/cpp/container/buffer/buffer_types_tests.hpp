/*******************************************************************************
* djinterp [container]                                    buffer_types_tests.hpp
*
*   Unit-test suite header for text_buffer.hpp and byte_buffer.hpp. Two faces,
* selected by DTEST_SPEC_MODE:
*     - default: the declarations of every tests_* predicate, which the
*       buffer_types_tests_<section>.cpp files define;
*     - DTEST_SPEC_MODE: the same, and buffer_types_spec(), which the runner
*       hands to run_module.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/buffer/buffer_types_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_TEST_BUFFER_TYPES_TESTS_
#define DJINTERP_TEST_BUFFER_TYPES_TESTS_ 1

// std
#include <vector>  // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/container/buffer/byte_buffer.hpp"  // the header under test
#include "../../../../../inc/djinterp/cpp/container/buffer/text_buffer.hpp"  // the header under test
#ifdef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING

// - section: text (buffer_types_tests_text.cpp)
bool
tests_text_buffer_model();

bool
tests_text_buffer_terminator();

bool
tests_text_buffer_own_text();

bool
tests_text_buffer_fixed();

bool
tests_text_buffer_format();

// - section: bytes (buffer_types_tests_bytes.cpp)
bool
tests_byte_buffer_model();

bool
tests_byte_buffer_own_bytes();

bool
tests_byte_buffer_values();

// - section: limits (buffer_types_tests_limits.cpp)
bool
tests_buffer_growth_saturates();

bool
tests_buffer_reserve_too_much();

bool
tests_buffer_no_memory();

#ifdef DTEST_SPEC_MODE

// buffer_types_spec
//   function: the suite as data, for run_module.
inline
::djinterp::test::DModuleSpec
buffer_types_spec()
{
    namespace dt = ::djinterp::test;

    dt::DModuleSpec m;

    m.name       = "buffer_types";
    m.descriptor =
        "Growable text and bytes, over every growth and cursor policy.";
    m.blocks     =
    {
        dt::DBlockSpec{
            "text",
            "The text buffer against std::string.",
            std::vector<dt::DTestSpec>{
                { "model",
                  "random appends, reads and copies under eight policies",
                  &tests_text_buffer_model },
                { "terminator",
                  "every write, the base's too, leaves a terminator",
                  &tests_text_buffer_terminator },
                { "own text",
                  "a buffer appended to itself while it grows",
                  &tests_text_buffer_own_text },
                { "fixed",
                  "a buffer that cannot grow, made, filled and copied",
                  &tests_text_buffer_fixed },
                { "format",
                  "appendf, by length and past the capacity",
                  &tests_text_buffer_format } } },
        dt::DBlockSpec{
            "bytes",
            "The byte buffer against std::vector.",
            std::vector<dt::DTestSpec>{
                { "model",
                  "random appends, reads and copies under eight policies",
                  &tests_byte_buffer_model },
                { "own bytes",
                  "a buffer appended to itself while it grows",
                  &tests_byte_buffer_own_bytes },
                { "values",
                  "put and get, in order, through a stream",
                  &tests_byte_buffer_values } } },
        dt::DBlockSpec{
            "limits",
            "Sizes a std::size_t cannot hold.",
            std::vector<dt::DTestSpec>{
                { "growth",
                  "a policy asked for more than it can round to",
                  &tests_buffer_growth_saturates },
                { "reserve",
                  "a capacity no memory has is refused",
                  &tests_buffer_reserve_too_much },
                { "no memory",
                  "a constructor and a copy say so",
                  &tests_buffer_no_memory } } }
    };

    return m;
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TEST_BUFFER_TYPES_TESTS_

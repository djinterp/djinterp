/*******************************************************************************
* djinterp [option]                                      option_record_tests.hpp
*
*   Declarations and block-providers of the option_record.hpp suite: a record
* made at run time, its string keys, its four kinds of value, and the cascade.
* What a value becomes when it is stored, and which integers are refused, are
* its first section; the readers, the lookups, the braced list and overlay are
* its second.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/option/option_record_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
2.  BLOCK PROVIDERS
    ---------------
3.  THE MODULE
    ----------
*/

#ifndef DJINTERP_TESTS_OPTION_RECORD_TESTS_HPP
#define DJINTERP_TESTS_OPTION_RECORD_TESTS_HPP 1

// djinterp
#include "../../../../inc/djinterp/cpp/option/option_record.hpp"  // the record
#include "../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DTest


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Values
//------------------------------------------------------------------------------
bool record_stores_integers_as_long();
bool record_stores_the_widest_integers();
bool record_refuses_what_long_cannot_hold();
bool record_refusal_changes_nothing();
bool record_stores_reals_as_double();
bool record_stores_texts_as_strings();
bool record_stores_bool_and_values_as_they_are();

// 1.2    The record
//------------------------------------------------------------------------------
bool record_reads_or_falls_back();
bool record_finds_and_counts();
bool record_is_a_braced_list();
bool record_overlay_is_the_cascade();


//==============================================================================
// 2.  BLOCK PROVIDERS
//==============================================================================

::djinterp::test::DBlockSpec option_record_values_block();
::djinterp::test::DBlockSpec option_record_record_block();


//==============================================================================
// 3.  THE MODULE
//==============================================================================

/**
 * @brief The suite as a module: its two blocks.
 *
 * @return the module's spec.
 */
inline
::djinterp::test::DModuleSpec
option_record_spec()
{
    ::djinterp::test::DModuleSpec mod;

    mod.name       = "option_record.hpp";
    mod.descriptor = "a run-time record: what it stores and refuses, its "
                     "readers, and the cascade";
    mod.blocks.push_back(option_record_values_block());
    mod.blocks.push_back(option_record_record_block());

    return mod;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_OPTION_RECORD_TESTS_HPP

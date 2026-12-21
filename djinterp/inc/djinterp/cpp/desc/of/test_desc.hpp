/*******************************************************************************
* djinterp [desc]                                                  test_desc.hpp
*
*   The C++ face of desc's describers of DTest's C types
* (desc/of/test_desc.h): units<T> and type_name<T> for a run's summary and
* options, and for a module's, a block's and a test's spec, so
* describe(summary) is the summary's description. Built where the C describers
* are (D_CFG_DESC_OF_TEST); from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(summary) is a run's summary at desc.ring;
* describe(spec, D_DESC_RING_DETAILED) is a module spec's detail.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_TEST (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/test_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  DTest's types
         1.  units<dj_test_summary>
         2.  units<dj_test_suite_options>
         3.  units<dj_test_module_spec>
         4.  units<dj_test_block_spec>
         5.  units<dj_test_case_spec>
*/

#ifndef DJINTERP_DESC_OF_TEST_DESC_HPP
#define DJINTERP_DESC_OF_TEST_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                   // D_DESC_OF_UNITS
#include "../../../c/desc/of/test_desc.h"  // the describers

#if D_INTERNAL_DESC_OF_TEST


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    DTest's types
//------------------------------------------------------------------------------
// 1.1.1
// units<dj_test_summary>
//   trait: a run's summary's units and name, from its C description.
D_DESC_OF_UNITS(dj_test_summary);

// 1.1.2
// units<dj_test_suite_options>
//   trait: a run's options' units and name, from its C description.
D_DESC_OF_UNITS(dj_test_suite_options);

// 1.1.3
// units<dj_test_module_spec>
//   trait: a module spec's units and name, from its C description.
D_DESC_OF_UNITS(dj_test_module_spec);

// 1.1.4
// units<dj_test_block_spec>
//   trait: a block spec's units and name, from its C description.
D_DESC_OF_UNITS(dj_test_block_spec);

// 1.1.5
// units<dj_test_case_spec>
//   trait: a test spec's units and name, from its C description.
D_DESC_OF_UNITS(dj_test_case_spec);

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_TEST


#endif  // DJINTERP_DESC_OF_TEST_DESC_HPP

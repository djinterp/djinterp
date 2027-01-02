/*******************************************************************************
* djinterp [desc]                                          desc_registry_tests.h
*
*   The suite of desc's name registry (desc/of/desc_registry.h), in DTest's C
* face, over types of its own: built at each setting of D_CFG_DESC_REGISTRY,
* and linked at 0 and 1 without the library's describers, which such a build
* must not need.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_registry_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_DESC_REGISTRY_TESTS_H
#define DJINTERP_TESTS_C_DESC_REGISTRY_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the name registry's section to a suite: desc's module, and a
 *        block of its own.
 *
 * @note Its last test gives the program's standard error stream to a file,
 *       for good, so the section comes last.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_registry(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_DESC_REGISTRY_TESTS_H

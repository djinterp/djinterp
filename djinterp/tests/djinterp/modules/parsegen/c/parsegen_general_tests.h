/*******************************************************************************
* djinterp [parsegen]                                   parsegen_general_tests.h
*
* Parsegen's suite for the general products: tokens, stages,
* lowering, composition, LR generation, the generalized parser and ABNF.
*   It is written in the common part of C99 and C++98, so the same file runs
* in the C runner as C and in the C++ runner as C++, at every level each
* takes.
*
*
* requires:  C99   <--> C23, or
*            C++11 <--> C++23
* path:      /tests/djinterp/modules/parsegen/c/parsegen_general_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_PARSEGEN_C_PARSEGEN_GENERAL_TESTS_H
#define DJINTERP_PARSEGEN_C_PARSEGEN_GENERAL_TESTS_H 1

// std
#include <stddef.h>                  // size_t
// djinterp
#include "../../parse/c/tests_section.h" // dj_tests_section


// the suite's sections, in the order they run
extern const struct dj_tests_section d_tests_parsegen_general[];
extern const size_t                  d_tests_parsegen_general_count;


#endif  // DJINTERP_PARSEGEN_C_PARSEGEN_GENERAL_TESTS_H

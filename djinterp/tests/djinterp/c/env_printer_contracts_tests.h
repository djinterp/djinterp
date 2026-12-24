/*******************************************************************************
* djinterp [core]                                  env_printer_contracts_tests.h
*
*   The environment printer's contracts, in DTest's C face: env_printer.h's
* and env_printer_options.h's functions, each as its header documents it,
* null arguments and limits among them: making, resetting and releasing a
* printer, its frame chain's depth, its variables' ids, a program's own
* variables declared, variables set, templates kept and refused, printing
* with hooks that hide and stop, the dump, the styles' templates, the
* one-call print, and the djin's registration. Where t_env_printer.c checks
* what a printer writes, this suite checks each function's own promises. It
* has one section, its entry point, and the runner in its CMake leaf makes
* the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/env_printer_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_ENV_PRINTER_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_ENV_PRINTER_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the printer's contracts to a suite: env, under its module, a
 *        test for each part of the two headers and a check for each promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_env_printer_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_ENV_PRINTER_CONTRACTS_TESTS_H

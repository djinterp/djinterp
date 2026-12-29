/*******************************************************************************
* djinterp [parsegen]                                  parsegen_settings_tests.h
*
* parsegen's settings group (settings.h) in DTest's C face (modules/test/c/
* test_suite.h), by the settings checklist (knob_and_option.html): the djin's
* rows, the defaults from the knobs, each source, the standing, the slider's
* names and the rows' ranges, and the GLR parse that reads the rows - its
* slider, its caps and its warnings - and goes back to its knobs.
*   Each test registers the djin in a registry of its own and takes it off
* again, so the program's registry is never touched. Where the group is
* compiled out (D_CFG_PARSEGEN_SETTINGS 0), each test is skipped, and says
* why.
*   Two faces, chosen by DTEST_SPEC_MODE: the section unit sees the units
* under test and the fixtures; the runner, which defines DTEST_SPEC_MODE
* first, sees the tests and the spec provider, d_tests_parsegen_settings_spec.
*
* TABLE OF CONTENTS
* =================
* 1.  FIXTURES
*     --------
* 2.  TESTS
*     -----
* 3.  SPEC
*     ----
*     1.  The provider
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parsegen/c/settings/parsegen_settings_tests.h
* link(s):   /docs/djinterp/c/option/knob_and_option.html
*            /docs/djinterp/modules/parsegen/c/BINARIZED.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_PARSEGEN_SETTINGS_TESTS_H
#define DJINTERP_TESTS_C_PARSEGEN_SETTINGS_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*, specs
#ifndef DTEST_SPEC_MODE
    // std
    #include <stdbool.h>  // bool, true, false
    #include <stddef.h>   // size_t, NULL
    #include <stdlib.h>   // setenv, _putenv
    #include <string.h>   // memset, strcmp, strlen
    // djinterp
    #include "../../../../../../inc/djinterp/modules/parsegen/c/settings.h"  // the group
    #include "../../../../../../inc/djinterp/modules/parsegen/c/abnf.h"      // the fixtures' tables
    #include "../../../../../../inc/djinterp/modules/parsegen/c/glr.h"       // the parse
    #include "../../../../../../inc/djinterp/c/memory/arena.h"               // the parse's arena
    #include "../../../../../../inc/djinterp/c/option/option_env_registry.h"  // registries
    // re_std
    #include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
#endif  // DTEST_SPEC_MODE


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURES
//==============================================================================
// defined in parsegen_settings_tests_rows.c; each is described there.
#ifndef DTEST_SPEC_MODE

bool
d_tests_parsegen_settings_open(
    struct dj_option_env_registry* _registry
);

void
d_tests_parsegen_settings_close(void);

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================
bool
d_tests_parsegen_settings_defaults(void);

bool
d_tests_parsegen_settings_sources(void);

bool
d_tests_parsegen_settings_standing(void);

bool
d_tests_parsegen_settings_named(void);

bool
d_tests_parsegen_settings_parse(void);

bool
d_tests_parsegen_settings_warnings(void);

bool
d_tests_parsegen_settings_unregister(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// d_tests_parsegen_settings_rows
//   constant: the rows block's rows.
static const struct dj_test_case_spec d_tests_parsegen_settings_rows[] =
{
    { "d_tests_parsegen_settings_defaults",
      "the djin's rows verify, and unbound read their knobs",
      d_tests_parsegen_settings_defaults, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_parsegen_settings_sources",
      "a file, the environment and the command line bind rows",
      d_tests_parsegen_settings_sources, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_parsegen_settings_standing",
      "the higher standing holds; a forced value, then given back",
      d_tests_parsegen_settings_standing, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_parsegen_settings_named",
      "all, auto and never by name; the ranges' ends kept and past refused",
      d_tests_parsegen_settings_named, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parsegen_settings_glr_rows
//   constant: the glr block's rows.
static const struct dj_test_case_spec d_tests_parsegen_settings_glr_rows[] =
{
    { "d_tests_parsegen_settings_parse",
      "an option of 0 reads the row; a nonzero option holds over it",
      d_tests_parsegen_settings_parse, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_parsegen_settings_warnings",
      "a row far from its stock value is warned of, unless glr_warnings",
      d_tests_parsegen_settings_warnings, 0, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_parsegen_settings_unregister",
      "off the registry, the parse is back on its knobs",
      d_tests_parsegen_settings_unregister, 0, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_parsegen_settings_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_parsegen_settings_blocks[] =
{
    { "rows",
      "the djin's rows and where their values come from",
      d_tests_parsegen_settings_rows,
      sizeof(d_tests_parsegen_settings_rows) /
          sizeof(d_tests_parsegen_settings_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "glr",
      "the GLR parse reading the rows",
      d_tests_parsegen_settings_glr_rows,
      sizeof(d_tests_parsegen_settings_glr_rows) /
          sizeof(d_tests_parsegen_settings_glr_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// d_tests_parsegen_settings_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_parsegen_settings_module =
{
    "parsegen_settings",
    "parsegen/settings.h: the djin parsegen",
    d_tests_parsegen_settings_blocks,
    sizeof(d_tests_parsegen_settings_blocks) /
        sizeof(d_tests_parsegen_settings_blocks[0]),
    NULL,
    NULL,
    NULL
};

/**
 * @brief The suite's provider.
 *
 * @return the suite's spec, statically allocated.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_parsegen_settings_spec(void)
{
    return &d_tests_parsegen_settings_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_PARSEGEN_SETTINGS_TESTS_H

/*******************************************************************************
* djinterp [test]                                         test_pattern_options.h
*
* DTest's patterns for the C face: their options.
*   How one check reads its patterns (test_pattern.h): struct
* dj_test_pattern_options, with D_TEST_PATTERN_OPTIONS_INIT and
* d_test_pattern_options_init, which give the knobs' values (the prefix,
* strict spaces, whole lines). test_pattern.h includes this header.
*
* HOW TO USE
* ----------
*     struct dj_test_pattern_options options = D_TEST_PATTERN_OPTIONS_INIT;
*
*     options.prefix      = "EXPECT";
*     options.whole_lines = true;
*     D_TEST_EXPECT_MATCHES_WITH(d_test_captured(D_TEST_STDOUT),
*                                d_test_text_file("report.chk"),
*                                &options);
*
* OPTIONS
* -------
*   struct dj_test_pattern_options: the prefix, CHECK unless the knob says
* otherwise; strict spaces and whole lines, both off unless the knobs say
* otherwise.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_PATTERN_PREFIX, _STRICT and _WHOLE_LINES (cfg_test_pattern.h)
* give the defaults.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_pattern_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
2.  FUNCTIONS
    ---------
*/

#ifndef DJINTERP_C_TEST_PATTERN_OPTIONS_H
#define DJINTERP_C_TEST_PATTERN_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"           // framework root
#include "../config/c/cfg_test_pattern.h"  // D_CFG_TEST_PATTERN_*


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// dj_test_pattern_options
//   struct: how one check reads its patterns. d_test_pattern_options_init
// fills it from the knobs; a NULL options is those.
struct dj_test_pattern_options
{
    const char* prefix;       // a directive's word; NULL is the knob's
    bool        strict;       // a space matches itself alone
    bool        whole_lines;  // a pattern matches a whole line
};

// D_TEST_PATTERN_OPTIONS_INIT
//   macro: an initializer of dj_test_pattern_options with the knobs' values.
#define D_TEST_PATTERN_OPTIONS_INIT                                            \
    { D_CFG_TEST_PATTERN_PREFIX,                                               \
      (D_INTERNAL_TEST_PATTERN_STRICT != 0),                                   \
      (D_INTERNAL_TEST_PATTERN_WHOLE_LINES != 0) }

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

/**
 * @brief Fills options with the knobs' values.
 *
 * @param[out] _options  the options; `NULL` does nothing.
 */
void
d_test_pattern_options_init(
    struct dj_test_pattern_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_PATTERN_OPTIONS_H

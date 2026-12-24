/*******************************************************************************
* djinterp [parse]                                                  tests_text.h
*
* A diagnostic's message, as the parse and parsegen suites check it.
*   A build with D_CFG_PARSE_DIAG_TEXT at 0 keeps no message: every record's
* text is empty, as diagnostic.h says. A section that checks what a message
* says checks it through these, so that it holds in every configuration: the
* words where the build keeps them, and an empty text where it does not, which
* is itself a check that the knob did what it says.
*
* HOW TO USE
* ----------
*   In place of strcmp(text, "careful") == 0, write
* d_tests_parse_text_is(text, "careful"); in place of strstr(text, "'E'"),
* write d_tests_parse_text_has(text, "'E'"). The C suites and the C++ ones
* include it alike.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It reads D_INTERNAL_PARSE_DIAG_TEXT,
* which D_CFG_PARSE_DIAG_TEXT sets (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++23
* path:      /tests/djinterp/modules/parse/c/tests_text.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_PARSE_C_TESTS_TEXT_H
#define DJINTERP_PARSE_C_TESTS_TEXT_H 1

// std
#include <stdbool.h>  // bool
#include <string.h>   // strcmp, strstr

// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/parse/config/c/cfg_parse.h"  // text knob


D_EXTERN_C_BEGIN

/**
 * @brief Whether a message is the words given, where the build keeps
 *        messages, and empty where it keeps none.
 *
 * @param[in] _text  the message, as the sink gives it; may be NULL.
 * @param[in] _want  the words it should be.
 *
 * @return true when the message is what the build should hold.
 */
D_STATIC_INLINE
bool
d_tests_parse_text_is(
    const char* _text,
    const char* _want
)
{
    // no message at all
    if (_text == NULL)
    {
        return false;
    }

    return (D_INTERNAL_PARSE_DIAG_TEXT == 1) ? (strcmp(_text,
                                                       _want) == 0)
                                             : (_text[0] == '\0');
}

/**
 * @brief Whether a message holds the words given, where the build keeps
 *        messages, and is empty where it keeps none.
 *
 * @param[in] _text    the message, as the sink gives it; may be NULL.
 * @param[in] _needle  the words it should hold.
 *
 * @return true when the message is what the build should hold.
 */
D_STATIC_INLINE
bool
d_tests_parse_text_has(
    const char* _text,
    const char* _needle
)
{
    // no message at all
    if (_text == NULL)
    {
        return false;
    }

    return (D_INTERNAL_PARSE_DIAG_TEXT == 1) ? (strstr(_text,
                                                       _needle) != NULL)
                                             : (_text[0] == '\0');
}

D_EXTERN_C_END


#endif  // DJINTERP_PARSE_C_TESTS_TEXT_H

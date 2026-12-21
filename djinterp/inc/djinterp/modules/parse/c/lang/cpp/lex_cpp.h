/*******************************************************************************
* djinterp [parse]                                                     lex_cpp.h
*
* The C++ dialect: a descriptor, and the convenience that builds a scanner
* from it.
*   This module is the C module with a second list file and four more
* table rows.  There is no C++ scanner and no line of scanning logic here;
* the engine in lex_scan.h is the same object file for both languages, which
* is the whole of what the shared token list was for.
*   Two C++ facts do not fit a table and are carried as feature bits.  A
* raw string's closing sequence is built from text read at its opening, so no
* row can describe it.  An alternative token is a punctuator spelled as a
* word, so its rows live in the keyword table with a punctuator's kind and a
* consumer counting `&&` finds `and` without knowing the spelling exists.
*
* HOW TO USE
* ----------
*   Take the descriptor for a standard level from d_lex_cpp_dialect, or call
* d_lex_cpp_create for a scanner over a source at a level; read tokens as
* lex_scan.h describes.
*
* OPTIONS
* -------
*   The level, by its year (D_LEX_CPP98 to D_LEX_CPP23); 0 is
* d_lex_cpp_default_level's. The scanner's options are lex_scan.h's.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/lang/cpp/lex_cpp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Descriptors
    2.  Scanner construction
*/

#ifndef DJINTERP_C_PARSE_LANG_CPP_LEX_CPP_H
#define DJINTERP_C_PARSE_LANG_CPP_LEX_CPP_H 1

// djinterp
#include "../../lex/lex_dialect.h"       // dj_lex_dialect
#include "../../lex/lex_scan.h"          // dj_lexer
#include "../../source/source_reader.h"  // dj_source


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 1.1    Descriptors
//------------------------------------------------------------------------------
/**
 * @brief The descriptor of one C++ standard level.
 *
 * @param[in] _level  one of the D_LEX_CPP* constants in lex_token.h.
 * @return the descriptor; the newest supported for an unrecognized level,
 *         rather than NULL, for the reason given in lex_c.h.
 */
const struct dj_lex_dialect*
d_lex_cpp_dialect(
    unsigned _level
);

/**
 * @brief The level a scanner reads C++ at when it is given zero.
 *
 * @return the newest supported D_LEX_CPP* level.
 */
unsigned
d_lex_cpp_default_level(void);

// 1.2    Scanner construction
//------------------------------------------------------------------------------
/**
 * @brief Creates a scanner that reads a source as C++.
 *
 * @param[in] _source   the source to scan; borrowed.
 * @param[in] _level    a `D_LEX_CPP*` level; zero selects the newest.
 * @param[in] _options  `D_LEX_OPT_*` bits.
 * @post The scanner is released with d_lex_destroy.
 * @return the scanner, or `NULL` on failure.
 */
struct dj_lexer*
d_lex_cpp_create(
    const struct dj_source* _source,
    unsigned                _level,
    unsigned                _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_LANG_CPP_LEX_CPP_H

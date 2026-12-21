/*******************************************************************************
* djinterp [parse]                                                       lex_c.h
*
* The C dialect: a descriptor, and the convenience that builds a scanner
* from it.
*   There is no C scanner.  There is the engine in lex_scan.h and the tables
* below, which are expanded from token_shared.def and token_c.def, so the
* whole of this module's behaviour is a consequence of those two lists plus a
* feature mask per standard level.
*   A level is requested rather than a dialect chosen, because the tables
* carry the year each spelling arrived: scanning C99 and C23 is one table read
* with a different integer.  `restrict` is an identifier at C89 and a keyword
* at C99 for that reason and no other.
*
* HOW TO USE
* ----------
*   Take the descriptor for a standard level from d_lex_c_dialect, or call
* d_lex_c_create for a scanner over a source at a level; read tokens as
* lex_scan.h describes.
*
* OPTIONS
* -------
*   The level, by its year (D_LEX_C89 to D_LEX_C23); 0 is
* d_lex_c_default_level's. The scanner's options are lex_scan.h's.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/lang/c/lex_c.h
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

#ifndef DJINTERP_C_PARSE_LANG_C_LEX_C_H
#define DJINTERP_C_PARSE_LANG_C_LEX_C_H 1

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
 * @brief The descriptor of one C standard level.
 *
 * @param[in] _level  one of the D_LEX_C* constants in lex_token.h.
 * @return the descriptor; the newest supported for an unrecognized level,
 *         rather than NULL, because a scanner that refuses to start is a worse
 *         diagnostic than one that scans a later C than was asked for and
 *         reports the keyword it found.
 */
const struct dj_lex_dialect*
d_lex_c_dialect(
    unsigned _level
);

/**
 * @brief The level a scanner reads C at when it is given zero.
 *
 * @return the newest supported D_LEX_C* level.
 */
unsigned
d_lex_c_default_level(void);

// 1.2    Scanner construction
//------------------------------------------------------------------------------
/**
 * @brief Creates a scanner that reads a source as C.
 *
 * @param[in] _source   the source to scan; borrowed.
 * @param[in] _level    a `D_LEX_C*` level; zero selects the newest.
 * @param[in] _options  `D_LEX_OPT_*` bits.
 * @post The scanner is released with d_lex_destroy.
 * @return the scanner, or `NULL` on failure.
 */
struct dj_lexer*
d_lex_c_create(
    const struct dj_source* _source,
    unsigned                _level,
    unsigned                _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_LANG_C_LEX_C_H

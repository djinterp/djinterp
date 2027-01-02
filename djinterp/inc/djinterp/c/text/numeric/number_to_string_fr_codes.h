/*******************************************************************************
* djinterp [text]                                    number_to_string_fr_codes.h
*
* The values of number_to_string_fr.h's enum, as #defines: dj_nts_fr_flag. Each
* value is defined and commented here and nowhere else: number_to_string_fr.h's
* enum takes its values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/text/numeric/number_to_string_fr_codes.h"
*
*     if ((flags & D_NTS_FR_FLAG_COMMAS_V) != 0u)
*     {
*         ...
*     }
*
*   or include number_to_string_fr.h, which includes this file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/numeric/number_to_string_fr_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_nts_fr_flag
    --------------
    1.  D_NTS_FR_FLAG_HYPHENS_V
    2.  D_NTS_FR_FLAG_COMMAS_V
*/

#ifndef DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_FR_CODES_H
#define DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_FR_CODES_H 1


//==============================================================================
// 1.  dj_nts_fr_flag
//==============================================================================
// dj_nts_fr_flag's values (number_to_string_fr.h, 1.1.1). Each is one bit, and
// they combine; the default, the knob's, is not one of them.

// 1.1
// D_NTS_FR_FLAG_HYPHENS_V
//   value: hyphens inside the compounds: "vingt-trois", "quatre-vingt-un"; the
// "et" forms stay spaced.
#define D_NTS_FR_FLAG_HYPHENS_V  0x1u

// 1.2
// D_NTS_FR_FLAG_COMMAS_V
//   value: ", " between the major groups, and "," in an abbreviated ordinal.
#define D_NTS_FR_FLAG_COMMAS_V   0x2u


#endif  // DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_FR_CODES_H

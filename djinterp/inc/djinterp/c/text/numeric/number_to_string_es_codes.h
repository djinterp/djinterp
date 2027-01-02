/*******************************************************************************
* djinterp [text]                                    number_to_string_es_codes.h
*
* The values of number_to_string_es.h's enum, as #defines: dj_nts_es_flag. Each
* value is defined and commented here and nowhere else: number_to_string_es.h's
* enum takes its values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/text/numeric/number_to_string_es_codes.h"
*
*     if ((flags & D_NTS_ES_FLAG_GROUP_DOTS_V) != 0u)
*     {
*         ...
*     }
*
*   or include number_to_string_es.h, which includes this file.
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
* path:      /inc/djinterp/c/text/numeric/number_to_string_es_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_nts_es_flag
    --------------
    1.  D_NTS_ES_FLAG_GROUP_DOTS_V
*/

#ifndef DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_ES_CODES_H
#define DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_ES_CODES_H 1


//==============================================================================
// 1.  dj_nts_es_flag
//==============================================================================
// dj_nts_es_flag's values (number_to_string_es.h, 1.1.1). Each is one bit, and
// they combine; the default, the knob's, is not one of them.

// 1.1
// D_NTS_ES_FLAG_GROUP_DOTS_V
//   value: '.' between the groups of thousands in an abbreviated ordinal:
// "1.234.º".
#define D_NTS_ES_FLAG_GROUP_DOTS_V  0x1u


#endif  // DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_ES_CODES_H

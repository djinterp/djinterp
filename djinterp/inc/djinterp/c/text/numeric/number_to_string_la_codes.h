/*******************************************************************************
* djinterp [text]                                    number_to_string_la_codes.h
*
* The values of number_to_string_la.h's enum, as #defines: dj_nts_la_flag. Each
* value is defined and commented here and nowhere else: number_to_string_la.h's
* enum takes its values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/text/numeric/number_to_string_la_codes.h"
*
*     if ((flags & D_NTS_LA_FLAG_ET_V) != 0u)
*     {
*         ...
*     }
*
*   or include number_to_string_la.h, which includes this file.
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
* path:      /inc/djinterp/c/text/numeric/number_to_string_la_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_nts_la_flag
    --------------
    1.  D_NTS_LA_FLAG_COMMAS_V
    2.  D_NTS_LA_FLAG_ET_V
*/

#ifndef DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_LA_CODES_H
#define DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_LA_CODES_H 1


//==============================================================================
// 1.  dj_nts_la_flag
//==============================================================================
// dj_nts_la_flag's values (number_to_string_la.h, 1.1.1). Each is one bit, and
// they combine; the default, the knob's, is not one of them.

// 1.1
// D_NTS_LA_FLAG_COMMAS_V
//   value: ", " between the recursive groups of thousands in a cardinal: off by
// default, plain spaces being the more Latin-looking style.
#define D_NTS_LA_FLAG_COMMAS_V  0x1u

// 1.2
// D_NTS_LA_FLAG_ET_V
//   value: " et " in the two-part compounds where Latin allows it: "viginti et
// unus", "centum et unus", keeping the descending order.
#define D_NTS_LA_FLAG_ET_V      0x2u


#endif  // DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_LA_CODES_H

/*******************************************************************************
* djinterp [parse.syntax]                                  syntax_item_options.h
*
* The syntax items' options: what a caller knows that tokens cannot tell.
*   One fact tokens cannot give is which macros open and close a namespace,
* `NS_DJINTERP` and `NS_END`. A caller who knows names them in a
* dj_syntax_options and passes it to d_syntax_items_build_with
* (syntax_item.h, which includes this header), and each becomes an item of
* its own.
*
* HOW TO USE
* ----------
*   Name the macros in NULL-terminated lists and pass the options along:
*         static const char* const open[]  = { "NS_DJINTERP", NULL };
*         static const char* const close[] = { "NS_END", NULL };
*         struct dj_syntax_options options = { open, close };
*
* OPTIONS
* -------
*   dj_syntax_options: the macros that open a scope, and those that close
* one; either list may be NULL.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/syntax/syntax_item_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Options
         1.  dj_syntax_options
*/

#ifndef DJINTERP_C_PARSE_SYNTAX_ITEM_OPTIONS_H
#define DJINTERP_C_PARSE_SYNTAX_ITEM_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_syntax_options
//   struct: what a caller knows that tokens cannot tell.  `scope_open`
//   names the macros that open a namespace, `NS_DJINTERP`, or open one they
//   name, `D_NAMESPACE`; `scope_close` the macros that close one, `NS_END`.
//   Each list is NULL-terminated and may be NULL.  The spellings are the
//   caller's: djinterp's are in c/djinterp_cpp.h, which parse does not read.
struct dj_syntax_options
{
    const char* const* scope_open;
    const char* const* scope_close;
};


#endif  // DJINTERP_C_PARSE_SYNTAX_ITEM_OPTIONS_H

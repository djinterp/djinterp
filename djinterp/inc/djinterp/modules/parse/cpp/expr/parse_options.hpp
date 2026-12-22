/*******************************************************************************
* djinterp [parse.expr]                                        parse_options.hpp
*
* Expression core v2's C++ face: the parser's options.
*   DOptions is dj_parse_expr_options (parse_options.h), zeroed, so that every
* setting is 0, the one in force; its members are the C struct's, and a
* DOptions is passed to parse() as the C options.
*
* HOW TO USE
* ----------
*   Make a DOptions, set what differs, and pass it to parse() (parse.hpp,
* which includes this header):
*         DOptions options;
*         options.flags = D_PARSE_EXPR_OPTION_STOP;
*
* OPTIONS
* -------
*   DOptions: the C options' depth guard, error allowance, mode, error order,
* flags, source, check and scratch, each 0 for the setting in force.
*
* CONFIGURATION
* -------------
*   Compiles at C++98 and later, over the C core's options
* (parse_options.h), so the C core's knobs apply (cfg_parse.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/expr/parse_options.hpp
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  DOptions
*/

#ifndef DJINTERP_PARSE_EXPR_PARSE_OPTIONS_HPP
#define DJINTERP_PARSE_EXPR_PARSE_OPTIONS_HPP 1

// djinterp
#include "./term.hpp"                    // NS_EXPR
#include "../../c/expr/parse_options.h"  // dj_parse_expr_options
// std
#include <cstring>  // std::memset


NS_DJINTERP
NS_PARSE
NS_EXPR


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    DOptions
//------------------------------------------------------------------------------
// DOptions
//   class: the parse's options (parse_options.h 2.1.2), zeroed: every setting
// 0, the one in force. Its members are the C struct's, set as they are.
class DOptions : public ::dj_parse_expr_options
{
public:
    DOptions()
    {
        std::memset(static_cast< ::dj_parse_expr_options* >(this), 0,
                    sizeof(::dj_parse_expr_options));
    }
};

// a DOptions is the C options, and is passed as them
D_STATIC_ASSERT(sizeof(DOptions) == sizeof(::dj_parse_expr_options),
                "DOptions must add nothing to dj_parse_expr_options");

NS_END  // expr
NS_END  // parse
NS_END  // djinterp


#endif  // DJINTERP_PARSE_EXPR_PARSE_OPTIONS_HPP

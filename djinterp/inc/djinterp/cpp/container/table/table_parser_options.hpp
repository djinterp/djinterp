/*******************************************************************************
* djinterp [container]                                  table_parser_options.hpp
*
* How a text grid is parsed into a table.
*   The options of table_parser.hpp's parse, in a header of their own:
* DParseGridOptions, the run-time face of table_options.hpp's policy surface,
* for text whose strictness is known only when it is read. Every default is
* read from the resolved config, the characters as table_model_options.hpp's
* DRenderOptions reads them. table_parser.hpp includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/table/table_parser_options.hpp"
*     djinterp::DParseGridOptions o;
*     o.m_skip_blank = false;
*   then hand them to table_parser.hpp's parse_table.
*
* OPTIONS
* -------
*   DParseGridOptions: the delimiter, the separator fill, the cell-count
* strictness, trimming, and whether blank lines are skipped.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_PARSER (cfg_table.h) compiles it, and its dialect characters
* and default grades come from there; below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/table/table_parser_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Parse
         1.  DParseGridOptions
*/

#ifndef DJINTERP_CONTAINER_TABLE_PARSER_OPTIONS_HPP
#define DJINTERP_CONTAINER_TABLE_PARSER_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, as table_parser.hpp is.
#include "../../../env/env.h"  // D_ENV_LANG_*
// config
#include "../../../config/cpp/container/table/cfg_table.h"  // the dialect
// and empty, too, when D_CFG_TABLE_PARSER compiles this layer out
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) &&                                     \
      (D_INTERNAL_TABLE_PARSER) )

// djinterp
#include "../../djinterp.hpp"   // framework root
#include "./table_options.hpp"  // DTableStrictness, DTrimPolicy, their defaults


NS_DJINTERP


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Parse
//------------------------------------------------------------------------------
// 1.1.1
// DParseGridOptions
//   struct: the text dialect's knobs - the runtime face of the policy
// surface. The option pack fixes these at compile time (table_options.hpp);
// this carries the same grades for text whose strictness is only known when it
// is read.
struct DParseGridOptions
{
    char             m_delimiter;       // the cell delimiter
    char             m_separator_fill;  // the fill that marks a separator line
    DTableStrictness m_cell_count;      // how strictly a row must cover the
                                        // columns
    DTrimPolicy      m_trim;            // whether cell text is trimmed
    bool             m_skip_blank;      // ignore blank lines between rows

    //   Every field is READ from the resolved config: the characters so render
    // and parse cannot drift apart, and the grades so the runtime dialect
    // starts where the compile-time defaults do. One knob, one home.
    DParseGridOptions()
        : m_delimiter(D_INTERNAL_TABLE_DELIMITER),
          m_separator_fill(D_INTERNAL_TABLE_SEPARATOR_FILL),
          m_cell_count(default_cell_count),
          m_trim(default_trim),
          m_skip_blank(true)
    {}
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_PARSER_OPTIONS_HPP

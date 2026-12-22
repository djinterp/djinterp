/*******************************************************************************
* djinterp [container]                                   table_model_options.hpp
*
* How a table model is rendered as text.
*   The options of table_model.hpp's render, in a header of their own:
* DRenderOptions, whose characters come from cfg_table.h, where
* table_parser.hpp's DParseGridOptions reads them too, so render and parse
* agree. table_model.hpp includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/table/table_model_options.hpp"
*     djinterp::DRenderOptions o;
*     o.m_delimiter = ';';
*   then hand them to table_model.hpp's render.
*
* OPTIONS
* -------
*   DRenderOptions: the delimiter, the padding, the separator's fill, whether
* a separator is written, and the least column width.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_RENDER (cfg_table.h) compiles it, and the delimiter, pad and
* separator characters come from there too; below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/table/table_model_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Render
         1.  DRenderOptions
*/

#ifndef DJINTERP_CONTAINER_TABLE_MODEL_OPTIONS_HPP
#define DJINTERP_CONTAINER_TABLE_MODEL_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, as table_model.hpp is.
#include "../../../env/env.h"  // D_ENV_LANG_*
// config
#include "../../../config/cpp/container/table/cfg_table.h"  // the dialect
// and empty, too, when D_CFG_TABLE_RENDER compiles the render leg out
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) &&                                     \
      (D_INTERNAL_TABLE_RENDER) )

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Render
//------------------------------------------------------------------------------
// 1.1.1
// DRenderOptions
//   struct: the knobs of the text surface. Defaults match the sketch's dialect:
// a pipe delimiter, a space of padding either side, a dashed separator under
// the header block.
struct DRenderOptions
{
    char        m_delimiter;       // the cell delimiter
    char        m_pad;             // the padding character
    char        m_separator_fill;  // the header/body separator's fill
    bool        m_emit_separator;  // write a separator when headers are present
    std::size_t m_min_width;       // the least width any column may render at

    //   The characters come from cfg_table.h, not from a literal here: render
    // and parse must agree on them or the round trip cannot close, so they are
    // configured ONCE and read by both.
    DRenderOptions()
        : m_delimiter(D_INTERNAL_TABLE_DELIMITER),
          m_pad(D_INTERNAL_TABLE_PAD),
          m_separator_fill(D_INTERNAL_TABLE_SEPARATOR_FILL),
          m_emit_separator(true),
          m_min_width(1)
    {}
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_MODEL_OPTIONS_HPP

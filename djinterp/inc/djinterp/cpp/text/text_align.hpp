/*******************************************************************************
* djinterp [text]                                                 text_align.hpp
*
* Text alignment definition, used for any text justification or alignment
* purpose.
*
* HOW TO USE
* ----------
*   Name an alignment as DTextAlignment::left, center, right or justify,
* wherever a renderer takes one.
*
* OPTIONS
* -------
*   The alignment, a value at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/text_align.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef  DJINTERP_TEXT_ALIGN_HPP
#define  DJINTERP_TEXT_ALIGN_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../djinterp.hpp"  // framework root
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP

// DTextAlignment
//   enum: horizontal text alignment for a column, cell, label, or flow of
// wrapped lines. `justify` spreads inter-word space so both edges align and
// is meaningful only for multi-line, wrapped content (e.g. PDF paragraphs);
// single lines treat it as `left`.
enum class DTextAlignment : re_std::uint8_t
{
    left,
    center,
    right,
    justify
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_ALIGN_HPP

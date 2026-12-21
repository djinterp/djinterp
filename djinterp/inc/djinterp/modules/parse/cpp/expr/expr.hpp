/*******************************************************************************
* djinterp [parse.expr]                                                 expr.hpp
*
* Expression core v2's C++ face (design section 13): the umbrella. One
* include for the whole face, `djinterp::parse::expr`: the term and its
* nodes, the signature and mixfix descriptors, parsing and its results,
* folds and walks, rendering and the default scanner. The bridge to v1's
* term is bridge.hpp, from C++11, included on its own.
*   The face is C++98, strict, up to C++26; it links against the C core
* (modules/parse/c/expr/, with diagnostic.c and storage.c).
*
* HOW TO USE
* ----------
*   Include it for the whole face: DSignature to define a language, parse() for
* a DResult, fold() and walk(), render(). bridge.hpp, v1's term, is included
* on its own.
*
* OPTIONS
* -------
*   DOptions for a parse, DScanConfig for the scanner, DRenderOptions for a
* render.
*
* CONFIGURATION
* -------------
*   Compiles at C++98 and later, over the C core, so the C core's knobs apply
* (cfg_parse.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/expr/expr.hpp
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_PARSE_EXPR_HPP
#define DJINTERP_PARSE_EXPR_HPP 1

// djinterp
#include "./term.hpp"       // DTerm, DNodeView
#include "./signature.hpp"  // DSignature, DMixfix
#include "./parse.hpp"      // parse, DResult, DOptions, DDiagnostic
#include "./fold.hpp"       // fold, walk
#include "./render.hpp"     // render, render_to, DRenderOptions
#include "./scan.hpp"       // DScanner, DScanConfig


#endif  // DJINTERP_PARSE_EXPR_HPP

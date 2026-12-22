/*******************************************************************************
* djinterp [parse.expr]                                         render_options.h
*
* Expression core v2: the renderer's options.
*   How d_parse_expr_render and d_parse_expr_render_buffer write a term
* (dj_parse_expr_render_options): the atom writer for the leaves, through the
* write function it is given, the source text the leaves point into, the
* spelling of a hole, and the render flags.
*
* HOW TO USE
* ----------
*   Zero a dj_parse_expr_render_options, set what differs, and pass it to a
* renderer (render.h, which includes this header), or pass NULL for the
* defaults:
*         struct dj_parse_expr_render_options options;
*         memset(&options, 0, sizeof(options));
*         options.flags = D_PARSE_EXPR_RENDER_COMPACT;
*
* OPTIONS
* -------
*   dj_parse_expr_render_options: the atom writer and its context, the source
* text, the spelling of a hole ("?" where NULL), and the flags,
* D_PARSE_EXPR_RENDER_KEEP_GROUPS and D_PARSE_EXPR_RENDER_COMPACT.
*
* CONFIGURATION
* -------------
*   Built only with D_CFG_PARSE_EXPR_RENDER on (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/expr/render_options.h
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Writers
         1.  dj_parse_expr_write_fn
         2.  dj_parse_expr_atom_fn
    2.  Settings
         1.  Render flags
         2.  dj_parse_expr_render_options
*/

#ifndef DJINTERP_C_PARSE_EXPR_RENDER_OPTIONS_H
#define DJINTERP_C_PARSE_EXPR_RENDER_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_EXPR_RENDER
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t

#if (D_INTERNAL_PARSE_EXPR_RENDER == 1)


// forward declarations
struct dj_parse_expr_term;


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Writers
//------------------------------------------------------------------------------
// 1.1.1
// dj_parse_expr_write_fn
//   type: where text goes: writes `_length` bytes and returns how many it
// wrote; fewer is a failure, and stops the render.
typedef size_t (*dj_parse_expr_write_fn)(void*       _ctx,
                                         const char* _bytes,
                                         size_t      _length);

// 1.1.2
// dj_parse_expr_atom_fn
//   type: writes a leaf, through the write function it is given. Returns true,
// or false on a failure, which stops the render.
typedef bool (*dj_parse_expr_atom_fn)(
                 void*                            _ctx,
                 const struct dj_parse_expr_term* _term,
                 uint32_t                         _node,
                 dj_parse_expr_write_fn           _write,
                 void*                            _write_ctx);

// 1.2    Settings
//------------------------------------------------------------------------------
// 1.2.1
// Render flags
//   constant: KEEP_GROUPS writes the author's brackets where a node was
// written in a group, needed or not; COMPACT writes symbol operators without
// spaces around them (a word operator is always spaced).
// D_PARSE_EXPR_RENDER_KEEP_GROUPS
//   constant: a node written in a group is rendered in its brackets.
#define D_PARSE_EXPR_RENDER_KEEP_GROUPS 0x01u
// D_PARSE_EXPR_RENDER_COMPACT
//   constant: the rendering leaves out the spaces around operators.
#define D_PARSE_EXPR_RENDER_COMPACT     0x02u

// 1.2.2
// dj_parse_expr_render_options
//   struct: how to render. `atom` writes a leaf; without one, a leaf is its
// span's text where `text` is given and holds the span, nothing for an empty
// span, and its value in decimal otherwise.
// `hole` is what a hole is written as, "?" where NULL.
struct dj_parse_expr_render_options
{
    dj_parse_expr_atom_fn atom;
    void*                 atom_ctx;
    const char*           text;
    size_t                text_length;
    const char*           hole;
    uint32_t              flags;
};

#endif  // D_INTERNAL_PARSE_EXPR_RENDER


#endif  // DJINTERP_C_PARSE_EXPR_RENDER_OPTIONS_H

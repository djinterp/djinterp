/*******************************************************************************
* djinterp [parsegen]                                              glr_options.h
*
* The GLR parse's options: what a parse may be given.
*   A dj_parsegen_parse_options carries the reduce hook, called at each
* reduction with the production, its children's values and the span, and its
* context; the size of a node's value; and caps on the stack nodes, forest
* nodes and empty values a parse may make. A zeroed struct, or a NULL one,
* parses with no hook and the default caps. glr.h, which includes this
* header, and abnf.h's readers take it.
*
* HOW TO USE
* ----------
*   Zero a dj_parsegen_parse_options, set the hook and what differs, and pass
* it to a parse:
*         struct dj_parsegen_parse_options options;
*         memset(&options, 0, sizeof(options));
*         options.value_size = 8u;
*         options.reduce     = my_reduce;
*
* OPTIONS
* -------
*   dj_parsegen_parse_options: value_size (0 with no hook, at least 8 with
* one), max_stack_nodes, max_forest_nodes, max_empty_values (0 for the
* default), and the reduce hook and its context.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_PARSE_DEFAULT_NODES, D_PARSEGEN_PARSE_DEFAULT_FOREST and
* D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES are the caps a zero selects, each
* overridable before this header is included. The header declares only where
* the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/glr_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PARSE'S OPTIONS
    -------------------
    1.  The reduce hook
         1.  dj_parsegen_reduce_fn
    2.  dj_parsegen_parse_options
         1.  dj_parsegen_parse_options
         2.  Default caps
              1.  D_PARSEGEN_PARSE_DEFAULT_NODES
              2.  D_PARSEGEN_PARSE_DEFAULT_FOREST
              3.  D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES
*/

#ifndef DJINTERP_C_PARSEGEN_GLR_OPTIONS_H
#define DJINTERP_C_PARSEGEN_GLR_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE PARSE'S OPTIONS
//==============================================================================

// 1.1    The reduce hook
//------------------------------------------------------------------------------
// 1.1.1
// dj_parsegen_reduce_fn
//   type: called at each reduction: the production, its handle,
// its children's values in order, and the span; writes the new node's value
// and a cost. Returns 1 to accept the reduction, 0 to reject it. An empty
// derivation's span is D_PARSEGEN_NO_POSITION at both ends. The same
// arguments must give the same answer: a reduction found on several stacks at
// once may be offered once, and the answer then stands for each.
typedef int (*dj_parsegen_reduce_fn)(void*              _ctx,
                                     uint32_t           _production,
                                     uint32_t           _handle,
                                     const void* const* _children,
                                     uint32_t           _count,
                                     uint32_t           _start,
                                     uint32_t           _end,
                                     void*              _value,
                                     uint64_t*          _cost);

// 1.2    dj_parsegen_parse_options
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_parse_options
//   struct: what a parse may be given; a zeroed struct parses with no hook
// and the default caps. `value_size` is 0 with no hook, at least 8 with one.
// Each cap is a parameter; the arena's own max_bytes caps bytes.
struct dj_parsegen_parse_options
{
    uint32_t              value_size;
    uint32_t              max_stack_nodes;
    uint32_t              max_forest_nodes;
    uint32_t              max_empty_values;
    dj_parsegen_reduce_fn reduce;
    void*                 reduce_ctx;
};

// 1.2.2
// Default caps
//   constant: the caps a zero selects, each overridable before this header is
// included.

// 1.2.2.1
// D_PARSEGEN_PARSE_DEFAULT_NODES
//   constant: the most stack nodes a parse may make.
#ifndef D_PARSEGEN_PARSE_DEFAULT_NODES
#   define D_PARSEGEN_PARSE_DEFAULT_NODES       4000000u
#endif  // D_PARSEGEN_PARSE_DEFAULT_NODES

// 1.2.2.2
// D_PARSEGEN_PARSE_DEFAULT_FOREST
//   constant: the most forest nodes and families a parse may make, together.
#ifndef D_PARSEGEN_PARSE_DEFAULT_FOREST
#   define D_PARSEGEN_PARSE_DEFAULT_FOREST      8000000u
#endif  // D_PARSEGEN_PARSE_DEFAULT_FOREST

// 1.2.2.3
// D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES
//   constant: the most values one symbol's empty derivation may take.
#ifndef D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES
#   define D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES 64u
#endif  // D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES

#endif  // INT64_MAX


#endif  // DJINTERP_C_PARSEGEN_GLR_OPTIONS_H

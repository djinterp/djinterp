/*******************************************************************************
* djinterp [parsegen]                                              glr_options.h
*
* The GLR parse's options: what a parse may be given.
*   A dj_parsegen_parse_options carries the reduce hook, called at each
* reduction with the production, its children's values and the span, and its
* context; the size of a node's value; caps on the stack nodes, forest
* nodes, empty values and partial reductions a parse may make; and the
* binarize slider. A zeroed struct, or a NULL one, parses with no hook, the
* default caps and the build's slider. glr.h, which includes this header,
* and abnf.h's readers take it.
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
* default), the reduce hook and its context, flags, binarize_from (0 for the
* build's default) and max_partials (0 for the default). The value an option
* of 0 stands for is the settings in force as the parse starts
* (dj_parsegen_parse_settings): the row of the djin parsegen, where
* d_parsegen_register has installed its reader (settings.h), and the knob
* otherwise.
*   binarize_from is the shortest production the parse walks an edge at a
* time, keeping its families in twos through intermediate nodes
* (D_PARSEGEN_FOREST_INTERMEDIATE, glr.h): D_PARSEGEN_BINARIZE_ALL (3) makes
* the parse cubic on any grammar, D_PARSEGEN_BINARIZE_NEVER keeps every
* production whole, and any number between binarizes the productions that
* long or longer. D_PARSEGEN_BINARIZE_AUTO is all where the tables have a
* conflict and never where they have none. The setting changes the forest's
* form and the parse's cost, never the derivations under its top. A hooked
* parse is binarized too: its intermediate nodes are keyed by the values of
* the symbols they stand for, and its hook is offered each production's whole
* run of values once at a position.
*   Each cap takes 1 to 4,294,967,295. One set below a
* D_PARSEGEN_PARSE_EXTREME_FACTOR-th of its stock value may stop ordinary
* inputs, and one set above that many times it may exhaust memory before it
* stops anything; the parse runs as asked and warns of each such cap, set by
* an option or a row, in its sink, as it does of a value size above
* D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME, unless the flags hold
* D_PARSEGEN_PARSE_QUIET or the row glr_warnings is off.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_PARSE_DEFAULT_NODES, D_PARSEGEN_PARSE_DEFAULT_FOREST and
* D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES and D_PARSEGEN_PARSE_DEFAULT_PARTIALS
* are the caps a zero selects, each overridable before this header is
* included, from 1 to 4,294,967,295; 0 stops the build with an error that
* names it. A default set outside the
* band around its stock value is said at build time, by #pragma message,
* unless D_CFG_PARSEGEN_GLR_WARN is 0 (cfg_parsegen.h).
* D_PARSEGEN_PARSE_EXTREME_FACTOR, 64 unless overridden and at least 2, sets
* the band at build time and at run time. The slider's default is
* D_CFG_PARSEGEN_GLR_BINARIZE_FROM, and D_CFG_PARSEGEN_GLR_BINARIZED compiles
* the binarized walk (cfg_parsegen.h). The header declares only where the
* build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/glr_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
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
              4.  D_PARSEGEN_PARSE_DEFAULT_PARTIALS
         3.  Flags
              1.  D_PARSEGEN_PARSE_QUIET
    3.  The settings an option of 0 stands for
         1.  dj_parsegen_parse_settings
         2.  dj_parsegen_parse_settings_fn
2.  EXTREME VALUES
    --------------
    1.  Stock values
         1.  D_PARSEGEN_PARSE_STOCK_NODES
         2.  D_PARSEGEN_PARSE_STOCK_FOREST
         3.  D_PARSEGEN_PARSE_STOCK_EMPTY_VALUES
         4.  D_PARSEGEN_PARSE_STOCK_PARTIALS
    2.  The band
         1.  D_PARSEGEN_PARSE_EXTREME_FACTOR
         2.  D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME
    3.  Validation
    4.  Build-time messages
         1.  D_INTERNAL_PARSEGEN_EXTREME
*/

#ifndef DJINTERP_C_PARSEGEN_GLR_OPTIONS_H
#define DJINTERP_C_PARSEGEN_GLR_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"            // framework root
#include "../config/c/cfg_parsegen.h"       // D_INTERNAL_PARSEGEN_GLR_*, the
                                            // slider's names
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
// Each cap is a parameter; the arena's own max_bytes caps bytes. `flags`
// holds D_PARSEGEN_PARSE_* flags, 0 for none. `binarize_from` is the binarize
// slider for this parse, 1 to 4,294,967,295 or a D_PARSEGEN_BINARIZE_* name,
// 0 for the build's default; `max_partials` caps the partial reductions one
// position may hold, 0 for the default.
struct dj_parsegen_parse_options
{
    uint32_t              value_size;
    uint32_t              max_stack_nodes;
    uint32_t              max_forest_nodes;
    uint32_t              max_empty_values;
    dj_parsegen_reduce_fn reduce;
    void*                 reduce_ctx;
    uint32_t              flags;
    uint32_t              binarize_from;
    uint32_t              max_partials;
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

// 1.2.2.4
// D_PARSEGEN_PARSE_DEFAULT_PARTIALS
//   constant: the most partial reductions one position of a binarized parse
// may hold: a stack node, a production and the symbols still to cross.
#ifndef D_PARSEGEN_PARSE_DEFAULT_PARTIALS
#   define D_PARSEGEN_PARSE_DEFAULT_PARTIALS    4000000u
#endif  // D_PARSEGEN_PARSE_DEFAULT_PARTIALS

// 1.2.3
// Flags
//   constant: what `flags` may hold.

// 1.2.3.1
// D_PARSEGEN_PARSE_QUIET
//   constant: the parse warns of no cap, and no value size, far from its stock
// value; it runs as asked either way.
#define D_PARSEGEN_PARSE_QUIET                  0x00000001u

// 1.3    The settings an option of 0 stands for
//------------------------------------------------------------------------------
// 1.3.1
// dj_parsegen_parse_settings
//   struct: what an option of 0 stands for when a parse starts: the binarize
// slider, the four caps, each valid as an option's, and whether the parse
// warns of an extreme cap (1) or not (0). The knobs give them, unless a
// reader is installed (glr.h, d_parsegen_parse_settings_from).
struct dj_parsegen_parse_settings
{
    uint32_t binarize_from;
    uint32_t max_stack_nodes;
    uint32_t max_forest_nodes;
    uint32_t max_empty_values;
    uint32_t max_partials;
    uint32_t warnings;
};

// 1.3.2
// dj_parsegen_parse_settings_fn
//   type: a reader of the settings in force, which d_parsegen_register
// installs (settings.h); it is given the knobs' values and changes those its
// rows hold.
typedef void (*dj_parsegen_parse_settings_fn)(
    struct dj_parsegen_parse_settings* _settings);


//==============================================================================
// 2.  EXTREME VALUES
//==============================================================================

// 2.1    Stock values
//------------------------------------------------------------------------------
//   The caps' defaults as the library ships them, which the band is measured
// from, wherever a build has moved its defaults.

// 2.1.1
// D_PARSEGEN_PARSE_STOCK_NODES
//   constant: the stock cap on stack nodes.
#define D_PARSEGEN_PARSE_STOCK_NODES            4000000u

// 2.1.2
// D_PARSEGEN_PARSE_STOCK_FOREST
//   constant: the stock cap on forest nodes and families.
#define D_PARSEGEN_PARSE_STOCK_FOREST           8000000u

// 2.1.3
// D_PARSEGEN_PARSE_STOCK_EMPTY_VALUES
//   constant: the stock cap on one symbol's empty values.
#define D_PARSEGEN_PARSE_STOCK_EMPTY_VALUES     64u

// 2.1.4
// D_PARSEGEN_PARSE_STOCK_PARTIALS
//   constant: the stock cap on one position's partial reductions.
#define D_PARSEGEN_PARSE_STOCK_PARTIALS         4000000u

// 2.2    The band
//------------------------------------------------------------------------------
// 2.2.1
// D_PARSEGEN_PARSE_EXTREME_FACTOR
//   constant: how far a cap may stand from its stock value, below or above,
// before it is warned of: a cap under the stock value divided by this, or over
// the stock value times it, is extreme. Overridable; at least 2.
#ifndef D_PARSEGEN_PARSE_EXTREME_FACTOR
#   define D_PARSEGEN_PARSE_EXTREME_FACTOR      64u
#endif  // D_PARSEGEN_PARSE_EXTREME_FACTOR

// 2.2.2
// D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME
//   constant: the largest value size a hooked parse is not warned of, in bytes.
// Overridable.
#ifndef D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME
#   define D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME  4096u
#endif  // D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME

// 2.3    Validation
//------------------------------------------------------------------------------
#if (D_PARSEGEN_PARSE_DEFAULT_NODES < 1u)
#   error "D_PARSEGEN_PARSE_DEFAULT_NODES must be 1 to 4294967295"
#endif
#if (D_PARSEGEN_PARSE_DEFAULT_FOREST < 1u)
#   error "D_PARSEGEN_PARSE_DEFAULT_FOREST must be 1 to 4294967295"
#endif
#if (D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES < 1u)
#   error "D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES must be 1 to 4294967295"
#endif
#if (D_PARSEGEN_PARSE_DEFAULT_PARTIALS < 1u)
#   error "D_PARSEGEN_PARSE_DEFAULT_PARTIALS must be 1 to 4294967295"
#endif
#if (D_PARSEGEN_PARSE_EXTREME_FACTOR < 2u)
#   error "D_PARSEGEN_PARSE_EXTREME_FACTOR must be at least 2"
#endif

// 2.4    Build-time messages
//------------------------------------------------------------------------------
//   A default outside its band is said once for each unit that includes this
// header, unless D_CFG_PARSEGEN_GLR_WARN is 0. It is a #pragma message, which
// GCC, Clang and MSVC print without failing a build that treats warnings as
// errors; the build goes on with the default as set.

// 2.4.1
// D_INTERNAL_PARSEGEN_EXTREME
//   macro: whether a cap's value _value stands outside the band around its
// stock value _stock, for #if alone; the parse measures in 64 bits.
#define D_INTERNAL_PARSEGEN_EXTREME(_value,                                    \
                                    _stock)                                    \
    ( ((_value) < ((_stock) / D_PARSEGEN_PARSE_EXTREME_FACTOR))  ||            \
      ((_value) > ((_stock) * D_PARSEGEN_PARSE_EXTREME_FACTOR)) )

#if ( (D_INTERNAL_PARSEGEN_GLR_WARN == 1)  &&                                  \
      (D_INTERNAL_PARSEGEN_EXTREME(D_PARSEGEN_PARSE_DEFAULT_NODES,             \
                                   D_PARSEGEN_PARSE_STOCK_NODES)) )
#   pragma message("djinterp: extreme D_PARSEGEN_PARSE_DEFAULT_NODES")
#endif

#if ( (D_INTERNAL_PARSEGEN_GLR_WARN == 1)  &&                                  \
      (D_INTERNAL_PARSEGEN_EXTREME(D_PARSEGEN_PARSE_DEFAULT_FOREST,            \
                                   D_PARSEGEN_PARSE_STOCK_FOREST)) )
#   pragma message("djinterp: extreme D_PARSEGEN_PARSE_DEFAULT_FOREST")
#endif

#if ( (D_INTERNAL_PARSEGEN_GLR_WARN == 1)  &&                                  \
      (D_INTERNAL_PARSEGEN_EXTREME(D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES,      \
                                   D_PARSEGEN_PARSE_STOCK_EMPTY_VALUES)) )
#   pragma message("djinterp: extreme D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES")
#endif

#if ( (D_INTERNAL_PARSEGEN_GLR_WARN == 1)  &&                                  \
      (D_INTERNAL_PARSEGEN_EXTREME(D_PARSEGEN_PARSE_DEFAULT_PARTIALS,          \
                                   D_PARSEGEN_PARSE_STOCK_PARTIALS)) )
#   pragma message("djinterp: extreme D_PARSEGEN_PARSE_DEFAULT_PARTIALS")
#endif

#endif  // INT64_MAX


#endif  // DJINTERP_C_PARSEGEN_GLR_OPTIONS_H

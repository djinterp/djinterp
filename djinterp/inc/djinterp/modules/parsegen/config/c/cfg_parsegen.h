/*******************************************************************************
* djinterp [parsegen]                                             cfg_parsegen.h
*
* Configuration for the parser-generator subsystem.
*   Owns the knobs parsegen's own containers read. They are separate from
* parse's because a build may want a growable grammar over a fixed-storage
* parse substrate, or the reverse.
*
*   Note the dependency the derived values encode: a grammar and a program both
* carry an operand pool, so neither can be heap-backed unless the pool is. That
* conjunction is resolved here, once, rather than re-derived in each module -
* which is what the localization rule is for.
*
* targets:  parsegen/c/grammar.h  -> D_INTERNAL_PARSEGEN_GRAMMAR_HEAP /
*                                  D_PARSEGEN_GRAMMAR_DEFAULT_NODES /
*                                  D_PARSEGEN_GRAMMAR_DEFAULT_RULES
*           parsegen/c/registry.h -> D_INTERNAL_PARSEGEN_REGISTRY_HEAP
*           parsegen/c/glr_options.h -> D_INTERNAL_PARSEGEN_GLR_WARN /
*                                  D_INTERNAL_PARSEGEN_GLR_BINARIZED /
*                                  D_INTERNAL_PARSEGEN_GLR_BINARIZE_FROM
*           parsegen/c/settings.h -> D_INTERNAL_PARSEGEN_SETTINGS
* requires: cfg_common.h; parse/cfg_parse.h (the pool and heap gates these
*           derive from)
*
* HOW TO USE
* ----------
*   Define a knob before including any parsegen header, on the compiler's
* command line or in a project's configuration, to change what parsegen
* builds or how it sizes. Leave it undefined for its default.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. These are compile-time
* knobs.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSEGEN_ALL sets every gate left unset. Each knob is validated here,
* and a value out of range stops the build with an error that names it.
* D_CFG_PARSEGEN_GLR_WARN decides whether a parse default set far from its
* stock value says so at build time (glr_options.h).
*   D_CFG_PARSEGEN_GLR_BINARIZED compiles the GLR parse's binarized walk and
* forest, and D_CFG_PARSEGEN_GLR_BINARIZE_FROM is the default of its slider:
* the shortest production a parse binarizes, from D_PARSEGEN_BINARIZE_ALL (3)
* to D_PARSEGEN_BINARIZE_NEVER, the default, with D_PARSEGEN_BINARIZE_AUTO
* between. A parse's options set it for one parse (glr_options.h).
*   D_CFG_PARSEGEN_SETTINGS compiles parsegen's settings group, the djin
* `parsegen` (settings.h), whose rows an option of 0 reads once
* d_parsegen_register has run.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/config/c/cfg_parsegen.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FEATURE GATES
    -------------
    1.  Aggregate
         1.  D_CFG_PARSEGEN_ALL
    2.  Allocation
         1.  D_CFG_PARSEGEN_GRAMMAR_HEAP
         2.  D_CFG_PARSEGEN_REGISTRY_HEAP
    3.  Messages
         1.  D_CFG_PARSEGEN_GLR_WARN
    4.  The GLR parse
         1.  The slider's names
              1.  D_PARSEGEN_BINARIZE_ALL
              2.  D_PARSEGEN_BINARIZE_AUTO
              3.  D_PARSEGEN_BINARIZE_NEVER
         2.  D_CFG_PARSEGEN_GLR_BINARIZED
         3.  D_CFG_PARSEGEN_GLR_BINARIZE_FROM
         4.  D_CFG_PARSEGEN_SETTINGS
    5.  Validation
2.  SIZING CONSTANTS
    ----------------
    1.  Grammar
         1.  D_PARSEGEN_GRAMMAR_DEFAULT_NODES
         2.  D_PARSEGEN_GRAMMAR_DEFAULT_RULES
3.  DERIVED VALUES
    --------------
    1.  Effective gates
         1.  D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
         2.  D_INTERNAL_PARSEGEN_REGISTRY_HEAP
         3.  D_INTERNAL_PARSEGEN_GLR_WARN
         4.  D_INTERNAL_PARSEGEN_GLR_BINARIZED
         5.  D_INTERNAL_PARSEGEN_SETTINGS
    2.  Effective values
         1.  D_INTERNAL_PARSEGEN_GLR_BINARIZE_FROM
*/

#ifndef DJINTERP_CONFIG_C_PARSEGEN_CFG_PARSEGEN_H
#define DJINTERP_CONFIG_C_PARSEGEN_CFG_PARSEGEN_H 1

// djinterp
#include "../../../../config/cfg_common.h"      // the root: helpers, overrides
#include "../../../parse/config/c/cfg_parse.h"  // the gates these derive from


//==============================================================================
// 1.  FEATURE GATES
//==============================================================================

// 1.1    Aggregate
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_PARSEGEN_ALL
//   brief: optional aggregate for this subsystem's boolean gates. NOT
// defaulted - its absence is meaningful.

// 1.2    Allocation
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_PARSEGEN_GRAMMAR_HEAP
//   brief: 1 compiles the heap-backed grammar, whose node arena, rule table,
// and operand pool grow as a frontend reads; 0 leaves only caller-supplied
// fixed storage. Default 1.
#ifndef D_CFG_PARSEGEN_GRAMMAR_HEAP
#   if defined(D_CFG_PARSEGEN_ALL)
#       define D_CFG_PARSEGEN_GRAMMAR_HEAP      D_CFG_PARSEGEN_ALL
#   else
#       define D_CFG_PARSEGEN_GRAMMAR_HEAP      1
#   endif
#endif  // D_CFG_PARSEGEN_GRAMMAR_HEAP

// 1.2.2
// D_CFG_PARSEGEN_REGISTRY_HEAP
//   brief: 1 compiles the heap-backed stage registry; 0 leaves only
// caller-supplied fixed storage, which is the usual shape anyway since a build
// normally links in exactly the stages it wants. Default 1.
#ifndef D_CFG_PARSEGEN_REGISTRY_HEAP
#   if defined(D_CFG_PARSEGEN_ALL)
#       define D_CFG_PARSEGEN_REGISTRY_HEAP     D_CFG_PARSEGEN_ALL
#   else
#       define D_CFG_PARSEGEN_REGISTRY_HEAP     1
#   endif
#endif  // D_CFG_PARSEGEN_REGISTRY_HEAP

// 1.3    Messages
//------------------------------------------------------------------------------
// 1.3.1
// D_CFG_PARSEGEN_GLR_WARN
//   brief: 1 has a build whose parse default is set far from its stock value
// say so, by #pragma message, which GCC, Clang and MSVC print without failing
// a build that treats warnings as errors; 0 is a build that has decided.
// Default 1. A run-time cap far from its stock value is warned of in the
// parse's sink whatever this says (glr_options.h).
#ifndef D_CFG_PARSEGEN_GLR_WARN
#   if defined(D_CFG_PARSEGEN_ALL)
#       define D_CFG_PARSEGEN_GLR_WARN          D_CFG_PARSEGEN_ALL
#   else
#       define D_CFG_PARSEGEN_GLR_WARN          1
#   endif
#endif  // D_CFG_PARSEGEN_GLR_WARN

// 1.4    The GLR parse
//------------------------------------------------------------------------------
// 1.4.1
// The slider's names
//   constant: the names of values of the binarize slider, the shortest
// production a GLR parse walks an edge at a time and keeps in families of two
// (glr_options.h). Any value from 1 to 4,294,967,295 may be given; 1 and 2
// read as 3, since a production of one or two symbols has nothing to
// binarize. Each end is a forest the parser is made for, so neither is
// warned of.

// 1.4.1.1
// D_PARSEGEN_BINARIZE_ALL
//   constant: every production of three symbols or more is binarized: the
// parse's work and its forest grow at worst as the cube of the input.
#define D_PARSEGEN_BINARIZE_ALL         3u

// 1.4.1.2
// D_PARSEGEN_BINARIZE_AUTO
//   constant: all, where the tables have a conflict and a production of three
// symbols or more; never otherwise, where binarizing could save no work.
#define D_PARSEGEN_BINARIZE_AUTO        4294967294u

// 1.4.1.3
// D_PARSEGEN_BINARIZE_NEVER
//   constant: every production is kept whole: the forest's families hold all
// of their production's children, as before the slider.
#define D_PARSEGEN_BINARIZE_NEVER       4294967295u

// 1.4.2
// D_CFG_PARSEGEN_GLR_BINARIZED
//   brief: 1 compiles the GLR parse's binarized walk and its intermediate
// nodes; 0 leaves the parser that keeps every production whole, smaller, and
// a parse asked to binarize is then kept whole, with a warning in its sink:
// the derivations are the same. Default 1.
#ifndef D_CFG_PARSEGEN_GLR_BINARIZED
#   if defined(D_CFG_PARSEGEN_ALL)
#       define D_CFG_PARSEGEN_GLR_BINARIZED     D_CFG_PARSEGEN_ALL
#   else
#       define D_CFG_PARSEGEN_GLR_BINARIZED     1
#   endif
#endif  // D_CFG_PARSEGEN_GLR_BINARIZED

// 1.4.3
// D_CFG_PARSEGEN_GLR_BINARIZE_FROM
//   brief: the binarize slider's default, which a parse whose options leave
// it 0 runs with: 1 to 4,294,967,295, or one of the names above. Default
// D_PARSEGEN_BINARIZE_NEVER, the forest there was before the slider, until
// desc's reader reads a binarized forest as the ABNF reader does. 0 stops
// the build with an error, as it is the options' "unset"; so does a value
// other than never where D_CFG_PARSEGEN_GLR_BINARIZED is 0.
#ifndef D_CFG_PARSEGEN_GLR_BINARIZE_FROM
#   define D_CFG_PARSEGEN_GLR_BINARIZE_FROM     D_PARSEGEN_BINARIZE_NEVER
#endif  // D_CFG_PARSEGEN_GLR_BINARIZE_FROM

// 1.4.4
// D_CFG_PARSEGEN_SETTINGS
//   brief: 1 compiles parsegen's settings group, the djin `parsegen`
// (settings.h): the rows `glr_binarize_from`, the four caps and
// `glr_warnings`, which a parse's option of 0 then reads once
// d_parsegen_register has run; 0 leaves an option of 0 meaning its knob.
// Default 1.
#ifndef D_CFG_PARSEGEN_SETTINGS
#   if defined(D_CFG_PARSEGEN_ALL)
#       define D_CFG_PARSEGEN_SETTINGS          D_CFG_PARSEGEN_ALL
#   else
#       define D_CFG_PARSEGEN_SETTINGS          1
#   endif
#endif  // D_CFG_PARSEGEN_SETTINGS

// 1.5    Validation
//------------------------------------------------------------------------------
#if !D_CFG_IS_BOOL(D_CFG_PARSEGEN_GRAMMAR_HEAP)
#   error "D_CFG_PARSEGEN_GRAMMAR_HEAP must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_PARSEGEN_REGISTRY_HEAP)
#   error "D_CFG_PARSEGEN_REGISTRY_HEAP must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_PARSEGEN_GLR_WARN)
#   error "D_CFG_PARSEGEN_GLR_WARN must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_PARSEGEN_GLR_BINARIZED)
#   error "D_CFG_PARSEGEN_GLR_BINARIZED must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_PARSEGEN_SETTINGS)
#   error "D_CFG_PARSEGEN_SETTINGS must be 0 or 1"
#endif
#if ( (D_CFG_PARSEGEN_GLR_BINARIZE_FROM < 1u) ||                               \
      (D_CFG_PARSEGEN_GLR_BINARIZE_FROM > 4294967295u) )
#   error "D_CFG_PARSEGEN_GLR_BINARIZE_FROM must be 1 to 4294967295"
#endif
#if ( (!D_CFG_IS_ON(D_CFG_PARSEGEN_GLR_BINARIZED)) &&                          \
      (D_CFG_PARSEGEN_GLR_BINARIZE_FROM != D_PARSEGEN_BINARIZE_NEVER) )
#   error "D_CFG_PARSEGEN_GLR_BINARIZE_FROM must be never without BINARIZED"
#endif


//==============================================================================
// 2.  SIZING CONSTANTS
//==============================================================================

// 2.1    Grammar
//------------------------------------------------------------------------------
// 2.1.1
// D_PARSEGEN_GRAMMAR_DEFAULT_NODES
//   brief: expression nodes a heap-backed grammar reserves when the caller
// does not say. Grows on demand; this only sets where it starts.
#ifndef D_PARSEGEN_GRAMMAR_DEFAULT_NODES
#   define D_PARSEGEN_GRAMMAR_DEFAULT_NODES     64
#endif  // D_PARSEGEN_GRAMMAR_DEFAULT_NODES

// 2.1.2
// D_PARSEGEN_GRAMMAR_DEFAULT_RULES
//   brief: rules a heap-backed grammar reserves room for by default.
#ifndef D_PARSEGEN_GRAMMAR_DEFAULT_RULES
#   define D_PARSEGEN_GRAMMAR_DEFAULT_RULES     16
#endif  // D_PARSEGEN_GRAMMAR_DEFAULT_RULES


//==============================================================================
// 3.  DERIVED VALUES
//==============================================================================

// 3.1    Effective gates
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
//   brief: 1 when a grammar may allocate. A grammar carries an operand pool,
// so this requires the pool's own gate as well as its own - the conjunction
// that would otherwise be re-derived, wrongly, in grammar.c.
#if ( D_CFG_IS_ON(D_CFG_PARSEGEN_GRAMMAR_HEAP) &&                             \
      (D_INTERNAL_PARSE_POOL_HEAP == 1) )
#   define D_INTERNAL_PARSEGEN_GRAMMAR_HEAP     1
#else
#   define D_INTERNAL_PARSEGEN_GRAMMAR_HEAP     0
#endif

// 3.1.2
// D_INTERNAL_PARSEGEN_REGISTRY_HEAP
//   brief: 1 when the stage registry may allocate. It carries no pool, so it
// needs only the general heap gate.
#if ( D_CFG_IS_ON(D_CFG_PARSEGEN_REGISTRY_HEAP) &&                            \
      (D_INTERNAL_PARSE_HEAP == 1) )
#   define D_INTERNAL_PARSEGEN_REGISTRY_HEAP    1
#else
#   define D_INTERNAL_PARSEGEN_REGISTRY_HEAP    0
#endif

// 3.1.3
// D_INTERNAL_PARSEGEN_GLR_WARN
//   brief: 1 when a parse default far from its stock value is to be said at
// build time.
#if D_CFG_IS_ON(D_CFG_PARSEGEN_GLR_WARN)
#   define D_INTERNAL_PARSEGEN_GLR_WARN         1
#else
#   define D_INTERNAL_PARSEGEN_GLR_WARN         0
#endif

// 3.1.4
// D_INTERNAL_PARSEGEN_GLR_BINARIZED
//   brief: 1 when the GLR parse's binarized walk is compiled.
#if D_CFG_IS_ON(D_CFG_PARSEGEN_GLR_BINARIZED)
#   define D_INTERNAL_PARSEGEN_GLR_BINARIZED    1
#else
#   define D_INTERNAL_PARSEGEN_GLR_BINARIZED    0
#endif

// 3.1.5
// D_INTERNAL_PARSEGEN_SETTINGS
//   brief: 1 when parsegen's settings group is compiled; read by settings.h
// and settings.c.
#if D_CFG_IS_ON(D_CFG_PARSEGEN_SETTINGS)
#   define D_INTERNAL_PARSEGEN_SETTINGS         1
#else
#   define D_INTERNAL_PARSEGEN_SETTINGS         0
#endif

// 3.2    Effective values
//------------------------------------------------------------------------------
// 3.2.1
// D_INTERNAL_PARSEGEN_GLR_BINARIZE_FROM
//   brief: the slider's default as a parse reads it.
#define D_INTERNAL_PARSEGEN_GLR_BINARIZE_FROM                                  \
    D_CFG_PARSEGEN_GLR_BINARIZE_FROM


#endif  // DJINTERP_CONFIG_C_PARSEGEN_CFG_PARSEGEN_H

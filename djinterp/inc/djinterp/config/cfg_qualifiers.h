/*******************************************************************************
* djinterp [config]                                             cfg_qualifiers.h
*
*   Build-time configuration for the djinterp storage / linkage qualifier
* layer (D_STATIC, D_INLINE, D_CONSTEXPR, D_EXTERN_C and their compounds).
* This header owns every user-overridable knob, follows the canonical testing
* flag (D_CFG_TESTING), and publishes the "effective" gates that djinterp.h /
* djinterp.hpp consume when they actually define the qualifiers.  It is
* language-agnostic (pure preprocessor) and may be included as early as
* desired; include it before the qualifier definitions in both the C and C++
* headers.
*
*   TWO CONFIGURATION MODELS
*     define-gate   D_CFG[_TESTING]_DEFINE_<Q> == 0 means "do NOT define this
*                   qualifier - the user will supply it".  Used by STATIC,
*                   INLINE and EXTERN_C, whose spelling must stay
*                   linker-correct.
*     strip         D_CFG_TESTING_STRIP_CONSTEXPR == 1 means "define D_CONSTEXPR
*                   as EMPTY in a test build" so constant-evaluated paths can be
*                   run and instrumented.  Used by CONSTEXPR only: a constant
*                   object's D_CONSTEXPR_VAR keeps constexpr.
*
*   EXTERN_C takes TWO knobs rather than one, because EXISTENCE and BEHAVIOUR
* are different questions: whether the family is defined at all
* (D_CFG_DEFINE_EXTERN_C) is separate from whether it emits `extern "C"` under
* a C++ compiler (D_CFG_EXTERN_C_LINKAGE).
*
*   All boolean knobs are strict 0/1 and are validated below with
* D_CFG_IS_BOOL, which rejects the spellings D_CFG_NORM would silently read as
* 0 (`yes`, `ON`, `2`, ...).
*
*   targets:  c/djinterp.h     -> D_INTERNAL_CFG_STATIC, _INLINE,
*                                 _CONSTEXPR, _EXTERN_C,
*                                 D_INTERNAL_QUAL_EXTERN_C_LINKAGE,
*                                 D_INTERNAL_QUAL_TESTING
*             c/djinterp_cpp.h -> D_INTERNAL_CFG_CONSTEXPR, _INLINE,
*                                 D_INTERNAL_QUAL_STRIP_CONSTEXPR,
*                                 D_CFG_TESTING_STRIP_CONSTEXPR
*   requires: cfg_common.h (D_CFG_IS_BOOL, user overrides, D_CFG_TESTING)
*
* HOW TO USE
* ----------
*   djinterp.h and djinterp.hpp include it and read its effective values; a
* unit asks the public queries, D_QUAL_TESTING_IS_ACTIVE,
* D_QUAL_CONSTEXPR_IS_STRIPPED and D_QUAL_EXTERN_C_IS_ACTIVE, which are safe
* in #if. To supply a qualifier yourself, set its D_CFG_DEFINE_ knob to 0
* before the first djinterp header.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_DEFINE_QUALIFIERS, D_CFG_DEFINE_STATIC, D_CFG_DEFINE_INLINE,
* D_CFG_DEFINE_CONSTEXPR, D_CFG_DEFINE_EXTERN_C and D_CFG_EXTERN_C_LINKAGE in
* every build; D_CFG_TESTING_DEFINE_STATIC, D_CFG_TESTING_DEFINE_INLINE and
* D_CFG_TESTING_STRIP_CONSTEXPR, with the deprecated D_TESTING_CONSTEXPR, in
* testing mode.
*
*
* path:      /inc/djinterp/config/cfg_qualifiers.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.18
*                                                            revised: 2026.12.17
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  QUALIFIER CONFIGURATION
    -----------------------
    1.  Master switch
         1.  D_CFG_DEFINE_QUALIFIERS
    2.  Per-qualifier toggles
         1.  D_CFG_DEFINE_STATIC
         2.  D_CFG_DEFINE_INLINE
         3.  D_CFG_DEFINE_CONSTEXPR
         4.  D_CFG_DEFINE_EXTERN_C
         5.  D_CFG_EXTERN_C_LINKAGE
    3.  Testing-mode toggles
         1.  D_CFG_TESTING_DEFINE_STATIC
         2.  D_CFG_TESTING_DEFINE_INLINE
         3.  D_CFG_TESTING_STRIP_CONSTEXPR
    4.  Legacy bridges
         1.  D_TESTING_CONSTEXPR
    5.  Validation
    6.  Effective values
         1.  D_INTERNAL_QUAL_TESTING
         2.  D_INTERNAL_CFG_STATIC
         3.  D_INTERNAL_CFG_INLINE
         4.  D_INTERNAL_CFG_CONSTEXPR
         5.  D_INTERNAL_QUAL_STRIP_CONSTEXPR
         6.  D_INTERNAL_CFG_EXTERN_C
         7.  D_INTERNAL_QUAL_EXTERN_C_LINKAGE
    7.  Public queries
         1.  D_QUAL_TESTING_IS_ACTIVE
         2.  D_QUAL_CONSTEXPR_IS_STRIPPED
         3.  D_QUAL_EXTERN_C_IS_ACTIVE
*/

#ifndef DJINTERP_CONFIG_CFG_QUALIFIERS_H
#define DJINTERP_CONFIG_CFG_QUALIFIERS_H 1

// djinterp
//   Root first, per the framework rule that every cfg_*.h includes it: it
// supplies D_CFG_IS_BOOL (used throughout 1.5) and, more importantly, runs the
// custom-configuration pickup BEFORE the #ifndef defaults below.  Without this
// include a cfg_custom.h setting D_CFG_DEFINE_INLINE 0 was ignored in silence,
// because the defaults here had already won.
#include "cfg_common.h"  // D_CFG_IS_BOOL, D_CFG_IS_ON, overrides, preset


//==============================================================================
// 1.  QUALIFIER CONFIGURATION
//==============================================================================
//   Every knob follows the framework convention: pre-define it before
// including this header to override; otherwise it takes the default here.
// A value of 1 enables, 0 disables.

// 1.1    Master switch
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_DEFINE_QUALIFIERS
//   brief: master enable for the ENTIRE qualifier layer.  Set 0 to suppress
// all D_STATIC / D_INLINE / D_CONSTEXPR / D_EXTERN_C (+ compound) definitions
// and take ownership externally; every per-qualifier toggle below is ANDed
// with it.
#ifndef D_CFG_DEFINE_QUALIFIERS
    #define D_CFG_DEFINE_QUALIFIERS         1
#endif  // D_CFG_DEFINE_QUALIFIERS

// 1.2    Per-qualifier toggles
//------------------------------------------------------------------------------
//   In every build mode.

// 1.2.1
// D_CFG_DEFINE_STATIC
//   brief: define D_STATIC (and feed it to the compounds).
#ifndef D_CFG_DEFINE_STATIC
    #define D_CFG_DEFINE_STATIC             1
#endif  // D_CFG_DEFINE_STATIC

// 1.2.2
// D_CFG_DEFINE_INLINE
//   brief: define D_INLINE / D_STATIC_INLINE.
#ifndef D_CFG_DEFINE_INLINE
    #define D_CFG_DEFINE_INLINE             1
#endif  // D_CFG_DEFINE_INLINE

// 1.2.3
// D_CFG_DEFINE_CONSTEXPR
//   brief: define D_CONSTEXPR and the constexpr compounds.
#ifndef D_CFG_DEFINE_CONSTEXPR
    #define D_CFG_DEFINE_CONSTEXPR          1
#endif  // D_CFG_DEFINE_CONSTEXPR

// 1.2.4
// D_CFG_DEFINE_EXTERN_C
//   brief: define the D_EXTERN_C family (D_EXTERN_C, D_EXTERN_C_BEGIN,
// D_EXTERN_C_END).  Set 0 to supply your own - same contract as
// D_CFG_DEFINE_STATIC.  Headers that need the family say so with a one-line
// #error rather than failing as a syntax cascade, so a forgotten replacement
// is one sentence, not fifty diagnostics.
#ifndef D_CFG_DEFINE_EXTERN_C
    #define D_CFG_DEFINE_EXTERN_C           1
#endif  // D_CFG_DEFINE_EXTERN_C

// 1.2.5
// D_CFG_EXTERN_C_LINKAGE
//   brief: whether the family EMITS `extern "C"` under a C++ compiler.  Under
// a C compiler the question does not arise and all three spellings expand to
// nothing regardless - which is what makes them safe to write unconditionally
// in a shared header instead of scattering #ifdef __cplusplus.
//
//   Setting this to 0 has exactly one real use: compiling djinterp's own
// sources AS C++ and wanting C++ linkage (overloads, namespacing) for them.
// It is NOT a way to consume a C-compiled archive from C++ - that combination
// cannot work, and fails loudly at link time
// (`undefined reference to 'd_file_read_all(char const*, unsigned long*)'`)
// rather than quietly:
//
//     build                    symbol the linker sees
//     C source,   C compiler   d_file_open_stream
//     C++ source, LINKAGE=1    d_file_open_stream        (links to the C
//                                                        archive)
//     C++ source, LINKAGE=0    _Z7d_fopenPKcS0_
#ifndef D_CFG_EXTERN_C_LINKAGE
    #define D_CFG_EXTERN_C_LINKAGE          1
#endif  // D_CFG_EXTERN_C_LINKAGE

// 1.3    Testing-mode toggles
//------------------------------------------------------------------------------
//   Consulted only in testing mode, D_CFG_TESTING.

// 1.3.1
// D_CFG_TESTING_DEFINE_STATIC
//   brief: define D_STATIC in a test build.  Keep 1: internal linkage is what
// prevents duplicate-symbol errors, so it is wanted in testing too.
#ifndef D_CFG_TESTING_DEFINE_STATIC
    #define D_CFG_TESTING_DEFINE_STATIC     1
#endif  // D_CFG_TESTING_DEFINE_STATIC

// 1.3.2
// D_CFG_TESTING_DEFINE_INLINE
//   brief: define D_INLINE / D_STATIC_INLINE in a test build.  Keep 1: the
// definitions stay header- and linker-safe; only the force-inline optimizer
// hint is dropped (that happens in the qualifier resolution, not here) so
// breakpoints and coverage work.
#ifndef D_CFG_TESTING_DEFINE_INLINE
    #define D_CFG_TESTING_DEFINE_INLINE     1
#endif  // D_CFG_TESTING_DEFINE_INLINE

// 1.3.3
// D_CFG_TESTING_STRIP_CONSTEXPR
//   brief: STRIP semantics - when 1, D_CONSTEXPR expands to nothing in a test
// build so otherwise constant-evaluated code can execute and be instrumented.
// A constant object (D_CONSTEXPR_VAR, D_CONSTEXPR_INLINE_VAR) keeps constexpr.
// Off by default: stripping breaks contexts that REQUIRE a constant
// expression (array bounds, template args, static_assert, ...) unless what
// they call is D_CONSTEXPR_REQ.
#ifndef D_CFG_TESTING_STRIP_CONSTEXPR
    #define D_CFG_TESTING_STRIP_CONSTEXPR   0
#endif  // D_CFG_TESTING_STRIP_CONSTEXPR

// 1.4    Legacy bridges
//------------------------------------------------------------------------------
// 1.4.1
// D_TESTING_CONSTEXPR
//   brief: DEPRECATED predecessor of D_CFG_TESTING_STRIP_CONSTEXPR.  Not
// defaulted here (its absence is meaningful).  If a project defines it to 1,
// it is honoured as an alias that forces constexpr stripping in test builds
// (see 1.6.5).  New code should use D_CFG_TESTING_STRIP_CONSTEXPR instead.

// 1.5    Validation
//------------------------------------------------------------------------------
//   Each boolean knob must be exactly 0 or 1.  D_CFG_IS_BOOL rather than the
// arithmetic `!= 0 && != 1` idiom: the arithmetic form accepts -DKNOB=yes,
// because `yes + 0` is 0, which is a legal value.  The literal probe does not.
#if !D_CFG_IS_BOOL(D_CFG_DEFINE_QUALIFIERS)
    #error "D_CFG_DEFINE_QUALIFIERS must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_DEFINE_STATIC)
    #error "D_CFG_DEFINE_STATIC must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_DEFINE_INLINE)
    #error "D_CFG_DEFINE_INLINE must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_DEFINE_CONSTEXPR)
    #error "D_CFG_DEFINE_CONSTEXPR must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_DEFINE_EXTERN_C)
    #error "D_CFG_DEFINE_EXTERN_C must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_EXTERN_C_LINKAGE)
    #error "D_CFG_EXTERN_C_LINKAGE must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_TESTING_DEFINE_STATIC)
    #error "D_CFG_TESTING_DEFINE_STATIC must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_TESTING_DEFINE_INLINE)
    #error "D_CFG_TESTING_DEFINE_INLINE must be 0 or 1"
#endif
#if !D_CFG_IS_BOOL(D_CFG_TESTING_STRIP_CONSTEXPR)
    #error "D_CFG_TESTING_STRIP_CONSTEXPR must be 0 or 1"
#endif

// 1.6    Effective values
//------------------------------------------------------------------------------
//   Internal 0/1 results consumed by djinterp.h / djinterp.hpp.  Do not
// override these directly; set the D_CFG_* knobs above instead.

// 1.6.1
// D_INTERNAL_QUAL_TESTING
//   brief: 1 in testing mode.  Follows the config layer's canonical
// D_CFG_TESTING, which cfg_common.h derives from the D_TESTING build flag and
// which can be forced either way on its own.  Keying on the raw D_TESTING
// instead made -DD_CFG_TESTING=1 apply the testing preset without the
// qualifier behaviour it tunes, and -DD_TESTING=1 -DD_CFG_TESTING=0 keep that
// behaviour on.
#if D_CFG_IS_ON(D_CFG_TESTING)
    #define D_INTERNAL_QUAL_TESTING         1
#else
    #define D_INTERNAL_QUAL_TESTING         0
#endif

// 1.6.2
// D_INTERNAL_CFG_STATIC
//   brief: effective enable for D_STATIC, folding in the master switch and the
// active (normal vs testing) gate.
#if D_INTERNAL_QUAL_TESTING
    #if ( D_CFG_IS_ON(D_CFG_DEFINE_QUALIFIERS) &&                              \
          D_CFG_IS_ON(D_CFG_TESTING_DEFINE_STATIC) )
        #define D_INTERNAL_CFG_STATIC       1
    #else
        #define D_INTERNAL_CFG_STATIC       0
    #endif
#else
    #if ( D_CFG_IS_ON(D_CFG_DEFINE_QUALIFIERS) &&                              \
          D_CFG_IS_ON(D_CFG_DEFINE_STATIC) )
        #define D_INTERNAL_CFG_STATIC       1
    #else
        #define D_INTERNAL_CFG_STATIC       0
    #endif
#endif

// 1.6.3
// D_INTERNAL_CFG_INLINE
//   brief: effective enable for D_INLINE / D_STATIC_INLINE (master + active
// gate).
#if D_INTERNAL_QUAL_TESTING
    #if ( D_CFG_IS_ON(D_CFG_DEFINE_QUALIFIERS) &&                              \
          D_CFG_IS_ON(D_CFG_TESTING_DEFINE_INLINE) )
        #define D_INTERNAL_CFG_INLINE       1
    #else
        #define D_INTERNAL_CFG_INLINE       0
    #endif
#else
    #if ( D_CFG_IS_ON(D_CFG_DEFINE_QUALIFIERS) &&                              \
          D_CFG_IS_ON(D_CFG_DEFINE_INLINE) )
        #define D_INTERNAL_CFG_INLINE       1
    #else
        #define D_INTERNAL_CFG_INLINE       0
    #endif
#endif

// 1.6.4
// D_INTERNAL_CFG_CONSTEXPR
//   brief: effective enable for the constexpr family.  Enabling is
// mode-independent (stripping, below, is the test-mode behavior).
#if ( D_CFG_IS_ON(D_CFG_DEFINE_QUALIFIERS) &&                                  \
      D_CFG_IS_ON(D_CFG_DEFINE_CONSTEXPR) )
    #define D_INTERNAL_CFG_CONSTEXPR        1
#else
    #define D_INTERNAL_CFG_CONSTEXPR        0
#endif

// 1.6.5
// D_INTERNAL_QUAL_STRIP_CONSTEXPR
//   brief: 1 when D_CONSTEXPR must expand to nothing - only in a test build,
// and only if the strip config or the legacy D_TESTING_CONSTEXPR alias asks
// for it.
#if ( D_INTERNAL_QUAL_TESTING &&                                              \
      ( D_CFG_IS_ON(D_CFG_TESTING_STRIP_CONSTEXPR) ||                         \
        ( defined(D_TESTING_CONSTEXPR) && ((D_TESTING_CONSTEXPR + 0) == 1) ) ) )
    #define D_INTERNAL_QUAL_STRIP_CONSTEXPR 1
#else
    #define D_INTERNAL_QUAL_STRIP_CONSTEXPR 0
#endif

// 1.6.6
// D_INTERNAL_CFG_EXTERN_C
//   brief: effective enable for the D_EXTERN_C family (master + toggle).
// Mode-independent: linkage is not a thing test builds should differ on.
#if ( D_CFG_IS_ON(D_CFG_DEFINE_QUALIFIERS) &&                                  \
      D_CFG_IS_ON(D_CFG_DEFINE_EXTERN_C) )
    #define D_INTERNAL_CFG_EXTERN_C         1
#else
    #define D_INTERNAL_CFG_EXTERN_C         0
#endif

// 1.6.7
// D_INTERNAL_QUAL_EXTERN_C_LINKAGE
//   brief: 1 when the family must actually emit `extern "C"`.  ALWAYS 0 under
// a C compiler - there is no such thing to emit - which is the property that
// lets a shared header write D_EXTERN_C_BEGIN unconditionally.
#if ( defined(__cplusplus) && D_CFG_IS_ON(D_CFG_EXTERN_C_LINKAGE) )
    #define D_INTERNAL_QUAL_EXTERN_C_LINKAGE 1
#else
    #define D_INTERNAL_QUAL_EXTERN_C_LINKAGE 0
#endif

// 1.7    Public queries
//------------------------------------------------------------------------------
// 1.7.1
// D_QUAL_TESTING_IS_ACTIVE
//   brief: 1 in testing mode (D_CFG_TESTING), else 0.  Safe in #if.
#define D_QUAL_TESTING_IS_ACTIVE            D_INTERNAL_QUAL_TESTING

// 1.7.2
// D_QUAL_CONSTEXPR_IS_STRIPPED
//   brief: 1 when D_CONSTEXPR currently expands to nothing, else 0.
#define D_QUAL_CONSTEXPR_IS_STRIPPED        D_INTERNAL_QUAL_STRIP_CONSTEXPR

// 1.7.3
// D_QUAL_EXTERN_C_IS_ACTIVE
//   brief: 1 when the D_EXTERN_C family currently emits `extern "C"`, else 0.
// Safe in #if.  Ask this rather than `defined(__cplusplus)` - the two differ
// whenever D_CFG_EXTERN_C_LINKAGE is 0.
#define D_QUAL_EXTERN_C_IS_ACTIVE           D_INTERNAL_QUAL_EXTERN_C_LINKAGE

#endif  // DJINTERP_CONFIG_CFG_QUALIFIERS_H

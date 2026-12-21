/*******************************************************************************
* djinterp [core]                                                     djinterp.h
*
* djinterp framework root header for C/C++.
*   Targets a tentative C99 language floor and supplies the common facilities
* assumed by other modules: cross-platform scalar types, the qualifier kit,
* shared function-pointer typedefs, the global keyword vocabulary, and
* negative-indexing types and macros.
*
* HOW TO USE
* ----------
*   Every djinterp header includes it first, as // framework root; a unit
* gets it through the module header it uses. Its macros and types need no
* setup: D_STATIC_ASSERT(cond, "message"), D_INLINE on a header's function,
* dj_index with d_index_convert_safe for a negative index, D_ARRAY_COUNT for
* an array's length.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TESTING (config/cfg_testing.h): a test build drops the force-inline
* hint from D_INLINE and its kin, so that functions stay real for a debugger
* and for coverage. The qualifiers' D_INTERNAL_CFG_* gates come from
* config/cfg_qualifiers.h, and a definition the user supplies first wins.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/djinterp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  GLOBAL CONSTANTS & KEYWORDS
    ---------------------------
    1.  Framework name
         1.  D_FRAMEWORK_NAME
    2.  Framework keywords
         1.  D_KEYWORD_CONTAINER
         2.  D_KEYWORD_CSS
         3.  D_KEYWORD_DB
         4.  D_KEYWORD_HTML
         5.  D_KEYWORD_INTERNAL
         6.  D_KEYWORD_INTERP
         7.  D_KEYWORD_JS
         8.  D_KEYWORD_LESS
         9.  D_KEYWORD_MARKDOWN
         10. D_KEYWORD_MATH
         11. D_KEYWORD_PDF
         12. D_KEYWORD_RENDER
         13. D_KEYWORD_SASS
         14. D_KEYWORD_TEST
         15. D_KEYWORD_TESTING
         16. D_KEYWORD_TOOLS
         17. D_KEYWORD_XML
2.  FUNDAMENTAL TYPES
    -----------------
    1.  Cross-platform compatibility
         1.  bool
         2.  D_RESTRICT
         3.  ssize_t
         4.  D_LONG_LONG_DIAG_PUSH
             D_LONG_LONG_DIAG_POP
    2.  Static assertion
         1.  D_STATIC_ASSERT
    3.  Qualifier kit
         1.  D_STATIC
         2.  D_INLINE
         3.  D_STATIC_INLINE
         4.  D_EXTERN_C
         5.  D_EXTERN_C_BEGIN
             D_EXTERN_C_END
         6.  C constexpr fallbacks
         7.  C inline-variable qualifiers
         8.  D_NOINLINE
         9.  D_NOTHROW
    4.  Function pointers
         1.  fn_apply
         2.  fn_callback
         3.  fn_comparator
         4.  fn_comparator_context
         5.  fn_copy
         6.  fn_equality
         7.  fn_free
         8.  fn_hasher
         9.  fn_to_string
3.  DEFINED CONSTANTS
    -----------------
    1.  Framework constants
         1.  D_SUCCESS
         2.  D_FAILURE
         3.  D_ENABLED
         4.  D_DISABLED
         5.  D_INDENT
4.  NEGATIVE INDEXING
    -----------------
    1.  Index type
         1.  dj_index
    2.  Conversion and validation
         1.  d_index_convert_fast
         2.  d_index_convert_safe
         3.  d_index_is_valid
5.  INDEXING MACROS AND UTILITIES
    -----------------------------
    1.  Array size macros
         1.  D_ARRAY_COUNT
         2.  D_ARRAY_TOTAL_SIZE
    2.  Index clamping and bounds tests
         1.  D_CLAMP_INDEX
         2.  D_IS_VALID_INDEX
    3.  Negative-index access macros
         1.  D_SAFE_ARR_IDX
         2.  D_NEG_IDX
         3.  D_ARR_IDX
*/

#ifndef DJINTERP
#define DJINTERP 1

// std
#include <limits.h>  // LONG_MAX, LLONG_MAX, SSIZE_MAX
#include <stddef.h>  // size_t
// djinterp
#include "../env/env.h"                // language/compiler/OS detection
#include "../env/c/env_attributes.h"   // D_NODISCARD
#include "../config/cfg_qualifiers.h"  // qualifier configuration
#include "./dmacro_token.h"            // D_CONCAT


//==============================================================================
// 1.  GLOBAL CONSTANTS & KEYWORDS
//==============================================================================

// 1.1    Framework name
//------------------------------------------------------------------------------
// 1.1.1
// D_FRAMEWORK_NAME
//   constant: the framework's name as a bare token; resolves to `djinterp`.
#define D_FRAMEWORK_NAME             djinterp

// 1.2    Framework keywords
//------------------------------------------------------------------------------
// 1.2.1
// D_KEYWORD_CONTAINER
//   keyword: resolves to `container`.
// Used to specify that a unit of code pertains to containers: data structures
// that hold and manage collections of elements.
#define D_KEYWORD_CONTAINER          container

// 1.2.2
// D_KEYWORD_CSS
//   keyword: resolves to `css`.
// Used for Cascading Style Sheets: the css text module and the css parser,
// and their namespace (NS_CSS).
#define D_KEYWORD_CSS                css

// 1.2.3
// D_KEYWORD_DB
//   keyword: resolves to `db`.
// Used for the database layers: their identifiers, macros, and namespace
// (NS_DB), inside which each vendor's namespace nests.
#define D_KEYWORD_DB                 db

// 1.2.4
// D_KEYWORD_HTML
//   keyword: resolves to `html`.
// Used for HyperText Markup Language and its namespace (NS_HTML).
#define D_KEYWORD_HTML               html

// 1.2.5
// D_KEYWORD_INTERNAL
//   keyword: resolves to `internal`.
// Used to specify that a unit of code is part of the `internal` namespace,
// hiding the details of implementation from regular use.
#define D_KEYWORD_INTERNAL           internal

// 1.2.6
// D_KEYWORD_INTERP
//   keyword: resolves to `interp`.
// Used for the interpreter: its module and its namespace (NS_INTERP).
#define D_KEYWORD_INTERP             interp

// 1.2.7
// D_KEYWORD_JS
//   keyword: resolves to `js`.
// Used to specify that a unit of code pertains to JavaScript.
#define D_KEYWORD_JS                 js

// 1.2.8
// D_KEYWORD_LESS
//   keyword: resolves to `less`.
// Used for Less, the style-sheet language that compiles to CSS, and its
// namespace (NS_LESS).
#define D_KEYWORD_LESS               less

// 1.2.9
// D_KEYWORD_MARKDOWN
//   keyword: resolves to `markdown`.
// Used for Markdown, the plain-text markup language, and its namespace
// (NS_MARKDOWN).
#define D_KEYWORD_MARKDOWN           markdown

// 1.2.10
// D_KEYWORD_MATH
//   keyword: resolves to `math`.
// Used for variables, macros, namespaces, etc. that pertain to the `math`
// submodule.
#define D_KEYWORD_MATH               math

// 1.2.11
// D_KEYWORD_PDF
//   keyword: resolves to `pdf`.
// Used for the Portable Document Format: document generation, layout, and
// output, and their namespace (NS_PDF).
#define D_KEYWORD_PDF                pdf

// 1.2.12
// D_KEYWORD_RENDER
//   keyword: resolves to `render`.
// Used to specify that a unit of code pertains to rendering: turning a model
// into an image or another output form.
#define D_KEYWORD_RENDER             render

// 1.2.13
// D_KEYWORD_SASS
//   keyword: resolves to `sass`.
// Used for Sass, the style-sheet language that compiles to CSS, and its
// namespace (NS_SASS).
#define D_KEYWORD_SASS               sass

// 1.2.14
// D_KEYWORD_TEST
//   keyword: resolves to `test`.
// Used to specify that a unit of code is part of unit testing.
#define D_KEYWORD_TEST               test

// 1.2.15
// D_KEYWORD_TESTING
//   keyword: resolves to `testing`.
// Used to signify that a code segment pertains to unit testing.
#define D_KEYWORD_TESTING            testing

// 1.2.16
// D_KEYWORD_TOOLS
//   keyword: resolves to `tools`.
// Used to specify that a unit of code pertains to the framework's tools: the
// programs built on it and their support code.
#define D_KEYWORD_TOOLS              tools

// 1.2.17
// D_KEYWORD_XML
//   keyword: resolves to `xml`.
// Used for the Extensible Markup Language and its namespace (NS_XML).
#define D_KEYWORD_XML                xml


//==============================================================================
// 2.  FUNDAMENTAL TYPES
//==============================================================================

// 2.1    Cross-platform compatibility
//------------------------------------------------------------------------------
// 2.1.1
// bool
//   type: portable boolean type for the framework's supported C/C++ modes.
#if ( defined(__bool_true_false_are_defined)  ||                              \
      defined(bool)                           ||                              \
      defined(true)                           ||                              \
      defined(false) )
    // `stdbool.h` has already been included, do nothing

#elif D_ENV_LANG_IS_C23_OR_HIGHER
    // C23 or newer - bool is a built-in keyword
    // nothing to do, C23 has bool, true, false as keywords

#elif D_ENV_LANG_IS_C99_OR_HIGHER
    // C99 or newer - use the standard header
    // std
    #include <stdbool.h>  // bool, true, false
#elif D_ENV_LANG_USING_CPP
    // C++ has built-in bool
    // nothing to do, C++ already has bool, true, false
#else
    // C99 is the framework language floor, so <stdbool.h> is guaranteed
    // and the hand-rolled typedef fallbacks that used to live here are
    // unreachable. Keeping them would be keeping code no build can enter.
    // std
    #include <stdbool.h>  // bool, true, false
#endif

// 2.1.2
// D_RESTRICT
//   qualifier: portable restrict/no-alias spelling for C and C++.
// `restrict` is a C keyword but not a C++ keyword. C uses the standard keyword;
// C++ uses the compiler's extension, env_compiler.h's D_ENV_COMPILER_RESTRICT,
// which is empty for an unknown compiler: correct but not optimal.
#if !D_ENV_LANG_USING_CPP
    #define D_RESTRICT restrict
#else
    #define D_RESTRICT D_ENV_COMPILER_RESTRICT
#endif  // !D_ENV_LANG_USING_CPP

// 2.1.3
// ssize_t
//   type: signed integer type corresponding to `size_t`. The env layer decides
// where it comes from: under the MSVC toolchain family (cl, clang-cl), whose C
// runtime has none, it is declared here as the same type as the Windows SDK's
// SSIZE_T (`long long` on 64-bit Windows, `long` on 32-bit); everywhere else,
// MinGW included, it comes from <sys/types.h>. SSIZE_MAX is supplied where
// <limits.h> left it out, as POSIX does unless POSIX names are enabled. Both
// test D_ENV_OS_USING_WINDOWS64 with defined(): env_os.h defines it on 64-bit
// Windows only, so a bare #if reads an undefined name everywhere else.
//   D_SSIZE_T_DEFINED guards the block and is set once ssize_t is available by
// either route; pre-define it to supply ssize_t some other way. It stands in
// for the C libraries' own guards (_SSIZE_T_DEFINED, __ssize_t_defined, ...),
// which are reserved identifiers and so cannot be defined here.
#ifndef D_SSIZE_T_DEFINED
    // D_SSIZE_T_DEFINED
    //   constant: 1 once ssize_t is available, by either route above.
    #define D_SSIZE_T_DEFINED 1

    #if D_ENV_COMPILER_MSVC_FAMILY
        #ifndef ssize_t
            #if defined(D_ENV_OS_USING_WINDOWS64)
                typedef long long ssize_t;
            #else
                typedef long ssize_t;
            #endif
        #endif  // ssize_t
    #else
        // posix
        #include <sys/types.h>  // ssize_t
    #endif

    // SSIZE_MAX
    //   constant: the largest ssize_t, where <limits.h> left it out.
    #ifndef SSIZE_MAX
        #if defined(D_ENV_OS_USING_WINDOWS64)
            #define SSIZE_MAX LLONG_MAX
        #else
            #define SSIZE_MAX LONG_MAX
        #endif
    #endif  // SSIZE_MAX
#endif  // D_SSIZE_T_DEFINED

// 2.1.4
// D_LONG_LONG_DIAG_POP
//   macro: closes the bracket D_LONG_LONG_DIAG_PUSH opens; empty wherever
// that is.
// D_LONG_LONG_DIAG_PUSH
//   macro: with D_LONG_LONG_DIAG_POP, brackets framework code that spells `long
// long` - the type, a cast to it, an LL literal - so it builds without a
// diagnostic where `long long` is an extension rather than standard: C++ before
// C++11 in the default mode, under -pedantic. GCC and Clang do not report
// -Wlong-long between them (Clang's -Wc++11-long-long is in that group);
// everywhere else, including every C build (the floor is C99, which has the
// type) and every C++11 one, the pair is empty. A user's own `long long` is the
// user's choice and is not covered: a default-mode C++98 build that writes one
// needs -Wno-long-long (decision 4.6).
//   Whether the type exists at all is D_ENV_HAS_LONG_LONG's question, not the
// pair's: the code it brackets is also gated on that, since ISO strict C++98
// (-DD_CFG_ENV_ISO_STRICT=1) has no `long long`. A diagnostic is checked where
// the code is expanded, so bracket the declaration or definition that spells
// the type, not the macro it may come from.
//   pre-definable: define both before including this header to override.
#ifndef D_LONG_LONG_DIAG_PUSH
    #if ( (D_ENV_HAS_LONG_LONG)             &&                                \
          (D_ENV_LANG_USING_CPP)            &&                                \
          (!D_ENV_LANG_IS_CPP11_OR_HIGHER)  &&                                \
          ( defined(D_ENV_COMPILER_GCC) ||                                    \
            defined(D_ENV_COMPILER_CLANG) ) )
        #define D_LONG_LONG_DIAG_PUSH                                         \
            _Pragma("GCC diagnostic push")                                    \
            _Pragma("GCC diagnostic ignored \"-Wlong-long\"")
        #define D_LONG_LONG_DIAG_POP                                          \
            _Pragma("GCC diagnostic pop")
    #else
        #define D_LONG_LONG_DIAG_PUSH
        #define D_LONG_LONG_DIAG_POP
    #endif
#endif  // D_LONG_LONG_DIAG_PUSH

// 2.2    Static assertion
//------------------------------------------------------------------------------
// D_INTERNAL_STATIC_ASSERT_UID
//   macro (internal): the suffix that tells C++98's fallback static
// assertions apart: the line. Not __COUNTER__, which Clang 22 and later count
// as a C2y extension in every C and C++ mode, so that a -pedantic-errors
// build fails on each assertion. Two fallbacks on one line clash only inside
// a class body, the one scope where C++ will not let a typedef be repeated;
// everywhere else a repeated typedef of the same type is allowed.
#define D_INTERNAL_STATIC_ASSERT_UID __LINE__

// D_INTERNAL_STATIC_ASSERT_EXTENSION
//   constant (internal): 1 where the compiler has _Static_assert as an
// extension below C11 and C++11, which __extension__ keeps -pedantic from
// reporting: Clang, in C and in C++, and GCC from 4.6, in C. There
// D_STATIC_ASSERT is that assertion, which reports its message, rather than
// the array fallback, which cannot. Read from the compiler's own macros
// rather than env's identity, which a build may simulate, since it chooses
// syntax the compiler itself must accept.
#if defined(__clang__)
    #define D_INTERNAL_STATIC_ASSERT_EXTENSION 1
#elif ( defined(__GNUC__)      &&                                              \
        !defined(__cplusplus)  &&                                              \
        ( (__GNUC__ > 4) ||                                                    \
          ( (__GNUC__ == 4) && (__GNUC_MINOR__ >= 6) ) ) )
    #define D_INTERNAL_STATIC_ASSERT_EXTENSION 1
#else
    #define D_INTERNAL_STATIC_ASSERT_EXTENSION 0
#endif

// 2.2.1
// D_STATIC_ASSERT
//   macro: portable compile-time assertion across supported C and C++ modes:
// the language's own from C11 and C++11; below them the same assertion as
// the compiler's extension, where it has one
// (D_INTERNAL_STATIC_ASSERT_EXTENSION); and elsewhere an array whose size
// is negative when the condition is false. C's fallback declares the array
// extern, under one name, which C lets a program repeat at file and block
// scope, so it needs no unique name at all; D_MAYBE_UNUSED keeps GCC from
// calling a block-scope one an unused variable. C++98's is a typedef, so
// that it also stands in a class body, named by its line
// (D_INTERNAL_STATIC_ASSERT_UID) and marked D_MAYBE_UNUSED, so that one in a
// block draws no unused-local-typedef warning (decision 129 of the register;
// the enumerator it chose for that needs a name no other assertion in its
// scope has, which only __COUNTER__ gives). The message is unused by the
// fallbacks.
#ifndef D_STATIC_ASSERT
    #if defined(D_ENV_LANG_DETECTED_CPP)
        // >=C++11 has the static_assert keyword.
        #if D_ENV_LANG_IS_CPP11_OR_HIGHER
            #define D_STATIC_ASSERT(cond, msg) static_assert((cond), msg)
        #elif D_INTERNAL_STATIC_ASSERT_EXTENSION
            #define D_STATIC_ASSERT(cond, msg)                                \
                __extension__ _Static_assert((cond), msg)
        #else
            #define D_STATIC_ASSERT(cond, msg)                                \
                typedef char D_CONCAT(static_assertion_failed_,               \
                                      D_INTERNAL_STATIC_ASSERT_UID)[(cond)    \
                                          ? 1                                 \
                                          : -1] D_MAYBE_UNUSED
        #endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
    #else
        // C11+ has `_Static_assert`.
        #if D_ENV_LANG_IS_C11_OR_HIGHER
            #define D_STATIC_ASSERT(cond, msg) _Static_assert((cond), msg)
        #elif D_INTERNAL_STATIC_ASSERT_EXTENSION
            #define D_STATIC_ASSERT(cond, msg)                                \
                __extension__ _Static_assert((cond), msg)
        #else
            #define D_STATIC_ASSERT(cond, msg)                                \
                D_MAYBE_UNUSED extern char                                    \
                    dj_internal_static_assertion_failed[(cond)                 \
                                                           ? 1                \
                                                           : -1]
        #endif
    #endif
#endif  // D_STATIC_ASSERT

// 2.3    Qualifier kit
//------------------------------------------------------------------------------
// storage and linkage qualifiers. The public spellings are D_STATIC, D_INLINE,
// D_STATIC_INLINE, D_EXTERN_C, and D_EXTERN_C_BEGIN / D_EXTERN_C_END, plus the
// C fallbacks for the constexpr and inline-variable families. Each is gated by
// a D_INTERNAL_CFG_* switch from cfg_qualifiers.h (included above) and honors
// a definition the user supplies first; D_CFG_TESTING comes from the config
// layer. D_NODISCARD is not defined here: like every standard attribute it
// comes from env_attributes.h, included above, which defines it once for
// both languages.
//   why `inline` needs care: in C++ / on MSVC an `inline` function is merged
// across TUs (header-safe alone); in standard C a bare header `inline` emits
// no symbol, so `static inline` is the only header-only-safe spelling (a bare
// one gives an undefined-reference LINKER error at -O0 or when its address is
// taken). So D_INLINE carries `static` in C but not in C++/MSVC (which is why
// the compounds are composed from an inline specifier that never contains
// `static`) with exactly one `static` prepended where required (no naive
// `static` + `static inline` = "multiple storage classes" in C). The
// testing-vs-release difference is exactly the force-inline hint: present
// outside testing, dropped in testing so functions stay real / breakpoint-
// able / coverable, never at the cost of linker safety.

// D_INTERNAL_QUAL_TESTING, the 0/1 testing signal the qualifiers below read,
// is cfg_qualifiers.h's alone (included above, and it always defines it): a
// fallback here was dead code and a second derivation of one config value.

// D_INTERNAL_INLINE_QUAL
//   macro (internal): the inline keyword, plus a force-inline hint outside
// testing; never contains `static`. Resolved by compiler, then language, then
// testing mode; the vendor spellings are env_compiler.h's D_ENV_COMPILER_*.
// D_INTERNAL_INLINE_NEEDS_STATIC
//   macro (internal): 1 when a header-defined function needs `static` for
// linker safety (C's inline), otherwise 0.
#if defined(D_ENV_COMPILER_MSVC)
    // MSVC inline (C or C++) is COMDAT-merged -> linker-safe, no `static`.
    #if D_INTERNAL_QUAL_TESTING
        #define D_INTERNAL_INLINE_QUAL      D_ENV_COMPILER_INLINE
    #else
        #define D_INTERNAL_INLINE_QUAL      D_ENV_COMPILER_FORCEINLINE
    #endif
    #define D_INTERNAL_INLINE_NEEDS_STATIC  0

#elif ( defined(D_ENV_COMPILER_GCC) ||                                        \
        defined(D_ENV_COMPILER_CLANG) )
    // covers GCC, Clang, Apple Clang, and both Intel front-ends.
    #if D_ENV_LANG_USING_CPP
        // C++ inline is one merged definition -> linker-safe, no `static`.
        #if D_INTERNAL_QUAL_TESTING
            #define D_INTERNAL_INLINE_QUAL  inline
        #else
            #define D_INTERNAL_INLINE_QUAL                                    \
                inline D_ENV_COMPILER_ALWAYS_INLINE
        #endif
        #define D_INTERNAL_INLINE_NEEDS_STATIC 0
    #else
        // C: `__inline__` is accepted in every C mode (incl. -std=c89
        // -pedantic) with no diagnostic, unlike bare `inline`.
        #if D_INTERNAL_QUAL_TESTING
            #define D_INTERNAL_INLINE_QUAL  D_ENV_COMPILER_INLINE
        #else
            #define D_INTERNAL_INLINE_QUAL                                    \
                D_ENV_COMPILER_INLINE D_ENV_COMPILER_ALWAYS_INLINE
        #endif
        #define D_INTERNAL_INLINE_NEEDS_STATIC 1
    #endif

#else
    // unknown compiler: hint-only (no portable force), still fully correct.
    // `inline` exists in both languages at the floor, so there is no case
    // left in which it has to be spelled as nothing.
    #define D_INTERNAL_INLINE_QUAL          inline
    #if D_ENV_LANG_USING_CPP
        #define D_INTERNAL_INLINE_NEEDS_STATIC 0
    #else
        #define D_INTERNAL_INLINE_NEEDS_STATIC 1
    #endif
#endif

// D_INTERNAL_INLINE_STATIC_PREFIX
//   macro (internal): the `static` (or nothing) prepended to a bare D_INLINE.
#if D_INTERNAL_INLINE_NEEDS_STATIC
    #define D_INTERNAL_INLINE_STATIC_PREFIX static
#else
    #define D_INTERNAL_INLINE_STATIC_PREFIX
#endif

// 2.3.1
// D_STATIC
//   qualifier: internal linkage (`static`); identical spelling in C and C++.
#if ( !defined(D_STATIC) &&                                                   \
      (D_INTERNAL_CFG_STATIC == 1) )
    #define D_STATIC                        static
#endif

// 2.3.2
// D_INLINE
//   qualifier: header-safe inline. `inline` (+force outside testing) in C++ and
// on MSVC; `static inline` (+force outside testing) in standard C: the only
// header-only spelling that never triggers a linker error. Safe on a header-
// defined function standalone in either language.
#if ( !defined(D_INLINE) &&                                                   \
      (D_INTERNAL_CFG_INLINE == 1) )
    #define D_INLINE    D_INTERNAL_INLINE_STATIC_PREFIX D_INTERNAL_INLINE_QUAL
#endif

// 2.3.3
// D_STATIC_INLINE
//   qualifier: internal linkage + inline, composed as exactly one `static`
// plus the inline specifier. Because the specifier never contains `static`,
// this is always a single well-formed `static inline` (no double-`static`).
// in standard C it coincides with D_INLINE, which is correct: a C header inline
// is always a static inline.
#if ( !defined(D_STATIC_INLINE) &&                                            \
      (D_INTERNAL_CFG_INLINE == 1) )
    #define D_STATIC_INLINE                 static D_INTERNAL_INLINE_QUAL
#endif

// 2.3.4
// D_EXTERN_C
//   qualifier: C linkage for a SINGLE declaration.  `extern "C"` under C++,
// nothing under C, so one spelling serves both languages:
//     D_EXTERN_C int d_foo(void);
#if ( !defined(D_EXTERN_C) &&                                                 \
      (D_INTERNAL_CFG_EXTERN_C == 1) )
    #if D_INTERNAL_QUAL_EXTERN_C_LINKAGE
        #define D_EXTERN_C                  extern "C"
    #else
        #define D_EXTERN_C
    #endif
#endif

// 2.3.5
// D_EXTERN_C_BEGIN / D_EXTERN_C_END
//   macro: C linkage for a BLOCK of declarations: the form a header wants,
// since it costs one line at each end rather than a qualifier on every line.
// both expand to nothing under C, so a C-only build sees no trace of them and
// the header needs no language test of its own.
//     D_EXTERN_C_BEGIN
//     int d_foo(void);
//     D_EXTERN_C_END
//   note the asymmetry with D_EXTERN_C: `extern "C" { ... }` is a linkage
// block, `extern "C" decl;` is a linkage specification on one declaration.
// they nest and agree, so mixing the two forms in one header is well-formed.
#if ( !defined(D_EXTERN_C_BEGIN) &&                                           \
      (D_INTERNAL_CFG_EXTERN_C == 1) )
    #if D_INTERNAL_QUAL_EXTERN_C_LINKAGE
        #define D_EXTERN_C_BEGIN            extern "C" {
    #else
        #define D_EXTERN_C_BEGIN
    #endif
#endif

// D_EXTERN_C_END
//   macro: closes the linkage block that D_EXTERN_C_BEGIN opens.
#if ( !defined(D_EXTERN_C_END) &&                                             \
      (D_INTERNAL_CFG_EXTERN_C == 1) )
    #if D_INTERNAL_QUAL_EXTERN_C_LINKAGE
        #define D_EXTERN_C_END              }
    #else
        #define D_EXTERN_C_END
    #endif
#endif

// 2.3.6
// C constexpr fallbacks
//   in C++ these are defined in djinterp.hpp. In C the concept does not exist
// before C23 (and C23 constexpr is objects-only), so provide header-safe
// fallbacks for shared C/C++ headers. Defined directly (not by naive
// composition) to avoid a double-`static` in C. C has no constexpr function
// at any standard, so each level form is empty and each level compound is
// D_INLINE: a header both languages compile spells its functions once.
#if ( (!D_ENV_LANG_USING_CPP) &&                                              \
      (D_INTERNAL_CFG_CONSTEXPR == 1) )
    // D_CONSTEXPR
    //   qualifier: `constexpr` under C23, where it applies to objects only;
    // empty before C23, which has no constexpr.
    #ifndef D_CONSTEXPR
        #if D_ENV_LANG_IS_C23_OR_HIGHER
            #define D_CONSTEXPR             constexpr
        #else
            #define D_CONSTEXPR
        #endif
    #endif  // D_CONSTEXPR

    // D_STATIC_CONSTEXPR
    //   qualifier: internal linkage plus D_CONSTEXPR.
    #ifndef D_STATIC_CONSTEXPR
        #define D_STATIC_CONSTEXPR          static D_CONSTEXPR
    #endif  // D_STATIC_CONSTEXPR

    // D_CONSTEXPR_INLINE
    //   qualifier: D_INLINE, which in standard C is a `static inline`.
    #ifndef D_CONSTEXPR_INLINE
        #define D_CONSTEXPR_INLINE          D_INLINE
    #endif  // D_CONSTEXPR_INLINE

    // D_STATIC_CONSTEXPR_INLINE
    //   qualifier: D_STATIC_INLINE, spelled directly to avoid a double
    // `static`.
    #ifndef D_STATIC_CONSTEXPR_INLINE
        #define D_STATIC_CONSTEXPR_INLINE   D_STATIC_INLINE
    #endif  // D_STATIC_CONSTEXPR_INLINE

    // D_CONSTEXPR_CPP14, D_CONSTEXPR_CPP17, D_CONSTEXPR_CPP20,
    // D_CONSTEXPR_CPP23
    //   qualifier: empty: the levels of a constexpr function, which C has
    // not.
    #ifndef D_CONSTEXPR_CPP14
        #define D_CONSTEXPR_CPP14
    #endif  // D_CONSTEXPR_CPP14
    #ifndef D_CONSTEXPR_CPP17
        #define D_CONSTEXPR_CPP17
    #endif  // D_CONSTEXPR_CPP17
    #ifndef D_CONSTEXPR_CPP20
        #define D_CONSTEXPR_CPP20
    #endif  // D_CONSTEXPR_CPP20
    #ifndef D_CONSTEXPR_CPP23
        #define D_CONSTEXPR_CPP23
    #endif  // D_CONSTEXPR_CPP23

    // D_CONSTEXPR_CPP14_INLINE, D_CONSTEXPR_CPP17_INLINE,
    // D_CONSTEXPR_CPP20_INLINE, D_CONSTEXPR_CPP23_INLINE
    //   qualifier: D_INLINE, which in standard C is a `static inline`.
    #ifndef D_CONSTEXPR_CPP14_INLINE
        #define D_CONSTEXPR_CPP14_INLINE    D_INLINE
    #endif  // D_CONSTEXPR_CPP14_INLINE
    #ifndef D_CONSTEXPR_CPP17_INLINE
        #define D_CONSTEXPR_CPP17_INLINE    D_INLINE
    #endif  // D_CONSTEXPR_CPP17_INLINE
    #ifndef D_CONSTEXPR_CPP20_INLINE
        #define D_CONSTEXPR_CPP20_INLINE    D_INLINE
    #endif  // D_CONSTEXPR_CPP20_INLINE
    #ifndef D_CONSTEXPR_CPP23_INLINE
        #define D_CONSTEXPR_CPP23_INLINE    D_INLINE
    #endif  // D_CONSTEXPR_CPP23_INLINE
#endif

// 2.3.7
// C inline-variable qualifiers
//   C has no inline variable at any standard level: C's `inline` is a
// function specifier only, and even C23's constexpr is an object qualifier
// rather than a linkage one. So neither spelling adds linkage here:
// D_INLINE_VAR is empty and D_CONSTEXPR_INLINE_VAR reduces to D_CONSTEXPR. As
// with D_EXTERN_C, a shared C/C++ header can then write them unconditionally.
// The C++ definitions, which are the ones that do something, live in
// djinterp.hpp.
//   guarded to C mode because djinterp.hpp includes THIS header first;
// an unguarded definition here would win its #ifndef and silently disable the
// C++17 spelling.
#if !D_ENV_LANG_USING_CPP
    // D_INLINE_VAR
    //   qualifier: empty, since C has no inline variables.
    #if ( !defined(D_INLINE_VAR) &&                                           \
          (D_INTERNAL_CFG_INLINE == 1) )
        #define D_INLINE_VAR
    #endif

    // D_CONSTEXPR_INLINE_VAR
    //   qualifier: D_CONSTEXPR alone, since C has no inline variables.
    #if ( !defined(D_CONSTEXPR_INLINE_VAR)  &&                                \
          (D_INTERNAL_CFG_CONSTEXPR == 1)   &&                                \
          (D_INTERNAL_CFG_INLINE == 1) )
        #define D_CONSTEXPR_INLINE_VAR      D_CONSTEXPR
    #endif
#endif

// 2.3.8
// D_NOINLINE
//   qualifier: prevents inlining for debugging and profiling, by
// env_compiler.h's D_ENV_COMPILER_NOINLINE; empty for an unknown compiler.
#define D_NOINLINE          D_ENV_COMPILER_NOINLINE

// 2.3.9
// D_NOTHROW
//   qualifier: ends a C function's declaration, to say the function throws
// nothing, as C++ hears it: `noexcept` from C++11, `throw()` below; nothing
// in C, where nothing throws, and nothing on the definition, compiled as C.
// C++ then keeps no unwinding around a call - no landing pad for what is
// live across it, no terminate handler in a noexcept caller - so a call in
// tail position stays a tail call. Only for a function that runs nothing of
// its caller's, no callback: an exception thrown through it would end the
// program. MSVC assumes as much of every extern "C" function under /EHsc;
// GCC and Clang assume it of none.
//     int d_foo(int _x) D_NOTHROW;
//   pre-definable.
#ifndef D_NOTHROW
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_NOTHROW                   noexcept
    #elif D_ENV_LANG_USING_CPP
        #define D_NOTHROW                   throw()
    #else
        #define D_NOTHROW
    #endif
#endif  // D_NOTHROW

// 2.4    Function pointers
//------------------------------------------------------------------------------
// 2.4.1
// fn_apply
//   typedef: function pointer type for applying an operation to an element.
typedef void (*fn_apply)(void* _element);

// 2.4.2
// fn_callback
//   typedef: generic callback function pointer with optional context.
// `_context` may be NULL.
typedef void (*fn_callback)(void* _context);

// 2.4.3
// fn_comparator
//   typedef: function pointer for ordering two values of identical type.
// returns a value less than, equal to, or greater than 0 when the first value
// compares less than, equal to, or greater than the second, respectively.
typedef int (*fn_comparator)(const void* _a,
                             const void* _b);

// 2.4.4
// fn_comparator_context
//   typedef: fn_comparator with a context: orders two values of identical
// type by what `_context` says (a key, a collation, a direction). Returns a
// value less than, equal to, or greater than 0 when the first value compares
// less than, equal to, or greater than the second. `_context` may be NULL.
typedef int (*fn_comparator_context)(const void* _a,
                                     const void* _b,
                                     void*       _context);

// 2.4.5
// fn_copy
//   typedef: copies the value at `_source` into `_destination`, deeply where
// it owns something; memcpy's order, destination first. Returns true on
// success; on false, `_destination` holds nothing the caller must release.
// `_context` may be NULL.
typedef bool (*fn_copy)(void*       _destination,
                        const void* _source,
                        void*       _context);

// 2.4.6
// fn_equality
//   typedef: tests two values of identical type for equality. It agrees with
// the fn_hasher it is paired with: two values it calls equal hash alike.
// `_context` may be NULL.
typedef bool (*fn_equality)(const void* _a,
                            const void* _b,
                            void*       _context);

// 2.4.7
// fn_free
//   typedef: function pointer used to free associated memory.
typedef void (*fn_free)(void* _ptr);

// 2.4.8
// fn_hasher
//   typedef: computes the hash of the value at `_value`. Values that the
// paired fn_equality calls equal hash alike. `_context` may be NULL.
typedef size_t (*fn_hasher)(const void* _value,
                            void*       _context);

// 2.4.9
// fn_to_string
//   typedef: writes the text of the value at `_value` into `_buffer` under
// snprintf's protocol: at most `_size` bytes, the last of them a NUL whenever
// `_size` is not 0, and returns the length of the whole text, NUL excluded,
// whether or not it fit. A NULL `_buffer` with a `_size` of 0 measures the
// text and writes nothing; a return of `_size` or more means it was cut.
typedef size_t (*fn_to_string)(const void* _value,
                               char*       _buffer,
                               size_t      _size);


//==============================================================================
// 3.  DEFINED CONSTANTS
//==============================================================================

// 3.1    Framework constants
//------------------------------------------------------------------------------
// 3.1.1
// D_SUCCESS
//   constant: corresponds to a SUCCESSFUL operation; evaluates to `true`.
#define D_SUCCESS  true

// 3.1.2
// D_FAILURE
//   constant: corresponds to a FAILED operation; evaluates to `false`.
#define D_FAILURE  false

// 3.1.3
// D_ENABLED
//   constant: corresponds to a capability that IS compiled in; evaluates to
// `true`. Not a success value: see D_SUCCESS for that.
#define D_ENABLED  true

// 3.1.4
// D_DISABLED
//   constant: corresponds to a capability that is NOT compiled in; evaluates
// to `false`. Not a failure value: see D_FAILURE for that.
#define D_DISABLED false

// 3.1.5
// D_INDENT
//   constant: string corresponding to one (1) level of indentation. Defaults
// to two single spaces.
#ifndef D_INDENT
    #define D_INDENT "  "
#endif  // D_INDENT


//==============================================================================
// 4.  NEGATIVE INDEXING
//==============================================================================

// 4.1    Index type
//------------------------------------------------------------------------------
// 4.1.1
// dj_index
//   type: a type corresponding to a vector index that may be negative (in
// addition to the traditional positive or zero vector indices).
//   A negative `dj_index` counts from the last element back toward 0, rather
// than forward as a positive index does. An index of -1 is the last element;
// an index of -n, for a count of n, is element 0.
typedef ssize_t dj_index;

// 4.2    Conversion and validation
//------------------------------------------------------------------------------
D_EXTERN_C_BEGIN

// 4.2.1
// d_index_convert_fast
/**
 * @brief Converts a signed index to a zero-based offset without validating it.
 *
 * @param[in] _index  the index to convert.
 * @param[in] _count  the number of elements available.
 * @pre    `d_index_is_valid(_index, _count)` is `true`.
 * @return the zero-based offset that `_index` addresses; not meaningful when
 *         the precondition does not hold.
 */
size_t
d_index_convert_fast(
    dj_index _index,
    size_t   _count
);

// 4.2.2
// d_index_convert_safe
/**
 * @brief Converts a signed index to a zero-based offset after validating it.
 *
 * @param[in]  _index        the index to convert.
 * @param[in]  _count        the number of elements available.
 * @param[out] _destination  receives the offset on success; left untouched on
 *                           failure.
 * @return `true` on success; `false` if `_destination` is `NULL` or `_index`
 *         is not valid for `_count`.
 */
bool
d_index_convert_safe(
    dj_index _index,
    size_t   _count,
    size_t*  _destination
);

// 4.2.3
// d_index_is_valid
/**
 * @brief Determines whether `_index` addresses one of `_count` elements.
 *
 * @note The limits are asymmetric: a non-negative index must be less than
 *       `_count`, while a negative index may have a magnitude equal to
 *       `_count`. For a count of 3, the valid indices are 0, 1, 2, -1, -2,
 *       and -3; a count of 0 has no valid index of either sign.
 *
 * @param[in] _index  the index to test.
 * @param[in] _count  the number of elements available.
 * @return `true` if `_index` addresses an element; `false` otherwise.
 */
bool
d_index_is_valid(
    dj_index _index,
    size_t   _count
);

D_EXTERN_C_END


//==============================================================================
// 5.  INDEXING MACROS AND UTILITIES
//==============================================================================

// 5.1    Array size macros
//------------------------------------------------------------------------------
// 5.1.1
// D_ARRAY_COUNT
//   macro: the number of ELEMENTS in a stack-allocated array whose size is
// known at compile time. Equal to the quotient of the array's total size and
// the size of one element: a count, not a byte total.
//   note: decays to nonsense if handed a pointer rather than an array.
#define D_ARRAY_COUNT(_array)                                                 \
    ((size_t)(sizeof(_array) / sizeof((_array)[0])))

// 5.1.2
// D_ARRAY_TOTAL_SIZE
//   macro: shorthand for calculating the total memory occupied, in bytes, by
// a vector of elements.
// equal to the product of `_element_size` and `_elements_count`.
#define D_ARRAY_TOTAL_SIZE(_element_size, _elements_count)                    \
    ((size_t)( (_element_size) * (_elements_count) ))

// 5.2    Index clamping and bounds tests
//------------------------------------------------------------------------------
// 5.2.1
// D_CLAMP_INDEX
//   macro: clamps an index to the valid range for a given array size.
// returns 0 for negative indices and the last index for oversized indices.
//   note: evaluates each argument more than once.
#define D_CLAMP_INDEX(index, arr_size)                                        \
    ( (arr_size) == 0                                                         \
      ? 0                                                                     \
      : ( (index) < 0                                                         \
          ? 0                                                                 \
          : ( (index) >= (ssize_t)(arr_size) )                                \
            ? ( (arr_size) - 1 )                                              \
            : (index) ) )

// 5.2.2
// D_IS_VALID_INDEX
//   macro: whether `_index` addresses one of `_count` elements, by
// d_index_is_valid: each argument is evaluated once, and nothing is negated,
// so the most negative index gets an answer, not undefined behavior
// (decision 21 of the register).
#define D_IS_VALID_INDEX(_index, _count)                                      \
    d_index_is_valid((dj_index)(_index),                                       \
                     (size_t)(_count))

// 5.3    Negative-index access macros
//------------------------------------------------------------------------------
// 5.3.1
// D_SAFE_ARR_IDX
//   macro: safe array indexing that returns an element value, not a pointer:
// the element `_index` addresses, or the first for an index out of range.
// The position is chosen before the one subscript (D_NEG_IDX's, or 0), so no
// out-of-range subscript is written even in the arm not taken, which a
// compiler's bounds analysis would otherwise flag for a constant index.
//   note: only to be used on stack-allocated arrays whose size is known at
// compile time. Evaluates `_index` more than once.
#define D_SAFE_ARR_IDX(_arr, _index)                                          \
    ( (_arr)[ D_IS_VALID_INDEX((_index),                                      \
                               D_ARRAY_COUNT(_arr))                           \
              ? D_NEG_IDX((_index), D_ARRAY_COUNT(_arr))                      \
              : (size_t)0 ] )

// 5.3.2
// D_NEG_IDX
//   macro: given a negative index and the size of the vector (in number of
// elements), returns the non-negative valid index equivalent, as a size_t.
// Both arms are size_t, so the result has one type whatever the signedness
// of `_index`; for a negative `_index` the sum is taken in size_t, where it
// wraps to exactly `_count` less the index's magnitude.
//   note: this does not check if `_index` corresponds to a valid index within
// the span of the vector; that must be done by the caller to avoid an
// out-of-bounds index. Evaluates `_index` more than once.
#define D_NEG_IDX(_index, _count)                                             \
    ( (_index) < 0                                                            \
      ? (size_t)(_count) + (size_t)(_index)                                   \
      : (size_t)(_index) )

// 5.3.3
// D_ARR_IDX
//   macro: given a negative index and array, returns the array element at the
// equivalent positive index, which D_NEG_IDX computes, so the subscript is
// one size_t whatever the signedness of `_index`.
//   note: only to be used on stack-allocated arrays whose size is known at
// compile time. Evaluates `_index` more than once.
#define D_ARR_IDX(_array, _index)                                             \
    ( (_array)[D_NEG_IDX((_index), D_ARRAY_COUNT(_array))] )


#endif  // DJINTERP

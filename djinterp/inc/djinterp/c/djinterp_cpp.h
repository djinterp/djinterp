/*******************************************************************************
* djinterp [core]                                                 djinterp_cpp.h
*
* The C++ spellings of djinterp's keywords, namespace macros and qualifier
* kit, in a header C can include: it defines them only when the unit is
* C++ and is empty for C. djinterp.hpp includes it where they used to be,
* and a C header whose C++ branch needs NS_DJINTERP or the C++
* D_CONSTEXPR_INLINE includes it instead of djinterp.hpp: no C header
* includes C++.
*
* HOW TO USE
* ----------
*   A C++ unit gets it through djinterp.hpp. A C header whose C++ branch
* needs NS_DJINTERP or the C++ qualifiers includes it directly; under a C
* compiler it defines nothing.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TESTING_STRIP_CONSTEXPR (config/cfg_testing.h): a test build that
* sets it strips D_CONSTEXPR and the family built on it; a constant object's
* D_CONSTEXPR_VAR and D_CONSTEXPR_INLINE_VAR keep constexpr. The qualifiers'
* gates come from config/cfg_qualifiers.h.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/c/djinterp_cpp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.27
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  C++ KEYWORDS & NAMESPACE MACROS
    -------------------------------
    1.  C++ keywords
         1.  D_KEYWORD_CONCEPTS
         2.  D_KEYWORD_CPP
         3.  D_KEYWORD_EXCEPTION
         4.  D_KEYWORD_PARADIGM
         5.  D_KEYWORD_STL
         6.  D_KEYWORD_TRAITS
         7.  D_KEYWORD_USER_INTERFACE
    2.  Namespace macros
         1.  D_NAMESPACE
         2.  NS_END
         3.  NS_CONCEPTS
         4.  NS_CONTAINER
         5.  NS_CSS
         6.  NS_DB
         7.  NS_DJINTERP
         8.  NS_EXCEPTION
         9.  NS_HTML
         10. NS_INTERNAL
         11. NS_INTERP
         12. NS_LESS
         13. NS_MARKDOWN
         14. NS_MATH
         15. NS_PARADIGM
         16. NS_PDF
         17. NS_SASS
         18. NS_TEST
         19. NS_TESTING
         20. NS_TRAITS
         21. NS_UI
         22. NS_XML
2.  QUALIFIER SUPPORT
    -----------------
    1.  Constexpr family
         1.  D_CONSTEXPR
         2.  D_STATIC_CONSTEXPR
         3.  D_CONSTEXPR_INLINE
         4.  D_STATIC_CONSTEXPR_INLINE
         5.  D_CONSTEXPR_CPP14
         6.  D_CONSTEXPR_CPP17
         7.  D_CONSTEXPR_CPP20
         8.  D_CONSTEXPR_CPP23
         9.  D_CONSTEXPR_REQ
         10. D_CONSTEXPR_CPP14_INLINE
         11. D_CONSTEXPR_CPP17_INLINE
         12. D_CONSTEXPR_CPP20_INLINE
         13. D_CONSTEXPR_CPP23_INLINE
    2.  Variable qualifiers
         1.  D_INLINE_VAR
         2.  D_CONSTEXPR_INLINE_VAR
         3.  D_CONSTEXPR_VAR
    3.  Template-parameter constraints
         1.  D_CONCEPT_PARAM
    4.  C++11 feature spellings
         1.  D_NOEXCEPT
         2.  D_NOEXCEPT_IF
         3.  D_MOVE_ENABLED
         4.  D_EXPLICIT_BOOL
         5.  D_DELETED_FN
         6.  D_DELETED_FN_MSG
         7.  D_NULLPTR
         8.  D_OVERRIDE
    5.  Exceptions
         1.  D_TRY
         2.  D_CATCH
         3.  D_CATCH_ALL
         4.  D_RETHROW
*/

#ifndef DJINTERP_C_DJINTERP_CPP_H
#define DJINTERP_C_DJINTERP_CPP_H 1

// djinterp
#include "./djinterp.h"  // framework root
#include "../env/env.h"  // D_ENV_LANG_*, read by the floor and the kit
#include "../config/cfg_qualifiers.h"  // qualifier configuration
#include "../env/cpp/env_cpp98.h"         // D_ENV_CPP98_HAS_EXCEPTION
#include "../env/cpp/env_cpp_features.h"  // D_ENV_CPP_FEATURE_*

#if D_ENV_LANG_USING_CPP


//==============================================================================
// 1.  C++ KEYWORDS & NAMESPACE MACROS
//==============================================================================

// 1.1    C++ keywords
//------------------------------------------------------------------------------
// 1.1.1
// D_KEYWORD_CONCEPTS
//   keyword: resolves to `concepts`.
// Used to specify that a unit of code provides C++20 concept definitions.
#define D_KEYWORD_CONCEPTS          concepts

// 1.1.2
// D_KEYWORD_CPP
//   keyword: resolves to `cpp`.
// Used to specify that a unit of code pertains to the C++ standard.
#define D_KEYWORD_CPP               cpp

// 1.1.3
// D_KEYWORD_EXCEPTION
//   keyword: resolves to `exception`.
// Used to specify that a unit of code pertains to severe error-handling types;
// NS_EXCEPTION opens a namespace of this name.
#define D_KEYWORD_EXCEPTION         exception

// 1.1.4
// D_KEYWORD_PARADIGM
//   keyword: resolves to `paradigm`.
// Used to specify that a unit of code pertains to a pattern or software
// paradigm.
#define D_KEYWORD_PARADIGM          paradigm

// 1.1.5
// D_KEYWORD_STL
//   keyword: resolves to `stl`.
// Used to specify that a unit of code pertains to the STL (Standard Template
// Library) part of the C++ standard.
#define D_KEYWORD_STL               stl

// 1.1.6
// D_KEYWORD_TRAITS
//   keyword: resolves to `traits`.
// Used to specify that a unit of code uses template metaprogramming and SFINAE
// for compile-time logic.
#define D_KEYWORD_TRAITS            traits

// 1.1.7
// D_KEYWORD_USER_INTERFACE
//   keyword: resolves to `ui`.
// Used for the user-interface subsystem and its namespace (NS_UI).
#define D_KEYWORD_USER_INTERFACE    ui

// 1.2    Namespace macros
//------------------------------------------------------------------------------
// 1.2.1
// D_NAMESPACE
//   macro: wraps a block of code in a namespace with the name
// specified by parameter `NAME`.
#define D_NAMESPACE(NAME)           namespace NAME {

// 1.2.2
// NS_END
//   macro: namespace idiom; used to close any namespace. A bare `}`: the
// `;` it once carried is an empty declaration, which C++98 does not have
// (-pedantic rejects it there; C++11 added it).
#define NS_END                      }

// 1.2.3
// NS_CONCEPTS
//   namespace: the `concepts` namespace for C++20 concept definitions layered
// over a subsystem's trait surface.
#define NS_CONCEPTS                 D_NAMESPACE(D_KEYWORD_CONCEPTS)

// 1.2.4
// NS_CONTAINER
//   namespace: the `container` namespace for the container subsystem and its
// trait/concept surface.
#define NS_CONTAINER                D_NAMESPACE(D_KEYWORD_CONTAINER)

// 1.2.5
// NS_CSS
//   namespace: the `css` namespace: Cascading Style Sheets, in the css text
// module and the css parser.
#define NS_CSS                      D_NAMESPACE(D_KEYWORD_CSS)

// 1.2.6
// NS_DB
//   namespace: the `db` namespace, the root of the database layers. Nest it
// inside NS_DJINTERP and close it with NS_END; a vendor's namespace nests
// inside it.
#define NS_DB                       D_NAMESPACE(D_KEYWORD_DB)

// 1.2.7
// NS_DJINTERP
//   namespace: the `djinterp` top-level namespace, named by D_FRAMEWORK_NAME.
// Should be used as the top-level namespace of any and all modules within the
// djinterp tool-chain.
#define NS_DJINTERP                 D_NAMESPACE(D_FRAMEWORK_NAME)

// 1.2.8
// NS_EXCEPTION
//   namespace: the `exception` namespace for severe error-handling types and
// utilities.
#define NS_EXCEPTION                D_NAMESPACE(D_KEYWORD_EXCEPTION)

// 1.2.9
// NS_HTML
//   namespace: the `html` namespace: HyperText Markup Language.
#define NS_HTML                     D_NAMESPACE(D_KEYWORD_HTML)

// 1.2.10
// NS_INTERNAL
//   namespace: declares an `internal` namespace. Used to hide implementation
// details from regular use, such as "helper" types, structs and functions.
// Should be closed with `NS_END`.
#define NS_INTERNAL                 D_NAMESPACE(D_KEYWORD_INTERNAL)

// 1.2.11
// NS_INTERP
//   namespace: the `interp` namespace, the interpreter's. Should be closed with
// `NS_END`.
#define NS_INTERP                   D_NAMESPACE(D_KEYWORD_INTERP)

// 1.2.12
// NS_LESS
//   namespace: the `less` namespace: Less, the style-sheet language that
// compiles to CSS.
#define NS_LESS                     D_NAMESPACE(D_KEYWORD_LESS)

// 1.2.13
// NS_MARKDOWN
//   namespace: the `markdown` namespace: Markdown, the plain-text markup
// language.
#define NS_MARKDOWN                 D_NAMESPACE(D_KEYWORD_MARKDOWN)

// 1.2.14
// NS_MATH
//   namespace: the `math` namespace for mathematical utilities.
#define NS_MATH                     D_NAMESPACE(D_KEYWORD_MATH)

// 1.2.15
// NS_PARADIGM
//   namespace: resolves to `namespace paradigm {`. This namespace contains
// common software patterns or idioms.
#define NS_PARADIGM                 D_NAMESPACE(D_KEYWORD_PARADIGM)

// 1.2.16
// NS_PDF
//   namespace: the `pdf` namespace: the Portable Document Format's generation,
// layout, and output.
#define NS_PDF                      D_NAMESPACE(D_KEYWORD_PDF)

// 1.2.17
// NS_SASS
//   namespace: the `sass` namespace: Sass, the style-sheet language that
// compiles to CSS.
#define NS_SASS                     D_NAMESPACE(D_KEYWORD_SASS)

// 1.2.18
// NS_TEST
//   namespace: the `test` namespace for unit testing utilities.
#define NS_TEST                     D_NAMESPACE(D_KEYWORD_TEST)

// 1.2.19
// NS_TESTING
//   namespace: the `testing` namespace for holding unit tests.
#define NS_TESTING                  D_NAMESPACE(D_KEYWORD_TESTING)

// 1.2.20
// NS_TRAITS
//   namespace: the `traits` namespace for the compile-time trait surface of a
// subsystem (e.g. djinterp::container::traits).
#define NS_TRAITS                   D_NAMESPACE(D_KEYWORD_TRAITS)

// 1.2.21
// NS_UI
//   namespace: the `ui` namespace, the user-interface subsystem's.
#define NS_UI                       D_NAMESPACE(D_KEYWORD_USER_INTERFACE)

// 1.2.22
// NS_XML
//   namespace: the `xml` namespace: the Extensible Markup Language.
#define NS_XML                      D_NAMESPACE(D_KEYWORD_XML)


//==============================================================================
// 2.  QUALIFIER SUPPORT
//==============================================================================
// C++-only qualifiers and feature spellings. The storage / inlining qualifiers
// (D_STATIC, D_INLINE, D_STATIC_INLINE) are defined ONCE in djinterp.h for
// both languages and inherited here - not redefined, so there is no C vs. C++
// drift. Gates come from cfg_qualifiers.h.

// 2.1    Constexpr family
//------------------------------------------------------------------------------
// the compounds (order: static constexpr inline) are composed from D_STATIC /
// D_INLINE (from djinterp.h) and D_CONSTEXPR below; each honors its own
// toggle. D_CONSTEXPR is the family's floor: C++11's rules, under which a
// constexpr function is one return statement. A function whose body needs a
// later standard's rules takes that standard's level form (D_CONSTEXPR_CPP14,
// _CPP17, _CPP20, _CPP23): D_CONSTEXPR from the level up, and empty below, so
// D_CFG_TESTING_STRIP_CONSTEXPR strips them too. A level is the oldest
// standard whose rules the body meets; no spelling can choose it for the body.
// This is the kit's only definition of each: a module does not keep a private
// copy (decision 4.2). Valid in C++ because D_INLINE carries no `static` here.
// (The non-constexpr D_STATIC_INLINE lives in djinterp.h; djinterp.h gives C
// the family as fallbacks, empty or D_INLINE, for headers both languages
// compile.)

// 2.1.1
// D_CONSTEXPR
//   qualifier: `constexpr` from C++11, where the keyword exists; empty below,
// and when the config layer sets D_INTERNAL_QUAL_STRIP_CONSTEXPR (test
// instrumentation).
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR
        #if D_INTERNAL_QUAL_STRIP_CONSTEXPR
            #define D_CONSTEXPR             // stripped for test instrumentation
        #elif D_ENV_LANG_IS_CPP11_OR_HIGHER
            #define D_CONSTEXPR             constexpr
        #else
            #define D_CONSTEXPR
        #endif
    #endif  // D_CONSTEXPR
#endif

// 2.1.2
// D_STATIC_CONSTEXPR
//   qualifier: `static constexpr`, composed as D_STATIC D_CONSTEXPR.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_STATIC_CONSTEXPR
        #define D_STATIC_CONSTEXPR          D_STATIC D_CONSTEXPR
    #endif  // D_STATIC_CONSTEXPR
#endif

// 2.1.3
// D_CONSTEXPR_INLINE
//   qualifier: `constexpr inline`, composed as D_CONSTEXPR D_INLINE.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_INLINE
        #define D_CONSTEXPR_INLINE          D_CONSTEXPR D_INLINE
    #endif  // D_CONSTEXPR_INLINE
#endif

// 2.1.4
// D_STATIC_CONSTEXPR_INLINE
//   qualifier: `static constexpr inline`, composed as D_STATIC D_CONSTEXPR
// D_INLINE.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_STATIC_CONSTEXPR_INLINE
        #define D_STATIC_CONSTEXPR_INLINE   D_STATIC D_CONSTEXPR D_INLINE
    #endif  // D_STATIC_CONSTEXPR_INLINE
#endif

// 2.1.5
// D_CONSTEXPR_CPP14
//   qualifier: D_CONSTEXPR from C++14, empty below: for a function whose body
// needs C++14's relaxed constexpr (local variables, loops, more than one
// statement), which a C++11 constexpr function may not have.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP14
        #if D_ENV_LANG_IS_CPP14_OR_HIGHER
            #define D_CONSTEXPR_CPP14       D_CONSTEXPR
        #else
            #define D_CONSTEXPR_CPP14
        #endif
    #endif  // D_CONSTEXPR_CPP14
#endif

// 2.1.6
// D_CONSTEXPR_CPP17
//   qualifier: D_CONSTEXPR from C++17, empty below: for a function that is
// constant-evaluable only with C++17's additions (constexpr lambdas, the
// constexpr standard-library members it calls).
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP17
        #if D_ENV_LANG_IS_CPP17_OR_HIGHER
            #define D_CONSTEXPR_CPP17       D_CONSTEXPR
        #else
            #define D_CONSTEXPR_CPP17
        #endif
    #endif  // D_CONSTEXPR_CPP17
#endif

// 2.1.7
// D_CONSTEXPR_CPP20
//   qualifier: D_CONSTEXPR from C++20, empty below: for a function that needs
// C++20's constexpr language rules (virtual calls, try blocks, transient
// allocation, trivial default initialization, a changed union member). One
// that needs C++20's constexpr standard-library members tests their own
// __cpp_lib_ macros as well.
//   The level is met where the standard is C++20 or where the compiler's own
// constexpr reports C++20's: __cpp_constexpr at 201907L and
// __cpp_constexpr_dynamic_alloc at 201907L. 201907L, not SD-6's final
// 202002L, because a compiler with all of C++20's constexpr can report the
// earlier value: Clang through 20 does (P2493R0 moved the full set to 202002L
// after compilers had shipped). Neither source over-reports; either can lag.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP20
        #if ( (D_ENV_LANG_IS_CPP20_OR_HIGHER) ||                               \
              ( (D_ENV_CPP_FEATURE_LANG_CONSTEXPR_VAL >= 201907L) &&           \
                (D_ENV_CPP_FEATURE_LANG_CONSTEXPR_DYNAMIC_ALLOC_VAL >=         \
                     201907L) ) )
            #define D_CONSTEXPR_CPP20       D_CONSTEXPR
        #else
            #define D_CONSTEXPR_CPP20
        #endif
    #endif  // D_CONSTEXPR_CPP20
#endif

// 2.1.8
// D_CONSTEXPR_CPP23
//   qualifier: D_CONSTEXPR from C++23, empty below: for a function that needs
// C++23's constexpr language rules: goto and labels; a variable of static or
// thread storage, or of a non-literal type, on a path no constant evaluation
// takes; a static constexpr local a constant evaluation reads.
//   The level is met where the standard is C++23 or where __cpp_constexpr
// reports C++23's, 202211L: GCC 13 gives -std=c++23 a __cplusplus of 202100L,
// which env reads as C++20, while its constexpr is C++23's.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP23
        #if ( (D_ENV_LANG_IS_CPP23_OR_HIGHER) ||                               \
              (D_ENV_CPP_FEATURE_LANG_CONSTEXPR_VAL >= 202211L) )
            #define D_CONSTEXPR_CPP23       D_CONSTEXPR
        #else
            #define D_CONSTEXPR_CPP23
        #endif
    #endif  // D_CONSTEXPR_CPP23
#endif

// 2.1.9
// D_CONSTEXPR_REQ
//   qualifier: `constexpr` from C++11 in every build - the testing switch
// that strips D_CONSTEXPR (D_CFG_TESTING_STRIP_CONSTEXPR) leaves it alone -
// and `inline` below C++11. Only for a function a constant expression needs (a
// template argument, a static assertion, an array bound); everything else
// uses D_CONSTEXPR, so testing builds still run it at run time. The owner's
// ruling of 2026.10.03.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_REQ
        #if D_ENV_LANG_IS_CPP11_OR_HIGHER
            #define D_CONSTEXPR_REQ         constexpr
        #else
            #define D_CONSTEXPR_REQ         inline
        #endif
    #endif  // D_CONSTEXPR_REQ
#endif

// 2.1.10
// D_CONSTEXPR_CPP14_INLINE
//   qualifier: D_CONSTEXPR_CPP14 D_INLINE: a function defined in a header whose
// body needs C++14's rules (locals, loops, several statements). Below C++14
// the level form is empty and D_INLINE keeps the function inline, so two units
// that include the header still link; in C, djinterp.h makes it D_INLINE, so a
// header both languages compile spells it once.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP14_INLINE
        #define D_CONSTEXPR_CPP14_INLINE    D_CONSTEXPR_CPP14 D_INLINE
    #endif  // D_CONSTEXPR_CPP14_INLINE
#endif

// 2.1.11
// D_CONSTEXPR_CPP17_INLINE
//   qualifier: D_CONSTEXPR_CPP17 D_INLINE, as 2.1.10 is for C++14.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP17_INLINE
        #define D_CONSTEXPR_CPP17_INLINE    D_CONSTEXPR_CPP17 D_INLINE
    #endif  // D_CONSTEXPR_CPP17_INLINE
#endif

// 2.1.12
// D_CONSTEXPR_CPP20_INLINE
//   qualifier: D_CONSTEXPR_CPP20 D_INLINE, as 2.1.10 is for C++14.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP20_INLINE
        #define D_CONSTEXPR_CPP20_INLINE    D_CONSTEXPR_CPP20 D_INLINE
    #endif  // D_CONSTEXPR_CPP20_INLINE
#endif

// 2.1.13
// D_CONSTEXPR_CPP23_INLINE
//   qualifier: D_CONSTEXPR_CPP23 D_INLINE, as 2.1.10 is for C++14.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_CPP23_INLINE
        #define D_CONSTEXPR_CPP23_INLINE    D_CONSTEXPR_CPP23 D_INLINE
    #endif  // D_CONSTEXPR_CPP23_INLINE
#endif

// 2.2    Variable qualifiers
//------------------------------------------------------------------------------
//   `inline` is two features wearing one keyword, and they do not share a
// floor:
//
//     inline FUNCTION  - C++98. One merged definition of a function.
//     inline VARIABLE  - C++17. One merged definition of an OBJECT.
//
//   D_INLINE is the FUNCTION spelling and says so; it also carries
// always_inline, which is a function attribute. Put it on a variable and both
// halves are wrong at once: below C++17 the `inline` declares an inline
// variable the tier cannot express (a -Wc++17-extensions error under
// -pedantic-errors), and at 17 and above the attribute is discarded with
// -Wattributes. Not a gap in D_INLINE - the second feature simply had no
// spelling until now.

// 2.2.1
// D_INLINE_VAR
//   qualifier: one merged definition of a namespace-scope OBJECT across
// translation units. `inline` on C++17 and above; EMPTY below, and under a C
// compiler, so the spelling is safe to write unconditionally in a shared
// header exactly like D_EXTERN_C.
//
//   Empty is correct below 17 rather than a stand-in for one. A namespace-
// scope `const` / `constexpr` object already has INTERNAL linkage in C++, so
// dropping the `inline` yields one copy per TU that links cleanly and folds
// away. The only thing lost is address identity across TUs - measured, not
// assumed: &k differs between two TUs at 11 and 14 and matches at 17.
//   A variable TEMPLATE never needed this; its instantiations merge under
// vague linkage on their own, which is why is_self_v below takes plain
// D_CONSTEXPR.
#if ( !defined(D_INLINE_VAR) &&                                               \
      (D_INTERNAL_CFG_INLINE == 1) )
    #if D_ENV_LANG_IS_CPP17_OR_HIGHER
        #define D_INLINE_VAR                inline
    #else
        #define D_INLINE_VAR
    #endif
#endif

// 2.2.2
// D_CONSTEXPR_INLINE_VAR
//   qualifier: the variable counterpart of D_CONSTEXPR_INLINE - `constexpr
// inline` on C++17 and above, `static constexpr` below (`static const` below
// C++11). It is built on D_CONSTEXPR_VAR, so a testing build that strips
// D_CONSTEXPR leaves the object constant, as it leaves every constant object.
// Component order follows the kit's rule that the NAME lists components in
// emission order, as D_CONSTEXPR_INLINE already does.
//
//   FOR NON-TEMPLATE header constants only - option.hpp's arg_npos is the
// case. A variable TEMPLATE takes D_CONSTEXPR_VAR.
//
//   THE `static` BELOW 17. A namespace-scope const object has internal
// linkage in C++ already, so the `static` costs nothing, and it says so where
// D_INLINE_VAR is empty. It was load-bearing while the strip emptied this
// macro: `D_CONSTEXPR_INLINE_VAR int k = 7;` became a mutable `int k = 7;`
// with external linkage, and two units at c++14 failed to link without it.
//
//   `static constexpr` and `constexpr` have identical linkage at namespace
// scope, so the address behaviour documented at D_INLINE_VAR is unaffected -
// one copy per TU below 17, one merged object at 17 and above.
#if ( (D_INTERNAL_CFG_CONSTEXPR == 1) &&                                      \
      (D_INTERNAL_CFG_INLINE == 1) )
    #ifndef D_CONSTEXPR_INLINE_VAR
        #if D_ENV_LANG_IS_CPP17_OR_HIGHER
            #define D_CONSTEXPR_INLINE_VAR  D_CONSTEXPR_VAR D_INLINE_VAR
        #else
            #define D_CONSTEXPR_INLINE_VAR  D_STATIC D_CONSTEXPR_VAR
        #endif
    #endif  // D_CONSTEXPR_INLINE_VAR
#endif

// 2.2.3
// D_CONSTEXPR_VAR
//   qualifier: a compile-time constant OBJECT: `constexpr` from C++11, `const`
// below, where an integral static member or a namespace-scope constant with a
// constant initializer is still a constant expression. Never empty, and never
// stripped: D_CFG_TESTING_STRIP_CONSTEXPR strips functions, so that their
// bodies run at run time and can be instrumented, and an object has no body to
// run. Stripped to `const`, an initialized static member of a type that is not
// integral would be ill-formed in its class, and `D_CONSTEXPR_VAR const char*`
// would name const twice. What a constant object's initializer calls, a
// constant expression needs: it takes D_CONSTEXPR_REQ. Below C++11, where this
// is `const`, a pointer constant names its pointer type through an alias, so
// that the const lands on the pointer.
//       static D_CONSTEXPR_VAR std::size_t capacity = 16;
//   It adds no linkage of its own: a member writes `static`, and a header
// constant that should be one object from C++17 takes D_CONSTEXPR_INLINE_VAR.
#if (D_INTERNAL_CFG_CONSTEXPR == 1)
    #ifndef D_CONSTEXPR_VAR
        #if D_ENV_LANG_IS_CPP11_OR_HIGHER
            #define D_CONSTEXPR_VAR         constexpr
        #else
            #define D_CONSTEXPR_VAR         const
        #endif
    #endif  // D_CONSTEXPR_VAR
#endif

// 2.3    Template-parameter constraints
//------------------------------------------------------------------------------
// 2.3.1
// D_CONCEPT_PARAM
//   qualifier: writes a type-constraint on a template parameter where the
// tier supports one, and plain `typename` where it does not:
//
//     template<D_CONCEPT_PARAM(OverridePolicy) Policy,
//              typename                        Set>
//
//   WHY THIS IS ADDITIVE AND NOT A SECOND IMPLEMENTATION. The body of the
// template is identical either way; only the constraint token changes. At
// C++20 the compiler rejects a bad argument at the point of use with the
// concept's name in the message; below, the same program compiles to the same
// thing and a bad argument is diagnosed later, from inside. That is a
// difference in DIAGNOSTIC QUALITY, which D1 permits a higher tier to add.
//
//   THE ONE CASE WHERE IT WOULD NOT BE. Constraints participate in overload
// resolution and partial ordering, so if two entry points were distinguished
// ONLY by their constraints, eliding one would silently change which is
// selected - a behaviour change, and a D1 violation rather than an addition.
// Before using this macro, check that the constrained declarations are
// distinguished by their argument PATTERNS (as every current user is: alias
// templates, and class-template primary / partial-specialization pairs) and
// not by the constraint itself. Where they are not, the module states a floor
// instead.
//
//   Pair it with the trait behind the concept - every concept in this
// framework is the PascalCase face of one - so the contract can still be
// asserted below C++20 at whatever single point the parameter is actually
// consumed.
#ifndef D_CONCEPT_PARAM
    #if D_ENV_CPP_FEATURE_LANG_CONCEPTS
        #define D_CONCEPT_PARAM(Concept)    Concept
    #else
        #define D_CONCEPT_PARAM(Concept)    typename
    #endif
#endif  // D_CONCEPT_PARAM

// 2.4    C++11 feature spellings
//------------------------------------------------------------------------------
// each names a C++11 feature and spells it from C++11 up. Below C++11 it is
// empty, or a declaration with the same access and meaning, or - where no
// spelling keeps the meaning - absent, so a use is diagnosed at the level
// that cannot express it. The choices are the owner's decisions 3.1 to 3.3.

// 2.4.1
// D_NOEXCEPT
//   qualifier: the no-throw exception specification: `noexcept` from C++11,
// empty below (decision 3.1). `throw()` is not a spelling of it: it adds a
// run-time path to std::unexpected, can pessimise code, and is gone from
// C++20, while a C++98 build, without move semantics, gains nothing from the
// guarantee.
//   pre-definable: users may #define D_NOEXCEPT before including this header
// to override it.
#ifndef D_NOEXCEPT
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_NOEXCEPT                  noexcept
    #else
        #define D_NOEXCEPT
    #endif
#endif  // D_NOEXCEPT

// 2.4.2
// D_NOEXCEPT_IF
//   qualifier: the conditional exception specification, `noexcept(cond)`
// from C++11, empty below. One argument, so the macro needs no variadic macro
// and stays valid under ISO C++98 (decision 4.4). A condition with a
// top-level comma takes a second pair of parentheses, which `noexcept`
// accepts as they stand:
//       D_NOEXCEPT_IF((is_nothrow_pair<A, B>::value))
//   pre-definable.
#ifndef D_NOEXCEPT_IF
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_NOEXCEPT_IF(_cond)        noexcept(_cond)
    #else
        #define D_NOEXCEPT_IF(_cond)
    #endif
#endif  // D_NOEXCEPT_IF

// 2.4.3
// D_MOVE_ENABLED
//   constant: move-support flag: 1 from C++11, so a resource type can declare
// a move constructor and move assignment; 0 below, where rvalue references do
// not exist. Named for its use, so a resource type reads `#if D_MOVE_ENABLED`
// rather than restating a standard check at every ownership boundary.
//   pre-definable: 0 still asks a C++11 type to be non-movable as well as
// non-copyable.
#ifndef D_MOVE_ENABLED
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_MOVE_ENABLED              1
    #else
        #define D_MOVE_ENABLED              0
    #endif
#endif  // D_MOVE_ENABLED

// 2.4.4
// D_EXPLICIT_BOOL
//   qualifier: `explicit` on a bool conversion operator, so an object does
// not silently become an int in arithmetic. C++11 and up only: explicit
// conversion functions do not exist below, and an implicit `operator bool`
// is the very conversion this guards against, so below C++11 the macro is
// absent, and the operator with it (decision 3.2). A type gives its validity
// a named predicate (`is_valid()` style) at every level, and adds the
// operator from C++11:
//       #if D_ENV_LANG_IS_CPP11_OR_HIGHER
//           D_EXPLICIT_BOOL operator bool() const;
//       #endif
//   pre-definable.
#if ( !defined(D_EXPLICIT_BOOL) &&                                            \
      (D_ENV_LANG_IS_CPP11_OR_HIGHER) )
    #define D_EXPLICIT_BOOL                 explicit
#endif

// 2.4.5
// D_DELETED_FN
//   macro: marks a member that must not exist, taking the full declaration
// as its argument: `= delete` from C++11; below, the declaration alone, which
// the class never defines (decision 3.3). Write it in a private: section at
// every level, so access is the same on every tier:
//       private:
//           D_DELETED_FN(my_type(const my_type&))
//           D_DELETED_FN(my_type& operator=(const my_type&))
// From C++11 any use is a compile error naming the deleted function. Below,
// a use from outside the class is an access error at compile time, and one
// from inside the class or a friend a link error - the one difference, and
// why the C++11 spelling is used wherever it exists.
//   pre-definable.
#ifndef D_DELETED_FN
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_DELETED_FN(_decl)         _decl = delete;
    #else
        #define D_DELETED_FN(_decl)         _decl;
    #endif
#endif  // D_DELETED_FN

// 2.4.6
// D_DELETED_FN_MSG
//   macro: D_DELETED_FN with the reason the member must not exist, which the
// compiler then gives where the member is used: C++26's `= delete("reason")`
// at C++26, where the compiler has it
// (D_ENV_CPP_FEATURE_LANG_DELETED_FUNCTION); D_DELETED_FN's spelling
// elsewhere, the reason dropped. The level is required as well as the
// feature: Clang reports the feature below C++26, where -pedantic-errors
// refuses the syntax.
//       private:
//           D_DELETED_FN_MSG(my_type(const my_type&),
//                            "my_type owns its resource; move it instead")
//   pre-definable.
#ifndef D_DELETED_FN_MSG
    #if ( (D_ENV_LANG_IS_CPP26_OR_HIGHER) &&                                  \
          (D_ENV_CPP_FEATURE_LANG_DELETED_FUNCTION) )
        #define D_DELETED_FN_MSG(_decl, _msg) _decl = delete(_msg);
    #else
        #define D_DELETED_FN_MSG(_decl, _msg) D_DELETED_FN(_decl)
    #endif
#endif  // D_DELETED_FN_MSG

// 2.4.7
// D_NULLPTR
//   constant: the null pointer constant: `nullptr` from C++11; `0` below,
// which is C++98's. Write it only where a pointer is expected: `0` is an int,
// so an overload set taking both an integer and a pointer resolves
// differently below C++11.
//   pre-definable.
#ifndef D_NULLPTR
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_NULLPTR                   nullptr
    #else
        #define D_NULLPTR                   0
    #endif
#endif  // D_NULLPTR

// 2.4.8
// D_OVERRIDE
//   qualifier: `override` on a virtual function that must override one in a
// base, from C++11; empty below, where the override is unchecked but the same.
//   pre-definable.
#ifndef D_OVERRIDE
    #if D_ENV_LANG_IS_CPP11_OR_HIGHER
        #define D_OVERRIDE                  override
    #else
        #define D_OVERRIDE
    #endif
#endif  // D_OVERRIDE

// 2.5    Exceptions
//------------------------------------------------------------------------------
// what a header catches at a boundary an exception must not cross, a C
// callback's or a thread's, spelled so that the header also compiles where
// exceptions are off (-fno-exceptions, /EHs-c-). There nothing throws, so the
// guarded block runs as it stands and no handler does.
//       D_TRY
//       {
//           _writer(_bytes);
//       }
//       D_CATCH_ALL
//       {
//           return 0;
//       }

// 2.5.1
// D_TRY
//   macro: opens a guarded block: `try`; `if (true)` where exceptions are off.

// 2.5.2
// D_CATCH
//   macro: a handler for one type, after D_TRY's block: `catch (_type)`. The
// exception has no name in it, since where exceptions are off there is none.

// 2.5.3
// D_CATCH_ALL
//   macro: the last handler, for anything: `catch (...)`.

// 2.5.4
// D_RETHROW
//   macro: throws the caught exception on, from inside a handler: `throw`.
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
    #define D_TRY                           try
    #define D_CATCH(_type)                  catch (_type)
    #define D_CATCH_ALL                     catch (...)
    #define D_RETHROW                       throw
#else
    #define D_TRY                           if (true)
    #define D_CATCH(_type)                  else if (false)
    #define D_CATCH_ALL                     else
    #define D_RETHROW                       static_cast<void>(0)
#endif

#endif  // D_ENV_LANG_USING_CPP


#endif  // DJINTERP_C_DJINTERP_CPP_H

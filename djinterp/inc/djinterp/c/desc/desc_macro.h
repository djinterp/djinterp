/*******************************************************************************
* djinterp [desc]                                                   desc_macro.h
*
*   desc's macro layer: descriptions the preprocessor makes, as string
* literals, of what a type and the knobs fix. No code runs, so a description
* is a constant: a const array, a static_assert's message, a #pragma message,
* or a unit's text, so the run-time units and the macro layer share words.
*
*   A description is put together as a person says one: the determiner; the
* adjectives by kind - condition, size, quality, shape, then origin - the
* noun; what completes the noun; and remarks after it, each a sentence. Words
* of one kind are coordinate and take commas between them; words of
* different kinds take none: "a full fixed-size ordered tree". Each word's
* place says what goes before it, so nothing is joined and then changed.
*
*   Section 1 needs nothing but #if and D_CONCAT, so it is built in every
* language, C++98 included. The kit of section 2 needs variadic macros (C99,
* C++11), and is built on dmacro.h's tools: D_CONCAT, D_IIF, D_CHECK and
* D_PROBE.
* A word that a knob alone decides is better made with #if, as section 1's
* are, and then needs no kit.
*
* HOW TO USE
* ----------
*   D_DESC_MACRO_BUILD is desc's build in words, a string literal. Where the kit
* is built (D_DESC_MACRO_KIT), D_DESC_MACRO_SENTENCE puts a description's parts
* in a sentence's order, and D_DESC_MACRO_NAME, D_DESC_MACRO_WHEN and
* D_DESC_MACRO_PLURAL make its words.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Every description here
* is fixed when the program is compiled.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_MACRO (cfg_desc.h): whether the macro layer is built;
* D_CFG_DESC_AT_BUILD: whether desc's build is said by #pragma message as
* desc_units.c compiles.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_macro.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESC'S OWN BUILD
    ----------------
    1.  Rings and the build
         1.  D_DESC_MACRO_RING_*
              1.  D_DESC_MACRO_RING_0
              2.  D_DESC_MACRO_RING_1
              3.  D_DESC_MACRO_RING_2
              4.  D_DESC_MACRO_RING_3
         2.  D_DESC_MACRO_BUILD
2.  THE KIT
    -------
    1.  Tests and words
         1.  D_DESC_MACRO_KIT
         2.  D_DESC_MACRO_WHEN
         3.  D_DESC_MACRO_IS_ZERO
             D_DESC_MACRO_IS_ONE
              1.  D_DESC_MACRO_IS_ZERO
              2.  D_DESC_MACRO_IS_ONE
         4.  D_DESC_MACRO_PLURAL
    2.  Sentences and names
         1.  D_DESC_MACRO_SENTENCE
         2.  D_DESC_MACRO_NAME
*/

#ifndef DJINTERP_C_DESC_MACRO_H
#define DJINTERP_C_DESC_MACRO_H 1

// djinterp
#include "../dmacro_token.h"   // D_CONCAT, D_TOSTR: ISO C++98 included
#include "./desc_units.h"      // D_DESC_BUILT, the knobs


//==============================================================================
// 1.  DESC'S OWN BUILD
//==============================================================================

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_MACRO) )

// 1.1    Rings and the build
//------------------------------------------------------------------------------
// 1.1.1
// D_DESC_MACRO_RING_*
//   constants: the rings by name, for a description of a build.

// 1.1.1.1
// D_DESC_MACRO_RING_0
//   constant: the name ring by name, "name", for a description of a build.
#define D_DESC_MACRO_RING_0  "name"

// 1.1.1.2
// D_DESC_MACRO_RING_1
//   constant: the line ring by name, "line", for a description of a build.
#define D_DESC_MACRO_RING_1  "line"

// 1.1.1.3
// D_DESC_MACRO_RING_2
//   constant: the sentence ring by name, "sentence", for a description of a
// build.
#define D_DESC_MACRO_RING_2  "sentence"

// 1.1.1.4
// D_DESC_MACRO_RING_3
//   constant: the detailed ring by name, "detailed", for a description of a
// build.
#define D_DESC_MACRO_RING_3  "detailed"

// D_INTERNAL_DESC_MACRO_BITS
//   constant: the layers built, the nine bits of D_CFG_DESC_LAYERS_BUILT.
#define D_INTERNAL_DESC_MACRO_BITS  ((D_CFG_DESC_LAYERS_BUILT) & 0x1FF)

// D_INTERNAL_DESC_MACRO_HAS
//   macro: 1 when layer i is built.
// A macro, as the preprocessor works it out for the macros that write a
// description.
#define D_INTERNAL_DESC_MACRO_HAS(i)                                           \
    (((D_INTERNAL_DESC_MACRO_BITS >> (i)) & 1) != 0)

// D_INTERNAL_DESC_MACRO_BEFORE
//   macro: 1 when a layer before layer i is built.
// A macro, as the preprocessor works it out for the macros that write a
// description.
#define D_INTERNAL_DESC_MACRO_BEFORE(i)                                        \
    ((D_INTERNAL_DESC_MACRO_BITS & ((1 << (i)) - 1)) != 0)

// D_INTERNAL_DESC_MACRO_AFTER
//   macro: 1 when a layer after layer i is built.
// A macro, as the preprocessor works it out for the macros that write a
// description.
#define D_INTERNAL_DESC_MACRO_AFTER(i)                                         \
    ((D_INTERNAL_DESC_MACRO_BITS >> ((i) + 1)) != 0)

// D_INTERNAL_DESC_MACRO_LAYER_0
//   constant: the identity layer's words in the list of the layers built: "the
// identity" when built; else nothing.
#if !D_INTERNAL_DESC_MACRO_HAS(0)
    #define D_INTERNAL_DESC_MACRO_LAYER_0
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_0  "the identity"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_1
//   constant: the type layer's words in the list of the layers built: "the
// type" first, ", type" between, " and type" last; nothing when not built.
#if !D_INTERNAL_DESC_MACRO_HAS(1)
    #define D_INTERNAL_DESC_MACRO_LAYER_1
#elif !D_INTERNAL_DESC_MACRO_BEFORE(1)
    #define D_INTERNAL_DESC_MACRO_LAYER_1  "the type"
#elif D_INTERNAL_DESC_MACRO_AFTER(1)
    #define D_INTERNAL_DESC_MACRO_LAYER_1  ", type"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_1  " and type"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_2
//   constant: the state layer's words in the list of the layers built: "the
// state" first, ", state" between, " and state" last; nothing when not built.
#if !D_INTERNAL_DESC_MACRO_HAS(2)
    #define D_INTERNAL_DESC_MACRO_LAYER_2
#elif !D_INTERNAL_DESC_MACRO_BEFORE(2)
    #define D_INTERNAL_DESC_MACRO_LAYER_2  "the state"
#elif D_INTERNAL_DESC_MACRO_AFTER(2)
    #define D_INTERNAL_DESC_MACRO_LAYER_2  ", state"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_2  " and state"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_3
//   constant: the intent layer's words in the list of the layers built: "the
// intent" first, ", intent" between, " and intent" last; nothing when not
// built.
#if !D_INTERNAL_DESC_MACRO_HAS(3)
    #define D_INTERNAL_DESC_MACRO_LAYER_3
#elif !D_INTERNAL_DESC_MACRO_BEFORE(3)
    #define D_INTERNAL_DESC_MACRO_LAYER_3  "the intent"
#elif D_INTERNAL_DESC_MACRO_AFTER(3)
    #define D_INTERNAL_DESC_MACRO_LAYER_3  ", intent"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_3  " and intent"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_4
//   constant: the policy layer's words in the list of the layers built: "the
// policy" first, ", policy" between, " and policy" last; nothing when not
// built.
#if !D_INTERNAL_DESC_MACRO_HAS(4)
    #define D_INTERNAL_DESC_MACRO_LAYER_4
#elif !D_INTERNAL_DESC_MACRO_BEFORE(4)
    #define D_INTERNAL_DESC_MACRO_LAYER_4  "the policy"
#elif D_INTERNAL_DESC_MACRO_AFTER(4)
    #define D_INTERNAL_DESC_MACRO_LAYER_4  ", policy"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_4  " and policy"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_5
//   constant: the health layer's words in the list of the layers built: "the
// health" first, ", health" between, " and health" last; nothing when not
// built.
#if !D_INTERNAL_DESC_MACRO_HAS(5)
    #define D_INTERNAL_DESC_MACRO_LAYER_5
#elif !D_INTERNAL_DESC_MACRO_BEFORE(5)
    #define D_INTERNAL_DESC_MACRO_LAYER_5  "the health"
#elif D_INTERNAL_DESC_MACRO_AFTER(5)
    #define D_INTERNAL_DESC_MACRO_LAYER_5  ", health"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_5  " and health"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_6
//   constant: the provenance layer's words in the list of the layers built:
// "the provenance" first, ", provenance" between, " and provenance" last;
// nothing when not built.
#if !D_INTERNAL_DESC_MACRO_HAS(6)
    #define D_INTERNAL_DESC_MACRO_LAYER_6
#elif !D_INTERNAL_DESC_MACRO_BEFORE(6)
    #define D_INTERNAL_DESC_MACRO_LAYER_6  "the provenance"
#elif D_INTERNAL_DESC_MACRO_AFTER(6)
    #define D_INTERNAL_DESC_MACRO_LAYER_6  ", provenance"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_6  " and provenance"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_7
//   constant: the contents layer's words in the list of the layers built: "the
// contents" first, ", contents" between, " and contents" last; nothing when not
// built.
#if !D_INTERNAL_DESC_MACRO_HAS(7)
    #define D_INTERNAL_DESC_MACRO_LAYER_7
#elif !D_INTERNAL_DESC_MACRO_BEFORE(7)
    #define D_INTERNAL_DESC_MACRO_LAYER_7  "the contents"
#elif D_INTERNAL_DESC_MACRO_AFTER(7)
    #define D_INTERNAL_DESC_MACRO_LAYER_7  ", contents"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_7  " and contents"
#endif

// D_INTERNAL_DESC_MACRO_LAYER_8
//   constant: the cost layer's words in the list of the layers built: "the
// cost" first, " and cost" last; nothing when not built.
#if !D_INTERNAL_DESC_MACRO_HAS(8)
    #define D_INTERNAL_DESC_MACRO_LAYER_8
#elif !D_INTERNAL_DESC_MACRO_BEFORE(8)
    #define D_INTERNAL_DESC_MACRO_LAYER_8  "the cost"
#else
    #define D_INTERNAL_DESC_MACRO_LAYER_8  " and cost"
#endif

// D_INTERNAL_DESC_MACRO_LAYERS_NOUN
//   constant: " layer" after one layer built, " layers" after more.
#if (D_INTERNAL_DESC_MACRO_BITS & (D_INTERNAL_DESC_MACRO_BITS - 1)) == 0
    #define D_INTERNAL_DESC_MACRO_LAYERS_NOUN  " layer"
#else
    #define D_INTERNAL_DESC_MACRO_LAYERS_NOUN  " layers"
#endif

// D_INTERNAL_DESC_MACRO_LAYERS
//   constant: the layers built, in words: "no layer", "every layer", or their
// list, "the identity, type and state layers".
#if D_INTERNAL_DESC_MACRO_BITS == 0
    #define D_INTERNAL_DESC_MACRO_LAYERS  "no layer"
#elif D_INTERNAL_DESC_MACRO_BITS == 0x1FF
    #define D_INTERNAL_DESC_MACRO_LAYERS  "every layer"
#else
    #define D_INTERNAL_DESC_MACRO_LAYERS                                       \
        D_INTERNAL_DESC_MACRO_LAYER_0 D_INTERNAL_DESC_MACRO_LAYER_1            \
        D_INTERNAL_DESC_MACRO_LAYER_2 D_INTERNAL_DESC_MACRO_LAYER_3            \
        D_INTERNAL_DESC_MACRO_LAYER_4 D_INTERNAL_DESC_MACRO_LAYER_5            \
        D_INTERNAL_DESC_MACRO_LAYER_6 D_INTERNAL_DESC_MACRO_LAYER_7            \
        D_INTERNAL_DESC_MACRO_LAYER_8 D_INTERNAL_DESC_MACRO_LAYERS_NOUN
#endif

// D_INTERNAL_DESC_MACRO_UNITS
//   constant: the units built, in words: "No units are built", or the ring and
// the layers they are built to.
#if !D_CFG_DESC_UNITS
    #define D_INTERNAL_DESC_MACRO_UNITS                                        \
        "No units are built"
#else
    #define D_INTERNAL_DESC_MACRO_UNITS                                        \
        "Units are built to the "                                              \
        D_CONCAT(D_DESC_MACRO_RING_,                                           \
                 D_CFG_DESC_RING_MAX)                                          \
        " ring, in " D_INTERNAL_DESC_MACRO_LAYERS
#endif

// D_INTERNAL_DESC_MACRO_FACTS
//   constant: "; facts are derived", or "; facts are not built".
#if D_CFG_DESC_FACTS
    #define D_INTERNAL_DESC_MACRO_FACTS  "; facts are derived"
#else
    #define D_INTERNAL_DESC_MACRO_FACTS  "; facts are not built"
#endif

// D_INTERNAL_DESC_MACRO_ARTICLES
//   constant: "Articles are on", or "Articles are off".
#if D_CFG_DESC_ARTICLES
    #define D_INTERNAL_DESC_MACRO_ARTICLES "Articles are on"
#else
    #define D_INTERNAL_DESC_MACRO_ARTICLES "Articles are off"
#endif

// D_INTERNAL_DESC_MACRO_OPTIONS
//   constant: "options are read at run time", or "only the knobs decide".
#if D_CFG_DESC_OPTIONS
    #define D_INTERNAL_DESC_MACRO_OPTIONS  "options are read at run time"
#else
    #define D_INTERNAL_DESC_MACRO_OPTIONS  "only the knobs decide"
#endif

// 1.1.2
// D_DESC_MACRO_BUILD
//   constant: desc's own build, in sentences: "Units are built to the
// detailed ring, in every layer; facts are derived. Articles are on, and
// options are read at run time."
#define D_DESC_MACRO_BUILD                                                     \
    D_INTERNAL_DESC_MACRO_UNITS D_INTERNAL_DESC_MACRO_FACTS ". "               \
    D_INTERNAL_DESC_MACRO_ARTICLES ", and " D_INTERNAL_DESC_MACRO_OPTIONS "."

#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_MACRO


//==============================================================================
// 2.  THE KIT
//==============================================================================

// 2.1    Tests and words
//------------------------------------------------------------------------------
// 2.1.1
// D_DESC_MACRO_KIT
//   constant: 1 when the kit is built: desc and its macro knob are on, and
// the language has variadic macros: C99, or C++11. A C++98 compiler that has
// them as an extension still warns of each under -Wpedantic, so the kit
// goes by the language, not the compiler.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_MACRO)    &&                                                 \
      ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) ||                                     \
        ( !defined(__cplusplus) &&                                             \
          (D_ENV_LANG_IS_C99_OR_HIGHER) ) ) )
    #define D_DESC_MACRO_KIT 1
#else
    #define D_DESC_MACRO_KIT 0
#endif

#if D_DESC_MACRO_KIT

// dmacro.h's tools, which need variadic macros
#include "../dmacro.h"         // D_IIF, D_CHECK, D_PROBE

// 2.1.2
// D_DESC_MACRO_WHEN
//   macro: words when a bit, 0 or 1, is 1; else nothing. A bit a knob
// decides is made with #if D_DESC_BUILT(ring, layer).
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_DESC_MACRO_WHEN(bit, words)  D_IIF(bit)(words, )

// 2.1.3
// D_DESC_MACRO_IS_ZERO, D_DESC_MACRO_IS_ONE
//   macros: 1 when a plain number (64, not 64u) is 0, or 1; else 0. A probe
// the number names gives 1; any other, 0.
// A macro, as the preprocessor works it out for the macros that write a
// description.

// 2.1.3.1
// D_DESC_MACRO_IS_ZERO
//   macro: 1 when a plain number is 0; else 0.
#define D_DESC_MACRO_IS_ZERO(n)                                                \
    D_CHECK(D_CONCAT(D_INTERNAL_DESC_MACRO_ZERO_,                              \
                     n))

// 2.1.3.2
// D_DESC_MACRO_IS_ONE
//   macro: 1 when a plain number is 1; else 0.
#define D_DESC_MACRO_IS_ONE(n)                                                 \
    D_CHECK(D_CONCAT(D_INTERNAL_DESC_MACRO_ONE_,                               \
                     n))

// D_INTERNAL_DESC_MACRO_ZERO_0
//   constant: the probe D_DESC_MACRO_IS_ZERO finds for 0.
#define D_INTERNAL_DESC_MACRO_ZERO_0  D_PROBE(~)

// D_INTERNAL_DESC_MACRO_ONE_1
//   constant: the probe D_DESC_MACRO_IS_ONE finds for 1.
#define D_INTERNAL_DESC_MACRO_ONE_1  D_PROBE(~)

// 2.1.4
// D_DESC_MACRO_PLURAL
//   macro: the "s" a count of a plain number takes: "" for 1, "s" else.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_DESC_MACRO_PLURAL(n)                                                 \
    D_IIF(D_DESC_MACRO_IS_ONE(n))("", "s")

// 2.2    Sentences and names
//------------------------------------------------------------------------------
// 2.2.1
// D_DESC_MACRO_SENTENCE
//   macro: a description, its parts given in the order a person says them:
//     condition    how it is now:      (an, "empty")        or nothing
//     size         its size:           (a, "fixed-size")    or nothing
//     quality      its qualities:      (an, "immutable")    or nothing
//     shape        its arrangement:    (an, "ordered")      or nothing
//     origin       its origin, style:  (a, "Windows-style") or nothing
//     noun         what it is:         (a, "file tree"), always said
//     complements  what completes it:  ("mapping int to int") or nothing
//     remarks      sentences after it: ("It holds at most 8 keys.") or
//                                      nothing
//   An adjective part may hold several words, (a, "x")(a, "y"). The
// determiner, "a" or "an", is the first word's own.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_DESC_MACRO_SENTENCE(condition,                                       \
                              size,                                            \
                              quality,                                         \
                              shape,                                           \
                              origin,                                          \
                              noun,                                            \
                              complements,                                     \
                              remarks)                                         \
    D_INTERNAL_DESC_MACRO_JOIN(D_INTERNAL_DESC_MACRO_KIND(condition)           \
                               D_INTERNAL_DESC_MACRO_KIND(size)                \
                               D_INTERNAL_DESC_MACRO_KIND(quality)             \
                               D_INTERNAL_DESC_MACRO_KIND(shape)               \
                               D_INTERNAL_DESC_MACRO_KIND(origin)              \
                               D_INTERNAL_DESC_MACRO_NOUN noun)                \
    D_INTERNAL_DESC_MACRO_COMPLEMENTS(complements)                             \
    D_INTERNAL_DESC_MACRO_REMARKS(remarks)

// 2.2.2
// D_DESC_MACRO_NAME
//   macro: the name ring: the noun and what completes it, with no
// determiner: "binary radix tree mapping uint32_t to int".
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_DESC_MACRO_NAME(noun, complements)                                   \
    D_INTERNAL_DESC_MACRO_TEXT noun                                            \
    D_INTERNAL_DESC_MACRO_COMPLEMENTS(complements)

// D_INTERNAL_DESC_MACRO_KIND
//   macro: a kind's words, (a, "x")(a, "y"), each marked with what goes before
// it: a space before the first, a comma before the others.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_KIND(words)                                      \
    D_CONCAT(D_INTERNAL_DESC_MACRO_KIND_HEAD words,                            \
             _END)

// D_INTERNAL_DESC_MACRO_KIND_HEAD
//   macro: a kind's first word, marked with a space; it hands the next to
// KIND_A.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_KIND_HEAD(art, text)                             \
    (space, art, text) D_INTERNAL_DESC_MACRO_KIND_A

// D_INTERNAL_DESC_MACRO_KIND_A
//   macro: a kind's next word, marked with a comma; it hands the next to
// KIND_B.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_KIND_A(art, text)                                \
    (comma, art, text) D_INTERNAL_DESC_MACRO_KIND_B

// D_INTERNAL_DESC_MACRO_KIND_B
//   macro: as KIND_A, handing the next back to it, so that the words alternate
// between the two.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_KIND_B(art, text)                                \
    (comma, art, text) D_INTERNAL_DESC_MACRO_KIND_A

// D_INTERNAL_DESC_MACRO_KIND_HEAD_END
//   macro: nothing, where the list ends on KIND_HEAD.
#define D_INTERNAL_DESC_MACRO_KIND_HEAD_END

// D_INTERNAL_DESC_MACRO_KIND_A_END
//   macro: nothing, where the list ends on KIND_A.
#define D_INTERNAL_DESC_MACRO_KIND_A_END

// D_INTERNAL_DESC_MACRO_KIND_B_END
//   macro: nothing, where the list ends on KIND_B.
#define D_INTERNAL_DESC_MACRO_KIND_B_END

// D_INTERNAL_DESC_MACRO_NOUN
//   macro: the noun, marked with a space.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_NOUN(art, text)  (space, art, text)

// D_INTERNAL_DESC_MACRO_TEXT
//   macro: a word's text, without its article.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_TEXT(art, text)  text

// D_INTERNAL_DESC_MACRO_JOIN
//   macro: the marked words as text: the determiner, then each word after its
// mark.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_JOIN(words)                                      \
    D_CONCAT(D_INTERNAL_DESC_MACRO_JOIN_HEAD words,                            \
             _END)

// D_INTERNAL_DESC_MACRO_JOIN_HEAD
//   macro: the first word: its determiner, then its text; it hands the next to
// JOIN_A.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_JOIN_HEAD(mark, art, text)                       \
    D_INTERNAL_DESC_MACRO_DETERMINER(art) text D_INTERNAL_DESC_MACRO_JOIN_A

// D_INTERNAL_DESC_MACRO_JOIN_A
//   macro: the next word: its mark, then its text; it hands the next to JOIN_B.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_JOIN_A(mark, art, text)                          \
    D_INTERNAL_DESC_MACRO_MARK_##mark text D_INTERNAL_DESC_MACRO_JOIN_B

// D_INTERNAL_DESC_MACRO_JOIN_B
//   macro: as JOIN_A, handing the next back to it.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_JOIN_B(mark, art, text)                          \
    D_INTERNAL_DESC_MACRO_MARK_##mark text D_INTERNAL_DESC_MACRO_JOIN_A

// D_INTERNAL_DESC_MACRO_JOIN_HEAD_END
//   macro: nothing, where the list ends on JOIN_HEAD.
#define D_INTERNAL_DESC_MACRO_JOIN_HEAD_END

// D_INTERNAL_DESC_MACRO_JOIN_A_END
//   macro: nothing, where the list ends on JOIN_A.
#define D_INTERNAL_DESC_MACRO_JOIN_A_END

// D_INTERNAL_DESC_MACRO_JOIN_B_END
//   macro: nothing, where the list ends on JOIN_B.
#define D_INTERNAL_DESC_MACRO_JOIN_B_END

// D_INTERNAL_DESC_MACRO_MARK_space
//   constant: a space mark's text, " ".
#define D_INTERNAL_DESC_MACRO_MARK_space  " "

// D_INTERNAL_DESC_MACRO_MARK_comma
//   constant: a comma mark's text, ", ".
#define D_INTERNAL_DESC_MACRO_MARK_comma  ", "

// D_INTERNAL_DESC_MACRO_ART_a
//   constant: the article a's text, "a".
#define D_INTERNAL_DESC_MACRO_ART_a  "a"

// D_INTERNAL_DESC_MACRO_ART_an
//   constant: the article an's text, "an".
#define D_INTERNAL_DESC_MACRO_ART_an  "an"

// D_INTERNAL_DESC_MACRO_DETERMINER
//   macro: a word's article and a space, "a " or "an "; nothing when articles
// are off.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#if D_CFG_DESC_ARTICLES
    #define D_INTERNAL_DESC_MACRO_DETERMINER(art)                              \
        D_CONCAT(D_INTERNAL_DESC_MACRO_ART_,                                   \
                 art) " "
#else
    #define D_INTERNAL_DESC_MACRO_DETERMINER(art)
#endif

// D_INTERNAL_DESC_MACRO_COMPLEMENTS
//   macro: the complements after the noun: a space before the first, a comma
// before the others.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_COMPLEMENTS(texts)                               \
    D_CONCAT(D_INTERNAL_DESC_MACRO_COMPLEMENT_HEAD texts,                      \
             _END)

// D_INTERNAL_DESC_MACRO_COMPLEMENT_HEAD
//   macro: the first complement, after a space; it hands the next to
// COMPLEMENT_A.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_COMPLEMENT_HEAD(text)                            \
    " " text D_INTERNAL_DESC_MACRO_COMPLEMENT_A

// D_INTERNAL_DESC_MACRO_COMPLEMENT_A
//   macro: the next complement, after a comma; it hands the next to
// COMPLEMENT_B.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_COMPLEMENT_A(text)                               \
    ", " text D_INTERNAL_DESC_MACRO_COMPLEMENT_B

// D_INTERNAL_DESC_MACRO_COMPLEMENT_B
//   macro: as COMPLEMENT_A, handing the next back to it.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_COMPLEMENT_B(text)                               \
    ", " text D_INTERNAL_DESC_MACRO_COMPLEMENT_A

// D_INTERNAL_DESC_MACRO_COMPLEMENT_HEAD_END
//   macro: nothing, where the list ends on COMPLEMENT_HEAD.
#define D_INTERNAL_DESC_MACRO_COMPLEMENT_HEAD_END

// D_INTERNAL_DESC_MACRO_COMPLEMENT_A_END
//   macro: nothing, where the list ends on COMPLEMENT_A.
#define D_INTERNAL_DESC_MACRO_COMPLEMENT_A_END

// D_INTERNAL_DESC_MACRO_COMPLEMENT_B_END
//   macro: nothing, where the list ends on COMPLEMENT_B.
#define D_INTERNAL_DESC_MACRO_COMPLEMENT_B_END

// D_INTERNAL_DESC_MACRO_REMARKS
//   macro: the remarks after the rest, each a sentence of its own.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_REMARKS(texts)                                   \
    D_CONCAT(D_INTERNAL_DESC_MACRO_REMARK_HEAD texts,                          \
             _END)

// D_INTERNAL_DESC_MACRO_REMARK_HEAD
//   macro: the first remark, after ". ", which ends the sentence before it; it
// hands the next to REMARK_A.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_REMARK_HEAD(text)                                \
    ". " text D_INTERNAL_DESC_MACRO_REMARK_A

// D_INTERNAL_DESC_MACRO_REMARK_A
//   macro: the next remark, after a space; it hands the next to REMARK_B.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_REMARK_A(text)                                   \
    " " text D_INTERNAL_DESC_MACRO_REMARK_B

// D_INTERNAL_DESC_MACRO_REMARK_B
//   macro: as REMARK_A, handing the next back to it.
// A macro, so that the description is one string literal, written by the
// preprocessor.
#define D_INTERNAL_DESC_MACRO_REMARK_B(text)                                   \
    " " text D_INTERNAL_DESC_MACRO_REMARK_A

// D_INTERNAL_DESC_MACRO_REMARK_HEAD_END
//   macro: nothing, where the list ends on REMARK_HEAD.
#define D_INTERNAL_DESC_MACRO_REMARK_HEAD_END

// D_INTERNAL_DESC_MACRO_REMARK_A_END
//   macro: nothing, where the list ends on REMARK_A.
#define D_INTERNAL_DESC_MACRO_REMARK_A_END

// D_INTERNAL_DESC_MACRO_REMARK_B_END
//   macro: nothing, where the list ends on REMARK_B.
#define D_INTERNAL_DESC_MACRO_REMARK_B_END

#endif  // D_DESC_MACRO_KIT


#endif  // DJINTERP_C_DESC_MACRO_H

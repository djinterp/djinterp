/*******************************************************************************
* djinterp [c][desc]                                          cfg_desc_session.h
*
*   Configuration for c/desc: what a build of desc has, and the bounds it
* reads within. Each knob is a default that a build overrides with -D. A knob
* that leaves a part of desc out leaves its code and its text out of the
* binary; a session's style (desc_style.h), read at run time, chooses among
* what the knobs built.
*
*   targets:  c/desc/desc_session.h and its parts
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   Nothing to call: desc's headers include this file. Define a knob before
* that, or pass it with -D, to change its default.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. What is (tone, number
* forms, the serial comma, echo) is a session's style, in desc_style.h,
* whose defaults are the knobs of section 1.4. Every limit and every default
* desc has is a knob here (L61 A); types and widths are knobs only.
*
* CONFIGURATION
* -------------
*   The parts: D_CFG_DESC_ENABLED (1), D_CFG_DESC_ENGLISH (1),
* D_CFG_DESC_SUGGEST (1), D_CFG_DESC_SUGGEST_DISTANCE (2) and
* D_CFG_DESC_ECHO (1); a language's knob is D_CFG_DESC_ and its name, as
* scripts/gen_desc.py names it from res/desc/<tag>/language.def. The bounds:
* D_CFG_DESC_TOKENS (256), D_CFG_DESC_SLOTS (12), D_CFG_DESC_READINGS
* (8), D_CFG_DESC_NAME_WORDS (4), D_CFG_DESC_LEXICONS (16),
* D_CFG_DESC_BUDGET (4 MiB, the scratch a sentence may use),
* D_CFG_DESC_CATEGORIES (64), D_CFG_DESC_LEMMA_WORDS (6),
* D_CFG_DESC_LINE (1,024), D_CFG_DESC_EXPECTED (8),
* D_CFG_DESC_EVIDENCE (16), D_CFG_DESC_REPLY_TERMS (8),
* D_CFG_DESC_REPORT_TEXT (512) and D_CFG_DESC_CONTRACTIONS (4). The
* width: D_CFG_DESC_FEATURE_BITS (32 or 64, by default the narrowest the
* built languages need). The style's defaults: D_CFG_DESC_STYLE_*.
*
*
* path:      /inc/djinterp/config/c/desc/cfg_desc_session.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  The parts
         1.  D_CFG_DESC_ENABLED
         2.  D_CFG_DESC_ENGLISH
         3.  D_CFG_DESC_SUGGEST
         4.  D_CFG_DESC_SUGGEST_DISTANCE
         5.  D_CFG_DESC_ECHO
    2.  Bounds
         1.  D_CFG_DESC_TOKENS
         2.  D_CFG_DESC_SLOTS
         3.  D_CFG_DESC_READINGS
         4.  D_CFG_DESC_NAME_WORDS
         5.  D_CFG_DESC_LEXICONS
         6.  D_CFG_DESC_BUDGET
         7.  D_CFG_DESC_CATEGORIES
         8.  D_CFG_DESC_LEMMA_WORDS
         9.  D_CFG_DESC_LINE
        10.  D_CFG_DESC_EXPECTED
        11.  D_CFG_DESC_EVIDENCE
        12.  D_CFG_DESC_REPLY_TERMS
        13.  D_CFG_DESC_REPORT_TEXT
        14.  D_CFG_DESC_CONTRACTIONS
    3.  The width
         1.  D_CFG_DESC_FEATURE_BITS
    4.  The style's defaults
         1.  D_CFG_DESC_STYLE_TONE
         2.  D_CFG_DESC_STYLE_SERIAL
         3.  D_CFG_DESC_STYLE_COUNTS, D_CFG_DESC_STYLE_COUNTS_UPTO
         4.  D_CFG_DESC_STYLE_VALUES, D_CFG_DESC_STYLE_VALUES_UPTO
         5.  D_CFG_DESC_STYLE_START_WORDS
         6.  D_CFG_DESC_STYLE_CAPITALS, D_CFG_DESC_STYLE_MARKS
         7.  D_CFG_DESC_STYLE_GROUP
         8.  D_CFG_DESC_STYLE_ECHO
2.  VALIDATION
    ----------
    1.  Ranges
    2.  The style's defaults
*/

#ifndef DJINTERP_CONFIG_C_DESC_CFG_DESC_SESSION_H
#define DJINTERP_CONFIG_C_DESC_CFG_DESC_SESSION_H 1

#include "./cfg_desc.h"  // D_CFG_DESC_ENABLED

// djinterp
#include "../../cfg_common.h"  // D_CFG_NORM, user overrides


//==============================================================================
// 1.  KNOBS
//==============================================================================


// 1.1    The parts
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_DESC_ENABLED is cfg_desc.h's: 0 builds none of desc, the
// session included.

// 1.1.2
// D_CFG_DESC_ENGLISH
//   configuration: 1 builds the English pack (desc_en.h): its profile,
// morphology, numbers, core lexicon and core grammar. 1 by default.
#ifndef D_CFG_DESC_ENGLISH
    #define D_CFG_DESC_ENGLISH 1
#endif

// 1.1.3
// D_CFG_DESC_SUGGEST
//   configuration: 1 builds the suggestions a sentence not read is given
// ("Did you mean ...?"); 0 leaves them out, and a sentence not read says
// only where reading stopped. 1 by default.
#ifndef D_CFG_DESC_SUGGEST
    #define D_CFG_DESC_SUGGEST 1
#endif

// 1.1.4
// D_CFG_DESC_SUGGEST_DISTANCE
//   configuration: the most edits a suggestion may be from the word it
// replaces, by optimal string alignment (a swap of neighbours one edit); a
// word is also never suggested more than a third of its length away. 2 by
// default.
#ifndef D_CFG_DESC_SUGGEST_DISTANCE
    #define D_CFG_DESC_SUGGEST_DISTANCE 2
#endif

// 1.1.5
// D_CFG_DESC_ECHO
//   configuration: 1 builds echo, a style taken from what a reader saw: a
// reply written as its question was. 1 by default.
#ifndef D_CFG_DESC_ECHO
    #define D_CFG_DESC_ECHO 1
#endif


// 1.2    Bounds
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_DESC_TOKENS
//   configuration: the most tokens a sentence may have; a longer one is
// refused by name (D_DESC_TOO_LONG). 256 by default.
#ifndef D_CFG_DESC_TOKENS
    #define D_CFG_DESC_TOKENS 256
#endif

// 1.2.2
// D_CFG_DESC_SLOTS
//   configuration: the most slots a construction's pattern may have. A
// grammar with more is refused when loaded. 12 by default.
#ifndef D_CFG_DESC_SLOTS
    #define D_CFG_DESC_SLOTS 12
#endif

// 1.2.3
// D_CFG_DESC_READINGS
//   configuration: the most readings of one sentence kept, after equal
// meanings are merged. A sentence with more is still reported ambiguous,
// with the count it reached. 8 by default.
#ifndef D_CFG_DESC_READINGS
    #define D_CFG_DESC_READINGS 8
#endif

// 1.2.4
// D_CFG_DESC_NAME_WORDS
//   configuration: the most words a new name may have ("the opposing
// goalbox" has three). 4 by default.
#ifndef D_CFG_DESC_NAME_WORDS
    #define D_CFG_DESC_NAME_WORDS 4
#endif

// 1.2.5
// D_CFG_DESC_LEXICONS
//   configuration: the most lexicons a session reads through at once, its
// own included. 16 by default.
#ifndef D_CFG_DESC_LEXICONS
    #define D_CFG_DESC_LEXICONS 16
#endif

// 1.2.6
// D_CFG_DESC_BUDGET
//   configuration: the bytes one sentence's reading may use, its chart and
// its readings: the most its arena's regions hold together, as djinterp's
// arena counts its max_bytes (memory/arena.h), whose own knobs
// (D_CFG_ARENA_*) size and grow the regions. Past it the reading stops
// (D_DESC_BUDGET), and nothing the session holds is changed; a
// suggestion's trial reading has a budget of its own, as large. 0 means no
// bound. 4 MiB by default.
#ifndef D_CFG_DESC_BUDGET
    #define D_CFG_DESC_BUDGET 4194304
#endif

// 1.2.7
// D_CFG_DESC_CATEGORIES
//   configuration: the most categories (S, NP, CL, ...) a session's grammars
// name; a grammar that names more is refused when loaded. At most 64, since
// what each category may begin with is a set of 64 bits. 64 by default.
#ifndef D_CFG_DESC_CATEGORIES
    #define D_CFG_DESC_CATEGORIES 64
#endif

// 1.2.8
// D_CFG_DESC_LEMMA_WORDS
//   configuration: the most words a lemma may have ("no one" has two): a
// reading looks a word up by keys of at most that many tokens, and a lexicon
// line with a longer lemma is refused when loaded. 6 by default.
#ifndef D_CFG_DESC_LEMMA_WORDS
    #define D_CFG_DESC_LEMMA_WORDS 6
#endif

// 1.2.9
// D_CFG_DESC_LINE
//   configuration: one more than the most octets a grammar's line may have, its
// carried lines joined; a longer one is refused when loaded. 1,024 by default.
#ifndef D_CFG_DESC_LINE
    #define D_CFG_DESC_LINE 1024
#endif

// 1.2.10
// D_CFG_DESC_EXPECTED
//   configuration: the most things a sentence not read names as what was
// expected where reading stopped ("I expected a noun, ..."). 8 by default.
#ifndef D_CFG_DESC_EXPECTED
    #define D_CFG_DESC_EXPECTED 8
#endif

// 1.2.11
// D_CFG_DESC_EVIDENCE
//   configuration: the most constructions a reading records of how its sentence
// was written, which echo follows. 16 by default.
#ifndef D_CFG_DESC_EVIDENCE
    #define D_CFG_DESC_EVIDENCE 16
#endif

// 1.2.12
// D_CFG_DESC_REPLY_TERMS
//   configuration: the most terms a receiver's reply says; the stack does at
// most this many commands in one sequence. 8 by default.
#ifndef D_CFG_DESC_REPLY_TERMS
    #define D_CFG_DESC_REPLY_TERMS 8
#endif

// 1.2.13
// D_CFG_DESC_REPORT_TEXT
//   configuration: the octets of a report's message and a reply's why, its
// terminating 0 among them; a longer one is cut. 512 by default.
#ifndef D_CFG_DESC_REPORT_TEXT
    #define D_CFG_DESC_REPORT_TEXT 512
#endif

// 1.2.14
// D_CFG_DESC_CONTRACTIONS
//   configuration: the most contractions with more than one reading ("it's":
// it is or it has) that a sentence is read every way for (L30 B); past them,
// each is read its first way. A sentence is read at most 2 to this power
// times, more where a contraction has three readings. 4 by default.
#ifndef D_CFG_DESC_CONTRACTIONS
    #define D_CFG_DESC_CONTRACTIONS 4
#endif


// 1.3    The width
//------------------------------------------------------------------------------
// 1.3.1
// D_CFG_DESC_FEATURE_BITS
//   configuration: how wide the engine's feature word (dj_desc_features)
// is: 32 or 64. Every entry, form, slot and agreement holds one. Its default
// is the narrowest that holds every built language's word, which the
// languages' data decide: desc_layout.h, generated from them, sets it
// (D_DESC_FEATURE_BITS_NEEDED), and refuses a build that sets it narrower,
// or 64 where the build has no uint64_t. A width is a knob only (L10 A).


// 1.4    The style's defaults
//------------------------------------------------------------------------------
//   What d_desc_style_init gives a session's style (desc_style.h), which
// the session may change at run time. The values are desc_style.h's
// constants, given here by number.

// 1.4.1
// D_CFG_DESC_STYLE_TONE
//   configuration: 1 terse, 2 plain, 3 elegant (D_DESC_TONE_*). 2 by default.
#ifndef D_CFG_DESC_STYLE_TONE
    #define D_CFG_DESC_STYLE_TONE 2
#endif

// 1.4.2
// D_CFG_DESC_STYLE_SERIAL
//   configuration: the serial comma: 0 off, 1 on, 2 as the language's
// convention has it (D_DESC_SERIAL_*). 2 by default.
#ifndef D_CFG_DESC_STYLE_SERIAL
    #define D_CFG_DESC_STYLE_SERIAL 2
#endif

// 1.4.3
// D_CFG_DESC_STYLE_COUNTS
//   configuration: how a count is written: 0 in digits, 1 in words, 2 in words
// up to D_CFG_DESC_STYLE_COUNTS_UPTO and in digits past it
// (D_DESC_NUMBERS_*). 2 by default.
#ifndef D_CFG_DESC_STYLE_COUNTS
    #define D_CFG_DESC_STYLE_COUNTS 2
#endif
// D_CFG_DESC_STYLE_COUNTS_UPTO
//   configuration: the bound D_CFG_DESC_STYLE_COUNTS 2 writes in words up to.
// 9 by default.
#ifndef D_CFG_DESC_STYLE_COUNTS_UPTO
    #define D_CFG_DESC_STYLE_COUNTS_UPTO 9
#endif

// 1.4.4
// D_CFG_DESC_STYLE_VALUES
//   configuration: how a value is written, as D_CFG_DESC_STYLE_COUNTS has it.
// 0, in digits, by default.
#ifndef D_CFG_DESC_STYLE_VALUES
    #define D_CFG_DESC_STYLE_VALUES 0
#endif
// D_CFG_DESC_STYLE_VALUES_UPTO
//   configuration: its bound. 9 by default.
#ifndef D_CFG_DESC_STYLE_VALUES_UPTO
    #define D_CFG_DESC_STYLE_VALUES_UPTO 9
#endif

// 1.4.5
// D_CFG_DESC_STYLE_START_WORDS
//   configuration: 1 writes a count that starts a sentence in words. 1 by
// default.
#ifndef D_CFG_DESC_STYLE_START_WORDS
    #define D_CFG_DESC_STYLE_START_WORDS 1
#endif

// 1.4.6
// D_CFG_DESC_STYLE_CAPITALS
//   configuration: 1 starts a sentence with a capital. 1 by default.
#ifndef D_CFG_DESC_STYLE_CAPITALS
    #define D_CFG_DESC_STYLE_CAPITALS 1
#endif
// D_CFG_DESC_STYLE_MARKS
//   configuration: 1 ends a sentence with its mark. 1 by default.
#ifndef D_CFG_DESC_STYLE_MARKS
    #define D_CFG_DESC_STYLE_MARKS 1
#endif

// 1.4.7
// D_CFG_DESC_STYLE_GROUP
//   configuration: digit groups: 0 none, 1 from 1,000, 2 from 10,000, with the
// language's mark. 2 by default.
#ifndef D_CFG_DESC_STYLE_GROUP
    #define D_CFG_DESC_STYLE_GROUP 2
#endif

// 1.4.8
// D_CFG_DESC_STYLE_ECHO
//   configuration: 1 has d_desc_converse echo the conversation by default; it
// needs D_CFG_DESC_ECHO. 0 by default.
#ifndef D_CFG_DESC_STYLE_ECHO
    #define D_CFG_DESC_STYLE_ECHO 0
#endif


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1
// Ranges
#if (D_CFG_DESC_TOKENS < 8) || (D_CFG_DESC_TOKENS > 65535)
    #error "D_CFG_DESC_TOKENS must be 8 to 65535"
#endif
#if (D_CFG_DESC_SLOTS < 1) || (D_CFG_DESC_SLOTS > 32)
    #error "D_CFG_DESC_SLOTS must be 1 to 32"
#endif
#if (D_CFG_DESC_READINGS < 1) || (D_CFG_DESC_READINGS > 255)
    #error "D_CFG_DESC_READINGS must be 1 to 255"
#endif
#if (D_CFG_DESC_NAME_WORDS < 1) || (D_CFG_DESC_NAME_WORDS > 16)
    #error "D_CFG_DESC_NAME_WORDS must be 1 to 16"
#endif
#if (D_CFG_DESC_LEXICONS < 2) || (D_CFG_DESC_LEXICONS > 64)
    #error "D_CFG_DESC_LEXICONS must be 2 to 64"
#endif
#if (D_CFG_DESC_SUGGEST_DISTANCE < 1) || (D_CFG_DESC_SUGGEST_DISTANCE > 4)
    #error "D_CFG_DESC_SUGGEST_DISTANCE must be 1 to 4"
#endif
#if (D_CFG_DESC_CATEGORIES < 8) || (D_CFG_DESC_CATEGORIES > 64)
    #error "D_CFG_DESC_CATEGORIES must be 8 to 64"
#endif
#if (D_CFG_DESC_LEMMA_WORDS < 1) || (D_CFG_DESC_LEMMA_WORDS > 16)
    #error "D_CFG_DESC_LEMMA_WORDS must be 1 to 16"
#endif
#if (D_CFG_DESC_LINE < 128) || (D_CFG_DESC_LINE > 65536)
    #error "D_CFG_DESC_LINE must be 128 to 65536"
#endif
#if (D_CFG_DESC_EXPECTED < 1) || (D_CFG_DESC_EXPECTED > 32)
    #error "D_CFG_DESC_EXPECTED must be 1 to 32"
#endif
#if (D_CFG_DESC_EVIDENCE < 1) || (D_CFG_DESC_EVIDENCE > 255)
    #error "D_CFG_DESC_EVIDENCE must be 1 to 255"
#endif
#if (D_CFG_DESC_REPLY_TERMS < 1) || (D_CFG_DESC_REPLY_TERMS > 255)
    #error "D_CFG_DESC_REPLY_TERMS must be 1 to 255"
#endif
#if (D_CFG_DESC_REPORT_TEXT < 64) || (D_CFG_DESC_REPORT_TEXT > 65535)
    #error "D_CFG_DESC_REPORT_TEXT must be 64 to 65535"
#endif
#if (D_CFG_DESC_CONTRACTIONS < 0) || (D_CFG_DESC_CONTRACTIONS > 8)
    #error "D_CFG_DESC_CONTRACTIONS must be 0 to 8"
#endif
#if defined(D_CFG_DESC_FEATURE_BITS)
    #if (D_CFG_DESC_FEATURE_BITS != 32) && (D_CFG_DESC_FEATURE_BITS != 64)
        #error "D_CFG_DESC_FEATURE_BITS must be 32 or 64"
    #endif
#endif

// 2.2
// The style's defaults
#if (D_CFG_DESC_STYLE_TONE < 1) || (D_CFG_DESC_STYLE_TONE > 3)
    #error "D_CFG_DESC_STYLE_TONE must be 1 to 3"
#endif
#if (D_CFG_DESC_STYLE_SERIAL < 0) || (D_CFG_DESC_STYLE_SERIAL > 2)
    #error "D_CFG_DESC_STYLE_SERIAL must be 0 to 2"
#endif
#if (D_CFG_DESC_STYLE_COUNTS < 0) || (D_CFG_DESC_STYLE_COUNTS > 2)
    #error "D_CFG_DESC_STYLE_COUNTS must be 0 to 2"
#endif
#if (D_CFG_DESC_STYLE_VALUES < 0) || (D_CFG_DESC_STYLE_VALUES > 2)
    #error "D_CFG_DESC_STYLE_VALUES must be 0 to 2"
#endif
#if (D_CFG_DESC_STYLE_COUNTS_UPTO < 0) || (D_CFG_DESC_STYLE_VALUES_UPTO < 0)
    #error "D_CFG_DESC_STYLE_COUNTS_UPTO and _VALUES_UPTO must be 0 or more"
#endif
#if (D_CFG_DESC_STYLE_GROUP < 0) || (D_CFG_DESC_STYLE_GROUP > 2)
    #error "D_CFG_DESC_STYLE_GROUP must be 0 to 2"
#endif
#if (D_CFG_DESC_STYLE_ECHO != 0) && (D_CFG_DESC_ECHO == 0)
    #error "D_CFG_DESC_STYLE_ECHO needs D_CFG_DESC_ECHO"
#endif


#endif  // DJINTERP_CONFIG_C_DESC_CFG_DESC_SESSION_H

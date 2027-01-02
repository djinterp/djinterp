/*******************************************************************************
* djinterp [desc]                                             cfg_desc_session.h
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
* whose defaults are the knobs of section 1.4; and how a session parts a tie
* (desc_session.h, section 3.7; desc's djin, desc_options.h), whose defaults
* are the knobs of section 1.5; and how many phrases a verb's frame may list,
* which a lexicon, a pack and desc's djin may lower (section 1.2.20). Every
* limit and every default desc has is a knob here (L61 A); types and widths
* are knobs only.
*
* CONFIGURATION
* -------------
*   The D_CFG_DESC_* knobs, each described where it is defined below, with its
* default: the parts built (desc itself, English, French, suggestions, echo,
* and a language's knob, D_CFG_DESC_ and its name as desc_gen names it from
* res/desc/<tag>/language.def); the bounds a sentence, a session and a pack may
* reach; a verb's frames; the features' width; the style's defaults
* (D_CFG_DESC_STYLE_*); the ties' defaults; the tree whose lexicons desc's
* djin reads; the word form's limits (D_CFG_DESC_ELICIT_*, DS102 A); and what a
* domain's declarations may hold, and whether what was meant is said back
* (D_CFG_DESC_LOGIC_*, D_CFG_DESC_MEANT, DS99 A).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/desc/cfg_desc_session.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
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
         6.  D_CFG_DESC_FRENCH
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
         10. D_CFG_DESC_EXPECTED
         11. D_CFG_DESC_EVIDENCE
         12. D_CFG_DESC_REPLY_TERMS
         13. D_CFG_DESC_REPORT_TEXT
         14. D_CFG_DESC_CONTRACTIONS
         15. D_CFG_DESC_TIE_CHAIN
         16. D_CFG_DESC_PARTS
         17. D_CFG_DESC_PACKS
         18. D_CFG_DESC_PACK_*
         19. D_CFG_DESC_PARSERS
         20. D_CFG_DESC_FRAME_PHRASES
         21. D_CFG_DESC_FRAME_TEXT
         22. D_CFG_DESC_CLAUSE_PHRASES
    3.  The width
         1.  D_CFG_DESC_FEATURE_BITS
    4.  The style's defaults
         1.  D_CFG_DESC_STYLE_TONE
         2.  D_CFG_DESC_STYLE_SERIAL
         3.  D_CFG_DESC_STYLE_COUNTS
         4.  D_CFG_DESC_STYLE_COUNTS_UPTO
         5.  D_CFG_DESC_STYLE_VALUES
         6.  D_CFG_DESC_STYLE_VALUES_UPTO
         7.  D_CFG_DESC_STYLE_START_WORDS
         8.  D_CFG_DESC_STYLE_CAPITALS
         9.  D_CFG_DESC_STYLE_MARKS
         10. D_CFG_DESC_STYLE_GROUP
         11. D_CFG_DESC_STYLE_ECHO
         12. D_CFG_DESC_STYLE_SUMS
         13. D_CFG_DESC_STYLE_SPELLING
         14. D_CFG_DESC_STYLE_NAMED
         15. D_CFG_DESC_STYLE_ADDRESS
         16. D_CFG_DESC_STYLE_ASKING
    5.  The ties' defaults
         1.  D_CFG_DESC_TIES
         2.  D_CFG_DESC_TIE_RULES
         3.  D_CFG_DESC_TIE_OFFER
         4.  D_CFG_DESC_TIE_TEXT
    6.  The tree
         1.  D_CFG_DESC_TREE
         2.  D_CFG_DESC_TREE_TEXT
    7.  Asking which is meant
         1.  D_CFG_DESC_CLARIFY
         2.  D_CFG_DESC_CLARIFY_LIST
         3.  D_CFG_DESC_GROUP
    8.  The word form
         1.  D_CFG_DESC_ELICIT_CHOICES
         2.  D_CFG_DESC_ELICIT_LINES
         3.  D_CFG_DESC_LANGUAGE
    9.  One meaning for each fact
         1.  D_CFG_DESC_FOLD
    10. Reading
         1.  D_CFG_DESC_NOUN_IS
         2.  D_CFG_DESC_LR_EXACT
         3.  D_CFG_DESC_LR_BUDGET
    11. Checking a grammar
         1.  D_CFG_DESC_CHECK_ALL
         2.  D_CFG_DESC_GRAMMAR_STRICT
    12. What a sentence means to a domain
         1.  D_CFG_DESC_MEANT
         2.  D_CFG_DESC_LOGIC_KINDS
         3.  D_CFG_DESC_LOGIC_NOUNS
         4.  D_CFG_DESC_LOGIC_LINES
         5.  D_CFG_DESC_LOGIC_SAYINGS
2.  VALIDATION
    ----------
    1.  Ranges
    2.  The style's defaults
    3.  The ties' defaults
    4.  The tree
    5.  Asking which is meant
    6.  The word form
    7.  One meaning for each fact
    8.  Reading
    9.  Checking a grammar
    10. What a sentence means to a domain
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
// D_CFG_DESC_ENABLED
//   configuration: cfg_desc.h's, read here: 0 builds none of desc, the
// session included.

// 1.1.2
// D_CFG_DESC_ENGLISH
//   configuration: 1 builds English (desc_en.h): its profile, morphology,
// numbers, core lexicon and core grammar. 1 by default.
#ifndef D_CFG_DESC_ENGLISH
    #define D_CFG_DESC_ENGLISH 1
#endif  // D_CFG_DESC_ENGLISH

// 1.1.3
// D_CFG_DESC_SUGGEST
//   configuration: 1 builds the suggestions a sentence not read is given
// ("Did you mean ...?"); 0 leaves them out, and a sentence not read says
// only where reading stopped. 1 by default.
#ifndef D_CFG_DESC_SUGGEST
    #define D_CFG_DESC_SUGGEST 1
#endif  // D_CFG_DESC_SUGGEST

// 1.1.4
// D_CFG_DESC_SUGGEST_DISTANCE
//   configuration: the most edits a suggestion may be from the word it
// replaces, by optimal string alignment (a swap of neighbours one edit); a
// word is also never suggested more than a third of its length away. 2 by
// default.
#ifndef D_CFG_DESC_SUGGEST_DISTANCE
    #define D_CFG_DESC_SUGGEST_DISTANCE 2
#endif  // D_CFG_DESC_SUGGEST_DISTANCE

// 1.1.5
// D_CFG_DESC_ECHO
//   configuration: 1 builds echo, a style taken from what a reader saw: a
// reply written as its question was. 1 by default.
#ifndef D_CFG_DESC_ECHO
    #define D_CFG_DESC_ECHO 1
#endif  // D_CFG_DESC_ECHO

// 1.1.6
// D_CFG_DESC_FRENCH
//   configuration: 1 builds French (desc_fr.h): its profile, morphology,
// numbers, core lexicon and core grammar (DS120). 1 by default.
#ifndef D_CFG_DESC_FRENCH
    #define D_CFG_DESC_FRENCH 1
#endif  // D_CFG_DESC_FRENCH

// 1.2    Bounds
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_DESC_TOKENS
//   configuration: the most tokens a sentence may have; a longer one is
// refused by name (D_DESC_TOO_LONG). 256 by default.
#ifndef D_CFG_DESC_TOKENS
    #define D_CFG_DESC_TOKENS 256
#endif  // D_CFG_DESC_TOKENS

// 1.2.2
// D_CFG_DESC_SLOTS
//   configuration: the most slots a construction's pattern may have. A
// grammar with more is refused when loaded. 12 by default.
#ifndef D_CFG_DESC_SLOTS
    #define D_CFG_DESC_SLOTS 12
#endif  // D_CFG_DESC_SLOTS

// 1.2.3
// D_CFG_DESC_READINGS
//   configuration: the most readings of one sentence kept, after equal
// meanings are merged. A sentence with more is still reported ambiguous,
// with the count it reached. 8 by default.
#ifndef D_CFG_DESC_READINGS
    #define D_CFG_DESC_READINGS 8
#endif  // D_CFG_DESC_READINGS

// 1.2.4
// D_CFG_DESC_NAME_WORDS
//   configuration: the most words a new name may have ("the opposing
// goalbox" has three). 4 by default.
#ifndef D_CFG_DESC_NAME_WORDS
    #define D_CFG_DESC_NAME_WORDS 4
#endif  // D_CFG_DESC_NAME_WORDS

// 1.2.5
// D_CFG_DESC_LEXICONS
//   configuration: the most lexicons a session reads through at once, its
// own included. 16 by default.
#ifndef D_CFG_DESC_LEXICONS
    #define D_CFG_DESC_LEXICONS 16
#endif  // D_CFG_DESC_LEXICONS

// 1.2.6
// D_CFG_DESC_BUDGET
//   configuration: the bytes one sentence's reading may use, its chart and
// its readings: the most its arena's regions hold together, as djinterp's
// arena counts its max_bytes (memory/arena.h), whose own knobs
// (D_CFG_ARENA_*) size and grow the regions. Past it the reading stops
// (D_DESC_BUDGET), and nothing the session holds is changed; a
// suggestion's trial reading has a budget of its own, as large. 0 means no
// bound. 8 MiB by default: the chart reader's room for a sentence of 26 words
// in English's grammar of 1,100 constructions; step 5's parser takes far less.
#ifndef D_CFG_DESC_BUDGET
    #define D_CFG_DESC_BUDGET 8388608
#endif  // D_CFG_DESC_BUDGET

// 1.2.7
// D_CFG_DESC_CATEGORIES
//   configuration: the most categories (S, NP, CL, ...) a session's grammars
// name; a grammar that names more is refused when loaded. At most 128: what
// each category may begin with is a set of them, a bit each. 96 by default,
// French's core having some 70 (DS222 A).
#ifndef D_CFG_DESC_CATEGORIES
    #define D_CFG_DESC_CATEGORIES 96
#endif  // D_CFG_DESC_CATEGORIES

// 1.2.8
// D_CFG_DESC_LEMMA_WORDS
//   configuration: the most words a lemma may have ("no one" has two): a
// reading looks a word up by keys of at most that many tokens, and a lexicon
// line with a longer lemma is refused when loaded. 6 by default.
#ifndef D_CFG_DESC_LEMMA_WORDS
    #define D_CFG_DESC_LEMMA_WORDS 6
#endif  // D_CFG_DESC_LEMMA_WORDS

// 1.2.9
// D_CFG_DESC_LINE
//   configuration: one more than the most octets a grammar's line may have, its
// carried lines joined; a longer one is refused when loaded. 1,024 by default.
#ifndef D_CFG_DESC_LINE
    #define D_CFG_DESC_LINE 1024
#endif  // D_CFG_DESC_LINE

// 1.2.10
// D_CFG_DESC_EXPECTED
//   configuration: the most things a sentence not read names as what was
// expected where reading stopped ("I expected a noun, ..."). 8 by default.
#ifndef D_CFG_DESC_EXPECTED
    #define D_CFG_DESC_EXPECTED 8
#endif  // D_CFG_DESC_EXPECTED

// 1.2.11
// D_CFG_DESC_EVIDENCE
//   configuration: the most constructions a reading records of how its sentence
// was written, which echo follows. 16 by default.
#ifndef D_CFG_DESC_EVIDENCE
    #define D_CFG_DESC_EVIDENCE 16
#endif  // D_CFG_DESC_EVIDENCE

// 1.2.12
// D_CFG_DESC_REPLY_TERMS
//   configuration: the most terms a receiver's reply says; the stack does at
// most this many commands in one sequence. 8 by default.
#ifndef D_CFG_DESC_REPLY_TERMS
    #define D_CFG_DESC_REPLY_TERMS 8
#endif  // D_CFG_DESC_REPLY_TERMS

// 1.2.13
// D_CFG_DESC_REPORT_TEXT
//   configuration: the octets of a report's message and a reply's why, its
// terminating 0 among them; a longer one is cut. 512 by default.
#ifndef D_CFG_DESC_REPORT_TEXT
    #define D_CFG_DESC_REPORT_TEXT 512
#endif  // D_CFG_DESC_REPORT_TEXT

// 1.2.14
// D_CFG_DESC_CONTRACTIONS
//   configuration: the most contractions with more than one reading ("it's":
// it is or it has) that a sentence is read every way for (L30 B); past them,
// each is read its first way. A sentence is read at most 2 to this power
// times, more where a contraction has three readings. 4 by default.
#ifndef D_CFG_DESC_CONTRACTIONS
    #define D_CFG_DESC_CONTRACTIONS 4
#endif  // D_CFG_DESC_CONTRACTIONS

// 1.2.15
// D_CFG_DESC_TIE_CHAIN
//   configuration: the most rules a chain that parts a tie holds
// (desc_session.h, 3.7): a byte each, in every session and in desc's djin's
// text. 12, every rule once, by default.
#ifndef D_CFG_DESC_TIE_CHAIN
    #define D_CFG_DESC_TIE_CHAIN 12
#endif  // D_CFG_DESC_TIE_CHAIN

// 1.2.16
// D_CFG_DESC_PARTS
//   configuration: the most parts a reading records: each construction and
// list that read it, with where it stood (desc_session.h, dj_desc_part). The
// rules that part a tie by its parts read them; a reading of more records
// none, and those rules keep it with the rest. Twelve bytes each, in a
// buffer of each session's. 1,024 by default.
#ifndef D_CFG_DESC_PARTS
    #define D_CFG_DESC_PARTS 1024
#endif  // D_CFG_DESC_PARTS

// 1.2.17
// D_CFG_DESC_PACKS
//   configuration: the most packs a session holds at once (desc_pack.h).
// Each pack's lexicon is a layer, so a session's packs and the lexicons it
// uses besides, with its own and the core's, fit D_CFG_DESC_LEXICONS. 8 by
// default.
#ifndef D_CFG_DESC_PACKS
    #define D_CFG_DESC_PACKS 8
#endif  // D_CFG_DESC_PACKS

// 1.2.18
// D_CFG_DESC_PACK_*
//   configuration: what a pack may hold, when its loader is given no limits
// of its own (dj_desc_pack_limits). A pack is untrusted input; these bound
// what reading one costs.

// D_CFG_DESC_PACK_BYTES
//   configuration: its text's bytes. 1 MiB by default.
#ifndef D_CFG_DESC_PACK_BYTES
    #define D_CFG_DESC_PACK_BYTES 1048576
#endif  // D_CFG_DESC_PACK_BYTES

// D_CFG_DESC_PACK_LINES
//   configuration: its lines, every part's. 16,384 by default.
#ifndef D_CFG_DESC_PACK_LINES
    #define D_CFG_DESC_PACK_LINES 16384
#endif  // D_CFG_DESC_PACK_LINES

// D_CFG_DESC_PACK_ENTRIES
//   configuration: its lexicon's entries. 4,096 by default.
#ifndef D_CFG_DESC_PACK_ENTRIES
    #define D_CFG_DESC_PACK_ENTRIES 4096
#endif  // D_CFG_DESC_PACK_ENTRIES

// D_CFG_DESC_PACK_CONSTRUCTIONS
//   configuration: its grammar's constructions and expect lines. 512 by
// default.
#ifndef D_CFG_DESC_PACK_CONSTRUCTIONS
    #define D_CFG_DESC_PACK_CONSTRUCTIONS 512
#endif  // D_CFG_DESC_PACK_CONSTRUCTIONS

// D_CFG_DESC_PACK_MESSAGES
//   configuration: its messages. 256 by default.
#ifndef D_CFG_DESC_PACK_MESSAGES
    #define D_CFG_DESC_PACK_MESSAGES 256
#endif  // D_CFG_DESC_PACK_MESSAGES

// D_CFG_DESC_PACK_SENTENCES
//   configuration: its corpus's sentences. 1,024 by default.
#ifndef D_CFG_DESC_PACK_SENTENCES
    #define D_CFG_DESC_PACK_SENTENCES 1024
#endif  // D_CFG_DESC_PACK_SENTENCES

// 1.2.19
// D_CFG_DESC_PARSERS
//   configuration: how many parsers a session keeps, each the tables of a
// set of grammars it has read with, by the set's digest: a pack unloaded
// and loaded again, or a set read with lately, reads with no new tables.
// About 0.85 MB each for English's core and the stack's pack; making one
// takes about 54 ms. 1 to 16; 4 by default.
#ifndef D_CFG_DESC_PARSERS
    #define D_CFG_DESC_PARSERS 4
#endif  // D_CFG_DESC_PARSERS

// 1.2.20
// D_CFG_DESC_FRAME_PHRASES
//   configuration: the most phrases one frame of a verb's may list (DS26 A,
// DS67 A), and the most prepositions its refuses= may name: a lexicon line
// with more is refused as it is read, saying how many it lists. It sizes
// every frame desc reads, 24 bytes a phrase; a lexicon, a pack and desc's
// djin may each take fewer at run time (d_desc_lexicon_set_frame_phrases,
// dj_desc_pack_limits, desc.frame_phrases), never more. 1 to 255; 32 by
// default: English's core lists 17 at most (move, go and throw).
#ifndef D_CFG_DESC_FRAME_PHRASES
    #define D_CFG_DESC_FRAME_PHRASES 32
#endif  // D_CFG_DESC_FRAME_PHRASES

// 1.2.21
// D_CFG_DESC_FRAME_TEXT
//   configuration: the most bytes one frame's text may have; a longer frame
// is refused as it is read. At least 4 bytes a phrase of
// D_CFG_DESC_FRAME_PHRASES' ("a>b" and a space), and at most 4,095, since a
// lexicon written keeps one frame on the stack. 511 by default: 32 of
// English's longest prepositions, each marking itself, take 441.
#ifndef D_CFG_DESC_FRAME_TEXT
    #define D_CFG_DESC_FRAME_TEXT 511
#endif  // D_CFG_DESC_FRAME_TEXT

// 1.2.22
// D_CFG_DESC_CLAUSE_PHRASES
//   configuration: the most phrases one clause of a sentence may have and
// still be held to its verb's frames; a clause with more is not read so.
// About 48 bytes a phrase, twice over, while a clause is fitted. 1 to 255;
// 16 by default.
#ifndef D_CFG_DESC_CLAUSE_PHRASES
    #define D_CFG_DESC_CLAUSE_PHRASES 16
#endif  // D_CFG_DESC_CLAUSE_PHRASES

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
//   what d_desc_style_init gives a session's style (desc_style.h), which
// the session may change at run time. The values are desc_style.h's
// constants, given here by number.

// 1.4.1
// D_CFG_DESC_STYLE_TONE
//   configuration: 1 terse, 2 plain, 3 elegant (D_DESC_TONE_*). 2 by default.
#ifndef D_CFG_DESC_STYLE_TONE
    #define D_CFG_DESC_STYLE_TONE 2
#endif  // D_CFG_DESC_STYLE_TONE

// 1.4.2
// D_CFG_DESC_STYLE_SERIAL
//   configuration: the serial comma: 0 off, 1 on, 2 as the language's
// convention has it (D_DESC_SERIAL_*). 2 by default.
#ifndef D_CFG_DESC_STYLE_SERIAL
    #define D_CFG_DESC_STYLE_SERIAL 2
#endif  // D_CFG_DESC_STYLE_SERIAL

// 1.4.3
// D_CFG_DESC_STYLE_COUNTS
//   configuration: how a count is written: 0 in digits, 1 in words, 2 in words
// up to D_CFG_DESC_STYLE_COUNTS_UPTO and in digits past it
// (D_DESC_NUMBERS_*). 2 by default.
#ifndef D_CFG_DESC_STYLE_COUNTS
    #define D_CFG_DESC_STYLE_COUNTS 2
#endif  // D_CFG_DESC_STYLE_COUNTS

// 1.4.4
// D_CFG_DESC_STYLE_COUNTS_UPTO
//   configuration: the bound D_CFG_DESC_STYLE_COUNTS 2 writes in words up to.
// 9 by default.
#ifndef D_CFG_DESC_STYLE_COUNTS_UPTO
    #define D_CFG_DESC_STYLE_COUNTS_UPTO 9
#endif  // D_CFG_DESC_STYLE_COUNTS_UPTO

// 1.4.5
// D_CFG_DESC_STYLE_VALUES
//   configuration: how a value is written, as D_CFG_DESC_STYLE_COUNTS has it.
// 0, in digits, by default.
#ifndef D_CFG_DESC_STYLE_VALUES
    #define D_CFG_DESC_STYLE_VALUES 0
#endif  // D_CFG_DESC_STYLE_VALUES

// 1.4.6
// D_CFG_DESC_STYLE_VALUES_UPTO
//   configuration: the bound D_CFG_DESC_STYLE_VALUES 2 writes in words up to.
// 9 by default.
#ifndef D_CFG_DESC_STYLE_VALUES_UPTO
    #define D_CFG_DESC_STYLE_VALUES_UPTO 9
#endif  // D_CFG_DESC_STYLE_VALUES_UPTO

// 1.4.7
// D_CFG_DESC_STYLE_START_WORDS
//   configuration: 1 writes a count that starts a sentence in words. 1 by
// default.
#ifndef D_CFG_DESC_STYLE_START_WORDS
    #define D_CFG_DESC_STYLE_START_WORDS 1
#endif  // D_CFG_DESC_STYLE_START_WORDS

// 1.4.8
// D_CFG_DESC_STYLE_CAPITALS
//   configuration: 1 starts a sentence with a capital. 1 by default.
#ifndef D_CFG_DESC_STYLE_CAPITALS
    #define D_CFG_DESC_STYLE_CAPITALS 1
#endif  // D_CFG_DESC_STYLE_CAPITALS

// 1.4.9
// D_CFG_DESC_STYLE_MARKS
//   configuration: 1 ends a sentence with its mark. 1 by default.
#ifndef D_CFG_DESC_STYLE_MARKS
    #define D_CFG_DESC_STYLE_MARKS 1
#endif  // D_CFG_DESC_STYLE_MARKS

// 1.4.10
// D_CFG_DESC_STYLE_GROUP
//   configuration: digit groups: 0 none, 1 from 1,000, 2 from 10,000, with the
// language's mark. 2 by default.
#ifndef D_CFG_DESC_STYLE_GROUP
    #define D_CFG_DESC_STYLE_GROUP 2
#endif  // D_CFG_DESC_STYLE_GROUP

// 1.4.11
// D_CFG_DESC_STYLE_ECHO
//   configuration: 1 has d_desc_converse echo the conversation by default; it
// needs D_CFG_DESC_ECHO. 0 by default.
#ifndef D_CFG_DESC_STYLE_ECHO
    #define D_CFG_DESC_STYLE_ECHO 0
#endif  // D_CFG_DESC_STYLE_ECHO

// 1.4.12
// D_CFG_DESC_STYLE_SUMS
//   configuration: how a sum is said (desc_style.h's D_DESC_SUMS_*): 0 never
// leaning on which operator binds first ("2 plus the product of 3 and 4"),
// 1 leaning on it where written math does ("2 plus 3 times 4"). 0 by
// default.
#ifndef D_CFG_DESC_STYLE_SUMS
    #define D_CFG_DESC_STYLE_SUMS 0
#endif  // D_CFG_DESC_STYLE_SUMS

// 1.4.13
// D_CFG_DESC_STYLE_SPELLING
//   configuration: which spelling is written where a language has two
// (desc_style.h's D_DESC_SPELLING_*, DS115 C, DS173 A): 0 its own (British
// English's "-ise", French's i: "je paie"), 1 its other ("-ize" where it
// writes "-ise", Oxford's; French's y: "je paye"). 0 by default; a session's
// style may change it at run time. A session reads both whatever this says.
#ifndef D_CFG_DESC_STYLE_SPELLING
    #define D_CFG_DESC_STYLE_SPELLING 0
#endif  // D_CFG_DESC_STYLE_SPELLING

// 1.4.14
// D_CFG_DESC_STYLE_NAMED
//   configuration: how a reply names its receiver where a session has several
// (desc_style.h's D_DESC_NAMED_*, DS139 C): 0 by its name where it has one,
// "Todo is empty.", else by its place, "The first stack is empty."; 1 by its
// place always. 0 by default; a session's style may change it at run time.
#ifndef D_CFG_DESC_STYLE_NAMED
    #define D_CFG_DESC_STYLE_NAMED 0
#endif  // D_CFG_DESC_STYLE_NAMED

// 1.4.15
// D_CFG_DESC_STYLE_ADDRESS
//   configuration: how a command addresses its hearer, where a language has
// several ways (desc_style.h's D_DESC_ADDRESS_*, DS123 B): 0 formally, as
// French's vous ("empilez 5"); 1 familiarly, as its tu ("empile 5"), "you"
// said as the familiar word; 2 in the infinitive, as instructions are
// ("empiler 5"). 0 by default; a session's style may change it at run time.
// A language that has one way writes it whatever this says.
#ifndef D_CFG_DESC_STYLE_ADDRESS
    #define D_CFG_DESC_STYLE_ADDRESS 0
#endif  // D_CFG_DESC_STYLE_ADDRESS

// 1.4.16
// D_CFG_DESC_STYLE_ASKING
//   configuration: how a question is asked, where a language has several
// ways (desc_style.h's D_DESC_ASKING_*, DS123 B): 0 marked, as French's
// "est-ce que" ("est-ce que la pile est vide ?"); 1 inverted, its subject
// after its verb ("la pile est-elle vide ?"), where the language has an
// inverted line for the question, and marked where not. 0 by default; a
// session's style may change it at run time.
#ifndef D_CFG_DESC_STYLE_ASKING
    #define D_CFG_DESC_STYLE_ASKING 0
#endif  // D_CFG_DESC_STYLE_ASKING

// 1.5    The ties' defaults
//------------------------------------------------------------------------------
//   A tie is two readings or more that mean different things at the best
// cost. What a session does with one is a setting of its own
// (d_desc_set_ties) and of desc's djin (desc.ties, desc.tie_rules and
// desc.tie_offer), each defaulting to these (desc_session.h, 3.7).

// 1.5.1
// D_CFG_DESC_TIES
//   configuration: 1 has a session part a tie by its rules (DS5 A), and 0
// leave it, as before, to the receiver: a reading the receiver refuses is
// never acted on, and a tie it would accept two ways is refused as
// ambiguous. 1 by default.
#ifndef D_CFG_DESC_TIES
    #define D_CFG_DESC_TIES 1
#endif  // D_CFG_DESC_TIES

// 1.5.2
// D_CFG_DESC_TIE_RULES
//   configuration: the rules that part a tie, in order, as text: their names
// (near, far, fewer, more, shallow, deep, order, rank, known, heard,
// machine, first) joined by commas. Each keeps, of the readings still tied,
// the ones it likes best; a tie the rules leave is refused. "rank,near" by
// default (DS66 A): first the reading whose lines a grammar ranks first
// (rank=; the relations "greater than 5" and "between 1 and 5" over great's
// comparative and where a thing is), and no line of English's grammar is
// ranked but those, so the rest is near's: each phrase, clause and list
// goes with the nearest word that can take it.
#ifndef D_CFG_DESC_TIE_RULES
    #define D_CFG_DESC_TIE_RULES "rank,near"
#endif  // D_CFG_DESC_TIE_RULES

// 1.5.3
// D_CFG_DESC_TIE_OFFER
//   configuration: 1 has d_desc_offer offer a reading the rules set aside
// when every reading before it is refused; 0 never offers it, as if it were
// not read, so that the receiver's refusal of the reading the rules chose
// stands. 1 by default.
#ifndef D_CFG_DESC_TIE_OFFER
    #define D_CFG_DESC_TIE_OFFER 1
#endif  // D_CFG_DESC_TIE_OFFER

// 1.5.4
// D_CFG_DESC_TIE_TEXT
//   configuration: the bytes desc's djin keeps for desc.tie_rules' text, each
// source that sets it (a settings file, the environment, the command line)
// its own copy. 256 by default: every rule's name, joined, is 70.
#ifndef D_CFG_DESC_TIE_TEXT
    #define D_CFG_DESC_TIE_TEXT 256
#endif  // D_CFG_DESC_TIE_TEXT

// 1.6    The tree
//------------------------------------------------------------------------------
// 1.6.1
// D_CFG_DESC_TREE
//   configuration: the tree whose lexicons the sessions desc's djin makes
// read over the built-in ones, a folder holding res/desc/<tag>/ (DS51 B): its
// core.lex over the built-in core, and the words of its other .lex files
// that no core has. "" by default: none, the built-in lexicons alone.
// desc.tree sets it for a run.
#ifndef D_CFG_DESC_TREE
    #define D_CFG_DESC_TREE ""
#endif  // D_CFG_DESC_TREE

// 1.6.2
// D_CFG_DESC_TREE_TEXT
//   configuration: the bytes desc's djin keeps for desc.tree's path, each
// source that sets it (a settings file, the environment, the command line)
// its own copy. 2,048 by default: three paths of 600 bytes, with room.
#ifndef D_CFG_DESC_TREE_TEXT
    #define D_CFG_DESC_TREE_TEXT 2048
#endif  // D_CFG_DESC_TREE_TEXT

// 1.7    Asking which is meant
//------------------------------------------------------------------------------
//   what a session does when a sentence offered to several receivers could be
// about more than one of them, or reads two ways the tie rules leave (DS92 A;
// desc_session.h, 3.8). Each is the default its djin's variable (desc.clarify,
// desc.clarify_list) and its setter change.

// 1.7.1
// D_CFG_DESC_CLARIFY
//   configuration: 1 for a session to ask which is meant ("Do you mean todo or
// chores?") and take the next sentence as the answer; 0 to refuse, as a tie is
// refused, naming the possibilities. 0 by default: asking is chosen.
#ifndef D_CFG_DESC_CLARIFY
    #define D_CFG_DESC_CLARIFY 0
#endif  // D_CFG_DESC_CLARIFY

// 1.7.2
// D_CFG_DESC_CLARIFY_LIST
//   configuration: where a session asks, a question about fewer than this many
// is answered for each instead (DS93 A); a command is always asked about. 0
// by default: never.
#ifndef D_CFG_DESC_CLARIFY_LIST
    #define D_CFG_DESC_CLARIFY_LIST 0
#endif  // D_CFG_DESC_CLARIFY_LIST

// 1.7.3
// D_CFG_DESC_GROUP
//   configuration: the most receivers a question names, or a list answers for,
// and the most a sentence is remembered to have been about (DS95 A); a group's
// receivers past it are offered nothing. 16 by default.
#ifndef D_CFG_DESC_GROUP
    #define D_CFG_DESC_GROUP 16
#endif  // D_CFG_DESC_GROUP

// 1.8    The word form
//------------------------------------------------------------------------------
//   how much a language's questions may hold (desc_elicit.h): its choices
// for one question, and its lines of one kind (DS102 A).

// 1.8.1
// D_CFG_DESC_ELICIT_CHOICES
//   configuration: the most choices a question of the word form has, and the
// most sentences its check reads: a class's check asks its own sentences
// and those its other questions made. Each question the form gives holds
// this many choices, about 256 bytes each. 8 to 255; 64 by default: a
// noun's check reads 42 (DS97 A's sweep).
#ifndef D_CFG_DESC_ELICIT_CHOICES
    #define D_CFG_DESC_ELICIT_CHOICES 64
#endif  // D_CFG_DESC_ELICIT_CHOICES

// 1.8.2
// D_CFG_DESC_ELICIT_LINES
//   configuration: the most lines of one kind (choices, asks, phrases and so
// on) a language's questions may have; a language's file with more is
// refused as a form reads it. About 112 bytes a line of each of nine kinds,
// in every form. 64 to 4,096; 256 by default: English's questions have 93
// choices.
#ifndef D_CFG_DESC_ELICIT_LINES
    #define D_CFG_DESC_ELICIT_LINES 256
#endif  // D_CFG_DESC_ELICIT_LINES

// 1.8.3
// D_CFG_DESC_LANGUAGE
//   configuration: the language desc's djin makes its sessions on, and so
// the one `djinterp desc form` asks about a word in (DS127 A): 0 English by
// default, 1 French. desc.language and the command's --language set it for a
// run; a language not built is refused by name, and a knob that names one
// asks in English.
#ifndef D_CFG_DESC_LANGUAGE
    #define D_CFG_DESC_LANGUAGE 0
#endif  // D_CFG_DESC_LANGUAGE

// 1.9    One meaning for each fact
//------------------------------------------------------------------------------
//   A grammar's fold lines say a meaning that says a fact another way and the
// fact's one meaning (DS137 C; desc_session.h, 3.9). Writing folds always,
// but for what a style leaves out; reading folds as this says.

// 1.9.1
// D_CFG_DESC_FOLD
//   configuration: whether a session's readings fold a variant's meaning into
// its fact's: 1 by default, so a receiver sees one meaning for each fact; 0
// not, for a receiver that needs the form said. A session may change it at
// run time (d_desc_set_fold).
#ifndef D_CFG_DESC_FOLD
    #define D_CFG_DESC_FOLD 1
#endif  // D_CFG_DESC_FOLD

// 1.10   Reading
//------------------------------------------------------------------------------
//   How a session reads what is written more than one way.

// 1.10.1
// D_CFG_DESC_NOUN_IS
//   configuration: whether a word's 's reads as "is" as well as the
// possessive (DS149 A): 1 by default, so "the board's open" is the board
// being open, "is" the first way and the possessive the second, the grammar
// choosing; 0 the possessive alone. Never written. A session may change it
// at run time (d_desc_set_noun_is).
#ifndef D_CFG_DESC_NOUN_IS
    #define D_CFG_DESC_NOUN_IS 1
#endif  // D_CFG_DESC_NOUN_IS

// 1.10.2
// D_CFG_DESC_LR_EXACT
//   configuration: whether the reader's LALR(1) tables are built with the
// exact pass, a second build that marks which conflicts are the grammar's
// own (DS147 A): 0 by default, as a reading runs the same tables either way;
// 1 with it. The gate, desc_conflicts and a pack's check build IELR(1)'s
// tables, which need no such pass. A session may change it at run time
// (d_desc_set_lr_exact).
#ifndef D_CFG_DESC_LR_EXACT
    #define D_CFG_DESC_LR_EXACT 0
#endif  // D_CFG_DESC_LR_EXACT

// 1.10.3
// D_CFG_DESC_LR_BUDGET
//   configuration: the most LR items a table build's states may hold, all
// together (parsegen's max_items), so that a build stops there (DS142 C):
// past it, a session reads with the chart reader, which needs no tables, and
// its report says so (fallback). 0 by default: parsegen's own cap. A session
// may change it at run time (d_desc_set_lr_budget).
#ifndef D_CFG_DESC_LR_BUDGET
    #define D_CFG_DESC_LR_BUDGET 0
#endif  // D_CFG_DESC_LR_BUDGET

// 1.11   Checking a grammar
//------------------------------------------------------------------------------
//   How a pack's load and d_desc_check say what fails.

// 1.11.1
// D_CFG_DESC_CHECK_ALL
//   configuration: whether a refusal says each finding that fails, "; "
// between two, as many as fit and how many more: 1 by default, so a pack's
// update takes one run (DS154 C); 0 the first alone. A session may change it
// at run time (d_desc_set_check_all).
#ifndef D_CFG_DESC_CHECK_ALL
    #define D_CFG_DESC_CHECK_ALL 1
#endif  // D_CFG_DESC_CHECK_ALL

// 1.11.2
// D_CFG_DESC_GRAMMAR_STRICT
//   configuration: whether d_desc_grammar refuses a text whose lines make a
// conflict no line declares, as a pack's load does (DS142 C): 0 by default,
// so a host's grammar loads when core changes, and the first read's report
// counts the conflicts (undeclared) and d_desc_undeclared says them; 1
// refuses it, saying them. A session may change it at run time
// (d_desc_set_grammar_strict).
#ifndef D_CFG_DESC_GRAMMAR_STRICT
    #define D_CFG_DESC_GRAMMAR_STRICT 0
#endif  // D_CFG_DESC_GRAMMAR_STRICT

// 1.12   What a sentence means to a domain
//------------------------------------------------------------------------------
//   A domain's declarations read each sentence that means one thing into one
// logic form, said as its one sentence (DS99 A; desc_logic.h).

// 1.12.1
// D_CFG_DESC_MEANT
//   configuration: whether a sentence said otherwise than its form's one
// sentence is said back as it, before the reply, "(I read that as: Push 5 onto
// the stack.)": 0 by default; 1 says it. A session may change it at run time
// (d_desc_set_meant).
#ifndef D_CFG_DESC_MEANT
    #define D_CFG_DESC_MEANT 0
#endif  // D_CFG_DESC_MEANT

// 1.12.2
// D_CFG_DESC_LOGIC_KINDS
//   configuration: the most kinds a domain declares. 1 to 255; 48 by default.
#ifndef D_CFG_DESC_LOGIC_KINDS
    #define D_CFG_DESC_LOGIC_KINDS 48
#endif  // D_CFG_DESC_LOGIC_KINDS

// 1.12.3
// D_CFG_DESC_LOGIC_NOUNS
//   configuration: the most nouns a kind has: "a number, an item, a thing" is
// three. 1 to 255; 8 by default.
#ifndef D_CFG_DESC_LOGIC_NOUNS
    #define D_CFG_DESC_LOGIC_NOUNS 8
#endif  // D_CFG_DESC_LOGIC_NOUNS

// 1.12.4
// D_CFG_DESC_LOGIC_LINES
//   configuration: the most lines a domain's declarations have. 512 by default.
#ifndef D_CFG_DESC_LOGIC_LINES
    #define D_CFG_DESC_LOGIC_LINES 512
#endif  // D_CFG_DESC_LOGIC_LINES

// 1.12.5
// D_CFG_DESC_LOGIC_SAYINGS
//   configuration: the most templates its lines make, each [words] left out or
// not and each {a|b} its own. 2,048 by default.
#ifndef D_CFG_DESC_LOGIC_SAYINGS
    #define D_CFG_DESC_LOGIC_SAYINGS 2048
#endif  // D_CFG_DESC_LOGIC_SAYINGS


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Ranges
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_TOKENS < 8) ||                                               \
      (D_CFG_DESC_TOKENS > 65535) )
    #error "D_CFG_DESC_TOKENS must be 8 to 65535"
#endif
#if ( (D_CFG_DESC_SLOTS < 1) ||                                                \
      (D_CFG_DESC_SLOTS > 32) )
    #error "D_CFG_DESC_SLOTS must be 1 to 32"
#endif
#if ( (D_CFG_DESC_READINGS < 1) ||                                             \
      (D_CFG_DESC_READINGS > 255) )
    #error "D_CFG_DESC_READINGS must be 1 to 255"
#endif
#if ( (D_CFG_DESC_NAME_WORDS < 1) ||                                           \
      (D_CFG_DESC_NAME_WORDS > 16) )
    #error "D_CFG_DESC_NAME_WORDS must be 1 to 16"
#endif
#if ( (D_CFG_DESC_LEXICONS < 2) ||                                             \
      (D_CFG_DESC_LEXICONS > 64) )
    #error "D_CFG_DESC_LEXICONS must be 2 to 64"
#endif
#if ( (D_CFG_DESC_SUGGEST_DISTANCE < 1) ||                                     \
      (D_CFG_DESC_SUGGEST_DISTANCE > 4) )
    #error "D_CFG_DESC_SUGGEST_DISTANCE must be 1 to 4"
#endif
#if ( (D_CFG_DESC_CATEGORIES < 8) ||                                           \
      (D_CFG_DESC_CATEGORIES > 128) )
    #error "D_CFG_DESC_CATEGORIES must be 8 to 128"
#endif
#if ( (D_CFG_DESC_LEMMA_WORDS < 1) ||                                          \
      (D_CFG_DESC_LEMMA_WORDS > 16) )
    #error "D_CFG_DESC_LEMMA_WORDS must be 1 to 16"
#endif
#if ( (D_CFG_DESC_LINE < 128) ||                                               \
      (D_CFG_DESC_LINE > 65536) )
    #error "D_CFG_DESC_LINE must be 128 to 65536"
#endif
#if ( (D_CFG_DESC_EXPECTED < 1) ||                                             \
      (D_CFG_DESC_EXPECTED > 32) )
    #error "D_CFG_DESC_EXPECTED must be 1 to 32"
#endif
#if ( (D_CFG_DESC_EVIDENCE < 1) ||                                             \
      (D_CFG_DESC_EVIDENCE > 255) )
    #error "D_CFG_DESC_EVIDENCE must be 1 to 255"
#endif
#if ( (D_CFG_DESC_REPLY_TERMS < 1) ||                                          \
      (D_CFG_DESC_REPLY_TERMS > 255) )
    #error "D_CFG_DESC_REPLY_TERMS must be 1 to 255"
#endif
#if ( (D_CFG_DESC_REPORT_TEXT < 64) ||                                         \
      (D_CFG_DESC_REPORT_TEXT > 65535) )
    #error "D_CFG_DESC_REPORT_TEXT must be 64 to 65535"
#endif
#if ( (D_CFG_DESC_CONTRACTIONS < 0) ||                                         \
      (D_CFG_DESC_CONTRACTIONS > 8) )
    #error "D_CFG_DESC_CONTRACTIONS must be 0 to 8"
#endif
#if ( (D_CFG_DESC_TIE_CHAIN < 1) ||                                            \
      (D_CFG_DESC_TIE_CHAIN > 32) )
    #error "D_CFG_DESC_TIE_CHAIN must be 1 to 32"
#endif
#if ( (D_CFG_DESC_PARTS < 16) ||                                               \
      (D_CFG_DESC_PARTS > 65535) )
    #error "D_CFG_DESC_PARTS must be 16 to 65535"
#endif
#if ( (D_CFG_DESC_PACKS < 1) ||                                                \
      (D_CFG_DESC_PACKS > D_CFG_DESC_LEXICONS - 2) )
    #error "D_CFG_DESC_PACKS must be 1 to D_CFG_DESC_LEXICONS - 2"
#endif
#if ( (D_CFG_DESC_PARSERS < 1) ||                                              \
      (D_CFG_DESC_PARSERS > 16) )
    #error "D_CFG_DESC_PARSERS must be 1 to 16"
#endif
#if ( (D_CFG_DESC_FRAME_PHRASES < 1) ||                                        \
      (D_CFG_DESC_FRAME_PHRASES > 255) )
    #error "D_CFG_DESC_FRAME_PHRASES must be 1 to 255"
#endif
#if ( (D_CFG_DESC_FRAME_TEXT < 4 * D_CFG_DESC_FRAME_PHRASES) ||                \
      (D_CFG_DESC_FRAME_TEXT > 4095) )
    #error "D_CFG_DESC_FRAME_TEXT must be 4 * D_CFG_DESC_FRAME_PHRASES to 4095"
#endif
#if ( (D_CFG_DESC_CLAUSE_PHRASES < 1) ||                                       \
      (D_CFG_DESC_CLAUSE_PHRASES > 255) )
    #error "D_CFG_DESC_CLAUSE_PHRASES must be 1 to 255"
#endif
#if ( (D_CFG_DESC_PACK_BYTES < 1024)       ||                                  \
      (D_CFG_DESC_PACK_LINES < 16)         ||                                  \
      (D_CFG_DESC_PACK_ENTRIES < 1)        ||                                  \
      (D_CFG_DESC_PACK_CONSTRUCTIONS < 1)  ||                                  \
      (D_CFG_DESC_PACK_MESSAGES < 1)       ||                                  \
      (D_CFG_DESC_PACK_SENTENCES < 1) )
    #error "D_CFG_DESC_PACK_* must be at least 1 (bytes 1024, lines 16)"
#endif
#if defined(D_CFG_DESC_FEATURE_BITS)
    #if ( (D_CFG_DESC_FEATURE_BITS != 32) &&                                   \
          (D_CFG_DESC_FEATURE_BITS != 64) )
        #error "D_CFG_DESC_FEATURE_BITS must be 32 or 64"
    #endif
#endif

// 2.2    The style's defaults
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_STYLE_TONE < 1) ||                                           \
      (D_CFG_DESC_STYLE_TONE > 3) )
    #error "D_CFG_DESC_STYLE_TONE must be 1 to 3"
#endif
#if ( (D_CFG_DESC_STYLE_SERIAL < 0) ||                                         \
      (D_CFG_DESC_STYLE_SERIAL > 2) )
    #error "D_CFG_DESC_STYLE_SERIAL must be 0 to 2"
#endif
#if ( (D_CFG_DESC_STYLE_COUNTS < 0) ||                                         \
      (D_CFG_DESC_STYLE_COUNTS > 2) )
    #error "D_CFG_DESC_STYLE_COUNTS must be 0 to 2"
#endif
#if ( (D_CFG_DESC_STYLE_VALUES < 0) ||                                         \
      (D_CFG_DESC_STYLE_VALUES > 2) )
    #error "D_CFG_DESC_STYLE_VALUES must be 0 to 2"
#endif
#if ( (D_CFG_DESC_STYLE_COUNTS_UPTO < 0) ||                                    \
      (D_CFG_DESC_STYLE_VALUES_UPTO < 0) )
    #error "D_CFG_DESC_STYLE_COUNTS_UPTO and _VALUES_UPTO must be 0 or more"
#endif
#if ( (D_CFG_DESC_STYLE_GROUP < 0) ||                                          \
      (D_CFG_DESC_STYLE_GROUP > 2) )
    #error "D_CFG_DESC_STYLE_GROUP must be 0 to 2"
#endif
#if ( (D_CFG_DESC_STYLE_ECHO != 0) &&                                          \
      (D_CFG_DESC_ECHO == 0) )
    #error "D_CFG_DESC_STYLE_ECHO needs D_CFG_DESC_ECHO"
#endif
#if ( (D_CFG_DESC_STYLE_SUMS != 0) &&                                          \
      (D_CFG_DESC_STYLE_SUMS != 1) )
    #error "D_CFG_DESC_STYLE_SUMS must be 0 or 1"
#endif
#if ( (D_CFG_DESC_STYLE_SPELLING != 0) &&                                      \
      (D_CFG_DESC_STYLE_SPELLING != 1) )
    #error "D_CFG_DESC_STYLE_SPELLING must be 0 or 1"
#endif
#if ( (D_CFG_DESC_STYLE_NAMED != 0) &&                                         \
      (D_CFG_DESC_STYLE_NAMED != 1) )
    #error "D_CFG_DESC_STYLE_NAMED must be 0 or 1"
#endif
#if ( (D_CFG_DESC_STYLE_ADDRESS < 0) ||                                        \
      (D_CFG_DESC_STYLE_ADDRESS > 2) )
    #error "D_CFG_DESC_STYLE_ADDRESS must be 0, 1 or 2"
#endif
#if ( (D_CFG_DESC_STYLE_ASKING != 0) &&                                        \
      (D_CFG_DESC_STYLE_ASKING != 1) )
    #error "D_CFG_DESC_STYLE_ASKING must be 0 or 1"
#endif

// 2.3    The ties' defaults
//------------------------------------------------------------------------------
//   the rules' text is checked as a session is made (d_desc_ties_default),
// since the preprocessor cannot read a string.
#if ( (D_CFG_DESC_TIES != 0) &&                                                \
      (D_CFG_DESC_TIES != 1) )
    #error "D_CFG_DESC_TIES must be 0 or 1"
#endif
#if ( (D_CFG_DESC_TIE_OFFER != 0) &&                                           \
      (D_CFG_DESC_TIE_OFFER != 1) )
    #error "D_CFG_DESC_TIE_OFFER must be 0 or 1"
#endif
#if ( (D_CFG_DESC_TIE_TEXT < 16) ||                                            \
      (D_CFG_DESC_TIE_TEXT > 65535) )
    #error "D_CFG_DESC_TIE_TEXT must be 16 to 65535"
#endif

// 2.4    The tree
//------------------------------------------------------------------------------
//   the tree's path is checked when a session reads it, since the
// preprocessor cannot read a string.
#if ( (D_CFG_DESC_TREE_TEXT < 16) ||                                           \
      (D_CFG_DESC_TREE_TEXT > 65535) )
    #error "D_CFG_DESC_TREE_TEXT must be 16 to 65535"
#endif

// 2.5    Asking which is meant
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_CLARIFY != 0) &&                                             \
      (D_CFG_DESC_CLARIFY != 1) )
    #error "D_CFG_DESC_CLARIFY must be 0 or 1"
#endif
#if ( (D_CFG_DESC_CLARIFY_LIST < 0) ||                                         \
      (D_CFG_DESC_CLARIFY_LIST > 255) )
    #error "D_CFG_DESC_CLARIFY_LIST must be 0 to 255"
#endif
#if ( (D_CFG_DESC_GROUP < 2) ||                                                \
      (D_CFG_DESC_GROUP > 255) )
    #error "D_CFG_DESC_GROUP must be 2 to 255"
#endif

// 2.6    The word form
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_ELICIT_CHOICES < 8) ||                                       \
      (D_CFG_DESC_ELICIT_CHOICES > 255) )
    #error "D_CFG_DESC_ELICIT_CHOICES must be 8 to 255"
#endif
#if ( (D_CFG_DESC_ELICIT_LINES < 64) ||                                        \
      (D_CFG_DESC_ELICIT_LINES > 4096) )
    #error "D_CFG_DESC_ELICIT_LINES must be 64 to 4096"
#endif

// 2.7    One meaning for each fact
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_FOLD != 0) &&                                                \
      (D_CFG_DESC_FOLD != 1) )
    #error "D_CFG_DESC_FOLD must be 0 or 1"
#endif

// 2.8    Reading
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_NOUN_IS != 0) &&                                             \
      (D_CFG_DESC_NOUN_IS != 1) )
    #error "D_CFG_DESC_NOUN_IS must be 0 or 1"
#endif
#if ( (D_CFG_DESC_LR_EXACT != 0) &&                                            \
      (D_CFG_DESC_LR_EXACT != 1) )
    #error "D_CFG_DESC_LR_EXACT must be 0 or 1"
#endif
#if (D_CFG_DESC_LR_BUDGET < 0)
    #error "D_CFG_DESC_LR_BUDGET must be 0 or more"
#endif

// 2.9    Checking a grammar
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_CHECK_ALL != 0) &&                                           \
      (D_CFG_DESC_CHECK_ALL != 1) )
    #error "D_CFG_DESC_CHECK_ALL must be 0 or 1"
#endif
#if ( (D_CFG_DESC_GRAMMAR_STRICT != 0) &&                                      \
      (D_CFG_DESC_GRAMMAR_STRICT != 1) )
    #error "D_CFG_DESC_GRAMMAR_STRICT must be 0 or 1"
#endif

// 2.10   What a sentence means to a domain
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_MEANT != 0) &&                                               \
      (D_CFG_DESC_MEANT != 1) )
    #error "D_CFG_DESC_MEANT must be 0 or 1"
#endif
#if ( (D_CFG_DESC_LOGIC_KINDS < 1) ||                                          \
      (D_CFG_DESC_LOGIC_KINDS > 255) )
    #error "D_CFG_DESC_LOGIC_KINDS must be 1 to 255"
#endif
#if ( (D_CFG_DESC_LOGIC_NOUNS < 1) ||                                          \
      (D_CFG_DESC_LOGIC_NOUNS > 255) )
    #error "D_CFG_DESC_LOGIC_NOUNS must be 1 to 255"
#endif
#if ( (D_CFG_DESC_LOGIC_LINES < 1) ||                                          \
      (D_CFG_DESC_LOGIC_SAYINGS < 1) )
    #error "D_CFG_DESC_LOGIC_LINES and _SAYINGS must be at least 1"
#endif


#endif  // DJINTERP_CONFIG_C_DESC_CFG_DESC_SESSION_H

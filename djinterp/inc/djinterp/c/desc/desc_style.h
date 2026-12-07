/*******************************************************************************
* djinterp [c][desc]                                                desc_style.h
*
*   How desc writes: a style. A style says which of a grammar's ways of
* saying a meaning is chosen (its tone, and constructions preferred by name),
* how lists are joined (the serial comma), and how numbers are written: all in
* digits, all in words, in words up to a size, or as a function of the caller's
* decides, number by number; a number that starts a sentence in words; and
* how a sum is said: whether it leans on which operator binds first.
*
*   What a reader saw is evidence: whether a list it read had a serial comma,
* the largest number written in words and the smallest in digits, the
* constructions that read it and the options each took. A style that echoes
* takes all of it: a reply is written as its question was ("reply in a similar
* way"), and what the evidence does not settle is the style's own.
*
* HOW TO USE
* ----------
*   d_desc_style_init gives the defaults (plain tone, serial comma on, words
* up to nine, digits from 10); d_desc_style_tone and d_desc_style_numbers
* change them; d_desc_style_echo makes a style follow evidence: a reading's
* own (d_desc_report's seen), or a conversation's, folded sentence by
* sentence with d_desc_evidence_fold (a session keeps one: d_desc_heard).
*
* OPTIONS
* -------
*   Every member of dj_desc_style; a djin of desc's would read them as
* settings (desc.tone, desc.numbers, desc.words_upto, desc.values,
* desc.values_upto, desc.serial).
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ECHO builds echo.
*
*
* path:      /inc/djinterp/c/desc/desc_style.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STYLE
    -----
    1.  D_DESC_TONE_*
    2.  D_DESC_NUMBERS_*
    3.  D_DESC_SERIAL_*
    4.  fn_desc_number_words
    5.  dj_desc_tally
    6.  dj_desc_evidence
    7.  D_DESC_SUMS_*
    8.  dj_desc_style
2.  OPERATIONS
    ----------
    1.  d_desc_style_init
    2.  d_desc_style_tone, d_desc_style_numbers
    3.  d_desc_style_echo
    4.  d_desc_evidence_fold
*/

#ifndef DJINTERP_C_DESC_STYLE_H
#define DJINTERP_C_DESC_STYLE_H 1

// djinterp
#include "./desc_term.h"                           // dj_desc_number
#include "../../config/c/desc/cfg_desc_session.h"  // D_CFG_DESC_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  STYLE
//==============================================================================

// 1.1
// D_DESC_TONE_*
//   constants: which of a grammar's ways of saying one meaning is chosen. A
// construction marked with a tone is preferred in that tone; one marked
// with none suits every tone.
#define D_DESC_TONE_TERSE      1u  // "a role is rk, rs or bk"
#define D_DESC_TONE_PLAIN      2u
#define D_DESC_TONE_ELEGANT    3u  // "There are three roles: rk, rs and bk."

// 1.2
// D_DESC_NUMBERS_*
//   constants: how numbers are written.
#define D_DESC_NUMBERS_DIGITS      0u  // every number in digits
#define D_DESC_NUMBERS_WORDS       1u  // every integer in words
#define D_DESC_NUMBERS_UPTO        2u  // in words up to a bound
#define D_DESC_NUMBERS_FUNCTION    3u  // as words_if says, number by number

// 1.3
// D_DESC_SERIAL_*
//   constants: the comma before a list's last "and" or "or".
#define D_DESC_SERIAL_OFF     0u  // rk, rs and bk
#define D_DESC_SERIAL_ON      1u  // rk, rs, and bk
#define D_DESC_SERIAL_PACK    2u  // as the language's convention has it
                                  // (dj_desc_profile's serial_comma)

// 1.4
// fn_desc_number_words
//   function type: 1 when a number is to be written in words.
typedef int (*fn_desc_number_words)(const struct dj_desc_number*     _value,
                                    void*                            _context);

// 1.5
// dj_desc_tally
//   struct: what a reading saw of numbers put to one use: as values ("push
// 3") or as counts ("pop two numbers"), a number a noun agrees with.
#define D_DESC_TALLY_WORDS     1u  // a number in words was seen
#define D_DESC_TALLY_DIGITS    2u  // a number in digits was seen
struct dj_desc_tally
{
    int64_t words_most;    // the largest integer written in words
    int64_t digits_least;  // the smallest written in digits
    uint8_t forms;         // D_DESC_TALLY_*, or 0 for none seen
    uint8_t reserved[7];
};

// 1.6
// dj_desc_evidence
//   struct: what a reading saw of how its sentence was written.
#define D_DESC_EVIDENCE_USED  ((unsigned)D_CFG_DESC_EVIDENCE)
struct dj_desc_evidence
{
    struct dj_desc_tally values;     // numbers as values
    struct dj_desc_tally counts;     // numbers as counts
    uint8_t  serial;          // 0 no list of three, 1 without, 2 with
    uint8_t  mark;            // the sentence's end: '.', '?', '!' or 0
    uint8_t  used;            // constructions recorded in names
    uint8_t  grouping;        // 0 no number of four digits, 1 without a
                              // group separator, 2 with one (1,234)
    uint8_t  reserved[4];
    uint32_t names[D_DESC_EVIDENCE_USED];      // constructions, by name
    uint32_t choices[D_DESC_EVIDENCE_USED];    // each one's options taken
};

// 1.7
// D_DESC_SUMS_*
//   constants: how a sum is said (desc_calc.h). PLAIN never leans on which
// operator binds first: an operation inside another is said in its explicit
// form ("2 plus the product of 3 and 4"), or a group where it has none ("the
// quantity 2 plus 3, to the power of 2"); a power of two numbers stands where
// a number does ("2 times 3 to the power of 2"). WRITTEN leans on it where
// written math does: "2 plus 3 times 4", "the sum of 2 and 3 times 4".
#define D_DESC_SUMS_PLAIN     0u
#define D_DESC_SUMS_WRITTEN   1u

// 1.8
// dj_desc_style
//   struct: a style.
struct dj_desc_style
{
    uint8_t                          tone;          // D_DESC_TONE_*
    uint8_t                          serial;        // D_DESC_SERIAL_*
    uint8_t                          numbers;       // counts: NUMBERS_*
    uint8_t                          values;        // values: NUMBERS_*
    uint8_t                          start_words;   // a count starting a
                                                    // sentence in words
    uint8_t                          capitals;      // a sentence starts
                                                    // with a capital
    uint8_t                          marks;         // and ends with its
                                                    // mark
    uint8_t                          group;         // 0 no digit groups,
                                                    // 1 from 1,000, 2 from
                                                    // 10,000
    uint8_t                          echo;          // d_desc_converse: each
                                                    // reply echoes the
                                                    // conversation
    uint8_t                          sums;          // D_DESC_SUMS_*
    unsigned                         number_flags;  // the pack's; ~0u: its
                                                    // defaults
    int64_t                          words_upto;    // NUMBERS_UPTO's bound,
                                                    // for counts
    int64_t                          values_upto;   // and for values
    fn_desc_number_words             words_if;      // NUMBERS_FUNCTION's
    void*                            words_context;
    const char* const*               prefer;        // construction names,
                                                    // NULL-ended, or NULL
    const struct dj_desc_evidence* seen;          // echo's, or NULL
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1
// d_desc_style_init
//   function: the defaults, each a knob (cfg_desc_session.h, section 1.4): by
// default plain, the serial comma as the language has it, counts in words up
// to nine, values in digits, digits grouped from 10,000, capitals and marks,
// a count starting a sentence in words, nothing preferred, no echo, and sums
// said without leaning on which operator binds first.
void d_desc_style_init(struct dj_desc_style* _style);

// 2.2
// d_desc_style_tone, d_desc_style_numbers
//   functions: set the tone; set how counts are written, with the bound
// NUMBERS_UPTO reads (values are the style's values member).
void d_desc_style_tone(struct dj_desc_style*     _style,
                       unsigned                  _tone);
void d_desc_style_numbers(struct dj_desc_style*     _style,
                          unsigned                  _mode,
                          int64_t                   _words_upto);

// 2.3
// d_desc_style_echo
//   function: makes the style follow what a reading saw: its serial comma,
// its counts and its values, each as it saw them (in words, in digits, or in
// words up to the largest written so when every number in digits was
// larger), its digit grouping ("1,234" or "1234"), and its constructions and
// their options, which are preferred where they can say a meaning. What it
// did not see stays as the style had it. _seen must outlive the style's use.
void d_desc_style_echo(struct dj_desc_style*              _style,
                       const struct dj_desc_evidence*     _seen);

// 2.4
// d_desc_evidence_fold
//   function: folds a sentence's evidence into a conversation's. What the
// sentence saw replaces what was seen before, matter by matter (the serial
// comma, digit grouping, values, counts, the mark, each construction's
// options), and what it did not see is kept: "Push 1,234" and then "what is
// on top?" still have 1,234 grouped, and "pop 2 numbers" gives counts in
// digits without changing values. Constructions beyond
// D_DESC_EVIDENCE_USED push out the longest unused.
void d_desc_evidence_fold(struct dj_desc_evidence*           _into,
                          const struct dj_desc_evidence*     _from);


D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_STYLE_H

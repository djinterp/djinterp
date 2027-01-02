/*******************************************************************************
* djinterp [desc]                                                   desc_style.h
*
*   How desc writes: a style. A style says which of a grammar's ways of
* saying a meaning is chosen (its tone, and constructions preferred by name),
* how lists are joined (the serial comma), and how numbers are written: all in
* digits, all in words, in words up to a size, or as a function of the
* caller's decides, number by number; a number that starts a sentence in
* words; how a sum is said: whether it leans on which operator binds first;
* and which spelling is written where a language has two: its own, British
* English's "-ise" and French's "je paie", or its other, Oxford's "-ize"
* (DS115 C) and French's "je paye" (DS173 A); and, where a language has several
* ways, how a command addresses its hearer and how a question is asked
* (DS123 B): French's vous, tu or infinitive, and "est-ce que" or inversion.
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
* desc.values_upto, desc.serial, desc.spelling, desc.address, desc.asking).
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ECHO builds echo.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_style.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STYLE
    -----
    1.  Tones
    2.  Numbers
    3.  The serial comma
    4.  Numbers in words by the caller's choice
    5.  Tallies
    6.  Evidence
    7.  Sums
    8.  Spellings
    9.  Naming a receiver
    10. Addressing and asking
    11. The style
2.  OPERATIONS
    ----------
    1.  Defaults
    2.  Tone and numbers
    3.  Echo
    4.  Folding evidence
*/

#ifndef DJINTERP_C_DESC_STYLE_H
#define DJINTERP_C_DESC_STYLE_H 1

// djinterp
#include "./desc_term.h"                           // dj_desc_number
#include "../../config/c/desc/cfg_desc_session.h"  // D_CFG_DESC_*
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  STYLE
//==============================================================================

// 1.1    Tones
//------------------------------------------------------------------------------
//   which of a grammar's ways of saying one meaning is chosen. A construction
// marked with a tone is preferred in that tone; one marked with none suits
// every tone.

// D_DESC_TONE_TERSE
//   constant: "a role is rk, rs or bk".
#define D_DESC_TONE_TERSE      1u

// D_DESC_TONE_PLAIN
//   constant: neither terse nor elegant; the default.
#define D_DESC_TONE_PLAIN      2u

// D_DESC_TONE_ELEGANT
//   constant: "There are three roles: rk, rs and bk.".
#define D_DESC_TONE_ELEGANT    3u

// 1.2    Numbers
//------------------------------------------------------------------------------
//   how numbers are written.

// D_DESC_NUMBERS_DIGITS
//   constant: every number in digits.
#define D_DESC_NUMBERS_DIGITS      0u

// D_DESC_NUMBERS_WORDS
//   constant: every integer in words.
#define D_DESC_NUMBERS_WORDS       1u

// D_DESC_NUMBERS_UPTO
//   constant: in words up to a bound.
#define D_DESC_NUMBERS_UPTO        2u

// D_DESC_NUMBERS_FUNCTION
//   constant: as words_if says, number by number.
#define D_DESC_NUMBERS_FUNCTION    3u

// 1.3    The serial comma
//------------------------------------------------------------------------------
//   the comma before a list's last "and" or "or".

// D_DESC_SERIAL_OFF
//   constant: rk, rs and bk.
#define D_DESC_SERIAL_OFF     0u

// D_DESC_SERIAL_ON
//   constant: rk, rs, and bk.
#define D_DESC_SERIAL_ON      1u

// D_DESC_SERIAL_PACK
//   constant: as the language's convention has it (dj_desc_profile's
// serial_comma).
#define D_DESC_SERIAL_PACK    2u

// 1.4    Numbers in words by the caller's choice
//------------------------------------------------------------------------------
// fn_desc_number_words
//   function pointer: 1 when a number is to be written in words.
typedef int (*fn_desc_number_words)(const struct dj_desc_number*     _value,
                                    void*                            _context);

// 1.5    Tallies
//------------------------------------------------------------------------------
//   the forms a tally saw numbers in.

// D_DESC_TALLY_WORDS
//   constant: a number in words was seen.
#define D_DESC_TALLY_WORDS     1u

// D_DESC_TALLY_DIGITS
//   constant: a number in digits was seen.
#define D_DESC_TALLY_DIGITS    2u

// dj_desc_tally
//   struct: what a reading saw of numbers put to one use: as values ("push
// 3") or as counts ("pop two numbers"), a number a noun agrees with.
struct dj_desc_tally
{
    int64_t words_most;    // the largest integer written in words
    int64_t digits_least;  // the smallest written in digits
    uint8_t forms;         // D_DESC_TALLY_*, or 0 for none seen
    uint8_t reserved[7];
};

// 1.6    Evidence
//------------------------------------------------------------------------------
// D_DESC_EVIDENCE_USED
//   constant: how many constructions a reading's evidence records, by name,
// with the options each took (D_CFG_DESC_EVIDENCE).
#define D_DESC_EVIDENCE_USED  ((unsigned)D_CFG_DESC_EVIDENCE)

// dj_desc_evidence
//   struct: what a reading saw of how its sentence was written. Its serial is
// 0 when it saw no list of three, 1 for one without the serial comma, 2 for
// one with it; its mark is the sentence's end, '.', '?', '!' or 0; its
// grouping is 0 when it saw no number of four digits, 1 for one without a
// group separator, 2 for one with it (1,234). Its names are the named
// constructions that read it, each once, outermost first, up to
// D_DESC_EVIDENCE_USED, and its choices the options each took.
struct dj_desc_evidence
{
    struct dj_desc_tally values;                         // numbers as values
    struct dj_desc_tally counts;                         // numbers as counts
    uint8_t              serial;                         // the serial comma
    uint8_t              mark;                           // the end's mark
    uint8_t              used;                           // names in use
    uint8_t              grouping;                       // digit grouping
    uint8_t              reserved[4];
    uint32_t             names[D_DESC_EVIDENCE_USED];    // constructions
    uint32_t             choices[D_DESC_EVIDENCE_USED];  // options taken
};

// 1.7    Sums
//------------------------------------------------------------------------------
//   how a sum is said (desc_calc.h).

// D_DESC_SUMS_PLAIN
//   constant: never leans on which operator binds first: an operation inside
// another is said in its explicit form ("2 plus the product of 3 and 4"), or
// a group where it has none ("the quantity 2 plus 3, to the power of 2"); a
// power of two numbers stands where a number does ("2 times 3 to the power
// of 2").
#define D_DESC_SUMS_PLAIN     0u

// D_DESC_SUMS_WRITTEN
//   constant: leans on it where written math does: "2 plus 3 times 4", "the
// sum of 2 and 3 times 4".
#define D_DESC_SUMS_WRITTEN   1u

// 1.8    Spellings
//------------------------------------------------------------------------------
//   which of a language's spellings is written where it has two (DS115 C,
// DS173 A); a session reads both whatever its style writes. A language that
// spells a word one way writes it so whatever the style says.

// D_DESC_SPELLING_OWN
//   constant: the language's own: British English's "-ise" ("initialise"),
// English's "-ize"; French's i in an -ayer verb's forms before a mute e ("je
// paie", "ils essaient", "je paierai").
#define D_DESC_SPELLING_OWN    0u

// D_DESC_SPELLING_OTHER
//   constant: the language's other (DS173 A): Oxford's "-ize" where British
// English writes "-ise" ("initialize"), the pairs its orthography's ize
// gives; French's y where it writes i ("je paye", "ils essayent", "je
// payerai"), its rules' other spellings (d_desc_inflect_other).
#define D_DESC_SPELLING_OTHER  1u

// D_DESC_SPELLING_IZE
//   constant: D_DESC_SPELLING_OTHER, by the name British English's has
// (DS115 C).
#define D_DESC_SPELLING_IZE    D_DESC_SPELLING_OTHER

// 1.9    Naming a receiver
//------------------------------------------------------------------------------
//   how a reply names its receiver where a session has several (DS139 C);
// with one, "the stack".

// D_DESC_NAMED_NAME
//   constant: by its name where it has one, "Todo is empty.", else by its
// place, "The first stack is empty.".
#define D_DESC_NAMED_NAME      0u

// D_DESC_NAMED_PLACE
//   constant: by its place always, "The first stack is empty.".
#define D_DESC_NAMED_PLACE     1u

// 1.10   Addressing and asking
//------------------------------------------------------------------------------
//   where a language has several ways (DS123 B), how a command addresses its
// hearer and how a question is asked: a grammar's line says which it is
// (address=..., asking=...), and is written only where the style asks for
// it, before the line of no such word; a language with one way writes it
// whatever the style says. A session reads every way whatever its style
// writes.

// D_DESC_ADDRESS_FORMAL
//   constant: formally: French's vous, "empilez 5"; the lines of no
// address=.
#define D_DESC_ADDRESS_FORMAL      0u

// D_DESC_ADDRESS_FAMILIAR
//   constant: familiarly: French's tu, "empile 5", "you" said as the word
// the lexicon flags familiar, "tu".
#define D_DESC_ADDRESS_FAMILIAR    1u

// D_DESC_ADDRESS_INFINITIVE
//   constant: in the infinitive, as instructions are: "empiler 5", "ne pas
// dépiler".
#define D_DESC_ADDRESS_INFINITIVE  2u

// D_DESC_ASKING_MARKED
//   constant: a question marked as such: French's "est-ce que", "est-ce que
// la pile est vide ?"; the lines of no asking=.
#define D_DESC_ASKING_MARKED       0u

// D_DESC_ASKING_INVERTED
//   constant: its subject after its verb, "la pile est-elle vide ?",
// "voulez-vous dire ... ?", where the grammar has such a line for the
// question, and marked where not.
#define D_DESC_ASKING_INVERTED     1u

// 1.11   The style
//------------------------------------------------------------------------------
// dj_desc_style
//   struct: a style.
struct dj_desc_style
{
    uint8_t                        tone;          // D_DESC_TONE_*
    uint8_t                        serial;        // D_DESC_SERIAL_*
    uint8_t                        numbers;       // counts: NUMBERS_*
    uint8_t                        values;        // values: NUMBERS_*
    uint8_t                        start_words;   // a count starting a
                                                  // sentence in words
    uint8_t                        capitals;      // a sentence starts with
                                                  // a capital
    uint8_t                        marks;         // and ends with its mark
    uint8_t                        group;         // 0 no digit groups, 1
                                                  // from 1,000, 2 from
                                                  // 10,000
    uint8_t                        echo;          // d_desc_converse: each
                                                  // reply echoes the
                                                  // conversation
    uint8_t                        sums;          // D_DESC_SUMS_*
    uint8_t                        spelling;      // D_DESC_SPELLING_*
    uint8_t                        named;         // D_DESC_NAMED_*
    uint8_t                        address;       // D_DESC_ADDRESS_*
    uint8_t                        asking;        // D_DESC_ASKING_*
    unsigned                       number_flags;  // the language's; ~0u: its
                                                  // defaults
    int64_t                        words_upto;    // NUMBERS_UPTO's bound,
                                                  // for counts
    int64_t                        values_upto;   // and for values
    fn_desc_number_words           words_if;      // NUMBERS_FUNCTION's
    void*                          words_context; // words_if's context
    const char* const*             prefer;        // construction names,
                                                  // NULL-ended, or NULL
    const char* const*             unfold;        // fold names writing
                                                  // leaves out, NULL-ended
                                                  // ("*" every one), or
                                                  // NULL (DS137 C, DS138 C)
    const struct dj_desc_evidence* seen;          // echo's, or NULL
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Defaults
//------------------------------------------------------------------------------
/**
 * @brief Gives a style its defaults, each a knob (cfg_desc_session.h, section
 *        1.4).
 *
 * @note By default: plain; the serial comma as the language has it; counts in
 *       words up to nine, values in digits; digits grouped from 10,000;
 *       capitals and marks; a count starting a sentence in words; nothing
 *       preferred; no echo; sums said without leaning on which operator
 *       binds first; a receiver among several named by its name, else its
 *       place; and every fold written.
 *
 * @param[out] _style  the style; `NULL` does nothing.
 */
void
d_desc_style_init(
    struct dj_desc_style* _style
);

// 2.2    Tone and numbers
//------------------------------------------------------------------------------
/**
 * @brief Sets a style's tone.
 *
 * @param[in,out] _style  the style; `NULL` does nothing.
 * @param[in]     _tone   D_DESC_TONE_*.
 */
void
d_desc_style_tone(
    struct dj_desc_style* _style,
    unsigned              _tone
);

/**
 * @brief Sets how a style writes counts, with the bound D_DESC_NUMBERS_UPTO
 *        reads.
 *
 * @note Values are the style's values member.
 *
 * @param[in,out] _style       the style; `NULL` does nothing.
 * @param[in]     _mode        D_DESC_NUMBERS_*.
 * @param[in]     _words_upto  the largest count written in words under
 *                             D_DESC_NUMBERS_UPTO.
 */
void
d_desc_style_numbers(
    struct dj_desc_style* _style,
    unsigned              _mode,
    int64_t               _words_upto
);

// 2.3    Echo
//------------------------------------------------------------------------------
/**
 * @brief Makes a style follow what a reading saw.
 *
 * @note It follows the serial comma, counts and values each as they were seen
 *       (in words, in digits, or in words up to the largest written so when
 *       every number in digits was larger), digit grouping ("1,234" or "1234"),
 *       and the constructions seen with their options, which are preferred
 *       where they can say a meaning. What was not seen stays as the style had
 *       it. Without D_CFG_DESC_ECHO it does nothing.
 *
 * @param[in,out] _style  the style; `NULL` does nothing.
 * @param[in]     _seen   the evidence, kept by the style: it must outlive the
 *                        style's use; `NULL` does nothing.
 */
void
d_desc_style_echo(
    struct dj_desc_style*          _style,
    const struct dj_desc_evidence* _seen
);

// 2.4    Folding evidence
//------------------------------------------------------------------------------
/**
 * @brief Folds a sentence's evidence into a conversation's.
 *
 * @note What the sentence saw replaces what was seen before, matter by matter
 *       (the serial comma, digit grouping, values, counts, the mark, each
 *       construction's options), and what it did not see is kept: "Push 1,234"
 *       and then "what is on top?" still have 1,234 grouped, and "pop 2
 *       numbers" gives counts in digits without changing values. Constructions
 *       beyond D_DESC_EVIDENCE_USED push out the longest unused.
 *
 * @param[in,out] _into  the conversation's evidence; `NULL` does nothing.
 * @param[in]     _from  the sentence's; `NULL` does nothing.
 */
void
d_desc_evidence_fold(
    struct dj_desc_evidence*       _into,
    const struct dj_desc_evidence* _from
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_STYLE_H

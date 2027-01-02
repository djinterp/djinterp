/*******************************************************************************
* djinterp [desc]                                                desc_internal.h
*
*   desc's parts as its sources share them: what desc adds to the djinterp
* arena every part allocates from, characters, the tokens, the lexicon's
* layout and index, the grammar's compiled constructions, terms and sums, the
* reader's chart and step 5's parser, and the session. Nothing here is a
* promise to callers; desc_session.h and its parts are.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ARENA
    ---------
    1.  Memory that starts zeroed
2.  TEXT
    ----
    1.  Tokens
    2.  Characters
    3.  Distance and hashing
    4.  Numbers in digits
    5.  Lines
3.  THE LEXICON
    -----------
    1.  The index
    2.  Forms
    3.  Categories
    4.  Features by dimension
4.  THE GRAMMAR
    -----------
    1.  Elements
    2.  Constructions
    3.  Expect lines
    4.  The grammar
    5.  Terminals and pieces by name
    6.  Step 4's tables, as step 5 sees them
    7.  A pack's grammar
    8.  Verb frames and adjuncts
5.  TERMS
    -----
    1.  Terms in an arena
    2.  Sums
    3.  A term's number
6.  READING
    -------
    1.  Traces and results
    2.  The chart
    3.  Pieces
    4.  The reader's matching at a token
    5.  Step 5's reductions
    6.  Step 5's parser
7.  THE SESSION
    -----------
    1.  What a session holds
    2.  Words through the layers
    3.  A reading's parts and rank
    4.  Composing
    5.  Packs
    6.  Writing
    7.  Offering
    8.  Reading apart
8.  WHAT A SENTENCE MEANS TO A DOMAIN
    ---------------------------------
    1.  Kinds
    2.  Lines
    3.  Sayings
    4.  The declarations
    5.  Making them
    6.  Forms
*/

#ifndef DJINTERP_SRC_DESC_INTERNAL_H
#define DJINTERP_SRC_DESC_INTERNAL_H 1

// std
#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"    // the API
#include "../../../../inc/djinterp/c/desc/desc_logic.h"      // logic forms
#include "../../../../inc/djinterp/c/text/text_intern.h"     // symbols
#include "../../../../inc/djinterp/c/memory/arena.h"         // dj_arena
#include "../../../../inc/djinterp/c/util/dhash.h"           // d_hash_*
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                       // uint32_t, uint64_t


D_EXTERN_C_BEGIN

struct dj_desc;
struct dj_desc_chart;


//==============================================================================
// 1.  THE ARENA
//==============================================================================

// 1.1    Memory that starts zeroed
//------------------------------------------------------------------------------
//   desc allocates from djinterp's arenas (memory/arena.h): the session's
// keep, its readings' scratch and a lexicon's text, each a struct dj_arena.
// What desc adds to them: memory that starts zeroed, which every part relies
// on, and a copy of a text of a given size, terminated. A request the arena
// cannot meet, past its budget among them, gives NULL.

/**
 * @brief Memory from an arena, zeroed, at its default alignment.
 *
 * @param[in,out] _arena  the arena; may not be NULL.
 * @param[in]     _size   how many bytes; 0 takes one.
 * @return The memory, or NULL when the arena cannot meet the request.
 */
void*
d_desc_internal_arena_get(
    struct dj_arena* _arena,
    size_t           _size
);

/**
 * @brief A copy of a text in an arena, terminated, at no alignment.
 *
 * @param[in,out] _arena  the arena; may not be NULL.
 * @param[in]     _text   the text; may not be NULL unless _size is 0.
 * @param[in]     _size   its size in bytes.
 * @return The copy, or NULL when the arena cannot meet the request.
 */
char*
d_desc_internal_arena_text(
    struct dj_arena* _arena,
    const char*      _text,
    size_t           _size
);


//==============================================================================
// 2.  TEXT
//==============================================================================

// 2.1    Tokens
//------------------------------------------------------------------------------
//   a token's kind, and its flags.

// D_DESC_TOKEN_WORD
//   constant: a word.
#define D_DESC_TOKEN_WORD      1u

// D_DESC_TOKEN_NUMBER
//   constant: digits, with groups and a point.
#define D_DESC_TOKEN_NUMBER    2u

// D_DESC_TOKEN_PUNCT
//   constant: a mark.
#define D_DESC_TOKEN_PUNCT     3u

// D_DESC_TOKEN_TEXT
//   constant: quoted: text is the contents.
#define D_DESC_TOKEN_TEXT      4u

// D_DESC_TOKEN_SLOT
//   constant: {{...}} outside quotes.
#define D_DESC_TOKEN_SLOT      5u

// D_DESC_TOKEN_SPACE
//   constant: whitespace before it.
#define D_DESC_TOKEN_SPACE      0x01u

// D_DESC_TOKEN_CAPITAL
//   constant: starts with a capital.
#define D_DESC_TOKEN_CAPITAL    0x02u

// D_DESC_TOKEN_UPPER
//   constant: two or more letters, all capitals.
#define D_DESC_TOKEN_UPPER      0x04u

// D_DESC_TOKEN_ORDINAL
//   constant: digits and st, nd, rd or th.
#define D_DESC_TOKEN_ORDINAL    0x08u

// D_DESC_TOKEN_SUBJECT
//   constant: a pronoun put back before its verb, a question's inversion taken
// back: its subject's, which no other case's slot reads (DS193 A).
#define D_DESC_TOKEN_SUBJECT    0x10u

// dj_desc_token
//   struct: one token of a sentence: where it is, its text lower-cased (a
// quoted text's contents as written), and that text's symbol.
struct dj_desc_token
{
    uint32_t    start;   // its first byte in the sentence
    uint32_t    size;    // its bytes there
    const char* text;    // its text, lower-cased, terminated
    uint32_t    length;  // the text's length
    uint32_t    symbol;  // the text's symbol
    uint16_t    kind;    // a D_DESC_TOKEN_ kind
    uint16_t    flags;   // D_DESC_TOKEN_ flags
};

/**
 * @brief The length of the language's ordinal suffix a number's token ends
 *        with: "21st" 2, French's "2e" 1.
 *
 * @param[in] _language  the language; may not be NULL.
 * @param[in] _text      the token's text.
 * @param[in] _size      its size in bytes.
 * @return The suffix's length, or 0 for none.
 */
size_t
d_desc_internal_ordinal_suffix(
    const struct dj_desc_language* _language,
    const char*                    _text,
    size_t                         _size
);

/**
 * @brief Splits a sentence into tokens: words, numbers, marks, quoted texts
 *        and {{slots}}, each lower-cased, with whether a space came before
 *        it and how it was capitalised; then the language's orthography
 *        undone ("du" is "de le").
 *
 * @note The session's count of contractions read more than one way starts
 *       again at 0, and holds the last tokenizing's.
 *
 * @param[in,out] _session   the session: its scratch and symbols.
 * @param[in]     _text      the sentence.
 * @param[in]     _size      its size in bytes.
 * @param[out]    _out       the tokens.
 * @param[in]     _capacity  how many it holds.
 * @return How many, _capacity + 1 when there are more, or 0 for no memory.
 */
size_t
d_desc_internal_tokenize(
    struct dj_desc*       _session,
    const char*           _text,
    size_t                _size,
    struct dj_desc_token* _out,
    size_t                _capacity
);

/**
 * @brief The features of a word that is a pronoun a hyphen can join, one
 *        flagged clitic (DS189 A), as a subject's or as another.
 *
 * @param[in] _session  the session: its lexicons.
 * @param[in] _text     the word.
 * @param[in] _size     its size in bytes.
 * @param[in] _subject  1 for a subject's form, "il"; 0 for any other, an
 *                      object's or the subject's own, "le", "lui", "se".
 * @return Its features, or 0 for a word that is none.
 */
dj_desc_features
d_desc_internal_clitic(
    const struct dj_desc* _session,
    const char*           _text,
    size_t                _size,
    int                   _subject
);

/**
 * @brief A sentence's tokens with its question's inversion taken back (DS193
 *        A), where its language puts a subject's pronoun after its verb and a
 *        hyphen (dj_desc_inversion): the mark that says it first
 *        (D_INTERNAL_DESC_ASKED), and the pronoun before its verb and what
 *        stays before that, "n'est-il pas vide" as the mark, "il" "n'" "est"
 *        "pas" "vide"; or the pronoun left out, for a noun said before its
 *        verb, "la pile est-elle vide" as the mark, "la" "pile" "est" "vide".
 *
 * @note A word moved begins where the words it goes before do, and spans
 *       none, so that what a reading quotes of the sentence is as it was
 *       written.
 *
 * @param[in,out] _session  the session: its language, and its scratch.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _count    how many.
 * @param[in]     _without  1 to leave the pronoun out, else 0.
 * @param[out]    _out      the tokens after: room for _count of them.
 * @return How many, or 0 for a sentence with no pronoun put so, one whose
 *         pronoun is no noun's, or no memory.
 */
size_t
d_desc_internal_uninvert(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    int                         _without,
    struct dj_desc_token*       _out
);

// 2.2    Characters
//------------------------------------------------------------------------------
//   characters, as djinterp's d_source_utf8_decode reads UTF-8 (desc_text.c):
// a byte that begins no well-formed sequence is one character, U+FFFD, so
// that a walk always moves. desc cases the letters of ASCII and Latin-1, and
// the ligature oe; any other character is its own case.

// D_DESC_SPACE_SHOWN
//   constant: a space that shows between two words (d_desc_internal_space_at).
#define D_DESC_SPACE_SHOWN   0x1u

// D_DESC_NOT_UTF8
//   constant: the code point of a byte that is not UTF-8: U+FFFD.
#define D_DESC_NOT_UTF8      0xFFFDu

/**
 * @brief The bytes of the character at _text[_at], and its code point.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its size in bytes.
 * @param[in]  _at    where the character begins.
 * @param[out] _code  its code point, D_DESC_NOT_UTF8 for a byte that is not
 *                    UTF-8; may be NULL. Not written past the end.
 * @return Its bytes, or 0 past the end.
 */
size_t
d_desc_internal_char_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    uint32_t*   _code
);

/**
 * @brief Where the character before _text[_at] begins, as
 *        d_desc_internal_char_at walks forward.
 *
 * @param[in] _text  the text.
 * @param[in] _at    a character's first byte.
 * @return Its first byte, or 0 at the start.
 */
size_t
d_desc_internal_char_before(
    const char* _text,
    size_t      _at
);

/**
 * @brief The length of the letter at _text[_at]: an ASCII letter, '_', or a
 *        letter beyond ASCII.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @param[in] _at    where it begins.
 * @return Its length, or 0 for a digit, a space, a mark, a sign, or bytes
 *         that are not UTF-8.
 */
size_t
d_desc_internal_letter_at(
    const char* _text,
    size_t      _size,
    size_t      _at
);

/**
 * @brief The length of the space at _text[_at]: ASCII's (a space, a tab, a
 *        line's end) and Unicode's, no-break and narrow ones among them.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its size in bytes.
 * @param[in]  _at    where it begins.
 * @param[out] _kind  D_DESC_SPACE_SHOWN set for one that shows between two
 *                    words; written only for a space; may be NULL.
 * @return Its length, or 0 for none.
 */
size_t
d_desc_internal_space_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    unsigned*   _kind
);

/**
 * @brief The length of a group separator at _text[_at]: the language's own,
 *        or, where its own is a space, any space that shows.
 *
 * @param[in] _text   the text.
 * @param[in] _size   its size in bytes.
 * @param[in] _at     where it begins.
 * @param[in] _group  the language's group separator; "" groups nothing.
 * @return Its length, or 0 for none.
 */
size_t
d_desc_internal_group_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    const char* _group
);

/**
 * @brief A code point's lower case, for the letters desc cases.
 *
 * @param[in] _code  the code point.
 * @return Its lower case; any other code point is its own.
 */
uint32_t
d_desc_internal_lower_code(
    uint32_t _code
);

/**
 * @brief A code point's upper case, for the letters desc cases.
 *
 * @param[in] _code  the code point.
 * @return Its upper case; any other code point is its own.
 */
uint32_t
d_desc_internal_upper_code(
    uint32_t _code
);

/**
 * @brief An ASCII capital's small letter.
 *
 * @param[in] _c  the byte.
 * @return Its small letter; any other byte is its own.
 */
char
d_desc_internal_lower(
    char _c
);

/**
 * @brief Writes a text lower-cased a character at a time, as
 *        d_desc_internal_lower_code cases, each character as long as before.
 *
 * @param[in]  _text  the text.
 * @param[in]  _size  its size in bytes.
 * @param[out] _out   _size bytes; may be _text.
 */
void
d_desc_internal_fold(
    const char* _text,
    size_t      _size,
    char*       _out
);

/**
 * @brief Whether two terminated words are one, case ignored as
 *        d_desc_internal_lower_code cases.
 *
 * @param[in] _a  the first.
 * @param[in] _b  the second.
 * @return 1 when they are, else 0.
 */
int
d_desc_internal_same_word(
    const char* _a,
    const char* _b
);

// 2.3    Distance and hashing
//------------------------------------------------------------------------------
/**
 * @brief The optimal string alignment distance of two words, over
 *        characters: insertions, deletions, substitutions and swaps of
 *        neighbours, each one edit, case ignored.
 *
 * @param[in] _a       the first word.
 * @param[in] _a_size  its size in bytes.
 * @param[in] _b       the second.
 * @param[in] _b_size  its size in bytes.
 * @param[in] _most    the most edits that matter.
 * @return The distance, or _most + 1 when it is past _most.
 */
unsigned
d_desc_internal_distance(
    const char* _a,
    size_t      _a_size,
    const char* _b,
    size_t      _b_size,
    unsigned    _most
);

// 2.4    Numbers in digits
//------------------------------------------------------------------------------
/**
 * @brief Reads a number in digits whole into an exact number: "28",
 *        "1,234", "22.692", "-3", "0.5".
 *
 * @note A group separator stands only between groups of three, and a
 *       decimal point only before a digit.
 *
 * @param[in]  _text     the text.
 * @param[in]  _size     its size in bytes.
 * @param[in]  _group    the language's group separator.
 * @param[in]  _decimal  its decimal point.
 * @param[out] _out      the number; written only when it is read.
 * @return 0 when read; -1 for a text that is no such number, or one of more
 *         than 18 digits.
 */
int
d_desc_internal_number_digits(
    const char*            _text,
    size_t                 _size,
    const char*            _group,
    const char*            _decimal,
    struct dj_desc_number* _out
);

/**
 * @brief Writes an exact number in digits, with every digit its exponent
 *        keeps: 22692 x 10^-3 is "22.692".
 *
 * @param[in]  _value     the number.
 * @param[in]  _group     the group separator.
 * @param[in]  _decimal   the decimal point.
 * @param[in]  _groups    0 no groups, 1 groups from 1,000, 2 from 10,000.
 * @param[out] _out       the text, terminated where it fits.
 * @param[in]  _capacity  its size in bytes.
 * @return The bytes the text needs, the NUL aside, as snprintf counts them.
 */
size_t
d_desc_internal_number_write_digits(
    const struct dj_desc_number* _value,
    const char*                  _group,
    const char*                  _decimal,
    unsigned                     _groups,
    char*                        _out,
    size_t                       _capacity
);

/**
 * @brief An exact number as an integer, when it is one.
 *
 * @param[in]  _value  the number.
 * @param[out] _out    the integer; not written for none.
 * @return 0, or -1 for a fraction or an integer past 64 bits.
 */
int
d_desc_internal_number_integer(
    const struct dj_desc_number* _value,
    int64_t*                     _out
);

// 2.5    Lines
//------------------------------------------------------------------------------
/**
 * @brief Lines joined into one text, each ended by a newline.
 *
 * @param[in]  _lines  the lines, NULL after the last.
 * @param[out] _size   the text's size in bytes.
 * @return The text, which the caller frees with free(), or NULL when it
 *         cannot be had.
 */
char*
d_desc_internal_join_lines(
    const char* const* _lines,
    size_t*            _size
);


//==============================================================================
// 3.  THE LEXICON
//==============================================================================

// 3.1    The index
//------------------------------------------------------------------------------
// dj_desc_index_item
//   struct: one form of one entry, by its key: the form lower-cased.
struct dj_desc_index_item
{
    uint64_t    hash;   // the key's hash
    const char* key;    // the key
    uint32_t    size;   // its size in bytes
    uint32_t    entry;  // the entry, by its place
    uint32_t    next;   // the next item in its bucket, or D_DESC_NO_ITEM
    uint16_t    form;   // the form
    uint16_t    words;  // the tokens the form spans
};

// dj_desc_lexicon
//   struct: a lexicon: its language and name, its text in an arena, its
// entries, and the index of their forms.
struct dj_desc_lexicon
{
    struct dj_desc_object            object;         // its root
    const struct dj_desc_language*   language;       // its language
    char*                            name;           // its name
    struct dj_arena                  arena;          // its text
    struct dj_desc_entry*            entries;        // its entries
    uint8_t*                         dead;           // replaced entries
    size_t                           count;          // the entries
    size_t                           live;           // those not replaced
    size_t                           capacity;       // entries that fit
    struct dj_desc_index_item*       items;          // the index's items
    size_t                           item_count;     // how many
    size_t                           item_capacity;  // how many fit
    uint32_t*                        buckets;        // each bucket's first
    size_t                           bucket_count;   // how many buckets
    uint16_t                         words_most;     // the most tokens a key
                                                     // spans
    const struct dj_desc_source*     source;         // live words, or NULL
    size_t                           framed;         // entries added with
                                                     // frames (4.8)
    uint8_t                          frame_phrases;  // the most phrases a
                                                     // frame may list, and
                                                     // words refuses= may
                                                     // name (DS67 A)
};

// D_DESC_NO_ITEM
//   constant: no item: the end of a bucket.
#define D_DESC_NO_ITEM 0xFFFFFFFFu

/**
 * @brief A lexicon's own entry by its lemma and category, as
 *        d_desc_lexicon_find finds one, but never a source's: what a lexicon
 *        line says, and nothing a program gives while it runs (4.8).
 *
 * @param[in] _lexicon   the lexicon; `NULL` finds nothing.
 * @param[in] _lemma     the lemma; `NULL` finds nothing.
 * @param[in] _category  the category, or 0 for any.
 * @return The entry, or NULL for none.
 */
const struct dj_desc_entry*
d_desc_internal_lexicon_find_own(
    const struct dj_desc_lexicon* _lexicon,
    const char*                   _lemma,
    unsigned                      _category
);

// D_INTERNAL_DESC_KEY
//   constant: the bytes of a key's text, its end among them.
#define D_INTERNAL_DESC_KEY  256u

// dj_desc_key
//   struct: a text as the lexicons' indexes key it, lowered, and its hash,
// which every lexicon looks for.
struct dj_desc_key
{
    uint64_t   hash;                       // its hash
    size_t     size;                       // its bytes, the end left out
    uint16_t   words;                      // how many words it has
    char       text[D_INTERNAL_DESC_KEY];  // it, terminated
};

/**
 * @brief A key with nothing in it yet.
 *
 * @param[out] _key  the key.
 */
void
d_desc_internal_key_begin(
    struct dj_desc_key* _key
);

/**
 * @brief A text put after what a key has: lower-cased, a run of spaces and tabs
 *        one space, none before its first word.
 *
 * @param[in,out] _key    the key.
 * @param[in]     _space  nonzero for a space between, where the key has
 *                        something already.
 * @param[in]     _text   the text.
 * @param[in]     _size   its size in bytes.
 * @return 0; or -1 when it is too long for a key, which then is of no use.
 */
int
d_desc_internal_key_add(
    struct dj_desc_key* _key,
    int                 _space,
    const char*         _text,
    size_t              _size
);

/**
 * @brief A lexicon's analyses of a key, as d_desc_lexicon_analyse gives a
 *        text's.
 *
 * @param[in]  _lexicon   the lexicon.
 * @param[in]  _key       the key.
 * @param[out] _out       the analyses.
 * @param[in]  _capacity  how many fit.
 * @return How many there are, those past _capacity counted.
 */
size_t
d_desc_internal_key_analyse(
    const struct dj_desc_lexicon* _lexicon,
    const struct dj_desc_key*     _key,
    struct dj_desc_analysis*      _out,
    size_t                        _capacity
);

// 3.2    Forms
//------------------------------------------------------------------------------
//   every form an entry has, and its lemma, through the language: a
// category's forms, from the pack's table (desc_lexicon.c).

/**
 * @brief A form of a category of the language, by its number.
 *
 * @note Form 0, the lemma, is every category's, listed or not.
 *
 * @param[in] _language  the language.
 * @param[in] _category  the category.
 * @param[in] _form      the form.
 * @return The form, or NULL when the pack lists none.
 */
const struct dj_desc_form_spec*
d_desc_internal_form_spec(
    const struct dj_desc_language* _language,
    unsigned                       _category,
    unsigned                       _form
);

/**
 * @brief A form of a category of the language, by its .lex name, compared
 *        byte for byte.
 *
 * @param[in] _language  the language.
 * @param[in] _category  the category.
 * @param[in] _name      the name.
 * @param[in] _size      its size in bytes.
 * @return The form, or NULL when the pack lists none.
 */
const struct dj_desc_form_spec*
d_desc_internal_form_named(
    const struct dj_desc_language* _language,
    unsigned                       _category,
    const char*                    _name,
    size_t                         _size
);

/**
 * @brief Whether features say each dimension wanted, as it is wanted: not
 *        merely do not deny it, as d_desc_features_agree has it (DS170 A).
 *
 * @param[in] _language  the language: its layout.
 * @param[in] _features  the features.
 * @param[in] _want      what is wanted.
 * @return 1 when they do, else 0.
 */
int
d_desc_internal_features_say(
    const struct dj_desc_language* _language,
    dj_desc_features               _features,
    dj_desc_features               _want
);

/**
 * @brief What a form of an entry is: its form's features, with the entry's
 *        own where the form says nothing (a noun's gender).
 *
 * @param[in] _language  the language.
 * @param[in] _entry     the entry.
 * @param[in] _form      the form.
 * @return The features.
 */
dj_desc_features
d_desc_internal_form_features(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form
);

/**
 * @brief The form of an entry that says the features wanted: of the forms
 *        the entry has that agree with them, the plainest that says the most
 *        of them, and of those the first.
 *
 * @note Writing chooses so, and reading agreement asks whether the form read
 *       is the one writing would choose.
 *
 * @param[in] _language  the language.
 * @param[in] _entry     the entry.
 * @param[in] _wanted    the features wanted.
 * @return The form, or 0 when none agrees.
 */
unsigned
d_desc_internal_form_choose(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    dj_desc_features               _wanted
);

/**
 * @brief Writes an entry's form, as its language writes it: the one it
 *        lists, or the rule's (d_desc_inflect).
 *
 * @param[in]  _language  the language.
 * @param[in]  _entry     the entry.
 * @param[in]  _form      the form.
 * @param[out] _out       the text, terminated where it fits.
 * @param[in]  _capacity  its size in bytes.
 * @return The bytes the form needs, as snprintf counts them; 0 and an empty
 *         text for a form its category does not have.
 */
size_t
d_desc_internal_entry_form(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
);

/**
 * @brief Writes an entry's form in its language's other spelling (DS173 A):
 *        none where it lists the form, else d_desc_inflect_other's.
 *
 * @param[in]  _language  the language.
 * @param[in]  _entry     the entry.
 * @param[in]  _form      the form.
 * @param[out] _out       the text, terminated where it fits.
 * @param[in]  _capacity  its size in bytes.
 * @return The bytes the form needs, as snprintf counts them; 0 and an empty
 *         text where it is spelled one way, or for a form its category does
 *         not have.
 */
size_t
d_desc_internal_entry_form_other(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
);

// 3.3    Categories
//------------------------------------------------------------------------------
/**
 * @brief A word category's .lex name.
 *
 * @param[in] _category  the category.
 * @return Its name; "" for 0 and past the last.
 */
const char*
d_desc_internal_category_name(
    unsigned _category
);

/**
 * @brief A word category by its .lex name, compared byte for byte.
 *
 * @param[in] _name  the name.
 * @param[in] _size  its size in bytes.
 * @return The category, or 0 for none.
 */
unsigned
d_desc_internal_category_find(
    const char* _name,
    size_t      _size
);

/**
 * @brief A lexicon flag by its .lex name, compared byte for byte (DS145 C).
 *
 * @param[in] _name  the name.
 * @param[in] _size  its size in bytes.
 * @return The flag's bit, D_DESC_FLAG_*, or 0 for none.
 */
unsigned
d_desc_internal_flag_find(
    const char* _name,
    size_t      _size
);

// 3.4    Features by dimension
//------------------------------------------------------------------------------
//   the dimensions the engine itself names (number, person, tense, mood,
// verb form, gender, case), as a language has them. The engine reads every
// dimension through its language, since dimensions no one language has both
// may share bits (desc_layout.h).

// D_DESC_DIM
//   macro: a dimension's bits in the language's features.
// A macro, as it pastes the dimension's name onto D_DESC_DIMENSION_.
#define D_DESC_DIM(_l, _d)                                                  \
    ((_l)->layout->dims[D_DESC_DIMENSION_##_d])

// D_DESC_VAL
//   macro: a value of a dimension there: 0 where the language has no such
// dimension, so that a default the engine adds says nothing.
// A macro, as it pastes the value's name onto D_DESC_FEATURE_.
#define D_DESC_VAL(_l, _d, _v)                                              \
    (D_DESC_FEATURE_##_v & D_DESC_DIM(_l, _d))

// D_DESC_IS
//   macro: whether features say a value of a dimension: never, where the
// language has no such dimension.
// A macro, as it pastes the value's name onto D_DESC_FEATURE_.
#define D_DESC_IS(_l, _f, _d, _v)                                             \
    ( (D_DESC_DIM(_l, _d) != 0u) &&                                           \
      (((_f) & D_DESC_DIM(_l, _d)) == D_DESC_FEATURE_##_v) )


//==============================================================================
// 4.  THE GRAMMAR
//==============================================================================

// 4.1    Elements
//------------------------------------------------------------------------------
//   an element of a pattern: its type, what a slot takes, and a slot's modes.

// D_DESC_ELEM_LIT
//   constant: a word or mark.
#define D_DESC_ELEM_LIT      1u

// D_DESC_ELEM_ART
//   constant: the indefinite article: "a" or "an".
#define D_DESC_ELEM_ART      2u

// D_DESC_ELEM_SLOT
//   constant: a word, a number, a text, a category.
#define D_DESC_ELEM_SLOT     3u

// D_DESC_ELEM_LIST
//   constant: items joined by a separator and a conjunction.
#define D_DESC_ELEM_LIST     4u

// D_DESC_ELEM_MANY
//   constant: none or more items, side by side.
#define D_DESC_ELEM_MANY     5u

// D_DESC_ELEM_OPT
//   constant: [ ... ]: words that may be left out.
#define D_DESC_ELEM_OPT      6u

// D_DESC_ELEM_ALT
//   constant: {a|b}: words of which one is said.
#define D_DESC_ELEM_ALT      7u

// D_DESC_ELEM_AGREE
//   constant: {is|are@1}: the form agrees.
#define D_DESC_ELEM_AGREE    8u

// D_DESC_ELEM_LEMMA
//   constant: {=avoir@1}: a word by its lemma, in the form its features and
// agreement want, binding no slot.
#define D_DESC_ELEM_LEMMA    9u

// D_DESC_TAKE_NOUN to D_DESC_TAKE_WH
//   constants: what a slot takes: a word of a category, a number, a text or
// any word.

// D_DESC_TAKE_NOUN
//   constant: a noun.
#define D_DESC_TAKE_NOUN       1u

// D_DESC_TAKE_NAME
//   constant: a name.
#define D_DESC_TAKE_NAME       2u

// D_DESC_TAKE_ADJ
//   constant: an adjective.
#define D_DESC_TAKE_ADJ        3u

// D_DESC_TAKE_VERB
//   constant: a verb.
#define D_DESC_TAKE_VERB       4u

// D_DESC_TAKE_NUMBER
//   constant: a number, or a sum.
#define D_DESC_TAKE_NUMBER     5u

// D_DESC_TAKE_TEXT
//   constant: a quoted text.
#define D_DESC_TAKE_TEXT       6u

// D_DESC_TAKE_WORD
//   constant: any word, as it is.
#define D_DESC_TAKE_WORD       7u

// D_DESC_TAKE_UNIT
//   constant: a unit.
#define D_DESC_TAKE_UNIT       8u

// D_DESC_TAKE_PRONOUN
//   constant: a pronoun.
#define D_DESC_TAKE_PRONOUN    9u

// D_DESC_TAKE_ADV
//   constant: an adverb.
#define D_DESC_TAKE_ADV       10u

// D_DESC_TAKE_PREP
//   constant: a preposition.
#define D_DESC_TAKE_PREP      11u

// D_DESC_TAKE_MODAL
//   constant: a modal.
#define D_DESC_TAKE_MODAL     12u

// D_DESC_TAKE_WH
//   constant: a wh word.
#define D_DESC_TAKE_WH        13u

// D_DESC_TAKE_CATEGORY
//   constant: a category: this bit, with the category's id below it.
#define D_DESC_TAKE_CATEGORY 0x100u

// D_DESC_MODE_NEW
//   constant: a word no lexicon has, too.
#define D_DESC_MODE_NEW         0x01u

// D_DESC_MODE_PLURAL
//   constant: a plural only.
#define D_DESC_MODE_PLURAL      0x02u

// D_DESC_MODE_SINGULAR
//   constant: a singular only.
#define D_DESC_MODE_SINGULAR    0x04u

// D_DESC_MODE_BASE
//   constant: a verb's base form.
#define D_DESC_MODE_BASE        0x08u

// D_DESC_MODE_ONE
//   constant: a list of one is a list.
#define D_DESC_MODE_ONE         0x10u

// D_DESC_MODE_PAST
//   constant: a verb's past.
#define D_DESC_MODE_PAST        0x20u

// D_DESC_MODE_SILENT
//   constant: bound and agreed with, never written: a subject Latin drops.
#define D_DESC_MODE_SILENT      0x40u

// D_DESC_MODE_FRAMED
//   constant: a verb with frames only (4.8): a relative clause's verb that
// takes phrases (L32 B).
#define D_DESC_MODE_FRAMED      0x80u

// D_DESC_MODE_STATE
//   constant: a verb flagged state only: French's imparfait, written for a
// state's past (DS121 B).
#define D_DESC_MODE_STATE       0x100u

// D_DESC_MODE_ORDINAL
//   constant: a number said as an ordinal only, "first", "2nd"; a number slot
// without it takes none, so that "first stack" is no count (DS92 to DS95).
#define D_DESC_MODE_ORDINAL     0x200u

// D_DESC_MODE_UNACCUSATIVE
//   constant: a verb flagged unaccusative only: French's passé composé with
// être, "5 est allé sur la pile" (DS128 A).
#define D_DESC_MODE_UNACCUSATIVE 0x400u

// D_DESC_MODE_PASSIVE
//   constant: a verb not flagged unaccusative only, one with a passive:
// French's "la pile est vidée", which leaves "5 est allé sur la pile" to
// the past (DS141 A).
#define D_DESC_MODE_PASSIVE      0x800u

// D_DESC_MODE_TO
//   constant: a verb whose to= is the slot's word (its symbol), or none where
// the slot names none (.to=): French's "vous essayez d'empiler" after
// essayer to=de, "vous voulez empiler" after vouloir, which says none
// (DS164 A); English's "make it stop" after make to=bare (DS207 A).
#define D_DESC_MODE_TO           0x1000u

// D_DESC_MODE_SE
//   constant: a verb whose se= is the slot's (its separator, D_DESC_SE_*):
// .se=yes, a verb said with its subject's own pronoun always; .se=intr, one
// said so where it has no object; .se= one said so never; .se either of the
// first two, D_INTERNAL_DESC_SE_ANY (DS170 A).
#define D_DESC_MODE_SE           0x2000u

// D_DESC_MODE_SELF
//   constant: a pronoun no meaning holds, its subject's own (DS170 A): read
// agreeing with the slot it agrees with, and written as the pronoun of that
// slot's person and number, in the form the slot wants: French's "vous" of
// "vous vous rappelez", "se" of "la pile se vide".
#define D_DESC_MODE_SELF         0x4000u

// D_DESC_MODE_OBJ
//   constant: a verb whose obj= is the slot's (its separator's second byte,
// D_DESC_OBJ_*): .obj=to, one whose object, with an infinitive, is one given
// to; .obj= one whose object is its object (DS168 A).
#define D_DESC_MODE_OBJ          0x8000u

// D_DESC_MODE_CLITIC
//   constant: a pronoun flagged clitic only, one a question can put after its
// verb and a hyphen: French's "empile-t-il 5 ?" (DS189 A).
#define D_DESC_MODE_CLITIC       0x10000u

// D_DESC_MODE_INVERTED
//   constant: a clause asked inverted, after the mark that says so
// (D_INTERNAL_DESC_ASKED; DS193 A): written with a hyphen and its subject's
// pronoun after its verb, and no mark, and read once they are taken back
// (d_desc_internal_uninvert).
#define D_DESC_MODE_INVERTED     0x20000u

// D_DESC_MODE_TO_OF
//   constant: a category's slot, .to, that agrees with a verb's: its part is
// said by a line whose to= is the word that verb's lexicon line says, and read
// by any at a cost where it is another: French's {TO.to@2}, "vous commencez à
// dépiler" and "vous essayez de dépiler" by one line of a clause (DS196 A).
#define D_DESC_MODE_TO_OF        0x40000u

// D_DESC_MODE_TAKES_OBJ to D_DESC_MODE_TAKES_ING
//   constants: a verb with a frame that takes the complement, and, where a slot
// names several, one with a frame that takes them all: English's
// {verb.base.takesobj.takesthat}, tell of "tell me the stack is empty", and
// not push (DS211 A). They stand in the order of D_DESC_FRAME_OBJ to
// D_DESC_FRAME_ING (4.8).

// D_DESC_MODE_TAKES_OBJ
//   constant: a verb whose frame takes an object.
#define D_DESC_MODE_TAKES_OBJ    0x80000u

// D_DESC_MODE_TAKES_THAT
//   constant: a verb whose frame takes a clause after "that".
#define D_DESC_MODE_TAKES_THAT   0x100000u

// D_DESC_MODE_TAKES_TO
//   constant: a verb whose frame takes an infinitive.
#define D_DESC_MODE_TAKES_TO     0x200000u

// D_DESC_MODE_TAKES_AS
//   constant: a verb whose frame takes what its object is taken as.
#define D_DESC_MODE_TAKES_AS     0x400000u

// D_DESC_MODE_TAKES_COMP
//   constant: a verb whose frame takes what its object is kept or found as.
#define D_DESC_MODE_TAKES_COMP   0x800000u

// D_DESC_MODE_TAKES_ING
//   constant: a verb whose frame takes an -ing form, what one begins, stops or
// likes doing (DS206 A).
#define D_DESC_MODE_TAKES_ING    0x1000000u

// D_DESC_MODE_PERSON
//   constant: a noun or a pronoun flagged person only, one that says a person:
// French's "chez l'utilisateur" (DS221 A).
#define D_DESC_MODE_PERSON       0x2000000u

// D_INTERNAL_DESC_MODE_TAKES
//   macro: the complements a slot's modes name, as a frame's bits
// (D_DESC_FRAME_*); 0 for none.
#define D_INTERNAL_DESC_MODE_TAKES(_mode)                                      \
    (((unsigned)(_mode) >> 19) & 0x3Fu)

// D_INTERNAL_DESC_ASKED
//   constant: the mark a grammar puts before a clause asked inverted, an
// inverted question mark in UTF-8: never written, and read in the place of the
// hyphen before the subject's pronoun (DS193 A).
#define D_INTERNAL_DESC_ASKED    "\xC2\xBF"

// D_INTERNAL_DESC_SE_ANY
//   constant: a .se slot's se=: a verb said with its subject's own pronoun,
// always or where it has no object (DS170 A).
#define D_INTERNAL_DESC_SE_ANY   3u

// D_INTERNAL_DESC_SLOT_SE
//   macro: the se= a verb slot's .se= takes (D_DESC_SE_*, or
// D_INTERNAL_DESC_SE_ANY): its separator's first byte (DS170 A).
#define D_INTERNAL_DESC_SLOT_SE(_e)                                            \
    ((unsigned)((_e)->separator & 0xFFu))

// D_INTERNAL_DESC_SLOT_OBJ
//   macro: the obj= a verb slot's .obj= takes (D_DESC_OBJ_*): its separator's
// second byte (DS168 A).
#define D_INTERNAL_DESC_SLOT_OBJ(_e)                                           \
    ((unsigned)(((_e)->separator >> 8) & 0xFFu))

// dj_desc_elem
//   struct: one element of a pattern. A slot's number is 0-based; an OPT's or
// ALT's words are elements lo to hi, an ALT's alternatives split at LIT
// elements whose symbol is 0.
struct dj_desc_elem
{
    uint8_t            type;        // a D_DESC_ELEM_ type
    uint8_t            slot;        // SLOT, LIST, MANY: the slot it fills
    uint8_t            agree;       // AGREE, and a verb SLOT: the slot it
                                    // agrees with, 1-based; 0 none
    uint8_t            bit;         // OPT, ALT: its first bit among the
                                    // choices
    uint16_t           take;        // D_DESC_TAKE_*
    uint32_t           mode;        // D_DESC_MODE_*
    uint32_t           symbol;      // LIT: its word; LIST: its conjunction;
                                    // LEMMA: the word's lemma or sense; a
                                    // verb SLOT .to=: its verb's to=, 0
                                    // for none (DS164 A)
    uint32_t           separator;   // LIST: between items; AGREE: the plural
                                    // form; a verb SLOT: its .se= and
                                    // .obj= (D_INTERNAL_DESC_SLOT_SE,
                                    // D_INTERNAL_DESC_SLOT_OBJ; DS170 A,
                                    // DS168 A)
    dj_desc_features   want;        // SLOT, LEMMA: D_DESC_FEATURE_* it wants
    uint16_t           lo;          // OPT, ALT: its first word's element
    uint16_t           hi;          // OPT, ALT: the element past its last
};

// 4.2    Constructions
//------------------------------------------------------------------------------
// D_DESC_USE_BOTH
//   constant: read and written.
#define D_DESC_USE_BOTH    0u

// D_DESC_USE_READ
//   constant: read, never written.
#define D_DESC_USE_READ    1u

// D_DESC_USE_SAY
//   constant: written, never read.
#define D_DESC_USE_SAY     2u

// D_INTERNAL_DESC_ORDERED
//   constant: how many constructions of one category the writer puts in order,
// the most a category may have that write: a grammar with more is refused when
// loaded (DS193 A).
#define D_INTERNAL_DESC_ORDERED  1024u

// dj_desc_construction
//   struct: a pattern of words and the term it means.
struct dj_desc_construction
{
    uint32_t                     name;      // its name's symbol
    uint16_t                     category;  // the category it reads
    uint16_t                     lo;        // its first element
    uint16_t                     hi;        // the element past its last
    uint8_t                      slots;     // how many slots it fills
    uint8_t                      tone;      // a D_DESC_TONE_ tone
    uint8_t                      use;       // a D_DESC_USE_ use
    uint8_t                      bits;      // the choices' bits it uses
    int16_t                      rank;      // rank=N: within its tier, the
                                            // lower is written sooner
    uint8_t                      cost;      // added to a reading's penalty
    uint8_t                      address;   // address=: 0 for none, else
                                            // D_DESC_ADDRESS_* + 1: written
                                            // only where the style asks
                                            // for it (DS123 B)
    uint8_t                      asking;    // asking=: the same, by
                                            // D_DESC_ASKING_*
    uint8_t                      unbound;   // 1: written only where no
                                            // noun was written before it
                                            // in the sentence, a pronoun's
                                            // antecedent (DS128 A)
    uint8_t                      number;    // number=: 0 none, 1 sg, 2 pl:
                                            // the number of what it makes,
                                            // which a verb agrees with
                                            // (DS151 A), read so too
                                            // (DS163 A); in writing, what
                                            // agrees with the slot it
                                            // fills takes it (DS167 A)
    uint8_t                      loose;     // loose: 1: its clause's parts
                                            // are put in the order a clause
                                            // has them as it is read, and
                                            // found in any as it is written
                                            // (DS222 A)
    uint8_t                      gapped;    // 1: its meaning is a clause with
                                            // a (gap) of its own, which a
                                            // (fill ...) fills (DS222 A)
    uint8_t                      led;       // 1: the line says to=, the word
                                            // its infinitive is said after
                                            // (DS196 A)
    uint32_t                     to;        // that word's symbol; 0 for none,
                                            // a bare infinitive
    uint8_t                      clause;    // where its meaning says a
                                            // clause: 0 nowhere, 1 the
                                            // meaning, 2 + i its item i;
                                            // with D_DESC_CLAUSE_RELATIVE
                                            // for (rel ...), and
                                            // D_DESC_CLAUSE_PASSIVE (4.8)
    const struct dj_desc_term*   meaning;   // the term it means
    uint32_t                     head;      // the meaning's head, if fixed
    uint8_t                      lead;      // the slot whose features the
                                            // reading has: the one the
                                            // meaning is, or names first;
                                            // 0xFF none
    uint8_t                      fixed;     // how much of its meaning is
                                            // not slots: (on (np top)) 3,
                                            // ($1 $2) 0; the more, the
                                            // sooner it is written
    uint16_t                     phrases;   // the slots that read ARG, a
                                            // verb's phrases, a bit each
                                            // (4.8)
    uint16_t                     datives;   // of those, the slots that read
                                            // DAT, a receiver said first
                                            // (DS97 A), a bit each
    uint16_t                     takes;     // the .to slots, whose parts are
                                            // what the verb takes, a bit each
                                            // (DS196 A)
};

// D_INTERNAL_DESC_FILL
//   constant: what heads a meaning made of a clause with its gap filled (DS222
// A): (fill $1 X), the clause $1 with X where its (gap) is: French's "qui"
// and a clause with no subject, (question (fill $1 (wh who))).
#define D_INTERNAL_DESC_FILL "fill"

// D_INTERNAL_DESC_ADD
//   constant: what heads a meaning made of a clause with a part more (DS222
// A): (add $2 (wh $1)), the clause $2 with the part in its place among the
// others, "quand" and a clause.
#define D_INTERNAL_DESC_ADD  "add"

// D_DESC_CATEGORIES_MOST
//   constant: the most categories a grammar has (D_CFG_DESC_CATEGORIES).
#define D_DESC_CATEGORIES_MOST ((unsigned)D_CFG_DESC_CATEGORIES)

// D_DESC_CATEGORY_WORDS
//   constant: how many 64 bits a set of them is.
#define D_DESC_CATEGORY_WORDS ((D_DESC_CATEGORIES_MOST + 63u) / 64u)

// dj_desc_category_set
//   struct: some of a grammar's categories, a bit each by its index.
struct dj_desc_category_set
{
    uint64_t words[D_DESC_CATEGORY_WORDS];
};

// 4.3    Expect lines
//------------------------------------------------------------------------------
// dj_desc_expect
//   struct: a conflict a grammar declares it expects (DS3 A): "expect A B on
// W... # why", or "expect A shift on W...". A and B are each a construction's
// name or a piece, which step 4's frontend makes a rule of, by the piece's name
// (d_desc_internal_piece_name: [that], {many PRE}); the words are terminals, as
// the report names them (d_desc_internal_terminal_name). Step 4's frontend
// checks them against the tables (desc_lr.c). Or "expect NAME like CORE #
// why" (DS143 A): each conflict NAME makes as it ends is declared as CORE's
// are, by the lines that name CORE, after every other line; it has no words.
struct dj_desc_expect
{
    uint32_t   first;       // a symbol: a name, or a piece's name
    uint32_t   second;      // likewise; 0 for the shift; a like line's CORE
    uint32_t   words;       // its first word in the grammar's expect_words
    uint32_t   line;        // its line in the text it was added from
    uint16_t   word_count;  // how many words
    uint16_t   text;        // that text: the grammar's texts before it
    uint8_t    like;        // 1 for a like line
};

// dj_desc_fold
//   struct: a fold line's (DS137 C): "fold NAME : VARIANT => FACT", a meaning
// that says a fact another way, $1 to $12 bound in it, and the fact's one
// meaning, made of what they bound. A reading folds the variant into the
// fact, where the session folds (d_desc_set_fold); writing does always, but
// for the folds a style leaves out, so a fact is said as its one sentence.
struct dj_desc_fold
{
    uint32_t                   name;     // a symbol: a pack's after its name
    const struct dj_desc_term* variant;  // the meaning folded
    const struct dj_desc_term* fact;     // the meaning it folds into
    uint8_t                    scope;    // where it applies (DS146 A):
                                         // D_DESC_FOLD_EVERYWHERE, _TOP or
                                         // _UNDER
    uint32_t                   under;    // _UNDER: the head it applies under
    uint32_t                   classes[D_CFG_DESC_SLOTS];
                                         // each slot's class, "$1:{noun.
                                         // kind}" (DS145 C): a symbol,
                                         // "noun.kind"; 0 for any term
};

// D_DESC_FOLD_EVERYWHERE
//   constant: a fold that applies at every depth, as one that says nothing.
#define D_DESC_FOLD_EVERYWHERE 0u

// D_DESC_FOLD_TOP
//   constant: "at top": a statement's, a question's or a command's clause
// alone, or the term folded itself (DS146 A).
#define D_DESC_FOLD_TOP        1u

// D_DESC_FOLD_UNDER
//   constant: "under HEAD": within a term whose head is HEAD (DS146 A).
#define D_DESC_FOLD_UNDER      2u

// 4.4    The grammar
//------------------------------------------------------------------------------
struct dj_desc_adjunct;

// dj_desc_grammar
//   struct: a session's grammar: its elements, its constructions, its
// categories, its expect lines, its adjunct lines and its fold lines.
struct dj_desc_grammar
{
    struct dj_desc_elem*           elems;         // every pattern's elements
    size_t                         elem_count;    // how many
    size_t                         elem_capacity; // how many fit
    struct dj_desc_construction*   constructions; // its constructions
    size_t                         count;         // how many
    size_t                         capacity;      // how many fit
    uint32_t                       categories[D_DESC_CATEGORIES_MOST];
                                                  // each category's symbol
    size_t                         category_count;
                                                  // how many
    uint32_t                       sentence;      // S's id
    uint32_t                       question;      // Q's id
    struct dj_desc_expect*         expects;       // its expect lines
    size_t                         expect_count;  // how many
    size_t                         expect_capacity;
                                                  // how many fit
    uint32_t*                      expect_words;  // theirs, in turn
    size_t                         expect_word_count;
                                                  // how many
    size_t                         expect_word_capacity;
                                                  // how many fit
    size_t                         texts;         // the texts given
                                                  // d_desc_grammar
    uint32_t                       left;          // a category that can
                                                  // begin with itself, its
                                                  // symbol; 0 for none. Step
                                                  // 5's parser reads it; the
                                                  // chart reader, the
                                                  // oracle, refuses it
    struct dj_desc_category_set    open;          // the categories a pack
                                                  // may add to ("open"
                                                  // lines)
    struct dj_desc_adjunct*        adjuncts;      // the phrases any verb
                                                  // may take (4.8)
    size_t                         adjunct_count; // how many
    size_t                         adjunct_capacity;
                                                  // how many fit
    struct dj_desc_fold*           folds;         // its fold lines, the
                                                  // core's first (DS137 C)
    size_t                         fold_count;    // how many
    size_t                         fold_capacity; // how many fit
    uint32_t*                      named;         // the index, made for a
                                                  // set at its first use
                                                  // (desc_grammar.c, 7):
                                                  // where each construction
                                                  // is, by its name's symbol,
                                                  // a hash table of places
                                                  // and 1, 0 for none
    size_t                         named_size;    // its entries, a power of 2
    uint16_t*                      lines;         // each category's that
                                                  // write, in the order the
                                                  // writer weighs them
    uint32_t                       line_first[D_DESC_CATEGORIES_MOST + 1u];
                                                  // where each category's
                                                  // begin, and the end
    uint64_t                       indexed;       // the digest of the set the
                                                  // index is for; 0 for none
};

/**
 * @brief A category by its name: the grammar's, or a new one at the end.
 *
 * @param[in,out] _session  the session: its grammar and symbols.
 * @param[in]     _name     the name.
 * @param[in]     _size     its size in bytes.
 * @return Its id, or -1 past D_DESC_CATEGORIES_MOST.
 */
int
d_desc_internal_grammar_category(
    struct dj_desc* _session,
    const char*     _name,
    size_t          _size
);

/**
 * @brief Whether a set of categories has one.
 *
 * @param[in] _set       the set.
 * @param[in] _category  the category's index.
 * @return 1 when it has, else 0.
 */
int
d_desc_internal_category_in(
    const struct dj_desc_category_set* _set,
    size_t                             _category
);

/**
 * @brief The grammar's index made for the set as it stands, where it is not
 *        yet: where each construction is by its name, and each category's
 *        constructions that write, those with the more of their meaning fixed
 *        first, then by rank, then as the grammar has them.
 *
 * @param[in,out] _session  the session: its grammar.
 * @return 0; or -1 with no memory, and there is no index.
 */
int
d_desc_internal_grammar_index(
    struct dj_desc* _session
);

/**
 * @brief Where a construction is in a grammar, by its name: the first of that
 *        name, by the index where there is one.
 *
 * @param[in] _g     the grammar, its index for it as it stands or none.
 * @param[in] _name  the construction's name, a symbol.
 * @return Its index, or the grammar's count for none.
 */
size_t
d_desc_internal_grammar_named(
    const struct dj_desc_grammar* _g,
    uint32_t                      _name
);

// 4.5    Terminals and pieces by name
//------------------------------------------------------------------------------
/**
 * @brief A terminal's name, as step 4's frontend and an expect line give it:
 *        a word or a mark, folded; the article "a"; a word slot
 *        {take[.new][.base][.features][.to=word]}; a lemma
 *        {=lemma[.new][.base][.features]}.
 *
 * @note The features are those the reader reads by: a verb slot that agrees
 *       and says no tense or mood reads the present indicative, so its
 *       features say so. .silent is not in it: the reader reads a silent
 *       slot as it reads any other. Two elements of one name read the same
 *       tokens the same way.
 *
 * @param[in]  _session   the session.
 * @param[in]  _e         the element.
 * @param[out] _out       the name, terminated where it fits.
 * @param[in]  _capacity  its size in bytes.
 * @return Its length, as snprintf counts it; 0 for an element that is no
 *         terminal.
 */
size_t
d_desc_internal_terminal_name(
    const struct dj_desc*      _session,
    const struct dj_desc_elem* _e,
    char*                      _out,
    size_t                     _capacity
);

/**
 * @brief Whether a slot's .to= takes a verb (DS164 A): a slot without it takes
 *        any; one with it, a verb whose to= is its word, or one with none
 *        where it names none. A verb no lexicon has says none.
 *
 * @param[in] _session  the session: its names.
 * @param[in] _e        the slot.
 * @param[in] _entry    the verb's entry, or NULL for none.
 * @return 1 when it does, else 0.
 */
int
d_desc_internal_to_takes(
    const struct dj_desc*       _session,
    const struct dj_desc_elem*  _e,
    const struct dj_desc_entry* _entry
);

/**
 * @brief Whether a slot's .se= takes a verb (DS170 A): a slot without it takes
 *        any; .se=yes a verb said with its subject's own pronoun always,
 *        .se=intr one said so where it has no object, .se= one said so
 *        never, and .se either of the first two. A verb no lexicon has is
 *        said so never.
 *
 * @param[in] _e      the slot.
 * @param[in] _entry  the verb's entry, or NULL for none.
 * @return 1 when it does, else 0.
 */
int
d_desc_internal_se_takes(
    const struct dj_desc_elem*  _e,
    const struct dj_desc_entry* _entry
);

/**
 * @brief Whether a slot's .obj= takes a verb (DS168 A): a slot without it
 *        takes any; .obj=to a verb whose object, with an infinitive, is one
 *        given to, .obj= one whose object is its object. A verb no lexicon
 *        has is the second.
 *
 * @param[in] _e      the slot.
 * @param[in] _entry  the verb's entry, or NULL for none.
 * @return 1 when it does, else 0.
 */
int
d_desc_internal_obj_takes(
    const struct dj_desc_elem*  _e,
    const struct dj_desc_entry* _entry
);

/**
 * @brief The name of the piece that begins at an element, as an expect line
 *        and step 4's frontend give it, one way for every way of writing it.
 *
 * @note A terminal's name; {CAT}, without the features it wants; [...];
 *       {a b|c}; {is|are}, without its agreement; {many X}; {list X w},
 *       {list1 X w}, {join X w}, X a category's name or a word slot's
 *       terminal name without its braces. Pieces in a piece are one space
 *       apart.
 *
 * @param[in]  _session   the session.
 * @param[in]  _index     the element's index in the grammar.
 * @param[out] _out       the name, terminated where it fits.
 * @param[in]  _capacity  its size in bytes.
 * @return Its length, as snprintf counts it.
 */
size_t
d_desc_internal_piece_name(
    const struct dj_desc* _session,
    size_t                _index,
    char*                 _out,
    size_t                _capacity
);

/**
 * @brief The element after the piece that begins at an element: past an
 *        option's or a choice's own elements.
 *
 * @param[in] _grammar  the grammar.
 * @param[in] _index    the piece's first element.
 * @return The element after it.
 */
size_t
d_desc_internal_piece_end(
    const struct dj_desc_grammar* _grammar,
    size_t                        _index
);

// 4.6    Step 4's tables, as step 5 sees them
//------------------------------------------------------------------------------
//   a build of the LR tables (desc_lr.h): the element a table terminal was
// made from - the first of its name, or the article's - and the element a
// piece's handle was made from.

struct dj_desc_lr;

/**
 * @brief The element a table terminal was first made from.
 *
 * @param[in] _lr        the build.
 * @param[in] _terminal  the terminal.
 * @return The element, or NULL for the end of the input and any terminal
 *         desc did not make.
 */
const struct dj_desc_elem*
d_desc_internal_lr_terminal_elem(
    const struct dj_desc_lr* _lr,
    uint32_t                 _terminal
);

/**
 * @brief The element a piece's handle was first made from.
 *
 * @param[in] _lr      the build.
 * @param[in] _handle  the handle.
 * @return The element, or NULL for a construction's handle and any that is
 *         not a piece's.
 */
const struct dj_desc_elem*
d_desc_internal_lr_piece_elem(
    const struct dj_desc_lr* _lr,
    uint32_t                 _handle
);

// 4.7    A pack's grammar
//------------------------------------------------------------------------------
//   a pack's grammar, as d_desc_internal_compose adds it (desc_grammar.c): its
// constructions named by the pack, each in a category it may use.

// dj_desc_scope
//   struct: the scope a pack's grammar is read in: its name, the categories
// before it, those it extends and those it defines.
struct dj_desc_scope
{
    const char*   prefix;         // the pack's name: "container.stack"
    size_t        base;           // the categories the core's and the
                                  // program's grammars made
    uint64_t      extends;        // those it adds to, by index
    uint32_t      defines[D_DESC_CATEGORIES_MOST];   // its own, by symbol
    size_t        define_count;   // how many
};

/**
 * @brief Adds a grammar's text to the session's, in a scope or none.
 *
 * @note A text refused leaves the grammar as it was.
 *
 * @param[in,out] _session       the session: its grammar.
 * @param[in]     _text          the text.
 * @param[in]     _size          its size in bytes.
 * @param[in]     _scope         a pack's scope, or NULL for the core's and
 *                               the program's.
 * @param[out]    _why           why a text was refused; may be NULL.
 * @param[in]     _why_capacity  its size in bytes.
 * @return 0; the first bad line's number; or -1 for no session or text,
 *         or a grammar refused as a whole: a category that may read itself
 *         and nothing more, or one that reads no words.
 */
int
d_desc_internal_grammar_scoped(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    const struct dj_desc_scope* _scope,
    char*                       _why,
    size_t                      _why_capacity
);

// 4.8    Verb frames and adjuncts
//------------------------------------------------------------------------------
//   a verb's frames (DS26 A; L31 B, L32 B, L59 B), its lexicon entry's frame=
// fields: what it takes besides its subject - an object, a "that" clause, "to"
// and a verb, a name as, an adjective after its object (DS207 A), another
// verb's -ing form (DS206 A) - and the phrases it takes, each a preposition and
// the role it marks. A clause of a verb with frames is read only as one of them
// lets, each phrase in the role its frame gives; one a frame does not list may
// be an adjunct, a phrase any verb may take (DS27 A; a grammar's adjunct
// lines), at the cost its line gives. A verb with no frame reads as it did.
// Frames are a lexicon line's: a word a lexicon's source gives takes none and
// hides none, so a session keeps what it looks up while its layers stay as
// they were.

// D_DESC_FRAME_OBJ to D_DESC_FRAME_ING
//   constants: what a frame says its verb takes besides its phrases, a bit
// each, by the role its construction writes: (obj O), (that C), (to C), (as
// N), (comp A) and (ing C).

// D_DESC_FRAME_OBJ
//   constant: an object.
#define D_DESC_FRAME_OBJ           0x01u

// D_DESC_FRAME_THAT
//   constant: a clause said or known.
#define D_DESC_FRAME_THAT          0x02u

// D_DESC_FRAME_TO
//   constant: a clause wanted or tried, "to" and a verb.
#define D_DESC_FRAME_TO            0x04u

// D_DESC_FRAME_AS
//   constant: what a thing is called or named.
#define D_DESC_FRAME_AS            0x08u

// D_DESC_FRAME_COMP
//   constant: what its object is kept, left or found as, an adjective after
// it: "keep the stack empty" (DS207 A).
#define D_DESC_FRAME_COMP          0x10u

// D_DESC_FRAME_ING
//   constant: what its subject begins, stops or likes doing, a verb's -ing
// form: "stop pushing 5" (DS206 A).
#define D_DESC_FRAME_ING           0x20u

// D_DESC_FRAME_MARKS
//   constant: the most phrases one frame lists, D_CFG_DESC_FRAME_PHRASES
// (DS67 A): the room every frame read has; a lexicon may take fewer.
#define D_DESC_FRAME_MARKS         ((unsigned)D_CFG_DESC_FRAME_PHRASES)

// D_DESC_FRAME_TEXT
//   constant: the longest a frame's text may be, in bytes,
// D_CFG_DESC_FRAME_TEXT.
#define D_DESC_FRAME_TEXT          ((size_t)D_CFG_DESC_FRAME_TEXT)

// D_DESC_CLAUSE_RELATIVE
//   constant: a construction's clause is a relative clause's, (rel ...), its
// verb read by a slot: the verb takes only the phrases its frame lists, no
// adjunct (L32 B), and none without frames.
#define D_DESC_CLAUSE_RELATIVE     0x80u

// D_DESC_CLAUSE_PASSIVE
//   constant: a construction's clause is a passive's, its meaning saying
// (voice passive): an adjunct line marked passive applies to it (DS32 A).
#define D_DESC_CLAUSE_PASSIVE      0x40u

// D_DESC_CLAUSE_WHERE
//   constant: the bits of a construction's clause that say where its meaning
// writes the clause (desc_frames.c), the marks above them left out.
#define D_DESC_CLAUSE_WHERE        0x3Fu

// D_DESC_ADJUNCT_COST
//   constant: what an adjunct line's phrase costs on a verb when the line
// gives no cost (DS27 A): one more than a phrase after a noun (POST, cost=1),
// so that the noun's reading is the cheaper where there is one.
#define D_DESC_ADJUNCT_COST        2u

// dj_desc_frame_mark
//   struct: a phrase a frame lists: its preposition, and the role it marks, as
// texts in the frame's own.
struct dj_desc_frame_mark
{
    const char*   marker;       // the preposition: "on"
    const char*   role;         // the role it marks: "onto"
    uint8_t       marker_size;  // its size in bytes
    uint8_t       role_size;    // the role's
    uint8_t       needed;       // 1 where the clause must have it ("!")
    uint8_t       dative;       // 1 where its phrase may be said first,
                                // as an object ("+", DS97 A)
};

// dj_desc_frame
//   struct: one frame of a verb's: what it must take and may take besides its
// phrases (D_DESC_FRAME_*), and the phrases it takes.
struct dj_desc_frame
{
    uint8_t                     need;   // what it must take
    uint8_t                     may;    // what it may leave out
    uint8_t                     count;  // how many phrases
    struct dj_desc_frame_mark   marks[D_DESC_FRAME_MARKS];
};

// D_INTERNAL_DESC_FRAMES_SEEN_BITS
//   constant: the bits that pick one of a session's kept lookups.
#define D_INTERNAL_DESC_FRAMES_SEEN_BITS 6u

// D_INTERNAL_DESC_FRAMES_SEEN
//   constant: how many lookups of a word as a verb or a preposition a session
// keeps for its frames.
#define D_INTERNAL_DESC_FRAMES_SEEN (1u << D_INTERNAL_DESC_FRAMES_SEEN_BITS)

// dj_internal_desc_seen
//   struct: a lookup a session keeps: the word's text, as a lemma or a
// symbol's text holds it, its category, and the entry the layers have for it.
struct dj_internal_desc_seen
{
    const char*                   text;      // the word, by its address
    const struct dj_desc_entry*   found;     // its entry, or NULL for none
    unsigned                      category;  // the category looked in
};

// dj_desc_adjunct
//   struct: an adjunct line's phrase: a preposition, the role it marks, what
// it costs on a verb, and whether its line is a passive's (DS32 A): such a
// phrase is the verb's in a passive clause, of any verb, and nothing in an
// active one.
struct dj_desc_adjunct
{
    uint32_t   marker;   // the preposition's symbol
    uint32_t   role;     // the role's
    uint8_t    cost;     // added to a reading's penalty
    uint8_t    passive;  // 1: a passive's agent
};

// dj_desc_refusal
//   struct: what a verb's frames refused last in a reading, kept so that a
// sentence nothing reads says why (desc_session.c): the verb, and a receiver
// said first that no frame's "+" lets (DS109 C), or a phrase none of its
// frames lists, or a complement said that none takes, or one
// each of them needs and is not said; or, where a frame lacks only a phrase
// it needs (DS79 A), that phrase, with the complements the others lack; or a
// word said before its infinitive that is not the verb's (DS196 A); and the
// token after the clause, where reading had to go on from.
struct dj_desc_refusal
{
    const char*   verb;          // the verb's lemma, or NULL for none kept
    const char*   frames;        // its frames, "|" between
    const char*   lacking;       // a needed phrase's preposition a frame
                                 // lacks, in frames; or NULL
    uint32_t      marker;        // the phrase's preposition, or 0
    uint8_t       lacking_size;  // lacking's size in bytes
    uint8_t       extra;         // a complement none takes
                                 // (D_DESC_FRAME_*), or 0
    uint8_t       needs;         // a complement each needs, or 0; with
                                 // lacking, those the other frames lack
    uint8_t       dative;        // 1 for a receiver said first, as an
                                 // object, that no frame's "+" lets
                                 // (DS109 C), else 0
    uint8_t       led;           // 1 for an infinitive said after another
                                 // word than its verb's (DS196 A), else 0
    const char*   word;          // that word, or NULL for none said
    const char*   to;            // the verb's to=, or NULL for none
    size_t        end;           // the token after the clause
};

/**
 * @brief Reads one frame, a frame= field's value: items one space or more
 *        apart, each obj, that, to or as, with a "?" when it may be left out,
 *        or a phrase, PREPOSITION>ROLE, with a "!" when the clause must have
 *        it (DS79 A).
 *
 * @note A frame may be empty: the verb takes nothing. One that names a
 *       complement twice, a preposition twice, or more than D_DESC_FRAME_MARKS
 *       phrases, or is longer than D_DESC_FRAME_TEXT, is refused. A lexicon
 *       holds its frames to its own limit as it reads them
 *       (d_desc_internal_frame_phrases).
 *
 * @param[in]  _text   the frame.
 * @param[in]  _size   its size in bytes.
 * @param[out] _frame  the frame: what it needs and may take, how many
 *                     phrases, and their marks, which point into _text; a
 *                     mark past its count is left as it was, and on -1 the
 *                     frame is not to be read.
 * @return 0, or -1 when it is no frame.
 */
int
d_desc_internal_frame_read(
    const char*           _text,
    size_t                _size,
    struct dj_desc_frame* _frame
);

/**
 * @brief How many phrases a frame's text lists, its items with a '>' in them,
 *        whether or not the frame reads: so that a frame past a limit is
 *        refused for that, as it lists it.
 *
 * @param[in] _text  the frame.
 * @param[in] _size  its size in bytes.
 * @return the count.
 */
size_t
d_desc_internal_frame_phrases(
    const char* _text,
    size_t      _size
);

/**
 * @brief Plans a construction for its verb's frames: where its meaning says a
 *        clause, the verb's own (d_desc_internal_frames_fit), and which slots
 *        read its phrases, those that take the category ARG or PP.
 *
 * @param[in,out] _session  the session: its grammar and symbols.
 * @param[in,out] _x        the construction, its pattern and meaning made:
 *                          its clause and phrases are set.
 */
void
d_desc_internal_frames_plan(
    struct dj_desc*              _session,
    struct dj_desc_construction* _x
);

/**
 * @brief Whether a slot's modes take a verb by its frames, read or written: a
 *        .framed slot one that has any, its lemma's entry, the first through
 *        the session's layers' own entries, having them; a .takesobj slot and
 *        its like one with a frame that takes each complement they name,
 *        whether it must or may (DS211 A); any other slot any verb.
 *
 * @param[in,out] _session  the session: the lookups it keeps.
 * @param[in]     _mode     the slot's modes, D_DESC_MODE_*.
 * @param[in]     _lemma    the verb's lemma, as an entry or a symbol holds
 *                          it: kept by its address.
 * @return 1 when they do, else 0.
 */
int
d_desc_internal_frames_mode(
    struct dj_desc* _session,
    uint32_t        _mode,
    const char*     _lemma
);

/**
 * @brief A construction's clause held to its verb's frames: read only as a
 *        frame lets, at the cheapest, each phrase in the role it marks there;
 *        a verb with no frame reads as it did, but takes no phrase in a
 *        relative clause (L32 A, until its frames come).
 *
 * @param[in,out] _session  the session: its words and scratch.
 * @param[in]     _x        the construction.
 * @param[in]     _slots    the slots' terms.
 * @param[in]     _word     the last verb it read, whose own frames may let
 *                          what its sense's first word's do not, where it is
 *                          the clause's (DS195 A); `NULL` for none.
 * @param[in,out] _made     its meaning, made new from its slots: a phrase's
 *                          role is written over in it.
 * @param[in,out] _added    what it adds to the penalty: an adjunct's cost.
 * @param[out]    _why      when no frame lets it be, the verb and the part
 *                          none takes or each needs, where one is to blame;
 *                          its end is not set; may be `NULL`.
 * @return 0; 1 when no frame lets the clause be; -1 when the scratch is
 *         spent.
 */
int
d_desc_internal_frames_fit(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term* const*  _slots,
    const struct dj_desc_entry*        _word,
    struct dj_desc_term*               _made,
    unsigned*                          _added,
    struct dj_desc_refusal*            _why
);

/**
 * @brief The clause a term says where a construction's meaning says one: the
 *        term itself, or one of its items.
 *
 * @param[in] _x     the construction.
 * @param[in] _term  the term.
 * @return the clause, its verb a symbol; `NULL` where the term has none there.
 */
const struct dj_desc_term*
d_desc_internal_frames_clause(
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _term
);

/**
 * @brief A clause with its gap filled, or with a part more in its place
 *        (D_INTERNAL_DESC_FILL, D_INTERNAL_DESC_ADD; DS222 A).
 *
 * @param[in,out] _session  the session: its symbols and scratch.
 * @param[in]     _clause   the clause.
 * @param[in]     _part     what fills its gap; or the part, (HEAD ...).
 * @param[in]     _add      1 for a part more, 0 to fill the gap.
 * @return the clause, made new; `NULL` for a term that is none, one with no
 *         gap, or one that has the part, and when the scratch is spent.
 */
struct dj_desc_term*
d_desc_internal_clause_made(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _part,
    int                        _add
);

/**
 * @brief A clause as d_desc_internal_clause_made was given it: one of its parts
 *        taken out, or what the part is replaced by a gap.
 *
 * @param[in,out] _session  the session: its symbols and scratch.
 * @param[in]     _clause   the clause.
 * @param[in]     _at       the part's index in it.
 * @param[in]     _add      1 to take the part out, 0 to leave a gap in it.
 * @return the clause, made new, or `NULL` when the scratch is spent.
 */
const struct dj_desc_term*
d_desc_internal_clause_less(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    size_t                     _at,
    int                        _add
);

/**
 * @brief Whether a verb's frames let it take what a clause gives it, as a
 *        construction writes the clause (DS195 A): some frame lists each
 *        complement it has, its object, a clause, an infinitive, a name as and
 *        an adjective, and each phrase, or an adjunct line does and the verb
 *        does not refuse it (DS221 A).
 *
 * @param[in,out] _session  the session: its words.
 * @param[in]     _x        the construction.
 * @param[in]     _slots    the slots' terms, the construction's meaning fitted
 *                          to the term.
 * @param[in]     _said     the term, as d_desc_internal_frames_unmap gives it.
 * @param[in]     _verb     the verb's entry, or `NULL` for one no lexicon has.
 * @return 2 when they do, or it has none; 1 when they do and each needs what
 *         the clause does not say; else 0.
 */
int
d_desc_internal_frames_let(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term* const*  _slots,
    const struct dj_desc_term*         _said,
    const struct dj_desc_entry*        _verb
);

/**
 * @brief A term as a construction writes it, its clause's phrases each with
 *        the preposition its verb's frames mark the role with (L59 B): (onto
 *        X) written "sur X" where a frame has sur>onto. A role a frame marks
 *        with itself is written as itself, onto>onto; one no frame marks, as
 *        an adjunct line marks it, else as itself.
 *
 * @param[in,out] _session  the session: its words and scratch.
 * @param[in]     _x        the construction.
 * @param[in]     _term     the term.
 * @param[in]     _verb     the entry the clause's verb is written with
 *                          (DS195 A), or `NULL` for one no lexicon has.
 * @return the term, or a copy of it with roles written over; `NULL` when the
 *         scratch is spent.
 */
const struct dj_desc_term*
d_desc_internal_frames_unmap(
    struct dj_desc*                    _session,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _term,
    const struct dj_desc_entry*        _verb
);


//==============================================================================
// 5.  TERMS
//==============================================================================

// 5.1    Terms in an arena
//------------------------------------------------------------------------------
/**
 * @brief A term of a kind, from an arena: no flags, no symbol, no items.
 *
 * @param[in,out] _arena  the arena.
 * @param[in]     _kind   its kind.
 * @return The term, or NULL when the arena cannot meet it.
 */
struct dj_desc_term*
d_desc_internal_term_new(
    struct dj_arena* _arena,
    unsigned         _kind
);

/**
 * @brief A copy of a term in an arena, sharing nothing with it: its items,
 *        and a word's senses in other domains, copied too.
 *
 * @param[in,out] _arena  the arena.
 * @param[in]     _term   the term.
 * @return The copy, or NULL when the arena cannot finish it; what it made
 *         stays in the arena.
 */
const struct dj_desc_term*
d_desc_internal_term_copy(
    struct dj_arena*           _arena,
    const struct dj_desc_term* _term
);

/**
 * @brief Reads one term, written as desc_term.h writes it, in an arena.
 *
 * @param[in,out] _session  the session: its symbols.
 * @param[in,out] _arena    the arena.
 * @param[in]     _text     the text.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _slots    1 when $n and $n... slots may stand in it.
 * @return The term, or NULL for a text that is not one term.
 */
const struct dj_desc_term*
d_desc_internal_term_parse(
    struct dj_desc*  _session,
    struct dj_arena* _arena,
    const char*      _text,
    size_t           _size,
    int              _slots
);

// 5.2    Sums
//------------------------------------------------------------------------------
//   sums (desc_calc.c): an operator by its sense, and by its head in a tree;
// the words a session says a sense with; what a sum reads from a token; and
// freeing what the session read sums with.

// D_DESC_CALC_INFIX
//   constant: an operator between two operands.
#define D_DESC_CALC_INFIX    1u

// D_DESC_CALC_PREFIX
//   constant: an operator before one.
#define D_DESC_CALC_PREFIX   2u

// D_DESC_CALC_OPEN
//   constant: an explicit form: "the sum of 3, 4 and 5".
#define D_DESC_CALC_OPEN     3u

// D_DESC_CALC_GROUP
//   constant: a group: "the quantity 2 plus 3,".
#define D_DESC_CALC_GROUP    4u

// D_DESC_CALC_PART
//   constant: a part of one: "and".
#define D_DESC_CALC_PART     5u

// dj_desc_calc_op
//   struct: an operator of a sum, by its sense in the lexicon (an op
// entry's: "+", "sum").
struct dj_desc_calc_op
{
    const char*   sense;       // its sense
    const char*   head;        // its head in a tree ("+"); NULL for a group
                               // or a part
    const char*   open;        // the sense of its explicit form ("sum" for
                               // +), or NULL
    uint8_t       form;        // a D_DESC_CALC_ form
    uint8_t       right;       // 1: it groups from the right (^)
    uint8_t       arity;       // its operands: 1, 2, or 0 for a list of two
                               // or more
    int32_t       precedence;  // its precedence; a form's, the floor its
                               // last operand is read at
};

struct dj_desc_calc;

/**
 * @brief An operator by its sense.
 *
 * @param[in] _sense  the sense; may be NULL.
 * @return The operator, or NULL for none.
 */
const struct dj_desc_calc_op*
d_desc_internal_calc_op(
    const char* _sense
);

/**
 * @brief A tree's operator by its head: the one said between its operands,
 *        or before its one (neg).
 *
 * @param[in] _head  the head.
 * @return The operator, or NULL for a head no sum has.
 */
const struct dj_desc_calc_op*
d_desc_internal_calc_head(
    const char* _head
);

/**
 * @brief The words a session says an operator's sense with.
 *
 * @param[in] _session  the session.
 * @param[in] _sense    the sense.
 * @return The words, or NULL where no lexicon has them.
 */
const char*
d_desc_internal_calc_words(
    const struct dj_desc* _session,
    const char*           _sense
);

/**
 * @brief What a sum reads from a token, kept in the token's spot: (calc
 *        TREE), or a number with its sign word ("minus 5").
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart: the token's spot.
 * @param[in]     _at       the token.
 * @param[out]    _end      the token after it.
 * @return The term, or NULL for a token no sum begins at, a sum that is only
 *         a number the slot reads already, or a spent scratch.
 */
const struct dj_desc_term*
d_desc_internal_calc_read(
    struct dj_desc*       _session,
    struct dj_desc_chart* _chart,
    size_t                _at,
    size_t*               _end
);

/**
 * @brief Frees what the session read sums with.
 *
 * @param[in,out] _session  the session.
 */
void
d_desc_internal_calc_free(
    struct dj_desc* _session
);

// 5.3    A term's number
//------------------------------------------------------------------------------
/**
 * @brief A term's number, as agreement asks it.
 *
 * @param[in] _session  the session: its symbols and sums.
 * @param[in] _term     the term; may be NULL.
 * @return 0 one, 1 more than one, 2 not known.
 */
unsigned
d_desc_internal_plural(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
);


//==============================================================================
// 6.  READING
//==============================================================================

// 6.1    Traces and results
//------------------------------------------------------------------------------
//   which constructions read a result, as a tree, and where each stood; a
// node is shared by every result that holds it, so its children are an
// array. A construction's children are its slots', in order: NULL for a
// word's. A list's node ({list X and}) and a run's ({many X}) hold the node
// of the list or run so far and the item it adds; a list's first holds its
// first item alone, and a run's first, empty, nothing.

// D_DESC_TRACE_CONSTRUCTION
//   constant: a construction's node.
#define D_DESC_TRACE_CONSTRUCTION  0u

// D_DESC_TRACE_LIST
//   constant: a list's node.
#define D_DESC_TRACE_LIST          1u

// D_DESC_TRACE_RUN
//   constant: a run's node.
#define D_DESC_TRACE_RUN           2u

// dj_desc_trace
//   struct: a node of a reading's trace.
struct dj_desc_trace
{
    const struct dj_desc_trace* const*   kids;      // its children
    uint32_t                             name;      // 0 for a list or a run
    uint32_t                             choices;   // a construction's
    uint16_t                             count;     // how many children
    uint16_t                             start;     // its first token
    uint16_t                             end;       // the token after its
                                                    // last
    uint8_t                              kind;      // D_DESC_TRACE_*
    uint8_t                              reserved;  // 0
};

// dj_desc_result
//   struct: one way a category reads from a token on: where it ends, its
// term, and what it saw. A reading step 5's parser made also says how many
// fillers it left out (DS6 A), which its penalty leaves out, and their words
// as the report's ignored says them (NULL for none).
struct dj_desc_result
{
    struct dj_desc_result*        next;      // the next, in a list
    const struct dj_desc_term*    term;      // what it means
    const struct dj_desc_trace*   trace;     // what read it
    struct dj_desc_tally          values;    // numbers seen as values
    struct dj_desc_tally          counts;    // and as counts
    const struct dj_desc_entry*   entry;     // a word's: its entry and form
    const struct dj_desc_construction* line; // a category's: what read it
    const struct dj_desc_entry*   verb;      // a category's that means a verb:
                                             // the word read (DS196 A)
    const char*                   skipped;   // the fillers left out, or NULL
    dj_desc_features              features;  // D_DESC_FEATURE_*
    uint8_t                       form;      // a word's form
    uint16_t                      end;       // the token after its last
    uint16_t                      penalty;   // its penalty
    uint8_t                       plural;    // 0 one, 1 more, 2 not known
    uint8_t                       serial;    // the serial comma: 0 none
                                             // seen, 1 left out, 2 said
    uint8_t                       grouping;  // 1 digits that should be
                                             // grouped, 2 grouped
    uint8_t                       ignored;   // how many fillers left out
};

// 6.2    The chart
//------------------------------------------------------------------------------
// dj_desc_lexeme
//   struct: a lexical analysis at a token; analysis.words counts tokens.
// Where the session's lexicons give the same word, in the same form, more
// than one sense (L21 A), the lexeme is one, its entry the core's if the
// core has the word, and senses holds each other domain's sense.
struct dj_desc_lexeme
{
    struct dj_desc_analysis   analysis;     // the analysis
    const uint32_t*           senses;       // pairs of symbols: a domain's
                                            // name and its sense
    uint16_t                  layer;        // the layer it was found in
    uint16_t                  sense_count;  // how many pairs
};

// dj_desc_spot
//   struct: what the chart knows of one token: the lexemes it begins, what a
// sum reads from it (desc_calc.c), and the number read there.
struct dj_desc_spot
{
    struct dj_desc_lexeme*        lexemes;       // the lexemes it begins
    const struct dj_desc_term*    sum;           // what a sum reads there
    const struct dj_desc_term*    number;        // the number read there
    uint16_t                      count;         // how many lexemes
    uint16_t                      sum_end;       // the token after the sum
    uint16_t                      number_taken;  // the number's tokens
    uint8_t                       done;          // 1: its lexemes are found
    uint8_t                       known;         // any lexicon has it
    uint8_t                       sum_done;      // 1: the sum is read
    uint8_t                       number_done;   // 1: the number is read
};

// dj_desc_memo
//   struct: a category's readings at a token, as the chart remembers them.
struct dj_desc_memo
{
    struct dj_desc_result*   results;  // the readings
    uint8_t                  state;    // 0 not begun, 1 reading, 2 done
};

// D_DESC_EXPECTED
//   constant: the most things expected the chart keeps (D_CFG_DESC_EXPECTED).
#define D_DESC_EXPECTED ((unsigned)D_CFG_DESC_EXPECTED)

// dj_desc_chart
//   struct: one sentence's reading: its tokens, each token's spot, each
// category's memo at each token, and what was expected at the furthest token
// reached.
struct dj_desc_chart
{
    const struct dj_desc_token*   tokens;          // the tokens
    size_t                        count;           // how many
    struct dj_desc_spot*          spots;           // a spot a token
    struct dj_desc_memo*          memo;            // [category][token]
    size_t                        far;             // the furthest token
                                                   // reached
    uint32_t                      expected[D_DESC_EXPECTED];
                                                   // what was expected
                                                   // there, as symbols
    uint8_t                       expected_word[D_DESC_EXPECTED];
                                                   // 1 a word to quote, 0
                                                   // what a slot takes
                                                   // ("a noun")
    size_t                        expected_count;  // how many
    int                           spent;           // 1 once the scratch is
                                                   // spent
    int                           quiet;           // 1: a match that fails
                                                   // records nothing (step
                                                   // 5's lattice)
    struct dj_desc_refusal        refused;         // what a verb's frames
                                                   // refused last (4.8)
};

/**
 * @brief Prepares a chart to read tokens: its spots and its memo, in the
 *        session's scratch.
 *
 * @param[in,out] _session  the session: its scratch and grammar.
 * @param[out]    _chart    the chart.
 * @param[in]     _tokens   the tokens; they must outlive the chart.
 * @param[in]     _count    how many.
 * @return 0, or -1 when the scratch is spent.
 */
int
d_desc_internal_chart_open(
    struct dj_desc*             _session,
    struct dj_desc_chart*       _chart,
    const struct dj_desc_token* _tokens,
    size_t                      _count
);

/**
 * @brief The readings of a category that span the whole sentence, as the
 *        chart found them: equal meanings merged, each at its lowest penalty.
 *
 * @param[in,out] _session   the session: its scratch.
 * @param[in,out] _chart     the chart.
 * @param[in]     _category  the category.
 * @return The readings, copies in the scratch, or NULL for none.
 */
struct dj_desc_result*
d_desc_internal_chart_read(
    struct dj_desc*       _session,
    struct dj_desc_chart* _chart,
    uint32_t              _category
);

/**
 * @brief Every lexeme a token begins, through every layer: keys of one to
 *        D_DESC_LEMMA_WORDS tokens, joined by a space where the text had one
 *        ("goal box") and by nothing where it had none ("m/s^2").
 *
 * @note An entry of a higher layer hides one of a lower with its lemma and
 *       category: the program's words over the core's. A pack's hides none
 *       and is hidden by none: it carries its domain's sense (L21 A).
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart: the token's spot.
 * @param[in]     _at       the token.
 * @return The token's spot; found once a chart.
 */
const struct dj_desc_spot*
d_desc_internal_spot(
    struct dj_desc*       _session,
    struct dj_desc_chart* _chart,
    size_t                _at
);

/**
 * @brief Whether a slot that takes a word no lexicon has never reads this one
 *        as new: a word of a closed class (a determiner, a preposition, a
 *        conjunction, an auxiliary, a wh word, a particle, a pronoun, a
 *        modal), one flagged function, or a filler ("please", "just",
 *        "kindly"), which a sentence can lose and mean the same (DS7 A).
 *
 * @note Both readers ask here, so neither reads "push please" as pushing a
 *       new noun.
 *
 * @param[in] _entry  the entry.
 * @return 1 when it is such a word, else 0.
 */
int
d_desc_internal_function_word(
    const struct dj_desc_entry* _entry
);

/**
 * @brief A number as the {number} slot reads it at a token; an ordinal is
 *        none.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart: the token's spot, read once a chart.
 * @param[in]     _at       the token.
 * @param[out]    _out      its term, or NULL for none.
 * @return The tokens it takes, 0 for none.
 */
size_t
d_desc_internal_read_number(
    struct dj_desc*             _session,
    struct dj_desc_chart*       _chart,
    size_t                      _at,
    const struct dj_desc_term** _out
);

// 6.3    Pieces
//------------------------------------------------------------------------------
//   what a node of step 5's forest read (desc_glr.c), as the reader hands it
// on. `at` is its first token, past any filler the parser left out before
// it: D_DESC_PIECE_NOWHERE for a piece that read none. Pieces are made once
// and shared: the parser's forest packs what reads alike.

// D_DESC_PIECE_WORD
//   constant: a word or a mark: nothing more to say.
#define D_DESC_PIECE_WORD     1u

// D_DESC_PIECE_RESULT
//   constant: a slot's, a list's or a construction's reading: result.
#define D_DESC_PIECE_RESULT   2u

// D_DESC_PIECE_LEMMA
//   constant: a lemma's word: entry, form, have, and the tokens it took.
#define D_DESC_PIECE_LEMMA    3u

// D_DESC_PIECE_AGREE
//   constant: an agreement's form: said 0 the first, 1 the second.
#define D_DESC_PIECE_AGREE    4u

// D_DESC_PIECE_OPT
//   constant: an optional: said 0 left out, 1 said; kids the pieces it read.
#define D_DESC_PIECE_OPT      5u

// D_DESC_PIECE_ALT
//   constant: a choice: said its alternative; kids the pieces it read.
#define D_DESC_PIECE_ALT      6u

// D_DESC_PIECE_RUN
//   constant: a run of a {many X}: result its items so far, NULL for none.
#define D_DESC_PIECE_RUN      7u

// D_DESC_PIECE_TAIL
//   constant: a list's tail: said 0 "w X", 1 ", w X", 2 ", X" and kids[0] the
// rest; result its X.
#define D_DESC_PIECE_TAIL     8u

// D_DESC_PIECE_EMPTY
//   constant: a construction that read no words: handle its number, kids its
// pieces, and no result, since an empty reading has no token to stand at: it
// is read where it is used (d_desc_internal_read_empty).
#define D_DESC_PIECE_EMPTY    9u

// D_DESC_PIECE_NOWHERE
//   constant: the token of a piece that read none.
#define D_DESC_PIECE_NOWHERE  0xFFFFu

// dj_desc_piece
//   struct: a piece: what a node of step 5's forest read.
struct dj_desc_piece
{
    const struct dj_desc_result*         result;     // a reading, or NULL
    const struct dj_desc_piece* const*   kids;       // the pieces it read
    const struct dj_desc_entry*          entry;      // a lemma's word's entry
    dj_desc_features                     have;       // its form's features
    uint16_t                             kid_count;  // how many pieces
    uint16_t                             at;         // its first token
    uint16_t                             handle;     // an empty
                                                     // construction's number
    uint8_t                              kind;       // a D_DESC_PIECE_ kind
    uint8_t                              said;       // which form,
                                                     // alternative or step
    uint8_t                              form;       // a lemma's word's form
    uint8_t                              words;      // the tokens it took
};

// 6.4    The reader's matching at a token
//------------------------------------------------------------------------------
//   the reader's own matching at a token, for step 5's lattice, and what it
// says it expected there, for the message of a sentence step 5's parser
// cannot read.

/**
 * @brief Whether two verbs say the same word before their infinitive, or
 *        neither one (DS206 A): two readings of one term a to= parts are two,
 *        "arrêtez" of "arrêtez d'empiler 5" and of "arrêtez-vous pour empiler
 *        5", which the infinitive after them tells apart.
 *
 * @param[in] _a  a reading's verb, or `NULL` for none.
 * @param[in] _b  another's, or `NULL`.
 * @return 1 when they do, else 0.
 */
int
d_desc_internal_to_same(
    const struct dj_desc_entry* _a,
    const struct dj_desc_entry* _b
);

/**
 * @brief What fills a word slot - or takes a number, a text, a word - at a
 *        token, recording nothing when it fails.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart.
 * @param[in]     _e        the slot.
 * @param[in]     _at       the token.
 * @return The readings, or NULL for none and for a slot of a category.
 */
struct dj_desc_result*
d_desc_internal_read_slot(
    struct dj_desc*            _session,
    struct dj_desc_chart*      _chart,
    const struct dj_desc_elem* _e,
    size_t                     _at
);

/**
 * @brief A lemma's words at a token, one piece an entry in each set of
 *        features its forms there say: an entry with that lemma or sense, in
 *        a form that agrees with what the element wants.
 *
 * @param[in,out] _session   the session.
 * @param[in,out] _chart     the chart.
 * @param[in]     _e         the lemma's element.
 * @param[in]     _at        the token.
 * @param[out]    _out       the pieces.
 * @param[in]     _capacity  how many it holds.
 * @return How many.
 */
size_t
d_desc_internal_read_lemma(
    struct dj_desc*            _session,
    struct dj_desc_chart*      _chart,
    const struct dj_desc_elem* _e,
    size_t                     _at,
    struct dj_desc_piece*      _out,
    size_t                     _capacity
);

/**
 * @brief Records what the reader says it expected of a terminal's element at
 *        a token, as a failed match records it.
 *
 * @note A word that agrees with what was read before it is every form
 *       agreement could ask for: this is for where the parse's stacks cannot
 *       say what was read (DS9 C).
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart: what was expected.
 * @param[in]     _e        the element.
 * @param[in]     _at       the token.
 */
void
d_desc_internal_read_expect(
    struct dj_desc*            _session,
    struct dj_desc_chart*      _chart,
    const struct dj_desc_elem* _e,
    size_t                     _at
);

// dj_desc_into
//   struct: a piece a path back through the parse's stacks went into, an
// optional said or a choice's alternative, and its first pieces read.
struct dj_desc_into
{
    const struct dj_desc_piece* const*   kids;   // its first pieces read
    size_t                               count;  // how many
    unsigned                             said;   // the alternative; 1 for an
                                                 // optional
};

/**
 * @brief Records what the reader says it expected after a construction's
 *        first pieces, as a path back through the parse's stacks gives them
 *        - and, where the path went into the optional or the choice there,
 *        after the first pieces of each level gone into: the element there,
 *        and for a word that agrees the form what was read asks for, as the
 *        chart reader names it (DS9 A).
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart: what was expected.
 * @param[in]     _x        the construction.
 * @param[in]     _start    its first token.
 * @param[in]     _kids     its first pieces read.
 * @param[in]     _count    how many.
 * @param[in]     _into     the levels gone into, the outermost first.
 * @param[in]     _depth    how many.
 * @param[in]     _at       the token expected at.
 * @return 0, or -1 when there is no such element or the reader would not
 *         read the pieces so.
 */
int
d_desc_internal_read_expect_after(
    struct dj_desc*                    _session,
    struct dj_desc_chart*              _chart,
    const struct dj_desc_construction* _x,
    size_t                             _start,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    const struct dj_desc_into*         _into,
    size_t                             _depth,
    size_t                             _at
);

// 6.5    Step 5's reductions
//------------------------------------------------------------------------------
//   step 5's reductions, as the chart's reader reads. Each gives the result,
// whose penalty is 0, and what the reduction adds to its pieces' cost: a
// construction's own cost and 2 for each agreement not kept, 1 for a list of
// two with a comma before its conjunction. NULL when the reader would not
// read it so (a slot's features refused, no meaning made) or the scratch is
// spent (the chart says so).

/**
 * @brief A construction that read no words (an empty piece), read where it
 *        is used: its result, with no cost of its own, which the parser
 *        counted when it read the piece.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart.
 * @param[in]     _piece    the empty piece.
 * @param[in]     _at       where it is used.
 * @return The result, or NULL when the reader would not read it so.
 */
struct dj_desc_result*
d_desc_internal_read_empty(
    struct dj_desc*             _session,
    struct dj_desc_chart*       _chart,
    const struct dj_desc_piece* _piece,
    size_t                      _at
);

/**
 * @brief A construction read from its first token with its pieces'
 *        readings, one a top-level piece, each where its piece says it was
 *        read.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart.
 * @param[in]     _x        the construction.
 * @param[in]     _at       its first token.
 * @param[in]     _kids     its pieces.
 * @param[in]     _count    how many.
 * @param[out]    _cost     what it adds to their cost.
 * @return The result, or NULL.
 */
struct dj_desc_result*
d_desc_internal_read_construction(
    struct dj_desc*                    _session,
    struct dj_desc_chart*              _chart,
    const struct dj_desc_construction* _x,
    size_t                             _at,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    unsigned*                          _cost
);

/**
 * @brief A list from its first item and its tail.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart.
 * @param[in]     _e        the list.
 * @param[in]     _at       its first token.
 * @param[in]     _first    its first item.
 * @param[in]     _tail     its tail, or NULL for a list of one.
 * @param[out]    _cost     what it adds to their cost.
 * @return The result, or NULL.
 */
struct dj_desc_result*
d_desc_internal_read_list(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    const struct dj_desc_elem*   _e,
    size_t                       _at,
    const struct dj_desc_result* _first,
    const struct dj_desc_piece*  _tail,
    unsigned*                    _cost
);

/**
 * @brief A join from its items so far and one more.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart.
 * @param[in]     _at       its first token.
 * @param[in]     _so_far   its items so far, or NULL for its first.
 * @param[in]     _first    its first item, when there are none so far.
 * @param[in]     _more     the item it adds.
 * @return The result, or NULL.
 */
struct dj_desc_result*
d_desc_internal_read_join(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    size_t                       _at,
    const struct dj_desc_result* _so_far,
    const struct dj_desc_result* _first,
    const struct dj_desc_result* _more
);

/**
 * @brief A run from its items so far and one more.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart.
 * @param[in]     _at       its first token.
 * @param[in]     _so_far   its items so far, or NULL for none.
 * @param[in]     _more     the item it adds.
 * @return The result, or NULL.
 */
struct dj_desc_result*
d_desc_internal_read_run(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    size_t                       _at,
    const struct dj_desc_result* _so_far,
    const struct dj_desc_result* _more
);

// 6.6    Step 5's parser
//------------------------------------------------------------------------------
// dj_desc_stop
//   struct: where step 5's parser stopped when nothing read, as the chart
// reader keeps it for the message: the furthest token the parse was alive at,
// and what could have come there (d_desc_internal_read_expect's, in the order
// of the grammar's terminals), for the session to write as it writes the chart
// reader's (DS8 A); and what a verb's frames refused last (4.8).
struct dj_desc_stop
{
    size_t                   far;             // the furthest token
    uint32_t                 expected[D_DESC_EXPECTED];
                                              // what was expected there
    uint8_t                  expected_word[D_DESC_EXPECTED];
                                              // 1 a word, 0 a name
    size_t                   expected_count;  // how many
    struct dj_desc_refusal   refused;         // what frames refused last
};

struct dj_desc_glr;

/**
 * @brief Reads tokens with step 5's parser (desc_glr.c): their readings as
 *        the category _first, else as _second - S and Q in one parse - best
 *        first, by cost and then construction, each made from its best
 *        derivation and leaving out the fewest fillers among those, its
 *        penalty without them (DS6 A).
 *
 * @note The parser's tables are made at the first reading and again when the
 *       grammar changes; the session keeps its parsers by its sets' digests.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _count    how many.
 * @param[in]     _first    the category read as first.
 * @param[in]     _second   the other.
 * @param[out]    _found    the readings.
 * @param[out]    _stop     where it stopped when nothing read; may be NULL.
 * @return D_DESC_OK with the readings; D_DESC_NO_READING with where it
 *         stopped; D_DESC_BUDGET; or, when the session's grammar could not
 *         be made into tables (parsegen's grammars unable to allocate),
 *         D_DESC_NO_MEMORY or D_DESC_BAD_TEXT.
 */
int
d_desc_internal_glr_read(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    uint32_t                    _first,
    uint32_t                    _second,
    struct dj_desc_result**     _found,
    struct dj_desc_stop*        _stop
);

/**
 * @brief Frees a parser: its build, its tables and its parts.
 *
 * @param[in] _glr  the parser; may be NULL.
 */
void
d_desc_internal_glr_free(
    struct dj_desc_glr* _glr
);

/**
 * @brief Frees every parser a session keeps.
 *
 * @param[in,out] _session  the session: it keeps none after.
 */
void
d_desc_internal_parsers_free(
    struct dj_desc* _session
);


//==============================================================================
// 7.  THE SESSION
//==============================================================================

// 7.1    What a session holds
//------------------------------------------------------------------------------
// dj_desc_symbols
//   struct: the symbols the engine itself uses, made once: each word's or
// head's, by its name.
struct dj_desc_symbols
{
    uint32_t statement, question, command, clause, np, name, det, the;
    uint32_t plural, num, and_, or_, either, quantity, pronoun, apposition;
    uint32_t comma, semicolon, colon, open, close, a, an;
    uint32_t fill, add;  // D_INTERNAL_DESC_FILL, D_INTERNAL_DESC_ADD
};

// dj_desc_seen
//   struct: what a reading saw, as the session keeps it: a reading's seen
// points at `evidence`, its first member, and the session reads the rest.
struct dj_desc_seen
{
    struct dj_desc_evidence   evidence;  // what it saw
    const char*               ignored;   // the words of the fillers it left
                                         // out, as the report's ignored says
                                         // them; NULL for none
};

// dj_desc_text
//   struct: a grammar the program gave a session: lines it holds
// (d_desc_grammar_lines), or a text the session copied (d_desc_grammar).
struct dj_desc_text
{
    const char* const*   lines;  // its lines, or NULL
    char*                text;   // the text, joined or copied
    size_t               size;   // its size in bytes
};

// D_DESC_PARSERS
//   constant: the parsers a session keeps, by the digests of their sets
// (D_CFG_DESC_PARSERS).
#define D_DESC_PARSERS ((size_t)D_CFG_DESC_PARSERS)

struct dj_desc_pack;
struct dj_desc_specs;

// dj_desc
//   struct: a session: a language, its names, its arenas, its lexicons and
// grammar, what it last read, and what its grammar and layers are made of.
struct dj_desc
{
    struct dj_desc_object            object;    // its root
    const struct dj_desc_language*   language;  // its language
    struct dj_text_intern*           names;     // its symbols
    // what lasts the session; a reading's (its tokens, chart and terms,
    // which last until the next); a suggestion's trial reading's; and the
    // one of the two a reading allocates from now
    struct dj_arena                  keep;
    struct dj_arena                  reading;
    struct dj_arena                  trial;
    struct dj_arena*                 scratch;
    struct dj_desc_lexicon*          own;       // its own words
    struct dj_desc_lexicon*          core;      // its language's core's
    // the lexicons it reads through (d_internal_desc_layers), its packs'
    // from layers[pack_layer] on, pack_count of them
    const struct dj_desc_lexicon*    layers[D_CFG_DESC_LEXICONS];
    size_t                           layer_count;
    size_t                           pack_layer;
    struct dj_desc_grammar           grammar;   // its grammar
    struct dj_desc_symbols           sym;       // the engine's symbols
    struct dj_desc_token             tokens[D_CFG_DESC_TOKENS + 1];
                                                // the last reading's tokens
    // contractions read more than one way, as the last tokenizing found
    // them: how many, how many ways each of the first
    // D_CFG_DESC_CONTRACTIONS has, and the way to take each (0 but while
    // d_internal_desc_other_ways reads the others)
    uint8_t                          ambiguous;
    uint8_t                          ways[D_CFG_DESC_CONTRACTIONS + 1];
    uint8_t                          way[D_CFG_DESC_CONTRACTIONS + 1];
    const char*                      text;      // the last reading's text,
    size_t                           size;      // which its caller holds
    struct dj_desc_evidence          heard;     // every reading's, folded
    struct dj_desc_ties              ties;      // what it does with a tie
    // the reader it reads with (D_DESC_READER_*), the one that read its last
    // sentence, and step 5's parser, made at its first reading
    uint8_t                          reader;
    uint8_t                          read_with;
    struct dj_desc_glr*              glr;
    // what it reads sums with, made at its first (desc_calc.c)
    struct dj_desc_calc*             calc;
    // a reading's parts, as d_desc_internal_reading_parts finds them, before it
    // copies them to the reading's arena
    struct dj_desc_part              parts[D_CFG_DESC_PARTS];
    // what its grammar and its layers are made of, made again each time a pack
    // comes or goes (d_desc_internal_compose): the core's grammar, as it was
    // loaded; the program's own texts (d_desc_grammar, d_desc_grammar_lines)
    // and lexicons (d_desc_use), in the order given; and its packs, by name
    const char*                      core_text;
    size_t                           core_size;
    struct dj_desc_text*             texts;
    size_t                           text_count;
    size_t                           text_capacity;
    const struct dj_desc_lexicon*    uses[D_CFG_DESC_LEXICONS];
    size_t                           use_count;
    struct dj_desc_pack*             packs[D_CFG_DESC_PACKS];
    size_t                           pack_count;
    // the digest of the set as it stands, 0 until made (d_desc_digest); the
    // parsers of the last sets it read with, by their digests, the one in
    // glr among them; and the specs' readers, made at the first pack whose
    // text they read (desc_pack.c)
    uint64_t                         digest;
    struct dj_desc_glr*              parsers[D_DESC_PARSERS];
    uint64_t                         parser_digests[D_DESC_PARSERS];
    struct dj_desc_specs*            specs;
    // the lookups its frames made (4.8), and the stamp of its layers they
    // were made with: none is kept once a layer changes, nor once the layers
    // are set again, since a layer freed and another made at its address
    // have the same stamp
    uint64_t                         seen_stamp;
    struct dj_internal_desc_seen     seen[D_INTERNAL_DESC_FRAMES_SEEN];
    // asking which is meant (DS92 A; desc_clarify.c): whether it asks
    // (D_DESC_CLARIFY_*) and the list's bound; the question it holds for the
    // next sentence (D_INTERNAL_DESC_ASKED_*), and the sentence it asked
    // about, copied; and the receivers the last sentence done was about,
    // and how many, for "it", "they" and "which one?" (DS94 A, DS95 A)
    uint8_t                          clarify;
    uint8_t                          clarify_list;
    uint8_t                          asked;
    uint8_t                          about_count;
    // whether a reading folds a variant's meaning into its fact's (DS137
    // C): D_CFG_DESC_FOLD, d_desc_set_fold
    uint8_t                          fold;
    // whether a word's 's reads as "is" as well as the possessive (DS149
    // A): D_CFG_DESC_NOUN_IS, d_desc_set_noun_is
    uint8_t                          noun_is;
    // whether a sentence said otherwise than its logic form's one sentence is
    // said back as it (DS99 A): D_CFG_DESC_MEANT, d_desc_set_meant
    uint8_t                          meant;
    // whether a check says each finding that fails or the first (DS154 C):
    // D_CFG_DESC_CHECK_ALL, d_desc_set_check_all
    uint8_t                          check_all;
    // whether the reader's tables are built with the exact pass (DS147 A):
    // D_CFG_DESC_LR_EXACT, d_desc_set_lr_exact
    uint8_t                          lr_exact;
    // whether d_desc_grammar refuses a text that makes a conflict no line
    // declares (DS142 C): D_CFG_DESC_GRAMMAR_STRICT,
    // d_desc_set_grammar_strict
    uint8_t                          grammar_strict;
    // the most items the reader's tables may hold, all together, or 0 for
    // parsegen's cap (DS142 C): D_CFG_DESC_LR_BUDGET, d_desc_set_lr_budget
    uint32_t                         lr_budget;
    // the fold being fitted, for its slots' classes (DS145 C); NULL between
    const struct dj_desc_fold*       folding;
    // the fold lines a host added (d_desc_fold_add, DS145 C), composed after
    // every grammar; NULL for none
    char*                            fold_text;
    size_t                           fold_size;
    // how many receivers the group offered the last sentence has, for each
    // reply to name its receiver among those of its kind (DS139 C)
    uint8_t                          group_count;
    // whether the question a receiver is being given was asked with a not,
    // for the yes or the no of its answer (DS218 A; d_desc_answer)
    uint8_t                          asks_not;
    uint16_t                         asked_size;
    char                             asked_text[D_CFG_DESC_REPORT_TEXT];
    const struct dj_desc_receiver*   about[D_CFG_DESC_GROUP];
    // the style a conversation writes its replies in while it offers a
    // sentence and writes what is said back, or NULL (d_desc_replying), so
    // that a message is in the reply's address (DS140 B)
    const struct dj_desc_style*      replying;
};

// D_INTERNAL_DESC_ASKED_NONE
//   constant: no question held.
#define D_INTERNAL_DESC_ASKED_NONE     0u

// D_INTERNAL_DESC_ASKED_WHICH
//   constant: which of several receivers is meant.
#define D_INTERNAL_DESC_ASKED_WHICH    1u

// D_INTERNAL_DESC_ASKED_EACH
//   constant: whether a command is meant for each of several ("Do you mean
// todo and chores?").
#define D_INTERNAL_DESC_ASKED_EACH     2u

// D_INTERNAL_DESC_ASKED_READING
//   constant: which of a tie's readings is meant.
#define D_INTERNAL_DESC_ASKED_READING  3u

// 7.2    Words through the layers
//------------------------------------------------------------------------------
/**
 * @brief The entry a word names in a category, through the layers in order:
 *        by lemma first, then by sense, so a writer finds "keeper" from its
 *        sense.
 *
 * @param[in]  _session   the session.
 * @param[in]  _word      the word.
 * @param[in]  _category  the category, or 0 for any.
 * @param[out] _lexicon   the layer it is in.
 * @return The entry, or NULL for none.
 */
const struct dj_desc_entry*
d_desc_internal_find_word(
    const struct dj_desc*          _session,
    const char*                    _word,
    unsigned                       _category,
    const struct dj_desc_lexicon** _lexicon
);

/**
 * @brief The entry the writer says for one it found: where that is flagged
 *        read (DS148 A), the first other entry of its category and sense not
 *        flagged so, through the layers; else the entry.
 *
 * @param[in]     _session  the session.
 * @param[in]     _entry    the entry found, or `NULL`.
 * @param[in,out] _lexicon  the layer it is in, set to the other's where
 *                          another is said.
 * @return the entry to say.
 */
const struct dj_desc_entry*
d_desc_internal_written_word(
    const struct dj_desc*          _session,
    const struct dj_desc_entry*    _entry,
    const struct dj_desc_lexicon** _lexicon
);

/**
 * @brief Says an LR build's findings that fail (desc_pack.c), "; " between
 *        two, the first as far as it fits and each after it where it fits
 *        whole, then how many more; the first alone where the session asks
 *        (d_desc_set_check_all; DS154 C).
 *
 * @param[in]  _session       the session: its texts' names.
 * @param[in]  _lr            the build.
 * @param[in]  _undeclared    1 for its undeclared conflicts alone, 0 for
 *                            every finding that fails.
 * @param[out] _why           where to say them; may be `NULL`.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return how many there are, said or not.
 */
size_t
d_desc_internal_findings_say(
    const struct dj_desc*    _session,
    const struct dj_desc_lr* _lr,
    int                      _undeclared,
    char*                    _why,
    size_t                   _why_capacity
);

/**
 * @brief The session's reader for its grammar as it is (desc_glr.c): its
 *        build, made where it is not yet.
 *
 * @param[in,out] _session  the session.
 * @param[out]    _lr       its LR build; `NULL` where none was made.
 * @return D_DESC_OK, or the build's status: D_DESC_BUDGET past the budget.
 */
int
d_desc_internal_glr_lr(
    struct dj_desc*           _session,
    const struct dj_desc_lr** _lr
);

/**
 * @brief A host's sizes of a header's public structs compared with the
 *        library's (DS153 A, DS157 A): d_desc_check_sizes and
 *        d_desc_lr_check_sizes call it.
 *
 * @param[in]  _names     the structs' names, in order, `NULL` last.
 * @param[in]  _sizes     their sizes as the library has them, 0 last.
 * @param[out] _why       where to name each that differs, with both sizes;
 *                        may be `NULL` when _capacity is 0.
 * @param[in]  _capacity  _why's size in bytes.
 * @param[in]  _ap        the host's sizes, as size_t, in order, then 0.
 * @return how many differ; 0 when none; -1 where the host's list is longer or
 *         shorter than the library's.
 */
int
d_desc_internal_check_sizes(
    const char* const* _names,
    const size_t*      _sizes,
    char*              _why,
    size_t             _capacity,
    va_list            _ap
);

/**
 * @brief A receiver's name in the session's language: the noun whose lemma
 *        or sense it is (d_desc_internal_find_word: "pile" for "stack" in
 *        French, DS120), else the name itself.
 *
 * @param[in] _session  the session.
 * @param[in] _name     the receiver's name, or `NULL`.
 * @return the word, or "" for no name.
 */
const char*
d_desc_internal_receiver_word(
    const struct dj_desc* _session,
    const char*           _name
);

// 7.3    A reading's parts and rank
//------------------------------------------------------------------------------
/**
 * @brief The parts that read a result, from its trace, in the session's
 *        scratch: the whole first, each part after the one it is in.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _trace    the trace.
 * @param[out]    _parts    the parts; NULL with none.
 * @param[out]    _count    how many.
 * @return 0, with none for a reading of more than D_CFG_DESC_PARTS parts;
 *         or -1 when the scratch is spent.
 */
int
d_desc_internal_reading_parts(
    struct dj_desc*             _session,
    const struct dj_desc_trace* _trace,
    const struct dj_desc_part** _parts,
    uint16_t*                   _count
);

/**
 * @brief Ranks a report's readings by the session's ties: in each group of
 *        one cost (penalty and words left out), as its rules part them; then
 *        sorts each group by rank, and sets the report's tied and parted.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _report   the report.
 */
void
d_desc_internal_rank_readings(
    struct dj_desc*        _session,
    struct dj_desc_report* _report
);

// 7.4    Composing
//------------------------------------------------------------------------------
/**
 * @brief Makes the session's grammar and layers again, of the core's, the
 *        program's and the packs'.
 *
 * @param[in,out] _session       the session.
 * @param[out]    _why           why a text was refused; may be NULL.
 * @param[in]     _why_capacity  its size in bytes.
 * @return 0; the first bad line's number when a text is refused - a pack's,
 *         for a category it may not use or define; or -1 with no memory,
 *         the grammar then as far as it got: compose it again without what
 *         was refused.
 */
int
d_desc_internal_compose(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
);

/**
 * @brief The digest of what the session's grammar is made of, as composed:
 *        what its parsers are kept by (desc_pack.c).
 *
 * @param[in,out] _session  the session: the digest kept until the set
 *                          changes.
 * @return The digest; never 0.
 */
uint64_t
d_desc_internal_grammar_digest(
    struct dj_desc* _session
);

// 7.5    Packs
//------------------------------------------------------------------------------
//   what a pack is to the session's other halves (desc_pack.c).

/**
 * @brief A pack's lexicon.
 *
 * @param[in] _pack  the pack.
 * @return Its words, or NULL when it has none.
 */
struct dj_desc_lexicon*
d_desc_internal_pack_lexicon(
    const struct dj_desc_pack* _pack
);

/**
 * @brief A pack's grammar part, as a text.
 *
 * @param[in]  _pack  the pack.
 * @param[out] _size  its size in bytes.
 * @return Its lines, or NULL when the pack holds no grammar.
 */
const char*
d_desc_internal_pack_grammar(
    const struct dj_desc_pack* _pack,
    size_t*                    _size
);

/**
 * @brief A pack's scope: its prefix its name, its base the categories
 *        before it, the categories it extends and those it defines.
 *
 * @param[in,out] _session       the session: its grammar's categories.
 * @param[in]     _pack          the pack.
 * @param[in]     _base          the categories before it.
 * @param[out]    _scope         the scope.
 * @param[out]    _why           why it was refused; may be NULL.
 * @param[in]     _why_capacity  its size in bytes.
 * @return 0, or 1 with why for a category it may not extend or define.
 */
int
d_desc_internal_pack_scope(
    struct dj_desc*            _session,
    const struct dj_desc_pack* _pack,
    size_t                     _base,
    struct dj_desc_scope*      _scope,
    char*                      _why,
    size_t                     _why_capacity
);

/**
 * @brief Frees every pack the session holds, and the specs' readers.
 *
 * @param[in,out] _session  the session.
 */
void
d_desc_internal_packs_free(
    struct dj_desc* _session
);

// 7.6    Writing
//------------------------------------------------------------------------------
/**
 * @brief The session's style when a caller gives none: the knobs', and the
 *        language's serial comma.
 *
 * @param[in]  _session  the session; may be NULL for the knobs' alone.
 * @param[out] _style    the style.
 */
void
d_desc_internal_style_default(
    const struct dj_desc* _session,
    struct dj_desc_style* _style
);

/**
 * @brief Writes a term as a category's constructions say it, laid out as the
 *        language writes a sentence.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _term      the term.
 * @param[in]     _category  the category.
 * @param[in]     _style     the style.
 * @param[out]    _out       the text, terminated where it fits.
 * @param[in]     _capacity  its size in bytes.
 * @return The bytes the text needs, as snprintf counts them, never cut
 *         inside a character; "" and 0 for nothing said.
 */
size_t
d_desc_internal_say_in(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _term,
    uint32_t                    _category,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
);

/**
 * @brief Whether a word begins with a sound a word before it elides to: a
 *        vowel, or one of the language's own ("é", "h"); the word form says
 *        its sentences so too (desc_elicit.c, DS127 A).
 *
 * @param[in] _o     the language's orthography.
 * @param[in] _text  the word.
 * @param[in] _size  its size in bytes.
 * @return 1 when it does, else 0.
 */
int
d_desc_internal_vowel_first(
    const struct dj_desc_orthography* _o,
    const char*                       _text,
    size_t                            _size
);

/**
 * @brief A term with the grammar's fold lines applied (DS137 C): each part's
 *        first, then the term's own, again while one applies, so that a
 *        variant's meaning anywhere in it is its fact's.
 *
 * @param[in,out] _session  the session: its folds, and the scratch the
 *                          folded term is made in.
 * @param[in]     _term     the term.
 * @param[in]     _left     the folds' names left out, NULL-ended; "*" every
 *                          one; NULL none.
 * @return the term folded, or _term where no fold applies or the scratch is
 *         spent.
 */
const struct dj_desc_term*
d_desc_internal_fold_facts(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term,
    const char* const*         _left
);

// 7.7    Offering
//------------------------------------------------------------------------------
//   what d_desc_offer does with one receiver, for d_desc_offer_group to do with
// each of a group's (desc_clarify.c).

/**
 * @brief A reading's meaning given to a receiver, as its domain takes it
 *        (d_desc_scope_meaning).
 *
 * @param[in,out] _session   the session.
 * @param[in]     _receiver  the receiver.
 * @param[in]     _meaning   the meaning.
 * @param[in]     _dry       nonzero to ask whether it would, else to do it.
 * @param[out]    _reply     its reply.
 * @return what the receiver answers, or D_DESC_NO_MEMORY.
 */
int
d_desc_internal_accept(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    const struct dj_desc_term*     _meaning,
    int                            _dry,
    struct dj_desc_reply*          _reply
);

/**
 * @brief A report's reading done by a receiver, as d_desc_offer does the one
 *        it accepts: said back where it saw past a slip, and the report's
 *        status and message its outcome.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _receiver  the receiver.
 * @param[in,out] _report    the report.
 * @param[in]     _index     the reading's.
 * @param[out]    _reply     what the receiver says back.
 * @return the report's status.
 */
int
d_desc_internal_offer_one(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    size_t                         _index,
    struct dj_desc_reply*          _reply
);

/**
 * @brief A refused reading's suggestion, as d_desc_offer gives one: the text
 *        with a word no lexicon had replaced by a near one the receiver would
 *        take, or understand; nothing where suggestions are not built
 *        (D_CFG_DESC_SUGGEST 0).
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence.
 * @param[in]     _size      its size in bytes.
 * @param[in]     _receiver  the receiver that refused it.
 * @param[in,out] _report    the report: its suggestion.
 * @param[in]     _refused   the reading it refused.
 */
void
d_desc_internal_suggest(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    size_t                         _refused
);

// fn_desc_internal_offer
//   function pointer: what offers a sentence read, in a conversation: to one
// receiver (d_desc_offer), or to a group (d_desc_offer_group).
typedef int (*fn_desc_internal_offer)(const void*            _with,
                                      struct dj_desc*        _session,
                                      const char*            _text,
                                      size_t                 _size,
                                      struct dj_desc_report* _report,
                                      struct dj_desc_reply*  _reply);

/**
 * @brief d_desc_converse's run, its sentences offered as _offer offers them:
 *        each read, offered and its reply put.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the text.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _offer    what offers each sentence.
 * @param[in]     _with     its own.
 * @param[in]     _style    how to write the replies, or `NULL`.
 * @param[in]     _put      takes each line of output.
 * @param[in,out] _context  the put's own.
 * @return how many sentences failed; -1 for an argument missing.
 */
int
d_desc_internal_converse(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    fn_desc_internal_offer      _offer,
    const void*                 _with,
    const struct dj_desc_style* _style,
    fn_desc_put                 _put,
    void*                       _context
);

// 7.8    Reading apart
//------------------------------------------------------------------------------
/**
 * @brief Reads a sentence apart from the session's last reading, whose terms,
 *        text and report it leaves as they are: a declaration's template (DS99
 *        A). Its own terms are made in the arena given, and nothing is heard,
 *        said back or suggested.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _arena    the arena, which holds the readings' terms.
 * @param[in]     _text     the sentence; it must last as long as the readings.
 * @param[in]     _size     its size in bytes.
 * @param[out]    _report   the report.
 * @return the report's status.
 */
int
d_desc_internal_read_apart(
    struct dj_desc*        _session,
    struct dj_arena*       _arena,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report
);

/**
 * @brief A meaning as a receiver is given it (d_desc_offer): a request asked
 *        politely as its command (DS98 A), a question said under a verb of
 *        telling or knowing as that question (DS110 C).
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _meaning  the meaning, in its receiver's senses.
 * @return the meaning.
 */
const struct dj_desc_term*
d_desc_internal_given(
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning
);

/**
 * @brief A clause's fields put in the grammar's order (DS144 A), as a fold's
 *        are: those after its verb sorted by their rank, each rank's in the
 *        order they came.
 *
 * @param[in]     _session  the session: its symbols.
 * @param[in,out] _items    the clause's items.
 * @param[in]     _count    how many.
 */
void
d_desc_internal_clause_order(
    const struct dj_desc*       _session,
    const struct dj_desc_term** _items,
    size_t                      _count
);


//==============================================================================
// 8.  WHAT A SENTENCE MEANS TO A DOMAIN
//==============================================================================
//   a domain's declarations (desc_logic.h; DS99 A), read by desc_logic.c, the
// forms made with them by desc_logic_form.c, and said by desc_logic_say.c.

// D_INTERNAL_DESC_LOGIC_ITEMS
//   constant: the most items a list of a meaning or a form may have to be held
// to a domain's sayings.
#define D_INTERNAL_DESC_LOGIC_ITEMS   64u

// 8.1    Kinds
//------------------------------------------------------------------------------
// D_INTERNAL_DESC_KIND_*
//   constants: what a kind's things are.

// D_INTERNAL_DESC_KIND_OWN
//   constant: own: the domain's own thing, its receiver.
#define D_INTERNAL_DESC_KIND_OWN      1u

// D_INTERNAL_DESC_KIND_THING
//   constant: thing: a thing by its noun or its name.
#define D_INTERNAL_DESC_KIND_THING    2u

// D_INTERNAL_DESC_KIND_NUMBER
//   constant: number: an exact number, or a sum.
#define D_INTERNAL_DESC_KIND_NUMBER   3u

// D_INTERNAL_DESC_KIND_WHOLE
//   constant: whole: how many, said before a noun.
#define D_INTERNAL_DESC_KIND_WHOLE    4u

// D_INTERNAL_DESC_KIND_WORD
//   constant: word: a name, one no lexicon has among them.
#define D_INTERNAL_DESC_KIND_WORD     5u

// D_INTERNAL_DESC_KIND_TEXT
//   constant: text: a text in quotes.
#define D_INTERNAL_DESC_KIND_TEXT     6u

// D_INTERNAL_DESC_KIND_ANY
//   constant: any: anything, for what a refuse line's template refuses.
#define D_INTERNAL_DESC_KIND_ANY      7u

// dj_internal_desc_type
//   struct: a kind line: "kind NAME CLASS : PHRASE, PHRASE ...", its phrases
// how a slot of it is said in a template, the first, and its other nouns; "kind
// NAME CLASS of NAME : ...", one that stands where the kind it is of does.
struct dj_internal_desc_type
{
    const char*                name;       // its name
    const char*                phrase;     // how a slot of it is said, then the
                                           // others, commas between
    const struct dj_desc_term* said;       // what that reads as; a word's,
                                           // where a template has one
    uint32_t                   nouns[D_CFG_DESC_LOGIC_NOUNS];
                                           // its nouns, in the domain's senses
    uint8_t                    noun_count; // how many
    uint8_t                    klass;      // D_INTERNAL_DESC_KIND_*
    uint8_t                    of;         // the kind it is one of: its place
                                           // and one, or 0 for none
};

// 8.2    Lines
//------------------------------------------------------------------------------
// D_INTERNAL_DESC_LINE_*
//   constants: what a line declares.

// D_INTERNAL_DESC_LINE_FACT
//   constant: fact NAME : TEMPLATE.
#define D_INTERNAL_DESC_LINE_FACT     1u

// D_INTERNAL_DESC_LINE_DO
//   constant: do NAME : TEMPLATE, or do NAME once : TEMPLATE.
#define D_INTERNAL_DESC_LINE_DO       2u

// D_INTERNAL_DESC_LINE_DEFINE
//   constant: define TEMPLATE = SENTENCE.
#define D_INTERNAL_DESC_LINE_DEFINE   3u

// D_INTERNAL_DESC_LINE_REFUSE
//   constant: refuse KEY : TEMPLATE.
#define D_INTERNAL_DESC_LINE_REFUSE   4u

// D_INTERNAL_DESC_LINE_SHAPE
//   constant: refuse KEY SHAPE.
#define D_INTERNAL_DESC_LINE_SHAPE    5u

// D_INTERNAL_DESC_SHAPE_*
//   constants: the shapes a refuse line names.

// D_INTERNAL_DESC_SHAPE_QUESTION
//   constant: question: one the declarations do not have.
#define D_INTERNAL_DESC_SHAPE_QUESTION   0u

// D_INTERNAL_DESC_SHAPE_STATEMENT
//   constant: statement: one they do not have.
#define D_INTERNAL_DESC_SHAPE_STATEMENT  1u

// D_INTERNAL_DESC_SHAPE_COMMAND
//   constant: command: one whose verb they have, said as none of its templates.
#define D_INTERNAL_DESC_SHAPE_COMMAND    2u

// D_INTERNAL_DESC_SHAPE_TIME
//   constant: time: a question of another time, of how often, or with a modal.
#define D_INTERNAL_DESC_SHAPE_TIME       3u

// D_INTERNAL_DESC_SHAPE_MORE
//   constant: more: a command that says more than its template, %s the word.
#define D_INTERNAL_DESC_SHAPE_MORE       4u

// D_INTERNAL_DESC_SHAPE_NOT
//   constant: not: a command not to do a thing.
#define D_INTERNAL_DESC_SHAPE_NOT        5u

// D_INTERNAL_DESC_SHAPE_OR
//   constant: or: a command to do one of several.
#define D_INTERNAL_DESC_SHAPE_OR         6u

// D_INTERNAL_DESC_SHAPE_RULE
//   constant: rule: a rule told.
#define D_INTERNAL_DESC_SHAPE_RULE       7u

// D_INTERNAL_DESC_SHAPE_NONE
//   constant: none: said after why, where one of several commands is refused.
#define D_INTERNAL_DESC_SHAPE_NONE       8u

// D_INTERNAL_DESC_SHAPE_OTHER
//   constant: other: said after one of several commands not the domain's.
#define D_INTERNAL_DESC_SHAPE_OTHER      9u

// D_INTERNAL_DESC_SHAPES
//   constant: how many shapes there are.
#define D_INTERNAL_DESC_SHAPES          10u

// dj_internal_desc_line
//   struct: a line of a domain's declarations but a kind's and a shape's.
struct dj_internal_desc_line
{
    const char*  name;    // the fact's or the action's name, or the message's
                          // key; "" for a define line
    const char*  left;    // its template
    const char*  right;   // a define line's sentence, or NULL
    uint32_t     number;  // its line in its part
    uint8_t      what;    // D_INTERNAL_DESC_LINE_*
};

// dj_internal_desc_slot
//   struct: a slot, "<number>", "<number 2>": its kind, by its place among the
// kinds, and its number among the slots of the kind; and where its phrase
// stands in a template's text.
struct dj_internal_desc_slot
{
    uint8_t   kind;    // its kind
    uint8_t   number;  // 1, or the number it has
    uint32_t  start;   // its phrase's first byte
    uint32_t  size;    // its size in bytes
};

// dj_internal_desc_atom
//   struct: a fact or an action declared: its name, and its arguments' kinds,
// in the order the kinds are declared.
struct dj_internal_desc_atom
{
    const char*                   name;                    // its name
    struct dj_internal_desc_slot  args[D_CFG_DESC_SLOTS];  // its arguments
    uint8_t                       count;                   // how many
    uint8_t                       act;                     // 1 an action
    uint8_t                       once;                    // 1 an action done
                                                           // once, however it
                                                           // is told
};

// 8.3    Sayings
//------------------------------------------------------------------------------
// D_INTERNAL_DESC_MOOD_*
//   constants: what a template's sentence is.

// D_INTERNAL_DESC_MOOD_STATEMENT
//   constant: a statement.
#define D_INTERNAL_DESC_MOOD_STATEMENT  0x1u

// D_INTERNAL_DESC_MOOD_QUESTION
//   constant: a question.
#define D_INTERNAL_DESC_MOOD_QUESTION   0x2u

// D_INTERNAL_DESC_MOOD_COMMAND
//   constant: a command.
#define D_INTERNAL_DESC_MOOD_COMMAND    0x4u

// D_INTERNAL_DESC_GIVES_*
//   constants: what a saying's form is.

// D_INTERNAL_DESC_GIVES_FACT
//   constant: a fact, said, asked or a condition's.
#define D_INTERNAL_DESC_GIVES_FACT      0x1u

// D_INTERNAL_DESC_GIVES_ASKED
//   constant: a fact asked, whatever says it: "count the numbers".
#define D_INTERNAL_DESC_GIVES_ASKED     0x2u

// D_INTERNAL_DESC_GIVES_ACT
//   constant: an action.
#define D_INTERNAL_DESC_GIVES_ACT       0x4u

// D_INTERNAL_DESC_GIVES_REFUSAL
//   constant: none: refused with its line's message.
#define D_INTERNAL_DESC_GIVES_REFUSAL   0x8u

// dj_internal_desc_saying
//   struct: a template read: the clause it means, its slots $1 to $12, and the
// form that says.
struct dj_internal_desc_saying
{
    const struct dj_desc_term* pattern;                  // its clause
    const struct dj_desc_term* means;                    // its form; NULL a
                                                         // refusal's
    uint32_t                   line;                     // its line, by its
                                                         // place
    uint8_t                    kinds[D_CFG_DESC_SLOTS];  // each slot's kind
    uint8_t                    count;                    // how many slots
    uint8_t                    mood;                     // D_INTERNAL_DESC_
                                                         // MOOD_*
    uint8_t                    gives;                    // D_INTERNAL_DESC_
                                                         // GIVES_*
    uint8_t                    value;                    // "the V of $1 is
                                                         // $2": the slot that
                                                         // is V's value, from
                                                         // 1; else 0
};

// 8.4    The declarations
//------------------------------------------------------------------------------
// dj_desc_logic
//   struct: a domain's declarations: their lines, and what the session's
// grammar and words make of them, made at the first form asked for, and again
// once the set of grammars is another (d_desc_digest), or, where some do not
// read, once its words are.
struct dj_desc_logic
{
    const struct dj_desc_pack*       pack;        // its messages, its name the
                                                  // domain's
    char*                            text;        // its own copy, cut into
                                                  // NUL-ended words
    unsigned                         first;       // the line of the pack it
                                                  // begins at
    struct dj_internal_desc_type     kinds[D_CFG_DESC_LOGIC_KINDS];
    size_t                           kind_count;  // how many
    struct dj_internal_desc_line*    lines;       // its lines
    size_t                           line_count;  // how many
    struct dj_internal_desc_atom*    atoms;       // its facts and actions
    size_t                           atom_count;  // how many
    const char*                      shapes[D_INTERNAL_DESC_SHAPES];
                                                  // each shape's message's key,
                                                  // or NULL
    struct dj_internal_desc_saying*  sayings;     // its templates, read
    size_t                           said;        // how many
    size_t                           room;        // how many fit
    struct dj_arena                  keep;        // their terms
    struct dj_arena                  scratch;     // a template's reading's
    uint64_t                         digest;      // the set they were read in;
                                                  // 0 none yet
    uint64_t                         words;       // the words, likewise
    size_t                           bad;         // how many do not read in it,
                                                  // and are left out
    char                             why[D_CFG_DESC_REPORT_TEXT];
                                                  // why the first does not
};

// 8.5    Making them
//------------------------------------------------------------------------------
/**
 * @brief A domain's declarations, of a pack's logic part.
 *
 * @param[in]  _pack          the pack, which holds them: its messages.
 * @param[in]  _text          the part.
 * @param[in]  _size          its size in bytes.
 * @param[in]  _line          the line of the pack it begins at.
 * @param[out] _why           why a line is refused; may be NULL.
 * @param[in]  _why_capacity  its size in bytes.
 * @param[out] _status        D_DESC_OK, D_DESC_BAD_TEXT or D_DESC_NO_MEMORY.
 * @return The declarations, or NULL.
 */
struct dj_desc_logic*
d_desc_internal_logic_new(
    const struct dj_desc_pack* _pack,
    const char*                _text,
    size_t                     _size,
    unsigned                   _line,
    char*                      _why,
    size_t                     _why_capacity,
    int*                       _status
);

/**
 * @brief Frees a domain's declarations.
 *
 * @param[in,out] _logic  the declarations; NULL is left alone.
 */
void
d_desc_internal_logic_free(
    struct dj_desc_logic* _logic
);

/**
 * @brief Reads a domain's templates with the session's grammar, where they are
 *        not read yet in the set it holds.
 *
 * @note One the session's words do not read is left out: a session may have
 *       words of its own, which say nothing against the pack, and a sentence
 *       they do not read needs no template. d_desc_logic_check refuses it.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _logic    the declarations: their sayings, how many texts are
 *                          left out, and why the first is.
 * @return D_DESC_OK or D_DESC_NO_MEMORY.
 */
int
d_desc_internal_logic_make(
    struct dj_desc*       _session,
    struct dj_desc_logic* _logic
);

// 8.6    Forms
//------------------------------------------------------------------------------
/**
 * @brief A meaning made plain, what is the same to every domain one way: a
 *        possessive as "of", how many as the count asked, no plural beside a
 *        count, "non-" as not, a passive that says by whom as the active, and
 *        equal to X as X.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _term     the meaning, or a part of it.
 * @return the plain meaning; NULL when the scratch is spent.
 */
const struct dj_desc_term*
d_desc_internal_logic_plain(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
);

/**
 * @brief Where in a clause what it is about is said: its subject, or, where it
 *        says what is done to a thing, that thing.
 *
 * @param[in] _session  the session.
 * @param[in] _clause   the clause, plain.
 * @return the place of its (subj X) or (obj X), the one said first, or its
 *         count for a clause with neither.
 */
size_t
d_desc_internal_logic_subject(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _clause
);

/**
 * @brief An argument as it is where "not" is said outside its fact and not
 *        within: of some K, every K, and of every K, some; of no K, not every
 *        K, and of not every K, no K; of each of several, one of them, and of
 *        one, each.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _arg      the argument.
 * @return the argument, itself for one thing or a value; NULL when the scratch
 *         is spent.
 */
const struct dj_desc_term*
d_desc_internal_logic_turn(
    struct dj_desc*            _session,
    const struct dj_desc_term* _arg
);

/**
 * @brief The kind of a name.
 *
 * @param[in] _logic  the declarations.
 * @param[in] _name   the name.
 * @return its place, or the count of kinds for none of it.
 */
size_t
d_desc_internal_logic_named(
    const struct dj_desc_logic* _logic,
    const char*                 _name
);

/**
 * @brief Whether a kind is another, or a kind of it.
 *
 * @param[in] _logic  the declarations.
 * @param[in] _kind   the kind, by its place, or the count of kinds.
 * @param[in] _of     the other, by its place.
 * @return 1 when it is, else 0.
 */
int
d_desc_internal_logic_is(
    const struct dj_desc_logic* _logic,
    size_t                      _kind,
    size_t                      _of
);

/**
 * @brief A meaning of the declarations' own, a define line's sentence, as its
 *        form, its slots left as they are.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in,out] _logic    the declarations: the sayings made so far.
 * @param[in]     _plain    the meaning, plain, its slots in it.
 * @param[out]    _gives    D_INTERNAL_DESC_GIVES_*.
 * @return the form without its head: a fact, or an action; NULL for none.
 */
const struct dj_desc_term*
d_desc_internal_logic_defined(
    struct dj_desc*            _session,
    struct dj_desc_logic*      _logic,
    const struct dj_desc_term* _plain,
    uint8_t*                   _gives
);

/**
 * @brief A sentence of the declarations' own, in the domain's senses, as its
 *        form (d_desc_logic_form).
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in,out] _logic    the declarations, made.
 * @param[in]     _meaning  the sentence, a meaning.
 * @param[in]     _given    1 for a condition said alone, which is no rule: "a
 *                          cart must be full" after "when"; else 0.
 * @param[in]     _it       the kind "it" is in it, its place and one: what the
 *                          rule it is a condition of is of; or 0.
 * @param[out]    _form     its form; NULL unless D_DESC_OK.
 * @param[out]    _reply    why it is refused; may be NULL.
 * @return as d_desc_logic_form.
 */
int
d_desc_internal_logic_back(
    struct dj_desc*             _session,
    struct dj_desc_logic*       _logic,
    const struct dj_desc_term*  _meaning,
    int                         _given,
    size_t                      _it,
    const struct dj_desc_term** _form,
    struct dj_desc_reply*       _reply
);

/**
 * @brief A form with its slots filled by what they bound: a list's item that is
 *        a slot, its term; one left out (_skip) dropped.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _form     the form, or a pattern.
 * @param[in]     _bound    each slot's term.
 * @param[in]     _skip     a slot, from 1, whose items are dropped; 0 for none.
 * @return the term, or NULL for a slot nothing bound or a spent scratch.
 */
const struct dj_desc_term*
d_desc_internal_logic_fill(
    struct dj_desc*                   _session,
    const struct dj_desc_term*        _form,
    const struct dj_desc_term* const* _bound,
    unsigned                          _skip
);

/**
 * @brief How many words a term holds that no lexicon had, and the first.
 *
 * @param[in]     _term   the term, or NULL.
 * @param[in,out] _first  the first, set where none was found before.
 * @return how many.
 */
size_t
d_desc_internal_logic_unknown(
    const struct dj_desc_term*  _term,
    const struct dj_desc_term** _first
);

/**
 * @brief A domain's message, in the address of the reply (d_desc_replying).
 *
 * @param[in] _session  the session.
 * @param[in] _logic    the declarations: their pack.
 * @param[in] _key      the message's key, or NULL.
 * @return the message, "" where the pack has none.
 */
const char*
d_desc_internal_logic_says(
    const struct dj_desc*       _session,
    const struct dj_desc_logic* _logic,
    const char*                 _key
);

D_EXTERN_C_END


#endif  // DJINTERP_SRC_DESC_INTERNAL_H

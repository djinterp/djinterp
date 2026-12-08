/*******************************************************************************
* djinterp [c][desc]                                             desc_internal.h
*
*   desc's parts as its sources share them: what desc adds to the djinterp
* arena every part allocates from, characters, the tokens, the lexicon's
* layout and index, the grammar's compiled constructions, the reader's chart,
* and the session. Nothing here is a promise to callers; desc_session.h and
* its parts are.
*
*
* path:      /src/djinterp/c/desc/desc_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.08
*******************************************************************************/

#ifndef DJINTERP_SRC_DESC_INTERNAL_H
#define DJINTERP_SRC_DESC_INTERNAL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_session.h"    // the API
#include "../../../../inc/djinterp/c/text/text_intern.h"     // symbols
#include "../../../../inc/djinterp/c/memory/arena.h"         // dj_arena


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE ARENA
//==============================================================================

// desc allocates from djinterp's arenas (memory/arena.h): the session's
// keep, its readings' scratch and a lexicon's text, each a struct dj_arena.
// What desc adds to them: memory that starts zeroed, which every part
// relies on, and a copy of a text of a given size, terminated. A request the
// arena cannot meet, past its budget among them, gives NULL.
void* d_desc_arena_get(struct dj_arena* _arena, size_t _size);
char* d_desc_arena_text(struct dj_arena*   _arena,
                        const char*        _text,
                        size_t             _size);


//==============================================================================
// 2.  TEXT
//==============================================================================

// the tokens' kinds and flags
#define D_DESC_TOKEN_WORD      1u
#define D_DESC_TOKEN_NUMBER    2u   // digits, with groups and a point
#define D_DESC_TOKEN_PUNCT     3u
#define D_DESC_TOKEN_TEXT      4u   // quoted: text is the contents
#define D_DESC_TOKEN_SLOT      5u   // {{...}} outside quotes

#define D_DESC_TOKEN_SPACE      0x01u  // whitespace before it
#define D_DESC_TOKEN_CAPITAL    0x02u  // starts with a capital
#define D_DESC_TOKEN_UPPER      0x04u  // two or more letters, all capitals
#define D_DESC_TOKEN_ORDINAL    0x08u  // digits and st, nd, rd or th

// dj_desc_token
//   struct: one token of a sentence: where it is, its text lower-cased (a
// quoted text's contents as written), and that text's symbol.
struct dj_desc_token
{
    uint32_t    start;
    uint32_t    size;
    const char* text;
    uint32_t    length;
    uint32_t    symbol;
    uint16_t    kind;
    uint16_t    flags;
};

struct dj_desc;

size_t d_desc_ordinal_suffix(const struct dj_desc_language*     _language,
                             const char*                        _text,
                             size_t                             _size);
size_t d_desc_tokenize(struct dj_desc*           _session,
                       const char*               _text,
                       size_t                    _size,
                       struct dj_desc_token*     _out,
                       size_t                    _capacity);

// characters, as djinterp's d_source_utf8_decode reads UTF-8 (desc_text.c):
// the bytes of the character at _text[_at] and its code point, a byte that
// begins no well-formed sequence being one character, U+FFFD, so that a walk
// always moves (0 past the end); where the character before _text[_at]
// begins; the length of a letter, a space or a group separator at _text[_at],
// 0 for none; a code point's lower and upper case, for the letters desc
// cases (ASCII's, Latin-1's and the ligature oe), any other being its own;
// ASCII's lower case of a byte; a text lower-cased a character at a time,
// each as long as before (_out may be _text); and whether two terminated
// words are one, case ignored
#define D_DESC_SPACE_SHOWN   0x1u   // a space that shows between two words
#define D_DESC_NOT_UTF8      0xFFFDu
size_t d_desc_char_at(const char*   _text,
                      size_t        _size,
                      size_t        _at,
                      uint32_t*     _code);
size_t d_desc_char_before(const char*   _text,
                          size_t        _at);
size_t d_desc_letter_at(const char*   _text,
                        size_t        _size,
                        size_t        _at);
size_t d_desc_space_at(const char*   _text,
                       size_t        _size,
                       size_t        _at,
                       unsigned*     _kind);
size_t d_desc_group_at(const char*   _text,
                       size_t        _size,
                       size_t        _at,
                       const char*   _group);
uint32_t d_desc_lower_code(uint32_t _code);
uint32_t d_desc_upper_code(uint32_t _code);
char     d_desc_lower(char _c);
void     d_desc_fold(const char* _text, size_t _size, char* _out);
int      d_desc_same_word(const char* _a, const char* _b);

// optimal string alignment distance over characters, or _most + 1 when it
// is past _most
unsigned d_desc_distance(const char*   _a,
                         size_t        _a_size,
                         const char*   _b,
                         size_t        _b_size,
                         unsigned      _most);

// FNV-1a 64
uint64_t d_desc_fnv(const char* _text, size_t _size, uint64_t _hash);
#define D_DESC_FNV_OFFSET 0xCBF29CE484222325ull

// the digits of a number, and an exact number's own writing in digits
int    d_desc_number_digits(const char*                _text,
                            size_t                     _size,
                            const char*                _group,
                            const char*                _decimal,
                            struct dj_desc_number*     _out);
size_t d_desc_number_write_digits(const struct dj_desc_number*     _value,
                                  const char*                      _group,
                                  const char*                      _decimal,
                                  unsigned                         _groups,
                                  char*                            _out,
                                  size_t                           _capacity);
int    d_desc_number_integer(const struct dj_desc_number*     _value,
                             int64_t*                         _out);


//==============================================================================
// 3.  THE LEXICON
//==============================================================================

// dj_desc_index_item
//   struct: one form of one entry, by its key: the form lower-cased.
struct dj_desc_index_item
{
    uint64_t    hash;
    const char* key;
    uint32_t    size;
    uint32_t    entry;
    uint32_t    next;
    uint16_t    form;
    uint16_t    words;
};

struct dj_desc_lexicon
{
    const struct dj_desc_language*   language;
    char*                            name;
    struct dj_arena                  arena;
    struct dj_desc_entry*            entries;
    uint8_t*                         dead;      // replaced entries
    size_t                           count;
    size_t                           live;
    size_t                           capacity;
    struct dj_desc_index_item*       items;
    size_t                           item_count;
    size_t                           item_capacity;
    uint32_t*                        buckets;
    size_t                           bucket_count;
    uint16_t                         words_most;
    const struct dj_desc_source*     source;    // live words, or NULL
};

#define D_DESC_NO_ITEM 0xFFFFFFFFu

// every form an entry has, and its lemma, through the language
// a category's forms, from the pack's table (desc_lexicon.c)
const struct dj_desc_form_spec* d_desc_form_spec(
    const struct dj_desc_language*   _language,
    unsigned                         _category,
    unsigned                         _form);
const struct dj_desc_form_spec* d_desc_form_named(
    const struct dj_desc_language*   _language,
    unsigned                         _category,
    const char*                      _name,
    size_t                           _size);
dj_desc_features
d_desc_form_features(const struct dj_desc_language*     _language,
                     const struct dj_desc_entry*        _entry,
                     unsigned                           _form);
unsigned d_desc_form_choose(const struct dj_desc_language*     _language,
                            const struct dj_desc_entry*        _entry,
                            dj_desc_features                   _wanted);
size_t   d_desc_entry_form(const struct dj_desc_language*     _language,
                           const struct dj_desc_entry*        _entry,
                           unsigned                           _form,
                           char*                              _out,
                           size_t                             _capacity);
const char* d_desc_category_name(unsigned _category);
unsigned    d_desc_category_find(const char* _name, size_t _size);


//==============================================================================
// 4.  THE GRAMMAR
//==============================================================================

// elements of a pattern
#define D_DESC_ELEM_LIT      1u   // a word or mark
#define D_DESC_ELEM_ART      2u   // the indefinite article: "a" or "an"
#define D_DESC_ELEM_SLOT     3u   // a word, a number, a text, a category
#define D_DESC_ELEM_LIST     4u   // items joined by a separator and a
                                  // conjunction
#define D_DESC_ELEM_MANY     5u   // none or more items, side by side
#define D_DESC_ELEM_OPT      6u   // [ ... ]: words that may be left out
#define D_DESC_ELEM_ALT      7u   // {a|b}: words of which one is said
#define D_DESC_ELEM_AGREE    8u   // {is|are@1}: the form agrees
#define D_DESC_ELEM_LEMMA    9u   // {=avoir@1}: a word by its lemma, in the
                                  // form its features and agreement want,
                                  // binding no slot

// what a slot takes
#define D_DESC_TAKE_NOUN       1u
#define D_DESC_TAKE_NAME       2u
#define D_DESC_TAKE_ADJ        3u
#define D_DESC_TAKE_VERB       4u
#define D_DESC_TAKE_NUMBER     5u
#define D_DESC_TAKE_TEXT       6u
#define D_DESC_TAKE_WORD       7u
#define D_DESC_TAKE_UNIT       8u
#define D_DESC_TAKE_PRONOUN    9u
#define D_DESC_TAKE_ADV       10u
#define D_DESC_TAKE_PREP      11u
#define D_DESC_TAKE_MODAL     12u
#define D_DESC_TAKE_WH        13u
#define D_DESC_TAKE_CATEGORY 0x100u   // | a category's id

// a slot's modes
#define D_DESC_MODE_NEW         0x01u   // a word no lexicon has, too
#define D_DESC_MODE_PLURAL      0x02u
#define D_DESC_MODE_SINGULAR    0x04u
#define D_DESC_MODE_BASE        0x08u   // a verb's base form
#define D_DESC_MODE_ONE         0x10u   // a list of one is a list
#define D_DESC_MODE_PAST        0x20u   // a verb's past
#define D_DESC_MODE_SILENT      0x40u   // bound and agreed with, never
                                        // written: a subject Latin drops

// dj_desc_elem
//   struct: one element of a pattern. A slot's number is 0-based; an
// OPT's or ALT's words are elements lo to hi, an ALT's alternatives split
// at LIT elements whose symbol is 0.
struct dj_desc_elem
{
    uint8_t            type;
    uint8_t            slot;        // SLOT, LIST, MANY: the slot it fills
    uint8_t            agree;       // AGREE, and a verb SLOT: the slot it
                                    // agrees with, 1-based; 0 none
    uint8_t            bit;         // OPT, ALT: its first bit among the choices
    uint16_t           take;        // D_DESC_TAKE_*
    uint16_t           mode;        // D_DESC_MODE_*
    uint32_t           symbol;      // LIT: its word; LIST: its conjunction;
                                    // LEMMA: the word's lemma or sense
    uint32_t           separator;   // LIST: between items; AGREE: the plural
                                    // form
    dj_desc_features   want;        // SLOT, LEMMA: D_DESC_FEATURE_* it wants
    uint16_t           lo;
    uint16_t           hi;
};

#define D_DESC_USE_BOTH    0u
#define D_DESC_USE_READ    1u   // read, never written
#define D_DESC_USE_SAY     2u   // written, never read

// dj_desc_construction
//   struct: a pattern of words and the term it means.
struct dj_desc_construction
{
    uint32_t                     name;
    uint16_t                     category;
    uint16_t                     lo;
    uint16_t                     hi;
    uint8_t                      slots;
    uint8_t                      tone;
    uint8_t                      use;
    uint8_t                      bits;
    int16_t                      rank;
    uint8_t                      cost;      // added to a reading's penalty
    uint8_t                      reserved;
    const struct dj_desc_term*   meaning;
    uint32_t                     head;      // the meaning's head, if fixed
    uint8_t                      lead;      // the slot whose features the
                                            // reading has: the one the
                                            // meaning is, or names first;
                                            // 0xFF none
    uint8_t                      fixed;     // how much of its meaning is
                                            // not slots: (on (np top)) 3,
                                            // ($1 $2) 0; the more, the
                                            // sooner it is written
    uint8_t                      spare[2];
};

#define D_DESC_CATEGORIES_MOST ((unsigned)D_CFG_DESC_CATEGORIES)

// dj_desc_expect
//   struct: a conflict a grammar declares it expects (DS3 A): "expect A B on
// W... # why", or "expect A shift on W...". A and B are each a construction's
// name or a piece, which step 4's frontend makes a rule of, by the piece's
// name (d_desc_piece_name: [that], {many PRE}); the words are terminals, as
// the report names them (d_desc_terminal_name). Step 4's frontend checks
// them against the tables (desc_lr.c).
struct dj_desc_expect
{
    uint32_t   first;       // a symbol: a name, or a piece's name
    uint32_t   second;      // likewise; 0 for the shift
    uint32_t   words;       // its first word in the grammar's expect_words
    uint32_t   line;        // its line in the text it was added from
    uint16_t   word_count;
    uint16_t   text;        // that text: the grammar's texts before it
};

struct dj_desc_grammar
{
    struct dj_desc_elem*           elems;
    size_t                         elem_count;
    size_t                         elem_capacity;
    struct dj_desc_construction*   constructions;
    size_t                         count;
    size_t                         capacity;
    uint32_t                       categories[D_DESC_CATEGORIES_MOST];
    size_t                         category_count;
    uint32_t                       sentence;    // S's id
    uint32_t                       question;    // Q's id
    struct dj_desc_expect*         expects;     // its expect lines
    size_t                         expect_count;
    size_t                         expect_capacity;
    uint32_t*                      expect_words;    // theirs, in turn
    size_t                         expect_word_count;
    size_t                         expect_word_capacity;
    size_t                         texts;   // the texts given d_desc_grammar
    uint32_t                       left;    // a category that can begin
                                            // with itself, its symbol; 0
                                            // for none. Step 5's parser
                                            // reads it; the chart reader,
                                            // the oracle, refuses it
    uint64_t                       open;    // the categories a pack may
                                            // add to, a bit each by its
                                            // index ("open" lines)
};

// a terminal's name, as step 4's frontend and an expect line give it: a word
// or a mark, folded; the article "a"; a word slot {take[.new][.base]
// [.features]}; a lemma {=lemma[.new][.base][.features]}. The features are
// those the reader reads by: a verb slot that agrees and says no tense or
// mood reads the present indicative, so its features say so. .silent is not
// in it: the reader reads a silent slot as it reads any other. Two elements
// of one name read the same tokens the same way. Returns its length, as
// snprintf does; 0 for an element that is no terminal.
size_t d_desc_terminal_name(const struct dj_desc*        _session,
                            const struct dj_desc_elem*   _e,
                            char*                        _out,
                            size_t                       _capacity);

// the name of the piece that begins at the grammar's element _index, as an
// expect line and step 4's frontend give it, one way for every way of
// writing it: a terminal's name; {CAT}, without the features it wants; [...];
// {a b|c}; {is|are}, without its agreement; {many X}; {list X w}, {list1 X w},
// {join X w}, X a category's name or a word slot's terminal name without its
// braces. Pieces in a piece are one space apart. Returns its length, as
// snprintf does.
size_t d_desc_piece_name(const struct dj_desc*   _session,
                         size_t                  _index,
                         char*                   _out,
                         size_t                  _capacity);

// the element after the piece that begins at _index
size_t d_desc_piece_end(const struct dj_desc_grammar*   _grammar,
                        size_t                          _index);

// a build of the LR tables (desc_lr.h), as step 5's parser sees it: the
// element a table terminal was made from - the first of its name, or the
// article's - and the element a piece's handle was made from; NULL for the
// end of the input, for a handle that is a construction's, and for none
struct dj_desc_lr;
const struct dj_desc_elem* d_desc_lr_terminal_elem(
    const struct dj_desc_lr*   _lr,
    uint32_t                   _terminal);
const struct dj_desc_elem* d_desc_lr_piece_elem(
    const struct dj_desc_lr*   _lr,
    uint32_t                   _handle);

int d_desc_grammar_category(struct dj_desc*     _session,
                            const char*         _name,
                            size_t              _size);


//==============================================================================
// 5.  READING
//==============================================================================

// dj_desc_trace
//   struct: which constructions read a result, as a tree, and where each
// stood; a node is shared by every result that holds it, so its children are
// an array. A construction's children are its slots', in order: NULL for a
// word's. A list's node ({list X and}) and a run's ({many X}) hold the node
// of the list or run so far and the item it adds; a list's first holds its
// first item alone, and a run's first, empty, nothing.
#define D_DESC_TRACE_CONSTRUCTION  0u
#define D_DESC_TRACE_LIST          1u
#define D_DESC_TRACE_RUN           2u

struct dj_desc_trace
{
    const struct dj_desc_trace* const*   kids;
    uint32_t                             name;     // 0 for a list or a run
    uint32_t                             choices;
    uint16_t                             count;
    uint16_t                             start;    // its first token
    uint16_t                             end;      // the token after its last
    uint8_t                              kind;     // D_DESC_TRACE_*
    uint8_t                              reserved;
};

// dj_desc_result
//   struct: one way a category reads from a token on: where it ends, its
// term, and what it saw. A reading step 5's parser made also says how many
// fillers it left out (DS6 A), which its penalty leaves out, and their words
// as the report's ignored says them (NULL for none).
struct dj_desc_result
{
    struct dj_desc_result*        next;
    const struct dj_desc_term*    term;
    const struct dj_desc_trace*   trace;
    struct dj_desc_tally          values;   // numbers seen as values
    struct dj_desc_tally          counts;   // and as counts
    const struct dj_desc_entry*   entry;    // a word's: its entry and form
    const char*                   skipped;  // the fillers left out, or NULL
    dj_desc_features              features; // D_DESC_FEATURE_*
    uint8_t                       form;
    uint16_t                      end;
    uint16_t                      penalty;
    uint8_t                       plural;
    uint8_t                       serial;
    uint8_t                       grouping;
    uint8_t                       ignored;  // how many fillers left out
};

// the lexical analyses at one token; analysis.words counts tokens. Where
// the session's lexicons give the same word, in the same form, more than
// one sense (L21 A), the lexeme is one, its entry the core's if the core has
// the word, and senses holds each other domain's sense: pairs of symbols,
// the domain's name and the sense, sense_count of them
struct dj_desc_lexeme
{
    struct dj_desc_analysis   analysis;
    const uint32_t*           senses;
    uint16_t                  layer;
    uint16_t                  sense_count;
};

struct dj_desc_spot
{
    struct dj_desc_lexeme*        lexemes;
    const struct dj_desc_term*    sum;       // what a sum reads from it
    const struct dj_desc_term*    number;    // (desc_calc.c), and the token
    uint16_t                      count;     // after it; the number read
    uint16_t                      sum_end;   // there, and its tokens
    uint16_t                      number_taken;
    uint8_t                       done;
    uint8_t                       known;     // any lexicon has it
    uint8_t                       sum_done;
    uint8_t                       number_done;
};

struct dj_desc_memo
{
    struct dj_desc_result*   results;
    uint8_t                  state;   // 0 not begun, 1 reading, 2 done
};

#define D_DESC_EXPECTED ((unsigned)D_CFG_DESC_EXPECTED)

struct dj_desc_chart
{
    const struct dj_desc_token*   tokens;
    size_t                        count;
    struct dj_desc_spot*          spots;
    struct dj_desc_memo*          memo;    // [category][token]
    size_t                        far;     // the furthest token reached
    uint32_t                      expected[D_DESC_EXPECTED];
    uint8_t                       expected_word[D_DESC_EXPECTED];  // 1 a
                                           // word to quote, 0 what a slot
                                           // takes ("a noun")
    size_t                        expected_count;
    int                           spent;
    int                           quiet;   // 1: a match that fails records
                                           // nothing (step 5's lattice)
};

int d_desc_chart_open(struct dj_desc*                 _session,
                      struct dj_desc_chart*           _chart,
                      const struct dj_desc_token*     _tokens,
                      size_t                          _count);
struct dj_desc_result* d_desc_chart_read(struct dj_desc*             _session,
                                         struct dj_desc_chart*       _chart,
                                         uint32_t                    _category);

// dj_desc_piece
//   struct: what a node of step 5's forest read (desc_glr.c), as the reader
// hands it on: a word or a mark (nothing more to say); a slot's, a list's or
// a construction's reading (result); a lemma's word (entry, form, have, and
// the tokens it took); an agreement's form (said: 0 the first, 1 the second);
// an optional (said: 0 left out, 1 said) or a choice (said: its alternative),
// with the pieces it read; a run of a {many X} (result: its items so far,
// NULL for none); a list's tail (said: 0 "w X", 1 ", w X", 2 ", X" and
// kids[0] the rest; result: its X); a construction that read no words
// (handle: its number, kids: its pieces, and no result, since an empty
// reading has no token to stand at: it is read where it is used,
// d_desc_read_empty). `at` is its first token, past any filler the parser
// left out before it: D_DESC_PIECE_NOWHERE for a piece that read none.
// Pieces are made once and shared: the parser's forest packs what reads
// alike.
#define D_DESC_PIECE_WORD     1u
#define D_DESC_PIECE_RESULT   2u
#define D_DESC_PIECE_LEMMA    3u
#define D_DESC_PIECE_AGREE    4u
#define D_DESC_PIECE_OPT      5u
#define D_DESC_PIECE_ALT      6u
#define D_DESC_PIECE_RUN      7u
#define D_DESC_PIECE_TAIL     8u
#define D_DESC_PIECE_EMPTY    9u
#define D_DESC_PIECE_NOWHERE  0xFFFFu
struct dj_desc_piece
{
    const struct dj_desc_result*         result;
    const struct dj_desc_piece* const*   kids;
    const struct dj_desc_entry*          entry;
    dj_desc_features                     have;
    uint16_t                             kid_count;
    uint16_t                             at;
    uint16_t                             handle;
    uint8_t                              kind;
    uint8_t                              said;
    uint8_t                              form;
    uint8_t                              words;
};

// the reader's own matching at a token, for step 5's lattice, recording
// nothing when it fails: what fills a word slot - or takes a number, a text,
// a word - there; a lemma's words there, one piece an entry, into _out, up to
// _capacity; how many
struct dj_desc_result* d_desc_read_slot(struct dj_desc*              _session,
                                        struct dj_desc_chart*        _chart,
                                        const struct dj_desc_elem*   _e,
                                        size_t                       _at);
size_t d_desc_read_lemma(struct dj_desc*              _session,
                         struct dj_desc_chart*        _chart,
                         const struct dj_desc_elem*   _e,
                         size_t                       _at,
                         struct dj_desc_piece*        _out,
                         size_t                       _capacity);

// what the reader says it expected of a terminal's element at a token,
// recorded in the chart as a failed match records it (the message of a
// sentence step 5's parser cannot read). A word that agrees with what was
// read before it is every form agreement could ask for: this is for where the
// parse's stacks cannot say what was read (DS9 C)
void d_desc_read_expect(struct dj_desc*              _session,
                        struct dj_desc_chart*        _chart,
                        const struct dj_desc_elem*   _e,
                        size_t                       _at);

// a piece a path back through the parse's stacks went into, an optional
// said or a choice's alternative (said), and its first pieces read (kids)
struct dj_desc_into
{
    const struct dj_desc_piece* const*   kids;
    size_t                               count;
    unsigned                             said;
};

// what the reader says it expected after a construction's first _count
// pieces, read from _kids from token _start, as a path back through the
// parse's stacks gives them - and, where the path went into the optional or
// the choice there, after the first pieces of each of _into's _depth, the
// outermost first: the element there, at _at, and for a word that agrees the
// form what was read asks for, as the chart reader names it (DS9 A). -1 when
// there is no such element or the reader would not read the pieces so
int d_desc_read_expect_after(struct dj_desc*                      _session,
                             struct dj_desc_chart*                _chart,
                             const struct dj_desc_construction*   _x,
                             size_t                               _start,
                             const struct dj_desc_piece* const*   _kids,
                             size_t                               _count,
                             const struct dj_desc_into*           _into,
                             size_t                               _depth,
                             size_t                               _at);

// a construction that read no words (an empty piece), read where it is used,
// at _at: its result, with no cost of its own, which the parser counted
// when it read the piece. NULL when the reader would not read it so.
struct dj_desc_result* d_desc_read_empty(struct dj_desc*              _session,
                                         struct dj_desc_chart*        _chart,
                                         const struct dj_desc_piece*  _piece,
                                         size_t                       _at);

// step 5's reductions, as the chart's reader reads: a construction read from
// its first token, _at, with its pieces' readings, one a top-level piece,
// each where its piece says it was read; a list from its
// first item and its tail; a join from its items so far (NULL for its first)
// and one more; a run from its items so far and one more. Each gives the
// result, whose penalty is 0, and *_cost what the reduction adds to its
// pieces' cost: a construction's own cost and 2 for each agreement not kept,
// 1 for a list of two with a comma before its conjunction. NULL when the
// reader would not read it so (a slot's features refused, no meaning made)
// or the scratch is spent (the chart says so).
struct dj_desc_result* d_desc_read_construction(
    struct dj_desc*                      _session,
    struct dj_desc_chart*                _chart,
    const struct dj_desc_construction*   _x,
    size_t                               _at,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count,
    unsigned*                            _cost);
struct dj_desc_result* d_desc_read_list(struct dj_desc*              _session,
                                        struct dj_desc_chart*        _chart,
                                        const struct dj_desc_elem*   _e,
                                        size_t                       _at,
                                        const struct dj_desc_result* _first,
                                        const struct dj_desc_piece*  _tail,
                                        unsigned*                    _cost);
struct dj_desc_result* d_desc_read_join(struct dj_desc*              _session,
                                        struct dj_desc_chart*        _chart,
                                        size_t                       _at,
                                        const struct dj_desc_result* _so_far,
                                        const struct dj_desc_result* _first,
                                        const struct dj_desc_result* _more);
struct dj_desc_result* d_desc_read_run(struct dj_desc*              _session,
                                       struct dj_desc_chart*        _chart,
                                       size_t                       _at,
                                       const struct dj_desc_result* _so_far,
                                       const struct dj_desc_result* _more);

// a term's number: 0 one, 1 more than one, 2 not known
unsigned d_desc_plural(const struct dj_desc*          _session,
                       const struct dj_desc_term*     _term);

// dj_desc_stop
//   struct: where step 5's parser stopped when nothing read, as the chart
// reader keeps it for the message: the furthest token the parse was alive
// at, and what could have come there (d_desc_read_expect's, in the order of
// the grammar's terminals), for the session to write as it writes the chart
// reader's (DS8 A).
struct dj_desc_stop
{
    size_t     far;
    uint32_t   expected[D_DESC_EXPECTED];
    uint8_t    expected_word[D_DESC_EXPECTED];
    size_t     expected_count;
};

// step 5's parser (desc_glr.c): the readings of tokens as the category
// _first, else as _second - S and Q in one parse - best first, by cost and
// then construction, each made from its best derivation and leaving out the
// fewest fillers among those, its penalty without them (DS6 A). Returns
// D_DESC_OK with them in *_found; D_DESC_NO_READING, with where it stopped
// in *_stop; D_DESC_BUDGET; or, when the session's grammar could not be
// made into tables (parsegen's grammars unable to allocate), D_DESC_NO_MEMORY
// or D_DESC_BAD_TEXT. The parser's tables are made at the first reading and
// again when the grammar grows; d_desc_glr_free frees them.
struct dj_desc_glr;
int  d_desc_glr_read(struct dj_desc*                 _session,
                     const struct dj_desc_token*     _tokens,
                     size_t                          _count,
                     uint32_t                        _first,
                     uint32_t                        _second,
                     struct dj_desc_result**         _found,
                     struct dj_desc_stop*            _stop);
void d_desc_glr_free(struct dj_desc_glr* _glr);

// a number as the {number} slot reads it at a token, an ordinal not, its
// term in *_out: the tokens it takes, 0 for none (desc_read.c)
size_t d_desc_read_number(struct dj_desc*               _session,
                          struct dj_desc_chart*         _chart,
                          size_t                        _at,
                          const struct dj_desc_term**   _out);

// dj_desc_calc_op, D_DESC_CALC_INFIX ...
//   struct and constants: an operator of a sum, by its sense in the lexicon
// (an op entry's: "+", "sum"): its head in a tree ("+"; NULL for a group or a
// part); the sense of its explicit form ("sum" for +), or NULL; its form -
// between two operands, before one, an explicit form ("the sum of 3, 4 and
// 5"), a group ("the quantity 2 plus 3,"), or a part of one ("and"); whether
// it groups from the right (^); its operands - 1, 2, or 0 for a list of two
// or more; and its precedence, a form's the floor its last operand is read
// at (desc_calc.c).
#define D_DESC_CALC_INFIX    1u
#define D_DESC_CALC_PREFIX   2u
#define D_DESC_CALC_OPEN     3u
#define D_DESC_CALC_GROUP    4u
#define D_DESC_CALC_PART     5u
struct dj_desc_calc_op
{
    const char*   sense;
    const char*   head;
    const char*   open;
    uint8_t       form;
    uint8_t       right;
    uint8_t       arity;
    int32_t       precedence;
};

// sums (desc_calc.c): an operator by its sense, and by its head in a tree
// (the one said between its operands, or before its one); the words a
// session says a sense with, or NULL; what a sum reads from a token, kept in
// its spot - (calc TREE), or a number with its sign word ("minus 5") - and
// the token after it in *_end, or NULL; and freeing what the session read
// sums with
struct dj_desc_calc;
const struct dj_desc_calc_op* d_desc_calc_op(const char* _sense);
const struct dj_desc_calc_op* d_desc_calc_head(const char* _head);
const char* d_desc_calc_words(const struct dj_desc*   _session,
                              const char*             _sense);
const struct dj_desc_term* d_desc_calc_read(struct dj_desc*         _session,
                                            struct dj_desc_chart*   _chart,
                                            size_t                  _at,
                                            size_t*                 _end);
void d_desc_calc_free(struct dj_desc* _session);


//==============================================================================
// 6.  THE SESSION
//==============================================================================

// the symbols the engine itself uses, made once
struct dj_desc_symbols
{
    uint32_t statement, question, command, clause, np, name, det, the;
    uint32_t plural, num, and_, or_, either, quantity, pronoun, apposition;
    uint32_t comma, semicolon, colon, open, close, a, an;
};

// dj_desc_seen
//   struct: what a reading saw, as the session keeps it: a reading's seen
// points at `evidence`, its first member, and the session reads the rest -
// the words of the fillers the reading left out, as the report's ignored
// says them, NULL for none.
struct dj_desc_seen
{
    struct dj_desc_evidence   evidence;
    const char*               ignored;
};

// dj_desc_text
//   struct: a grammar the program gave a session: lines it holds
// (d_desc_grammar_lines), or a text the session copied (d_desc_grammar).
struct dj_desc_text
{
    const char* const*   lines;
    char*                text;
    size_t               size;
};

// the parsers a session keeps, by the digests of their sets
#define D_DESC_PARSERS ((size_t)D_CFG_DESC_PARSERS)

struct dj_desc_pack;
struct dj_desc_specs;

struct dj_desc
{
    const struct dj_desc_language*   language;
    struct dj_text_intern*           names;
    // what lasts the session; a reading's (its tokens, chart and terms,
    // which last until the next); a suggestion's trial reading's; and the
    // one of the two a reading allocates from now
    struct dj_arena                  keep;
    struct dj_arena                  reading;
    struct dj_arena                  trial;
    struct dj_arena*                 scratch;
    struct dj_desc_lexicon*          own;
    struct dj_desc_lexicon*          core;
    // the lexicons it reads through (d_internal_desc_layers), its packs'
    // from layers[pack_layer] on, pack_count of them
    const struct dj_desc_lexicon*    layers[D_CFG_DESC_LEXICONS];
    size_t                           layer_count;
    size_t                           pack_layer;
    struct dj_desc_grammar           grammar;
    struct dj_desc_symbols           sym;
    struct dj_desc_token             tokens[D_CFG_DESC_TOKENS + 1];
    // contractions read more than one way, as the last tokenizing found
    // them: how many, how many ways each of the first
    // D_CFG_DESC_CONTRACTIONS has, and the way to take each (0 but while
    // d_internal_desc_other_ways reads the others)
    uint8_t                          ambiguous;
    uint8_t                          ways[D_CFG_DESC_CONTRACTIONS + 1];
    uint8_t                          way[D_CFG_DESC_CONTRACTIONS + 1];
    const char*                      text;   // the last reading's text,
    size_t                           size;   // which its caller holds
    struct dj_desc_evidence          heard;  // every reading's, folded
    struct dj_desc_ties              ties;   // what it does with a tie
    // the reader it reads with (D_DESC_READER_*), the one that read its last
    // sentence, and step 5's parser, made at its first reading
    uint8_t                          reader;
    uint8_t                          read_with;
    struct dj_desc_glr*              glr;
    // what it reads sums with, made at its first (desc_calc.c)
    struct dj_desc_calc*             calc;
    // a reading's parts, as d_desc_reading_parts finds them, before it
    // copies them to the reading's arena
    struct dj_desc_part              parts[D_CFG_DESC_PARTS];
    // what its grammar and its layers are made of, made again each time a
    // pack comes or goes (d_desc_compose): the core's grammar, as it was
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
};

// lines joined, each ended by a newline; the caller frees the text
char* d_desc_join_lines(const char* const*   _lines,
                        size_t*              _size);

// terms in an arena
struct dj_desc_term* d_desc_term_new(struct dj_arena*     _arena,
                                     unsigned             _kind);
const struct dj_desc_term* d_desc_term_copy(
    struct dj_arena*             _arena,
    const struct dj_desc_term*   _term
);
const struct dj_desc_term* d_desc_term_parse(
    struct dj_desc*         _session,
    struct dj_arena*        _arena,
    const char*             _text,
    size_t                  _size,
    int                     _slots
);

// D_DESC_DIM, D_DESC_VAL, D_DESC_IS
//   macros: the dimensions the engine itself names (number, person, tense,
// mood, verb form, gender, case), as a language has them: a dimension's bits
// in its words, a value of it there (0 where it has no such dimension, so a
// default the engine adds says nothing), and whether a set of features says
// that value (never, where it has no such dimension). The engine reads every
// dimension through its language, since dimensions no one language has both
// may share bits (desc_layout.h).
#define D_DESC_DIM(_l, _d)                                                  \
    ((_l)->layout->dims[D_DESC_DIMENSION_##_d])
#define D_DESC_VAL(_l, _d, _v)                                              \
    (D_DESC_FEATURE_##_v & D_DESC_DIM(_l, _d))
#define D_DESC_IS(_l, _f, _d, _v)                                             \
    ( (D_DESC_DIM(_l, _d) != 0u) &&                                           \
      (((_f) & D_DESC_DIM(_l, _d)) == D_DESC_FEATURE_##_v) )

// the lexemes a token begins, through every layer; and whether an entry is
// never read as a new word: a function word or a filler (DS7 A)
const struct dj_desc_spot* d_desc_spot(struct dj_desc*             _session,
                                       struct dj_desc_chart*       _chart,
                                       size_t                      _at);
int d_desc_function_word(const struct dj_desc_entry* _entry);

// an entry found through the layers, by lemma or sense, and its lexicon
const struct dj_desc_entry* d_desc_find_word(
    const struct dj_desc*            _session,
    const char*                      _word,
    unsigned                         _category,
    const struct dj_desc_lexicon**   _lexicon
);

// the session's style when a caller gives none
void d_desc_style_default(const struct dj_desc*      _session,
                          struct dj_desc_style*      _style);

// the parts that read a result, from its trace, in the session's scratch:
// the whole first, each part after the one it is in; 0, with none (NULL, 0)
// for a reading of more than D_CFG_DESC_PARTS, or -1 when the scratch is
// spent
int d_desc_reading_parts(struct dj_desc*                 _session,
                         const struct dj_desc_trace*     _trace,
                         const struct dj_desc_part**     _parts,
                         uint16_t*                       _count);

// ranks a report's readings by the session's ties: in each group of one
// cost (penalty and words left out), as its rules part them; then sorts each
// group by rank, and sets the report's tied and parted
void d_desc_rank_readings(struct dj_desc*           _session,
                          struct dj_desc_report*    _report);

// the session's grammar and layers made again, of the core's, the
// program's and the packs': 0; or the first bad line's number with why when
// a text is refused - a pack's, for a category it may not use or define -
// or -1 with no memory, the grammar then as far as it got: compose it again
// without what was refused
int d_desc_compose(struct dj_desc*   _session,
                   char*             _why,
                   size_t            _why_capacity);

// a pack's grammar, as d_desc_compose adds it (desc_grammar.c): its
// constructions named by the pack, each in a category it may use; 0, or the
// first bad line's number with why
struct dj_desc_scope
{
    const char*   prefix;         // the pack's name: "container.stack"
    size_t        base;           // the categories the core's and the
                                  // program's grammars made
    uint64_t      extends;        // those it adds to, by index
    uint32_t      defines[D_DESC_CATEGORIES_MOST];   // its own, by symbol
    size_t        define_count;
};
int d_desc_grammar_scoped(struct dj_desc*                 _session,
                          const char*                     _text,
                          size_t                          _size,
                          const struct dj_desc_scope*     _scope,
                          char*                           _why,
                          size_t                          _why_capacity);

// the session's parser for its set, from those it keeps when it has one
// with the set's digest (desc_glr.c); and every one it keeps freed
void d_desc_parsers_free(struct dj_desc* _session);

// the digest of what the session's grammar is made of, as composed: what its
// parsers are kept by (desc_pack.c); never 0
uint64_t d_desc_grammar_digest(struct dj_desc* _session);

// what a pack is to the session's other halves (desc_pack.c): its lexicon,
// its grammar part, as a text, and its name; and the specs' readers freed
struct dj_desc_lexicon* d_desc_pack_lexicon(const struct dj_desc_pack* _pack);
const char* d_desc_pack_grammar(const struct dj_desc_pack*   _pack,
                                size_t*                      _size);
int d_desc_pack_scope(struct dj_desc*               _session,
                      const struct dj_desc_pack*    _pack,
                      size_t                        _base,
                      struct dj_desc_scope*         _scope,
                      char*                         _why,
                      size_t                        _why_capacity);
void d_desc_packs_free(struct dj_desc* _session);


// the writer's half
size_t d_desc_say_in(struct dj_desc*                 _session,
                     const struct dj_desc_term*      _term,
                     uint32_t                        _category,
                     const struct dj_desc_style*     _style,
                     char*                           _out,
                     size_t                          _capacity);


D_EXTERN_C_END


#endif  // DJINTERP_SRC_DESC_INTERNAL_H

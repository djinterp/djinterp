/*******************************************************************************
* djinterp [tools]                                                    desc_gen.h
*
*   desc_gen, desc's generator: it makes desc's language data, the text under
* res/desc/, into the C tables the engine reads and the C++ types its face
* checks (DS52 A: C99, at desc's C base, built first, as a host tool). This
* header is what its units share: the run, the text it reads and writes, the
* data it reads, and each unit's functions.
*   The generator keeps Python's reading of the data it replaced, byte for
* byte (DS53 A): a file is read with its line breaks made "\n", white space
* is Unicode's (str.isspace), and a length is counted in characters. Where
* that reading would need Unicode's tables beyond white space - a letter's
* case, a digit or a letter outside ASCII where a number or a word's end is
* read - it refuses the line and says why, so it never makes other bytes.
*
* HOW TO USE
* ----------
*   desc_gen [--root DIR] [--check | --update] [--report] [--selftest]
* [--read KIND PATH]; desc_gen_main.c says what each does. The build makes it
* first and runs it before desc compiles (build/cmake/djinterp/
* desc_gen.cmake). The units below are the tool's own.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_DESC_GEN_ME and D_DESC_GEN_REVISED, set when it is compiled, name the
* maker and the revised date in the made files' banners (desc_gen_write.c);
* by default "desc_gen" and its own revised date.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/desc_gen/desc_gen.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TOOLS_DESC_GEN_H
#define DJINTERP_TOOLS_DESC_GEN_H 1

// std
#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint64_t


/*
TABLE OF CONTENTS
=================
1.  THE RUN
2.  TEXT
3.  THE DATA
4.  EACH UNIT'S FUNCTIONS
*/


//==============================================================================
// 1.  THE RUN
//==============================================================================

// D_DESC_GEN_WHY
//   constant: the room for why a run stopped.
#define D_DESC_GEN_WHY       1024u

// D_DESC_GEN_PATH
//   constant: the room for a path.
#define D_DESC_GEN_PATH      4096u

// D_DESC_GEN_BLOCK
//   constant: the bytes of one block of the run's memory.
#define D_DESC_GEN_BLOCK     65536u

// D_DESC_GEN_HOOKS
//   constant: the functions a language may name (hook lines).
#define D_DESC_GEN_HOOKS     5u

// D_DESC_GEN_PROFILE
//   constant: a language's profile's one-word keys.
#define D_DESC_GEN_PROFILE   7u

// dj_desc_gen_block
//   struct: one block of the run's memory, and the one made before it.
struct dj_desc_gen_block
{
    struct dj_desc_gen_block* before;
    size_t                    used;
    size_t                    size;
    unsigned char*            bytes;
};

// dj_desc_gen_array
//   struct: a growing run of items of one size, in the run's memory.
struct dj_desc_gen_array
{
    unsigned char* items;
    size_t         count;
    size_t         capacity;
    size_t         size;
};

// dj_desc_gen_text
//   struct: a growing text, in the run's memory, and the lines put in it.
struct dj_desc_gen_text
{
    char*  data;
    size_t size;
    size_t capacity;
    size_t lines;
};

// dj_desc_gen_file
//   struct: a file made: its path under the root, and its text.
struct dj_desc_gen_file
{
    const char* path;
    const char* text;
    size_t      size;
};

// dj_desc_gen
//   struct: a run: its root, why it stopped, its memory, and what it made.
struct dj_desc_gen
{
    char                      root[D_DESC_GEN_PATH];
    char                      why[D_DESC_GEN_WHY];
    struct dj_desc_gen_block* blocks;
    struct dj_desc_gen_array  files;
};


//==============================================================================
// 2.  TEXT
//==============================================================================

// dj_desc_gen_line
//   struct: a logical line: the number of its first line, and its text.
struct dj_desc_gen_line
{
    size_t      number;
    const char* text;
};

// dj_desc_gen_token
//   struct: a word of a line, and whether it was quoted.
struct dj_desc_gen_token
{
    const char* text;
    int         quoted;
};


//==============================================================================
// 3.  THE DATA
//==============================================================================

// dj_desc_gen_value
//   struct: a dimension's value: its code, name and constant's name.
struct dj_desc_gen_value
{
    long        code;
    const char* name;
    const char* ident;
};

// dj_desc_gen_dim
//   struct: a feature dimension: its name, rank and values.
struct dj_desc_gen_dim
{
    const char*              name;
    long                     rank;
    struct dj_desc_gen_array values;
};

// dj_desc_gen_form
//   struct: a form a category has: its slot, name and features.
struct dj_desc_gen_form
{
    const char* category;
    long        slot;
    const char* name;
    const char* spec;
};

// dj_desc_gen_contraction
//   struct: a contraction, and the ways it is read.
struct dj_desc_gen_contraction
{
    const char*              form;
    struct dj_desc_gen_array ways;
};

// dj_desc_gen_class
//   struct: a morphology's letter class.
struct dj_desc_gen_class
{
    const char* name;
    const char* letters;
    int         complement;
};

// dj_desc_gen_named
//   struct: a name and its words (a morphology's list, a .def's line).
struct dj_desc_gen_named
{
    const char*              name;
    struct dj_desc_gen_array words;
};

// dj_desc_gen_head
//   struct: a category's head rule.
struct dj_desc_gen_head
{
    const char* category;
    const char* text;
};

// dj_desc_gen_test
//   struct: a rule's condition.
struct dj_desc_gen_test
{
    const char*              kind;
    int                      negate;
    long                     number;
    long                     klass;
    const char*              list;
    struct dj_desc_gen_array texts;
};

// dj_desc_gen_step
//   struct: a rule's action.
struct dj_desc_gen_step
{
    const char* kind;
    long        number;
    const char* text;
};

// dj_desc_gen_rule
//   struct: a rule for one form: its line's conditions and actions, shared
// by the line's forms, and which line it is.
struct dj_desc_gen_rule
{
    const char*               category;
    long                      form;
    int                       reverse;  // D_DESC_RULES_TO_*: 0 a form's, 1 a
                                        // lemma's, 2 an other spelling's
    size_t                    line;
    size_t                    source;
    struct dj_desc_gen_array* tests;
    struct dj_desc_gen_array* steps;
};

// dj_desc_gen_rules
//   struct: a morphology: classes, lists, heads and rules, and its lines.
struct dj_desc_gen_rules
{
    struct dj_desc_gen_array classes;
    struct dj_desc_gen_array lists;
    struct dj_desc_gen_array heads;
    struct dj_desc_gen_array rules;
    size_t                   sources;
};

// dj_desc_gen_message
//   struct: a message's key and text.
struct dj_desc_gen_message
{
    const char* key;
    const char* text;
    unsigned    way;   // 0 its plain line; else 1 + the D_DESC_ADDRESS_* of
                       // its line for that address, "key.familiar" (DS140 B)
};

// dj_desc_gen_gram
//   struct: a construction of a .gram: its category, name and line, the
// line's comment gone.
struct dj_desc_gen_gram
{
    const char* category;
    const char* name;
    const char* line;
};

// dj_desc_gen_lists
//   struct: a lists file (.def): its stem and lines.
struct dj_desc_gen_lists
{
    const char*              stem;
    struct dj_desc_gen_array lines;
};

// dj_desc_gen_variant
//   struct: a variant of a language, which shares its grammar and all else
// but its spelling (L34 B): its tag and name; the words it spells otherwise,
// in pairs, the language's spelling and then its own; the flags its lexicon
// adds to an entry, in pairs, the lemma and the flag; its number flags,
// where it has its own; and the words it writes as the language does where
// a style asks for -ize (DS115 C), in pairs, its spelling and then the
// language's: its spellings marked "ise".
struct dj_desc_gen_variant
{
    const char*              tag;
    const char*              name;
    struct dj_desc_gen_array spellings;
    struct dj_desc_gen_array ize;
    struct dj_desc_gen_array flags;
    struct dj_desc_gen_array number_flags;
    int                      own_flags;
};

// dj_desc_gen_lang
//   struct: a language: language.def, and what its other files hold.
struct dj_desc_gen_lang
{
    const char*               tag;
    const char*               name;
    const char*               profile[D_DESC_GEN_PROFILE];
    struct dj_desc_gen_array  number_flags;
    struct dj_desc_gen_array* features;
    unsigned char*            has;
    struct dj_desc_gen_array  forms;
    struct dj_desc_gen_array  ordinals;
    struct dj_desc_gen_array  contractions;
    struct dj_desc_gen_array  fuses;      // pairs: "au", "à le"
    struct dj_desc_gen_array  elisions;   // pairs: "l'", "le"
    struct dj_desc_gen_array  enclitics;  // "ne", "que"
    struct dj_desc_gen_array  vowels;     // "é", "h": letters it elides before
    struct dj_desc_gen_array  links;      // "-t-", "il", "elle", "on"
    struct dj_desc_gen_array  before;     // "ne", "n'": before a turned verb
    struct dj_desc_gen_array  turned;     // threes: "puis", "peux", "je"
    const char*               never;      // "pres.ind.1.sg", or NULL
    const char*               space_before;
    const char*               space;
    const char*               hooks[D_DESC_GEN_HOOKS];
    struct dj_desc_gen_rules  rules;
    struct dj_desc_gen_array  lists;
    struct dj_desc_gen_array  messages;
    struct dj_desc_gen_array  message_ways;  // its messages' lines for an
                                             // address (DS140 B)
    struct dj_desc_gen_array  lex;
    struct dj_desc_gen_array  gram;
    struct dj_desc_gen_array* number_words;
    struct dj_desc_gen_array  variants;
};

// dj_desc_gen_place
//   struct: where a dimension sits: placed or not, its shift and width, and
// the languages that have it (indexes, in tag order).
struct dj_desc_gen_place
{
    int                      placed;
    unsigned                 shift;
    unsigned                 width;
    struct dj_desc_gen_array users;
};

// dj_desc_gen_word
//   struct: a language's word: its fields, their high and low bits, its
// octets, the bits it leaves unused and those of others it sees.
struct dj_desc_gen_word
{
    uint64_t fields;
    uint64_t hi;
    uint64_t lo;
    uint64_t unused;
    uint64_t foreign;
    unsigned octets;
    unsigned bits;
};

// dj_desc_gen_data
//   struct: what a tree holds: its dimensions and languages (in tag
// order), and the layout made of them.
struct dj_desc_gen_data
{
    struct dj_desc_gen_array  dims;
    struct dj_desc_gen_array  langs;
    struct dj_desc_gen_place* places;
    struct dj_desc_gen_word*  words;
};


//==============================================================================
// 4.  EACH UNIT'S FUNCTIONS
//==============================================================================

// desc_gen_text.c: the run's memory, its texts, and reading text

/**
 * @brief Says why the run stops, unless it says so already, as Python's Bad
 *        did: the first fault is the one told.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _format  printf's format, and what it takes.
 * @return -1.
 */
int
d_desc_gen_fail(
    struct dj_desc_gen* _gen,
    const char*         _format,
    ...
);

/**
 * @brief Room for _size bytes, zeroed, in the run's memory, which the run
 *        frees at its end.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _size  how many bytes.
 * @return the room, or NULL for no memory, said.
 */
void*
d_desc_gen_alloc(
    struct dj_desc_gen* _gen,
    size_t              _size
);

/**
 * @brief Frees the run's memory.
 *
 * @param[in,out] _gen  the run.
 */
void
d_desc_gen_free(
    struct dj_desc_gen* _gen
);

/**
 * @brief Makes a run empty, of items of _size bytes.
 *
 * @param[out] _array  the run.
 * @param[in]  _size   one item's bytes.
 */
void
d_desc_gen_array_init(
    struct dj_desc_gen_array* _array,
    size_t                    _size
);

/**
 * @brief A new item at a run's end, zeroed.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _array  the run.
 * @return the item, or NULL for no memory, said.
 */
void*
d_desc_gen_push(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _array
);

/**
 * @brief A run's item.
 *
 * @param[in] _array  the run.
 * @param[in] _index  the item's place, below the run's count.
 * @return the item.
 */
void*
d_desc_gen_at(
    const struct dj_desc_gen_array* _array,
    size_t                          _index
);

/**
 * @brief A run of texts' item.
 *
 * @param[in] _array  the run, of const char*.
 * @param[in] _index  the item's place, below the run's count.
 * @return the text.
 */
const char*
d_desc_gen_str(
    const struct dj_desc_gen_array* _array,
    size_t                          _index
);

/**
 * @brief Puts a text at the end of a run of texts.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _array  the run, of const char*.
 * @param[in]     _text   the text, which the run points at.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_push_str(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _array,
    const char*               _text
);

/**
 * @brief A copy of _size bytes of a text, ended, in the run's memory.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _text  the bytes.
 * @param[in]     _size  how many.
 * @return the copy, or NULL for no memory, said.
 */
char*
d_desc_gen_copy(
    struct dj_desc_gen* _gen,
    const char*         _text,
    size_t              _size
);

/**
 * @brief Puts bytes at a text's end, which stays ended.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _text   the text.
 * @param[in]     _bytes  the bytes.
 * @param[in]     _size   how many.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_put(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _bytes,
    size_t                   _size
);

/**
 * @brief Puts what a format makes at a text's end.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in,out] _text    the text.
 * @param[in]     _format  printf's format.
 * @param[in]     _args    what it takes.
 * @return 0, or -1 for no memory or a format that failed, said.
 */
int
d_desc_gen_vformat(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _format,
    va_list                  _args
);

/**
 * @brief Puts what a format makes at a text's end.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in,out] _text    the text.
 * @param[in]     _format  printf's format, and what it takes.
 * @return 0, or -1, said.
 */
int
d_desc_gen_format(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _format,
    ...
);

/**
 * @brief Puts a line in a text: a "\n" before it, but before the first, so
 *        that the lines are joined by "\n" as Python's "\n".join made them.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in,out] _text    the text.
 * @param[in]     _format  printf's format, and what it takes.
 * @return 0, or -1, said.
 */
int
d_desc_gen_line(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _text,
    const char*              _format,
    ...
);

/**
 * @brief The bytes of a white space character at a place in a text.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _at    the place, below _size.
 * @return the character's bytes, or 0 where it is not white space.
 */
size_t
d_desc_gen_space(
    const char* _text,
    size_t      _size,
    size_t      _at
);

/**
 * @brief The bytes of a white space character that ends where a place
 *        starts.
 *
 * @param[in] _text  the text.
 * @param[in] _at    the place, above 0.
 * @return the character's bytes, or 0 where it is not white space.
 */
size_t
d_desc_gen_space_before(
    const char* _text,
    size_t      _at
);

/**
 * @brief How many characters a UTF-8 text holds: Python's len.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @return the count.
 */
size_t
d_desc_gen_chars(
    const char* _text,
    size_t      _size
);

/**
 * @brief The bytes of the character at a place in a text.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its bytes.
 * @param[in] _at    the place, below _size.
 * @return the bytes.
 */
size_t
d_desc_gen_char_size(
    const char* _text,
    size_t      _size,
    size_t      _at
);

/**
 * @brief A text without its white space at either end, or both: Python's
 *        strip, lstrip and rstrip.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _text   the text.
 * @param[in]     _left   1 to strip its start.
 * @param[in]     _right  1 to strip its end.
 * @return the text stripped, or NULL for no memory, said.
 */
const char*
d_desc_gen_strip(
    struct dj_desc_gen* _gen,
    const char*         _text,
    int                 _left,
    int                 _right
);

/**
 * @brief A text's words, its runs of other than white space: Python's split
 *        with no separator.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _text   the text.
 * @param[out]    _words  the words, put at its end (const char*).
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_split(
    struct dj_desc_gen*       _gen,
    const char*               _text,
    struct dj_desc_gen_array* _words
);

/**
 * @brief A path under the run's root, as Python's os.path.relpath gave it
 *        for one: the path past the root and its "/".
 *
 * @param[in] _gen   the run.
 * @param[in] _path  the path.
 * @return the part under the root, or the path where it is not under it.
 */
const char*
d_desc_gen_rel(
    const struct dj_desc_gen* _gen,
    const char*               _path
);

/**
 * @brief Joins two parts of a path with "/".
 *
 * @param[in,out] _gen     the run, told where the path is too long.
 * @param[out]    _out     D_DESC_GEN_PATH bytes for the path.
 * @param[in]     _first   the first part.
 * @param[in]     _second  the second.
 * @return 0, or -1 for a path too long, said.
 */
int
d_desc_gen_path(
    struct dj_desc_gen* _gen,
    char*               _out,
    const char*         _first,
    const char*         _second
);

/**
 * @brief Reads a file whole as Python's open(path, encoding="utf-8") reads
 *        it: UTF-8, each "\r\n" and each "\r" made "\n".
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _path  the file.
 * @param[out]    _text  its text, ended, in the run's memory.
 * @param[out]    _size  its bytes.
 * @return 0, or -1 for a file not read, not UTF-8, or holding a NUL, said.
 */
int
d_desc_gen_read(
    struct dj_desc_gen* _gen,
    const char*         _path,
    char**              _text,
    size_t*             _size
);

/**
 * @brief A data file's logical lines: comments and blank lines gone, and a
 *        line that starts with white space joined to the one before it, by
 *        one space, stripped.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  the lines (dj_desc_gen_line), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_logical(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
);

/**
 * @brief Reads a file's lines as they are: its text split at each "\n",
 *        the empty text after a last "\n" kept, as Python's split("\n").
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  the lines (const char*), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_raw_lines(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
);

/**
 * @brief A .lex or .gram file's lines as they are, blank ones gone, each
 *        stripped at its end: the engine reads them at run time.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  the lines (const char*), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_text_lines(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
);

/**
 * @brief A line's words: runs of other than white space, or "quoted".
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _line    the line.
 * @param[in]     _where   its place, for a fault.
 * @param[out]    _tokens  the words (dj_desc_gen_token), put at its end.
 * @return 0, or -1 for an unended quote, a quote inside a word, or no
 *         memory, said.
 */
int
d_desc_gen_tokens(
    struct dj_desc_gen*       _gen,
    const char*               _line,
    const char*               _where,
    struct dj_desc_gen_array* _tokens
);

/**
 * @brief Reads a run of digits as Python's \d+ and int read it, where the
 *        run is ASCII; a character outside ASCII in it is refused, since
 *        Python's \d takes every script's digits.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _text    the run's first byte.
 * @param[in]     _size    its bytes.
 * @param[in]     _where   its place, for a fault.
 * @param[out]    _number  its value.
 * @return 0 for digits; 1 for none, or a character that is not a digit;
 *         -1 for a character outside ASCII or a number too large, said.
 */
int
d_desc_gen_digits(
    struct dj_desc_gen* _gen,
    const char*         _text,
    size_t              _size,
    const char*         _where,
    long*               _number
);

/**
 * @brief A folder's entries, "." and ".." left out, in order by name: as
 *        Python's sorted(os.listdir(folder)).
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _folder  the folder.
 * @param[out]    _names   the names (const char*), put at its end.
 * @return 0, or -1 for a folder not read or no memory, said.
 */
int
d_desc_gen_listdir(
    struct dj_desc_gen*       _gen,
    const char*               _folder,
    struct dj_desc_gen_array* _names
);

// desc_gen_read.c: the data

/**
 * @brief Reads features.dims: each dimension, its rank and values.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _path  the file.
 * @param[out]    _dims  the dimensions (dj_desc_gen_dim), put at its end.
 * @return 0, or -1, said; a dimension named twice is refused, which
 *         gen_desc.py read as the last of them.
 */
int
d_desc_gen_read_dims(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _dims
);

/**
 * @brief Reads a language's language.def: its tag, name, profile,
 *        features, forms, ordinals, contractions, spaces and hooks.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _folder  the language's folder.
 * @param[in]     _data    the dimensions.
 * @param[out]    _lang    the language.
 * @return 0, or -1, said.
 */
int
d_desc_gen_read_language(
    struct dj_desc_gen*      _gen,
    const char*              _folder,
    struct dj_desc_gen_data* _data,
    struct dj_desc_gen_lang* _lang
);

/**
 * @brief Reads a lists file (.def): each line a name and its words.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _lines  its lines (dj_desc_gen_named), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_read_lists(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
);

/**
 * @brief Reads a messages file (.msg): each line a key and its text, each
 *        key once, in order.
 *
 * @param[in,out] _gen       the run.
 * @param[in]     _path      the file.
 * @param[out]    _messages  the messages (dj_desc_gen_message), put at its
 *                           end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_read_messages(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _messages
);

/**
 * @brief Reads a messages file (.msg) as d_desc_gen_read_messages does, and
 *        its lines for an address, "key.familiar = text" (DS140 B), each
 *        after its plain line and once, put in _ways where it is given.
 *
 * @param[in,out] _gen       the run.
 * @param[in]     _path      the file.
 * @param[out]    _messages  the plain lines (dj_desc_gen_message), put at
 *                           its end.
 * @param[out]    _ways      the lines for an address, or `NULL` to check them
 *                           and keep none.
 * @return 0, or -1, said.
 */
int
d_desc_gen_read_message_ways(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _messages,
    struct dj_desc_gen_array* _ways
);

/**
 * @brief The engine's messages' names, in order: each
 *        "#define D_DESC_MESSAGE_NAME Nu" of desc_language.h, sorted by its N
 *        and, for the same N, kept in the file's order, its NAME in small
 *        letters, each _ a -.
 *
 * @param[in,out] _gen   the run.
 * @param[out]    _keys  the names (const char*), put at its end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_engine_messages(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _keys
);

/**
 * @brief A .gram's constructions: each line that is one, but expect and
 *        open lines, which go into the pack with the others.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _lines  the .gram's lines (const char*).
 * @param[in]     _where  the file, for a fault.
 * @param[out]    _out    the constructions (dj_desc_gen_gram), put at its
 *                        end.
 * @return 0, or -1, said.
 */
int
d_desc_gen_constructions(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _lines,
    const char*                     _where,
    struct dj_desc_gen_array*       _out
);

// desc_gen_rules.c: a morphology

/**
 * @brief Reads a language's morphology.rules: its classes, lists, heads
 *        and rules, into the language.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _path  the file.
 * @param[in,out] _lang  the language; its rules.
 * @return 0, or -1, said.
 */
int
d_desc_gen_read_rules(
    struct dj_desc_gen*      _gen,
    const char*              _path,
    struct dj_desc_gen_lang* _lang
);

// desc_gen_layout.c: the layout

/**
 * @brief Lays out a tree's languages: each dimension some language has,
 *        placed, and each language's word.
 *
 * @param[in,out] _gen   the run.
 * @param[in,out] _data  the tree's data; its places and words made.
 * @return 0, or -1, said.
 */
int
d_desc_gen_lay_out(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_data* _data
);

/**
 * @brief The layout's report: each language's octets, and the bits it
 *        holds, leaves unused and sees of others'; then each dimension's
 *        bits and languages. Its lines are joined by "\n", with none after
 *        the last.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _data  the tree's data, laid out.
 * @param[out]    _out   the text the lines are put in.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_report(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    struct dj_desc_gen_text*       _out
);

/**
 * @brief Lays out the three-language fixture and checks it against the
 *        layout made by hand: prints each difference, the report, and the
 *        verdict.
 *
 * @param[in,out] _gen  the run.
 * @return 0 for the hand-made layout, exactly; 1 for differences; -1 for a
 *         fixture not read, said.
 */
int
d_desc_gen_selftest(
    struct dj_desc_gen* _gen
);

/**
 * @brief The narrowest unsigned type that holds a word of so many octets.
 *
 * @param[in] _octets  the octets.
 * @return the type's name.
 */
const char*
d_desc_gen_word_type(
    unsigned _octets
);

/**
 * @brief A language of a tree's, by its place in tag order.
 *
 * @param[in] _data   the tree's data.
 * @param[in] _index  the place.
 * @return the language.
 */
const struct dj_desc_gen_lang*
d_desc_gen_lang(
    const struct dj_desc_gen_data* _data,
    size_t                         _index
);

/**
 * @brief A dimension of a tree's, by its place in the registry.
 *
 * @param[in] _data   the tree's data.
 * @param[in] _index  the place.
 * @return the dimension.
 */
const struct dj_desc_gen_dim*
d_desc_gen_dim(
    const struct dj_desc_gen_data* _data,
    size_t                         _index
);

/**
 * @brief The languages in the order gen_desc.py built them in: one first,
 *        the rest by tag.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _data   the tree's data.
 * @param[in]     _first  the tag that goes first.
 * @param[out]    _order  the languages' places (size_t), put at its end.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_built(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const char*                    _first,
    struct dj_desc_gen_array*      _order
);

// desc_gen_write.c: writing's pieces

/**
 * @brief Puts djinterp's banner, as gen_desc.py made it, in a file's text:
 *        its tag and name, its paragraphs filled, its path, author and
 *        dates.
 *
 * @param[in,out] _gen         the run.
 * @param[in,out] _out         the file's text.
 * @param[in]     _path        the file's path under the root.
 * @param[in]     _paragraphs  the paragraphs.
 * @param[in]     _count       how many.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_banner(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char*              _path,
    const char* const*       _paragraphs,
    size_t                   _count
);

/**
 * @brief The line a made file's banner says it was made by.
 *
 * @param[in,out] _gen      the run's memory.
 * @param[in]     _sources  what it was made from.
 * @return the text, or NULL for no memory, said.
 */
const char*
d_desc_gen_generated(
    struct dj_desc_gen* _gen,
    const char*         _sources
);

/**
 * @brief A C string literal of UTF-8 text: ASCII, each other byte (and each
 *        byte below 32) a hex escape; a hex digit after one starts a new
 *        literal, which C joins.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the text.
 * @return the literal, quotes and all, or NULL for no memory, said.
 */
const char*
d_desc_gen_c_string(
    struct dj_desc_gen* _gen,
    const char*         _text
);

/**
 * @brief String literals, each followed by a comma, packed into lines of
 *        79 at most, each indented four spaces.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _out    the text the lines are put in.
 * @param[in]     _items  the texts (const char*).
 * @param[in]     _null   1 for a NULL after them.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_c_strings(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_text*        _out,
    const struct dj_desc_gen_array* _items,
    int                             _null
);

/**
 * @brief A name made an identifier: each character but an ASCII letter or
 *        digit an "_", then in capitals or small letters as asked.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the name.
 * @param[in]     _case  1 for capitals, -1 for small letters, 0 as is.
 * @return the identifier, or NULL for no memory, said.
 */
const char*
d_desc_gen_ident(
    struct dj_desc_gen* _gen,
    const char*         _text,
    int                 _case
);

/**
 * @brief A name in capitals, for a constant's: refused where it holds a
 *        character outside ASCII, which Python's upper made a name C does
 *        not take.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _text   the name.
 * @param[in]     _where  what it names, for a fault.
 * @return the name, or NULL, said.
 */
const char*
d_desc_gen_upper(
    struct dj_desc_gen* _gen,
    const char*         _text,
    const char*         _where
);

/**
 * @brief A C++ identifier for a name: its letters and digits in small
 *        letters, others "_", a keyword (case, and, new) with an "_" after.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the name.
 * @return the identifier, or NULL for no memory, said.
 */
const char*
d_desc_gen_cpp_name(
    struct dj_desc_gen* _gen,
    const char*         _text
);

/**
 * @brief A feature constant: 32 bits as 0x...u, wider through UINT64_C,
 *        which only a build with a 64-bit feature word reaches.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _value  the value.
 * @return the constant, or NULL for no memory, said.
 */
const char*
d_desc_gen_hexu(
    struct dj_desc_gen* _gen,
    uint64_t            _value
);

/**
 * @brief Puts a section's heading: its rule, its title, its rule.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _out    the text.
 * @param[in]     _title  the title, "1.  THE DIMENSIONS".
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_rule_line(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char*              _title
);

/**
 * @brief Keeps a made file for the run's end, its empty lines as the
 *        guides have them (ruled 2026.12.10).
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _path  its path under the root.
 * @param[in]     _text  its text.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_add_file(
    struct dj_desc_gen*            _gen,
    const char*                    _path,
    const struct dj_desc_gen_text* _text
);

// desc_gen_c.c, desc_gen_pack.c: writing C

/**
 * @brief Makes desc_layout.h: the feature layout, each dimension's place,
 *        each language's word, and the engine's.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _data  the tree's data, laid out.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_layout_h(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data
);

/**
 * @brief Makes a language's pack, desc_<tag>_data.c: its profile, its
 *        feature layout, its forms and the rules that make them, the tables
 *        its functions read, its messages, its core lexicon and grammar as
 *        lines, and the language itself.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _data  the tree's data, laid out.
 * @param[in]     _lang  the language, read whole.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_pack_c(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const struct dj_desc_gen_lang* _lang
);

/**
 * @brief Makes desc_<tag>_data.h: the tables a language's functions read,
 *        declared, each lists file's under its name.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _lang  the language, read whole.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_pack_h(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang
);

/**
 * @brief Makes desc_<tag>_elicit_data.c: a language's word-form questions
 *        (elicit.def) as the lines desc_elicit.c reads, comments and blank
 *        lines left out, in a unit of their own, so that a program that
 *        never asks about a word links none of it.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _lang  the language.
 * @param[in]     _path  its elicit.def.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_elicit_c(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang,
    const char*                    _path
);

/**
 * @brief A morphology's tables: classes, lists, heads, tests, steps, rules
 *        and each form's span of them.
 *
 * @param[in,out] _gen    the run.
 * @param[in,out] _out    the text.
 * @param[in]     _p      the language's prefix.
 * @param[in]     _rules  the morphology.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_rules(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_text*        _out,
    const char*                     _p,
    const struct dj_desc_gen_rules* _rules
);

// desc_gen_module.c: a module's data, and the specs

/**
 * @brief Makes each module's data: its sentences' names and keys (the .h)
 *        and, for each language that has its pack, the pack it loads
 *        (desc_pack.h), its parts in it; and its C++ grammar header.
 *
 * @param[in,out] _gen   the run; the files kept.
 * @param[in]     _data  the tree's data.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_module(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data
);

/**
 * @brief Makes desc_specs_data.h and .c: the specs a session reads a pack
 *        by, as lines.
 *
 * @param[in,out] _gen  the run; the files kept.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_specs(
    struct dj_desc_gen* _gen
);

// desc_gen_cpp.c: writing C++

/**
 * @brief Makes desc_layout.hpp: the feature layout as types - a tag for
 *        each built language, a type for each dimension with its values,
 *        and the traits that say what a language's word is.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _data  the tree's data, laid out.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_layout_hpp(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data
);

/**
 * @brief Makes a grammar's constructions as handles: each a construction's
 *        name and category, typed by its language.
 *
 * @param[in,out] _gen       the run; the file kept.
 * @param[in]     _path      the header's path.
 * @param[in]     _guard     its guard.
 * @param[in]     _what      what it holds, for its banner.
 * @param[in]     _language  the language's C++ name.
 * @param[in]     _space     its namespace, "en" or "en::stack".
 * @param[in]     _grams     the constructions (dj_desc_gen_gram).
 * @param[in]     _includes  its two include lines.
 * @param[in]     _sources   what it is made from.
 * @return 0, or -1, said.
 */
int
d_desc_gen_write_grammar_hpp(
    struct dj_desc_gen*             _gen,
    const char*                     _path,
    const char*                     _guard,
    const char*                     _what,
    const char*                     _language,
    const char*                     _space,
    const struct dj_desc_gen_array* _grams,
    const char* const*              _includes,
    const char*                     _sources
);

/**
 * @brief Makes a module's constructions as handles, from its first
 *        language's .gram, each named "domain:name".
 *
 * @param[in,out] _gen     the run; the file kept.
 * @param[in]     _data    the tree's data.
 * @param[in]     _first   the language it is written in first.
 * @param[in]     _domain  its domain.
 * @param[in]     _hpp     the header's path.
 * @param[in]     _ns      its namespace under the language's.
 * @param[in]     _what    the module's name.
 * @return 0, or -1, said.
 */
int
d_desc_gen_module_hpp(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const char*                    _first,
    const char*                    _domain,
    const char*                    _hpp,
    const char*                    _ns,
    const char*                    _what
);

/**
 * @brief Makes a language's core constructions as handles
 *        (desc_<tag>_grammar.hpp), from its core.gram.
 *
 * @param[in,out] _gen   the run; the file kept.
 * @param[in]     _lang  the language, read whole.
 * @return 0, or -1, said.
 */
int
d_desc_gen_core_hpp(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_lang* _lang
);

// desc_gen_c.c: lines, and the categories (desc_gen_read.c)

/**
 * @brief Puts lines, a NULL-ended list of them, in a text.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _out    the text.
 * @param[in]     _lines  the lines.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_lines(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char* const*       _lines
);

/**
 * @brief The categories' list, for the other units.
 *
 * @return the categories, NULL-ended.
 */
const char* const*
d_desc_gen_categories(
    void
);

// desc_gen_concepts.c: concepts (DS136 B)

/**
 * @brief Reads a concepts file (res/desc/core.concepts, a module's
 *        res/desc/<domain>.concepts): each line nothing, a comment, or
 *        concept NAME, NAME a word or up to six words quoted as a lexicon's
 *        lemma is; a name once.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _path   the file.
 * @param[out]    _names  the names (dj_desc_gen_line: each its line's
 *                        number and the name), put at its end.
 * @return 0, or -1 for a line of another shape, a name twice, a file not
 *         read or no memory, said.
 */
int
d_desc_gen_read_concepts(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _names
);

/**
 * @brief Whether each word of each language other than English names a
 *        concept by its sense (DS136 B): its sense=, else its lemma, where
 *        it gives sense= or is of a category a meaning takes a word's sense
 *        from; a concept being an English entry's sense, in a lexicon of the
 *        core or of its file's name, or a line of res/desc/core.concepts or
 *        of res/desc/<domain>.concepts of its file's name.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _res   the tree's folder.
 * @param[in]     _data  the tree's languages.
 * @return 0, or -1 for a word that names none, a concepts file refused, a
 *         module's concept core.concepts lists too, or a file not read,
 *         said.
 */
int
d_desc_gen_check_concepts(
    struct dj_desc_gen*            _gen,
    const char*                    _res,
    const struct dj_desc_gen_data* _data
);

// desc_gen_main.c: loading a tree

/**
 * @brief Loads a tree's dimensions (features.dims), and each language its
 *        folders hold (a folder with a language.def), in tag order.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _res   the tree's folder.
 * @param[out]    _data  the dimensions and languages.
 * @return 0, or -1, said.
 */
int
d_desc_gen_load(
    struct dj_desc_gen*      _gen,
    const char*              _res,
    struct dj_desc_gen_data* _data
);


#endif  // DJINTERP_TOOLS_DESC_GEN_H

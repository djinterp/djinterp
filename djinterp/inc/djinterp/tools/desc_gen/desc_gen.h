/*******************************************************************************
* djinterp [c][tools]                                                 desc_gen.h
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
*   None.
*
* CONFIGURATION
* -------------
*   D_DESC_GEN_ME and D_DESC_GEN_REVISED, set when it is compiled, name the
* maker and the revised date in the made files' banners (desc_gen_write.c);
* by default "desc_gen" and its own revised date.
*
*
* path:      /inc/djinterp/tools/desc_gen/desc_gen.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.11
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
    int                       reverse;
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
    const char*               space_before;
    const char*               space;
    const char*               hooks[D_DESC_GEN_HOOKS];
    struct dj_desc_gen_rules  rules;
    struct dj_desc_gen_array  lists;
    struct dj_desc_gen_array  messages;
    struct dj_desc_gen_array  lex;
    struct dj_desc_gen_array  gram;
    struct dj_desc_gen_array* number_words;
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
int         d_desc_gen_fail(struct dj_desc_gen* _gen, const char* _format, ...);
void*       d_desc_gen_alloc(struct dj_desc_gen* _gen, size_t _size);
void        d_desc_gen_free(struct dj_desc_gen* _gen);
void        d_desc_gen_array_init(struct dj_desc_gen_array* _array,
                                  size_t                    _size);
void*       d_desc_gen_push(struct dj_desc_gen*       _gen,
                            struct dj_desc_gen_array* _array);
void*       d_desc_gen_at(const struct dj_desc_gen_array* _array,
                          size_t                          _index);
const char* d_desc_gen_str(const struct dj_desc_gen_array* _array,
                           size_t                          _index);
int         d_desc_gen_push_str(struct dj_desc_gen*       _gen,
                                struct dj_desc_gen_array* _array,
                                const char*               _text);
char*       d_desc_gen_copy(struct dj_desc_gen* _gen,
                            const char*         _text,
                            size_t              _size);
int         d_desc_gen_put(struct dj_desc_gen*      _gen,
                           struct dj_desc_gen_text* _text,
                           const char*              _bytes,
                           size_t                   _size);
int         d_desc_gen_vformat(struct dj_desc_gen*      _gen,
                               struct dj_desc_gen_text* _text,
                               const char*              _format,
                               va_list                  _args);
int         d_desc_gen_format(struct dj_desc_gen*      _gen,
                              struct dj_desc_gen_text* _text,
                              const char*              _format,
                              ...);
int         d_desc_gen_line(struct dj_desc_gen*      _gen,
                            struct dj_desc_gen_text* _text,
                            const char*              _format,
                            ...);
size_t      d_desc_gen_space(const char* _text, size_t _size, size_t _at);
size_t      d_desc_gen_space_before(const char* _text, size_t _at);
size_t      d_desc_gen_chars(const char* _text, size_t _size);
size_t      d_desc_gen_char_size(const char* _text, size_t _size, size_t _at);
const char* d_desc_gen_strip(struct dj_desc_gen* _gen,
                             const char*         _text,
                             int                 _left,
                             int                 _right);
int         d_desc_gen_split(struct dj_desc_gen*       _gen,
                             const char*               _text,
                             struct dj_desc_gen_array* _words);
const char* d_desc_gen_rel(const struct dj_desc_gen* _gen,
                           const char*               _path);
int         d_desc_gen_path(struct dj_desc_gen* _gen,
                            char*               _out,
                            const char*         _first,
                            const char*         _second);
int         d_desc_gen_read(struct dj_desc_gen* _gen,
                            const char*         _path,
                            char**              _text,
                            size_t*             _size);
int         d_desc_gen_logical(struct dj_desc_gen*       _gen,
                               const char*               _path,
                               struct dj_desc_gen_array* _lines);
int         d_desc_gen_raw_lines(struct dj_desc_gen*       _gen,
                                 const char*               _path,
                                 struct dj_desc_gen_array* _lines);
int         d_desc_gen_text_lines(struct dj_desc_gen*       _gen,
                                  const char*               _path,
                                  struct dj_desc_gen_array* _lines);
int         d_desc_gen_tokens(struct dj_desc_gen*       _gen,
                              const char*               _line,
                              const char*               _where,
                              struct dj_desc_gen_array* _tokens);
int         d_desc_gen_digits(struct dj_desc_gen* _gen,
                              const char*         _text,
                              size_t              _size,
                              const char*         _where,
                              long*               _number);
int         d_desc_gen_listdir(struct dj_desc_gen*       _gen,
                               const char*               _folder,
                               struct dj_desc_gen_array* _names);

// desc_gen_read.c: the data
int d_desc_gen_read_dims(struct dj_desc_gen*       _gen,
                         const char*               _path,
                         struct dj_desc_gen_array* _dims);
int d_desc_gen_read_language(struct dj_desc_gen*      _gen,
                             const char*              _folder,
                             struct dj_desc_gen_data* _data,
                             struct dj_desc_gen_lang* _lang);
int d_desc_gen_read_lists(struct dj_desc_gen*       _gen,
                          const char*               _path,
                          struct dj_desc_gen_array* _lines);
int d_desc_gen_read_messages(struct dj_desc_gen*       _gen,
                             const char*               _path,
                             struct dj_desc_gen_array* _messages);
int d_desc_gen_engine_messages(struct dj_desc_gen*       _gen,
                               struct dj_desc_gen_array* _keys);
int d_desc_gen_constructions(struct dj_desc_gen*             _gen,
                             const struct dj_desc_gen_array* _lines,
                             const char*                     _where,
                             struct dj_desc_gen_array*       _out);

// desc_gen_rules.c: a morphology
int d_desc_gen_read_rules(struct dj_desc_gen*      _gen,
                          const char*              _path,
                          struct dj_desc_gen_lang* _lang);

// desc_gen_layout.c: the layout
int  d_desc_gen_lay_out(struct dj_desc_gen*      _gen,
                        struct dj_desc_gen_data* _data);
int  d_desc_gen_report(struct dj_desc_gen*            _gen,
                       const struct dj_desc_gen_data* _data,
                       struct dj_desc_gen_text*       _out);
int  d_desc_gen_selftest(struct dj_desc_gen* _gen);
const char* d_desc_gen_word_type(unsigned _octets);
const struct dj_desc_gen_lang* d_desc_gen_lang(
    const struct dj_desc_gen_data* _data,
    size_t                         _index);
const struct dj_desc_gen_dim* d_desc_gen_dim(
    const struct dj_desc_gen_data* _data,
    size_t                         _index);
int d_desc_gen_built(struct dj_desc_gen*            _gen,
                     const struct dj_desc_gen_data* _data,
                     const char*                    _first,
                     struct dj_desc_gen_array*      _order);

// desc_gen_write.c: writing's pieces
int         d_desc_gen_banner(struct dj_desc_gen*      _gen,
                              struct dj_desc_gen_text* _out,
                              const char*              _path,
                              const char* const*       _paragraphs,
                              size_t                   _count);
const char* d_desc_gen_generated(struct dj_desc_gen* _gen,
                                 const char*         _sources);
const char* d_desc_gen_c_string(struct dj_desc_gen* _gen,
                                const char*         _text);
int         d_desc_gen_c_strings(struct dj_desc_gen*             _gen,
                                 struct dj_desc_gen_text*        _out,
                                 const struct dj_desc_gen_array* _items,
                                 int                             _null);
const char* d_desc_gen_ident(struct dj_desc_gen* _gen,
                             const char*         _text,
                             int                 _case);
const char* d_desc_gen_upper(struct dj_desc_gen* _gen,
                             const char*         _text,
                             const char*         _what);
const char* d_desc_gen_cpp_name(struct dj_desc_gen* _gen,
                                const char*         _text);
const char* d_desc_gen_hexu(struct dj_desc_gen* _gen,
                            uint64_t            _value);
int         d_desc_gen_rule_line(struct dj_desc_gen*      _gen,
                                 struct dj_desc_gen_text* _out,
                                 const char*              _title);
int         d_desc_gen_add_file(struct dj_desc_gen*            _gen,
                                const char*                    _path,
                                const struct dj_desc_gen_text* _text);

// desc_gen_c.c, desc_gen_pack.c: writing C
int d_desc_gen_write_layout_h(struct dj_desc_gen*            _gen,
                              const struct dj_desc_gen_data* _data);
int d_desc_gen_write_pack_c(struct dj_desc_gen*            _gen,
                            const struct dj_desc_gen_data* _data,
                            const struct dj_desc_gen_lang* _lang);
int d_desc_gen_write_pack_h(struct dj_desc_gen*            _gen,
                            const struct dj_desc_gen_lang* _lang);
int d_desc_gen_write_elicit_c(struct dj_desc_gen*            _gen,
                              const struct dj_desc_gen_lang* _lang,
                              const char*                    _path);
int d_desc_gen_write_rules(struct dj_desc_gen*             _gen,
                           struct dj_desc_gen_text*        _out,
                           const char*                     _prefix,
                           const struct dj_desc_gen_rules* _rules);

// desc_gen_module.c: a module's data, and the specs
int d_desc_gen_write_module(struct dj_desc_gen*            _gen,
                            const struct dj_desc_gen_data* _data);
int d_desc_gen_write_specs(struct dj_desc_gen* _gen);

// desc_gen_cpp.c: writing C++
int d_desc_gen_write_layout_hpp(struct dj_desc_gen*            _gen,
                                const struct dj_desc_gen_data* _data);
int d_desc_gen_write_grammar_hpp(struct dj_desc_gen*             _gen,
                                 const char*                     _path,
                                 const char*                     _guard,
                                 const char*                     _what,
                                 const char*                     _language,
                                 const char*                     _space,
                                 const struct dj_desc_gen_array* _grams,
                                 const char* const*              _includes,
                                 const char*                     _sources);

int d_desc_gen_module_hpp(struct dj_desc_gen*            _gen,
                          const struct dj_desc_gen_data* _data,
                          const char*                    _first,
                          const char*                    _domain,
                          const char*                    _hpp,
                          const char*                    _ns,
                          const char*                    _what);
int d_desc_gen_core_hpp(struct dj_desc_gen*            _gen,
                        const struct dj_desc_gen_lang* _lang);

// desc_gen_c.c: lines, and the categories (desc_gen_read.c)
int                d_desc_gen_lines(struct dj_desc_gen*      _gen,
                                    struct dj_desc_gen_text* _out,
                                    const char* const*       _lines);
const char* const* d_desc_gen_categories(void);

// desc_gen_main.c: loading a tree
int d_desc_gen_load(struct dj_desc_gen*      _gen,
                    const char*              _res,
                    struct dj_desc_gen_data* _data);


#endif  // DJINTERP_TOOLS_DESC_GEN_H

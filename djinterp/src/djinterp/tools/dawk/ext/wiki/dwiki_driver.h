/*******************************************************************************
* djinterp [tools]                                                dwiki_driver.h
*
* What a dialect's driver gives the wiki reader, and what the reader gives
* its drivers.
*   A driver reads a page's text into the records of dwiki.h - its blocks
* and their segments, its headings, its links, and, in MediaWiki, its
* templates - and makes the anchor of a title, and writes each thing a page
* holds. The reader does the rest, the same for every dialect: the lines,
* the records' places, the anchors made unique, the sections, the regions.
*   Private to the wiki units: dwiki.c, dwiki_doc.c and the drivers.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/ext/wiki/dwiki_driver.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.18
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Drivers
         1.  dj_wiki_driver
    2.  Keys
         1.  dj_wiki_key
         2.  dj_wiki_keys
2.  OPERATIONS
    ----------
    1.  The drivers
    2.  Records
    3.  Keys
    4.  Characters
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_WIKI_DWIKI_DRIVER_H
#define DJINTERP_TOOLS_DAWK_EXT_WIKI_DWIKI_DRIVER_H 1

// std
#include <stdbool.h>                                     // bool
#include <stddef.h>                                      // size_t
// djinterp
#include "../../../../../../inc/djinterp/tools/dawk/ext/wiki/dwiki.h"  // dj_wiki
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Drivers
//------------------------------------------------------------------------------
// 1.1.1
// dj_wiki_driver
//   struct: one dialect.  `read` fills the records the driver makes from
//   the text, with their places, and a heading's `title`; the reader fills
//   the rest.  `anchor` writes a title's anchor before it is made unique,
//   and a second heading of one anchor is told apart by `separator` and a
//   number, counting from `first_repeat` - or, for a dialect with
//   `number`, as that tells them apart, each heading's `anchor` its
//   title's when it is called.  The writers are those of dwiki.h,
//   less the dialect; `target` and `label` write what goes in place of a
//   link's destination and of its label, as written, for the form it has.
struct dj_wiki_driver
{
    enum dj_wiki_dialect dialect;
    bool   (*read)(struct dj_wiki* _wiki);
    bool   (*anchor)(struct dj_wiki_buffer* _out,
                     const char*           _title);
    char   separator;
    size_t first_repeat;
    bool   (*number)(struct dj_wiki* _wiki);
    bool   (*heading)(struct dj_wiki_buffer* _out,
                      size_t                _level,
                      const char*           _title);
    bool   (*page_link)(struct dj_wiki_buffer* _out,
                        const char*           _page,
                        const char*           _anchor,
                        const char*           _label);
    bool   (*url_link)(struct dj_wiki_buffer* _out,
                       const char*           _url,
                       const char*           _label);
    bool   (*image)(struct dj_wiki_buffer* _out,
                    const char*           _source,
                    const char*           _text);
    bool   (*code)(struct dj_wiki_buffer* _out,
                   const char*           _code,
                   const char*           _language);
    bool   (*inline_code)(struct dj_wiki_buffer* _out,
                          const char*           _code);
    bool   (*item)(struct dj_wiki_buffer* _out,
                   const char*           _text,
                   size_t                _depth,
                   bool                  _ordered);
    bool   (*table)(struct dj_wiki_buffer* _out,
                    const char*           _rows);
    bool   (*escape)(struct dj_wiki_buffer* _out,
                     const char*           _text);
    bool   (*target)(struct dj_wiki_buffer*     _out,
                     const struct dj_wiki_link* _link,
                     const char*               _target);
    bool   (*label)(struct dj_wiki_buffer*     _out,
                    const struct dj_wiki_link* _link,
                    const char*               _label);
};

// 1.2    Keys
//------------------------------------------------------------------------------
// 1.2.1
// dj_wiki_key
//   struct: a text and the number kept for it; an empty slot's text is NULL.
struct dj_wiki_key
{
    char*  text;
    size_t number;
};

// 1.2.2
// dj_wiki_keys
//   struct: a table of texts, each with a number, found by its hash, so that
//   a page of thousands of headings or definitions is not gone through for
//   each of them.  All zero is an empty table; `capacity` is a power of two.
struct dj_wiki_keys
{
    struct dj_wiki_key* slots;
    size_t              capacity;
    size_t              count;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    The drivers
//------------------------------------------------------------------------------
// d_wiki_driver_of is a dialect's driver, NULL for one with none.
/**
 * @brief A dialect's driver.
 *
 * @param[in] _dialect  the dialect.
 * @return the driver; NULL for a dialect with none.
 */
const struct dj_wiki_driver*
d_wiki_driver_of(
    enum dj_wiki_dialect _dialect
);

/**
 * @brief Markdown's driver: GitHub's, and Gollum's links.
 *
 * @return the driver; static.
 */
const struct dj_wiki_driver*
d_wiki_markdown_driver(void);

/**
 * @brief MediaWiki's driver.
 *
 * @return the driver; static.
 */
const struct dj_wiki_driver*
d_wiki_mediawiki_driver(void);

// 2.2    Records
//------------------------------------------------------------------------------
// each adds a record and gives its index, or D_WIKI_NONE when memory runs
// out.  d_wiki_add_block begins a block of a kind at an offset, its other
// fields D_WIKI_NONE or 0, its segments those added after it;
// d_wiki_add_segment adds a line to the last block's content.  A link, a
// template or an argument is copied, and its text taken.
/**
 * @brief Begins a block of a kind at an offset, its other fields D_WIKI_NONE or
 *        0, its segments those added after it.
 *
 * @param[in,out] _wiki   the records.
 * @param[in]     _kind   the block's kind.
 * @param[in]     _start  where it starts.
 * @return the block's index; D_WIKI_NONE when memory runs out.
 */
size_t
d_wiki_add_block(
    struct dj_wiki*         _wiki,
    enum dj_wiki_block_kind _kind,
    size_t                  _start
);

/**
 * @brief Adds a line to the last block's content.
 *
 * @param[in,out] _wiki   the records.
 * @param[in]     _start  where the line's bytes start.
 * @param[in]     _end    where they end, its line ending not among them.
 * @param[in]     _pad    the spaces before them, where a tab was taken in part
 *                        by the indent.
 * @return true when added; false when there is no block, or memory runs out.
 */
bool
d_wiki_add_segment(
    struct dj_wiki* _wiki,
    size_t          _start,
    size_t          _end,
    size_t          _pad
);

/**
 * @brief Adds a heading.
 *
 * @param[in,out] _wiki     the records.
 * @param[in]     _heading  the heading, copied.
 * @return the heading's index; D_WIKI_NONE when memory runs out.
 */
size_t
d_wiki_add_heading(
    struct dj_wiki*               _wiki,
    const struct dj_wiki_heading* _heading
);

/**
 * @brief Adds a link.
 *
 * @param[in,out] _wiki  the records.
 * @param[in]     _link  the link, copied and its texts taken.
 * @return the link's index; D_WIKI_NONE when memory runs out.
 */
size_t
d_wiki_add_link(
    struct dj_wiki*            _wiki,
    const struct dj_wiki_link* _link
);

/**
 * @brief Adds a template.
 *
 * @param[in,out] _wiki      the records.
 * @param[in]     _template  the template, copied and its name taken.
 * @return the template's index; D_WIKI_NONE when memory runs out.
 */
size_t
d_wiki_add_template(
    struct dj_wiki*                _wiki,
    const struct dj_wiki_template* _template
);

/**
 * @brief Adds a template's argument.
 *
 * @param[in,out] _wiki      the records.
 * @param[in]     _argument  the argument, copied and its key taken.
 * @return the argument's index; D_WIKI_NONE when memory runs out.
 */
size_t
d_wiki_add_argument(
    struct dj_wiki*                _wiki,
    const struct dj_wiki_argument* _argument
);

// d_wiki_add_problem keeps what a reader would want to know, at an offset.
/**
 * @brief Keeps what a reader would want to know, at an offset.
 *
 * @param[in,out] _wiki    the records.
 * @param[in]     _offset  the offset.
 * @param[in]     _what    what it is.
 * @return true when kept; false for no text, or when memory runs out.
 */
bool
d_wiki_add_problem(
    struct dj_wiki* _wiki,
    size_t          _offset,
    const char*     _what
);

// d_wiki_new_link is a link of a form with nothing written, at a place.
/**
 * @brief Makes a link of a form with nothing written, at a place.
 *
 * @param[out] _link   receives the link.
 * @param[in]  _form   the link's form.
 * @param[in]  _start  where it starts.
 * @param[in]  _end    where it ends.
 */
void
d_wiki_new_link(
    struct dj_wiki_link* _link,
    enum dj_wiki_form    _form,
    size_t               _start,
    size_t               _end
);

// 2.3    Keys
//------------------------------------------------------------------------------
/**
 * @brief The number kept for a text, 0 where the text is new to the table,
 *        which then holds it.
 *
 * @param[in,out] _keys  the table.
 * @param[in]     _text  the text, copied when it is new.
 * @return the number, to read or to write, until the next text is added; NULL
 *         when memory runs out.
 */
size_t*
d_wiki_keys_at(
    struct dj_wiki_keys* _keys,
    const char*          _text
);

/**
 * @brief The number kept for a text, where the table holds it.
 *
 * @param[in] _keys  the table.
 * @param[in] _text  the text.
 * @return the number; NULL where the table does not hold the text.
 */
const size_t*
d_wiki_keys_find(
    const struct dj_wiki_keys* _keys,
    const char*                _text
);

/**
 * @brief Frees a table's texts, and leaves it empty.
 *
 * @param[in,out] _keys  the table.
 */
void
d_wiki_keys_free(
    struct dj_wiki_keys* _keys
);

// 2.4    Characters
//------------------------------------------------------------------------------
// d_wiki_utf8 reads the character at `_text`, of `_length` bytes left,
// giving how many bytes it takes; a byte that begins no character is read
// as U+FFFD, one byte long.  d_wiki_add_utf8 writes a character.
/**
 * @brief Reads the character at `_text`.
 *
 * @note A byte that begins no character is read as U+FFFD, one byte long.
 *
 * @param[in]  _text       the text.
 * @param[in]  _length     how many bytes are left.
 * @param[out] _out_bytes  receives how many bytes it takes.
 * @return the character.
 */
uint32_t
d_wiki_utf8(
    const char* _text,
    size_t      _length,
    size_t*     _out_bytes
);

/**
 * @brief Writes a character as UTF-8; what is not one, as U+FFFD.
 *
 * @param[in,out] _out        the buffer written to.
 * @param[in]     _character  the character.
 * @return true when the buffer holds all written; false once memory has run
 *         out.
 */
bool
d_wiki_add_utf8(
    struct dj_wiki_buffer* _out,
    uint32_t               _character
);

// d_wiki_entity reads a character reference at `_text` - &name;, &#nn;,
// &#xhh; - writing what it stands for, and gives its length, or 0 for
// text that is not one.
/**
 * @brief Reads a character reference at `_text` - &name;, &#nn;, &#xhh; -
 *        writing what it stands for.
 *
 * @param[in]     _text    the text.
 * @param[in]     _length  how many bytes are left.
 * @param[in,out] _out     the buffer written to.
 * @return the reference's length; 0 for text that is not one.
 */
size_t
d_wiki_entity(
    const char*            _text,
    size_t                 _length,
    struct dj_wiki_buffer* _out
);

// d_wiki_emoji writes the emoji GitHub names `_name` - "bulb" is U+1F4A1
// - and says whether there is one.
/**
 * @brief Writes the emoji GitHub names a name: "bulb" is U+1F4A1.
 *
 * @param[in]     _name    the name.
 * @param[in]     _length  the name's length.
 * @param[in,out] _out     the buffer written to.
 * @return true when there is one and it was written; false otherwise.
 */
bool
d_wiki_emoji(
    const char*            _name,
    size_t                 _length,
    struct dj_wiki_buffer* _out
);

// d_wiki_is_punctuation, d_wiki_is_space and d_wiki_is_word classify a
// character as Unicode does: punctuation and symbols; space separators,
// tab, line feed, form feed and carriage return; a word's letters, marks,
// digits and connectors.  d_wiki_lower is its simple lower case.
/**
 * @brief Whether a character is punctuation or a symbol, as Unicode classes it.
 *
 * @param[in] _character  the character.
 * @return true if so; false otherwise.
 */
bool
d_wiki_is_punctuation(
    uint32_t _character
);

/**
 * @brief Whether a character is a space separator, tab, line feed, form feed or
 *        carriage return.
 *
 * @param[in] _character  the character.
 * @return true if so; false otherwise.
 */
bool
d_wiki_is_space(
    uint32_t _character
);

/**
 * @brief Whether a character is a word's: a letter, a mark, a digit or a
 *        connector, as Unicode classes it.
 *
 * @param[in] _character  the character.
 * @return true if so; false otherwise.
 */
bool
d_wiki_is_word(
    uint32_t _character
);

/**
 * @brief A character's simple lower case.
 *
 * @param[in] _character  the character.
 * @return the lower case; the character itself when it has none.
 */
uint32_t
d_wiki_lower(
    uint32_t _character
);

// d_wiki_has_scheme is whether a destination begins with a URL's scheme,
// `https:`, `mailto:`; d_wiki_is_image whether a path names an image by
// its extension.
/**
 * @brief Whether a destination begins with a URL's scheme: `https:`, `mailto:`.
 *
 * @param[in] _target  the destination.
 * @return true if so; false otherwise.
 */
bool
d_wiki_has_scheme(
    const char* _target
);

/**
 * @brief Whether a path names an image by its extension, in any case.
 *
 * @param[in] _path    the path.
 * @param[in] _length  the path's length.
 * @return true if so; false otherwise.
 */
bool
d_wiki_is_image(
    const char* _path,
    size_t      _length
);

// d_wiki_normalize_label writes a label as Markdown compares labels: its
// runs of space one space, none at either end, in lower case.
/**
 * @brief Writes a label as Markdown compares labels: its runs of space one
 *        space, none at either end, in lower case.
 *
 * @param[in,out] _out     the buffer written to.
 * @param[in]     _label   the label.
 * @param[in]     _length  the label's length.
 * @return true when the buffer holds all written; false once memory has run
 *         out.
 */
bool
d_wiki_normalize_label(
    struct dj_wiki_buffer* _out,
    const char*            _label,
    size_t                 _length
);


#endif  // DJINTERP_TOOLS_DAWK_EXT_WIKI_DWIKI_DRIVER_H

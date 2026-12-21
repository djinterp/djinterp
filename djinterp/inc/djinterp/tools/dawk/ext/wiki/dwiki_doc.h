/*******************************************************************************
* djinterp [tools]                                                   dwiki_doc.h
*
* A wiki's page held for change.
*   A document is a page's text and its records, read by dwiki. A change is
* made at once: the text is spliced, the result read again, and the change
* kept only if everything outside the splice reads as it did - every block,
* heading, link, template and region before it where it was, every one after
* it where it was but moved by the splice - and the change itself reads
* back as asked: a link leads where it was told to, a section has the
* heading it was given, a region holds the text it was given. A change that
* would do more is refused, and the page left as it was. Every byte a change
* does not touch is the page's own, its line endings and byte-order mark
* among them; text a change writes takes the page's line endings.
*   The changes a page takes: a link's destination or label set, or the link
* undone to its text; a section's body set, the whole of it replaced, its
* heading retitled, a section inserted or removed; a region's text set, a
* region added or removed; a template's argument set or removed. A link
* that is a reference is changed in its definition, which every link using
* it shares.
*   Indices are into the records as they are now: a change that adds or
* removes records moves those after it.
*   A document is made from a file, or from a text not yet on disk, and saved
* to its own path or another; saving writes only a file that would change,
* beside its target and renamed over it, and makes the directories it needs.
*
* HOW TO USE
* ----------
*   A file is read into a document, changed, each change kept only if the file
* still reads as dwiki reads it, and saved:
*     struct dj_wiki_doc* d = d_wiki_doc_read(path, D_WIKI_MARKDOWN,
*                                            problem, cap);
*     d_wiki_doc_set_link(d, link, "New-Page", NULL);
*     d_wiki_doc_save(d, path, problem, cap);
*     d_wiki_doc_free(d);
*
* OPTIONS
* -------
*   The dialect a page is read as, which d_wiki_doc_read and d_wiki_doc_make
* take: Markdown or MediaWiki.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/ext/wiki/dwiki_doc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Documents
         1.  dj_wiki_doc
         2.  dj_wiki_saved
2.  OPERATIONS
    ----------
    1.  Documents
    2.  Changes
    3.  Links
    4.  Sections
    5.  Regions
    6.  Templates
    7.  Saving
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_WIKI_DWIKI_DOC_H
#define DJINTERP_TOOLS_DAWK_EXT_WIKI_DWIKI_DOC_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "./dwiki.h"  // dj_wiki


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Documents
//------------------------------------------------------------------------------
// 1.1.1
// dj_wiki_doc
//   struct: one page's text, its records, and why the last change failed.
//   Layout is private.
struct dj_wiki_doc;

// 1.1.2
// dj_wiki_saved
//   enum: what saving did.
enum dj_wiki_saved
{
    D_WIKI_SAVE_FAILED = 0,
    D_WIKI_SAVE_WRITTEN,
    D_WIKI_SAVE_UNCHANGED   // the file holds the text already
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Documents
//------------------------------------------------------------------------------
/**
 * @brief Reads a page from a file.
 *
 * @param[in]  _path      the file.
 * @param[in]  _dialect   what it is written in; D_WIKI_OTHER takes it from
 *                        the file's name.
 * @param[out] _problem   receives why it could not be read.
 * @param[in]  _capacity  the size of `_problem`.
 * @post   The caller frees the document with d_wiki_doc_free.
 * @return the document, or `NULL` when the file cannot be read, its
 *         dialect is not known, or memory runs out.
 */
struct dj_wiki_doc*
d_wiki_doc_read(
    const char*          _path,
    enum dj_wiki_dialect _dialect,
    char*                _problem,
    size_t               _capacity
);

// d_wiki_doc_make makes a document of a text, to be saved to `_path`;
// the dialect, D_WIKI_OTHER, is the path's.
/**
 * @brief Makes a document of a text, to be saved to a path.
 *
 * @param[in]  _path      where it will be saved.
 * @param[in]  _text      the text.
 * @param[in]  _length    its length.
 * @param[in]  _dialect   the dialect; D_WIKI_OTHER takes the path's.
 * @param[out] _problem   receives why it cannot be made.
 * @param[in]  _capacity  the size of `_problem`.
 * @return the document; NULL when its dialect has no driver or memory runs out,
 *         `_problem` saying why.
 */
struct dj_wiki_doc*
d_wiki_doc_make(
    const char*          _path,
    const char*          _text,
    size_t               _length,
    enum dj_wiki_dialect _dialect,
    char*                _problem,
    size_t               _capacity
);

/**
 * @brief Releases a document.
 *
 * @param[in,out] _doc  the document; NULL is accepted.
 */
void
d_wiki_doc_free(
    struct dj_wiki_doc* _doc
);

// what a document holds: its records, as of its last change; its path, its
// dialect, how many changes it has taken, why the last change failed, and
// its text. d_wiki_doc_changed says where the last change kept was: the
// text before it from `start` to `old_end` is the text now from `start` to
// `new_end`, and all else is as it was; false before any change.
/**
 * @brief A document's records, as of its last change.
 *
 * @param[in] _doc  the document.
 * @return the records.
 */
const struct dj_wiki*
d_wiki_doc_records(
    const struct dj_wiki_doc* _doc
);

/**
 * @brief The path a document will be saved to.
 *
 * @param[in] _doc  the document.
 * @return the path.
 */
const char*
d_wiki_doc_path(
    const struct dj_wiki_doc* _doc
);

/**
 * @brief A document's dialect.
 *
 * @param[in] _doc  the document.
 * @return the dialect.
 */
enum dj_wiki_dialect
d_wiki_doc_dialect(
    const struct dj_wiki_doc* _doc
);

/**
 * @brief How many changes a document has taken.
 *
 * @param[in] _doc  the document.
 * @return the count.
 */
size_t
d_wiki_doc_changes(
    const struct dj_wiki_doc* _doc
);

/**
 * @brief Where the last change kept was: the text before it from `start` to
 *        `old_end` is the text now from `start` to `new_end`, and all else is
 *        as it was.
 *
 * @param[in]  _doc          the document, or NULL.
 * @param[out] _out_start    receives where it starts.
 * @param[out] _out_old_end  receives where it ended before.
 * @param[out] _out_new_end  receives where it ends now.
 * @return true when there was one; false before any change.
 */
bool
d_wiki_doc_changed(
    const struct dj_wiki_doc* _doc,
    size_t*                   _out_start,
    size_t*                   _out_old_end,
    size_t*                   _out_new_end
);

/**
 * @brief Why the last change failed.
 *
 * @param[in] _doc  the document.
 * @return the reason; "" when none has.
 */
const char*
d_wiki_doc_problem(
    const struct dj_wiki_doc* _doc
);

/**
 * @brief A document's text, as of its last change.
 *
 * @param[in]  _doc         the document.
 * @param[out] _out_length  receives its length; may be NULL.
 * @return the text.
 */
const char*
d_wiki_doc_text(
    const struct dj_wiki_doc* _doc,
    size_t*                   _out_length
);

// 2.2    Changes
//------------------------------------------------------------------------------
/**
 * @brief Replaces bytes of the page, kept only if the page outside them
 *        reads as it did.
 *
 * @param[in,out] _doc     the document.
 * @param[in]     _start   the first byte replaced.
 * @param[in]     _end     past the last; `_start` inserts.
 * @param[in]     _text    what replaces them, its line feeds written as the
 *                         page ends its lines.
 * @param[in]     _length  its length.
 * @return `true` if the change was kept; `false` otherwise, with
 *         d_wiki_doc_problem saying why, and the page as it was.
 */
bool
d_wiki_doc_splice(
    struct dj_wiki_doc* _doc,
    size_t              _start,
    size_t              _end,
    const char*         _text,
    size_t              _length
);

// 2.3    Links
//------------------------------------------------------------------------------
// d_wiki_doc_set_link gives a link a destination, `_target`, and a label,
// `_label`, either `NULL` to keep it: written in the link's own form, the
// destination as the dialect writes one and the label as markup.  A label
// "" leaves Gollum's or MediaWiki's [[...]] showing its page.  A link that
// shows its destination - <https://...>, a bare one - has no label to
// set.  d_wiki_doc_unlink replaces a link with the text it shows; an image
// or a category it removes.
/**
 * @brief Gives a link a destination and a label, written in the link's own
 *        form.
 *
 * @note A label "" leaves Gollum's or MediaWiki's [[...]] showing its page.
 *
 * @note A link that shows its destination - <https://...>, a bare one - has no
 *       label to set.
 *
 * @param[in,out] _doc     the document.
 * @param[in]     _link    the link's index.
 * @param[in]     _target  the destination, as the dialect writes one; NULL
 *                         keeps it.
 * @param[in]     _label   the label, as markup; NULL keeps it.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_set_link(
    struct dj_wiki_doc* _doc,
    size_t              _link,
    const char*         _target,
    const char*         _label
);

/**
 * @brief Replaces a link with the text it shows; an image or a category it
 *        removes.
 *
 * @param[in,out] _doc   the document.
 * @param[in]     _link  the link's index.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_unlink(
    struct dj_wiki_doc* _doc,
    size_t              _link
);

// 2.4    Sections
//------------------------------------------------------------------------------
// sections are counted as the records count them, the lead 0:
//   d_wiki_doc_set_body       a section's own text, past its heading to its
//                             first subsection, which may hold no heading
//   d_wiki_doc_set_section    all of a section, its heading and its
//                             subsections, which must begin with a heading
//   d_wiki_doc_rename_section a heading's title, as markup, its level kept
//   d_wiki_doc_insert_section a section before another, or after the last
//                             at `_before` past them; its body may be NULL
//   d_wiki_doc_remove_section a section and its subsections; the lead's
//                             body only
// A body or a section is written with a blank line before the heading that
// follows it.
/**
 * @brief Replaces a section's own text, past its heading to its first
 *        subsection.
 *
 * @note Sections are counted as the records count them, the lead 0.
 *
 * @note A body is written with a blank line before the heading that follows it.
 *
 * @param[in,out] _doc      the document.
 * @param[in]     _section  the section's index.
 * @param[in]     _text     the text, which may hold no heading.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_set_body(
    struct dj_wiki_doc* _doc,
    size_t              _section,
    const char*         _text
);

/**
 * @brief Replaces all of a section: its heading and its subsections.
 *
 * @note A section is written with a blank line before the heading that follows
 *       it.
 *
 * @param[in,out] _doc      the document.
 * @param[in]     _section  the section's index, the lead 0.
 * @param[in]     _text     the text, which must begin with a heading.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_set_section(
    struct dj_wiki_doc* _doc,
    size_t              _section,
    const char*         _text
);

/**
 * @brief Replaces a heading's title, its level kept.
 *
 * @param[in,out] _doc      the document.
 * @param[in]     _section  the section's index, the lead 0.
 * @param[in]     _title    the title, as markup.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_rename_section(
    struct dj_wiki_doc* _doc,
    size_t              _section,
    const char*         _title
);

/**
 * @brief Inserts a section before another, or after the last.
 *
 * @param[in,out] _doc     the document.
 * @param[in]     _before  the index of the section it goes before; past them,
 *                         after the last.
 * @param[in]     _level   its heading's level.
 * @param[in]     _title   its title, as markup.
 * @param[in]     _body    its body; NULL for none.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_insert_section(
    struct dj_wiki_doc* _doc,
    size_t              _before,
    size_t              _level,
    const char*         _title,
    const char*         _body
);

/**
 * @brief Removes a section and its subsections; the lead's body only.
 *
 * @param[in,out] _doc      the document.
 * @param[in]     _section  the section's index, the lead 0.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_remove_section(
    struct dj_wiki_doc* _doc,
    size_t              _section
);

// 2.5    Regions
//------------------------------------------------------------------------------
// d_wiki_doc_set_region sets the text between a region's markers;
// d_wiki_doc_add_region adds a region of a name no other has, at the end of
// a section's own text, or of the page for D_WIKI_NONE;
// d_wiki_doc_remove_region removes a region's markers, and its text unless
// `_keep` says to keep it.
/**
 * @brief Sets the text between a region's markers.
 *
 * @param[in,out] _doc   the document.
 * @param[in]     _name  the region's name.
 * @param[in]     _text  the text.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_set_region(
    struct dj_wiki_doc* _doc,
    const char*         _name,
    const char*         _text
);

/**
 * @brief Adds a region of a name no other has, at the end of a section's own
 *        text, or of the page.
 *
 * @param[in,out] _doc      the document.
 * @param[in]     _name     the region's name.
 * @param[in]     _text     its text.
 * @param[in]     _section  the section's index; D_WIKI_NONE for the page's end.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_add_region(
    struct dj_wiki_doc* _doc,
    const char*         _name,
    const char*         _text,
    size_t              _section
);

/**
 * @brief Removes a region's markers, and its text unless asked to keep it.
 *
 * @param[in,out] _doc   the document.
 * @param[in]     _name  the region's name.
 * @param[in]     _keep  whether its text stays.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_remove_region(
    struct dj_wiki_doc* _doc,
    const char*         _name,
    bool                _keep
);

// 2.6    Templates
//------------------------------------------------------------------------------
// d_wiki_doc_set_argument sets a template's argument of a key - the last of
// it, as MediaWiki reads the last - keeping the space about a named one's
// value, or adds it before the template's close, numbered when its key is
// the next number; d_wiki_doc_remove_argument removes it, and its `|`.
/**
 * @brief Sets a template's argument of a key, or adds it before the template's
 *        close.
 *
 * @note The last of the key is set, as MediaWiki reads the last, keeping the
 *       space about a named one's value; an added argument is numbered when its
 *       key is the next number.
 *
 * @param[in,out] _doc       the document.
 * @param[in]     _template  the template's index.
 * @param[in]     _key       the argument's key.
 * @param[in]     _value     its value.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_set_argument(
    struct dj_wiki_doc* _doc,
    size_t              _template,
    const char*         _key,
    const char*         _value
);

/**
 * @brief Removes a template's argument of a key, and its `|`.
 *
 * @param[in,out] _doc       the document.
 * @param[in]     _template  the template's index.
 * @param[in]     _key       the argument's key.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_wiki_doc_remove_argument(
    struct dj_wiki_doc* _doc,
    size_t              _template,
    const char*         _key
);

// 2.7    Saving
//------------------------------------------------------------------------------
/**
 * @brief Writes the page, if the file does not hold it already.
 *
 * @param[in,out] _doc       the document.
 * @param[in]     _path      where; `NULL` for its own path.
 * @param[out]    _problem   receives why it could not be written.
 * @param[in]     _capacity  the size of `_problem`.
 * @return what saving did.
 */
enum dj_wiki_saved
d_wiki_doc_save(
    struct dj_wiki_doc* _doc,
    const char*         _path,
    char*               _problem,
    size_t              _capacity
);


#endif  // DJINTERP_TOOLS_DAWK_EXT_WIKI_DWIKI_DOC_H

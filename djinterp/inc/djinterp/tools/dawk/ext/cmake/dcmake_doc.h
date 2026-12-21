/*******************************************************************************
* djinterp [tools]                                                  dcmake_doc.h
*
* A CMake file held for change.
*   A document is a file's text and its records, read by dcmake. A change is
* made at once: the text is spliced, the result read again, and the change
* kept only if everything outside the splice reads as it did - every
* command before it where it was, its arguments, its block and the command
* it pairs with, every one after it the same but moved by the splice, every
* comment likewise - and the change itself reads back as asked: an argument
* holds the text it was given, a command the name, a command inserted the
* arguments it was written with. A change that would do more is refused, and
* the file left as it was. Every byte a change does not touch is the file's
* own, its line endings and byte-order mark among them; text a change writes
* takes the file's line endings.
*   The changes a file takes: an argument set, inserted or removed; a
* command's name set, or the whole command replaced; commands inserted, and
* a run of them removed. Neither a command's name nor its replacement may
* change the part it takes in a block, and a nested parenthesis is never
* changed alone. Each change takes the layout about it: an argument on a line
* of its own where its neighbour stands on one, a command at the indentation
* of the commands of its block.
*   Indices are into the records as they are now, from 0: a change that adds
* or removes records moves those after it.
*   A document is made from a file, or from a text not yet on disk, and saved
* to its own path or another; saving writes only a file that would change,
* beside its target and renamed over it, and makes the directories it needs.
*
* HOW TO USE
* ----------
*   A file is read into a document, changed, each change kept only if the file
* still reads as dcmake reads it, and saved:
*     struct dj_cmake_doc* d = d_cmake_doc_read(path, problem, cap);
*     d_cmake_doc_set_argument(d, command, argument, "new_value");
*     d_cmake_doc_save(d, path, problem, cap);
*     d_cmake_doc_free(d);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/ext/cmake/dcmake_doc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Documents
         1.  dj_cmake_doc
         2.  dj_cmake_saved
2.  OPERATIONS
    ----------
    1.  Documents
    2.  Changes
    3.  Arguments
    4.  Commands
    5.  Saving
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_CMAKE_DCMAKE_DOC_H
#define DJINTERP_TOOLS_DAWK_EXT_CMAKE_DCMAKE_DOC_H 1

// std
#include <stdbool.h>   // bool
#include <stddef.h>    // size_t
// djinterp
#include "./dcmake.h"  // dj_cmake


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Documents
//------------------------------------------------------------------------------
// 1.1.1
// dj_cmake_doc
//   struct: one file's text, its records, and why the last change failed.
//   Layout is private.
struct dj_cmake_doc;

// 1.1.2
// dj_cmake_saved
//   enum: what saving did.
enum dj_cmake_saved
{
    D_CMAKE_SAVE_FAILED = 0,
    D_CMAKE_SAVE_WRITTEN,
    D_CMAKE_SAVE_UNCHANGED   // the file holds the text already
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Documents
//------------------------------------------------------------------------------
/**
 * @brief Reads a CMake file.
 *
 * @param[in]  _path      the file.
 * @param[out] _problem   receives why it could not be read, CMake's own
 *                        refusals among them, with where.
 * @param[in]  _capacity  the size of `_problem`.
 * @post   The caller frees the document with d_cmake_doc_free.
 * @return the document, or `NULL` when the file cannot be read, does not
 *         read as CMake, or memory runs out.
 */
struct dj_cmake_doc*
d_cmake_doc_read(
    const char* _path,
    char*       _problem,
    size_t      _capacity
);

// d_cmake_doc_make makes a document of a text, to be saved to `_path`; the
// caller frees it with d_cmake_doc_free, and it is `NULL` when the text does
// not read as CMake, `_problem` saying why.
/**
 * @brief Makes a document of a text, to be saved to a path.
 *
 * @param[in]  _path      where it will be saved.
 * @param[in]  _text      the text.
 * @param[in]  _length    the length of `_text`, in bytes.
 * @param[out] _problem   receives why the text does not read as CMake.
 * @param[in]  _capacity  the size of `_problem`.
 * @return the document, for the caller to free with d_cmake_doc_free; NULL when
 *         the text does not read as CMake.
 */
struct dj_cmake_doc*
d_cmake_doc_make(
    const char* _path,
    const char* _text,
    size_t      _length,
    char*       _problem,
    size_t      _capacity
);

/**
 * @brief Releases a document.
 *
 * @param[in,out] _doc  the document; NULL is accepted.
 */
void
d_cmake_doc_free(
    struct dj_cmake_doc* _doc
);

// what a document holds: its records, as of its last change; its path, how
// many changes it has taken, why the last change failed, and its text.
// d_cmake_doc_changed says where the last change kept was: the text before
// it from `start` to `old_end` is the text now from `start` to `new_end`,
// and all else is as it was; false before any change.
/**
 * @brief A document's records, as of its last change.
 *
 * @param[in] _doc  the document.
 * @return the records; NULL for a missing document.
 */
const struct dj_cmake*
d_cmake_doc_records(
    const struct dj_cmake_doc* _doc
);

/**
 * @brief The path a document was read from or made for.
 *
 * @param[in] _doc  the document.
 * @return the path; "" for a missing document.
 */
const char*
d_cmake_doc_path(
    const struct dj_cmake_doc* _doc
);

/**
 * @brief How many changes a document has taken.
 *
 * @param[in] _doc  the document.
 * @return the count; 0 for a missing document.
 */
size_t
d_cmake_doc_changes(
    const struct dj_cmake_doc* _doc
);

/**
 * @brief Where the last change kept was: the text before it from `start` to
 *        `old_end` is the text now from `start` to `new_end`, and all else is
 *        as it was.
 *
 * @param[in]  _doc          the document.
 * @param[out] _out_start    receives where it starts.
 * @param[out] _out_old_end  receives where it ended before.
 * @param[out] _out_new_end  receives where it ends now.
 * @return true when there was one; false before any change.
 */
bool
d_cmake_doc_changed(
    const struct dj_cmake_doc* _doc,
    size_t*                    _out_start,
    size_t*                    _out_old_end,
    size_t*                    _out_new_end
);

/**
 * @brief Why the last change failed.
 *
 * @param[in] _doc  the document.
 * @return the reason; "" when it did not fail.
 */
const char*
d_cmake_doc_problem(
    const struct dj_cmake_doc* _doc
);

/**
 * @brief A document's text, as of its last change.
 *
 * @param[in]  _doc         the document.
 * @param[out] _out_length  receives its length; may be NULL.
 * @return the text; "" for a missing document.
 */
const char*
d_cmake_doc_text(
    const struct dj_cmake_doc* _doc,
    size_t*                    _out_length
);

// 2.2    Changes
//------------------------------------------------------------------------------
/**
 * @brief Replaces bytes of the file, kept only if the file outside them
 *        reads as it did.
 *
 * @param[in,out] _doc     the document.
 * @param[in]     _start   the first byte replaced.
 * @param[in]     _end     past the last; `_start` inserts.
 * @param[in]     _text    what replaces them, its line feeds written as the
 *                         file ends its lines.
 * @param[in]     _length  its length.
 * @return `true` if the change was kept; `false` otherwise, with
 *         d_cmake_doc_problem saying why, and the file as it was.
 */
bool
d_cmake_doc_splice(
    struct dj_cmake_doc* _doc,
    size_t               _start,
    size_t               _end,
    const char*          _text,
    size_t               _length
);

// 2.3    Arguments
//------------------------------------------------------------------------------
// an argument's text is as it is written in the file - quotes, brackets
// and escapes and all - and must read as one argument and nothing else.
//   d_cmake_doc_set_argument     replaces argument `_argument` of a command
//   d_cmake_doc_insert_argument  adds one beside argument `_argument`:
//                                before it, or `_after` it, in its layout;
//                                `_argument` the command's count appends
//                                after the last, or into an empty list
//   d_cmake_doc_remove_argument  removes one, with its line when it stood
//                                alone there, the comment ending that line
//                                with it
// Each is refused for a nested parenthesis, and wherever two arguments would
// run together; each gives `true` if the change was kept, and `false`
// otherwise, d_cmake_doc_problem saying why.
/**
 * @brief Replaces an argument of a command.
 *
 * @note an argument's text is as it is written in the file - quotes, brackets
 *       and escapes and all - and must read as one argument and nothing else.
 *
 * @param[in] _doc       the document.
 * @param[in] _command   the command's index.
 * @param[in] _argument  the argument's index.
 * @param[in] _text      the argument's text.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.  A nested parenthesis is refused, and so is a place where
 *         two arguments would run together.
 */
bool
d_cmake_doc_set_argument(
    struct dj_cmake_doc* _doc,
    size_t               _command,
    size_t               _argument,
    const char*          _text
);

/**
 * @brief Adds an argument beside another, in its layout: before it, or after
 *        it.
 *
 * @note an argument's text is as it is written in the file - quotes, brackets
 *       and escapes and all - and must read as one argument and nothing else.
 *
 * @param[in,out] _doc       the document.
 * @param[in]     _command   the command's index.
 * @param[in]     _argument  the neighbour's index; the command's count appends
 *                           after the last, or into an empty list.
 * @param[in]     _text      the argument's text.
 * @param[in]     _after     whether it goes after the neighbour.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.  A nested parenthesis is refused, and so is a place where
 *         two arguments would run together.
 */
bool
d_cmake_doc_insert_argument(
    struct dj_cmake_doc* _doc,
    size_t               _command,
    size_t               _argument,
    const char*          _text,
    bool                 _after
);

/**
 * @brief Removes an argument, with its line when it stood alone there, the
 *        comment ending that line with it.
 *
 * @param[in] _doc       the document.
 * @param[in] _command   the command's index.
 * @param[in] _argument  the argument's index.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_cmake_doc_remove_argument(
    struct dj_cmake_doc* _doc,
    size_t               _command,
    size_t               _argument
);

// 2.4    Commands
//------------------------------------------------------------------------------
// A command's text is one or more whole commands, as they are written, with
// comments among them if wished.
//   d_cmake_doc_set_name         renames a command, its role in its block
//                                kept
//   d_cmake_doc_set_command      replaces a command with one other, its role
//                                in its block kept
//   d_cmake_doc_insert_commands  writes commands on lines of their own before
//                                command `_before`, and above the comments
//                                that lead into it, or after the last at
//                                `_before` the count; each line indented as
//                                the commands of the block they go in
//   d_cmake_doc_remove_commands  removes commands `_first` to `_last`, each
//                                with its line when it stands alone there,
//                                and the comments among them
// Each gives `true` if the change was kept, and `false` otherwise,
// d_cmake_doc_problem saying why.
/**
 * @brief Renames a command, its role in its block kept.
 *
 * @param[in,out] _doc      the document.
 * @param[in]     _command  the command's index.
 * @param[in]     _name     the name.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_cmake_doc_set_name(
    struct dj_cmake_doc* _doc,
    size_t               _command,
    const char*          _name
);

/**
 * @brief Replaces a command with one other, its role in its block kept.
 *
 * @param[in,out] _doc      the document.
 * @param[in]     _command  the command's index.
 * @param[in]     _text     the command, as it is written.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_cmake_doc_set_command(
    struct dj_cmake_doc* _doc,
    size_t               _command,
    const char*          _text
);

/**
 * @brief Writes commands on lines of their own before another, and above the
 *        comments that lead into it, each line indented as the commands of the
 *        block they go in.
 *
 * @param[in,out] _doc     the document.
 * @param[in]     _before  the command's index; the count writes them after the
 *                         last.
 * @param[in]     _text    the commands, as they are written, with comments
 *                         among them if wished.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_cmake_doc_insert_commands(
    struct dj_cmake_doc* _doc,
    size_t               _before,
    const char*          _text
);

/**
 * @brief Removes commands, each with its line when it stands alone there, and
 *        the comments among them.
 *
 * @param[in,out] _doc    the document.
 * @param[in]     _first  the first's index.
 * @param[in]     _last   the last's.
 * @return true if the change was kept; false otherwise, the document's problem
 *         saying why.
 */
bool
d_cmake_doc_remove_commands(
    struct dj_cmake_doc* _doc,
    size_t               _first,
    size_t               _last
);

// d_cmake_doc_indent writes the indentation a command inserted before
// command `_before` takes - as d_cmake_doc_insert_commands takes it - into
// `_out`, which holds `_capacity` bytes, and gives its length.
/**
 * @brief Writes the indentation a command inserted before another takes, as
 *        d_cmake_doc_insert_commands takes it.
 *
 * @param[in]  _doc       the document.
 * @param[in]  _before    the command's index.
 * @param[out] _out       receives the indentation, terminated.
 * @param[in]  _capacity  the size of `_out`.
 * @return the indentation's length; 0 when it does not fit.
 */
size_t
d_cmake_doc_indent(
    const struct dj_cmake_doc* _doc,
    size_t                     _before,
    char*                      _out,
    size_t                     _capacity
);

// 2.5    Saving
//------------------------------------------------------------------------------
/**
 * @brief Writes the file, if it does not hold the text already.
 *
 * @param[in,out] _doc       the document.
 * @param[in]     _path      where; `NULL` or "" for its own path.
 * @param[out]    _problem   receives why it could not be written.
 * @param[in]     _capacity  the size of `_problem`.
 * @return what saving did.
 */
enum dj_cmake_saved
d_cmake_doc_save(
    struct dj_cmake_doc* _doc,
    const char*          _path,
    char*                _problem,
    size_t               _capacity
);


#endif  // DJINTERP_TOOLS_DAWK_EXT_CMAKE_DCMAKE_DOC_H

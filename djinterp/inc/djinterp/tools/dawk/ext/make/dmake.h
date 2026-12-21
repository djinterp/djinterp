/*******************************************************************************
* djinterp [tools]                                                       dmake.h
*
* Makefiles, read without loss, as each make reads them.
*   Four makes are read - GNU make, POSIX make as pdpmake reads it, BSD make
* (bmake) and Microsoft's NMake - the make chosen for each file: named by
* the caller, or guessed from what the file holds.
*   A file is read into its logical lines, each its physical lines joined
* where its make joins them; then into statements - assignments, `define`
* blocks, rules, the lines of their recipes, conditionals, includes, the
* other directives - each with the places of its parts; and comments. A
* physical line ends in LF or CR LF, the CR no part of it, as all four read
* it; a lone CR is a byte like any other. A line that ends in a backslash
* continues on the next: in GNU make and bmake when the backslashes that end
* it are odd in number, so `\\` ends a line with a backslash; in POSIX make,
* as pdpmake reads it, whatever their number; in NMake unless a caret
* escapes the backslash, `^\`, as Microsoft's documentation says. Every
* record keeps its place in the buffer, so the bytes between two records are
* the file's own and an edit is a splice that leaves the rest as it was.
*   Make reads a file as it evaluates it: a conditional's false branch is
* skipped, a line may be a rule only once its references are expanded, and
* whether a line led by the recipe prefix is a recipe's depends on whether a
* rule is live above it. The reader reads every branch, a line by what it
* holds before expansion, and a recipe's line by the statements above it;
* where make's reading turns on what evaluating gives, dmake_eval decides
* as make does. So the reader refuses only what make refuses whatever the
* file's variables hold: a conditional that does not close or that closes
* nothing, a second `else`, a `define` no `endef` ends - in make's words,
* at the line make names. A `define` in a conditional's branch is read as
* make reads one it evaluates, its `define`s nested; in a branch make skips,
* make nests none, and an `endef` led by the prefix ends one there too.
*   GNU make is read as 4.3 reads it: `:::=` is not an operator there.
*
* HOW TO USE
* ----------
*   A makefile's text is read, as the make chosen for it, into records, which
* borrow the text, and released:
*     enum dj_make_dialect m = d_make_guess(text, length);
*     struct dj_make mk;
*     if (d_make_read(&mk, text, length, m, &problem))
*         // mk's statements, each with its kind and its place
*     d_make_release(&mk);
*
* OPTIONS
* -------
*   The make a file is read as: D_MAKE_GNU, D_MAKE_POSIX, D_MAKE_BSD or
* D_MAKE_NMAKE, named by the caller, by d_make_dialect_of from a name, or
* guessed from the text by d_make_guess.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/ext/make/dmake.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.21
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Constants
         1.  D_MAKE_NONE
    2.  Kinds
         1.  dj_make_dialect
         2.  dj_make_kind
    3.  Records
         1.  dj_make_line
         2.  dj_make_lines
         3.  dj_make_span
         4.  dj_make_statement
         5.  dj_make_comment
         6.  dj_make
         7.  dj_make_problem
2.  OPERATIONS
    ----------
    1.  Dialects
    2.  Lines
    3.  Reading
    4.  Names and references
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_MAKE_DMAKE_H
#define DJINTERP_TOOLS_DAWK_EXT_MAKE_DMAKE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_MAKE_NONE
//   constant: the index of a record that is not there - a comment outside
//   every statement, the branch after a conditional's last.
#define D_MAKE_NONE ((size_t)-1)

// 1.2    Kinds
//------------------------------------------------------------------------------
// 1.2.1
// dj_make_dialect
//   enum: the make a file is read as.
enum dj_make_dialect
{
    D_MAKE_GNU = 0,  // GNU make 4.3
    D_MAKE_POSIX,    // POSIX.1-2024 make, as pdpmake reads it
    D_MAKE_BSD,      // BSD make, as bmake reads it
    D_MAKE_NMAKE     // Microsoft's NMake
};

// 1.2.2
// dj_make_kind
//   enum: what a statement is.
enum dj_make_kind
{
    D_MAKE_ASSIGNMENT = 0,  // name op value, perhaps for targets
    D_MAKE_DEFINE,          // define name [op], its lines, endef
    D_MAKE_RULE,            // targets: prerequisites
    D_MAKE_RECIPE,          // a line of a rule's recipe
    D_MAKE_CONDITIONAL,     // ifeq, else, endif and their kin
    D_MAKE_INCLUDE,         // include and its kin
    D_MAKE_DIRECTIVE,       // the other directives
    D_MAKE_EXPANSION,       // a line only its expansion gives a meaning
    D_MAKE_LOOP             // BSD's .for, its lines, .endfor
};

// 1.3    Records
//------------------------------------------------------------------------------
// every record is a place in the buffer: `start` is its first byte and `end`
// one past its last; `line` is the line it starts on, from 1.

// 1.3.1
// dj_make_line
//   struct: one logical line: from its first byte to the end of its last
//   physical line, that line's ending no part of it, and the continuations
//   between, each a backslash and a line ending, all part of it.  `next` is
//   past the last line ending, where the next line starts; `end_line` is
//   the physical line it ends on.
struct dj_make_line
{
    size_t start;
    size_t end;
    size_t next;
    size_t line;
    size_t end_line;
};

// 1.3.2
// dj_make_lines
//   struct: a file's logical lines, in order.  The text is the caller's,
//   borrowed while the lines are used; the array is the reader's, released
//   with d_make_lines_release.  The last line counts though no newline ends
//   it, and an empty text has none; `crlf` is whether the first line ending
//   is CR LF.
struct dj_make_lines
{
    const char*          text;
    size_t               length;
    enum dj_make_dialect dialect;
    struct dj_make_line* lines;
    size_t               count;
    bool                 crlf;
};

// 1.3.3
// dj_make_span
//   struct: a part of a statement, `start` to `end`.  A part a statement
//   does not have is empty, and stands where it would be written.
struct dj_make_span
{
    size_t start;
    size_t end;
};

// 1.3.4
// dj_make_statement
//   struct: one statement, from its first byte past its last line ending.
//   Its parts, by kind:
//     modifiers  an assignment's, a define's or an undefine's words before
//                its name: override, export, private
//     word       a directive's word, as written: ifeq, -include, define;
//                a recipe line's prefix and the run of `@`, `-`, `+` and
//                blanks after it
//     targets    a rule's targets, or the targets of an assignment made for
//                them; `colon` their separator: `:`, `::`, `&:`, `&::`
//     pattern    a static pattern rule's target pattern
//     name       the variable an assignment, a define or an undefine names
//     separator  an assignment's operator; a define's, when it has one
//     text       an assignment's value, its trailing blanks not part of
//                it, though GNU and POSIX make keep them in the value, as
//                dmake_eval does; a rule's prerequisites, to its `|`; a
//                recipe line's command; a directive's argument, its
//                trailing blanks not part of it; an expansion's line; a
//                loop's values, after its `in`
//     order_only a rule's prerequisites after its `|`
//     recipe     a rule's recipe after its `;`
//     body       a define's or a loop's lines, from the first after its
//                own to the line that closes it; an NMake recipe line's
//                inline files, from the line after it to the last `<<`
//                line
//   A loop's variables are its `name`, and its `in` its `separator`.
//   A conditional's `depth` is the count of conditionals open about it, from
//   0, and `next_branch` the index of the conditional that continues it -
//   the `else` after an `if`, the `endif` after an `else` - D_MAKE_NONE for
//   an `endif`.  `orphan` marks a recipe's line with no rule above it, which
//   make refuses where no rule is live.
struct dj_make_statement
{
    enum dj_make_kind   kind;
    size_t              start;
    size_t              end;
    size_t              line;
    size_t              end_line;
    struct dj_make_span modifiers;
    struct dj_make_span word;
    struct dj_make_span targets;
    struct dj_make_span colon;
    struct dj_make_span pattern;
    struct dj_make_span name;
    struct dj_make_span separator;
    struct dj_make_span text;
    struct dj_make_span order_only;
    struct dj_make_span recipe;
    struct dj_make_span body;
    size_t              depth;
    size_t              next_branch;
    bool                orphan;
};

// 1.3.5
// dj_make_comment
//   struct: one comment, its `#` to the end of its logical line, its
//   continuations among it.  `within` is the statement whose line it ends,
//   or D_MAKE_NONE for a line that holds only the comment.
struct dj_make_comment
{
    size_t start;
    size_t end;
    size_t line;
    size_t within;
};

// 1.3.6
// dj_make
//   struct: one file read.  The text is the caller's, borrowed while the
//   records are used; the arrays are the reader's, in source order, and are
//   released with d_make_release.  When reading fails, `error_line` and
//   `error` say where and why, in make's words, and the records hold what
//   was read before.
struct dj_make
{
    const char*               text;
    size_t                    length;
    enum dj_make_dialect      dialect;
    struct dj_make_lines      lines;
    struct dj_make_statement* statements;
    size_t                    statement_count;
    struct dj_make_comment*   comments;
    size_t                    comment_count;
    size_t                    error_line;
    char                      error[192];
};

// 1.3.7
// dj_make_problem
//   struct: why a file could not be read, or a change made or a file
//   saved: "line L: ..." in its make's words, or the system's.
struct dj_make_problem
{
    char text[256];
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Dialects
//------------------------------------------------------------------------------
// d_make_dialect_name names a make: gnu, posix, bsd, nmake; d_make_dialect_of
// finds a make by that name, giving false for a name that is none.
//   d_make_guess guesses a file's make from the first of its lines, outside
// a recipe, that only one make reads: a directive of BSD's, `.include` or
// `.if` and the rest, gives BSD; one of NMake's, `!include` or `!IF` and
// the rest, NMake; one of GNU's - `define`, `ifeq`, `ifdef` and the rest -
// or a call of one of its functions, `$(call ...`, GNU. A file with none of
// these is GNU's when an assignment by `:=` or a pattern rule suggests it,
// as POSIX mode refuses both, and POSIX's otherwise.
/**
 * @brief A make's name: gnu, posix, bsd or nmake.
 *
 * @param[in] _dialect  the make.
 * @return the name; "" for a value past the makes.
 */
const char*
d_make_dialect_name(
    enum dj_make_dialect _dialect
);

/**
 * @brief The make a name names.
 *
 * @param[in]  _name  the name.
 * @param[out] _out   receives the make.
 * @return true for a make's name; false for a name that is none.
 */
bool
d_make_dialect_of(
    const char*           _name,
    enum dj_make_dialect* _out
);

/**
 * @brief Guesses a file's make from the first of its lines, outside a recipe,
 *        that only one make reads: a directive of BSD's, of NMake's, or of
 *        GNU's, or a call of one of GNU's functions.
 *
 * @note A file with none of these is GNU's when an assignment by `:=` or a
 *       pattern rule suggests it, as POSIX mode refuses both, and POSIX's
 *       otherwise.
 *
 * @param[in] _text    the text.
 * @param[in] _length  the length of `_text`, in bytes.
 * @return the make.
 */
enum dj_make_dialect
d_make_guess(
    const char* _text,
    size_t      _length
);

// 2.2    Lines
//------------------------------------------------------------------------------
/**
 * @brief Reads a file's text into its logical lines.
 *
 * @param[out] _out      receives the lines; release them with
 *                       d_make_lines_release, whether or not reading
 *                       succeeded.
 * @param[in]  _text     the text, borrowed for as long as `_out` is used.
 * @param[in]  _length   its length in bytes.
 * @param[in]  _dialect  the make whose joining of lines is followed.
 * @return `true` if the lines were read; `false` when memory runs out.
 */
bool
d_make_lines_read(
    struct dj_make_lines* _out,
    const char*           _text,
    size_t                _length,
    enum dj_make_dialect  _dialect
);

/**
 * @brief Releases a file's logical lines, leaving the record empty, so a second
 *        release does nothing.
 *
 * @param[in,out] _lines  the lines.
 */
void
d_make_lines_release(
    struct dj_make_lines* _lines
);

// d_make_continues reports whether a physical line, from `_start` to
// `_end`, its ending no part of it, continues on the next in a make.
/**
 * @brief Whether a physical line continues on the next, in a make.
 *
 * @param[in] _text     the text.
 * @param[in] _start    the line's start.
 * @param[in] _end      its end, its line ending no part of it.
 * @param[in] _dialect  the make.
 * @return true when it continues; false otherwise.
 */
bool
d_make_continues(
    const char*          _text,
    size_t               _start,
    size_t               _end,
    enum dj_make_dialect _dialect
);

// 2.3    Reading
//------------------------------------------------------------------------------
/**
 * @brief Reads a makefile's text into records.
 *
 * @note What make refuses of the file whatever its variables hold is
 *       refused, as dmake.h's banner says, at the line make names.
 *
 * @param[out] _out       receives the records; release them with
 *                        d_make_release, whether or not reading succeeded.
 * @param[in]  _text      the text, borrowed for as long as `_out` is used.
 * @param[in]  _length    its length in bytes.
 * @param[in]  _dialect   the make it is read as.
 * @param[out] _problem   receives why reading stopped, as "line L: ...";
 *                        may be `NULL`.
 * @return `true` if the whole text was read; `false` otherwise.
 */
bool
d_make_read(
    struct dj_make*         _out,
    const char*             _text,
    size_t                  _length,
    enum dj_make_dialect    _dialect,
    struct dj_make_problem* _problem
);

/**
 * @brief Releases a file's records, leaving them empty, so a second release
 *        does nothing.
 *
 * @param[in,out] _make  the records.
 */
void
d_make_release(
    struct dj_make* _make
);

// d_make_line_of gives the physical line, from 1, that holds a place.
/**
 * @brief The physical line that holds a place.
 *
 * @param[in] _make  the records.
 * @param[in] _at    the place.
 * @return the line, counted from 1.
 */
size_t
d_make_line_of(
    const struct dj_make* _make,
    size_t                _at
);

// 2.4    Names and references
//------------------------------------------------------------------------------
// d_make_kind_name names a kind: assignment, define, rule, recipe,
// conditional, include, directive, expansion, loop.
//   d_make_reference_end gives the place past a reference that starts with
// the `$` at `_at`, as make finds its end: `$(` and `${` closed by the
// bracket that matches, brackets of the same kind counted and others not,
// or the line's end, `_end`, for one never closed; `$x` and `$$` two bytes.
/**
 * @brief A statement kind's name: assignment, define, rule, recipe,
 *        conditional, include, directive, expansion or loop.
 *
 * @param[in] _kind  the kind.
 * @return the name; "" for a value past the kinds.
 */
const char*
d_make_kind_name(
    enum dj_make_kind _kind
);

/**
 * @brief The place past a reference that starts with a `$`, as make finds its
 *        end: `$(` and `${` closed by the bracket that matches, brackets of the
 *        same kind counted and others not.
 *
 * @param[in] _text  the text.
 * @param[in] _at    the `$`'s place.
 * @param[in] _end   the line's end.
 * @return the place past it; `_end` for one never closed; two past `_at` for
 *         `$x` and `$$`.
 */
size_t
d_make_reference_end(
    const char* _text,
    size_t      _at,
    size_t      _end
);

// d_make_words gives the words of a part, as make splits a list of
// targets or prerequisites: at blanks, a continuation among them, outside
// every reference, so `$(a b)` is one word; up to `_room` words' places go
// to `_out`, which may be `NULL`, and how many there are is returned.
/**
 * @brief The words of a part, as make splits a list of targets or
 *        prerequisites: at blanks, a continuation among them, outside every
 *        reference, so `$(a b)` is one word.
 *
 * @param[in]  _make  the records.
 * @param[in]  _span  the part.
 * @param[out] _out   receives up to `_room` words' places; may be NULL.
 * @param[in]  _room  how many places `_out` holds.
 * @return how many words there are.
 */
size_t
d_make_words(
    const struct dj_make* _make,
    struct dj_make_span   _span,
    struct dj_make_span*  _out,
    size_t                _room
);


#endif  // DJINTERP_TOOLS_DAWK_EXT_MAKE_DMAKE_H

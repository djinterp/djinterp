/*******************************************************************************
* djinterp [tools]                                                        dtoc.h
*
* Tables of contents, held to the headings they list.
*   A header's table of contents is written from its body: each numbered
* heading - a section's box, a subsection's line over its rule of `-`, an
* item's or a fourth level's marker alone on its line, its name on the next -
* is a line of the table, numbered and indented as the style guide's "Table
* of Contents Format" lays it out. This reads both, says where they part, and
* mends what can be mended without a judgement:
*   MENDED. A header with numbered headings and no table gets one, after its
* banner. A heading the table leaves out is added, under its name. A table
* laid out other than the guide's way - its title, its indentation, its
* ordinals, an underline's length, an empty line - is laid out again. An
* entry that covers two or more symbols keeps the others on lines of their
* own beneath it, in the first one's column, as the guide has them; its
* heading may give them all on its one line.
*   SAID, FOR A HAND. A table line that names no heading of the body, a table
* line whose name is not its heading's, a heading with no name line to copy,
* a table line that is no entry, no entry's further name and no underline, and
* a heading numbered out of turn are reported and left: each wants a decision
* the body alone cannot make. Where a table line names its heading and then
* adds a note, as `0.  CONFIGURATION SYSTEM (0.1 to 0.6 in ...)` does, the two
* agree and the note is kept.
*   A file whose headings repeat a number, or whose table holds a line it
* cannot read, is left whole: rewriting it would guess.
*
* HOW TO USE
* ----------
*   dcheck --toc [--fix] PATH...
*     reads each header named, and each one under a directory named, and
*     prints a line for each finding, then a summary; --fix writes the
*     mended tables back. A generated header is left to its generator.
*   d_toc_text does the same for one text, for a caller holding it:
*     struct dj_toc_findings findings = {0};
*     char*                  out      = NULL;
*     size_t                 length   = 0u;
*     d_toc_text(text, size, true, &out, &length, &findings);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Whether a run mends
* what it finds is each call's _fix.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dtoc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FINDINGS
    --------
    1.  Kinds
         1.  dj_toc_kind
    2.  Records
         1.  D_TOC_NUMBER_MAX
         2.  D_TOC_TEXT_MAX
         3.  dj_toc_finding
         4.  dj_toc_findings
2.  OPERATIONS
    ----------
    1.  One text
    2.  Paths
    3.  Findings
*/

#ifndef DJINTERP_TOOLS_DAWK_DTOC_H
#define DJINTERP_TOOLS_DAWK_DTOC_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // FILE


//==============================================================================
// 1.  FINDINGS
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_toc_kind
//   enum: what a finding says; the first three are mended under _fix, the rest
// are said and left.
enum dj_toc_kind
{
    D_TOC_NO_TABLE = 0,  // numbered headings, and no table
    D_TOC_MISSING,       // a heading the table leaves out
    D_TOC_LAYOUT,        // the table laid out other than the guide's way
    D_TOC_ORPHAN,        // a table line naming no heading of the body
    D_TOC_NAME,          // a table line whose name is not its heading's
    D_TOC_UNNAMED,       // a heading with no name line to copy
    D_TOC_UNREAD,        // a table line that is no entry, name or underline
    D_TOC_NUMBERING,     // a heading numbered out of turn, or twice
    D_TOC_KIND_COUNT     // how many kinds there are
};

// 1.2    Records
//------------------------------------------------------------------------------
// 1.2.1
// D_TOC_NUMBER_MAX
//   constant: the room for a heading's number, `12.3.45.6` and its end.
#define D_TOC_NUMBER_MAX 32

// 1.2.2
// D_TOC_TEXT_MAX
//   constant: the room for a finding's name, cut to fit, and its end.
#define D_TOC_TEXT_MAX   96

// 1.2.3
// dj_toc_finding
//   struct: one finding: its kind, the line of the file it concerns, counted
// from 1, the heading's number and name, and whether it was mended.
struct dj_toc_finding
{
    enum dj_toc_kind kind;
    size_t           line;
    char             number[D_TOC_NUMBER_MAX];
    char             text[D_TOC_TEXT_MAX];
    bool             mended;
};

// 1.2.4
// dj_toc_findings
//   struct: a text's findings, in the order they were found.
struct dj_toc_findings
{
    struct dj_toc_finding* items;
    size_t                 count;
    size_t                 capacity;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    One text
//------------------------------------------------------------------------------
/**
 * @brief Reads one header's text, finds where its table of contents and its
 *        headings part, and, under `_fix`, mends what can be mended.
 *
 * @note The text's line ends are kept, `\n` or `\r\n`, and so is every line
 *       outside the table: only the table is written again, or added.
 *
 * @param[in]     _text        the header's bytes.
 * @param[in]     _length      how many.
 * @param[in]     _fix         whether to mend what can be mended.
 * @param[out]    _out         receives the mended text, allocated, for the
 *                             caller to free; `NULL` when nothing was mended.
 * @param[out]    _length_out  receives its length; 0 when `_out` is `NULL`.
 * @param[in,out] _findings    receives each finding, appended.
 * @pre    `_findings` is zeroed, or holds a run's earlier findings.
 * @return `true`; `false` only when an argument is `NULL` or memory runs
 *         out, when `_out` is left `NULL`.
 */
bool
d_toc_text(
    const char*             _text,
    size_t                  _length,
    bool                    _fix,
    char**                  _out,
    size_t*                 _length_out,
    struct dj_toc_findings* _findings
);

// 2.2    Paths
//------------------------------------------------------------------------------
/**
 * @brief Reads each header named, and each one under each directory named,
 *        and says what it finds; under `_fix`, writes each mended table back.
 *
 * @param[in] _paths   the paths, files or directories.
 * @param[in] _count   how many.
 * @param[in] _fix     whether to mend what can be mended.
 * @param[in] _out     where the findings and the summary go.
 * @param[in] _report  where a failure to read or write is said.
 * @return 0 when no finding is left; 1 when one is; 2 when a file could not
 *         be read or written, or memory ran out.
 */
int
d_toc_paths(
    char* const* _paths,
    size_t       _count,
    bool         _fix,
    FILE*        _out,
    FILE*        _report
);

// 2.3    Findings
//------------------------------------------------------------------------------
/**
 * @brief The word a kind is printed as: `no-table`, `missing`, `layout`,
 *        `orphan`, `name`, `unnamed`, `unread` or `numbering`.
 *
 * @param[in] _kind  the kind.
 * @return the word, a static string; `?` for a value out of range.
 */
const char*
d_toc_kind_name(
    enum dj_toc_kind _kind
);

/**
 * @brief Releases a list of findings.
 *
 * @param[in,out] _findings  the list; left empty, ready to use again.
 */
void
d_toc_findings_free(
    struct dj_toc_findings* _findings
);


#endif  // DJINTERP_TOOLS_DAWK_DTOC_H

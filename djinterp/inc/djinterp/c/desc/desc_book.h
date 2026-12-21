/*******************************************************************************
* djinterp [desc]                                                    desc_book.h
*
*   A workbook's tabs, read and written as text cells (DS40 A): the review
* Sheet the word form's batch run reads its answers from and writes its rows
* back to (DS34 A). A workbook is an .xlsx file: a zip archive of XML parts,
* read and written through djinterp's archive module (util/archive), its
* parts DEFLATE'd through the compress module. A tab is a worksheet part: its
* rows and their cells, each read as its text - a shared string, an inline
* string, or the cached value of a number, a boolean or a formula.
*   Writing changes only what is set: a cell set is written as a shared
* string where the workbook has a shared-strings part (appended to it, its
* existing strings kept at their indexes) and as an inline string where it
* has none, keeping the cell's style; a row with a cell set is written again,
* without its `spans` hint; every other row, every other part of the
* worksheet and every other part of the file is written as it was read. A tab
* added (DS42 B) is a worksheet part of its own, with the line, relationship
* and content type that name it.
*
* HOW TO USE
* ----------
*   Open the file's bytes, open its tabs by name, read and set cells, save:
*     struct dj_desc_book* book = d_desc_book_open(bytes, size, why, cap);
*     struct dj_desc_tab*  tab  = d_desc_book_tab(book, "Verbs", why, cap);
*     const char*          text = d_desc_tab_cell(tab, 1u, 2u);
*     d_desc_tab_set(tab, 1u, 3u, "settled");
*     d_desc_book_save(book, &out, &out_size, why, cap);
*     d_desc_book_free(book);
*   Rows and columns count from 0: row 0 is the worksheet's row 1, column 0
* its column A.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A tab is named as the
* workbook names it.
*
* CONFIGURATION
* -------------
*   The parts are DEFLATE'd: a build without the compress module's DEFLATE
* (D_CFG_COMPRESS_CODEC_DEFLATE, zlib) opens only a stored file, and says so.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_book.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE WORKBOOK
    ------------
    1.  Opening, saving and freeing
2.  ITS TABS
    --------
    1.  Opening and adding a tab
    2.  Reading
    3.  Writing
*/

#ifndef DJINTERP_C_DESC_BOOK_H
#define DJINTERP_C_DESC_BOOK_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root


D_EXTERN_C_BEGIN

// dj_desc_book
//   struct: a workbook: its file's parts, its shared strings, and the tabs
// opened; only desc_book.c reads it.
struct dj_desc_book;

// dj_desc_tab
//   struct: a tab of a workbook: its rows and their cells; the workbook owns
// it.
struct dj_desc_tab;


//==============================================================================
// 1.  THE WORKBOOK
//==============================================================================

// 1.1    Opening, saving and freeing
//------------------------------------------------------------------------------
/**
 * @brief Opens a workbook from an .xlsx file's bytes.
 *
 * @param[in]  _xlsx          the file's bytes; copied, so they may go.
 * @param[in]  _size          how many.
 * @param[out] _why           why it could not be opened; may be NULL.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return the workbook; NULL for bytes that are not a zip archive this build
 *         reads, a file with no workbook part or shared strings that do not
 *         read, or no memory.
 */
struct dj_desc_book*
d_desc_book_open(
    const void* _xlsx,
    size_t      _size,
    char*       _why,
    size_t      _why_capacity
);

/**
 * @brief Writes the workbook as an .xlsx file: every part as it was read, but
 *        the worksheets of the tabs with cells set and the shared strings
 *        those cells added to.
 *
 * @param[in]  _book          the workbook.
 * @param[out] _out           the file's bytes, which the caller frees with
 *                            free().
 * @param[out] _out_size      how many.
 * @param[out] _why           why it could not be written; may be NULL.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return 0 when written; -1 for no workbook, no memory, or an archive that
 *         could not be written.
 */
int
d_desc_book_save(
    const struct dj_desc_book* _book,
    void**                     _out,
    size_t*                    _out_size,
    char*                      _why,
    size_t                     _why_capacity
);

/**
 * @brief Frees a workbook and its tabs.
 *
 * @param[in] _book  the workbook; NULL does nothing.
 */
void
d_desc_book_free(
    struct dj_desc_book* _book
);


//==============================================================================
// 2.  ITS TABS
//==============================================================================

// 2.1    Opening and adding a tab
//------------------------------------------------------------------------------
/**
 * @brief Opens a tab by its name, or gives it again where it is open.
 *
 * @param[in,out] _book          the workbook.
 * @param[in]     _name          the tab's name, as the workbook names it.
 * @param[out]    _why           why it could not be opened; may be NULL.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return the tab, which the workbook owns; NULL for no tab of that name, a
 *         worksheet that does not read, or no memory.
 */
struct dj_desc_tab*
d_desc_book_tab(
    struct dj_desc_book* _book,
    const char*          _name,
    char*                _why,
    size_t               _why_capacity
);

/**
 * @brief Adds a tab to the workbook, empty, after its others (DS42 B): a
 *        worksheet part, its <sheet> in the workbook part, its relationship
 *        and its content type, each as the workbook writes those it has; or
 *        gives the tab where the workbook has one of that name.
 *
 * @param[in,out] _book          the workbook.
 * @param[in]     _name          the tab's name: 1 to 31 characters, none of
 *                               []:*?/\, no apostrophe first or last, not
 *                               "History", and no tab's name in another case.
 * @param[out]    _why           why it could not be added; may be NULL.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return the tab, which the workbook owns; NULL for a name Excel would not
 *         take, a package with no relationships or content types to add to,
 *         or no memory, after which the workbook is to be freed unsaved.
 */
struct dj_desc_tab*
d_desc_book_add_tab(
    struct dj_desc_book* _book,
    const char*          _name,
    char*                _why,
    size_t               _why_capacity
);

// 2.2    Reading
//------------------------------------------------------------------------------
/**
 * @brief How many rows the tab has: one past its last row with a cell.
 *
 * @param[in] _tab  the tab.
 * @return the count; 0 for no tab.
 */
size_t
d_desc_tab_rows(
    const struct dj_desc_tab* _tab
);

/**
 * @brief How many columns the tab has: one past its last column with a cell.
 *
 * @param[in] _tab  the tab.
 * @return the count; 0 for no tab.
 */
size_t
d_desc_tab_columns(
    const struct dj_desc_tab* _tab
);

/**
 * @brief A cell's text.
 *
 * @param[in] _tab     the tab.
 * @param[in] _row     its row, from 0.
 * @param[in] _column  its column, from 0.
 * @return the text, valid until the cell is set or the workbook freed; "" for
 *         a cell with none, or no cell.
 */
const char*
d_desc_tab_cell(
    const struct dj_desc_tab* _tab,
    size_t                    _row,
    size_t                    _column
);

/**
 * @brief The column whose cell in row 0 is a heading.
 *
 * @param[in] _tab      the tab.
 * @param[in] _heading  the heading, compared byte for byte.
 * @return the column, from 0; (size_t)-1 for none.
 */
size_t
d_desc_tab_column(
    const struct dj_desc_tab* _tab,
    const char*               _heading
);

// 2.3    Writing
//------------------------------------------------------------------------------
/**
 * @brief Sets a cell's text, making the cell and its row where there are
 *        none; an empty text leaves the cell its style and no value.
 *
 * @param[in,out] _tab     the tab.
 * @param[in]     _row     its row, from 0; below 1048576.
 * @param[in]     _column  its column, from 0; below 16384.
 * @param[in]     _text    the text, UTF-8.
 * @return 0 when set; -1 for no tab or text, a row or column past the
 *         worksheet's, or no memory.
 */
int
d_desc_tab_set(
    struct dj_desc_tab* _tab,
    size_t              _row,
    size_t              _column,
    const char*         _text
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_BOOK_H

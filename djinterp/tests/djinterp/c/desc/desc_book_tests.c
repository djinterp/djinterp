/*******************************************************************************
* djinterp [desc]                                              desc_book_tests.c
*
*   The workbook's tabs of desc_book.h (DS40 A), on three packages written
* here as the tools write them, each zipped by the archive module: as
* LibreOffice Calc writes one (shared strings, relative targets, styled
* cells), as openpyxl writes one (inline strings, targets from the package's
* root, a number and a formula with no cached value, no shared strings), and
* as Excel writes one (rich and phonetic runs, entities and _xHHHH_ escapes,
* spans and x14ac attributes, cells with no reference). Each is opened, read,
* written to - a cell replaced, a cell added to a row, a row added - saved,
* and opened again: what was set reads back, what was not reads as it did,
* every part not written is the same bytes, and the shared strings' counts
* are right. A worksheet with no rows, a tab added (DS42 B), to the Excel
* package and to the openpyxl one, whose sheets each declare the
* relationships' namespace (DS102 A), a count past what a long holds, a
* damaged package, and what the unit refuses, after.
*   Built and run by the djinterp program's leaf, which links the archive
* and compress modules and zlib.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/desc_book_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.26
*******************************************************************************/

// std
#include <limits.h>   // LONG_MAX
#include <stdbool.h>  // bool, true
#include <stddef.h>   // NULL, size_t
#include <stdio.h>    // snprintf
#include <stdlib.h>   // free, malloc
#include <string.h>   // memcpy, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_book.h"  // under test
#include "../../../../inc/djinterp/c/util/archive/archive_common.h"  // zip
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"      // DTest


//==============================================================================
// 1.  THE PACKAGES
//==============================================================================

// dj_tests_desc_book_part
//   struct: a part of a package: its name and its text.
struct dj_tests_desc_book_part
{
    const char* name;
    const char* text;
};

// D_TESTS_DESC_BOOK_RELS
//   constant: the package's relationships, to xl/workbook.xml.
#define D_TESTS_DESC_BOOK_RELS                                                 \
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Relationships xmlns=\""     \
    "http://schemas.openxmlformats.org/package/2006/relationships\">"         \
    "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/"     \
    "officeDocument/2006/relationships/officeDocument\" Target=\"xl/"         \
    "workbook.xml\"/></Relationships>"

// D_TESTS_DESC_BOOK_WORKBOOK
//   macro: a workbook part naming two sheets, Words and Verbs, by their
// relationships' ids.
// A macro, so that the part is one string literal.
#define D_TESTS_DESC_BOOK_WORKBOOK(_words, _verbs)                             \
    "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"         \
    "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"      \
    "2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/"               \
    "officeDocument/2006/relationships\"><sheets>"                           \
    "<sheet name=\"Words\" sheetId=\"1\" r:id=\"" _words "\"/>"              \
    "<sheet name=\"Verbs &amp; more\" sheetId=\"2\" r:id=\"" _verbs "\"/>"   \
    "</sheets></workbook>"

// D_TESTS_DESC_BOOK_WORKBOOK_OPENPYXL
//   macro: the same workbook part as openpyxl writes it, each sheet
// declaring the relationships' namespace for itself, and the root not.
// A macro, so that the part is one string literal.
#define D_TESTS_DESC_BOOK_WORKBOOK_OPENPYXL(_words, _verbs)                    \
    "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"      \
    "2006/main\"><sheets><sheet xmlns:r=\"http://schemas.openxmlformats."     \
    "org/officeDocument/2006/relationships\" name=\"Words\" sheetId=\"1\" "  \
    "state=\"visible\" r:id=\"" _words "\"/><sheet xmlns:r=\"http://"         \
    "schemas.openxmlformats.org/officeDocument/2006/relationships\" name=\""  \
    "Verbs &amp; more\" sheetId=\"2\" state=\"visible\" r:id=\"" _verbs     \
    "\"/></sheets></workbook>"

// dj_internal_tests_desc_book_calc
//   constant: a package as LibreOffice Calc writes one: shared strings,
// targets relative to xl/, a style on each cell, and a part never written.
static const struct dj_tests_desc_book_part dj_internal_tests_desc_book_calc[] =
{
    { "xl/_rels/workbook.xml.rels",
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Relationships xmlns=\""
      "http://schemas.openxmlformats.org/package/2006/relationships\">"
      "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/"
      "officeDocument/2006/relationships/worksheet\" Target=\"worksheets/"
      "sheet2.xml\"/><Relationship Id=\"rId1\" Type=\"http://schemas."
      "openxmlformats.org/officeDocument/2006/relationships/worksheet\" "
      "Target=\"worksheets/sheet1.xml\"/><Relationship Id=\"rId4\" Type=\""
      "http://schemas.openxmlformats.org/officeDocument/2006/relationships/"
      "sharedStrings\" Target=\"sharedStrings.xml\"/></Relationships>" },
    { "xl/workbook.xml",
      D_TESTS_DESC_BOOK_WORKBOOK("rId1",
                                 "rId2") },
    { "xl/worksheets/sheet1.xml",
      "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"
      "2006/main\"><dimension ref=\"A1:A1\"/><sheetData><row r=\"1\">"
      "<c r=\"A1\" s=\"0\" t=\"s\"><v>0</v></c></row></sheetData>"
      "</worksheet>" },
    { "xl/worksheets/sheet2.xml",
      "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"
      "2006/main\"><dimension ref=\"A1:C3\"/><cols><col min=\"1\" max=\"1\""
      " width=\"5.05\"/></cols><sheetData><row r=\"1\" customFormat=\""
      "false\" ht=\"12.8\"><c r=\"A1\" s=\"0\" t=\"s\"><v>1</v></c>"
      "<c r=\"B1\" s=\"0\" t=\"s\"><v>2</v></c><c r=\"C1\" s=\"0\" t=\"s\">"
      "<v>3</v></c></row><row r=\"2\" ht=\"12.8\"><c r=\"A2\" s=\"0\" t=\"s\""
      "><v>4</v></c><c r=\"B2\" s=\"0\" t=\"s\"><v>5</v></c><c r=\"C2\" "
      "s=\"2\" t=\"s\"><v>6</v></c></row><row r=\"3\" ht=\"12.8\"><c r=\"A3"
      "\" s=\"0\" t=\"s\"><v>7</v></c><c r=\"B3\" s=\"0\" t=\"s\"><v>8</v>"
      "</c></row></sheetData><pageMargins left=\"0.7875\"/></worksheet>" },
    { "xl/sharedStrings.xml",
      "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n<sst "
      "xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
      "count=\"9\" uniqueCount=\"9\"><si><t xml:space=\"preserve\">Word</t>"
      "</si><si><t xml:space=\"preserve\">verb</t></si><si><t xml:space=\""
      "preserve\">gloss</t></si><si><t xml:space=\"preserve\">call</t></si>"
      "<si><t xml:space=\"preserve\">draw</t></si><si><t xml:space=\""
      "preserve\">make a picture of</t></si><si><t xml:space=\"preserve\">"
      "Change</t></si><si><t xml:space=\"preserve\">lift</t></si><si><t "
      "xml:space=\"preserve\">make go up</t></si></sst>" },
    { "_rels/.rels",
      D_TESTS_DESC_BOOK_RELS },
    { "docProps/app.xml",
      "<Properties><Application>LibreOffice</Application></Properties>" }
};

// dj_internal_tests_desc_book_openpyxl
//   constant: a package as openpyxl writes one: inline strings, targets from
// the package's root, a number, and a formula with no cached value; no
// shared strings; each sheet declaring the relationships' namespace.
static const struct dj_tests_desc_book_part
dj_internal_tests_desc_book_openpyxl[] =
{
    { "xl/worksheets/sheet1.xml",
      "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"
      "2006/main\"><sheetData><row r=\"1\"><c r=\"A1\" t=\"inlineStr\"><is>"
      "<t>note</t></is></c></row></sheetData></worksheet>" },
    { "xl/worksheets/sheet2.xml",
      "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"
      "2006/main\"><dimension ref=\"A1:G3\"/><sheetData><row r=\"1\"><c r=\""
      "A1\" t=\"inlineStr\"><is><t>verb</t></is></c><c r=\"B1\" t=\""
      "inlineStr\"><is><t>gloss</t></is></c><c r=\"C1\" t=\"inlineStr\"><is>"
      "<t>call</t></is></c></row><row r=\"2\"><c r=\"A2\" t=\"inlineStr\">"
      "<is><t>draw</t></is></c><c r=\"B2\" t=\"inlineStr\"><is><t>make a "
      "picture of</t></is></c><c r=\"C2\" t=\"inlineStr\"><is><t>Change</t>"
      "</is></c><c r=\"F2\" t=\"n\"><v>42</v></c></row><row r=\"3\"><c r=\""
      "A3\" t=\"inlineStr\"><is><t>lift</t></is></c><c r=\"G3\"><f>1+2</f>"
      "<v></v></c></row></sheetData></worksheet>" },
    { "xl/workbook.xml",
      D_TESTS_DESC_BOOK_WORKBOOK_OPENPYXL("rId1",
                                          "rId2") },
    { "xl/_rels/workbook.xml.rels",
      "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/"
      "2006/relationships\"><Relationship Type=\"http://schemas."
      "openxmlformats.org/officeDocument/2006/relationships/worksheet\" "
      "Target=\"/xl/worksheets/sheet1.xml\" Id=\"rId1\"/><Relationship "
      "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/"
      "relationships/worksheet\" Target=\"/xl/worksheets/sheet2.xml\" Id=\""
      "rId2\"/></Relationships>" },
    { "[Content_Types].xml",
      "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/"
      "content-types\"><Default Extension=\"xml\" ContentType=\""
      "application/xml\"/><Override PartName=\"/xl/worksheets/sheet1.xml\" "
      "ContentType=\"application/vnd.openxmlformats-officedocument."
      "spreadsheetml.worksheet+xml\"/></Types>" },
    { "_rels/.rels",
      D_TESTS_DESC_BOOK_RELS }
};

// dj_internal_tests_desc_book_excel
//   constant: a package as Excel writes one: shared strings with a rich run
// and a phonetic run, entities and an _xHHHH_ escape; rows with spans and
// x14ac attributes; a styled cell; and a row whose cells have no reference.
static const struct dj_tests_desc_book_part
dj_internal_tests_desc_book_excel[] =
{
    { "[Content_Types].xml",
      "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/"
      "content-types\"/>" },
    { "_rels/.rels",
      D_TESTS_DESC_BOOK_RELS },
    { "xl/workbook.xml",
      D_TESTS_DESC_BOOK_WORKBOOK("rId3",
                                 "rId1") },
    { "xl/_rels/workbook.xml.rels",
      "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n"
      "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/"
      "2006/relationships\"><Relationship Id=\"rId3\" Type=\"http://"
      "schemas.openxmlformats.org/officeDocument/2006/relationships/"
      "worksheet\" Target=\"worksheets/sheet1.xml\"/><Relationship Id=\""
      "rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/"
      "relationships/worksheet\" Target=\"worksheets/../worksheets/"
      "sheet2.xml\"/><Relationship Id=\"rId5\" Type=\"http://schemas."
      "openxmlformats.org/officeDocument/2006/relationships/sharedStrings\" "
      "Target=\"sharedStrings.xml\"/></Relationships>" },
    { "xl/worksheets/sheet1.xml",
      "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"
      "2006/main\"><sheetData/></worksheet>" },
    { "xl/worksheets/sheet2.xml",
      "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/"
      "2006/main\" xmlns:mc=\"http://schemas.openxmlformats.org/markup-"
      "compatibility/2006\" xmlns:x14ac=\"http://schemas.microsoft.com/"
      "office/spreadsheetml/2009/9/ac\" mc:Ignorable=\"x14ac\"><dimension "
      "ref=\"A1:C2\"/><sheetData><row r=\"1\" spans=\"1:3\" x14ac:"
      "dyDescent=\"0.25\"><c r=\"A1\" s=\"1\" t=\"s\"><v>0</v></c><c r=\"B1"
      "\" s=\"1\" t=\"s\"><v>1</v></c><c r=\"C1\" s=\"1\" t=\"s\"><v>2</v>"
      "</c></row><row r=\"2\" spans=\"1:3\" x14ac:dyDescent=\"0.25\"><c t=\""
      "s\"><v>3</v></c><c t=\"s\"><v>4</v></c><c s=\"3\" t=\"b\"><v>1</v>"
      "</c></row></sheetData></worksheet>" },
    { "xl/sharedStrings.xml",
      "<sst xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/"
      "main\" count=\"5\" uniqueCount=\"5\"><si><t>verb</t></si><si><r><rPr>"
      "<b/></rPr><t>gl</t></r><r><t xml:space=\"preserve\">oss</t></r></si>"
      "<si><t>call</t><rPh sb=\"0\" eb=\"1\"><t>KORU</t></rPh></si><si><t>"
      "push &amp; pull</t></si><si><t>a_x000D_b &#x41;&#66;</t></si></sst>" }
};

// D_TESTS_DESC_BOOK_COUNT
//   macro: how many parts a package has.
// A macro, so that it counts the parts of any array.
#define D_TESTS_DESC_BOOK_COUNT(_parts) (sizeof(_parts) / sizeof((_parts)[0]))


//==============================================================================
// 2.  ZIPPING AND READING PARTS
//==============================================================================

/**
 * @brief Zips a package's parts, in their order.
 *
 * @param[in]  _parts  the parts.
 * @param[in]  _count  how many.
 * @param[out] _size   the archive's size.
 * @return the archive, malloc'd; NULL where it could not be made.
 */
static
void*
d_internal_tests_desc_book_zip(
    const struct dj_tests_desc_book_part* _parts,
    size_t                                _count,
    size_t*                               _size
)
{
    struct dj_archive_entry entries[8] = { 0 };

    // each file, an entry
    for (size_t i = 0u; i < _count; ++i)
    {
        const struct dj_archive_entry entry = D_ARCHIVE_ENTRY_INIT;

        entries[i]           = entry;
        entries[i].name      = d_pack_text_from_cstr(_parts[i].name);
        entries[i].data.data = _parts[i].text;
        entries[i].data.size = strlen(_parts[i].text);
    }

    *_size = 0u;
    (void)d_archive_create(D_FORMAT_ID_ZIP,
                           entries,
                           _count,
                           NULL,
                           NULL,
                           0u,
                           _size);
    void* out = malloc(*_size);

    // no memory, or an archive not made
    if ( (out != NULL) &&
         (d_archive_create(D_FORMAT_ID_ZIP,
                           entries,
                           _count,
                           NULL,
                           out,
                           *_size,
                           _size) != D_PACK_STATUS_OK) )
    {
        free(out);
        out = NULL;
    }

    return out;
}

/**
 * @brief A part of an archive, as text.
 *
 * @param[in] _zip   the archive.
 * @param[in] _size  its size.
 * @param[in] _name  the part's name.
 * @return the text, malloc'd and ended; NULL for no such part.
 */
static
char*
d_internal_tests_desc_book_read(
    const void* _zip,
    size_t      _size,
    const char* _name
)
{
    size_t size = 0u;

    (void)d_archive_extract_entry(D_FORMAT_ID_ZIP,
                                  _zip,
                                  _size,
                                  d_pack_text_from_cstr(_name),
                                  NULL,
                                  NULL,
                                  0u,
                                  &size);
    char* text = (char*)malloc(size + 1u);

    // a file not in the archive
    if ( (text != NULL) &&
         (d_archive_extract_entry(D_FORMAT_ID_ZIP,
                                  _zip,
                                  _size,
                                  d_pack_text_from_cstr(_name),
                                  NULL,
                                  text,
                                  size,
                                  &size) != D_PACK_STATUS_OK) )
    {
        free(text);

        return NULL;
    }

    // the text ended
    if (text != NULL)
    {
        text[size] = '\0';
    }

    return text;
}

/**
 * @brief Whether a part of an archive is a text, byte for byte.
 *
 * @param[in] _zip   the archive.
 * @param[in] _size  its size.
 * @param[in] _name  the part's name.
 * @param[in] _text  the text.
 * @return true when it is.
 */
static
bool
d_internal_tests_desc_book_same(
    const void* _zip,
    size_t      _size,
    const char* _name,
    const char* _text
)
{
    char* const read = d_internal_tests_desc_book_read(_zip,
                                                       _size,
                                                       _name);
    const bool  same = ( (read != NULL) &&
                         (strcmp(read,
                                 _text) == 0) );

    free(read);

    return same;
}

/**
 * @brief A text without its last byte.
 *
 * @param[in] _text  the text, of a byte at least.
 * @return the copy, malloc'd; NULL for no memory.
 */
static
char*
d_internal_tests_desc_book_cut(
    const char* _text
)
{
    const size_t length = strlen(_text) - 1u;
    char* const  cut    = (char*)malloc(length + 1u);

    // the copy, ended
    if (cut != NULL)
    {
        memcpy(cut,
               _text,
               length);
        cut[length] = '\0';
    }

    return cut;
}

/**
 * @brief Opens a package's workbook, saves it after `_set` sets cells, and
 *        opens the result.
 *
 * @param[in]  _parts  the package.
 * @param[in]  _count  its parts.
 * @param[in]  _set    sets cells of the workbook; may be NULL.
 * @param[out] _zip    the saved archive, malloc'd.
 * @param[out] _size   its size.
 * @return the saved workbook, opened; NULL where any step failed.
 */
static
struct dj_desc_book*
d_internal_tests_desc_book_round(
    const struct dj_tests_desc_book_part* _parts,
    size_t                                _count,
    bool                                (*_set)(struct dj_desc_book*),
    void**                                _zip,
    size_t*                               _size
)
{
    size_t               size = 0u;
    void* const          zip  = d_internal_tests_desc_book_zip(_parts,
                                                               _count,
                                                               &size);
    struct dj_desc_book* book = (zip != NULL)
                                    ? d_desc_book_open(zip,
                                                       size,
                                                       NULL,
                                                       0u)
                                    : NULL;
    bool                 held = ( (book != NULL) &&
                                  ( (_set == NULL) ||
                                    (_set(book)) ) );

    *_zip  = NULL;
    *_size = 0u;
    held   = ( (held) &&
               (d_desc_book_save(book,
                                 _zip,
                                 _size,
                                 NULL,
                                 0u) == 0) );
    free(zip);
    d_desc_book_free(book);

    return (held)
               ? d_desc_book_open(*_zip,
                                  *_size,
                                  NULL,
                                  0u)
               : NULL;
}


//==============================================================================
// 3.  THE TESTS
//==============================================================================

// D_TESTS_DESC_BOOK_VERBS
//   constant: the second tab's name, as the workbook escapes it.
#define D_TESTS_DESC_BOOK_VERBS "Verbs & more"

/**
 * @brief Sets the Calc package's cells: two replaced, one added to a row,
 *        one in a new row.
 *
 * @param[in,out] _book  the workbook.
 * @return true when each was set.
 */
static
bool
d_internal_tests_desc_book_calc_set(
    struct dj_desc_book* _book
)
{
    struct dj_desc_tab* const tab = d_desc_book_tab(_book,
                                                    D_TESTS_DESC_BOOK_VERBS,
                                                    NULL,
                                                    0u);

    return ( (tab != NULL)                               &&
             (d_desc_tab_set(tab,
                             1u,
                             1u,
                             "make a drawing of") == 0)  &&
             (d_desc_tab_set(tab,
                             1u,
                             2u,
                             "Change") == 0)             &&
             (d_desc_tab_set(tab,
                             2u,
                             2u,
                             "Keep") == 0)               &&
             (d_desc_tab_set(tab,
                             4u,
                             1u,
                             "made") == 0) );
}

/*
d_tests_desc_book_calc
  A package as LibreOffice Calc writes one.
  Tests the following:
  - its tabs, read as written
  - cells set and saved: what was set reads back, the rest as it was
  - the parts not written, the same bytes
  - the shared strings' counts, and a cell's style kept
*/
static
bool
d_tests_desc_book_calc(void)
{
    void*                      zip   = NULL;
    size_t                     size  = 0u;
    struct dj_desc_book* const book  = d_internal_tests_desc_book_round(
        dj_internal_tests_desc_book_calc,
        D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_calc),
        d_internal_tests_desc_book_calc_set,
        &zip,
        &size);
    struct dj_desc_tab* const  verbs = d_desc_book_tab(book,
                                                       D_TESTS_DESC_BOOK_VERBS,
                                                       NULL,
                                                       0u);
    struct dj_desc_tab* const  words = d_desc_book_tab(book,
                                                       "Words",
                                                       NULL,
                                                       0u);
    char* const                sheet =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/worksheets/sheet2.xml");
    char* const                sst   =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/sharedStrings.xml");
    bool                       held  = true;

    held = D_TEST_EXPECT( (verbs != NULL) &&
                          (words != NULL) ) && held;
    held = D_TEST_EXPECT( (d_desc_tab_rows(verbs) == 5u) &&
                          (d_desc_tab_columns(verbs) == 3u) ) && held;
    held = D_TEST_EXPECT(d_desc_tab_column(verbs,
                                           "call") == 2u) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               1u,
                                                               1u)),
                              d_test_text_cstr("make a drawing of")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               2u,
                                                               2u)),
                              d_test_text_cstr("Keep")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               4u,
                                                               1u)),
                              d_test_text_cstr("made")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               2u,
                                                               1u)),
                              d_test_text_cstr("make go up")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(words,
                                                               0u,
                                                               0u)),
                              d_test_text_cstr("Word")) && held;

    // the parts not written, the same bytes
    for (size_t i = 0u;
         i < D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_calc);
         ++i)
    {
        const char* const name = dj_internal_tests_desc_book_calc[i].name;

        // every part but the sheet and the strings, unchanged
        if ( (strcmp(name,
                     "xl/worksheets/sheet2.xml") != 0) &&
             (strcmp(name,
                     "xl/sharedStrings.xml") != 0) )
        {
            held = D_TEST_EXPECT(d_internal_tests_desc_book_same(
                zip,
                size,
                name,
                dj_internal_tests_desc_book_calc[i].text)) && held;
        }
    }

    // two references more, three strings more; the style and row kept
    held = D_TEST_EXPECT( (sst != NULL) &&
                          (strstr(sst,
                                  "count=\"11\" "
                                  "uniqueCount=\"12\"") != NULL) ) && held;
    held = D_TEST_EXPECT( (sheet != NULL)                                &&
                          (strstr(sheet,
                                  "<c r=\"C2\" s=\"2\" t=\"s\"><v>6</v>"
                                  "</c>") != NULL)                       &&
                          (strstr(sheet,
                                  "<row r=\"2\" ht=\"12.8\">") != NULL)  &&
                          (strstr(sheet,
                                  "<dimension "
                                  "ref=\"A1:C5\"/>") != NULL) ) && held;

    free(sheet);
    free(sst);
    free(zip);
    d_desc_book_free(book);

    return held;
}

/**
 * @brief Sets an openpyxl package's cell, a text to escape.
 *
 * @param[in,out] _book  the workbook.
 * @return true when set.
 */
static
bool
d_internal_tests_desc_book_openpyxl_set(
    struct dj_desc_book* _book
)
{
    return (d_desc_tab_set(d_desc_book_tab(_book,
                                           D_TESTS_DESC_BOOK_VERBS,
                                           NULL,
                                           0u),
                           2u,
                           2u,
                           "Keep & see <this>") == 0);
}

/*
d_tests_desc_book_openpyxl
  A package as openpyxl writes one.
  Tests the following:
  - inline strings, a number and a formula with no value, read
  - the cell set, written inline and escaped
  - no shared strings made
*/
static
bool
d_tests_desc_book_openpyxl(void)
{
    void*                      zip   = NULL;
    size_t                     size  = 0u;
    struct dj_desc_book* const book  = d_internal_tests_desc_book_round(
        dj_internal_tests_desc_book_openpyxl,
        D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_openpyxl),
        d_internal_tests_desc_book_openpyxl_set,
        &zip,
        &size);
    struct dj_desc_tab* const  verbs = d_desc_book_tab(book,
                                                       D_TESTS_DESC_BOOK_VERBS,
                                                       NULL,
                                                       0u);
    char* const                sheet =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/worksheets/sheet2.xml");
    char* const                sst   =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/sharedStrings.xml");
    bool                       held  = true;

    held = D_TEST_EXPECT(verbs != NULL) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               1u,
                                                               5u)),
                              d_test_text_cstr("42")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               2u,
                                                               6u)),
                              d_test_text_cstr("")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               2u,
                                                               2u)),
                              d_test_text_cstr("Keep & see <this>")) && held;
    held = D_TEST_EXPECT( (sheet != NULL) &&
                          (strstr(sheet,
                                  "<c r=\"C3\" t=\"inlineStr\"><is><t "
                                  "xml:space=\"preserve\">Keep &amp; "
                                  "see &lt;this&gt;"
                                  "</t></is></c>") != NULL) ) && held;
    held = D_TEST_EXPECT(sst == NULL) && held;
    held = D_TEST_EXPECT(d_internal_tests_desc_book_same(
        zip,
        size,
        "xl/worksheets/sheet1.xml",
        dj_internal_tests_desc_book_openpyxl[0].text)) && held;

    free(sheet);
    free(sst);
    free(zip);
    d_desc_book_free(book);

    return held;
}

/**
 * @brief Sets an Excel package's cells: a styled boolean replaced, and the
 *        empty Words tab given two rows.
 *
 * @param[in,out] _book  the workbook.
 * @return true when each was set.
 */
static
bool
d_internal_tests_desc_book_excel_set(
    struct dj_desc_book* _book
)
{
    struct dj_desc_tab* const verbs = d_desc_book_tab(_book,
                                                      D_TESTS_DESC_BOOK_VERBS,
                                                      NULL,
                                                      0u);
    struct dj_desc_tab* const words = d_desc_book_tab(_book,
                                                      "Words",
                                                      NULL,
                                                      0u);

    return ( (d_desc_tab_set(verbs,
                             1u,
                             2u,
                             "yes") == 0)    &&
             (d_desc_tab_set(words,
                             2u,
                             1u,
                             "later") == 0)  &&
             (d_desc_tab_set(words,
                             0u,
                             0u,
                             "Word") == 0) );
}

/*
d_tests_desc_book_excel
  A package as Excel writes one, and an empty worksheet.
  Tests the following:
  - rich and phonetic runs, escapes, cells with no reference, and a target
    through "../", read
  - the style kept, and spans dropped from the row set alone
  - an empty worksheet given rows
*/
static
bool
d_tests_desc_book_excel(void)
{
    void*                      zip   = NULL;
    size_t                     size  = 0u;
    struct dj_desc_book* const book  = d_internal_tests_desc_book_round(
        dj_internal_tests_desc_book_excel,
        D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_excel),
        d_internal_tests_desc_book_excel_set,
        &zip,
        &size);
    struct dj_desc_tab* const  verbs = d_desc_book_tab(book,
                                                       D_TESTS_DESC_BOOK_VERBS,
                                                       NULL,
                                                       0u);
    struct dj_desc_tab* const  words = d_desc_book_tab(book,
                                                       "Words",
                                                       NULL,
                                                       0u);
    char* const                sheet =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/worksheets/sheet2.xml");
    char* const                empty =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/worksheets/sheet1.xml");
    bool                       held  = true;

    held = D_TEST_EXPECT( (verbs != NULL) &&
                          (words != NULL) ) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               0u,
                                                               1u)),
                              d_test_text_cstr("gloss")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               0u,
                                                               2u)),
                              d_test_text_cstr("call")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               1u,
                                                               0u)),
                              d_test_text_cstr("push & pull")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               1u,
                                                               1u)),
                              d_test_text_cstr("a\rb AB")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               1u,
                                                               2u)),
                              d_test_text_cstr("yes")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(words,
                                                               2u,
                                                               1u)),
                              d_test_text_cstr("later")) && held;
    held = D_TEST_EXPECT( (sheet != NULL)                                     &&
                          (strstr(sheet,
                                  "<row r=\"1\" spans=\"1:3\"") != NULL)      &&
                          (strstr(sheet,
                                  "<row r=\"2\" x14ac:dyDescent=\""
                                  "0.25\"><c t=\"s\"><v>3</v></c>") != NULL)  &&
                          (strstr(sheet,
                                  "<c r=\"C2\" s=\"3\" t=\"s\"><v>5"
                                  "</v></c>") != NULL) ) && held;
    held = D_TEST_EXPECT( (empty != NULL) &&
                          (strstr(empty,
                                  "<sheetData><row r=\"1\"><c r=\"A1"
                                  "\" t=\"s\"><v>7</v></c></row><row "
                                  "r=\"3\"><c r=\"B3\" t=\"s\"><v>6"
                                  "</v></c></row>"
                                  "</sheetData>") != NULL) ) && held;

    free(sheet);
    free(empty);
    free(zip);
    d_desc_book_free(book);

    return held;
}

/**
 * @brief Adds a tab to the Excel package, and sets a cell in it.
 *
 * @param[in,out] _book  the workbook.
 * @return true when added and set, and every name Excel would not take
 *         refused.
 */
static
bool
d_internal_tests_desc_book_add_set(
    struct dj_desc_book* _book
)
{
    struct dj_desc_tab* const tab = d_desc_book_add_tab(_book,
                                                        "Nouns",
                                                        NULL,
                                                        0u);

    return ( (tab != NULL)                      &&
             (d_desc_book_add_tab(_book,
                                  "Nouns",
                                  NULL,
                                  0u) == tab)   &&
             (d_desc_book_add_tab(_book,
                                  "nouns",
                                  NULL,
                                  0u) == NULL)  &&
             (d_desc_book_add_tab(_book,
                                  "a:b",
                                  NULL,
                                  0u) == NULL)  &&
             (d_desc_book_add_tab(_book,
                                  "History",
                                  NULL,
                                  0u) == NULL)  &&
             (d_desc_book_add_tab(_book,
                                  "",
                                  NULL,
                                  0u) == NULL)  &&
             (d_desc_book_add_tab(_book,
                                  "a name longer than thirty-one "
                                  "characters",
                                  NULL,
                                  0u) == NULL)  &&
             (d_desc_tab_set(tab,
                             0u,
                             0u,
                             "Word") == 0)      &&
             (d_desc_tab_set(tab,
                             1u,
                             0u,
                             "box") == 0) );
}

/*
d_tests_desc_book_add
  A tab added (DS42 B).
  Tests the following:
  - its part, its line in the workbook, its relationship and its content
    type, each as the package writes its own
  - the tab, read back
  - the tabs already there, unchanged
*/
static
bool
d_tests_desc_book_add(void)
{
    void*                      zip   = NULL;
    size_t                     size  = 0u;
    struct dj_desc_book* const book  = d_internal_tests_desc_book_round(
        dj_internal_tests_desc_book_excel,
        D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_excel),
        d_internal_tests_desc_book_add_set,
        &zip,
        &size);
    struct dj_desc_tab* const  nouns = d_desc_book_tab(book,
                                                       "Nouns",
                                                       NULL,
                                                       0u);
    char* const                part  =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/worksheets/sheet3.xml");
    char* const                work  =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/workbook.xml");
    char* const                rels  =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/_rels/workbook.xml.rels");
    char* const                types =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "[Content_Types].xml");
    bool                       held  = true;

    held = D_TEST_EXPECT( (nouns != NULL) &&
                          (part != NULL) ) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(nouns,
                                                               1u,
                                                               0u)),
                              d_test_text_cstr("box")) && held;
    held = D_TEST_EXPECT( (work != NULL) &&
                          (strstr(work,
                                  "<sheet name=\"Nouns\" sheetId=\"3\" "
                                  "r:id=\"rId6\"/>"
                                  "</sheets>") != NULL) ) && held;
    held = D_TEST_EXPECT( (rels != NULL) &&
                          (strstr(rels,
                                  "<Relationship Id=\"rId6\" Type=\""
                                  "http://schemas.openxmlformats.org/"
                                  "officeDocument/2006/relationships/"
                                  "worksheet\" Target=\"worksheets/"
                                  "sheet3.xml\"/>"
                                  "</Relationships>") != NULL) ) && held;
    held = D_TEST_EXPECT( (types != NULL) &&
                          (strstr(types,
                                  "<Override PartName=\"/xl/"
                                  "worksheets/sheet3.xml\" "
                                  "ContentType=\"application/vnd."
                                  "openxmlformats-officedocument."
                                  "spreadsheetml.worksheet+xml\"/>"
                                  "</Types>") != NULL) ) && held;
    held = D_TEST_EXPECT(d_internal_tests_desc_book_same(
        zip,
        size,
        "xl/worksheets/sheet2.xml",
        dj_internal_tests_desc_book_excel[5].text)) && held;

    free(part);
    free(work);
    free(rels);
    free(types);
    free(zip);
    d_desc_book_free(book);

    return held;
}

/*
d_tests_desc_book_add_openpyxl
  A tab added to a package as openpyxl writes one (DS102 A).
  Tests the following:
  - its <sheet> declares the relationships' namespace, as the others do,
    so that the workbook part reads as XML
  - the tab, read back
*/
static
bool
d_tests_desc_book_add_openpyxl(void)
{
    void*                      zip   = NULL;
    size_t                     size  = 0u;
    struct dj_desc_book* const book  = d_internal_tests_desc_book_round(
        dj_internal_tests_desc_book_openpyxl,
        D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_openpyxl),
        d_internal_tests_desc_book_add_set,
        &zip,
        &size);
    struct dj_desc_tab* const  nouns = d_desc_book_tab(book,
                                                       "Nouns",
                                                       NULL,
                                                       0u);
    char* const                work  =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/workbook.xml");
    bool                       held  = true;

    held = D_TEST_EXPECT(nouns != NULL) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(nouns,
                                                               1u,
                                                               0u)),
                              d_test_text_cstr("box")) && held;
    held = D_TEST_EXPECT( (work != NULL) &&
                          (strstr(work,
                                  "<sheet xmlns:r=\"http://schemas."
                                  "openxmlformats.org/officeDocument/2006/"
                                  "relationships\" name=\"Nouns\" "
                                  "sheetId=\"3\" r:id=\"rId3\"/>"
                                  "</sheets>") != NULL) ) && held;

    free(work);
    free(zip);
    d_desc_book_free(book);

    return held;
}

/*
d_tests_desc_book_count
  Shared strings whose count of references is past what a long holds.
  Tests the following:
  - the count stops at what a long holds, and the references of the cells
    set do not take it further
  - the strings are read, and a cell set, as with any other count
*/
static
bool
d_tests_desc_book_count(void)
{
    struct dj_tests_desc_book_part
        parts[D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_excel)];

    memcpy(parts,
           dj_internal_tests_desc_book_excel,
           sizeof(parts));

    // the shared strings, the package's last part, with such a count
    parts[D_TESTS_DESC_BOOK_COUNT(parts) - 1u].text =
        "<sst xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/"
        "main\" count=\"99999999999999999999\" uniqueCount=\"5\"><si><t>"
        "verb</t></si><si><t>gloss</t></si><si><t>call</t></si><si><t>push"
        "</t></si><si><t>a</t></si></sst>";

    void*                      zip      = NULL;
    size_t                     size     = 0u;
    struct dj_desc_book* const book     = d_internal_tests_desc_book_round(
        parts,
        D_TESTS_DESC_BOOK_COUNT(parts),
        d_internal_tests_desc_book_excel_set,
        &zip,
        &size);
    struct dj_desc_tab* const  verbs    = d_desc_book_tab(
        book,
        D_TESTS_DESC_BOOK_VERBS,
        NULL,
        0u);
    char* const                sst      =
        d_internal_tests_desc_book_read(zip,
                                        size,
                                        "xl/sharedStrings.xml");
    char                       most[64] = { 0 };
    bool                       held     = true;

    (void)snprintf(most,
                   sizeof(most),
                   " count=\"%ld\" uniqueCount=\"8\"",
                   LONG_MAX);

    held = D_TEST_EXPECT( (sst != NULL) &&
                          (strstr(sst,
                                  most) != NULL) ) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               0u,
                                                               1u)),
                              d_test_text_cstr("gloss")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               1u,
                                                               2u)),
                              d_test_text_cstr("yes")) && held;

    free(sst);
    free(zip);
    d_desc_book_free(book);

    return held;
}

/*
d_tests_desc_book_damaged
  A package damaged as no program writes one, read and written no further
than its parts go.
  Tests the following:
  - shared strings whose tag has a count, unended, inside another
    attribute's value, and a quote after the tag: a cell set, saved, and
    read back
  - relationships whose end tag the part cuts short: no tab added, and the
    tabs there read as before
*/
static
bool
d_tests_desc_book_damaged(void)
{
    struct dj_tests_desc_book_part
        parts[D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_excel)];

    memcpy(parts,
           dj_internal_tests_desc_book_excel,
           sizeof(parts));

    // the shared strings, the package's last part
    parts[D_TESTS_DESC_BOOK_COUNT(parts) - 1u].text =
        "<sst xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/"
        "main\" note=\" count='\" count=\"5\" uniqueCount=\"5\"><si><t>"
        "verb</t></si><si><t>gloss</t></si><si><t>call</t></si><si><t>push"
        "</t></si><si><t>a</t></si></sst><!-- ' -->";

    void*                zip   = NULL;
    size_t               size  = 0u;
    struct dj_desc_book* book  = d_internal_tests_desc_book_round(
        parts,
        D_TESTS_DESC_BOOK_COUNT(parts),
        d_internal_tests_desc_book_excel_set,
        &zip,
        &size);
    struct dj_desc_tab*  verbs = d_desc_book_tab(book,
                                                 D_TESTS_DESC_BOOK_VERBS,
                                                 NULL,
                                                 0u);
    bool                 held  = true;

    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               0u,
                                                               1u)),
                              d_test_text_cstr("gloss")) && held;
    held = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                               1u,
                                                               2u)),
                              d_test_text_cstr("yes")) && held;

    free(zip);
    d_desc_book_free(book);

    // the workbook's relationships, their last byte gone: the end tag's '>'
    char* const cut = d_internal_tests_desc_book_cut(
        dj_internal_tests_desc_book_excel[3].text);

    memcpy(parts,
           dj_internal_tests_desc_book_excel,
           sizeof(parts));
    parts[3].text = (cut != NULL) ? cut : "";
    zip           = d_internal_tests_desc_book_zip(
        parts,
        D_TESTS_DESC_BOOK_COUNT(parts),
        &size);
    book          = d_desc_book_open(zip,
                                     size,
                                     NULL,
                                     0u);
    held          = D_TEST_EXPECT( (book != NULL) &&
                                   (d_desc_book_add_tab(book,
                                                        "Nouns",
                                                        NULL,
                                                        0u) ==
                                    NULL) ) && held;
    verbs         = d_desc_book_tab(book,
                                    D_TESTS_DESC_BOOK_VERBS,
                                    NULL,
                                    0u);
    held          = D_TEST_EXPECT_TEXT(d_test_text_cstr(d_desc_tab_cell(verbs,
                                                                        0u,
                                                                        1u)),
                                       d_test_text_cstr("gloss")) && held;

    free(cut);
    free(zip);
    d_desc_book_free(book);

    return held;
}

/*
d_tests_desc_book_refusals
  What the workbook refuses.
  Tests the following:
  - bytes that are no zip
  - a tab the workbook has not
  - cells past the worksheet's
  - nothing given
*/
static
bool
d_tests_desc_book_refusals(void)
{
    char                 why[160] = { 0 };
    size_t               size     = 0u;
    void* const          zip      = d_internal_tests_desc_book_zip(
        dj_internal_tests_desc_book_calc,
        D_TESTS_DESC_BOOK_COUNT(dj_internal_tests_desc_book_calc),
        &size);
    struct dj_desc_book* book     = d_desc_book_open("not a zip",
                                                     9u,
                                                     why,
                                                     sizeof(why));
    bool                 held     = true;

    held = D_TEST_EXPECT( (book == NULL) &&
                          (strstr(why,
                                  "not a zip archive") != NULL) ) && held;

    book = d_desc_book_open(zip,
                            size,
                            why,
                            sizeof(why));

    struct dj_desc_tab* tab = d_desc_book_tab(book,
                                              "Nouns",
                                              why,
                                              sizeof(why));

    held = D_TEST_EXPECT( (book != NULL)  &&
                          (tab == NULL)   &&
                          (strstr(why,
                                  "'Nouns'") != NULL) ) && held;

    tab  = d_desc_book_tab(book,
                           "Words",
                           NULL,
                           0u);
    held = D_TEST_EXPECT( (d_desc_tab_set(tab,
                                          0u,
                                          16384u,
                                          "x") == -1)   &&
                          (d_desc_tab_set(tab,
                                          1048576u,
                                          0u,
                                          "x") == -1)   &&
                          (d_desc_tab_set(tab,
                                          0u,
                                          0u,
                                          NULL) == -1)  &&
                          (d_desc_tab_set(NULL,
                                          0u,
                                          0u,
                                          "x") == -1) ) && held;
    held = D_TEST_EXPECT( (d_desc_book_tab(NULL,
                                           "Words",
                                           NULL,
                                           0u) == NULL)  &&
                          (d_desc_tab_rows(NULL) == 0u)  &&
                          (strcmp(d_desc_tab_cell(NULL,
                                                  0u,
                                                  0u),
                                  "") == 0)              &&
                          (d_desc_tab_column(tab,
                                             "nosuch") == (size_t)-1) ) && held;

    free(zip);
    d_desc_book_free(book);
    d_desc_book_free(NULL);

    return held;
}

// dj_internal_tests_desc_book_cases
//   constant: the tests, in the order they run.
static const struct dj_test_case_spec dj_internal_tests_desc_book_cases[] =
{
    { "desc_book_calc",
      "a package as LibreOffice Calc writes one",
      d_tests_desc_book_calc, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_book_openpyxl",
      "a package as openpyxl writes one",
      d_tests_desc_book_openpyxl, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_book_excel",
      "a package as Excel writes one, and an empty worksheet",
      d_tests_desc_book_excel, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_book_add",
      "a tab added, as the package writes its own",
      d_tests_desc_book_add, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_book_add_openpyxl",
      "a tab added to a package as openpyxl writes one",
      d_tests_desc_book_add_openpyxl, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_book_count",
      "a count of references past what a long holds",
      d_tests_desc_book_count, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_book_damaged",
      "a damaged package, read and written within its parts",
      d_tests_desc_book_damaged, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_book_refusals",
      "what the workbook refuses",
      d_tests_desc_book_refusals, 0, NULL, NULL, __FILE__, __LINE__ }
};

/*
main
  The tests, as one module of one block.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const struct dj_test_block_spec         blocks[]  =
    {
        { "workbook",
          "a workbook's tabs as text cells (desc_book.c)",
          dj_internal_tests_desc_book_cases,
          sizeof(dj_internal_tests_desc_book_cases) /
              sizeof(dj_internal_tests_desc_book_cases[0]),
          NULL,
          NULL,
          NULL,
          NULL,
          NULL }
    };
    const struct dj_test_module_spec        module    =
    {
        "desc_book",
        "desc's workbook",
        blocks,
        1u,
        NULL,
        NULL,
        NULL
    };
    const struct dj_test_module_spec* const modules[] = { &module };

    return d_test_run_modules(_argc,
                              _argv,
                              "desc's workbook",
                              modules,
                              1u);
}

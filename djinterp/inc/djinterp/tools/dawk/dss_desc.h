/*******************************************************************************
* djinterp [tools]                                                    dss_desc.h
*
*   A style sheet's rules said in English (DS100 A). desc reads a sentence into
* a rule's logic form (desc_logic.h),
*
*     every macro that djinterp defines must start with "D_"
*     (rule (each macro (that (ours (the macro)))) must
*         (starts (the macro) "D_"))
*
* and this says the form as a rule of a sheet, whose every match breaks it:
*
*     file directive[name=define] > identifier[macro]:not([text^="D_"])
*
*   What a sentence of the sheet may say is its pack's to say, dawk.c-style, in
* the session's language (res/desc/en/dawk.c-style.logic); what each kind and
* each fact is in the tree is said once, in the sheet's words
* (res/sheets/c_style.words), a line each:
*
*     kind macro : file directive[name=define] > identifier[macro]
*     fact starts : [text^=$2]
*     fact starts of function : > identifier[declarator] | [text^=$2]
*     fact braced of if fails : > statement |
*     fact blank-before fails unrepaired : :is(comment + *)
*
*   A kind is the nodes of it. A fact is a test, of the thing itself, or, after
* a path to it and a "|", of a node by it, which is then the one a rule
* reports; "of KIND" is the fact as that kind's things have it, and stands
* before the line for every kind; "fails" says where it is not so, for a fact
* that is told by its absence; "unrepaired" that what the line finds is not to
* be mended as the rule's repair says, which would put it wrong. $2 is the
* fact's second argument, a text in quotes or a number with how it stands to it:
* [lines$2] is [lines>100]. Of several, "D_" or "NS_", each is tested.
*
* HOW TO USE
* ----------
*   dsheet makes a sheet of a file of sentences, res/sheets/c_style.dss of
* c_style_en.txt. From C, a sheet is told its rules, a sentence each, as any
* desc receiver is told what it does; then its text is a sheet's, for dcheck to
* read:
*     struct dj_dss_words* w = d_dss_words_new(text, size, why, sizeof(why));
*     struct dj_dss_desc*  d = d_dss_desc_new(session, w);
*     d_dss_desc_tell(d, "no void function may have more than 60 lines",
*                     why, sizeof(why));
*     fputs(d_dss_desc_text(d), file);
*
* OPTIONS
* -------
*   A rule's severity, and its repair, for those told after it is set:
* d_dss_desc_severity and d_dss_desc_repair.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dss_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A SHEET'S WORDS
    ---------------
2.  A SHEET TOLD IN SENTENCES
    -------------------------
    1.  Making and freeing
    2.  Telling it
    3.  Reading it
*/

#ifndef DJINTERP_TOOLS_DAWK_DSS_DESC_H
#define DJINTERP_TOOLS_DAWK_DSS_DESC_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../c/desc/desc_session.h"  // dj_desc, dj_desc_receiver


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A SHEET'S WORDS
//==============================================================================

// dj_dss_words
//   struct: what of the tree each kind and each fact is, as selectors.
struct dj_dss_words;

/**
 * @brief A sheet's words, from their text.
 *
 * @param[in]  _text      the text.
 * @param[in]  _size      its size in bytes.
 * @param[out] _why       why a line is refused, with its number; may be `NULL`.
 * @param[in]  _capacity  _why's size in bytes.
 * @return the words, which keep a copy of the text; `NULL` for a line that is
 *         none of them, or no memory.
 */
struct dj_dss_words*
d_dss_words_new(
    const char* _text,
    size_t      _size,
    char*       _why,
    size_t      _capacity
);

/**
 * @brief Frees a sheet's words.
 *
 * @param[in,out] _words  the words; `NULL` does nothing.
 */
void
d_dss_words_free(
    struct dj_dss_words* _words
);


//==============================================================================
// 2.  A SHEET TOLD IN SENTENCES
//==============================================================================

// 2.1    Making and freeing
//------------------------------------------------------------------------------
// dj_dss_desc
//   struct: a sheet, the rules it has been told, and the receiver that hears
// them.
struct dj_dss_desc;

/**
 * @brief Makes a sheet with no rules, which hears them in its session's
 *        language, by the pack dawk.c-style, loaded into the session or shared
 *        with a sheet made before.
 *
 * @note The session and the words must outlive the sheet.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _words    what its kinds and facts are in the tree.
 * @return the sheet; `NULL` for a language the pack is not in, a session that
 *         does not take it, or no memory.
 */
struct dj_dss_desc*
d_dss_desc_new(
    struct dj_desc*            _session,
    const struct dj_dss_words* _words
);

/**
 * @brief Frees a sheet and its rules.
 *
 * @param[in,out] _sheet  the sheet; `NULL` does nothing.
 */
void
d_dss_desc_free(
    struct dj_dss_desc* _sheet
);

// 2.2    Telling it
//------------------------------------------------------------------------------
/**
 * @brief The sheet's receiver, to offer readings to (d_desc_offer).
 *
 * @param[in] _sheet  the sheet.
 * @return the receiver, of its pack's domain; it lasts as long as the sheet.
 */
const struct dj_desc_receiver*
d_dss_desc_receiver(
    const struct dj_dss_desc* _sheet
);

/**
 * @brief Tells a sheet a rule: the first reading of the sentence that is one.
 *
 * @param[in,out] _sheet     the sheet.
 * @param[in]     _said      the sentence, NUL-ended.
 * @param[out]    _why       why it is refused, in the session's language; ""
 *                           for a rule told; may be `NULL`.
 * @param[in]     _capacity  _why's size in bytes.
 * @return D_DESC_OK; what the reading was, for a sentence that is not read, or
 *         read more than one way; D_DESC_REFUSED or D_DESC_NOT_MINE for one
 *         that is no rule of the sheet; or D_DESC_NO_MEMORY.
 */
int
d_dss_desc_tell(
    struct dj_dss_desc* _sheet,
    const char*         _said,
    char*               _why,
    size_t              _capacity
);

/**
 * @brief Puts a line in a sheet as it is, between the rules told before it and
 *        after it: a comment, an "@set", or an empty line.
 *
 * @param[in,out] _sheet  the sheet.
 * @param[in]     _line   the line, with no newline.
 * @return D_DESC_OK, or D_DESC_NO_MEMORY.
 */
int
d_dss_desc_line(
    struct dj_dss_desc* _sheet,
    const char*         _line
);

/**
 * @brief How a rule told from now on is reported.
 *
 * @param[in,out] _sheet     the sheet.
 * @param[in]     _severity  the severity, as a sheet names it: "warn",
 *                           "advise"; `NULL` for "warn".
 */
void
d_dss_desc_severity(
    struct dj_dss_desc* _sheet,
    const char*         _severity
);

/**
 * @brief How what breaks a rule told from now on is mended, as a sheet's
 *        "repair" says it: "own-line", "blank-before 1". What a fact's line
 *        says is unrepaired is a rule of its own, without it.
 *
 * @param[in,out] _sheet   the sheet.
 * @param[in]     _repair  the repair, without its name or its ";"; `NULL` or ""
 *                         for none.
 * @return D_DESC_OK, or D_DESC_REFUSED for one longer than a sheet keeps, 95
 *         bytes, which is then none.
 */
int
d_dss_desc_repair(
    struct dj_dss_desc* _sheet,
    const char*         _repair
);

// 2.3    Reading it
//------------------------------------------------------------------------------
/**
 * @brief How many rules a sheet has been told.
 *
 * @param[in] _sheet  the sheet.
 * @return the count, or 0 for no sheet.
 */
size_t
d_dss_desc_count(
    const struct dj_dss_desc* _sheet
);

/**
 * @brief A sheet's text: each rule it has been told, its sentence above it as
 *        desc says it, and each line put in it.
 *
 * @param[in] _sheet  the sheet.
 * @return the text, which lasts until the sheet is told more or freed; "" for
 *         an empty sheet, or no sheet.
 */
const char*
d_dss_desc_text(
    const struct dj_dss_desc* _sheet
);

D_EXTERN_C_END


#endif  // DJINTERP_TOOLS_DAWK_DSS_DESC_H

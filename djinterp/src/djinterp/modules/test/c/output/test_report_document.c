/*******************************************************************************
* djinterp [test.output]                                  test_report_document.c
*
* The report's page design, for C: test_report_document.h's composition,
* call for call the C++'s render_report_document.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_report_document.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_document.h"  // corresponding header
// std
#include <string.h>  // strlen
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_content.h"  // the emitters


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Fills the hints of a banded heading: a ground and a type colour,
 *        each left out when the palette leaves it empty.
 *
 * @param[in]  _fill    the ground.
 * @param[in]  _text    the type's colour.
 * @param[in]  _banded  whether the heading is banded.
 * @param[out] _attrs   the hints, empty to start.
 * @return `false` when memory could not be had.
 */
static
bool
d_internal_test_report_document_band(
    const char*               _fill,
    const char*               _text,
    bool                      _banded,
    struct dj_doc_attributes* _attrs
)
{
    // a heading not banded, or not coloured, has no ground at all
    if ( (!_banded)       ||
         (_fill == NULL)  ||
         (_fill[0] == '\0') )
    {
        return true;
    }

    // the ground, then the type's colour when there is one
    if (d_doc_attributes_set(_attrs,
                             D_DOC_ATTR_BACKGROUND,
                             _fill) == 0)
    {
        return false;
    }

    // no colour for the type
    if ( (_text == NULL) ||
         (_text[0] == '\0') )
    {
        return true;
    }

    return (d_doc_attributes_set(_attrs,
                                 D_DOC_ATTR_COLOR,
                                 _text) != 0);
}

/**
 * @brief Emits a heading of a level, banded as asked.
 *
 * @param[in] _level     the level.
 * @param[in] _title     its text.
 * @param[in] _fill      the ground.
 * @param[in] _text      the type's colour.
 * @param[in] _banded    whether it is banded.
 * @param[in] _renderer  the renderer.
 * @return `false` when memory could not be had or the call failed.
 */
static
bool
d_internal_test_report_document_heading(
    size_t                        _level,
    const struct dj_string*       _title,
    const char*                   _fill,
    const char*                   _text,
    bool                          _banded,
    const struct dj_doc_renderer* _renderer
)
{
    struct dj_doc_attributes attrs = D_DOC_ATTRIBUTES_INIT;
    bool                     ok    = true;

    ok = d_internal_test_report_document_band(_fill,
                                              _text,
                                              _banded,
                                              &attrs);
    ok = (ok) &&
         (d_doc_render_heading(_renderer,
                               _level,
                               d_test_report_text(_title),
                               (_title->text == NULL) ? 0u
                                                      : _title->size,
                               &attrs) != 0);

    d_doc_attributes_free(&attrs);

    return ok;
}

/**
 * @brief Composes the title block: the title, the subtitle and the author,
 *        and a rule beneath.
 *
 * @param[in] _report    the report.
 * @param[in] _renderer  the renderer.
 * @return `false` when a call failed.
 */
static
bool
d_internal_test_report_document_title(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
)
{
    bool ok = true;

    // the title, or a plain one
    if ( (_report->title.text == NULL) ||
         (_report->title.size == 0u) )
    {
        ok = (d_doc_render_heading(_renderer,
                                   1u,
                                   "Test Report",
                                   11u,
                                   NULL) != 0);
    }
    else
    {
        ok = (d_doc_render_heading(_renderer,
                                   1u,
                                   _report->title.text,
                                   _report->title.size,
                                   NULL) != 0);
    }

    // the subtitle, when there is one
    if ( (ok)                              &&
         (_report->subtitle.text != NULL)  &&
         (_report->subtitle.size != 0u) )
    {
        ok = (d_doc_render_paragraph(_renderer,
                                     _report->subtitle.text,
                                     _report->subtitle.size,
                                     NULL) != 0);
    }

    // the author, when there is one
    if ( (ok)                            &&
         (_report->author.text != NULL)  &&
         (_report->author.size != 0u) )
    {
        ok = (d_doc_render_key_value(_renderer,
                                     "Author",
                                     6u,
                                     _report->author.text,
                                     _report->author.size,
                                     NULL) != 0);
    }

    return (ok) &&
           (d_doc_render_rule(_renderer,
                              NULL) != 0);
}

/**
 * @brief Composes one module: its banded heading, its figures, and a card
 *        for each unit.
 *
 * @param[in] _module    the module.
 * @param[in] _renderer  the renderer.
 * @param[in] _options   the options.
 * @return `false` when memory could not be had or a call failed.
 */
static
bool
d_internal_test_report_document_module(
    const struct dj_test_report_module*           _module,
    const struct dj_doc_renderer*                 _renderer,
    const struct dj_test_report_document_options* _options
)
{
    size_t u  = 0;
    bool   ok = true;

    ok = d_internal_test_report_document_heading(2u,
                                                 &_module->name,
                                                 _options->palette.suite_band,
                                                 _options->palette.suite_text,
                                                 _options->suite_bands,
                                                 _renderer);

    // the module's figures
    if ( (ok) &&
         (_options->module_summaries) )
    {
        ok = d_test_report_emit_module_summary(_module,
                                               _renderer);
    }

    // a card for each unit
    for (u = 0;
         ( (ok) &&
           (u < _module->unit_count) );
         ++u)
    {
        ok =
            d_internal_test_report_document_heading(3u,
                                                    &_module->units[u].name,
                                                    _options->palette.card_band,
                                                    _options->palette.card_text,
                                                    _options->card_bands,
                                                    _renderer);
        ok = (ok) &&
             d_test_report_emit_unit_table(&_module->units[u],
                                           _renderer);
    }

    return ok;
}


//==============================================================================
// 2.  THE OPTIONS
//==============================================================================

/*
d_test_report_document_options_init
  Makes options with every block on and the slate palette.
*/
void
d_test_report_document_options_init(
    struct dj_test_report_document_options* _options
)
{
    // parameter validation
    if (_options == NULL)
    {
        return;
    }

    _options->palette.suite_band     = "#2F3A4A";
    _options->palette.suite_text     = "#FFFFFF";
    _options->palette.card_band      = "#EEF1F5";
    _options->palette.card_text      = "#1B2430";
    _options->palette.zebra          = "#F4F5F8";
    _options->title_block            = true;
    _options->run_summary            = true;
    _options->suite_bands            = true;
    _options->card_bands             = true;
    _options->module_summaries       = true;
    _options->page_break_per_module  = false;

    return;
}


//==============================================================================
// 3.  THE COMPOSITION
//==============================================================================

/*
d_test_report_render_document
  Composes the whole report into `_renderer`.
*/
bool
d_test_report_render_document(
    const struct dj_test_report*                  _report,
    const struct dj_doc_renderer*                 _renderer,
    const struct dj_test_report_document_options* _options
)
{
    struct dj_test_report_document_options defaults = {0};
    size_t                                 m        = 0;
    bool                                   ok       = true;

    // parameter validation
    if ( (_report == NULL) ||
         (_renderer == NULL) )
    {
        return false;
    }

    // no options: the defaults
    if (_options == NULL)
    {
        d_test_report_document_options_init(&defaults);
        _options = &defaults;
    }

    // the title block
    if (_options->title_block)
    {
        ok = d_internal_test_report_document_title(_report,
                                                   _renderer);
    }

    // the run's summary
    if ( (ok) &&
         (_options->run_summary) )
    {
        ok = d_test_report_emit_run_summary(_report,
                                            _renderer);
    }

    // a banded section for each module
    for (m = 0;
         ( (ok) &&
           (m < _report->module_count) );
         ++m)
    {
        // a fresh page for each, when asked; never before the first, which
        // would open on a blank page
        if ( (_options->page_break_per_module) &&
             (m > 0u) )
        {
            ok = (d_doc_render_page_break(_renderer) != 0);
        }

        ok = (ok) &&
             d_internal_test_report_document_module(
                 &_report->modules[m],
                 _renderer,
                 _options);
    }

    return ok;
}

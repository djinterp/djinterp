/*******************************************************************************
* djinterp [test.output]                                   test_report_content.c
*
* What the report's content keys render, for C: the keys, the formatting and
* the emitters of test_report_content.h, each the C++'s
* test_report_content.hpp call for call.
*   A key is bound or not by reading it, not by making every key the report
* could give and comparing: its places are read as the C++ writes them, with
* no sign and no leading zero, so a key binds exactly when the C++'s would.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_report_content.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_report_content.h"  // corresponding header
// std
#include <string.h>  // memcpy, strcmp, strlen, strncmp
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
#include "../../../../../../inc/djinterp/c/util/document/document_renderer.h"  // dj_doc_renderer
#include "../../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../../inc/djinterp/modules/test/c/test_common.h"  // dj_test_status
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report.h"  // dj_test_report


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Writes a count in decimal, as the C++'s std::to_string does.
 *
 * @param[in]  _value  the count.
 * @param[out] _out    room for 21 bytes.
 * @return the terminator written after the digits.
 */
static
char*
d_internal_test_report_content_decimal(
    size_t _value,
    char*  _out
)
{
    char   digits[24] = {0};
    size_t count      = 0;
    size_t i          = 0;

    // the digits, least significant first
    do
    {
        digits[count] = (char)('0' + (int)(_value % 10u));
        ++count;
        _value /= 10u;
    } while (_value != 0u);

    // most significant first
    for (i = 0; i < count; ++i)
    {
        _out[i] = digits[count - 1u - i];
    }

    _out[count] = '\0';

    return _out + count;
}

/**
 * @brief Reads a place as the keys write it: one or more digits, no leading
 *        zero but a lone "0", and no more than a size_t holds.
 *
 * @param[in,out] _cursor  where to read; moved past the digits read.
 * @param[out]    _value   the place.
 * @return `false`, moving nothing, when no such place is there.
 */
static
bool
d_internal_test_report_content_place(
    const char** _cursor,
    size_t*      _value
)
{
    const char* at    = *_cursor;
    size_t      value = 0;

    // a place starts with a digit
    if ( (*at < '0') ||
         (*at > '9') )
    {
        return false;
    }

    // a lone zero, or digits with no leading zero
    if (*at == '0')
    {
        *_value  = 0;
        *_cursor = at + 1;

        return true;
    }

    // each digit, with no wrap
    while ( (*at >= '0') &&
            (*at <= '9') )
    {
        const size_t digit = (size_t)(*at - '0');

        // one more digit would not fit
        if (value > (((size_t)-1) - digit) / 10u)
        {
            return false;
        }

        value = (value * 10u) + digit;
        ++at;
    }

    *_value  = value;
    *_cursor = at;

    return true;
}

// dj_internal_test_report_content_kind
//   enum: what a key names, once read.
enum dj_internal_test_report_content_kind
{
    D_INTERNAL_TEST_REPORT_CONTENT_NONE   = 0,
    D_INTERNAL_TEST_REPORT_CONTENT_RUN    = 1,
    D_INTERNAL_TEST_REPORT_CONTENT_MODULE = 2,
    D_INTERNAL_TEST_REPORT_CONTENT_UNIT   = 3
};

/**
 * @brief Reads a key against a report: what it names, and where.
 *
 * @param[in]  _report  the report.
 * @param[in]  _key     the key.
 * @param[out] _m       the module's place, for a module or a unit.
 * @param[out] _u       the unit's place, for a unit.
 * @return what the key names; none when the report does not bind it.
 */
static
int
d_internal_test_report_content_read(
    const struct dj_test_report* _report,
    const char*                  _key,
    size_t*                      _m,
    size_t*                      _u
)
{
    const char* at = NULL;

    // the whole run's figures
    if (strcmp(_key,
               d_test_report_key_run_summary()) == 0)
    {
        return D_INTERNAL_TEST_REPORT_CONTENT_RUN;
    }

    // a module's figures: "module.<m>.summary"
    if (strncmp(_key,
                "module.",
                7u) == 0)
    {
        at = _key + 7;

        // its place, then the suffix, then nothing
        if ( (!d_internal_test_report_content_place(&at,
                                                   _m))  ||
             (strcmp(at,
                     ".summary") != 0)                   ||
             (*_m >= _report->module_count) )
        {
            return D_INTERNAL_TEST_REPORT_CONTENT_NONE;
        }

        return D_INTERNAL_TEST_REPORT_CONTENT_MODULE;
    }

    // a unit's table: "unit.<m>.<u>"
    if (strncmp(_key,
                "unit.",
                5u) == 0)
    {
        at = _key + 5;

        // the module's place, a dot, the unit's place, then nothing
        if ( (!d_internal_test_report_content_place(&at,
                                                   _m)) ||
             (*at != '.') )
        {
            return D_INTERNAL_TEST_REPORT_CONTENT_NONE;
        }

        ++at;

        // the unit's place ends the key, and both are in the report
        if ( (!d_internal_test_report_content_place(&at,
                                                   _u))  ||
             (*at != '\0')                               ||
             (*_m >= _report->module_count)              ||
             (*_u >= _report->modules[*_m].unit_count) )
        {
            return D_INTERNAL_TEST_REPORT_CONTENT_NONE;
        }

        return D_INTERNAL_TEST_REPORT_CONTENT_UNIT;
    }

    return D_INTERNAL_TEST_REPORT_CONTENT_NONE;
}

/**
 * @brief Emits one of the report's texts as a paragraph, when it is not
 *        empty.
 *
 * @param[in] _text      the text.
 * @param[in] _renderer  the renderer.
 * @return `false` when the paragraph failed.
 */
static
bool
d_internal_test_report_content_prose(
    const struct dj_string*       _text,
    const struct dj_doc_renderer* _renderer
)
{
    // nothing to say
    if ( (_text->text == NULL) ||
         (_text->size == 0u) )
    {
        return true;
    }

    return (d_doc_render_paragraph(_renderer,
                                   _text->text,
                                   _text->size,
                                   NULL) != 0);
}

/**
 * @brief Emits a labelled count.
 *
 * @param[in] _key       the label.
 * @param[in] _count     the count.
 * @param[in] _renderer  the renderer.
 * @return `false` when the call failed.
 */
static
bool
d_internal_test_report_content_count(
    const char*                   _key,
    size_t                        _count,
    const struct dj_doc_renderer* _renderer
)
{
    char digits[D_TEST_REPORT_TALLY_CAPACITY] = {0};

    d_internal_test_report_content_decimal(_count,
                                           digits);

    return (d_doc_render_key_value(_renderer,
                                   _key,
                                   strlen(_key),
                                   digits,
                                   strlen(digits),
                                   NULL) != 0);
}

/**
 * @brief Emits a labelled tally, "passed / total".
 *
 * @param[in] _key       the label.
 * @param[in] _passed    how many passed.
 * @param[in] _total     how many in all.
 * @param[in] _attrs     its hints, or `NULL`.
 * @param[in] _renderer  the renderer.
 * @return `false` when the call failed.
 */
static
bool
d_internal_test_report_content_tally(
    const char*                     _key,
    size_t                          _passed,
    size_t                          _total,
    const struct dj_doc_attributes* _attrs,
    const struct dj_doc_renderer*   _renderer
)
{
    char tally[D_TEST_REPORT_TALLY_CAPACITY] = {0};

    d_test_report_tally_text(_passed,
                             _total,
                             tally);

    return (d_doc_render_key_value(_renderer,
                                   _key,
                                   strlen(_key),
                                   tally,
                                   strlen(tally),
                                   _attrs) != 0);
}

/**
 * @brief Emits a cell of a text, or of an empty one when it was never set.
 *
 * @param[in] _text      the text.
 * @param[in] _attrs     its hints, or `NULL`.
 * @param[in] _renderer  the renderer.
 * @return `false` when the call failed.
 */
static
bool
d_internal_test_report_content_cell(
    const struct dj_string*         _text,
    const struct dj_doc_attributes* _attrs,
    const struct dj_doc_renderer*   _renderer
)
{
    return (d_doc_render_cell(_renderer,
                              d_test_report_text(_text),
                              (_text->text == NULL) ? 0u : _text->size,
                              _attrs) != 0);
}

/**
 * @brief Emits one check as a row of the unit's table.
 *
 * @param[in] _check     the check.
 * @param[in] _place     its place in the unit, from 0.
 * @param[in] _right     the hints of a column aligned right.
 * @param[in] _renderer  the renderer.
 * @return `false` when memory could not be had or a call failed.
 */
static
bool
d_internal_test_report_content_row(
    const struct dj_test_report_check* _check,
    size_t                             _place,
    const struct dj_doc_attributes*    _right,
    const struct dj_doc_renderer*      _renderer
)
{
    char                     number[D_TEST_REPORT_TALLY_CAPACITY] = {0};
    struct dj_doc_attributes chip   = D_DOC_ATTRIBUTES_INIT;
    const char*              status = d_test_report_status_text(_check->status);
    bool                     ok     = true;

    // the status chip carries its style's name; a plain dialect drops it
    ok = (d_doc_attributes_set(&chip,
                               D_DOC_ATTR_STYLE,
                               d_test_report_status_style(
                                   _check->status)) != 0);
    ok = (ok)  &&
         (d_doc_attributes_set(&chip,
                               D_DOC_ATTR_ALIGN,
                               "center") != 0);

    d_internal_test_report_content_decimal(_place + 1u,
                                           number);

    ok = (ok)  &&
         (d_doc_render_begin_row(_renderer,
                                 NULL) != 0);
    ok = (ok)  &&
         (d_doc_render_cell(_renderer,
                            status,
                            strlen(status),
                            &chip) != 0);
    ok = (ok)  &&
         (d_doc_render_cell(_renderer,
                            number,
                            strlen(number),
                            _right) != 0);

    // an assertion with no expression recorded shows its description
    if ( (_check->expression.text == NULL) ||
         (_check->expression.size == 0u) )
    {
        ok = (ok) &&
             d_internal_test_report_content_cell(&_check->description,
                                                 NULL,
                                                 _renderer);
    }
    else
    {
        ok = (ok) &&
             d_internal_test_report_content_cell(&_check->expression,
                                                 NULL,
                                                 _renderer);
    }

    ok = (ok)  &&
         d_internal_test_report_content_cell(&_check->expected,
                                             NULL,
                                             _renderer);
    ok = (ok)  &&
         d_internal_test_report_content_cell(&_check->actual,
                                             NULL,
                                             _renderer);
    ok = (ok)  &&
         (d_doc_render_end_row(_renderer) != 0);

    d_doc_attributes_free(&chip);

    return ok;
}


//==============================================================================
// 2.  THE KEYS
//==============================================================================

/*
d_test_report_key_run_summary
  Gives the key naming the whole run's figures.
*/
const char*
d_test_report_key_run_summary(
    void
)
{
    return "run.summary";
}

/*
d_test_report_key_module_summary
  Writes the key naming module `_m`'s figures.
*/
char*
d_test_report_key_module_summary(
    size_t _m,
    char*  _buffer
)
{
    char* end = NULL;

    // parameter validation
    if (_buffer == NULL)
    {
        return NULL;
    }

    memcpy(_buffer,
           "module.",
           7u);

    end = d_internal_test_report_content_decimal(_m,
                                                 _buffer + 7);

    memcpy(end,
           ".summary",
           9u);

    return _buffer;
}

/*
d_test_report_key_unit
  Writes the key naming unit `_u` of module `_m`.
*/
char*
d_test_report_key_unit(
    size_t _m,
    size_t _u,
    char*  _buffer
)
{
    char* end = NULL;

    // parameter validation
    if (_buffer == NULL)
    {
        return NULL;
    }

    memcpy(_buffer,
           "unit.",
           5u);

    end    = d_internal_test_report_content_decimal(_m,
                                                    _buffer + 5);
    *end++ = '.';

    d_internal_test_report_content_decimal(_u,
                                           end);

    return _buffer;
}


//==============================================================================
// 3.  FORMATTING
//==============================================================================

/*
d_test_report_status_text
  Gives a check's status as a short column token.
*/
const char*
d_test_report_status_text(
    dj_test_status _status
)
{
    switch (_status)
    {
        case D_TEST_STATUS_PASSED:
        {
            return "PASS";
        }

        case D_TEST_STATUS_FAILED:
        {
            return "FAIL";
        }

        case D_TEST_STATUS_SKIPPED:
        {
            return "SKIP";
        }

        case D_TEST_STATUS_PENDING:
        {
            return ".....";
        }

        case D_TEST_STATUS_ERROR:
        {
            return "ERROR";
        }

        default:
        {
            break;
        }
    }

    return "?";
}

/*
d_test_report_status_style
  Gives the style's name a status carries.
*/
const char*
d_test_report_status_style(
    dj_test_status _status
)
{
    switch (_status)
    {
        case D_TEST_STATUS_PASSED:
        {
            return "verdict.pass";
        }

        case D_TEST_STATUS_FAILED:
        {
            return "verdict.fail";
        }

        case D_TEST_STATUS_SKIPPED:
        {
            return "verdict.skip";
        }

        case D_TEST_STATUS_PENDING:
        {
            return "verdict.pend";
        }

        case D_TEST_STATUS_ERROR:
        {
            return "verdict.error";
        }

        default:
        {
            break;
        }
    }

    return "";
}

/*
d_test_report_tally_text
  Writes "passed / total".
*/
char*
d_test_report_tally_text(
    size_t _passed,
    size_t _total,
    char*  _buffer
)
{
    char* end = NULL;

    // parameter validation
    if (_buffer == NULL)
    {
        return NULL;
    }

    end = d_internal_test_report_content_decimal(_passed,
                                                 _buffer);

    memcpy(end,
           " / ",
           3u);

    d_internal_test_report_content_decimal(_total,
                                           end + 3);

    return _buffer;
}


//==============================================================================
// 4.  THE EMITTERS
//==============================================================================

/*
d_test_report_emit_unit_table
  Emits one unit's assertions as a table.
*/
bool
d_test_report_emit_unit_table(
    const struct dj_test_report_unit* _unit,
    const struct dj_doc_renderer*     _renderer
)
{
    struct dj_doc_attributes centre = D_DOC_ATTRIBUTES_INIT;
    struct dj_doc_attributes right  = D_DOC_ATTRIBUTES_INIT;
    size_t                   i      = 0;
    bool                     ok     = true;

    // parameter validation
    if ( (_unit == NULL) ||
         (_renderer == NULL) )
    {
        return false;
    }

    ok = (d_doc_attributes_set(&centre,
                               D_DOC_ATTR_ALIGN,
                               "center") != 0);
    ok = (ok)  &&
         (d_doc_attributes_set(&right,
                               D_DOC_ATTR_ALIGN,
                               "right") != 0);

    // a unit's descriptor is prose above its assertions
    ok = (ok)  &&
         d_internal_test_report_content_prose(&_unit->description,
                                              _renderer);

    ok = (ok)  &&
         (d_doc_render_begin_table(_renderer,
                                   NULL) != 0);
    ok = (ok)  &&
         (d_doc_render_table_column(_renderer,
                                    "RESULT",
                                    6u,
                                    &centre) != 0);
    ok = (ok)  &&
         (d_doc_render_table_column(_renderer,
                                    "#",
                                    1u,
                                    &right) != 0);
    ok = (ok)  &&
         (d_doc_render_table_column(_renderer,
                                    "ASSERTION",
                                    9u,
                                    NULL) != 0);
    ok = (ok)  &&
         (d_doc_render_table_column(_renderer,
                                    "EXPECTED",
                                    8u,
                                    NULL) != 0);
    ok = (ok)  &&
         (d_doc_render_table_column(_renderer,
                                    "ACTUAL",
                                    6u,
                                    NULL) != 0);

    // a row for each check
    for (i = 0;
         ( (ok) &&
           (i < _unit->check_count) );
         ++i)
    {
        ok = d_internal_test_report_content_row(&_unit->checks[i],
                                                i,
                                                &right,
                                                _renderer);
    }

    ok = (ok)  &&
         (d_doc_render_end_table(_renderer) != 0);

    d_doc_attributes_free(&right);
    d_doc_attributes_free(&centre);

    return ok;
}

/*
d_test_report_emit_module_summary
  Emits one module's figures as labelled values.
*/
bool
d_test_report_emit_module_summary(
    const struct dj_test_report_module* _module,
    const struct dj_doc_renderer*       _renderer
)
{
    bool ok = true;

    // parameter validation
    if ( (_module == NULL) ||
         (_renderer == NULL) )
    {
        return false;
    }

    // a module's description is prose above its figures
    ok = d_internal_test_report_content_prose(&_module->description,
                                              _renderer);
    ok = (ok)  &&
         d_internal_test_report_content_count("Tests",
                                              _module->unit_count,
                                              _renderer);
    ok = (ok)  &&
         d_internal_test_report_content_tally(
             "Assertions",
             d_test_report_module_passed_checks(_module),
             d_test_report_module_total_checks(_module),
             NULL,
             _renderer);

    return ok;
}

/*
d_test_report_emit_run_summary
  Emits the whole run's figures.
*/
bool
d_test_report_emit_run_summary(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
)
{
    struct dj_doc_attributes verdict = D_DOC_ATTRIBUTES_INIT;
    size_t                   total   = 0;
    size_t                   passed  = 0;
    const char*              word    = NULL;
    bool                     ok      = true;

    // parameter validation
    if ( (_report == NULL) ||
         (_renderer == NULL) )
    {
        return false;
    }

    total  = d_test_report_total_checks(_report);
    passed = d_test_report_passed_checks(_report);
    word   = (passed == total) ? "PASSED" : "FAILED";

    // the overall verdict wears the same styles as a check's chip
    ok = (d_doc_attributes_set(
              &verdict,
              D_DOC_ATTR_STYLE,
              d_test_report_status_style((passed == total)
                                             ? D_TEST_STATUS_PASSED
                                             : D_TEST_STATUS_FAILED)) != 0);

    // the run's description, the figures, the verdict, the notes
    ok = (ok)  &&
         d_internal_test_report_content_prose(&_report->description,
                                              _renderer);
    ok = (ok)  &&
         d_internal_test_report_content_count("Modules",
                                              _report->module_count,
                                              _renderer);
    ok = (ok)  &&
         d_internal_test_report_content_tally("Assertions",
                                              passed,
                                              total,
                                              NULL,
                                              _renderer);
    ok = (ok)  &&
         (d_doc_render_key_value(_renderer,
                                 "Verdict",
                                 7u,
                                 word,
                                 6u,
                                 &verdict) != 0);
    ok = (ok)  &&
         d_internal_test_report_content_prose(&_report->notes,
                                              _renderer);

    d_doc_attributes_free(&verdict);

    return ok;
}


//==============================================================================
// 5.  BINDING
//==============================================================================

/*
d_test_report_binds_content
  Says whether `_report` binds `_key` at all.
*/
bool
d_test_report_binds_content(
    const struct dj_test_report* _report,
    const char*                  _key
)
{
    size_t m = 0;
    size_t u = 0;

    // parameter validation
    if ( (_report == NULL) ||
         (_key == NULL) )
    {
        return false;
    }

    return (d_internal_test_report_content_read(_report,
                                                _key,
                                                &m,
                                                &u) !=
            D_INTERNAL_TEST_REPORT_CONTENT_NONE);
}

/*
d_test_report_resolve_content
  Emits the content `_key` names, against `_report`.
*/
bool
d_test_report_resolve_content(
    const struct dj_test_report*  _report,
    const char*                   _key,
    const struct dj_doc_renderer* _renderer,
    bool*                         _found
)
{
    size_t m    = 0;
    size_t u    = 0;
    int    kind = D_INTERNAL_TEST_REPORT_CONTENT_NONE;

    // nothing found, until it is
    if (_found != NULL)
    {
        *_found = false;
    }

    // parameter validation
    if ( (_report == NULL)  ||
         (_key == NULL)     ||
         (_renderer == NULL) )
    {
        return false;
    }

    kind = d_internal_test_report_content_read(_report,
                                               _key,
                                               &m,
                                               &u);

    // a key this report does not bind is a graceful hole
    if (kind == D_INTERNAL_TEST_REPORT_CONTENT_NONE)
    {
        return true;
    }

    // found: what it names is emitted
    if (_found != NULL)
    {
        *_found = true;
    }

    switch (kind)
    {
        case D_INTERNAL_TEST_REPORT_CONTENT_RUN:
        {
            return d_test_report_emit_run_summary(_report,
                                                  _renderer);
        }

        case D_INTERNAL_TEST_REPORT_CONTENT_MODULE:
        {
            return d_test_report_emit_module_summary(&_report->modules[m],
                                                     _renderer);
        }

        default:
        {
            break;
        }
    }

    return d_test_report_emit_unit_table(&_report->modules[m].units[u],
                                         _renderer);
}

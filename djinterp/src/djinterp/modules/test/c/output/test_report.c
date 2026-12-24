/*******************************************************************************
* djinterp [test.output]                                           test_report.c
*
* The data model of a DTest run as it is reported, for C: the verdicts, the
* tallies, the pass rates and the file names of test_report.h.
*   The arrays grow by doubling, through one helper that takes an array's
* address as void* and moves the pointer with memcpy, which strict aliasing
* allows where a (void**) cast would not.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_report.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_report.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // realloc, free
#include <string.h>  // memcpy, memset, strlen
#include <time.h>    // time_t, time, struct tm, strftime
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/dtime.h"     // d_localtime
#include "../../../../../../inc/djinterp/c/dstring.h"   // dj_string
#include "../../../../../../inc/djinterp/modules/test/c/test_common.h"  // dj_test_status
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Makes room for one more element in an array, doubling its room when
 *        it is full.
 *
 * @param[in,out] _array     the array's address: a `T**` passed as void*.
 * @param[in,out] _capacity  the array's room, in elements.
 * @param[in]     _count     how many elements it holds.
 * @param[in]     _size      the size of one element.
 * @return `false` when memory could not be had, the array then as it was.
 */
static bool
d_internal_test_report_grow(
    void*   _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    void*  old   = NULL;
    void*  fresh = NULL;
    size_t room  = 0;

    // room enough already
    if (_count < *_capacity)
    {
        return true;
    }

    room = (*_capacity == 0) ? 4u : (*_capacity * 2u);

    // a room whose size in bytes would not fit
    if (room > ((size_t)-1 / _size))
    {
        return false;
    }

    memcpy(&old,
           _array,
           sizeof(old));

    fresh = realloc(old,
                    room * _size);

    // no memory
    if (fresh == NULL)
    {
        return false;
    }

    memcpy(_array,
           &fresh,
           sizeof(fresh));

    *_capacity = room;

    return true;
}

/**
 * @brief Sets one of the report's texts from a C string, or leaves it empty.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _cstr  the C string; `NULL` leaves `_text` as it is.
 * @return `false` when memory could not be had.
 */
static bool
d_internal_test_report_set(
    struct dj_string* _text,
    const char*       _cstr
)
{
    // nothing to set
    if (_cstr == NULL)
    {
        return true;
    }

    return d_string_assign_cstr(_text,
                                _cstr);
}

/**
 * @brief Cuts a string back to a length it had, after an append that failed
 *        part of the way.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _length  the length it had.
 * @return `false`, always, for the caller to return.
 */
static bool
d_internal_test_report_undo(
    struct dj_string* _out,
    size_t            _length
)
{
    // a buffer to cut back
    if (_out->text != NULL)
    {
        _out->size          = _length;
        _out->text[_length] = '\0';
    }

    return false;
}

/**
 * @brief Folds a unit's checks into a verdict: an empty unit is empty;
 *        otherwise the canonical order applies over the checks' statuses.
 *
 * @param[in] _unit  the unit.
 * @return the verdict.
 */
static int32_t
d_internal_test_report_derive(
    const struct dj_test_report_unit* _unit
)
{
    size_t passed_n  = 0;
    size_t failed_n  = 0;
    size_t skipped_n = 0;
    size_t pending_n = 0;
    size_t errors_n  = 0;
    size_t i         = 0;

    // each check, counted by its status
    for (i = 0; i < _unit->check_count; ++i)
    {
        switch (_unit->checks[i].status)
        {
            case D_TEST_STATUS_PASSED:
                ++passed_n;
                break;

            case D_TEST_STATUS_FAILED:
                ++failed_n;
                break;

            case D_TEST_STATUS_SKIPPED:
                ++skipped_n;
                break;

            case D_TEST_STATUS_PENDING:
                ++pending_n;
                break;

            default:
                ++errors_n;
                break;
        }
    }

    return d_test_report_verdict_from_counts(passed_n,
                                             failed_n,
                                             skipped_n,
                                             pending_n,
                                             errors_n);
}

/**
 * @brief Adds a check to a unit's array and derives the verdict again,
 *        unless it was pinned.
 *
 * @param[in,out] _unit   the unit.
 * @param[in,out] _check  the check, taken whole; left empty on success.
 * @return the stored check, or `NULL` when memory could not be had.
 */
static struct dj_test_report_check*
d_internal_test_report_push_check(
    struct dj_test_report_unit*  _unit,
    struct dj_test_report_check* _check
)
{
    struct dj_test_report_check* stored = NULL;

    // no room
    if (!d_internal_test_report_grow(&_unit->checks,
                                     &_unit->check_capacity,
                                     _unit->check_count,
                                     sizeof(struct dj_test_report_check)))
    {
        return NULL;
    }

    stored = &_unit->checks[_unit->check_count];

    memcpy(stored,
           _check,
           sizeof(*stored));
    ++_unit->check_count;

    d_test_report_check_init(_check);

    // the verdict follows the checks unless it was pinned
    if (!_unit->pinned)
    {
        _unit->verdict = d_internal_test_report_derive(_unit);
    }

    return stored;
}

/**
 * @brief Folds counts of passed, failed and pending parts into a verdict,
 *        for a module over its units and a report over its modules.
 *
 * @param[in]     _verdict  one part's verdict.
 * @param[in,out] _passed   the passed parts.
 * @param[in,out] _failed   the failed parts.
 * @param[in,out] _pending  the pending parts.
 */
static void
d_internal_test_report_tally(
    int32_t _verdict,
    size_t* _passed,
    size_t* _failed,
    size_t* _pending
)
{
    // an empty part, or no verdict, is passed over
    switch (_verdict)
    {
        case D_TEST_REPORT_PASSED:
            ++*_passed;
            break;

        case D_TEST_REPORT_FAILED:
            ++*_failed;
            break;

        case D_TEST_REPORT_PENDING:
            ++*_pending;
            break;

        default:
            break;
    }

    return;
}

/**
 * @brief Says whether a character is hostile to a file name.
 *
 * @param[in] _c  the character.
 * @return `true` for a path separator, a wildcard, reserved punctuation, a
 *         control character, a space or a tab.
 */
static bool
d_internal_test_report_hostile(
    char _c
)
{
    return ( (_c == '/')   ||
             (_c == '\\')  ||
             (_c == ':')   ||
             (_c == '*')   ||
             (_c == '?')   ||
             (_c == '"')   ||
             (_c == '<')   ||
             (_c == '>')   ||
             (_c == '|')   ||
             (_c == ' ')   ||
             (_c == '\t')  ||
             ((unsigned char)_c < 0x20u) );
}

/**
 * @brief Appends a C string, each character hostile to a file name made '_'.
 *
 * @param[in,out] _out   the string.
 * @param[in]     _text  the text; `NULL` for none.
 * @return `false` when memory could not be had.
 */
static bool
d_internal_test_report_clean(
    struct dj_string* _out,
    const char*       _text
)
{
    size_t i = 0;

    // nothing to append
    if (_text == NULL)
    {
        return true;
    }

    // each character, kept or replaced
    for (i = 0; _text[i] != '\0'; ++i)
    {
        const char c = d_internal_test_report_hostile(_text[i]) ? '_'
                                                                : _text[i];

        // no memory
        if (!d_string_append_char(_out,
                                  c))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Appends a C string as it is.
 *
 * @param[in,out] _out   the string.
 * @param[in]     _text  the text; `NULL` for none.
 * @return `false` when memory could not be had.
 */
static bool
d_internal_test_report_append(
    struct dj_string* _out,
    const char*       _text
)
{
    // nothing to append
    if ( (_text == NULL) ||
         (_text[0] == '\0') )
    {
        return true;
    }

    return d_string_append_cstr(_out,
                                _text);
}

// dj_internal_test_report_placeholder
//   struct: one placeholder of a file name's pattern, and which fact it
// brings in.
struct dj_internal_test_report_placeholder
{
    const char* token;   // as the pattern spells it
    size_t      length;  // its length
    int         fact;    // 0 module, 1 title, 2 index, 3 date, 4 time, 5 ext
};

// dj_internal_test_report_placeholders
//   constant: the placeholders a pattern may hold.
static const struct dj_internal_test_report_placeholder
    dj_internal_test_report_placeholders[] =
{
    { "{module}", 8u, 0 },
    { "{title}",  7u, 1 },
    { "{index}",  7u, 2 },
    { "{date}",   6u, 3 },
    { "{time}",   6u, 4 },
    { "{ext}",    5u, 5 }
};


//==============================================================================
// 2.  THE VERDICT
//==============================================================================

/*
d_test_report_verdict_word
  Gives a verdict's word for a line of status.
*/
const char*
d_test_report_verdict_word(
    int32_t _verdict
)
{
    switch (_verdict)
    {
        case D_TEST_REPORT_PASSED:
            return "PASS";

        case D_TEST_REPORT_FAILED:
            return "FAIL";

        case D_TEST_REPORT_PENDING:
            return "PENDING";

        default:
            return "EMPTY";
    }
}

/*
d_test_report_verdict_is_pass
  Says whether a verdict is a clean pass.
*/
bool
d_test_report_verdict_is_pass(
    int32_t _verdict
)
{
    return (_verdict == D_TEST_REPORT_PASSED);
}

/*
d_test_report_verdict_from_counts
  Folds counts of each status into a verdict, in the canonical order: empty,
then failed, then pending, then passed.
*/
int32_t
d_test_report_verdict_from_counts(
    size_t _passed,
    size_t _failed,
    size_t _skipped,
    size_t _pending,
    size_t _errors
)
{
    // nothing observed
    if ( (_passed == 0)   &&
         (_failed == 0)   &&
         (_skipped == 0)  &&
         (_pending == 0)  &&
         (_errors == 0) )
    {
        return D_TEST_REPORT_EMPTY;
    }

    // any failure or error
    if ( (_failed > 0) ||
         (_errors > 0) )
    {
        return D_TEST_REPORT_FAILED;
    }

    // any unfinished work
    if (_pending > 0)
    {
        return D_TEST_REPORT_PENDING;
    }

    return D_TEST_REPORT_PASSED;
}


//==============================================================================
// 3.  TEXT
//==============================================================================

/*
d_test_report_text
  Reads one of the report's texts as a C string.
*/
const char*
d_test_report_text(
    const struct dj_string* _text
)
{
    // no text, or none set
    if ( (_text == NULL) ||
         (_text->text == NULL) )
    {
        return "";
    }

    return _text->text;
}


//==============================================================================
// 4.  THE CHECK
//==============================================================================

/*
d_test_report_check_init
  Makes an empty, pending check.
*/
void
d_test_report_check_init(
    struct dj_test_report_check* _check
)
{
    // nothing to make
    if (_check == NULL)
    {
        return;
    }

    memset(_check,
           0,
           sizeof(*_check));

    _check->status = D_TEST_STATUS_PENDING;

    return;
}

/*
d_test_report_check_init_with
  Makes a check with a description and the status it resolved to.
*/
bool
d_test_report_check_init_with(
    struct dj_test_report_check* _check,
    const char*                  _description,
    dj_test_status               _status
)
{
    return d_test_report_check_init_detail(_check,
                                           _description,
                                           _status,
                                           NULL,
                                           NULL,
                                           NULL);
}

/*
d_test_report_check_init_detail
  Makes a check that also carries its assertion's detail: the expression
asserted and the values expected and found, as text.
*/
bool
d_test_report_check_init_detail(
    struct dj_test_report_check* _check,
    const char*                  _description,
    dj_test_status               _status,
    const char*                  _expression,
    const char*                  _expected,
    const char*                  _actual
)
{
    // nothing to make
    if (_check == NULL)
    {
        return false;
    }

    d_test_report_check_init(_check);
    _check->status = _status;

    // every text, or none
    if ( (!d_internal_test_report_set(&_check->description,
                                      _description))  ||
         (!d_internal_test_report_set(&_check->expression,
                                      _expression))   ||
         (!d_internal_test_report_set(&_check->expected,
                                      _expected))     ||
         (!d_internal_test_report_set(&_check->actual,
                                      _actual)) )
    {
        d_test_report_check_free(_check);

        return false;
    }

    return true;
}

/*
d_test_report_check_say_n
  Adds a line to what a check said, as text that may hold a NUL.
*/
bool
d_test_report_check_say_n(
    struct dj_test_report_check* _check,
    const char*                  _text,
    size_t                       _length
)
{
    struct dj_string line = { 0, NULL, 0 };

    // nothing to say it of, or bytes missing
    if ( (_check == NULL) ||
         ( (_text == NULL) &&
           (_length > 0) ) )
    {
        return false;
    }

    // the line, then room for it
    if ( (!d_string_assign_buffer(&line,
                                  (_text != NULL) ? _text : "",
                                  _length)) ||
         (!d_internal_test_report_grow(&_check->said,
                                       &_check->said_capacity,
                                       _check->said_count,
                                       sizeof(struct dj_string))) )
    {
        d_string_free_contents(&line);

        return false;
    }

    memcpy(&_check->said[_check->said_count],
           &line,
           sizeof(line));
    ++_check->said_count;

    return true;
}

/*
d_test_report_check_say
  Adds a line to what a check said.
*/
bool
d_test_report_check_say(
    struct dj_test_report_check* _check,
    const char*                  _text
)
{
    // nothing to say
    if (_text == NULL)
    {
        return false;
    }

    return d_test_report_check_say_n(_check,
                                     _text,
                                     strlen(_text));
}

/*
d_test_report_check_passed
  Says whether a check resolved to passed.
*/
bool
d_test_report_check_passed(
    const struct dj_test_report_check* _check
)
{
    return ( (_check != NULL) &&
             (_check->status == D_TEST_STATUS_PASSED) );
}

/*
d_test_report_check_checks_made
  Gives how many checks a row stands for: its counted ones, or itself.
*/
size_t
d_test_report_check_checks_made(
    const struct dj_test_report_check* _check
)
{
    // no check
    if (_check == NULL)
    {
        return 0;
    }

    return _check->counted ? _check->count : 1u;
}

/*
d_test_report_check_checks_passed
  Gives how many of a row's checks passed. An uncounted row that is skipped
or pending is made but neither passed nor failed.
*/
size_t
d_test_report_check_checks_passed(
    const struct dj_test_report_check* _check
)
{
    // no check
    if (_check == NULL)
    {
        return 0;
    }

    // a counted row: the ones that did not fail
    if (_check->counted)
    {
        return (_check->count >= _check->count_failed)
            ? (_check->count - _check->count_failed)
            : 0u;
    }

    return (_check->status == D_TEST_STATUS_PASSED) ? 1u : 0u;
}

/*
d_test_report_check_checks_failed
  Gives how many of a row's checks failed; failed takes in errored.
*/
size_t
d_test_report_check_checks_failed(
    const struct dj_test_report_check* _check
)
{
    // no check
    if (_check == NULL)
    {
        return 0;
    }

    // a counted row: the ones it counted as failed
    if (_check->counted)
    {
        return _check->count_failed;
    }

    return ( (_check->status == D_TEST_STATUS_FAILED) ||
             (_check->status == D_TEST_STATUS_ERROR) ) ? 1u : 0u;
}

/*
d_test_report_check_free
  Releases what a check holds.
*/
void
d_test_report_check_free(
    struct dj_test_report_check* _check
)
{
    size_t i = 0;

    // nothing to release
    if (_check == NULL)
    {
        return;
    }

    d_string_free_contents(&_check->description);
    d_string_free_contents(&_check->expression);
    d_string_free_contents(&_check->expected);
    d_string_free_contents(&_check->actual);

    // each line it said
    for (i = 0; i < _check->said_count; ++i)
    {
        d_string_free_contents(&_check->said[i]);
    }

    free(_check->said);
    d_test_report_check_init(_check);

    return;
}


//==============================================================================
// 5.  THE UNIT
//==============================================================================

/*
d_test_report_unit_init
  Makes an empty, unnamed unit.
*/
void
d_test_report_unit_init(
    struct dj_test_report_unit* _unit
)
{
    // nothing to make
    if (_unit == NULL)
    {
        return;
    }

    memset(_unit,
           0,
           sizeof(*_unit));

    _unit->verdict = D_TEST_REPORT_EMPTY;

    return;
}

/*
d_test_report_unit_init_named
  Makes a named, empty unit, with a descriptor (a spec block's, say) rendered
as the test card's line of description.
*/
bool
d_test_report_unit_init_named(
    struct dj_test_report_unit* _unit,
    const char*                 _name,
    const char*                 _description
)
{
    // nothing to make
    if (_unit == NULL)
    {
        return false;
    }

    d_test_report_unit_init(_unit);

    // both texts, or neither
    if ( (!d_internal_test_report_set(&_unit->name,
                                      _name)) ||
         (!d_internal_test_report_set(&_unit->description,
                                      _description)) )
    {
        d_test_report_unit_free(_unit);

        return false;
    }

    return true;
}

/*
d_test_report_unit_add_check
  Adds a check with a description and a status.
*/
struct dj_test_report_check*
d_test_report_unit_add_check(
    struct dj_test_report_unit* _unit,
    const char*                 _description,
    dj_test_status              _status
)
{
    return d_test_report_unit_add_check_detail(_unit,
                                               _description,
                                               _status,
                                               NULL,
                                               NULL,
                                               NULL);
}

/*
d_test_report_unit_add_check_detail
  Adds a check carrying its assertion's detail.
*/
struct dj_test_report_check*
d_test_report_unit_add_check_detail(
    struct dj_test_report_unit* _unit,
    const char*                 _description,
    dj_test_status              _status,
    const char*                 _expression,
    const char*                 _expected,
    const char*                 _actual
)
{
    struct dj_test_report_check  check;   // filled
    struct dj_test_report_check* stored = NULL;

    // nothing to add to, or no memory for the check
    if ( (_unit == NULL) ||
         (!d_test_report_check_init_detail(&check,
                                           _description,
                                           _status,
                                           _expression,
                                           _expected,
                                           _actual)) )
    {
        return NULL;
    }

    stored = d_internal_test_report_push_check(_unit,
                                               &check);

    // no room: the check goes
    if (stored == NULL)
    {
        d_test_report_check_free(&check);
    }

    return stored;
}

/*
d_test_report_unit_take_check
  Adds a check built whole, such as a counted row, taking what it holds.
*/
struct dj_test_report_check*
d_test_report_unit_take_check(
    struct dj_test_report_unit*  _unit,
    struct dj_test_report_check* _check
)
{
    // nothing to add, or to add to
    if ( (_unit == NULL) ||
         (_check == NULL) )
    {
        return NULL;
    }

    return d_internal_test_report_push_check(_unit,
                                             _check);
}

/*
d_test_report_unit_add_result
  Adds a check that passed or failed as `_ok` says: the natural call for a
runner that records a boolean leaf.
*/
struct dj_test_report_check*
d_test_report_unit_add_result(
    struct dj_test_report_unit* _unit,
    const char*                 _description,
    bool                        _ok
)
{
    return d_test_report_unit_add_check(_unit,
                                        _description,
                                        _ok ? D_TEST_STATUS_PASSED
                                            : D_TEST_STATUS_FAILED);
}

/*
d_test_report_unit_add_result_detail
  Adds a check that passed or failed as `_ok` says, with its assertion's
detail. The expression doubles as its description, so a live console line
reads it, and the values fill the report's EXPECTED and ACTUAL columns.
*/
struct dj_test_report_check*
d_test_report_unit_add_result_detail(
    struct dj_test_report_unit* _unit,
    const char*                 _expression,
    const char*                 _expected,
    const char*                 _actual,
    bool                        _ok
)
{
    return d_test_report_unit_add_check_detail(_unit,
                                               _expression,
                                               _ok ? D_TEST_STATUS_PASSED
                                                   : D_TEST_STATUS_FAILED,
                                               _expression,
                                               _expected,
                                               _actual);
}

/*
d_test_report_unit_set_verdict
  Pins a unit's verdict, so later checks no longer derive it: for a unit
whose conclusion is decided by something other than its recorded checks.
*/
void
d_test_report_unit_set_verdict(
    struct dj_test_report_unit* _unit,
    int32_t                     _verdict
)
{
    // nothing to pin
    if (_unit == NULL)
    {
        return;
    }

    _unit->verdict = _verdict;
    _unit->pinned  = true;

    return;
}

/*
d_test_report_unit_passed
  Says whether a unit's verdict is a clean pass.
*/
bool
d_test_report_unit_passed(
    const struct dj_test_report_unit* _unit
)
{
    return ( (_unit != NULL) &&
             d_test_report_verdict_is_pass(_unit->verdict) );
}

/*
d_test_report_unit_total_checks
  Gives a unit's count of assertions: a counted row adds the checks it
counted, any other row one.
*/
size_t
d_test_report_unit_total_checks(
    const struct dj_test_report_unit* _unit
)
{
    size_t n = 0;
    size_t i = 0;

    // no unit
    if (_unit == NULL)
    {
        return 0;
    }

    // each row's share
    for (i = 0; i < _unit->check_count; ++i)
    {
        n += d_test_report_check_checks_made(&_unit->checks[i]);
    }

    return n;
}

/*
d_test_report_unit_passed_checks
  Gives how many of a unit's assertions passed.
*/
size_t
d_test_report_unit_passed_checks(
    const struct dj_test_report_unit* _unit
)
{
    size_t n = 0;
    size_t i = 0;

    // no unit
    if (_unit == NULL)
    {
        return 0;
    }

    // each row's share
    for (i = 0; i < _unit->check_count; ++i)
    {
        n += d_test_report_check_checks_passed(&_unit->checks[i]);
    }

    return n;
}

/*
d_test_report_unit_failed_checks
  Gives how many of a unit's assertions failed or errored.
*/
size_t
d_test_report_unit_failed_checks(
    const struct dj_test_report_unit* _unit
)
{
    size_t n = 0;
    size_t i = 0;

    // no unit
    if (_unit == NULL)
    {
        return 0;
    }

    // each row's share
    for (i = 0; i < _unit->check_count; ++i)
    {
        n += d_test_report_check_checks_failed(&_unit->checks[i]);
    }

    return n;
}

/*
d_test_report_unit_free
  Releases what a unit holds, its checks with it.
*/
void
d_test_report_unit_free(
    struct dj_test_report_unit* _unit
)
{
    size_t i = 0;

    // nothing to release
    if (_unit == NULL)
    {
        return;
    }

    // each check
    for (i = 0; i < _unit->check_count; ++i)
    {
        d_test_report_check_free(&_unit->checks[i]);
    }

    free(_unit->checks);
    d_string_free_contents(&_unit->name);
    d_string_free_contents(&_unit->description);
    d_test_report_unit_init(_unit);

    return;
}


//==============================================================================
// 6.  THE MODULE
//==============================================================================

/*
d_test_report_module_init
  Makes an empty, unnamed module.
*/
void
d_test_report_module_init(
    struct dj_test_report_module* _module
)
{
    // nothing to make
    if (_module == NULL)
    {
        return;
    }

    memset(_module,
           0,
           sizeof(*_module));

    return;
}

/*
d_test_report_module_init_named
  Makes a named, described, empty module.
*/
bool
d_test_report_module_init_named(
    struct dj_test_report_module* _module,
    const char*                   _name,
    const char*                   _description
)
{
    // nothing to make
    if (_module == NULL)
    {
        return false;
    }

    d_test_report_module_init(_module);

    // both texts, or neither
    if ( (!d_internal_test_report_set(&_module->name,
                                      _name)) ||
         (!d_internal_test_report_set(&_module->description,
                                      _description)) )
    {
        d_test_report_module_free(_module);

        return false;
    }

    return true;
}

/*
d_test_report_module_take_unit
  Adds a unit built whole, taking what it holds.
*/
struct dj_test_report_unit*
d_test_report_module_take_unit(
    struct dj_test_report_module* _module,
    struct dj_test_report_unit*   _unit
)
{
    struct dj_test_report_unit* stored = NULL;

    // nothing to add, to add to, or no room
    if ( (_module == NULL)  ||
         (_unit == NULL)    ||
         (!d_internal_test_report_grow(&_module->units,
                                       &_module->unit_capacity,
                                       _module->unit_count,
                                       sizeof(struct dj_test_report_unit))) )
    {
        return NULL;
    }

    stored = &_module->units[_module->unit_count];

    memcpy(stored,
           _unit,
           sizeof(*stored));
    ++_module->unit_count;

    d_test_report_unit_init(_unit);

    return stored;
}

/*
d_test_report_module_add_unit
  Adds a new, named unit to fill.
*/
struct dj_test_report_unit*
d_test_report_module_add_unit(
    struct dj_test_report_module* _module,
    const char*                   _name,
    const char*                   _description
)
{
    struct dj_test_report_unit  unit;   // filled
    struct dj_test_report_unit* stored = NULL;

    // nothing to add to, or no memory for the unit
    if ( (_module == NULL) ||
         (!d_test_report_unit_init_named(&unit,
                                         _name,
                                         _description)) )
    {
        return NULL;
    }

    stored = d_test_report_module_take_unit(_module,
                                            &unit);

    // no room: the unit goes
    if (stored == NULL)
    {
        d_test_report_unit_free(&unit);
    }

    return stored;
}

/*
d_test_report_module_add_result_unit
  Adds a unit named `_name` of one check, of the same name, that passed or
failed as `_ok` says: the natural shape for a runner whose tests are leaves.
*/
struct dj_test_report_unit*
d_test_report_module_add_result_unit(
    struct dj_test_report_module* _module,
    const char*                   _name,
    bool                          _ok
)
{
    struct dj_test_report_unit  unit;   // filled
    struct dj_test_report_unit* stored = NULL;

    // nothing to add to, or no memory for the unit and its check
    if ( (_module == NULL) ||
         (!d_test_report_unit_init_named(&unit,
                                         _name,
                                         NULL)) )
    {
        return NULL;
    }

    // its one check
    if (d_test_report_unit_add_result(&unit,
                                      _name,
                                      _ok) != NULL)
    {
        stored = d_test_report_module_take_unit(_module,
                                                &unit);
    }

    // no memory: the unit goes
    if (stored == NULL)
    {
        d_test_report_unit_free(&unit);
    }

    return stored;
}

/*
d_test_report_module_total_units
  Gives how many unit tests a module has.
*/
size_t
d_test_report_module_total_units(
    const struct dj_test_report_module* _module
)
{
    return (_module != NULL) ? _module->unit_count : 0u;
}

/*
d_test_report_module_passed_units
  Gives how many of a module's unit tests passed.
*/
size_t
d_test_report_module_passed_units(
    const struct dj_test_report_module* _module
)
{
    size_t n = 0;
    size_t i = 0;

    // no module
    if (_module == NULL)
    {
        return 0;
    }

    // each unit that passed
    for (i = 0; i < _module->unit_count; ++i)
    {
        n += d_test_report_unit_passed(&_module->units[i]) ? 1u : 0u;
    }

    return n;
}

/*
d_test_report_module_failed_units
  Gives how many of a module's unit tests did not pass: those that failed,
and those neither passed nor empty.
*/
size_t
d_test_report_module_failed_units(
    const struct dj_test_report_module* _module
)
{
    size_t n = 0;
    size_t i = 0;

    // no module
    if (_module == NULL)
    {
        return 0;
    }

    // each unit that failed, or that is neither passed nor empty
    for (i = 0; i < _module->unit_count; ++i)
    {
        const struct dj_test_report_unit* unit = &_module->units[i];

        // failed, or neither passed nor empty
        if ( (unit->verdict == D_TEST_REPORT_FAILED) ||
             ( (!d_test_report_unit_passed(unit)) &&
               (unit->verdict != D_TEST_REPORT_EMPTY) ) )
        {
            ++n;
        }
    }

    return n;
}

/*
d_test_report_module_total_checks
  Gives a module's count of assertions, over every check.
*/
size_t
d_test_report_module_total_checks(
    const struct dj_test_report_module* _module
)
{
    size_t n = 0;
    size_t i = 0;

    // no module
    if (_module == NULL)
    {
        return 0;
    }

    // each unit's share
    for (i = 0; i < _module->unit_count; ++i)
    {
        n += d_test_report_unit_total_checks(&_module->units[i]);
    }

    return n;
}

/*
d_test_report_module_passed_checks
  Gives how many of a module's assertions passed.
*/
size_t
d_test_report_module_passed_checks(
    const struct dj_test_report_module* _module
)
{
    size_t n = 0;
    size_t i = 0;

    // no module
    if (_module == NULL)
    {
        return 0;
    }

    // each unit's share
    for (i = 0; i < _module->unit_count; ++i)
    {
        n += d_test_report_unit_passed_checks(&_module->units[i]);
    }

    return n;
}

/*
d_test_report_module_failed_checks
  Gives how many of a module's assertions failed or errored.
*/
size_t
d_test_report_module_failed_checks(
    const struct dj_test_report_module* _module
)
{
    size_t n = 0;
    size_t i = 0;

    // no module
    if (_module == NULL)
    {
        return 0;
    }

    // each unit's share
    for (i = 0; i < _module->unit_count; ++i)
    {
        n += d_test_report_unit_failed_checks(&_module->units[i]);
    }

    return n;
}

/*
d_test_report_module_verdict
  Gives a module's conclusion, folded over its units' verdicts; an empty unit
is passed over.
*/
int32_t
d_test_report_module_verdict(
    const struct dj_test_report_module* _module
)
{
    size_t passed_n  = 0;
    size_t failed_n  = 0;
    size_t pending_n = 0;
    size_t i         = 0;

    // no module
    if (_module == NULL)
    {
        return D_TEST_REPORT_EMPTY;
    }

    // each unit, counted by its verdict
    for (i = 0; i < _module->unit_count; ++i)
    {
        d_internal_test_report_tally(_module->units[i].verdict,
                                     &passed_n,
                                     &failed_n,
                                     &pending_n);
    }

    return d_test_report_verdict_from_counts(passed_n,
                                             failed_n,
                                             0u,
                                             pending_n,
                                             0u);
}

/*
d_test_report_module_passed
  Says whether a module's verdict is a clean pass.
*/
bool
d_test_report_module_passed(
    const struct dj_test_report_module* _module
)
{
    return d_test_report_verdict_is_pass(d_test_report_module_verdict(_module));
}

/*
d_test_report_module_free
  Releases what a module holds, its units with it.
*/
void
d_test_report_module_free(
    struct dj_test_report_module* _module
)
{
    size_t i = 0;

    // nothing to release
    if (_module == NULL)
    {
        return;
    }

    // each unit
    for (i = 0; i < _module->unit_count; ++i)
    {
        d_test_report_unit_free(&_module->units[i]);
    }

    free(_module->units);
    d_string_free_contents(&_module->name);
    d_string_free_contents(&_module->description);
    d_test_report_module_init(_module);

    return;
}


//==============================================================================
// 7.  THE REPORT
//==============================================================================

/*
d_test_report_init
  Makes an empty, untitled report.
*/
void
d_test_report_init(
    struct dj_test_report* _report
)
{
    // nothing to make
    if (_report == NULL)
    {
        return;
    }

    memset(_report,
           0,
           sizeof(*_report));

    return;
}

/*
d_test_report_take_module
  Adds a module built whole, taking what it holds.
*/
struct dj_test_report_module*
d_test_report_take_module(
    struct dj_test_report*        _report,
    struct dj_test_report_module* _module
)
{
    struct dj_test_report_module* stored = NULL;

    // nothing to add, to add to, or no room
    if ( (_report == NULL)  ||
         (_module == NULL)  ||
         (!d_internal_test_report_grow(&_report->modules,
                                       &_report->module_capacity,
                                       _report->module_count,
                                       sizeof(struct dj_test_report_module))) )
    {
        return NULL;
    }

    stored = &_report->modules[_report->module_count];

    memcpy(stored,
           _module,
           sizeof(*stored));
    ++_report->module_count;

    d_test_report_module_init(_module);

    return stored;
}

/*
d_test_report_add_module
  Adds a new module with a name and a description, to fill.
*/
struct dj_test_report_module*
d_test_report_add_module(
    struct dj_test_report* _report,
    const char*            _name,
    const char*            _description
)
{
    struct dj_test_report_module  module;   // filled
    struct dj_test_report_module* stored = NULL;

    // nothing to add to, or no memory for the module
    if ( (_report == NULL) ||
         (!d_test_report_module_init_named(&module,
                                           _name,
                                           _description)) )
    {
        return NULL;
    }

    stored = d_test_report_take_module(_report,
                                       &module);

    // no room: the module goes
    if (stored == NULL)
    {
        d_test_report_module_free(&module);
    }

    return stored;
}

/*
d_test_report_total_modules
  Gives how many modules a run has.
*/
size_t
d_test_report_total_modules(
    const struct dj_test_report* _report
)
{
    return (_report != NULL) ? _report->module_count : 0u;
}

/*
d_test_report_passed_modules
  Gives how many of a run's modules passed.
*/
size_t
d_test_report_passed_modules(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module that passed
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_passed(&_report->modules[i]) ? 1u : 0u;
    }

    return n;
}

/*
d_test_report_failed_modules
  Gives how many of a run's modules did not pass; an empty module is among
them, as the C++ face counts it.
*/
size_t
d_test_report_failed_modules(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module that did not pass
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_passed(&_report->modules[i]) ? 0u : 1u;
    }

    return n;
}

/*
d_test_report_total_units
  Gives a run's count of unit tests, across modules.
*/
size_t
d_test_report_total_units(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module's share
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_total_units(&_report->modules[i]);
    }

    return n;
}

/*
d_test_report_passed_units
  Gives how many of a run's unit tests passed.
*/
size_t
d_test_report_passed_units(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module's share
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_passed_units(&_report->modules[i]);
    }

    return n;
}

/*
d_test_report_failed_units
  Gives how many of a run's unit tests did not pass.
*/
size_t
d_test_report_failed_units(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module's share
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_failed_units(&_report->modules[i]);
    }

    return n;
}

/*
d_test_report_total_checks
  Gives a run's count of assertions, across modules.
*/
size_t
d_test_report_total_checks(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module's share
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_total_checks(&_report->modules[i]);
    }

    return n;
}

/*
d_test_report_passed_checks
  Gives how many of a run's assertions passed.
*/
size_t
d_test_report_passed_checks(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module's share
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_passed_checks(&_report->modules[i]);
    }

    return n;
}

/*
d_test_report_failed_checks
  Gives how many of a run's assertions failed or errored.
*/
size_t
d_test_report_failed_checks(
    const struct dj_test_report* _report
)
{
    size_t n = 0;
    size_t i = 0;

    // no report
    if (_report == NULL)
    {
        return 0;
    }

    // each module's share
    for (i = 0; i < _report->module_count; ++i)
    {
        n += d_test_report_module_failed_checks(&_report->modules[i]);
    }

    return n;
}

/*
d_test_report_verdict
  Gives a run's conclusion, folded over its modules' verdicts; an empty
module is passed over.
*/
int32_t
d_test_report_verdict(
    const struct dj_test_report* _report
)
{
    size_t passed_n  = 0;
    size_t failed_n  = 0;
    size_t pending_n = 0;
    size_t i         = 0;

    // no report
    if (_report == NULL)
    {
        return D_TEST_REPORT_EMPTY;
    }

    // each module, counted by its verdict
    for (i = 0; i < _report->module_count; ++i)
    {
        d_internal_test_report_tally(
            d_test_report_module_verdict(&_report->modules[i]),
            &passed_n,
            &failed_n,
            &pending_n);
    }

    return d_test_report_verdict_from_counts(passed_n,
                                             failed_n,
                                             0u,
                                             pending_n,
                                             0u);
}

/*
d_test_report_passed
  Says whether a run is clean: its verdict is a pass.
*/
bool
d_test_report_passed(
    const struct dj_test_report* _report
)
{
    return d_test_report_verdict_is_pass(d_test_report_verdict(_report));
}

/*
d_test_report_exit_code
  Gives the process's conventional result for a test executable.
*/
int
d_test_report_exit_code(
    const struct dj_test_report* _report
)
{
    return d_test_report_passed(_report) ? 0 : 1;
}

/*
d_test_report_free
  Releases what a report holds, its modules with it.
*/
void
d_test_report_free(
    struct dj_test_report* _report
)
{
    size_t i = 0;

    // nothing to release
    if (_report == NULL)
    {
        return;
    }

    // each module
    for (i = 0; i < _report->module_count; ++i)
    {
        d_test_report_module_free(&_report->modules[i]);
    }

    free(_report->modules);
    d_string_free_contents(&_report->title);
    d_string_free_contents(&_report->subtitle);
    d_string_free_contents(&_report->author);
    d_string_free_contents(&_report->description);
    d_string_free_contents(&_report->notes);
    d_test_report_init(_report);

    return;
}


//==============================================================================
// 8.  PASS RATES
//==============================================================================

/*
d_test_report_pass_rate
  Appends `_passed` of `_total` as a percentage, "NN.NN%", to two places, as
the rendered summaries show it.
*/
bool
d_test_report_pass_rate(
    size_t            _passed,
    size_t            _total,
    struct dj_string* _out
)
{
    char buf[48] = { 0 };

    // nowhere to write
    if (_out == NULL)
    {
        return false;
    }

    // nothing to divide by
    if (_total == 0)
    {
        return d_string_append_cstr(_out,
                                    "0.00%");
    }

    (void)snprintf(buf,
                   sizeof(buf),
                   "%.2f%%",
                   ((double)_passed / (double)_total) * 100.0);

    return d_string_append_cstr(_out,
                                buf);
}

/*
d_test_report_ratio
  Appends the fraction "passed/total", such as "80/93".
*/
bool
d_test_report_ratio(
    size_t            _passed,
    size_t            _total,
    struct dj_string* _out
)
{
    char buf[48] = { 0 };

    // nowhere to write
    if (_out == NULL)
    {
        return false;
    }

    (void)snprintf(buf,
                   sizeof(buf),
                   "%zu/%zu",
                   _passed,
                   _total);

    return d_string_append_cstr(_out,
                                buf);
}


//==============================================================================
// 9.  FILE NAMES
//==============================================================================

/*
d_test_report_file_name
  Appends a file name's pattern lowered into a concrete name, the run's facts
folded in, {date} and {time} from the local clock now.
*/
bool
d_test_report_file_name(
    const char*       _pattern,
    const char*       _module,
    size_t            _index,
    const char*       _title,
    const char*       _ext,
    struct dj_string* _out
)
{
    const time_t now      = time(NULL);
    struct tm    tmv;      // filled
    char         date[16] = { 0 };
    char         hour[16] = { 0 };

    memset(&tmv,
           0,
           sizeof(tmv));

    // local time, when it can be read
    if (d_localtime(&now,
                    &tmv) != NULL)
    {
        // the date, or nothing when it does not fit
        if (strftime(date,
                     sizeof(date),
                     "%Y%m%d",
                     &tmv) == 0)
        {
            date[0] = '\0';
        }

        // the time, likewise
        if (strftime(hour,
                     sizeof(hour),
                     "%H%M%S",
                     &tmv) == 0)
        {
            hour[0] = '\0';
        }
    }

    return d_test_report_file_name_at(_pattern,
                                      _module,
                                      _index,
                                      _title,
                                      _ext,
                                      date,
                                      hour,
                                      _out);
}

/*
d_test_report_file_name_at
  As d_test_report_file_name, with {date} and {time} given: for a caller that
names a whole run's files at one moment, and for tests.
*/
bool
d_test_report_file_name_at(
    const char*       _pattern,
    const char*       _module,
    size_t            _index,
    const char*       _title,
    const char*       _ext,
    const char*       _date,
    const char*       _time,
    struct dj_string* _out
)
{
    const char* pattern   = "{module}.{ext}";
    size_t      start     = 0;
    size_t      i         = 0;
    char        index[32] = { 0 };

    // nowhere to write
    if (_out == NULL)
    {
        return false;
    }

    // a pattern of the caller's
    if ( (_pattern != NULL) &&
         (_pattern[0] != '\0') )
    {
        pattern = _pattern;
    }

    start = _out->size;

    (void)snprintf(index,
                   sizeof(index),
                   "%zu",
                   _index);

    // the pattern, once: a placeholder's text is not read again
    while (pattern[i] != '\0')
    {
        const char* facts[6] = { NULL, NULL, NULL, NULL, NULL, NULL };
        size_t      k        = 0;
        bool        ok       = true;
        bool        found    = false;

        facts[0] = _module;
        facts[1] = _title;
        facts[2] = index;
        facts[3] = _date;
        facts[4] = _time;
        facts[5] = _ext;

        // a placeholder at this place
        for (k = 0; k < 6u; ++k)
        {
            const struct dj_internal_test_report_placeholder* p =
                &dj_internal_test_report_placeholders[k];

            // not this one
            if (strncmp(pattern + i,
                        p->token,
                        p->length) != 0)
            {
                continue;
            }

            // a name and a title are cleaned; the rest go in as they are
            ok    = (p->fact <= 1)
                ? d_internal_test_report_clean(_out,
                                               facts[p->fact])
                : d_internal_test_report_append(_out,
                                                facts[p->fact]);
            i    += p->length;
            found = true;

            break;
        }

        // a literal character
        if (!found)
        {
            ok = d_string_append_char(_out,
                                      pattern[i]);
            ++i;
        }

        // no memory: the string as it was
        if (!ok)
        {
            return d_internal_test_report_undo(_out,
                                               start);
        }
    }

    return true;
}

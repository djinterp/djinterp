/*******************************************************************************
* djinterp [log]                                     log_lines_contracts_tests.c
*
*   The log's lines, in DTest's C face: whatever a record holds, each of the
* log's own writers makes one line of it, as log.h says. A name with a line
* break in it starts no record of its own; a byte that is not UTF-8 loses no
* record of a text log, and leaves the stream able to take the next; and over
* random records, of random facts and settings, a line holds no control
* character, and one of JSON lines or OTLP is JSON, read here strictly.
*   The sequence of random numbers is the same each run.
*
*
* requires:  C17
* path:      /tests/djinterp/c/log/log_lines_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./log_lines_contracts_tests.h"  // corresponding header

// std
#include <stdio.h>   // printf
#include <string.h>  // memcmp, memset, strchr, strcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/log/log.h"               // under test
#include "../../../../inc/djinterp/c/log/log_options.h"       // its settings
#include "../../../../inc/djinterp/c/option/option_env.h"     // set by id
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"  // streams
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_LL_CODES
//   table: the suite's module: a code whose template takes two texts and a
// number, and one that is a text alone.
#define D_TESTS_LL_CODES(X, m)                                                 \
    X(m, 1, login, RESOURCE_BUDGET, FAILED,                                    \
      "login of {user} from {host} failed {count} times", (user, host, count)) \
    X(m, 2, note, RESOURCE_BUDGET, FAILED, "{note}", (note))

D_LOG_CODES_DECLARE(tll,
                    D_TESTS_LL_CODES)
D_LOG_CODES_DEFINE(tll,
                   "tll",
                   D_TESTS_LL_CODES)

// dj_tests_ll_out
//   struct: the log's destination: a fixed stream over a buffer that any
// record fits.
struct dj_tests_ll_out
{
    char                    text[1 << 17];
    struct dj_ostream       os;
    struct dj_ostream_fixed fixed;
};

static struct dj_tests_ll_out dj_internal_ll_out;

/**
 * @brief The fixed clock: 2025-11-13T15:04:05Z.
 *
 * @param[in] _context  unused.
 * @return the time.
 */
static
uint64_t
d_internal_ll_clock(
    void* _context
)
{
    (void)_context;

    return (uint64_t)1763046245u * 1000000000u;
}

/**
 * @brief The log back to its defaults, in a format: settings unbound, the
 *        fixed clock, an empty destination.
 *
 * @param[in] _format  D_LOG_FORMAT_*.
 */
static
void
d_internal_ll_reset(
    uint32_t _format
)
{
    // the log's djin, where it is built, back to its defaults
    if (d_log_djin() != NULL)
    {
        d_option_env_clear(d_log_djin());
        (void)d_option_env_set_int(d_log_djin(),
                                   D_OPTION_ENV_GLOBAL,
                                   D_LOG_VAR_FORMAT,
                                   (int64_t)_format);
    }

    dj_internal_ll_out.text[0] = '\0';
    (void)d_ostream_init_fixed(&dj_internal_ll_out.os,
                               &dj_internal_ll_out.fixed,
                               dj_internal_ll_out.text,
                               sizeof(dj_internal_ll_out.text),
                               1);
    d_log_set_stream(&dj_internal_ll_out.os);
    d_log_set_writer(NULL,
                     NULL);
    d_log_set_clock(d_internal_ll_clock,
                    NULL);

    return;
}

/**
 * @brief Whether the log wrote a number of lines, each ended, with no control
 *        character within; prints what it wrote when not.
 *
 * @param[in] _lines  how many.
 * @return true when it did.
 */
static
bool
d_internal_ll_lines(
    size_t _lines
)
{
    const size_t size    = (size_t)d_ostream_written(&dj_internal_ll_out.os);
    size_t       lines   = 0u;
    size_t       control = 0u;

    for (size_t i = 0u; i < size; ++i)
    {
        const unsigned char c = (unsigned char)dj_internal_ll_out.text[i];

        lines   += (c == '\n') ? 1u : 0u;
        control += ( (c < 0x20u) &&
                     (c != '\n') ) ? 1u : 0u;
    }

    const bool right = (lines == _lines)  &&
                       (control == 0u)    &&
                       ( (size == 0u) ||
                         (dj_internal_ll_out.text[size - 1u] == '\n') );

    // what it wrote says what went wrong
    if (!right)
    {
        printf("      wrote %u lines, %u control characters: [%s]\n",
               (unsigned int)lines,
               (unsigned int)control,
               dj_internal_ll_out.text);
    }

    return right;
}


//==============================================================================
// 2.  JSON, READ STRICTLY
//==============================================================================
//   RFC 8259's grammar and RFC 3629's UTF-8, nothing more taken: each function
// reads one thing where the text stands and moves past it, and says whether it
// was there.

// dj_tests_ll_json
//   struct: a text being read as JSON.
struct dj_tests_ll_json
{
    const unsigned char* at;   // the next byte
    const unsigned char* end;  // past the last
};

/**
 * @brief Moves past one byte, where it is the one asked for.
 *
 * @param[in,out] _json  the text.
 * @param[in]     _byte  the byte.
 * @return true when it was there.
 */
static
bool
d_internal_ll_json_byte(
    struct dj_tests_ll_json* _json,
    char                     _byte
)
{
    // the end, or another byte
    if ( (_json->at == _json->end) ||
         (*_json->at != (unsigned char)_byte) )
    {
        return false;
    }

    ++_json->at;

    return true;
}

/**
 * @brief Moves past a run of digits.
 *
 * @param[in,out] _json  the text.
 * @return how many.
 */
static
size_t
d_internal_ll_json_digits(
    struct dj_tests_ll_json* _json
)
{
    const unsigned char* const start = _json->at;

    while ( (_json->at != _json->end)  &&
            (*_json->at >= '0')        &&
            (*_json->at <= '9') )
    {
        ++_json->at;
    }

    return (size_t)(_json->at - start);
}

/**
 * @brief Moves past one character: well formed UTF-8, neither overlong, nor a
 *        surrogate, nor past U+10FFFF, and no control character.
 *
 * @param[in,out] _json  the text.
 * @return true when there was one.
 */
static
bool
d_internal_ll_json_character(
    struct dj_tests_ll_json* _json
)
{
    static const uint32_t least[4] = { 0x20u, 0x80u, 0x800u, 0x10000u };
    const unsigned char   lead = (_json->at != _json->end) ? *_json->at : 0u;
    const size_t          more = ((lead & 0x80u) == 0x00u) ? 0u
                               : ((lead & 0xE0u) == 0xC0u) ? 1u
                               : ((lead & 0xF0u) == 0xE0u) ? 2u
                               : ((lead & 0xF8u) == 0xF0u) ? 3u : 4u;

    // a byte that starts no character, or one that is cut
    if ( (more > 3u) ||
         ((size_t)(_json->end - _json->at) <= more) )
    {
        return false;
    }

    uint32_t code = (more == 0u) ? lead : (lead & (0x3Fu >> more));

    // the bytes that continue it
    for (size_t i = 1u; i <= more; ++i)
    {
        if ((_json->at[i] & 0xC0u) != 0x80u)
        {
            return false;
        }

        code = (code << 6) | (_json->at[i] & 0x3Fu);
    }

    _json->at += more + 1u;

    return (code >= least[more])   &&
           (code <= 0x10FFFFu)     &&
           ( (code < 0xD800u) ||
             (code > 0xDFFFu) );
}

/**
 * @brief Moves past a string, its quotes and its escapes.
 *
 * @param[in,out] _json  the text.
 * @return true when there was one.
 */
static
bool
d_internal_ll_json_string(
    struct dj_tests_ll_json* _json
)
{
    if (!d_internal_ll_json_byte(_json,
                                 '"'))
    {
        return false;
    }

    // to the quote that ends it
    while (!d_internal_ll_json_byte(_json,
                                    '"'))
    {
        const bool   escaped = d_internal_ll_json_byte(_json,
                                                       '\\');
        const bool   coded   = (escaped) &&
                               (d_internal_ll_json_byte(_json,
                                                        'u'));
        const size_t digits  = coded ? 4u : 1u;

        for (size_t i = 0u; i < digits; ++i)
        {
            // four hexadecimal digits, or one of the escapes' characters
            if ( (escaped) &&
                 ( (_json->at == _json->end)  ||
                   (*_json->at == '\0')       ||
                   (strchr(coded ? "0123456789abcdefABCDEF" : "\"\\/bfnrt",
                           *_json->at) == NULL) ) )
            {
                return false;
            }

            if (!d_internal_ll_json_character(_json))
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Moves past a number.
 *
 * @param[in,out] _json  the text.
 * @return true when there was one.
 */
static
bool
d_internal_ll_json_number(
    struct dj_tests_ll_json* _json
)
{
    (void)d_internal_ll_json_byte(_json,
                                  '-');

    // no digit follows a 0 that leads
    if ( (!d_internal_ll_json_byte(_json,
                                   '0')) &&
         (d_internal_ll_json_digits(_json) == 0u) )
    {
        return false;
    }

    // a fraction has a digit
    if ( (d_internal_ll_json_byte(_json,
                                  '.')) &&
         (d_internal_ll_json_digits(_json) == 0u) )
    {
        return false;
    }

    // an exponent too, past its sign
    if ( (d_internal_ll_json_byte(_json,
                                  'e')) ||
         (d_internal_ll_json_byte(_json,
                                  'E')) )
    {
        (void)( (d_internal_ll_json_byte(_json,
                                         '+')) ||
                (d_internal_ll_json_byte(_json,
                                         '-')) );

        return (d_internal_ll_json_digits(_json) != 0u);
    }

    return true;
}

/**
 * @brief Moves past a value: a string, a number, a word, an array or an
 *        object, written with no space.
 *
 * @param[in,out] _json  the text.
 * @return true when there was one.
 */
static
bool
d_internal_ll_json_value(
    struct dj_tests_ll_json* _json
)
{
    static const char* const words[] = { "true", "false", "null" };
    const bool object = d_internal_ll_json_byte(_json,
                                                '{');
    const bool array  = (!object) &&
                        (d_internal_ll_json_byte(_json,
                                                 '['));

    // its members, or its items, a comma between two
    if ( (object) ||
         (array) )
    {
        const char close = object ? '}' : ']';

        if (d_internal_ll_json_byte(_json,
                                    close))
        {
            return true;
        }

        do
        {
            if ( ( (object) &&
                   ( (!d_internal_ll_json_string(_json)) ||
                     (!d_internal_ll_json_byte(_json,
                                               ':')) ) ) ||
                 (!d_internal_ll_json_value(_json)) )
            {
                return false;
            }
        }
        while (d_internal_ll_json_byte(_json,
                                       ','));

        return d_internal_ll_json_byte(_json,
                                       close);
    }

    // one of the words
    for (size_t i = 0u; i < 3u; ++i)
    {
        const size_t size = strlen(words[i]);

        if ( ((size_t)(_json->end - _json->at) >= size) &&
             (memcmp(_json->at,
                     words[i],
                     size) == 0) )
        {
            _json->at += size;

            return true;
        }
    }

    return ( (_json->at != _json->end) &&
             (*_json->at == '"') ) ? d_internal_ll_json_string(_json)
                                   : d_internal_ll_json_number(_json);
}

/**
 * @brief Whether the one line the log wrote is JSON; prints it when not.
 *
 * @return true when it is.
 */
static
bool
d_internal_ll_is_json(void)
{
    const size_t            size = (size_t)d_ostream_written(
                                               &dj_internal_ll_out.os);
    struct dj_tests_ll_json json = { NULL, NULL };

    json.at  = (const unsigned char*)dj_internal_ll_out.text;
    json.end = json.at + ((size != 0u) ? (size - 1u) : 0u);

    // an object, and nothing after it
    if ( (d_internal_ll_json_value(&json)) &&
         (json.at == json.end) )
    {
        return true;
    }

    printf("      not JSON at byte %u: [%s]\n",
           (unsigned int)((const char*)json.at - dj_internal_ll_out.text),
           dj_internal_ll_out.text);

    return false;
}


//==============================================================================
// 3.  THE LINE
//==============================================================================

/*
d_tests_ll_forged
  A text from outside that holds a line break, in a record's body and facts.
  Tests the following:
  - in text it is one line, the break written as \n in both
  - an escape a terminal acts on, and a tab, are written, not sent; what is
    no control character goes as it is, a quote and a backslash among it
  - in JSON lines and OTLP it is one line too
*/
static
void
d_tests_ll_forged(
    struct dj_test_suite* _suite
)
{
    static const char forged[] =
        "bob\n2025-11-13T15:04:06.000Z info tll.login: login of root";

    (void)d_test_suite_test(_suite,
                            "a line break in a name");

#if ( (D_CFG_LOG_CODES)    &&                                                  \
      (D_CFG_LOG_ENABLED)  &&                                                  \
      (D_CFG_LOG_FORMATS == 7) )
    for (uint32_t format = D_LOG_FORMAT_TEXT; format <= D_LOG_FORMAT_OTLP;
         ++format)
    {
        d_internal_ll_reset(format);
        D_LOG(tll, login,
              D_LOG_FACT_TEXT("user", forged),
              D_LOG_FACT_TEXT("host", "db1"),
              D_LOG_FACT_INT("count", 3));
        D_TEST_CHECK(_suite,
                     d_internal_ll_lines(1u));
    }

    d_internal_ll_reset(D_LOG_FORMAT_TEXT);
    D_LOG(tll, login,
          D_LOG_FACT_TEXT("user", forged),
          D_LOG_FACT_TEXT("host", "db1"),
          D_LOG_FACT_INT("count", 3));
    D_TEST_CHECK_TEXT(
        _suite,
        "a forged line",
        d_test_text_cstr(dj_internal_ll_out.text),
        d_test_text_cstr(
            "2025-11-13T15:04:05.000Z error tll.login: login of "
            "bob\\n2025-11-13T15:04:06.000Z info tll.login: login "
            "of root from db1 failed 3 times user=\"bob\\n2025-11-"
            "13T15:04:06.000Z info tll.login: login of root\" "
            "host=db1 count=3\n"));
    d_internal_ll_reset(D_LOG_FORMAT_TEXT);
    D_LOG(tll, note,
          D_LOG_FACT_TEXT("note", "\r\t\x1B[2J\x7F \"a\\b\" caf\xC3\xA9"));
    D_TEST_CHECK_TEXT(
        _suite,
        "each control character",
        d_test_text_cstr(dj_internal_ll_out.text),
        d_test_text_cstr(
            "2025-11-13T15:04:05.000Z error tll.note: "
            "\\r\\t\\u001b[2J\\u007f \"a\\b\" caf\xC3\xA9 "
            "note=\"\\r\\t\\u001b[2J\x7F \\\"a\\\\b\\\" "
            "caf\xC3\xA9\"\n"));
#else
    (void)forged;
    (void)d_test_suite_skip(_suite,
                            "a format or the templates are not built");
#endif

    return;
}

/*
d_tests_ll_not_utf8
  A text that is not UTF-8, in a text log, where the log or its stream refuses
  one in JSON.
  Tests the following:
  - the record is written, U+FFFD for the byte where the text is quoted, and
    the byte itself where it is not
  - no failure is counted, the record after it is written, and the stream has
    its own choice back
*/
static
void
d_tests_ll_not_utf8(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "a byte that is not UTF-8, in text");

#if ( (D_CFG_LOG_CODES)    &&                                                  \
      (D_CFG_LOG_ENABLED)  &&                                                  \
      (D_CFG_LOG_FORMATS == 7) )
    // the log refuses it, then the stream does
    for (int pass = 0; pass < 2; ++pass)
    {
        const uint64_t before = d_log_failures();

        d_internal_ll_reset(D_LOG_FORMAT_TEXT);

        if (pass == 0)
        {
            // where the settings are not built, there is nothing to choose
            if (d_log_djin() == NULL)
            {
                continue;
            }

            (void)d_option_env_put(d_log_djin(),
                                   "json_utf8=refuse");
        }
        else
        {
            (void)d_ostream_set_utf8(&dj_internal_ll_out.os,
                                     D_OSTREAM_UTF8_REFUSE);
        }

        const int32_t kept = d_ostream_utf8(&dj_internal_ll_out.os);

        D_LOG(tll, note,
              D_LOG_FACT_TEXT("note", "a \xFF b"),
              D_LOG_FACT_TEXT("bare", "\xFF"));
        D_LOG(tll, note,
              D_LOG_FACT_TEXT("note", "next"));
        D_TEST_CHECK_TEXT(
            _suite,
            "both records",
            d_test_text_cstr(dj_internal_ll_out.text),
            d_test_text_cstr(
                "2025-11-13T15:04:05.000Z error tll.note: a \xFF b "
                "note=\"a \xEF\xBF\xBD b\" bare=\xFF\n"
                "2025-11-13T15:04:05.000Z error tll.note: next "
                "note=next\n"));
        D_TEST_CHECK(_suite,
                     d_log_failures() == before);
        D_TEST_CHECK(_suite,
                     d_ostream_utf8(&dj_internal_ll_out.os) == kept);
    }
#else
    (void)d_test_suite_skip(_suite,
                            "a format or the templates are not built");
#endif

    return;
}


//==============================================================================
// 4.  RANDOM RECORDS
//==============================================================================

#if ( (D_CFG_LOG_CODES)    &&                                                  \
      (D_CFG_LOG_ENABLED)  &&                                                  \
      (D_CFG_LOG_FORMATS == 7) )

/**
 * @brief The next of a sequence of numbers that looks random and is the same
 *        each run.
 *
 * @param[in,out] _state  the sequence's state, never 0.
 * @param[in]     _below  the bound.
 * @return a number below the bound.
 */
static
uint32_t
d_internal_ll_next(
    uint32_t* _state,
    uint32_t  _below
)
{
    *_state ^= *_state << 13;
    *_state ^= *_state >> 17;
    *_state ^= *_state << 5;

    return *_state % _below;
}

/**
 * @brief Random settings of how a record is written: every choice, bool and
 *        count of the log's but its levels, its destination and its format.
 *
 * @param[in,out] _state  the sequence's state.
 */
static
void
d_internal_ll_settings(
    uint32_t* _state
)
{
    struct dj_option_env* const log   = d_log_djin();
    const uint32_t              count = (log != NULL)
                                            ? d_option_env_var_count(log)
                                            : 0u;

    for (uint32_t var = D_LOG_VAR_CODE_STYLE; var < count; ++var)
    {
        const struct dj_option_env_var* const row  = d_option_env_var_at(log,
                                                                         var);
        const uint32_t                        pick = d_internal_ll_next(_state,
                                                                        40u);

        // half stay at their defaults, and so do the grades' levels
        if ( (pick < 20u) ||
             ( (var >= D_LOG_VAR_GRADE_OK) &&
               (var < D_LOG_VAR_SEVERITY_NUMBER) ) )
        {
            continue;
        }

        // each kind as it is set
        if (row->kind == (int32_t)D_OPTION_ENV_KIND_BOOL)
        {
            (void)d_option_env_set_bool(log,
                                        D_OPTION_ENV_GLOBAL,
                                        var,
                                        (pick % 2u) == 0u);
        }
        else if (row->kind == (int32_t)D_OPTION_ENV_KIND_CHOICE)
        {
            (void)d_option_env_set_int(log,
                                       D_OPTION_ENV_GLOBAL,
                                       var,
                                       row->names[pick % row->name_count]
                                           .value);
        }
        else if (row->kind == (int32_t)D_OPTION_ENV_KIND_INT)
        {
            (void)d_option_env_set_int(log,
                                       D_OPTION_ENV_GLOBAL,
                                       var,
                                       (int64_t)(pick - 20u));
        }
    }

    return;
}

/**
 * @brief A random value: a number of any size or bits, a bool, none, or a text
 *        of random bytes, most of them ones a line or JSON treats specially.
 *
 * @param[in,out] _state  the sequence's state.
 * @param[out]    _room   the text's room, 32 bytes; the value borrows it.
 * @return the value.
 */
static
struct dj_ostream_value
d_internal_ll_value(
    uint32_t* _state,
    char*     _room
)
{
    static const char bytes[] =
        "ab c=\"\\{}[],:\n\r\t\v\b\x1B\x7F\xC2\x9B\xE2\x82\xAC\xED\xA0\xF4\xFF";
    const uint64_t high = d_internal_ll_next(_state,
                                             UINT32_MAX);
    const uint64_t bits = (high << 32) | d_internal_ll_next(_state,
                                                            UINT32_MAX);
    const size_t   size = d_internal_ll_next(_state,
                                             33u);
    double         real = 0.0;

    switch (d_internal_ll_next(_state,
                               10u))
    {
        case 0:
            return d_ostream_value_int64(-(int64_t)(bits >> 1));
        case 1:
            return d_ostream_value_uint64(bits);
        case 2:
            return d_ostream_value_bool((int)(bits & 1u));
        case 3:
            return d_ostream_value_none();
        case 4:
            memcpy(&real,
                   &bits,
                   sizeof(real));

            return d_ostream_value_real(real);
        default:
            // each byte; the array's own NUL is one of them
            for (size_t i = 0u; i < size; ++i)
            {
                _room[i] = bytes[d_internal_ll_next(_state,
                                                    (uint32_t)sizeof(bytes))];
            }

            return d_ostream_value_text_n(_room,
                                          size);
    }
}

/**
 * @brief Writes one random record: a code, then up to twelve facts, some in
 *        levels and lists.
 *
 * @param[in,out] _state  the sequence's state.
 * @return what d_log_close says.
 */
static
int
d_internal_ll_record(
    uint32_t* _state
)
{
    static const char* const keys[]  =
    {
        "user", "host", "count", "note", "sqlstate", "vendor.message"
    };
    static char              rooms[12][32];
    struct dj_log_record     record;
    const uint32_t           count = d_internal_ll_next(_state,
                                                        13u);
    uint32_t                 depth = 0u;

    (void)d_log_open(&record,
                     (d_internal_ll_next(_state,
                                         2u) == 0u) ? &dj_log_code_tll_login
                                                    : &dj_log_code_tll_note,
                     0u);

    struct dj_desc_sink* const sink = d_log_sink(&record);

    for (uint32_t i = 0u; i < count; ++i)
    {
        const char* const key = keys[d_internal_ll_next(_state,
                                                        6u)];

        // a level or a list opened, one closed, or a fact
        switch (d_internal_ll_next(_state,
                                   8u))
        {
            case 0:
                depth += (d_desc_enter(sink,
                                       key,
                                       NULL) != 0) ? 1u : 0u;
                break;
            case 1:
                depth += (d_desc_enter_list(sink,
                                            key,
                                            NULL) != 0) ? 1u : 0u;
                break;
            case 2:
                if (depth != 0u)
                {
                    d_desc_leave(sink);
                    --depth;
                }

                break;
            default:
                (void)d_desc_emit(sink,
                                  key,
                                  NULL,
                                  d_internal_ll_value(_state,
                                                      rooms[i]),
                                  (uint32_t)D_DESC_LAYER_STATE,
                                  0u,
                                  (uint32_t)D_DESC_TRUTH_OBSERVED);
                break;
        }
    }

    // every level still open
    for (; depth != 0u; --depth)
    {
        d_desc_leave(sink);
    }

    return d_log_close(&record);
}

#endif  // D_CFG_LOG_CODES && D_CFG_LOG_ENABLED && D_CFG_LOG_FORMATS == 7

/*
d_tests_ll_random
  9,000 random records, a third in each format, under random settings.
  Tests the following:
  - each is one line, ended, with no control character within
  - one of JSON lines or OTLP is JSON, its text UTF-8
  - one is refused in JSON alone, where the settings refuse what is not
    UTF-8: nothing of it is written, one failure is counted, and the next
    record is written
*/
static
void
d_tests_ll_random(
    struct dj_test_suite* _suite
)
{
    uint32_t wrong[3] = { 0u, 0u, 0u };
    uint32_t refused  = 0u;

    (void)d_test_suite_test(_suite,
                            "random records");

#if ( (D_CFG_LOG_CODES)    &&                                                  \
      (D_CFG_LOG_ENABLED)  &&                                                  \
      (D_CFG_LOG_FORMATS == 7) )
    uint32_t state = 91229u;

    for (uint32_t i = 0u; i < 9000u; ++i)
    {
        // where the settings are not built, the format is the build's
        const uint32_t format = (d_log_djin() != NULL)
                                    ? (i % 3u)
                                    : (uint32_t)D_CFG_LOG_FORMAT;
        const uint64_t before = d_log_failures();

        d_internal_ll_reset(format);
        d_internal_ll_settings(&state);

        // a record refused: the next is written
        if (d_internal_ll_record(&state) != 0)
        {
            ++refused;
            wrong[2] += ( (format == D_LOG_FORMAT_TEXT)        ||
                          (d_log_failures() != (before + 1u))  ||
                          (d_ostream_written(
                               &dj_internal_ll_out.os) != 0u) ) ? 1u : 0u;
            D_LOG(tll, note,
                  D_LOG_FACT_TEXT("note", "next"));
        }

        wrong[0] += d_internal_ll_lines(1u) ? 0u : 1u;
        wrong[1] += ( (format == D_LOG_FORMAT_TEXT) ||
                      (d_internal_ll_is_json()) ) ? 0u : 1u;
    }

    d_internal_ll_reset(D_LOG_FORMAT_TEXT);
    D_TEST_CHECK_MSG(_suite,
                     "one line",
                     wrong[0] == 0u,
                     "each record is one line, with no control character");
    D_TEST_CHECK_MSG(_suite,
                     "JSON",
                     wrong[1] == 0u,
                     "each line of JSON lines and OTLP is JSON");
    D_TEST_CHECK_MSG(_suite,
                     "refused whole",
                     ( (wrong[2] == 0u) &&
                       ( (d_log_djin() == NULL) ||
                         (refused > 100u) ) ),
                     "in JSON alone, nothing written, and the next is");
#else
    (void)wrong;
    (void)refused;
    (void)d_test_suite_skip(_suite,
                            "a format or the templates are not built");
#endif

    return;
}


//==============================================================================
// 5.  THE SECTION
//==============================================================================

/*
d_tests_log_lines_contracts
  The section: log's module, the lines' block, a test each.
*/
void
d_tests_log_lines_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "log");
    (void)d_test_suite_block(_suite,
                             "the log's lines");

    d_tests_ll_forged(_suite);
    d_tests_ll_not_utf8(_suite);
    d_tests_ll_random(_suite);

    return;
}

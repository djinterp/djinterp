/*******************************************************************************
* djinterp [log]                                                   log_writers.c
*
*   The log's three writers, and its times. Every value goes through the
* stream's writer of values, so JSON is escaped by its one escaper; a
* record's facts are given by desc's replay to a machine: desc's text
* machine's line for text, desc's JSON machine (or a dotting wrapper) for
* JSON lines, and an attribute machine of otlp's own for otlp/JSON.
*
*   Otlp/JSON follows the specification's JSON encoding: field names in
* lowerCamelCase, a 64-bit integer as a decimal string, an enum as its
* number, a double's NaN and infinities as protobuf's strings. An integer
* past int64's range is a string value, as OpenTelemetry maps one.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/log/log_writers.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../inc/djinterp/c/log/log.h"  // corresponding header

#if RE_STD_HAS_INT64

// std
#include <string.h>       // strlen
#include <time.h>         // localtime_r, localtime_s, time_t, struct tm
#if defined(__unix__) || defined(__APPLE__)
    // std
    #include <unistd.h>   // getpid
#elif defined(_WIN32)
    // std
    #include <process.h>  // _getpid
#endif

#if defined(__unix__) || defined(__APPLE__) || defined(_WIN32)
    // D_INTERNAL_LOG_PID
    //   constant: 1: the process's id can be read, for process.pid.
    #define D_INTERNAL_LOG_PID  1
#else
    // D_INTERNAL_LOG_PID
    //   constant: 0: no process id to read, so the resource has none.
    #define D_INTERNAL_LOG_PID  0
#endif


//==============================================================================
// 1.  WRITING
//==============================================================================

/**
 * @brief Writes a number of a fixed width, zero-padded.
 *
 * @param[in,out] _os      the stream.
 * @param[in]     _number  the number.
 * @param[in]     _width   the digits, 20 at most; a number wider loses its
 *                         high digits.
 */
static
void
d_internal_log_digits(
    struct dj_ostream* _os,
    uint64_t           _number,
    uint32_t           _width
)
{
    char     digits[20] = { 0 };
    uint32_t at = _width;

    // the digits from the right, padded with zeros to the width
    while (at > 0u)
    {
        digits[--at] = (char)('0' + (int)(_number % 10u));
        _number     /= 10u;
    }

    (void)d_ostream_write(_os,
                          digits,
                          _width);

    return;
}

/**
 * @brief Writes a value, raw or converted, by the stream.
 *
 * @param[in,out] _os       the stream.
 * @param[in]     _value    the value.
 * @param[in]     _convert  D_OSTREAM_CONVERT_*, the conversion.
 */
static
void
d_internal_log_value(
    struct dj_ostream*             _os,
    const struct dj_ostream_value* _value,
    uint32_t                       _convert
)
{
    struct dj_ostream_spec spec = { 0 };

    d_ostream_spec_init(&spec);
    spec.convert = (uint8_t)_convert;
    (void)d_ostream_write_value(_os,
                                _value,
                                &spec);

    return;
}

#if (D_CFG_LOG_FORMATS & 0x6)
/**
 * @brief Writes a text as a JSON string.
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _text  the text.
 * @param[in]     _size  its length.
 */
static
void
d_internal_log_string(
    struct dj_ostream* _os,
    const char*        _text,
    size_t             _size
)
{
    const struct dj_ostream_value value =
        d_ostream_value_text_n((_text != NULL) ? _text : "",
                               _size);

    d_internal_log_value(_os,
                         &value,
                         (uint32_t)D_OSTREAM_CONVERT_JSON);

    return;
}

/**
 * @brief Writes a JSON member's key, as "key":, after a comma unless it is the
 *        first.
 *
 * @param[in,out] _os     the stream.
 * @param[in]     _key    the key.
 * @param[in]     _first  1 for the first member, without a comma.
 */
static
void
d_internal_log_member(
    struct dj_ostream* _os,
    const char*        _key,
    int                _first
)
{
    // members after the first are separated
    if (_first == 0)
    {
        (void)d_ostream_write_char(_os,
                                   ',');
    }

    d_internal_log_string(_os,
                          _key,
                          strlen(_key));
    (void)d_ostream_write_char(_os,
                               ':');

    return;
}
#endif  // D_CFG_LOG_FORMATS & 0x6

/**
 * @brief Writes a code's name as a style says.
 *
 * @param[in,out] _os     the stream.
 * @param[in]     _code   the code.
 * @param[in]     _style  log.code_style: 0 "net.connect_timeout", 1 "net:207",
 *                        2 both, "net.connect_timeout(207)".
 *
 * Where names are not built, by number whatever the style.
 */
static
void
d_internal_log_code(
    struct dj_ostream*        _os,
    const struct dj_msg_code* _code,
    uint32_t                  _style
)
{
    const struct dj_ostream_value number =
        d_ostream_value_long((long)_code->number);

    (void)d_ostream_write_cstr(_os,
                               _code->module->name);

    // a code without a name, or styled by number, is written as its number
    if ( (_code->name == NULL) ||
         (_style == 1u) )
    {
        (void)d_ostream_write_char(_os,
                                   ':');
        d_internal_log_value(_os,
                             &number,
                             (uint32_t)D_OSTREAM_CONVERT_RAW);

        return;
    }

    (void)d_ostream_write_char(_os,
                               '.');
    (void)d_ostream_write_cstr(_os,
                               _code->name);

    // the second style adds the number after the name, in parentheses
    if (_style == 2u)
    {
        (void)d_ostream_write_char(_os,
                                   '(');
        d_internal_log_value(_os,
                             &number,
                             (uint32_t)D_OSTREAM_CONVERT_RAW);
        (void)d_ostream_write_char(_os,
                                   ')');
    }

    return;
}

#if (D_CFG_LOG_FORMATS & 0x6)
/**
 * @brief A code's name as d_internal_log_code writes it, into a buffer.
 *
 * @param[in]  _code      the code.
 * @param[in]  _style     log.code_style, as d_internal_log_code takes it.
 * @param[out] _buffer    the name, NUL-terminated, cut to fit.
 * @param[in]  _capacity  the buffer's room.
 * @return the buffer.
 */
static
const char*
d_internal_log_code_text(
    const struct dj_msg_code* _code,
    uint32_t                  _style,
    char*                     _buffer,
    size_t                    _capacity
)
{
    struct dj_ostream       os = { 0 };
    struct dj_ostream_fixed fixed = { 0 };

    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               _buffer,
                               _capacity,
                               1);
    d_internal_log_code(&os,
                        _code,
                        _style);
    (void)d_ostream_close(&os);

    return _buffer;
}
#endif  // D_CFG_LOG_FORMATS & 0x6


//==============================================================================
// 2.  TIMES
//==============================================================================

/**
 * @brief A day's date from its number since 1970-01-01.
 *
 * @param[in]  _days   the days since 1970-01-01, negative before it.
 * @param[out] _year   the year.
 * @param[out] _month  the month, 1 to 12.
 * @param[out] _day    the day of the month, 1 to 31.
 *
 * Howard Hinnant's civil_from_days, exact for every day of the proleptic
 * Gregorian calendar.
 */
static
void
d_internal_log_civil(
    int64_t   _days,
    int64_t*  _year,
    uint32_t* _month,
    uint32_t* _day
)
{
    const int64_t  z   = _days + 719468;
    const int64_t  era = ((z >= 0) ? z : (z - 146096)) / 146097;
    const uint64_t doe = (uint64_t)(z - era * 146097);
    const uint64_t yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) /
                         365u;
    const uint64_t doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const uint64_t mp  = (5u * doy + 2u) / 153u;

    *_day   = (uint32_t)(doy - (153u * mp + 2u) / 5u + 1u);
    *_month = (uint32_t)((mp < 10u) ? (mp + 3u) : (mp - 9u));
    *_year  = (int64_t)yoe + era * 400 + ((*_month <= 2u) ? 1 : 0);

    return;
}

/**
 * @brief A date's number of days since 1970-01-01.
 *
 * @param[in] _year   the year.
 * @param[in] _month  the month, 1 to 12.
 * @param[in] _day    the day of the month.
 * @return the days, negative before 1970.
 *
 * Hinnant's days_from_civil.
 */
static
int64_t
d_internal_log_days(
    int64_t  _year,
    uint32_t _month,
    uint32_t _day
)
{
    const int64_t  y   = _year - ((_month <= 2u) ? 1 : 0);
    const int64_t  era = ((y >= 0) ? y : (y - 399)) / 400;
    const uint64_t yoe = (uint64_t)(y - era * 400);
    const uint64_t mp  = (_month > 2u) ? (_month - 3u) : (_month + 9u);
    const uint64_t doy = (153u * mp + 2u) / 5u + _day - 1u;
    const uint64_t doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;

    return era * 146097 + (int64_t)doe - 719468;
}

/**
 * @brief The local time's offset from UTC at a moment.
 *
 * @param[in] _seconds  the moment, in seconds since 1970, UTC.
 * @return the offset in seconds; 0 where the C library has no reentrant
 *         localtime.
 *
 * The local date and time, as days and seconds, less the UTC ones.
 */
static
int64_t
d_internal_log_offset(
    int64_t _seconds
)
{
    const time_t moment = (time_t)_seconds;
    struct tm    local  = { 0 };
    int          ok     = 0;

#if defined(_WIN32)
    ok = (localtime_s(&local,
                      &moment) == 0) ? 1 : 0;
#elif defined(_POSIX_C_SOURCE) || defined(_XOPEN_SOURCE) ||                   \
      defined(__unix__) || defined(__APPLE__)
    ok = (localtime_r(&moment,
                      &local) != NULL) ? 1 : 0;
#endif

    // no local time could be had: the offset is zero
    if (ok == 0)
    {
        return 0;
    }

    return d_internal_log_days((int64_t)local.tm_year + 1900,
                               (uint32_t)local.tm_mon + 1u,
                               (uint32_t)local.tm_mday) * 86400 +
           (int64_t)local.tm_hour * 3600 + (int64_t)local.tm_min * 60 +
           (int64_t)local.tm_sec - _seconds;
}

/*
d_log_write_time
  The seconds are turned into a civil date and a time of day, after the local
offset where the form asks for local time; the fraction is the nanoseconds cut
to 0, 3, 6 or 9 digits. Nothing is allocated and no locale is read.
*/
void
d_log_write_time(
    struct dj_ostream* _os,
    uint64_t           _time,
    uint32_t           _how
)
{
    static const uint32_t DIGITS[4] = { 0u, 3u, 6u, 9u };
    const int64_t  seconds = (int64_t)(_time / 1000000000u);
    const uint64_t nanos   = _time % 1000000000u;
    const int64_t  offset  = (_how >= 4u) ? d_internal_log_offset(seconds)
                                          : 0;
    const int64_t  local   = seconds + offset;
    const int64_t  days    = ((local >= 0) ? local : (local - 86399)) / 86400;
    const int64_t  second  = local - days * 86400;
    int64_t        year = 0;
    uint32_t       month = 0u;
    uint32_t       day = 0u;
    uint32_t       digits  = DIGITS[_how & 3u];
    uint64_t       part    = nanos;

    d_internal_log_civil(days,
                         &year,
                         &month,
                         &day);
    d_internal_log_digits(_os,
                          (uint64_t)((year >= 0) ? year : 0),
                          4u);
    (void)d_ostream_write_char(_os,
                               '-');
    d_internal_log_digits(_os,
                          month,
                          2u);
    (void)d_ostream_write_char(_os,
                               '-');
    d_internal_log_digits(_os,
                          day,
                          2u);
    (void)d_ostream_write_char(_os,
                               'T');
    d_internal_log_digits(_os,
                          (uint64_t)(second / 3600),
                          2u);
    (void)d_ostream_write_char(_os,
                               ':');
    d_internal_log_digits(_os,
                          (uint64_t)((second / 60) % 60),
                          2u);
    (void)d_ostream_write_char(_os,
                               ':');
    d_internal_log_digits(_os,
                          (uint64_t)(second % 60),
                          2u);

    // the fraction cut to the digits asked for
    if (digits != 0u)
    {
        for (uint32_t cut = digits; cut < 9u; ++cut)
        {
            part /= 10u;
        }

        (void)d_ostream_write_char(_os,
                                   '.');
        d_internal_log_digits(_os,
                              part,
                              digits);
    }

    // the forms before the fourth are UTC, marked Z
    if (_how < 4u)
    {
        (void)d_ostream_write_char(_os,
                                   'Z');

        return;
    }

    (void)d_ostream_write_char(_os,
                               (offset < 0) ? '-' : '+');
    d_internal_log_digits(_os,
                          (uint64_t)(((offset < 0) ? -offset : offset) /
                                     3600),
                          2u);
    (void)d_ostream_write_char(_os,
                               ':');
    d_internal_log_digits(_os,
                          (uint64_t)((((offset < 0) ? -offset : offset) /
                                      60) % 60),
                          2u);

    return;
}


//==============================================================================
// 3.  THE TEXT WRITER
//==============================================================================

#if (D_CFG_LOG_FORMATS & 0x1)

/**
 * @brief Writes a record's body in its line: each control character as JSON
 *        escapes it, "\n" or "\u001b", so that no text a fact brought ends
 *        the line or reaches a terminal as a command.
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _body  the body.
 * @param[in]     _size  its length in bytes.
 */
static
void
d_internal_log_text_body(
    struct dj_ostream* _os,
    const char*        _body,
    size_t             _size
)
{
    static const char hex[] = "0123456789abcdef";
    size_t            start = 0u;

    // what stands between two control characters goes as it is
    for (size_t i = 0u; i < _size; ++i)
    {
        const unsigned char c         = (unsigned char)_body[i];
        char                escape[6] = { '\\', 'u', '0', '0', '0', '0' };
        size_t              size      = 2u;

        if ( (c >= 0x20u) &&
             (c != 0x7Fu) )
        {
            continue;
        }

        switch (c)
        {
            case '\n': escape[1] = 'n';  break;
            case '\r': escape[1] = 'r';  break;
            case '\t': escape[1] = 't';  break;
            default:
                escape[4] = hex[c >> 4];
                escape[5] = hex[c & 0x0Fu];
                size      = 6u;

                break;
        }

        (void)d_ostream_write(_os,
                              _body + start,
                              i - start);
        (void)d_ostream_write(_os,
                              escape,
                              size);
        start = i + 1u;
    }

    (void)d_ostream_write(_os,
                          _body + start,
                          _size - start);

    return;
}

/**
 * @brief Writes a record as one line of text: time level code: body key=value
 *        ...
 *
 * @param[in]     _context  unused; a writer's context.
 * @param[in,out] _os       the stream.
 * @param[in]     _entry    the record.
 * @return 0.
 */
static
int
d_internal_log_text_record(
    void*                      _context,
    struct dj_ostream*         _os,
    const struct dj_log_entry* _entry
)
{
    struct dj_desc_text_state line = { 0 };

    (void)_context;
    d_log_write_time(_os,
                     _entry->time,
                     _entry->settings->time);
    (void)d_ostream_write_char(_os,
                               ' ');
    (void)d_ostream_write_cstr(_os,
                               _entry->level);
    (void)d_ostream_write_char(_os,
                               ' ');
    d_internal_log_code(_os,
                        _entry->code,
                        _entry->settings->code_style);

    // a record with a body writes it after its code
    if (_entry->body_size != 0u)
    {
        (void)d_ostream_write(_os,
                              ": ",
                              2u);
        d_internal_log_text_body(_os,
                                 _entry->body,
                                 _entry->body_size);
    }

    // the facts follow, when there are any
    if (_entry->facts->count != 0u)
    {
        (void)d_ostream_write_char(_os,
                                   ' ');
        d_desc_text_init(&line,
                         _os,
                         D_DESC_TEXT_LINE,
                         0u);
        (void)d_desc_replay(_entry->facts,
                            d_desc_text_machine(),
                            &line);
        d_desc_text_machine()->end(&line);
    }

    // the dropped count, where the settings ask and facts were dropped
    if ( (_entry->settings->dropped_count != 0u) &&
         (_entry->dropped != 0u) )
    {
        const struct dj_ostream_value dropped =
            d_ostream_value_size(_entry->dropped);

        (void)d_ostream_write(_os,
                              " truncated=",
                              11u);
        d_internal_log_value(_os,
                             &dropped,
                             (uint32_t)D_OSTREAM_CONVERT_RAW);
    }

    (void)d_ostream_write_char(_os,
                               '\n');

    return 0;
}

static const struct dj_log_writer dj_internal_log_text_writer =
{
    NULL, d_internal_log_text_record, NULL, NULL
};

#endif  // D_CFG_LOG_FORMATS & 0x1

/*
d_log_writer_text
  The text writer, a static table; null where D_CFG_LOG_FORMATS leaves it out.
*/
const struct dj_log_writer*
d_log_writer_text(void)
{
#if (D_CFG_LOG_FORMATS & 0x1)
    return &dj_internal_log_text_writer;
#else
    return NULL;
#endif
}


//==============================================================================
// 4.  THE JSON LINES WRITER
//==============================================================================

#if (D_CFG_LOG_FORMATS & 0x2)

// dj_internal_log_dotted
//   struct: a machine over desc's JSON machine that writes nested facts with
// dotted keys at one level, for log.nesting=dotted. A list is an array under
// its dotted key, its items as the JSON machine nests them: a key says
// nothing of an item's place.
struct dj_internal_log_dotted
{
    struct dj_desc_json_state* json;
    const char*                path[D_CFG_LOG_DEPTH_MAX + 1];
    uint32_t                   list;     // the open list's depth
    uint32_t                   in_list;  // 1 inside a list; else 0
};

/**
 * @brief Writes the key of a fact or a list: the path of the objects it is
 *        in, joined by '.', and its own.
 *
 * @param[in]  _dotted  the machine.
 * @param[in]  _depth   the depth it is at.
 * @param[in]  _own     its own key; may be null.
 * @param[out] _key     the key, cut to fit, always ended.
 * @param[in]  _size    _key's size in bytes.
 */
static
void
d_internal_log_dotted_key(
    const struct dj_internal_log_dotted* _dotted,
    uint32_t                             _depth,
    const char*                          _own,
    char*                                _key,
    size_t                               _size
)
{
    struct dj_ostream       os = { 0 };
    struct dj_ostream_fixed fixed = { 0 };

    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               _key,
                               _size,
                               1);

    // one path part a level, as deep as the path keeps
    for (uint32_t level = 0u;
         ( (level < _depth) &&
           (level <= (uint32_t)D_CFG_LOG_DEPTH_MAX) );
         ++level)
    {
        (void)d_ostream_write_cstr(&os,
                                   (_dotted->path[level] != NULL)
                                       ? _dotted->path[level] : "?");
        (void)d_ostream_write_char(&os,
                                   '.');
    }

    (void)d_ostream_write_cstr(&os,
                               (_own != NULL) ? _own : "?");
    (void)d_ostream_close(&os);

    return;
}

/**
 * @brief A fact for desc's JSON machine at the top level, its key the path of
 *        the objects it is in; one in a list, at its depth in the list.
 *
 * @param[in,out] _context  the machine, struct dj_internal_log_dotted.
 * @param[in]     _fact     the fact.
 * @return what desc's JSON machine returns for the fact.
 *
 * The key is built in 256 bytes on the stack and cut to fit.
 */
static
int
d_internal_log_dotted_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_internal_log_dotted* const dotted =
        (struct dj_internal_log_dotted*)_context;
    char                key[256] = { 0 };
    struct dj_desc_fact flat = *_fact;

    // in a list, as the JSON machine nests it
    if (dotted->in_list != 0u)
    {
        flat.depth = _fact->depth - dotted->list;
    }
    else
    {
        d_internal_log_dotted_key(dotted,
                                  _fact->depth,
                                  _fact->key,
                                  key,
                                  sizeof(key));
        flat.key   = key;
        flat.depth = 0u;
    }

    return d_desc_json_machine()->fact(dotted->json,
                                       &flat);
}

/**
 * @brief Records an object's key as the path's part at its depth, with nothing
 *        written; one in a list, opened there.
 *
 * @param[in,out] _context  the machine, struct dj_internal_log_dotted.
 * @param[in]     _key      the object's key.
 * @param[in]     _label    unused.
 * @param[in]     _depth    the object's depth.
 * @return 0; or what desc's JSON machine returns.
 */
static
int
d_internal_log_dotted_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    struct dj_internal_log_dotted* const dotted =
        (struct dj_internal_log_dotted*)_context;

    // in a list, as the JSON machine nests it
    if (dotted->in_list != 0u)
    {
        return d_desc_json_machine()->enter(dotted->json,
                                            _key,
                                            _label,
                                            _depth - dotted->list);
    }

    // a level no deeper than the path keeps puts its key there
    if (_depth <= (uint32_t)D_CFG_LOG_DEPTH_MAX)
    {
        dotted->path[_depth] = _key;
    }

    return 0;
}

/**
 * @brief Opens a list under its dotted key at the top level, or, in a list,
 *        there.
 *
 * @param[in,out] _context  the machine, struct dj_internal_log_dotted.
 * @param[in]     _key      the list's key.
 * @param[in]     _label    unused.
 * @param[in]     _depth    the list's depth.
 * @return what desc's JSON machine returns.
 */
static
int
d_internal_log_dotted_enter_list(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    struct dj_internal_log_dotted* const dotted =
        (struct dj_internal_log_dotted*)_context;
    char key[256] = { 0 };

    // in a list, as the JSON machine nests it
    if (dotted->in_list != 0u)
    {
        return d_desc_json_machine()->enter_list(dotted->json,
                                                 _key,
                                                 _label,
                                                 _depth - dotted->list);
    }

    d_internal_log_dotted_key(dotted,
                              _depth,
                              _key,
                              key,
                              sizeof(key));
    dotted->list    = _depth;
    dotted->in_list = 1u;

    return d_desc_json_machine()->enter_list(dotted->json,
                                             key,
                                             _label,
                                             0u);
}

/**
 * @brief Closes a list, or an object in one; an object outside one was never
 *        opened.
 *
 * @param[in,out] _context  the machine, struct dj_internal_log_dotted.
 * @param[in]     _depth    the depth left to.
 * @return 0; or what desc's JSON machine returns.
 */
static
int
d_internal_log_dotted_leave(
    void*    _context,
    uint32_t _depth
)
{
    struct dj_internal_log_dotted* const dotted =
        (struct dj_internal_log_dotted*)_context;

    // an object's key, dropped as the next takes its place in the path
    if (dotted->in_list == 0u)
    {
        return 0;
    }

    // the list itself, once back at its depth
    dotted->in_list = (_depth != dotted->list) ? 1u : 0u;

    return d_desc_json_machine()->leave(dotted->json,
                                        _depth - dotted->list);
}

static const struct dj_desc_machine dj_internal_log_dotted_machine =
{
    NULL, d_internal_log_dotted_fact, d_internal_log_dotted_enter,
    d_internal_log_dotted_leave, NULL, NULL, d_internal_log_dotted_enter_list
};

/**
 * @brief Writes "attributes":{"code":...,"module":...,facts...}.
 *
 * @param[in,out] _os     the stream.
 * @param[in]     _entry  the record.
 *
 * The facts go through desc's JSON machine, bare, nested or dotted as
 * log.nesting says.
 */
static
void
d_internal_log_json_attributes(
    struct dj_ostream*         _os,
    const struct dj_log_entry* _entry
)
{
    char                          code[160] = { 0 };
    struct dj_desc_json_state     json = { 0 };
    struct dj_internal_log_dotted dotted = { 0 };

    d_internal_log_member(_os,
                          "attributes",
                          0);
    (void)d_ostream_write(_os,
                          "{\"code\":",
                          8u);
    (void)d_internal_log_code_text(_entry->code,
                                   0u,
                                   code,
                                   sizeof(code));
    d_internal_log_string(_os,
                          code,
                          strlen(code));
    d_internal_log_member(_os,
                          "module",
                          0);
    d_internal_log_string(_os,
                          _entry->code->module->name,
                          strlen(_entry->code->module->name));

    d_desc_json_init(&json,
                     _os,
                     D_DESC_JSON_BARE |
                     ((_entry->settings->json_integers != 0u)
                          ? D_DESC_JSON_INTEGER_STRINGS : 0u) |
                     ((_entry->settings->json_nonfinite != 0u)
                          ? D_DESC_JSON_NONFINITE_STRINGS : 0u));
    (void)d_desc_json_machine()->begin(&json);
    json.empty = 0u;  // code and module came first

    // dotted nesting flattens nested facts into dotted keys
    if (_entry->settings->nesting != 0u)
    {
        dotted.json = &json;
        (void)d_desc_replay(_entry->facts,
                            &dj_internal_log_dotted_machine,
                            &dotted);
    }
    else
    {
        (void)d_desc_replay(_entry->facts,
                            d_desc_json_machine(),
                            &json);
    }

    d_desc_json_machine()->end(&json);
    (void)d_ostream_write_char(_os,
                               '}');

    return;
}

/**
 * @brief Writes "resource":{"service.name":...,"process.pid":...}.
 *
 * @param[in,out] _os        the stream.
 * @param[in]     _settings  the record's settings.
 */
static
void
d_internal_log_resource_json(
    struct dj_ostream*            _os,
    const struct dj_log_settings* _settings
)
{
    const char* const service = (_settings->service != NULL)
                                    ? _settings->service : "unknown_service";

    d_internal_log_member(_os,
                          "resource",
                          0);
    (void)d_ostream_write(_os,
                          "{\"service.name\":",
                          16u);
    d_internal_log_string(_os,
                          service,
                          strlen(service));
#if D_INTERNAL_LOG_PID
    {
#if defined(_WIN32)
        const struct dj_ostream_value pid =
            d_ostream_value_long((long)_getpid());
#else
        const struct dj_ostream_value pid =
            d_ostream_value_long((long)getpid());
#endif

        d_internal_log_member(_os,
                              "process.pid",
                              0);
        d_internal_log_value(_os,
                             &pid,
                             (uint32_t)D_OSTREAM_CONVERT_JSON);
    }
#endif
    (void)d_ostream_write_char(_os,
                               '}');

    return;
}

/**
 * @brief Writes a record as one JSON object a line, with the data model's
 *        names.
 *
 * @param[in]     _context  unused; a writer's context.
 * @param[in,out] _os       the stream.
 * @param[in]     _entry    the record.
 * @return 0.
 */
static
int
d_internal_log_json_record(
    void*                      _context,
    struct dj_ostream*         _os,
    const struct dj_log_entry* _entry
)
{
    const struct dj_log_settings* const settings = _entry->settings;

    (void)_context;
    (void)d_ostream_write(_os,
                          "{\"timestamp\":\"",
                          14u);
    d_log_write_time(_os,
                     _entry->time,
                     settings->time);
    (void)d_ostream_write_char(_os,
                               '"');

    // the observed time, where the settings ask for it
    if (settings->observed_time != 0u)
    {
        d_internal_log_member(_os,
                              "observedTimestamp",
                              0);
        (void)d_ostream_write_char(_os,
                                   '"');
        d_log_write_time(_os,
                         _entry->observed,
                         settings->time);
        (void)d_ostream_write_char(_os,
                                   '"');
    }

    d_internal_log_member(_os,
                          "severityText",
                          0);
    d_internal_log_string(_os,
                          _entry->level,
                          strlen(_entry->level));

    // the severity's number, where the settings ask for it
    if (settings->severity_number != 0u)
    {
        const struct dj_ostream_value number =
            d_ostream_value_ulong(_entry->severity);

        d_internal_log_member(_os,
                              "severityNumber",
                              0);
        d_internal_log_value(_os,
                             &number,
                             (uint32_t)D_OSTREAM_CONVERT_JSON);
    }

    d_internal_log_member(_os,
                          "body",
                          0);
    d_internal_log_string(_os,
                          _entry->body,
                          _entry->body_size);
    d_internal_log_json_attributes(_os,
                                   _entry);

    // the dropped count, where the settings ask and facts were dropped
    if ( (settings->dropped_count != 0u) &&
         (_entry->dropped != 0u) )
    {
        const struct dj_ostream_value dropped =
            d_ostream_value_size(_entry->dropped);

        d_internal_log_member(_os,
                              "droppedAttributesCount",
                              0);
        d_internal_log_value(_os,
                             &dropped,
                             (uint32_t)D_OSTREAM_CONVERT_JSON);
    }

    if (settings->scope != 0u)
    {
        d_internal_log_member(_os,
                              "scope",
                              0);
        (void)d_ostream_write(_os,
                              "{\"name\":",
                              8u);
        d_internal_log_string(_os,
                              _entry->code->module->name,
                              strlen(_entry->code->module->name));
        (void)d_ostream_write_char(_os,
                                   '}');
    }

    if (settings->resource != 0u)
    {
        d_internal_log_resource_json(_os,
                                     settings);
    }

    (void)d_ostream_write(_os,
                          "}\n",
                          2u);

    return 0;
}

static const struct dj_log_writer dj_internal_log_json_writer =
{
    NULL, d_internal_log_json_record, NULL, NULL
};

#endif  // D_CFG_LOG_FORMATS & 0x2

/*
d_log_writer_json
  The JSON lines writer, a static table; null where D_CFG_LOG_FORMATS leaves it
out.
*/
const struct dj_log_writer*
d_log_writer_json(void)
{
#if (D_CFG_LOG_FORMATS & 0x2)
    return &dj_internal_log_json_writer;
#else
    return NULL;
#endif
}


//==============================================================================
// 5.  THE OTLP/JSON WRITER
//==============================================================================

#if (D_CFG_LOG_FORMATS & 0x4)

// dj_internal_log_otlp
//   struct: the OTLP attribute machine's state: a KeyValue list a level, or
// for a list an AnyValue's, and what a record's own facts are written under.
struct dj_internal_log_otlp
{
    struct dj_ostream*          os;
    uint32_t                    depth;
    uint64_t                    empty;   // bit per level: 1 while nothing is
                                         // in it
    uint64_t                    lists;   // bit per level: 1 when it is a list
    const struct dj_msg_module* module;  // the record's
    uint32_t                    names;   // D_LOG_OTLP_NAMES_*
};

/**
 * @brief Writes an AnyValue.
 *
 * @param[in,out] _os     the stream.
 * @param[in]     _value  the value.
 *
 * A string; an integer in int64's range as intValue, a decimal string, and
 * one past it, which int64 cannot hold, as its decimal digits in
 * stringValue, as OpenTelemetry's mapping of values has it; a bool; a
 * double, its NaN and infinities as protobuf's strings; none as {}.
 */
static
void
d_internal_log_otlp_any(
    struct dj_ostream*             _os,
    const struct dj_ostream_value* _value
)
{
    switch (_value->kind)
    {
        case D_OSTREAM_VALUE_TEXT:
            (void)d_ostream_write(_os,
                                  "{\"stringValue\":",
                                  15u);
            d_internal_log_value(_os,
                                 _value,
                                 (uint32_t)D_OSTREAM_CONVERT_JSON);
            break;
        case D_OSTREAM_VALUE_INTEGER:
            // int64 holds a magnitude to 2^63 - 1, or to 2^63 below zero;
            // a collector refuses an intValue past it, and the whole
            // request with it
            if ( (_value->high > 0x7FFFFFFFu) &&
                 ( (_value->negative == 0)        ||
                   (_value->high != 0x80000000u)  ||
                   (_value->low != 0u) ) )
            {
                (void)d_ostream_write(_os,
                                      "{\"stringValue\":\"",
                                      16u);
            }
            else
            {
                (void)d_ostream_write(_os,
                                      "{\"intValue\":\"",
                                      13u);
            }

            d_internal_log_value(_os,
                                 _value,
                                 (uint32_t)D_OSTREAM_CONVERT_RAW);
            (void)d_ostream_write_char(_os,
                                       '"');
            break;
        case D_OSTREAM_VALUE_BOOLEAN:
            (void)d_ostream_write(_os,
                                  "{\"boolValue\":",
                                  13u);
            d_internal_log_value(_os,
                                 _value,
                                 (uint32_t)D_OSTREAM_CONVERT_JSON);
            break;
        case D_OSTREAM_VALUE_REAL:
            (void)d_ostream_write(_os,
                                  "{\"doubleValue\":",
                                  15u);

            // a NaN, which JSON cannot hold, is written as a string
            if (_value->real != _value->real)
            {
                (void)d_ostream_write_cstr(_os,
                                           "\"NaN\"");
            }
            // nor infinities: written as strings too
            else if ( (_value->real > 1.7976931348623157e308) ||
                      (_value->real < -1.7976931348623157e308) )
            {
                (void)d_ostream_write_cstr(_os,
                                           (_value->real > 0.0)
                                               ? "\"Infinity\""
                                               : "\"-Infinity\"");
            }
            else
            {
                d_internal_log_value(_os,
                                     _value,
                                     (uint32_t)D_OSTREAM_CONVERT_JSON);
            }

            break;
        default:
            (void)d_ostream_write_char(_os,
                                       '{');
            break;
    }

    (void)d_ostream_write_char(_os,
                               '}');

    return;
}

/**
 * @brief Writes a KeyValue's start, {"key":...,"value":, after a comma unless
 *        it is its level's first.
 *
 * @param[in,out] _state  the list's state.
 * @param[in]     _key    the key.
 */
static
void
d_internal_log_otlp_key(
    struct dj_internal_log_otlp* _state,
    const char*                  _key
)
{
    const uint64_t bit = (uint64_t)1u << _state->depth;

    if ((_state->empty & bit) == 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   ',');
    }

    _state->empty &= ~bit;
    (void)d_ostream_write(_state->os,
                          "{\"key\":",
                          7u);
    d_internal_log_string(_state->os,
                          (_key != NULL) ? _key : "",
                          (_key != NULL) ? strlen(_key) : 0u);
    (void)d_ostream_write(_state->os,
                          ",\"value\":",
                          9u);

    return;
}

/**
 * @brief Writes a KeyValue's start for one of the record's facts, its key as
 *        log.otlp_names says (the log's decision 92).
 *
 * @param[in,out] _state  the list's state.
 * @param[in]     _key    the fact's key.
 * @param[in]     _depth  the fact's depth.
 *
 * At the top level, unless log.otlp_names asks for keys, OpenTelemetry's name
 * where the module's table gives one; else, where it asks for scoped names,
 * the key under the module's name, module.key, built in 256 bytes on the
 * stack; else the key. Nested, the key.
 */
static
void
d_internal_log_otlp_named(
    struct dj_internal_log_otlp* _state,
    const char*                  _key,
    uint32_t                     _depth
)
{
    char                    key[256] = { 0 };
    struct dj_ostream       os = { 0 };
    struct dj_ostream_fixed fixed = { 0 };

    if ( (_depth != 0u)            ||
         (_key == NULL)            ||
         (_state->module == NULL)  ||
         (_state->names == D_LOG_OTLP_NAMES_KEYS) )
    {
        d_internal_log_otlp_key(_state,
                                _key);

        return;
    }

    const char* name = d_log_fact_otel_name(_state->module,
                                            _key,
                                            strlen(_key));

    if ( (name == NULL) &&
         (_state->names == D_LOG_OTLP_NAMES_SCOPED) )
    {
        (void)d_ostream_init_fixed(&os,
                                   &fixed,
                                   key,
                                   sizeof(key),
                                   1);
        (void)d_ostream_write_cstr(&os,
                                   _state->module->name);
        (void)d_ostream_write_char(&os,
                                   '.');
        (void)d_ostream_write_cstr(&os,
                                   _key);
        (void)d_ostream_close(&os);
        name = key;
    }

    d_internal_log_otlp_key(_state,
                            (name != NULL) ? name : _key);

    return;
}

/**
 * @brief Starts the next of the level's: a KeyValue under its key, or in a
 *        list, whose items are values alone, a comma unless it is the first.
 *
 * @param[in,out] _state  the state.
 * @param[in]     _key    the key.
 * @param[in]     _depth  the depth.
 */
static
void
d_internal_log_otlp_start(
    struct dj_internal_log_otlp* _state,
    const char*                  _key,
    uint32_t                     _depth
)
{
    const uint64_t bit = (uint64_t)1u << _state->depth;

    // a KeyValue
    if ((_state->lists & bit) == 0u)
    {
        d_internal_log_otlp_named(_state,
                                  _key,
                                  _depth);

        return;
    }

    if ((_state->empty & bit) == 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   ',');
    }

    _state->empty &= ~bit;

    return;
}

/**
 * @brief Ends what d_internal_log_otlp_start started, at the level's depth: a
 *        KeyValue's brace, and nothing in a list.
 *
 * @param[in,out] _state  the state.
 */
static
void
d_internal_log_otlp_finish(
    struct dj_internal_log_otlp* _state
)
{
    // a KeyValue
    if ((_state->lists & ((uint64_t)1u << _state->depth)) == 0u)
    {
        (void)d_ostream_write_char(_state->os,
                                   '}');
    }

    return;
}

/**
 * @brief Writes a fact as a KeyValue, or in a list as its value.
 *
 * @param[in,out] _context  the list's state, struct dj_internal_log_otlp.
 * @param[in]     _fact     the fact.
 * @return 0.
 */
static
int
d_internal_log_otlp_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    struct dj_internal_log_otlp* const state =
        (struct dj_internal_log_otlp*)_context;

    d_internal_log_otlp_start(state,
                              _fact->key,
                              _fact->depth);
    d_internal_log_otlp_any(state->os,
                            &_fact->value);
    d_internal_log_otlp_finish(state);

    return 0;
}

/**
 * @brief Opens an object as a value that is a kvlistValue, or a list as one
 *        that is an arrayValue.
 *
 * @param[in,out] _state  the state.
 * @param[in]     _key    the key.
 * @param[in]     _depth  the depth.
 * @param[in]     _list   1 for a list; 0 for an object.
 */
static
void
d_internal_log_otlp_open(
    struct dj_internal_log_otlp* _state,
    const char*                  _key,
    uint32_t                     _depth,
    uint32_t                     _list
)
{
    _state->depth = _depth;
    d_internal_log_otlp_start(_state,
                              _key,
                              _depth);
    (void)d_ostream_write_cstr(_state->os,
                               (_list != 0u)
                                   ? "{\"arrayValue\":{\"values\":["
                                   : "{\"kvlistValue\":{\"values\":[");
    _state->depth  = _depth + 1u;
    _state->empty |= (uint64_t)1u << _state->depth;
    _state->lists &= ~((uint64_t)1u << _state->depth);
    _state->lists |= (uint64_t)_list << _state->depth;

    return;
}

/**
 * @brief Opens an object, whose value is a kvlistValue.
 *
 * @param[in,out] _context  the list's state, struct dj_internal_log_otlp.
 * @param[in]     _key      the object's key.
 * @param[in]     _label    unused.
 * @param[in]     _depth    the object's depth.
 * @return 0.
 */
static
int
d_internal_log_otlp_enter(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    (void)_label;
    d_internal_log_otlp_open((struct dj_internal_log_otlp*)_context,
                             _key,
                             _depth,
                             0u);

    return 0;
}

/**
 * @brief Opens a list, whose value is an arrayValue.
 *
 * @param[in,out] _context  the list's state, struct dj_internal_log_otlp.
 * @param[in]     _key      the list's key.
 * @param[in]     _label    unused.
 * @param[in]     _depth    the list's depth.
 * @return 0.
 */
static
int
d_internal_log_otlp_enter_list(
    void*       _context,
    const char* _key,
    const char* _label,
    uint32_t    _depth
)
{
    (void)_label;
    d_internal_log_otlp_open((struct dj_internal_log_otlp*)_context,
                             _key,
                             _depth,
                             1u);

    return 0;
}

/**
 * @brief Closes the object or the list opened last.
 *
 * @param[in,out] _context  the list's state, struct dj_internal_log_otlp.
 * @param[in]     _depth    the object's depth.
 * @return 0.
 */
static
int
d_internal_log_otlp_leave(
    void*    _context,
    uint32_t _depth
)
{
    struct dj_internal_log_otlp* const state =
        (struct dj_internal_log_otlp*)_context;

    (void)d_ostream_write(state->os,
                          "]}}",
                          3u);
    state->depth = _depth;
    d_internal_log_otlp_finish(state);

    return 0;
}

static const struct dj_desc_machine dj_internal_log_otlp_attributes =
{
    NULL, d_internal_log_otlp_fact, d_internal_log_otlp_enter,
    d_internal_log_otlp_leave, NULL, NULL, d_internal_log_otlp_enter_list
};

/**
 * @brief Writes a KeyValue of text, in a list whose state says whether it is
 *        the first.
 *
 * @param[in,out] _state  the list's state.
 * @param[in]     _key    the key.
 * @param[in]     _text   the text.
 */
static
void
d_internal_log_otlp_text(
    struct dj_internal_log_otlp* _state,
    const char*                  _key,
    const char*                  _text
)
{
    const struct dj_ostream_value value = d_ostream_value_text(_text);

    d_internal_log_otlp_key(_state,
                            _key);
    d_internal_log_otlp_any(_state->os,
                            &value);
    (void)d_ostream_write_char(_state->os,
                               '}');

    return;
}

/**
 * @brief Writes "resource":{"attributes":[service.name, process.pid]}.
 *
 * @param[in,out] _os        the stream.
 * @param[in]     _settings  the record's settings.
 */
static
void
d_internal_log_otlp_resource(
    struct dj_ostream*            _os,
    const struct dj_log_settings* _settings
)
{
    struct dj_internal_log_otlp list = { 0 };

    list.os     = _os;
    list.depth  = 0u;
    list.empty  = 1u;
    list.module = NULL;
    list.names  = D_LOG_OTLP_NAMES_KEYS;
    (void)d_ostream_write(_os,
                          "{\"resource\":{\"attributes\":[",
                          27u);
    d_internal_log_otlp_text(&list,
                             "service.name",
                             (_settings->service != NULL)
                                 ? _settings->service : "unknown_service");
#if D_INTERNAL_LOG_PID
    {
#if defined(_WIN32)
        const struct dj_ostream_value pid =
            d_ostream_value_long((long)_getpid());
#else
        const struct dj_ostream_value pid =
            d_ostream_value_long((long)getpid());
#endif

        d_internal_log_otlp_key(&list,
                                "process.pid");
        d_internal_log_otlp_any(_os,
                                &pid);
        (void)d_ostream_write_char(_os,
                                   '}');
    }
#endif
    (void)d_ostream_write(_os,
                          "]}",
                          2u);

    return;
}

/**
 * @brief Writes a time as a JSON string of nanoseconds, as OTLP writes a
 *        fixed64.
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _time  the time, in nanoseconds since 1970.
 * @return what the stream returns for the last write.
 */
static
int
d_internal_log_otlp_nanos_value(
    struct dj_ostream* _os,
    uint64_t           _time
)
{
    const struct dj_ostream_value time = d_ostream_value_uint64(_time);

    (void)d_ostream_write_char(_os,
                               '"');
    d_internal_log_value(_os,
                         &time,
                         (uint32_t)D_OSTREAM_CONVERT_RAW);

    return d_ostream_write_char(_os,
                                '"');
}

/**
 * @brief Writes a member whose value is a time in nanoseconds.
 *
 * @param[in,out] _os    the stream.
 * @param[in]     _key   the member's key.
 * @param[in]     _time  the time, in nanoseconds since 1970.
 */
static
void
d_internal_log_otlp_nanos(
    struct dj_ostream* _os,
    const char*        _key,
    uint64_t           _time
)
{
    d_internal_log_member(_os,
                          _key,
                          0);
    (void)d_internal_log_otlp_nanos_value(_os,
                                          _time);

    return;
}

/**
 * @brief A record's attributes: its code and module, then its facts, and the
 *        count of facts dropped where log.dropped_count asks for it.
 *
 * @param[in,out] _os     the stream.
 * @param[in]     _entry  the record.
 */
static
void
d_internal_log_otlp_attributes(
    struct dj_ostream*         _os,
    const struct dj_log_entry* _entry
)
{
    const struct dj_log_settings* const settings = _entry->settings;
    struct dj_internal_log_otlp         list = { 0 };
    char                                code[160] = { 0 };

    d_internal_log_member(_os,
                          "attributes",
                          0);
    (void)d_ostream_write_char(_os,
                               '[');
    list.os     = _os;
    list.depth  = 0u;
    list.empty  = 1u;
    list.module = _entry->code->module;
    list.names  = settings->otlp_names;
    d_internal_log_otlp_text(&list,
                             "code",
                             d_internal_log_code_text(_entry->code,
                                                      0u,
                                                      code,
                                                      sizeof(code)));
    d_internal_log_otlp_text(&list,
                             "module",
                             _entry->code->module->name);
    (void)d_desc_replay(_entry->facts,
                        &dj_internal_log_otlp_attributes,
                        &list);
    (void)d_ostream_write_char(_os,
                               ']');

    if ( (settings->dropped_count != 0u) &&
         (_entry->dropped != 0u) )
    {
        const struct dj_ostream_value dropped =
            d_ostream_value_size(_entry->dropped);

        d_internal_log_member(_os,
                              "droppedAttributesCount",
                              0);
        d_internal_log_value(_os,
                             &dropped,
                             (uint32_t)D_OSTREAM_CONVERT_JSON);
    }

    return;
}

/**
 * @brief Writes a record as one ExportLogsServiceRequest a line: the resource,
 *        the module's scope, and the record.
 *
 * @param[in]     _context  unused; a writer's context.
 * @param[in,out] _os       the stream.
 * @param[in]     _entry    the record.
 * @return 0.
 */
static
int
d_internal_log_otlp_record(
    void*                      _context,
    struct dj_ostream*         _os,
    const struct dj_log_entry* _entry
)
{
    const struct dj_log_settings* const settings = _entry->settings;

    (void)_context;
    (void)d_ostream_write(_os,
                          "{\"resourceLogs\":[",
                          17u);
    d_internal_log_otlp_resource(_os,
                                 settings);
    (void)d_ostream_write(_os,
                          ",\"scopeLogs\":[{\"scope\":{",
                          24u);

    if (settings->scope != 0u)
    {
        (void)d_ostream_write(_os,
                              "\"name\":",
                              7u);
        d_internal_log_string(_os,
                              _entry->code->module->name,
                              strlen(_entry->code->module->name));
    }

    (void)d_ostream_write(_os,
                          "},\"logRecords\":[{",
                          17u);
    (void)d_ostream_write(_os,
                          "\"timeUnixNano\":",
                          15u);
    (void)d_internal_log_otlp_nanos_value(_os,
                                          _entry->time);

    if (settings->observed_time != 0u)
    {
        d_internal_log_otlp_nanos(_os,
                                  "observedTimeUnixNano",
                                  _entry->observed);
    }

    if (settings->severity_number != 0u)
    {
        const struct dj_ostream_value number =
            d_ostream_value_ulong(_entry->severity);

        d_internal_log_member(_os,
                              "severityNumber",
                              0);
        d_internal_log_value(_os,
                             &number,
                             (uint32_t)D_OSTREAM_CONVERT_JSON);
    }

    d_internal_log_member(_os,
                          "severityText",
                          0);
    d_internal_log_string(_os,
                          _entry->level,
                          strlen(_entry->level));
    d_internal_log_member(_os,
                          "body",
                          0);
    (void)d_ostream_write(_os,
                          "{\"stringValue\":",
                          15u);
    d_internal_log_string(_os,
                          _entry->body,
                          _entry->body_size);
    (void)d_ostream_write_char(_os,
                               '}');

    // the attributes: code and module, then the facts, and the dropped
    d_internal_log_otlp_attributes(_os,
                                   _entry);

    (void)d_ostream_write(_os,
                          "}]}]}]}\n",
                          8u);

    return 0;
}

static const struct dj_log_writer dj_internal_log_otlp_writer =
{
    NULL, d_internal_log_otlp_record, NULL, NULL
};

#endif  // D_CFG_LOG_FORMATS & 0x4

/*
d_log_writer_otlp
  The OTLP writer, a static table; null where D_CFG_LOG_FORMATS leaves it out.
*/
const struct dj_log_writer*
d_log_writer_otlp(void)
{
#if (D_CFG_LOG_FORMATS & 0x4)
    return &dj_internal_log_otlp_writer;
#else
    return NULL;
#endif
}


#endif  // RE_STD_HAS_INT64

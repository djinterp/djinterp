/*******************************************************************************
* djinterp [render]                                                 path2d_svg.c
*
*   Paths as SVG path data, read and written (path2d.h).
*   The reader is SVG 2's grammar by hand: a command, then its numbers as long
* as there are any, a comma or white space between two numbers only where they
* would run together. A number is found by its shape first, since "1-2" is two
* and "1.5.5" is two, and only then read, by float_text.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/path2d_svg.c
* link(s):   https://www.w3.org/TR/SVG2/paths.html#PathDataBNF
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <string.h>   // memcpy, strchr
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/text/float_text.h"  // d_float_text_*
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // points


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// DEGREE
//   constant: a degree, in radians.
static const double DEGREE = 0.01745329251994329577;

// dj_internal_path2d_reader
//   struct: path data being read: where the reader is, and what the commands
// that go on from the last one need of it.
struct dj_internal_path2d_reader
{
    const char*       text;
    size_t            length;
    size_t            at;
    struct dj_path2d* out;
    struct dj_point2d pen;     // the last point
    struct dj_point2d start;   // where the part began
    struct dj_point2d handle;  // the last curve's second handle, or the point
                               // that drew the last quadratic
    char              last;    // the last command, upper case
};

/**
 * @brief Goes past white space, and one comma with it.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _comma   whether a comma may stand there.
 */
static
void
d_internal_path2d_skip(
    struct dj_internal_path2d_reader* _reader,
    bool                              _comma
)
{
    bool comma = _comma;

    while (_reader->at < _reader->length)
    {
        const char ch = _reader->text[_reader->at];

        if ( (ch == ',') &&
             (comma) )
        {
            comma = false;
        }
        else if ( (ch != ' ')   &&
                  (ch != '\t')  &&
                  (ch != '\n')  &&
                  (ch != '\r')  &&
                  (ch != '\f') )
        {
            break;
        }

        _reader->at += 1u;
    }

    return;
}

/**
 * @brief Goes past digits.
 *
 * @param[in] _reader  the reader.
 * @param[in] _at      where they may begin.
 * @return where they end.
 */
static
size_t
d_internal_path2d_digits(
    const struct dj_internal_path2d_reader* _reader,
    size_t                                  _at
)
{
    while ( (_at < _reader->length)      &&
            (_reader->text[_at] >= '0')  &&
            (_reader->text[_at] <= '9') )
    {
        _at += 1u;
    }

    return _at;
}

/**
 * @brief Whether the reader is at a character of a set.
 *
 * @param[in] _reader  the reader.
 * @param[in] _at      where.
 * @param[in] _set     the set, terminated.
 * @return true if so; false at the text's end.
 */
static
bool
d_internal_path2d_is_at(
    const struct dj_internal_path2d_reader* _reader,
    size_t                                  _at,
    const char*                             _set
)
{
    return ( (_at < _reader->length)       &&
             (_reader->text[_at] != '\0')  &&
             (strchr(_set,
                     _reader->text[_at]) != NULL) );
}

/**
 * @brief Reads a number, past what may stand before it.
 *
 * @param[in,out] _reader  the reader; past the number where there is one.
 * @param[in]     _comma   whether a comma may stand before it.
 * @param[out]    _out     receives the number.
 * @return true, or false where there is none.
 */
static
bool
d_internal_path2d_number(
    struct dj_internal_path2d_reader* _reader,
    bool                              _comma,
    double*                           _out
)
{
    d_internal_path2d_skip(_reader,
                           _comma);

    const size_t sign   =
        _reader->at + ((d_internal_path2d_is_at(_reader,
                                                _reader->at,
                                                "+-")) ? 1u : 0u);
    size_t       end    = d_internal_path2d_digits(_reader,
                                                   sign);
    size_t       digits = end - sign;

    if (d_internal_path2d_is_at(_reader,
                                end,
                                "."))
    {
        const size_t part = d_internal_path2d_digits(_reader,
                                                     end + 1u);

        digits += part - (end + 1u);
        end     = part;
    }

    if (digits == 0u)
    {
        return false;
    }

    // an exponent, where it has digits of its own
    if (d_internal_path2d_is_at(_reader,
                                end,
                                "eE"))
    {
        const size_t power = end + ((d_internal_path2d_is_at(_reader,
                                                             end + 1u,
                                                             "+-")) ? 2u : 1u);
        const size_t past  = d_internal_path2d_digits(_reader,
                                                      power);

        end = (past > power) ? past : end;
    }

    // out of a double's range is an error, as SVG's numbers have one
    if (d_float_text_read_double(_reader->text + _reader->at,
                                 end - _reader->at,
                                 _out) != D_FLOAT_TEXT_OK)
    {
        return false;
    }

    _reader->at = end;

    return true;
}

/**
 * @brief Reads one of an arc's two flags, which may run together with what
 *        follows.
 *
 * @param[in,out] _reader  the reader.
 * @param[out]    _out     receives the flag, 0 or 1.
 * @return true, or false where there is none.
 */
static
bool
d_internal_path2d_flag(
    struct dj_internal_path2d_reader* _reader,
    double*                           _out
)
{
    d_internal_path2d_skip(_reader,
                           true);

    if (!d_internal_path2d_is_at(_reader,
                                 _reader->at,
                                 "01"))
    {
        return false;
    }

    *_out        = (_reader->text[_reader->at] == '1') ? 1.0 : 0.0;
    _reader->at += 1u;

    return true;
}

/**
 * @brief How many numbers a command takes.
 *
 * @param[in] _command  the command, upper case.
 * @return how many; 0 for Z.
 */
static
size_t
d_internal_path2d_takes(
    char _command
)
{
    switch (_command)
    {
        case 'H':
        case 'V':
            return 1u;

        case 'M':
        case 'L':
        case 'T':
            return 2u;

        case 'S':
        case 'Q':
            return 4u;

        case 'C':
            return 6u;

        case 'A':
            return 7u;

        default:
            return 0u;
    }
}

/**
 * @brief Reads a command's numbers.
 *
 * @param[in,out] _reader   the reader.
 * @param[in]     _command  the command, upper case.
 * @param[in]     _again    whether they follow the numbers of the same
 *                          command, so that a comma may stand before them.
 * @param[out]    _n        receives the numbers.
 * @return how many there were: fewer than it takes where they end early.
 */
static
size_t
d_internal_path2d_numbers(
    struct dj_internal_path2d_reader* _reader,
    char                              _command,
    bool                              _again,
    double                            _n[7]
)
{
    const size_t takes = d_internal_path2d_takes(_command);
    size_t       count = 0u;

    while (count < takes)
    {
        const bool flag = ( (_command == 'A') &&
                            ( (count == 3u) ||
                              (count == 4u) ) );
        const bool read =
            (flag) ? d_internal_path2d_flag(_reader,
                                            &_n[count]) : d_internal_path2d_number(
                                                              _reader,
                                                              ( (count > 0u) ||
                                                                (_again) ),
                                                              &_n[count]);

        if (!read)
        {
            break;
        }

        count += 1u;
    }

    return count;
}

/**
 * @brief Moves a command's points by the last one, where it is written in
 *        lower case.
 *
 * @param[in]     _reader   the reader.
 * @param[in]     _command  the command, upper case.
 * @param[in,out] _n        its numbers.
 */
static
void
d_internal_path2d_relate(
    const struct dj_internal_path2d_reader* _reader,
    char                                    _command,
    double                                  _n[7]
)
{
    const size_t takes = d_internal_path2d_takes(_command);

    if (_command == 'V')
    {
        _n[0] += _reader->pen.y;

        return;
    }

    // an arc's first five are no point
    for (size_t at = (_command == 'A') ? 5u : 0u; at < takes; ++at)
    {
        const bool across =
            ( (_command == 'A') ? (at == 5u) : ((at % 2u) == 0u) );

        _n[at] += (across) ? _reader->pen.x : _reader->pen.y;
    }

    return;
}

/**
 * @brief Draws a curve that has all its numbers: C, S, Q or T.
 *
 * @param[in,out] _reader   the reader; receives the curve's handle.
 * @param[in]     _command  the command, upper case.
 * @param[in]     _n        its numbers, from the page's corner.
 * @param[in]     _end      where the curve ends.
 *
 * S and T take as their first handle the last curve's, turned about the last
 * point, where the last command drew a curve of their kind; otherwise the last
 * point itself.
 */
static
void
d_internal_path2d_curve(
    struct dj_internal_path2d_reader* _reader,
    char                              _command,
    const double                      _n[7],
    struct dj_point2d                 _end
)
{
    const struct dj_point2d pen    = _reader->pen;
    const char              last   = _reader->last;
    const bool              cubic  = ( (_command == 'S') &&
                                       ( (last == 'C') ||
                                         (last == 'S') ) );
    const bool              quad   = ( (_command == 'T') &&
                                       ( (last == 'Q') ||
                                         (last == 'T') ) );
    const bool              turns  = ( (cubic) ||
                                       (quad) );
    const double            hx     =
        (turns) ? ((2.0 * pen.x) - _reader->handle.x) : pen.x;
    const double            hy     =
        (turns) ? ((2.0 * pen.y) - _reader->handle.y) : pen.y;
    const size_t            second = (_command == 'C') ? 2u : 0u;

    // T draws from the handle it was given; the rest say their own
    _reader->handle.x = (_command == 'T') ? hx : _n[second];
    _reader->handle.y = (_command == 'T') ? hy : _n[second + 1u];

    if ( (_command == 'Q') ||
         (_command == 'T') )
    {
        d_path2d_quad_to(_reader->out,
                         _reader->handle.x,
                         _reader->handle.y,
                         _end.x,
                         _end.y);

        return;
    }

    d_path2d_cubic_to(_reader->out,
                      (_command == 'C') ? _n[0] : hx,
                      (_command == 'C') ? _n[1] : hy,
                      _reader->handle.x,
                      _reader->handle.y,
                      _end.x,
                      _end.y);

    return;
}

/**
 * @brief Draws a command that has all its numbers.
 *
 * @param[in,out] _reader   the reader.
 * @param[in]     _command  the command, upper case.
 * @param[in]     _n        its numbers, from the page's corner.
 */
static
void
d_internal_path2d_command(
    struct dj_internal_path2d_reader* _reader,
    char                              _command,
    const double                      _n[7]
)
{
    struct dj_path2d* out   = _reader->out;
    const size_t      takes = d_internal_path2d_takes(_command);
    struct dj_point2d end   = _reader->pen;

    if (takes >= 2u)
    {
        end.x = _n[takes - 2u];
        end.y = _n[takes - 1u];
    }

    switch (_command)
    {
        case 'M':
            d_path2d_move_to(out,
                             end.x,
                             end.y);
            _reader->start = end;

            break;

        case 'H':
            end.x = _n[0];
            d_path2d_line_to(out,
                             end.x,
                             end.y);

            break;

        case 'V':
            end.y = _n[0];
            d_path2d_line_to(out,
                             end.x,
                             end.y);

            break;

        case 'L':
            d_path2d_line_to(out,
                             end.x,
                             end.y);

            break;

        case 'A':
            d_path2d_arc_to(out,
                            _n[0],
                            _n[1],
                            _n[2] * DEGREE,
                            (_n[3] != 0.0),
                            (_n[4] != 0.0),
                            end.x,
                            end.y);

            break;

        case 'Z':
            d_path2d_close(out);
            end = _reader->start;

            break;

        default:
            d_internal_path2d_curve(_reader,
                                    _command,
                                    _n,
                                    end);

            break;
    }

    _reader->pen  = end;
    _reader->last = _command;

    return;
}


//==============================================================================
// 2.  AS TEXT
//==============================================================================

/*
d_path2d_read_svg
  A command, then its numbers for as long as there are any: a move's second
pair on are lines. The data begins with a move.
*/
bool
d_path2d_read_svg(
    const char*       _text,
    size_t            _length,
    struct dj_path2d* _out
)
{
    struct dj_internal_path2d_reader reader =
        { NULL, 0u, 0u, NULL, { 0.0, 0.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }, '\0' };

    reader.text   = _text;
    reader.length = (_text) ? _length : 0u;
    reader.out    = _out;
    d_internal_path2d_skip(&reader,
                           false);

    while (reader.at < reader.length)
    {
        const char written = reader.text[reader.at];
        const bool related = ( (written >= 'a') &&
                               (written <= 'z') );
        char       command =
            (char)((related) ? (written - ('a' - 'A')) : written);
        double     n[7]    = { 0.0 };

        if ( (command == '\0')          ||
             (strchr("MLHVCSQTAZ",
                     command) == NULL)  ||
             ( (reader.last == '\0') &&
               (command != 'M') ) )
        {
            return false;
        }

        reader.at += 1u;

        for (bool again = false; ; again = true)
        {
            const size_t before = reader.at;
            const size_t count  = d_internal_path2d_numbers(&reader,
                                                            command,
                                                            again,
                                                            n);

            // no more of them: a command that takes some has had one lot
            if ( (count == 0u) &&
                 ( (again) ||
                   (d_internal_path2d_takes(command) > 0u) ) )
            {
                reader.at = (again) ? before : reader.at;

                if (!again)
                {
                    return false;
                }

                break;
            }

            if (count < d_internal_path2d_takes(command))
            {
                return false;
            }

            if (related)
            {
                d_internal_path2d_relate(&reader,
                                         command,
                                         n);
            }

            d_internal_path2d_command(&reader,
                                      command,
                                      n);

            if (command == 'Z')
            {
                break;
            }

            command = (command == 'M') ? 'L' : command;
        }

        d_internal_path2d_skip(&reader,
                               false);
    }

    return (!_out->lost);
}

// dj_internal_path2d_writer
//   struct: path data being written into a room that may be too small.
struct dj_internal_path2d_writer
{
    char*  out;
    size_t capacity;
    size_t length;  // the whole text's so far, what did not fit with it
};

/**
 * @brief Writes some text, as much as fits.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 */
static
void
d_internal_path2d_write(
    struct dj_internal_path2d_writer* _writer,
    const char*                       _text,
    size_t                            _length
)
{
    // room for the terminator is kept
    if ((_writer->length + 1u) < _writer->capacity)
    {
        const size_t room = (_writer->capacity - 1u) - _writer->length;

        memcpy(_writer->out + _writer->length,
               _text,
               (_length < room) ? _length : room);
    }

    _writer->length += _length;

    return;
}

/*
d_path2d_write_svg
  A verb's letter against its first number, a space between numbers.
*/
size_t
d_path2d_write_svg(
    const struct dj_path2d* _path,
    int                     _places,
    char*                   _out,
    size_t                  _capacity
)
{
    static const char                LETTERS[4] = { 'M', 'L', 'C', 'Z' };
    struct dj_internal_path2d_writer writer     = { NULL, 0u, 0u };
    size_t                           point      = 0u;

    writer.out      = _out;
    writer.capacity = (_out) ? _capacity : 0u;

    for (size_t at = 0u; at < _path->verb_count; ++at)
    {
        const enum dj_path2d_verb verb  = (enum dj_path2d_verb)_path->verbs[at];
        const size_t              count = D_PATH2D_VERB_POINTS(verb);

        d_internal_path2d_write(&writer,
                                &LETTERS[verb],
                                1u);

        for (size_t each = 0u; each < (2u * count); ++each)
        {
            const struct dj_point2d* from = &_path->points[point + (each / 2u)];
            // filled before it is read
            char         number[D_FLOAT_TEXT_FIXED_MAX];
            const size_t length = d_float_text_write_fixed_double(
                                      ((each % 2u) == 0u) ? from->x : from->y,
                                      _places,
                                      true,
                                      number,
                                      sizeof(number));

            if (each > 0u)
            {
                d_internal_path2d_write(&writer,
                                        " ",
                                        1u);
            }

            d_internal_path2d_write(&writer,
                                    number,
                                    length);
        }

        point += count;
    }

    if (writer.capacity > 0u)
    {
        writer.out[(writer.length < writer.capacity)
                   ? writer.length
                   : (writer.capacity - 1u)] =
            '\0';
    }

    return writer.length;
}

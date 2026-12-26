/*******************************************************************************
* djinterp [wasm]                                                        stdio.c
*
* Formatting, and the two streams, for a wasm32 build.
*   One formatter serves both. Into a string, it writes what fits and counts
* the rest; into a stream, it fills a small buffer and drains it to the
* stream whenever it is full. Integers, text and characters are converted
* here; a real goes to the host, whose formatting is exact.
*   A stream writes through the host's d_host_write and holds nothing back.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/stdio.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.25
*******************************************************************************/

#include <stdio.h>      // corresponding header
#include <ctype.h>      // isdigit
#include <errno.h>      // errno, EBADF, EINVAL, ENOSPC
#include <limits.h>     // INT_MAX
#include <stdarg.h>     // va_list, va_arg, va_copy
#include <stddef.h>     // size_t, NULL
#include <stdint.h>     // int32_t, uint32_t
#include <stdlib.h>     // malloc, free
#include <string.h>     // strlen
#include <sys/types.h>  // ssize_t
#include "internal.h"   // d_host_write, the decimal, d_libc_write


//==============================================================================
// 1.  THE STREAMS
//==============================================================================

// D_LIBC_WRITE_MAX
//   constant: the most bytes one d_host_write is given, so its count fits
// its int32_t.
#define D_LIBC_WRITE_MAX 0x40000000u

static FILE g_stdout = { 1, 0, 0, NULL, NULL, 0u, 0u, 0u, EOF };
static FILE g_stderr = { 2, 0, 0, NULL, NULL, 0u, 0u, 0u, EOF };

FILE* const stdout = &g_stdout;
FILE* const stderr = &g_stderr;

/*
d_libc_write
  Writes _size bytes to _stream through the host, in parts the host's count
can hold, and returns how many it took. When it took fewer, the stream's
error is set, and errno says why: ENOSPC when the host had nowhere to put
the rest, EBADF when it has no such stream (or there is none, or it is a
file, which a module reads and never writes).
*/
size_t
d_libc_write(
    FILE*       _stream,
    const void* _bytes,
    size_t      _size
)
{
    const unsigned char* bytes = (const unsigned char*)_bytes;
    size_t               done  = 0u;

    if ( (_stream == NULL) ||
         (_stream->handle == D_LIBC_STREAM_FILE) )
    {
        errno = EBADF;

        if (_stream != NULL)
        {
            _stream->error = 1;
        }

        return 0u;
    }

    while (done < _size)
    {
        const uint32_t part = (_size - done > D_LIBC_WRITE_MAX)
                                  ? D_LIBC_WRITE_MAX
                                  : (uint32_t)(_size - done);
        const int32_t  took = d_host_write(_stream->handle, bytes + done,
                                           part);

        if (took < 0)
        {
            errno          = EBADF;
            _stream->error = 1;

            break;
        }

        // a host that says it took more than it was given took it all
        done += ((uint32_t)took < part) ? (uint32_t)took : part;

        if ((uint32_t)took < part)
        {
            errno          = ENOSPC;
            _stream->error = 1;

            break;
        }
    }

    return done;
}

/*
fputc
  As C's fputc.
*/
int
fputc(
    int   _c,
    FILE* _stream
)
{
    const unsigned char c = (unsigned char)_c;

    return (d_libc_write(_stream,
                         &c,
                         1u) == 1u) ? (int)c : EOF;
}

/*
putc
  As C's putc: fputc.
*/
int
putc(
    int   _c,
    FILE* _stream
)
{
    return fputc(_c,
                 _stream);
}

/*
putchar
  As C's putchar: fputc onto stdout.
*/
int
putchar(
    int _c
)
{
    return fputc(_c,
                 stdout);
}

/*
fputs
  As C's fputs.
*/
int
fputs(
    const char* _text,
    FILE*       _stream
)
{
    const size_t size = strlen(_text);

    return (d_libc_write(_stream,
                         _text,
                         size) == size) ? 0 : EOF;
}

/*
puts
  As C's puts.
*/
int
puts(
    const char* _text
)
{
    return ( (fputs(_text,
                    stdout) == 0) &&
             (fputc('\n',
                    stdout) == '\n') ) ? 0 : EOF;
}

/*
fwrite
  As C's fwrite.
*/
size_t
fwrite(
    const void* _data,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
)
{
    if ( (_size == 0u) ||
         (_count == 0u) )
    {
        return 0u;
    }

    // more than memory holds: no such data can have been given
    if (_count > (size_t)-1 / _size)
    {
        errno = EINVAL;

        if (_stream != NULL)
        {
            _stream->error = 1;
        }

        return 0u;
    }

    return d_libc_write(_stream,
                        _data,
                        _size * _count) / _size;
}

/*
fflush
  Nothing is held back, so there is nothing to flush
*/
int
fflush(
    FILE* _stream
)
{
    (void)_stream;

    return 0;
}

/*
ferror
  As C's ferror.
*/
int
ferror(
    FILE* _stream
)
{
    return ( (_stream != NULL) &&
             (_stream->error) );
}

/*
feof
  As C's feof.
*/
int
feof(
    FILE* _stream
)
{
    return ( (_stream != NULL) &&
             (_stream->eof) );
}

/*
clearerr
  As C's clearerr.
*/
void
clearerr(
    FILE* _stream
)
{
    if (_stream != NULL)
    {
        _stream->error = 0;
        _stream->eof   = 0;
    }

    return;
}


//==============================================================================
// 2.  THE FORMATTER
//==============================================================================

// where the formatter's text goes: a string, or a stream through a buffer
struct dj_libc_out
{
    char*  buffer;    // the string, or the stream's buffer
    size_t capacity;  // the buffer's size
    size_t length;    // the text's length: written, or that would have been
    FILE*  stream;    // NULL for a string
    size_t held;      // for a stream: the bytes in the buffer, not yet written
    int    failed;    // for a stream: a write fell short
};

// one conversion's specification
struct dj_libc_spec
{
    int  left;       // the flag '-'
    int  plus;       // '+'
    int  space;      // ' '
    int  alt;        // '#'
    int  zero;       // '0'
    int  width;      // 0 when none is given
    int  precision;  // -1 when none is given
    int  length;     // -2 char, -1 short, 0 int, 1 long, 2 long long,
                     // 3 size_t, 4 long double
    char conv;       // the conversion's character
};

/**
 * @brief Writes an output's buffered bytes to its stream.
 *
 * @param[in,out] _out  the output; its buffer is emptied.
 *
 * Writes the buffer's bytes to the stream, unless a write already failed.
 */
static
void
d_libc_drain(
    struct dj_libc_out* _out
)
{
    if ( (_out->held > 0u)  &&
         (!_out->failed)    &&
         (d_libc_write(_out->stream,
                       _out->buffer,
                       _out->held) !=
              _out->held) )
    {
        _out->failed = 1;
    }

    _out->held = 0u;

    return;
}

/**
 * @brief Puts one character to an output, counting it whether or not it fits.
 *
 * @param[in,out] _out  the output: a stream's buffer, or a caller's.
 * @param[in]     _c    the character.
 */
static
void
d_libc_put(
    struct dj_libc_out* _out,
    char                _c
)
{
    if (_out->stream == NULL)
    {
        if (_out->length + 1u < _out->capacity)
        {
            _out->buffer[_out->length] = _c;
        }
    }
    else
    {
        if (_out->held == _out->capacity)
        {
            d_libc_drain(_out);
        }

        _out->buffer[_out->held] = _c;
        ++_out->held;
    }

    ++_out->length;

    return;
}

/**
 * @brief Puts one character to an output a number of times.
 *
 * @param[in,out] _out    the output: a stream's buffer, or a caller's.
 * @param[in]     _c      the character.
 * @param[in]     _count  how many times; none when it is not positive.
 */
static
void
d_libc_put_n(
    struct dj_libc_out* _out,
    char                _c,
    int                 _count
)
{
    for (int i = 0; i < _count; ++i)
    {
        d_libc_put(_out,
                   _c);
    }

    return;
}

/**
 * @brief Writes one converted field.
 *
 * @param[in,out] _out          the output: a stream's buffer, or a caller's.
 * @param[in]     _spec         the conversion's specification.
 * @param[in]     _prefix       its sign or prefix.
 * @param[in]     _zeros        the zeros a precision asks for.
 * @param[in]     _body         its digits.
 * @param[in]     _body_length  their length.
 * @param[in]     _zero_pad     nonzero when a '0' flag pads it.
 *
 * Writes one converted field: its sign or prefix, then the zeros a precision
 * asks for, then its digits, padded to the width. A '0' flag pads with zeros
 * between the prefix and the digits, as printf does, and '-' pads with spaces
 * on the right instead.
 */
static
void
d_libc_emit(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    const char*                _prefix,
    int                        _zeros,
    const char*                _body,
    int                        _body_length,
    int                        _zero_pad
)
{
    const int prefix_length = (int)strlen(_prefix);
    const int used          = prefix_length + _zeros + _body_length;
    const int pad           = (_spec->width > used) ? _spec->width - used : 0;

    if ( (!_spec->left) &&
         (!_zero_pad) )
    {
        d_libc_put_n(_out,
                     ' ',
                     pad);
    }

    for (int i = 0; i < prefix_length; ++i)
    {
        d_libc_put(_out,
                   _prefix[i]);
    }

    if ( (!_spec->left) &&
         _zero_pad )
    {
        d_libc_put_n(_out,
                     '0',
                     pad);
    }

    d_libc_put_n(_out,
                 '0',
                 _zeros);

    for (int i = 0; i < _body_length; ++i)
    {
        d_libc_put(_out,
                   _body[i]);
    }

    if (_spec->left)
    {
        d_libc_put_n(_out,
                     ' ',
                     pad);
    }

    return;
}

/**
 * @brief Reads a conversion's specification.
 *
 * @param[in]     _f     the format, just past the '%'.
 * @param[out]    _spec  receives the specification.
 * @param[in,out] _args  the arguments; a width or a precision of '*' is taken.
 * @return where the conversion character is; at the '\0' when the format ends
 *         first.
 *
 * Reads a conversion's specification from just past its '%' to its conversion
 * character, taking a width or a precision of '*' from _args. Returns where the
 * conversion character is ('\0' when the format ends first).
 */
static
const char*
d_libc_read_spec(
    const char*          _f,
    struct dj_libc_spec* _spec,
    va_list*             _args
)
{
    // flags
    for (;; ++_f)
    {
        if (*_f == '-')      { _spec->left  = 1; }
        else if (*_f == '+') { _spec->plus  = 1; }
        else if (*_f == ' ') { _spec->space = 1; }
        else if (*_f == '#') { _spec->alt   = 1; }
        else if (*_f == '0') { _spec->zero  = 1; }
        else                 { break; }
    }

    if (*_f == '*')
    {
        _spec->width = va_arg(*_args,
                              int);

        if (_spec->width < 0)
        {
            _spec->left  = 1;
            _spec->width = -_spec->width;
        }

        ++_f;
    }
    else
    {
        while (isdigit((unsigned char)*_f))
        {
            _spec->width = _spec->width * 10 + (*_f++ - '0');
        }
    }

    if (*_f == '.')
    {
        ++_f;
        _spec->precision = 0;

        if (*_f == '*')
        {
            _spec->precision = va_arg(*_args,
                                      int);
            ++_f;
        }
        else
        {
            while (isdigit((unsigned char)*_f))
            {
                _spec->precision = _spec->precision * 10 + (*_f++ - '0');
            }
        }
    }

    // the length: hh and h read an int, as printf's promotion leaves it,
    // and convert it back
    if ( (_f[0] == 'h') &&
         (_f[1] == 'h') )
    {
        _spec->length  = -2;
        _f            += 2;
    }
    else if (_f[0] == 'h')
    {
        _spec->length  = -1;
        _f            += 1;
    }
    else if ( (_f[0] == 'l') &&
              (_f[1] == 'l') )
    {
        _spec->length  = 2;
        _f            += 2;
    }
    else if (_f[0] == 'l')
    {
        _spec->length  = 1;
        _f            += 1;
    }
    else if (_f[0] == 'L')
    {
        _spec->length  = 4;
        _f            += 1;
    }
    else if ( (_f[0] == 'z') ||
              (_f[0] == 't') )
    {
        _spec->length  = 3;
        _f            += 1;
    }
    else if (_f[0] == 'j')
    {
        _spec->length  = 2;
        _f            += 1;
    }

    _spec->conv = *_f;

    return _f;
}

/**
 * @brief Writes a %s conversion.
 *
 * @param[in,out] _out   the output: a stream's buffer, or a caller's.
 * @param[in]     _spec  the conversion's specification.
 * @param[in,out] _args  the arguments; the conversion's value is taken.
 *
 * %s.
 */
static
void
d_libc_convert_text(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    va_list*                   _args
)
{
    const char* s      = va_arg(*_args,
                                const char*);
    int         length = 0;

    if (s == NULL)
    {
        s = "(null)";
    }

    while ( (s[length] != '\0') &&
            ( (_spec->precision < 0) ||
              (length < _spec->precision) ) )
    {
        ++length;
    }

    d_libc_emit(_out,
                _spec,
                "",
                0,
                s,
                length,
                0);

    return;
}

/**
 * @brief Takes an integer or %p conversion's value from the arguments.
 *
 * @param[in]     _spec    the conversion's specification.
 * @param[in,out] _args    the arguments; the value is taken.
 * @param[out]    _prefix  receives the sign the value and the flags ask for:
 *                         "-", "+" or " ", or "" for none.
 * @return the value's magnitude.
 */
static
unsigned long long
d_libc_take_integer(
    const struct dj_libc_spec* _spec,
    va_list*                   _args,
    const char**               _prefix
)
{
    const char conv   = _spec->conv;
    const int  length = _spec->length;

    *_prefix = "";

    // a signed conversion: its sign, then its magnitude
    if ( (conv == 'd') ||
         (conv == 'i') )
    {
        const long long v =
            (length == 2)  ? va_arg(*_args,
                                    long long)
          : (length == 1)  ? (long long)va_arg(*_args,
                                               long)
          : (length == 3)  ? (long long)va_arg(*_args,
                                               ssize_t)
          : (length == -1) ? (long long)(short)va_arg(*_args,
                                                      int)
          : (length == -2) ? (long long)(signed char)va_arg(*_args,
                                                            int)
                           : (long long)va_arg(*_args,
                                               int);

        *_prefix = (v < 0)      ? "-"
                 : _spec->plus  ? "+"
                 : _spec->space ? " "
                                : "";

        return (v < 0) ? (0u - (unsigned long long)v)
                       : (unsigned long long)v;
    }

    return (conv == 'p')  ? (unsigned long long)(size_t)va_arg(*_args,
                                                               void*)
         : (length == 2)  ? va_arg(*_args,
                                   unsigned long long)
         : (length == 1)  ? (unsigned long long)va_arg(*_args,
                                                       unsigned long)
         : (length == 3)  ? (unsigned long long)va_arg(*_args,
                                                       size_t)
         : (length == -1) ? (unsigned long long)(unsigned short)
                                va_arg(*_args,
                                       unsigned int)
         : (length == -2) ? (unsigned long long)(unsigned char)
                                va_arg(*_args,
                                       unsigned int)
                         : (unsigned long long)va_arg(*_args,
                                                      unsigned int);
}

/**
 * @brief Writes an integer or %p conversion.
 *
 * @param[in,out] _out   the output: a stream's buffer, or a caller's.
 * @param[in]     _spec  the conversion's specification.
 * @param[in,out] _args  the arguments; the conversion's value is taken.
 *
 * %d and %i (signed), %u, %o, %x, %X and %p: the magnitude's digits in its
 * base, after its sign or its 0x, with zeros to the precision. A precision of 0
 * writes no digit for 0; '#' gives %o a leading 0, and %x and %X a 0x for all
 * but 0.
 */
static
void
d_libc_convert_integer(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    va_list*                   _args
)
{
    const char         conv      = _spec->conv;
    const int          length    = _spec->length;
    const int          is_signed = ( (conv == 'd') ||
                                     (conv == 'i') );
    const char*        prefix    = "";
    unsigned long long m         = d_libc_take_integer(_spec,
                                                       _args,
                                                       &prefix);

    const int      decimal = ( (conv == 'u') ||
                               (is_signed) );
    const unsigned base = (decimal)     ? 10u
                        : (conv == 'o') ? 8u
                                        : 16u;
    const char*    set  = (conv == 'X') ? "0123456789ABCDEF"
                                        : "0123456789abcdef";

    if ( (conv == 'p') ||
         ( _spec->alt  &&
           (m != 0u)   &&
           (base == 16u) ) )
    {
        prefix = (conv == 'X') ? "0X" : "0x";
    }

    // the digits, last first, then turned
    char tmp[24];     // filled before it is read
    char digits[24];  // filled before it is read
    int  t = 0;
    int  n = 0;

    while (m != 0u)
    {
        tmp[t++] = set[m % base];
        m       /= base;
    }

    // 0 is the digit 0, unless the precision is 0
    if ( (t == 0) &&
         (_spec->precision != 0) )
    {
        tmp[t++] = '0';
    }

    while (t > 0)
    {
        digits[n++] = tmp[--t];
    }

    int zeros = (_spec->precision > n) ? _spec->precision - n : 0;

    // '#' with %o: the first digit a 0
    if ( _spec->alt     &&
         (conv == 'o')  &&
         (zeros == 0)   &&
         ( (n == 0) ||
           (digits[0] != '0') ) )
    {
        zeros = 1;
    }

    d_libc_emit(_out,
                _spec,
                prefix,
                zeros,
                digits,
                n,
                ( (_spec->zero) &&
                  (_spec->precision < 0) ));

    return;
}

#if D_CFG_WASM_REALS == D_CFG_WASM_REALS_HOST

/**
 * @brief Writes a real conversion through the host.
 *
 * @param[in,out] _out   the output: a stream's buffer, or a caller's.
 * @param[in]     _spec  the conversion's specification.
 * @param[in,out] _args  the arguments; the conversion's value is taken.
 *
 * %f %F %e %E %g %G %a %A, as modules built before had them: the host writes
 * the real, and its sign becomes the prefix, so that a '0' flag's zeros go
 * after it. A text longer than the small buffer is asked for again in one that
 * holds it; with no memory for one, what the small buffer holds is written.
 * With L, the long double is taken whole and written at a double's precision,
 * which is all the host's writer has.
 */
static
void
d_libc_convert_real(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    va_list*                   _args
)
{
    const double v     = (_spec->length == 4) ? (double)va_arg(*_args,
                                                               long double)
                                              : va_arg(*_args,
                                                       double);
    const int    flags = (_spec->plus ? 1 : 0) | (_spec->space ? 2 : 0) |
                         (_spec->alt ? 4 : 0);
    char         small[128];  // filled before it is read
    char*        text  = small;
    int          room  = (int)sizeof(small);
    int          made  = gt_host_format_real(v, _spec->conv, _spec->precision,
                                             flags, small, room);

    if (made >= room)
    {
        char* const big = (char*)malloc((size_t)made + 1u);

        if (big != NULL)
        {
            text = big;
            room = made + 1;
            made = gt_host_format_real(v, _spec->conv, _spec->precision,
                                       flags, big, room);
        }
    }

    made = (made < 0)    ? 0
         : (made >= room) ? room - 1
                          : made;

    const char* prefix = "";
    int         skip   = 0;

    if ( (made > 0) &&
         ( (text[0] == '-')  ||
           (text[0] == '+')  ||
           (text[0] == ' ') ) )
    {
        prefix = (text[0] == '-') ? "-"
               : (text[0] == '+') ? "+"
                                  : " ";
        skip   = 1;
    }

    d_libc_emit(_out,
                _spec,
                prefix,
                0,
                text + skip,
                made - skip,
                ( (_spec->zero) &&
                  (__builtin_isfinite(v)) ));

    if (text != small)
    {
        free(text);
    }

    return;
}

#else

/**
 * @brief The digit of a decimal at a place.
 *
 * @param[in] _a  the decimal.
 * @param[in] _i  the place.
 * @return the digit's character; '0' outside the decimal's digits.
 *
 * The digit at _i of the decimal's, 0 outside them.
 */
static
char
d_libc_digit_at(
    const struct dj_libc_decimal* _a,
    int                           _i
)
{
    return ( (_i >= 0) &&
             (_i < _a->nd) ) ? (char)('0' + _a->d[_i]) : '0';
}

// how a real's digits are laid out: 'f' or 'e', the digits after the point,
// whether the point is written, and the exponent for 'e'
struct dj_libc_shape
{
    char style;
    int  fraction;
    int  point;
    int  exponent;
};

/**
 * @brief Rounds a decimal for %f, %e or %g and says how it is laid out.
 *
 * @param[in,out] _a          the decimal, rounded.
 * @param[in]     _conv       'f', 'e' or 'g'.
 * @param[in]     _precision  the precision.
 * @param[in]     _alt        nonzero for '#'.
 * @return the layout: its style, its fraction's digits, whether it has a point,
 *         and its exponent.
 *
 * Rounds the decimal as %f, %e or %g at _precision asks (half to even, on the
 * double's exact digits), and says how it is laid out. %g takes %e's form when
 * the exponent is below -4 or not below the precision, and drops its trailing
 * zeros without '#'.
 */
static
struct dj_libc_shape
d_libc_shape_real(
    struct dj_libc_decimal* _a,
    char                    _conv,
    int                     _precision,
    int                     _alt
)
{
    struct dj_libc_shape shape = { 'f', _precision, 0, 0 };

    if (_conv == 'f')
    {
        d_libc_decimal_round(_a,
                             _a->dp + _precision);
    }
    else if (_conv == 'e')
    {
        d_libc_decimal_round(_a,
                             _precision + 1);
        shape.style    = 'e';
        shape.exponent = (_a->nd == 0) ? 0 : _a->dp - 1;
    }
    else
    {
        const int p = (_precision == 0) ? 1 : _precision;

        d_libc_decimal_round(_a,
                             p);

        const int x = (_a->nd == 0) ? 0 : _a->dp - 1;

        if ( (p > x) &&
             (x >= -4) )
        {
            const int shown = (_a->nd - _a->dp > 0) ? _a->nd - _a->dp : 0;

            shape.fraction = p - 1 - x;
            shape.fraction = ( (!_alt) &&
                               (shown < shape.fraction) ) ? shown
                                                          : shape.fraction;
        }
        else
        {
            const int shown = (_a->nd > 1) ? _a->nd - 1 : 0;

            shape.style    = 'e';
            shape.exponent = x;
            shape.fraction = ( (!_alt) &&
                               (shown < p - 1) ) ? shown : p - 1;
        }
    }

    shape.point = ( (shape.fraction > 0) ||
                    (_alt) );

    return shape;
}

/**
 * @brief Writes a decimal's text as its layout says.
 *
 * @param[in,out] _out    the output: a stream's buffer, or a caller's.
 * @param[in]     _a      the decimal.
 * @param[in]     _shape  its layout.
 * @param[in]     _upper  nonzero for 'E'.
 *
 * The decimal's text, as the shape lays it out.
 */
static
void
d_libc_put_real(
    struct dj_libc_out*           _out,
    const struct dj_libc_decimal* _a,
    const struct dj_libc_shape*   _shape,
    int                           _upper
)
{
    const int first = (_shape->style == 'f') ? _a->dp : 1;

    if (_shape->style == 'e')
    {
        d_libc_put(_out,
                   d_libc_digit_at(_a,
                                   0));
    }
    else if (_a->dp <= 0)
    {
        d_libc_put(_out,
                   '0');
    }
    else
    {
        for (int i = 0; i < _a->dp; ++i)
        {
            d_libc_put(_out,
                       d_libc_digit_at(_a,
                                       i));
        }
    }

    if (_shape->point)
    {
        d_libc_put(_out,
                   '.');
    }

    for (int i = 0; i < _shape->fraction; ++i)
    {
        d_libc_put(_out,
                   d_libc_digit_at(_a,
                                   first + i));
    }

    if (_shape->style == 'e')
    {
        const int e = (_shape->exponent < 0) ? -_shape->exponent
                                             : _shape->exponent;
        char      digits[12];  // filled before it is read
        int       n = 0;

        d_libc_put(_out,
                   _upper ? 'E' : 'e');
        d_libc_put(_out,
                   (_shape->exponent < 0) ? '-' : '+');

        int rest = e;

        // the exponent's digits, last first, two at the least
        while ( (rest > 0) ||
                (n < 2) )
        {
            digits[n++]  = (char)('0' + rest % 10);
            rest        /= 10;
        }

        while (n > 0)
        {
            d_libc_put(_out,
                       digits[--n]);
        }
    }

    return;
}

/**
 * @brief The length d_libc_put_real will write.
 *
 * @param[in] _a      the decimal.
 * @param[in] _shape  its layout.
 * @return the length in characters.
 *
 * The length d_libc_put_real will write.
 */
static
int
d_libc_real_length(
    const struct dj_libc_decimal* _a,
    const struct dj_libc_shape*   _shape
)
{
    int length = (_shape->style == 'e') ? 1
               : (_a->dp > 0)          ? _a->dp
                                       : 1;

    length += _shape->point ? 1 + _shape->fraction : 0;

    if (_shape->style == 'e')
    {
        int e = (_shape->exponent < 0) ? -_shape->exponent : _shape->exponent;
        int n = 0;

        // the exponent's digits, two at the least
        while ( (e > 0) ||
                (n < 2) )
        {
            ++n;
            e /= 10;
        }

        length += 2 + n;
    }

    return length;
}

// D_LIBC_HEX_MOST
//   constant: the most hexadecimal digits a fraction has: binary128's 112
// bits.
#define D_LIBC_HEX_MOST 28

// a hexadecimal real's parts: its lead digit, the fraction's digits after
// it (13 for a double, 28 for a long double), how many are written, and its
// exponent
struct dj_libc_hex
{
    unsigned      lead;
    unsigned char digit[D_LIBC_HEX_MOST];
    int           width;
    int           shown;
    int           exp;
};

/**
 * @brief Shapes a hexadecimal real's digits to a precision.
 *
 * @param[in,out] _hex        the parts, every digit of the fraction shown.
 * @param[in]     _precision  the digits after the point; negative for every
 *                            digit but the trailing zeros.
 *
 * Without a precision, the fraction's digits less their trailing zeros; with
 * one, rounded half to even, where a carry may make the lead digit 2, as glibc
 * writes it.
 */
static
void
d_libc_hex_shape(
    struct dj_libc_hex* _hex,
    int                 _precision
)
{
    if (_precision < 0)
    {
        while ( (_hex->shown > 0) &&
                (_hex->digit[_hex->shown - 1] == 0u) )
        {
            --_hex->shown;
        }

        return;
    }

    if (_precision >= _hex->width)
    {
        _hex->shown = _precision;

        return;
    }

    // the first digit dropped, and whether any after it is set
    const unsigned first = _hex->digit[_precision];
    int            rest  = 0;

    for (int i = _precision + 1; i < _hex->width; ++i)
    {
        rest = ( (rest) ||
                 (_hex->digit[i] != 0u) );
    }

    const unsigned odd = (_precision == 0) ? (_hex->lead & 1u)
                                           : (_hex->digit[_precision - 1] & 1u);
    const int      up  = ( (first > 8u) ||
                           ( (first == 8u) &&
                             ( (rest) ||
                               (odd != 0u) ) ) );

    // the carry, through the digits kept and into the lead
    int i = _precision - 1;

    while ( (up)      &&
            (i >= 0)  &&
            (_hex->digit[i] == 0xfu) )
    {
        _hex->digit[i] = 0u;
        --i;
    }

    if (up)
    {
        if (i >= 0)
        {
            ++_hex->digit[i];
        }
        else
        {
            ++_hex->lead;
        }
    }

    for (int k = _precision; k < _hex->width; ++k)
    {
        _hex->digit[k] = 0u;
    }

    _hex->shown = _precision;

    return;
}

/**
 * @brief The parts of an %a conversion's text for a double.
 *
 * @param[in] _bits       the double's bits, without a sign.
 * @param[in] _precision  the digits after the point; negative when none is
 *                        given.
 * @return the lead digit, the fraction's digits, how many are written, and
 *         the exponent.
 */
static
struct dj_libc_hex
d_libc_hex_digits(
    uint64_t _bits,
    int      _precision
)
{
    const int          field = (int)((_bits >> 52) & 0x7ffu);
    const uint64_t     frac  = _bits & (((uint64_t)1 << 52) - 1u);
    struct dj_libc_hex hex   = {0};

    hex.lead  = (field == 0) ? 0u : 1u;
    hex.width = 13;
    hex.shown = 13;
    hex.exp   = (field != 0)  ? field - 1023
              : (frac != 0u)  ? -1022
                              : 0;

    for (int i = 0; i < 13; ++i)
    {
        hex.digit[i] = (unsigned char)((frac >> (48 - 4 * i)) & 0xfu);
    }

    d_libc_hex_shape(&hex,
                     _precision);

    return hex;
}

/**
 * @brief The parts of an %La conversion's text for a long double.
 *
 * @param[in] _hi         the high half of its bits, without a sign.
 * @param[in] _lo         the low half.
 * @param[in] _precision  the digits after the point; negative when none is
 *                        given.
 * @return the lead digit, the fraction's digits, how many are written, and
 *         the exponent.
 */
static
struct dj_libc_hex
d_libc_hex_digits_long(
    uint64_t _hi,
    uint64_t _lo,
    int      _precision
)
{
    const int          field = (int)((_hi >> 48) & 0x7fffu);
    const uint64_t     top   = _hi & (((uint64_t)1 << 48) - 1u);
    struct dj_libc_hex hex   = {0};

    hex.lead  = (field == 0) ? 0u : 1u;
    hex.width = 28;
    hex.shown = 28;
    hex.exp   = (field != 0)                       ? field - 16383
              : ( (top != 0u) || (_lo != 0u) )     ? -16382
                                                   : 0;

    // the 48 bits of the high half, then the 64 of the low
    for (int i = 0; i < 12; ++i)
    {
        hex.digit[i] = (unsigned char)((top >> (44 - 4 * i)) & 0xfu);
    }

    for (int i = 0; i < 16; ++i)
    {
        hex.digit[12 + i] = (unsigned char)((_lo >> (60 - 4 * i)) & 0xfu);
    }

    d_libc_hex_shape(&hex,
                     _precision);

    return hex;
}

/**
 * @brief Writes an %a or %A conversion from a real's hexadecimal parts.
 *
 * @param[in,out] _out    the output: a stream's buffer, or a caller's.
 * @param[in]     _spec   the conversion's specification.
 * @param[in]     _hex    the real's parts, shaped to the precision.
 * @param[in]     _sign   its sign, as text.
 * @param[in]     _upper  nonzero for %A.
 *
 * %a and %A, from the parts: "0x1.8p+1", a subnormal double
 * "0x0.0000000000001p-1022", 0 "0x0p+0". The prefix is the sign and 0x, so
 * that a '0' flag's zeros go after it.
 */
static
void
d_libc_put_hex(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    const struct dj_libc_hex*  _hex,
    const char*                _sign,
    int                        _upper
)
{
    const char*    set   = _upper ? "0123456789ABCDEF"
                                  : "0123456789abcdef";
    const unsigned lead  = _hex->lead;
    const int      shown = _hex->shown;
    const int      exp   = _hex->exp;
    const int      point = ( (shown > 0) ||
                             (_spec->alt) );
    const int      e     = (exp < 0) ? -exp : exp;
    char           exponent[12];  // filled before it is read
    char           prefix[4];     // filled before it is read
    int            n     = 0;

    int rest = e;

    // the exponent's digits, last first, one at the least
    while ( (rest > 0) ||
            (n < 1) )
    {
        exponent[n++]  = (char)('0' + rest % 10);
        rest          /= 10;
    }

    // the sign, then 0x
    int k = 0;

    if (*_sign != '\0')
    {
        prefix[k++] = *_sign;
    }

    prefix[k++] = '0';
    prefix[k++] = _upper ? 'X' : 'x';
    prefix[k]   = '\0';

    const int length = (int)strlen(prefix) + 1 + (point ? 1 + shown : 0) +
                       2 + n;
    const int pad    = (_spec->width > length) ? _spec->width - length : 0;

    if ( (!_spec->left) &&
         (!_spec->zero) )
    {
        d_libc_put_n(_out,
                     ' ',
                     pad);
    }

    for (const char* p = prefix; *p != '\0'; ++p)
    {
        d_libc_put(_out,
                   *p);
    }

    if ( (!_spec->left) &&
         _spec->zero )
    {
        d_libc_put_n(_out,
                     '0',
                     pad);
    }

    d_libc_put(_out,
               set[lead & 0xfu]);

    if (point)
    {
        d_libc_put(_out,
                   '.');
    }

    for (int i = 0; i < shown; ++i)
    {
        d_libc_put(_out,
                   (i < _hex->width) ? set[_hex->digit[i]] : '0');
    }

    d_libc_put(_out,
               _upper ? 'P' : 'p');
    d_libc_put(_out,
               (exp < 0) ? '-' : '+');

    while (n > 0)
    {
        d_libc_put(_out,
                   exponent[--n]);
    }

    if (_spec->left)
    {
        d_libc_put_n(_out,
                     ' ',
                     pad);
    }

    return;
}

/**
 * @brief Writes a real's decimal digits as a conversion lays them out.
 *
 * @param[in,out] _out    the output: a stream's buffer, or a caller's.
 * @param[in]     _spec   the conversion's specification.
 * @param[in,out] _a      the magnitude's digits, exact; rounded to the
 *                        conversion's precision.
 * @param[in]     _sign   its sign, as text.
 * @param[in]     _upper  nonzero for %E, %F or %G.
 *
 * %f %e %g, rounded half to even, the sign as the prefix, so that a '0'
 * flag's zeros go after it.
 */
static
void
d_libc_put_decimal(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    struct dj_libc_decimal*    _a,
    const char*                _sign,
    int                        _upper
)
{
    const char                 conv  = _spec->conv;
    const struct dj_libc_shape shape =
        d_libc_shape_real(_a, (char)(_upper ? conv + ('a' - 'A') : conv),
                          (_spec->precision < 0) ? 6 : _spec->precision,
                          _spec->alt);
    const int length = (int)strlen(_sign) + d_libc_real_length(_a,
                                                               &shape);
    const int pad    = (_spec->width > length) ? _spec->width - length : 0;

    if ( (!_spec->left) &&
         (!_spec->zero) )
    {
        d_libc_put_n(_out,
                     ' ',
                     pad);
    }

    for (const char* p = _sign; *p != '\0'; ++p)
    {
        d_libc_put(_out,
                   *p);
    }

    if ( (!_spec->left) &&
         _spec->zero )
    {
        d_libc_put_n(_out,
                     '0',
                     pad);
    }

    d_libc_put_real(_out,
                    _a,
                    &shape,
                    _upper);

    if (_spec->left)
    {
        d_libc_put_n(_out,
                     ' ',
                     pad);
    }

    return;
}

/**
 * @brief Writes a real conversion of a long double, exactly.
 *
 * @param[in,out] _out    the output: a stream's buffer, or a caller's.
 * @param[in]     _spec   the conversion's specification.
 * @param[in]     _value  the long double, binary128.
 *
 * %Lf %Le %Lg %La and their capitals, as the double's, from binary128's bits:
 * every digit the value's own, through a decimal wide enough for the longest.
 */
static
void
d_libc_convert_long(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    long double                _value
)
{
    const char conv      = _spec->conv;
    const int  upper     = ( (conv >= 'A') &&
                             (conv <= 'Z') );
    uint64_t   halves[2] = {0u, 0u};  // the low half first, as wasm32 lays it

    __builtin_memcpy(halves,
                     &_value,
                     sizeof(halves));

    const uint64_t lo   = halves[0];
    const uint64_t hi   = halves[1] & ~((uint64_t)1 << 63);
    const char*    sign = ((halves[1] >> 63) != 0u) ? "-"
                        : _spec->plus               ? "+"
                        : _spec->space              ? " "
                                                    : "";

    if (((hi >> 48) & 0x7fffu) == 0x7fffu)
    {
        const int   nan  = ( ((hi << 16) != 0u) ||
                             (lo != 0u) );
        const char* body = nan ? (upper ? "NAN" : "nan")
                               : (upper ? "INF" : "inf");

        d_libc_emit(_out,
                    _spec,
                    sign,
                    0,
                    body,
                    3,
                    0);

        return;
    }

    if ( (conv == 'a') ||
         (conv == 'A') )
    {
        const struct dj_libc_hex hex = d_libc_hex_digits_long(hi,
                                                              lo,
                                                              _spec->precision);

        d_libc_put_hex(_out,
                       _spec,
                       &hex,
                       sign,
                       upper);

        return;
    }

    // the magnitude's digits, up to binary128's 11,530, on the stack (the kit
    // gives it 1 MiB)
    unsigned char          digits[D_LIBC_DECIMAL_WIDE + D_LIBC_DECIMAL_SPARE];
    struct dj_libc_decimal a = {digits, D_LIBC_DECIMAL_WIDE, 0, 0, 0};

    d_libc_decimal_from_long(&a,
                             hi,
                             lo);
    d_libc_put_decimal(_out,
                       _spec,
                       &a,
                       sign,
                       upper);

    return;
}

/**
 * @brief Writes a real conversion, exactly.
 *
 * @param[in,out] _out   the output: a stream's buffer, or a caller's.
 * @param[in]     _spec  the conversion's specification.
 * @param[in,out] _args  the arguments; the conversion's value is taken.
 *
 * %f %F %e %E %g %G %a %A, exactly: every digit the double's own, at any
 * precision, rounded half to even, as glibc writes them; with L, a long
 * double's, as d_libc_convert_long writes it. Its sign is the prefix, so that
 * a '0' flag's zeros go after it; infinity and NaN are padded with spaces, and
 * a NaN with its sign bit set is written -nan.
 */
static
void
d_libc_convert_real(
    struct dj_libc_out*        _out,
    const struct dj_libc_spec* _spec,
    va_list*                   _args
)
{
    // a long double is taken whole, so that the arguments after it stay in
    // their places
    if (_spec->length == 4)
    {
        d_libc_convert_long(_out,
                            _spec,
                            va_arg(*_args,
                                   long double));

        return;
    }

    const double v     = va_arg(*_args,
                                double);
    const char   conv  = _spec->conv;
    const int    upper = ( (conv >= 'A') &&
                           (conv <= 'Z') );
    uint64_t     bits  = 0u;

    __builtin_memcpy(&bits,
                     &v,
                     sizeof(bits));

    const char* sign = ((bits >> 63) != 0u) ? "-"
                     : _spec->plus          ? "+"
                     : _spec->space         ? " "
                                            : "";

    bits &= ~((uint64_t)1 << 63);

    if (((bits >> 52) & 0x7ffu) == 0x7ffu)
    {
        const char* body = ((bits << 12) != 0u) ? (upper ? "NAN" : "nan")
                                                : (upper ? "INF" : "inf");

        d_libc_emit(_out,
                    _spec,
                    sign,
                    0,
                    body,
                    3,
                    0);

        return;
    }

    if ( (conv == 'a') ||
         (conv == 'A') )
    {
        const struct dj_libc_hex hex = d_libc_hex_digits(bits,
                                                         _spec->precision);

        d_libc_put_hex(_out,
                       _spec,
                       &hex,
                       sign,
                       upper);

        return;
    }

    // the magnitude's digits, laid out as the conversion asks
    unsigned char          digits[D_LIBC_DECIMAL_DIGITS + D_LIBC_DECIMAL_SPARE];
    struct dj_libc_decimal a = {digits, D_LIBC_DECIMAL_DIGITS, 0, 0, 0};
    double                 magnitude = 0.0;

    __builtin_memcpy(&magnitude,
                     &bits,
                     sizeof(magnitude));
    d_libc_decimal_from_double(&a,
                               magnitude);
    d_libc_put_decimal(_out,
                       _spec,
                       &a,
                       sign,
                       upper);

    return;
}

#endif

/**
 * @brief Writes a format, conversion by conversion, to an output.
 *
 * @param[in,out] _out     the output: a stream's buffer, or a caller's.
 * @param[in]     _format  the format.
 * @param[in]     _args    its arguments.
 *
 * The format, conversion by conversion, into _out.
 */
static
void
d_libc_format(
    struct dj_libc_out* _out,
    const char*         _format,
    va_list             _args
)
{
    va_list args;

    va_copy(args,
            _args);

    for (const char* f = _format; *f != '\0'; ++f)
    {
        if (*f != '%')
        {
            d_libc_put(_out,
                       *f);

            continue;
        }

        struct dj_libc_spec spec = { 0, 0, 0, 0, 0, 0, -1, 0, '\0' };

        f = d_libc_read_spec(f + 1,
                             &spec,
                             &args);

        if (spec.conv == '\0')
        {
            break;
        }

        switch (spec.conv)
        {
            case '%':
                d_libc_put(_out,
                           '%');
                break;

            case 'c':
            {
                const char c = (char)va_arg(args,
                                            int);

                d_libc_emit(_out,
                            &spec,
                            "",
                            0,
                            &c,
                            1,
                            0);
                break;
            }

            case 's':
                d_libc_convert_text(_out,
                                    &spec,
                                    &args);
                break;

            case 'd':
            case 'i':
            case 'u':
            case 'o':
            case 'x':
            case 'X':
            case 'p':
                d_libc_convert_integer(_out,
                                       &spec,
                                       &args);
                break;

            case 'f':
            case 'F':
            case 'e':
            case 'E':
            case 'g':
            case 'G':
            case 'a':
            case 'A':
                d_libc_convert_real(_out,
                                    &spec,
                                    &args);
                break;

            default:
                // an unknown conversion is written as it stands
                d_libc_put(_out,
                           '%');
                d_libc_put(_out,
                           spec.conv);
                break;
        }
    }

    va_end(args);

    return;
}


//==============================================================================
// 3.  INTO A STRING, AND TO A STREAM
//==============================================================================

/*
vsnprintf
  As C's vsnprintf.
*/
int
vsnprintf(
    char*       _buffer,
    size_t      _capacity,
    const char* _format,
    va_list     _args
)
{
    struct dj_libc_out out = { _buffer, _capacity, 0u, NULL, 0u, 0 };

    d_libc_format(&out,
                  _format,
                  _args);

    if (_capacity > 0u)
    {
        _buffer[(out.length < _capacity) ? out.length : _capacity - 1u] =
            '\0';
    }

    return (int)out.length;
}

/*
vsprintf
  As vsnprintf, with room assumed: C's own, for the code that calls it
*/
int
vsprintf(
    char*       _buffer,
    const char* _format,
    va_list     _args
)
{
    return vsnprintf(_buffer,
                     (size_t)INT_MAX,
                     _format,
                     _args);
}

/*
sprintf
  As C's sprintf.
*/
int
sprintf(
    char*       _buffer,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int n = vsnprintf(_buffer,
                            (size_t)INT_MAX,
                            _format,
                            args);

    va_end(args);

    return n;
}

/*
snprintf
  As C's snprintf.
*/
int
snprintf(
    char*       _buffer,
    size_t      _capacity,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int n = vsnprintf(_buffer,
                            _capacity,
                            _format,
                            args);

    va_end(args);

    return n;
}

/*
vfprintf
  As C's vfprintf.
*/
int
vfprintf(
    FILE*       _stream,
    const char* _format,
    va_list     _args
)
{
    char               chunk[256];  // filled before it is read
    struct dj_libc_out out = { chunk, sizeof(chunk), 0u, _stream, 0u, 0 };

    if (_stream == NULL)
    {
        errno = EBADF;

        return EOF;
    }

    d_libc_format(&out,
                  _format,
                  _args);
    d_libc_drain(&out);

    return out.failed ? EOF : (int)out.length;
}

/*
fprintf
  As C's fprintf.
*/
int
fprintf(
    FILE*       _stream,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int n = vfprintf(_stream,
                           _format,
                           args);

    va_end(args);

    return n;
}

/*
vprintf
  As C's vprintf.
*/
int
vprintf(
    const char* _format,
    va_list     _args
)
{
    return vfprintf(stdout,
                    _format,
                    _args);
}

/*
printf
  As C's printf.
*/
int
printf(
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int n = vfprintf(stdout,
                           _format,
                           args);

    va_end(args);

    return n;
}

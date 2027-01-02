/*******************************************************************************
* djinterp [core]                                                          dio.c
*
* Definitions for the declarations in `dio.h`.
*   The printf and gets wrappers defer to the C library, choosing the Annex K
* or MSVC secure variant where D_ENV_C_HAS_SCANF_S is set (gets_s where the
* library has it, which MinGW's msvcrt does not) and a standard fallback
* elsewhere. The checked scanf family is the framework's own and the
* same everywhere: its engine, first below, hands each directive of a format
* to the plain library function and holds %c, %s and %[ to their buffer
* sizes (decision 38 of the register, 2026.10.04).
*   The fault hook is kept here, beneath c/filesys, so that both its file
* operations and the stream calls below reach the one hook: the thread's own
* where the compiler has thread-local storage, else the process's. The
* stream calls ask it first, and a read or a write it makes short reads or
* writes the part it allows.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/dio.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.19
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../inc/djinterp/c/dio.h"  // corresponding header
// std
#include <ctype.h>   // isdigit, isspace
#include <errno.h>   // errno
#include <limits.h>  // INT_MAX
#include <stdarg.h>  // va_list, va_start, va_copy
#include <stddef.h>  // ptrdiff_t, size_t, wchar_t
#include <stdio.h>   // vsscanf, vfscanf, fgets, ...
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memset, strchr
#include <wchar.h>   // mbrtowc, mbstate_t
// djinterp
#include "../../../inc/djinterp/env/c/env_errno.h"  // ENOSPC
#include "../../../inc/djinterp/env/c/env_vendor_attributes.h"  // D_THREAD_LOCAL
// re_std
#include "../../../inc/re_std/c/cstdint/dstdint.h"  // intmax_t, uintmax_t


// D_INTERNAL_DIO_HAS_GETS_S
//   constant: 1 where the C library has gets_s: Annex K's, Microsoft's own
// runtime, and MinGW's when it links the Universal CRT. MinGW's msvcrt has
// scanf_s and vsprintf_s but no gets_s, so D_ENV_C_HAS_SCANF_S alone does not
// say.
#if ( (D_ENV_C_HAS_SCANF_S)            &&                                      \
      ( defined(__STDC_LIB_EXT1__)  ||                                         \
        defined(_MSC_VER)           ||                                         \
        defined(_UCRT) ) )
    #define D_INTERNAL_DIO_HAS_GETS_S 1
#else
    #define D_INTERNAL_DIO_HAS_GETS_S 0
#endif

// the checked scanf family's engine
//   The framework's own reading of the C11 Annex K convention (K.3.5.3) for
// d_sscanf_s, d_vsscanf_s and d_fscanf_s, the same on every platform, MSVC's
// included. The format is split into its directives and each one goes, alone
// and followed by a %n, to the C library's plain vsscanf or vfscanf: the
// conversions keep the library's own syntax and locale, while the engine
// walks the arguments, holds %c, %s and %[ to their buffer sizes, and counts
// what each directive consumed.

// dj_dio_scan_step
//   enum: what one directive came to.
enum dj_dio_scan_step
{
    D_DIO_SCAN_OK,        // matched; the next directive follows
    D_DIO_SCAN_INPUT,     // input failure: end of input, or an encoding error
    D_DIO_SCAN_MATCH,     // matching failure, a too-small buffer included
    D_DIO_SCAN_VIOLATION  // runtime-constraint violation: the call returns EOF
};

// dj_dio_scan_length
//   enum: a conversion specification's length modifier.
enum dj_dio_scan_length
{
    D_DIO_SCAN_LEN_NONE,
    D_DIO_SCAN_LEN_HH,
    D_DIO_SCAN_LEN_H,
    D_DIO_SCAN_LEN_L,
    D_DIO_SCAN_LEN_LL,
    D_DIO_SCAN_LEN_J,
    D_DIO_SCAN_LEN_Z,
    D_DIO_SCAN_LEN_T,
    D_DIO_SCAN_LEN_BIG_L  // L: long double
};

// dj_dio_scan_source
//   struct: what one call reads, a string or a stream, and how many characters
// the call has consumed from it so far, which is what %n stores.
struct dj_dio_scan_source
{
    const char* text;      // the string, or NULL for a stream
    size_t      pos;       // the string's first unread character
    FILE*       stream;    // the stream, or NULL for a string
    size_t      consumed;  // characters this call has consumed
};

// dj_dio_scan_spec
//   struct: one parsed conversion specification.
struct dj_dio_scan_spec
{
    int                     suppress;  // '*' was given
    size_t                  width;     // the field width, 0 if none was given
    enum dj_dio_scan_length length;    // the length modifier
    const char*             mod;       // the modifier's text in the format
    size_t                  mod_n;     // its length: 0, 1 or 2
    char                    conv;      // the conversion character
    const char*             set;       // for '[', the scanset after the '['
    size_t                  set_n;     // its length, through the closing ']'
};

// dj_dio_scan_fmt
//   struct: a one-directive format, in a local buffer where it fits and on
// the heap where a long scanset or literal does not.
struct dj_dio_scan_fmt
{
    char  local[96];
    char* heap;
};

/**
 * @brief Calls the C library's vfscanf or vsscanf on one directive.
 *
 * @param[in] _src     the source: its stream, or its string from the first
 *                     unread character.
 * @param[in] _format  one directive followed by a %n.
 * @param[in] ...      the directive's target, if it has one, then the %n's
 *                     int*.
 * @return the library's return value: the items it assigned, or EOF.
 *
 * The one place the C library is called. Passing the target through a variadic
 * call takes it to the library's own va_arg with its own type.
 */
static
int
d_internal_scan_call(
    const struct dj_dio_scan_source* _src,
    const char*                      _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int result = (_src->stream)
                     ? vfscanf(_src->stream,
                               _format,
                               args)
                     : vsscanf(_src->text + _src->pos,
                               _format,
                               args);

    va_end(args);

    return result;
}

/**
 * @brief Turns a library call's result into a step, moving the source past what
 *        a matched directive consumed.
 *
 * @param[in,out] _src       the source; its position and its count advance when
 *                           the directive matched.
 * @param[in]     _returned  the library call's return value.
 * @param[in]     _count     what the directive's %n stored, or -1 where it did
 *                           not run.
 * @return D_DIO_SCAN_OK when the directive matched; D_DIO_SCAN_INPUT when the
 *         input ran out; D_DIO_SCAN_MATCH otherwise.
 *
 * %n runs only once everything before it in the directive has matched, so a
 * count still at -1 means it did not; the library's EOF then says whether input
 * ran out or failed to match.
 */
static
enum dj_dio_scan_step
d_internal_scan_result(
    struct dj_dio_scan_source* _src,
    int                        _returned,
    int                        _count
)
{
    // %n ran: the directive matched
    if (_count >= 0)
    {
        if (!_src->stream)
        {
            _src->pos += (size_t)_count;
        }

        _src->consumed += (size_t)_count;

        return D_DIO_SCAN_OK;
    }

    return (_returned == EOF) ? D_DIO_SCAN_INPUT
                              : D_DIO_SCAN_MATCH;
}

/**
 * @brief Returns the source's next character without consuming it.
 *
 * @param[in] _src  the source.
 * @return the next character as an unsigned char's value, or EOF at the end of
 *         input.
 *
 * A stream takes the character back with ungetc, which C guarantees for one
 * character.
 */
static
int
d_internal_scan_peek(
    const struct dj_dio_scan_source* _src
)
{
    if (!_src->stream)
    {
        const unsigned char c = (unsigned char)_src->text[_src->pos];

        return (c == '\0') ? EOF : (int)c;
    }

    const int c = getc(_src->stream);

    // a peek: the stream gets the character back
    if (c != EOF)
    {
        (void)ungetc(c,
                     _src->stream);
    }

    return c;
}

/**
 * @brief Reads a conversion specification's length modifier.
 *
 * @param[in]  _at    where the modifier would start.
 * @param[out] _spec  receives the modifier, its text and its length.
 * @return what follows the modifier, or `_at` itself where there is none.
 */
static
const char*
d_internal_scan_parse_length(
    const char*              _at,
    struct dj_dio_scan_spec* _spec
)
{
    const char* p = _at;

    _spec->mod    = p;
    _spec->length = D_DIO_SCAN_LEN_NONE;

    switch (*p)
    {
        case 'h':
            _spec->length = (p[1] == 'h') ? D_DIO_SCAN_LEN_HH
                                          : D_DIO_SCAN_LEN_H;
            break;
        case 'l':
            _spec->length = (p[1] == 'l') ? D_DIO_SCAN_LEN_LL
                                          : D_DIO_SCAN_LEN_L;
            break;
        case 'j':
            _spec->length = D_DIO_SCAN_LEN_J;
            break;
        case 'z':
            _spec->length = D_DIO_SCAN_LEN_Z;
            break;
        case 't':
            _spec->length = D_DIO_SCAN_LEN_T;
            break;
        case 'L':
            _spec->length = D_DIO_SCAN_LEN_BIG_L;
            break;
        default:
            break;
    }

    _spec->mod_n = ( (_spec->length == D_DIO_SCAN_LEN_HH) ||
                     (_spec->length == D_DIO_SCAN_LEN_LL) )
                 ? 2
                 : (_spec->length == D_DIO_SCAN_LEN_NONE) ? 0 : 1;

    return p + _spec->mod_n;
}

/**
 * @brief Says whether a conversion accepts a length modifier.
 *
 * @param[in] _conv    the conversion character.
 * @param[in] _length  the length modifier.
 * @return nonzero when C11 defines the pair; 0 otherwise.
 *
 * C11 7.21.6.2p11: the integer modifiers go with d, i, o, u, x, X and n; l also
 * with the floating conversions and with c, s and [; L only with the floating
 * ones; p and % take none.
 */
static
int
d_internal_scan_takes_length(
    char                    _conv,
    enum dj_dio_scan_length _length
)
{
    const int integer  = (strchr("diouxXn",
                                 _conv) != NULL);
    const int floating = (strchr("aAeEfFgG",
                                 _conv) != NULL);

    switch (_length)
    {
        case D_DIO_SCAN_LEN_NONE:
            return 1;
        case D_DIO_SCAN_LEN_L:
            return ( (integer)   ||
                     (floating)  ||
                     (strchr("cs[",
                             _conv) != NULL) );
        case D_DIO_SCAN_LEN_BIG_L:
            return floating;
        default:
            return integer;
    }
}

/**
 * @brief Reads a conversion character, and its scanset after `'['`.
 *
 * @param[in]     _at    where the conversion character should be.
 * @param[in,out] _spec  holds what came before it; receives the conversion and
 *                       any scanset.
 * @return what follows the specification, or `NULL` for one the standard leaves
 *         undefined.
 *
 * A ']' right after the '[' or '[^' is a member of the set, not its end.
 */
static
const char*
d_internal_scan_parse_conversion(
    const char*              _at,
    struct dj_dio_scan_spec* _spec
)
{
    const char* p = _at;

    // no conversion character, or one the standard does not define
    if ( (*p == '\0') ||
         (strchr("diouxXaAeEfFgGcsp[n%",
                 *p) == NULL) )
    {
        return NULL;
    }

    _spec->conv = *p++;

    // '*' or a width, which neither %% nor %n takes
    const int decorated = ( (_spec->suppress) ||
                            (_spec->width) );

    // %% is exactly two characters; %n takes neither '*' nor a width
    if ( ( (_spec->conv == '%') &&
           ( (decorated) ||
             (_spec->mod_n) ) )  ||
         ( (_spec->conv == 'n') &&
           (decorated) )         ||
         (!d_internal_scan_takes_length(_spec->conv,
                                        _spec->length)) )
    {
        return NULL;
    }

    // the scanset runs to the first ']' after its first member
    if (_spec->conv == '[')
    {
        const char* end = p;

        if (*end == '^')
        {
            end++;
        }

        if (*end == ']')
        {
            end++;
        }

        end = strchr(end,
                     ']');

        // an unclosed scanset
        if (!end)
        {
            return NULL;
        }

        _spec->set   = p;
        _spec->set_n = (size_t)(end - p) + 1;
        p            = end + 1;
    }

    return p;
}

/**
 * @brief Parses the conversion specification whose `'%'` is at `_at`.
 *
 * @param[in]  _at    the specification's `'%'`.
 * @param[out] _spec  receives the specification.
 * @return what follows the specification, or `NULL` where the standard leaves
 *         it undefined or the engine does not take it: a width of 0 or past
 *         INT_MAX, or a case d_internal_scan_parse_conversion refuses.
 */
static
const char*
d_internal_scan_parse(
    const char*              _at,
    struct dj_dio_scan_spec* _spec
)
{
    const char* p = _at + 1;

    memset(_spec,
           0,
           sizeof(*_spec));

    // '*': assignment suppression
    if (*p == '*')
    {
        _spec->suppress = 1;
        p++;
    }

    // the field width: a nonzero decimal integer
    while (isdigit((unsigned char)*p))
    {
        // a digit more would pass INT_MAX
        if (_spec->width > ((size_t)INT_MAX - 9) / 10)
        {
            return NULL;
        }

        _spec->width = (_spec->width * 10) + (size_t)(*p - '0');
        p++;
    }

    // "%0d": the width was all zeros
    if ( (p > _at + 1 + (size_t)_spec->suppress) &&
         (_spec->width == 0) )
    {
        return NULL;
    }

    p = d_internal_scan_parse_length(p,
                                     _spec);

    return d_internal_scan_parse_conversion(p,
                                            _spec);
}

/**
 * @brief Gives a buffer for a one-directive format.
 *
 * @param[out] _out  the format's storage; its heap pointer is set, `NULL` where
 *                   the local buffer serves.
 * @param[in]  _n    the bytes the format needs, its terminator included.
 * @return `_out`'s local buffer where `_n` bytes fit, else a heap buffer that
 *         d_internal_scan_fmt_free releases; `NULL` when the heap refused it.
 */
static
char*
d_internal_scan_fmt_buffer(
    struct dj_dio_scan_fmt* _out,
    size_t                  _n
)
{
    _out->heap = NULL;

    if (_n <= sizeof(_out->local))
    {
        return _out->local;
    }

    _out->heap = (char*)malloc(_n);

    return _out->heap;
}

/**
 * @brief Releases the heap buffer d_internal_scan_fmt_buffer took, if it
 *        took one.
 *
 * @param[in,out] _out  the format's storage; its heap pointer is left `NULL`.
 */
static
void
d_internal_scan_fmt_free(
    struct dj_dio_scan_fmt* _out
)
{
    free(_out->heap);
    _out->heap = NULL;

    return;
}

/**
 * @brief Writes the one-directive format for a specification.
 *
 * @param[out] _out       the format's storage, which the caller releases with
 *                        d_internal_scan_fmt_free.
 * @param[in]  _spec      the specification.
 * @param[in]  _suppress  nonzero to write `'*'`.
 * @param[in]  _width     the width to write, 0 for none.
 * @return the format, or `NULL` when a long scanset needed the heap and the
 *         heap refused it.
 *
 * The format is '%', then '*' when `_suppress`, the width when it is not 0, the
 * length modifier, the conversion and its scanset, then "%n". The width is
 * written in decimal by hand: it is at most INT_MAX, and the engine stays clear
 * of the printf family it sits beside.
 */
static
const char*
d_internal_scan_format(
    struct dj_dio_scan_fmt*        _out,
    const struct dj_dio_scan_spec* _spec,
    int                            _suppress,
    size_t                         _width
)
{
    char   digits[24] = {0};
    size_t n_digits   = 0;

    // the width's digits, last first
    for (size_t w = _width; w != 0; w /= 10)
    {
        digits[n_digits++] = (char)('0' + (int)(w % 10));
    }

    char* f = d_internal_scan_fmt_buffer(_out,
                                         1 + 1 + n_digits + _spec->mod_n + 1 +
                                         _spec->set_n + 2 + 1);

    // the heap refused a long scanset
    if (!f)
    {
        return NULL;
    }

    char* p = f;

    *p++ = '%';

    if (_suppress)
    {
        *p++ = '*';
    }

    while (n_digits != 0)
    {
        *p++ = digits[--n_digits];
    }

    memcpy(p,
           _spec->mod,
           _spec->mod_n);
    p += _spec->mod_n;
    *p++ = _spec->conv;
    memcpy(p,
           _spec->set ? _spec->set : "",
           _spec->set_n);
    p += _spec->set_n;
    memcpy(p,
           "%n",
           3);

    return f;
}

/**
 * @brief Runs a directive that stores nothing but its %n.
 *
 * @param[in,out] _src     the source, moved past what the directive consumed.
 * @param[in]     _format  the directive, followed by a %n.
 * @return the step the directive came to.
 *
 * Such a directive is white space, a literal, %%, or a suppressed conversion.
 */
static
enum dj_dio_scan_step
d_internal_scan_run(
    struct dj_dio_scan_source* _src,
    const char*                _format
)
{
    int count = -1;

    const int returned = d_internal_scan_call(_src,
                                              _format,
                                              &count);

    return d_internal_scan_result(_src,
                                  returned,
                                  count);
}

// D_INTERNAL_DIO_SCAN_TARGET
//   macro: inside d_internal_scan_value, takes the next argument as a
// pointer to `type`, refuses a null one, and runs the directive into it. A
// function per target type would be twenty copies of these lines; the type
// has to reach va_arg and the library call as itself, so a macro it is, and
// it ends with the function.
#define D_INTERNAL_DIO_SCAN_TARGET(type)                                       \
    {                                                                          \
        type* target = va_arg(*_args,                                          \
                              type*);                                          \
                                                                               \
        if (!target)                                                           \
        {                                                                      \
            return D_DIO_SCAN_VIOLATION;                                       \
        }                                                                      \
                                                                               \
        int       count    = -1;                                               \
        const int returned = d_internal_scan_call(_src,                        \
                                                  _format,                     \
                                                  target,                      \
                                                  &count);                     \
                                                                               \
        return d_internal_scan_result(_src,                                    \
                                      returned,                                \
                                      count);                                  \
    }

/**
 * @brief Runs a numeric or %p conversion into the next argument.
 *
 * @param[in,out] _src     the source, moved past the field.
 * @param[in]     _spec    the conversion's specification.
 * @param[in]     _format  its one-directive format.
 * @param[in,out] _args    the arguments; the next is taken as the target.
 * @return the step the conversion came to; D_DIO_SCAN_VIOLATION for a null
 *         target.
 *
 * The target is taken with the type its conversion and length modifier name
 * (C11 7.21.6.2p11-12). C has no name for the signed type of size_t or the
 * unsigned type of ptrdiff_t; ptrdiff_t and size_t stand in for them, as each
 * is the other's counterpart on every ABI the framework targets.
 */
static
enum dj_dio_scan_step
d_internal_scan_value(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    const char*                    _format,
    va_list*                       _args
)
{
    // signed integers
    if ( (_spec->conv == 'd') ||
         (_spec->conv == 'i') )
    {
        switch (_spec->length)
        {
            case D_DIO_SCAN_LEN_HH: D_INTERNAL_DIO_SCAN_TARGET(signed char)
            case D_DIO_SCAN_LEN_H:  D_INTERNAL_DIO_SCAN_TARGET(short)
            case D_DIO_SCAN_LEN_L:  D_INTERNAL_DIO_SCAN_TARGET(long)
            case D_DIO_SCAN_LEN_LL: D_INTERNAL_DIO_SCAN_TARGET(long long)
            case D_DIO_SCAN_LEN_J:  D_INTERNAL_DIO_SCAN_TARGET(intmax_t)
            case D_DIO_SCAN_LEN_Z:  D_INTERNAL_DIO_SCAN_TARGET(ptrdiff_t)
            case D_DIO_SCAN_LEN_T:  D_INTERNAL_DIO_SCAN_TARGET(ptrdiff_t)
            default:                D_INTERNAL_DIO_SCAN_TARGET(int)
        }
    }

    // unsigned integers
    if (strchr("ouxX",
               _spec->conv) != NULL)
    {
        switch (_spec->length)
        {
            case D_DIO_SCAN_LEN_HH: D_INTERNAL_DIO_SCAN_TARGET(unsigned char)
            case D_DIO_SCAN_LEN_H:  D_INTERNAL_DIO_SCAN_TARGET(unsigned short)
            case D_DIO_SCAN_LEN_L:  D_INTERNAL_DIO_SCAN_TARGET(unsigned long)
            case D_DIO_SCAN_LEN_LL:
                D_INTERNAL_DIO_SCAN_TARGET(unsigned long long)
            case D_DIO_SCAN_LEN_J:  D_INTERNAL_DIO_SCAN_TARGET(uintmax_t)
            case D_DIO_SCAN_LEN_Z:  D_INTERNAL_DIO_SCAN_TARGET(size_t)
            case D_DIO_SCAN_LEN_T:  D_INTERNAL_DIO_SCAN_TARGET(size_t)
            default:                D_INTERNAL_DIO_SCAN_TARGET(unsigned int)
        }
    }

    // pointers
    if (_spec->conv == 'p')
    {
        D_INTERNAL_DIO_SCAN_TARGET(void*)
    }

    // floating: a, A, e, E, f, F, g, G
    switch (_spec->length)
    {
        case D_DIO_SCAN_LEN_L:     D_INTERNAL_DIO_SCAN_TARGET(double)
        case D_DIO_SCAN_LEN_BIG_L: D_INTERNAL_DIO_SCAN_TARGET(long double)
        default:                   D_INTERNAL_DIO_SCAN_TARGET(float)
    }
}

#undef D_INTERNAL_DIO_SCAN_TARGET

// D_INTERNAL_DIO_SCAN_COUNT
//   macro: inside d_internal_scan_count, stores the characters consumed so far
// through the next argument, a pointer to `type`; the same reason as
// D_INTERNAL_DIO_SCAN_TARGET, and it ends with the function too.
#define D_INTERNAL_DIO_SCAN_COUNT(type)                                        \
    {                                                                          \
        type* target = va_arg(*_args,                                          \
                              type*);                                          \
                                                                               \
        if (!target)                                                           \
        {                                                                      \
            return D_DIO_SCAN_VIOLATION;                                       \
        }                                                                      \
                                                                               \
        *target = (type)_src->consumed;                                        \
                                                                               \
        return D_DIO_SCAN_OK;                                                  \
    }

/**
 * @brief Runs a %n: stores the characters this call has consumed.
 *
 * @param[in]     _src   the source, whose count is stored.
 * @param[in]     _spec  the %n's specification, whose length modifier names the
 *                       target's type.
 * @param[in,out] _args  the arguments; the next is taken as the target.
 * @return D_DIO_SCAN_OK; D_DIO_SCAN_VIOLATION for a null target.
 *
 * It reads no input and assigns no item.
 */
static
enum dj_dio_scan_step
d_internal_scan_count(
    const struct dj_dio_scan_source* _src,
    const struct dj_dio_scan_spec*   _spec,
    va_list*                         _args
)
{
    switch (_spec->length)
    {
        case D_DIO_SCAN_LEN_HH: D_INTERNAL_DIO_SCAN_COUNT(signed char)
        case D_DIO_SCAN_LEN_H:  D_INTERNAL_DIO_SCAN_COUNT(short)
        case D_DIO_SCAN_LEN_L:  D_INTERNAL_DIO_SCAN_COUNT(long)
        case D_DIO_SCAN_LEN_LL: D_INTERNAL_DIO_SCAN_COUNT(long long)
        case D_DIO_SCAN_LEN_J:  D_INTERNAL_DIO_SCAN_COUNT(intmax_t)
        case D_DIO_SCAN_LEN_Z:  D_INTERNAL_DIO_SCAN_COUNT(ptrdiff_t)
        case D_DIO_SCAN_LEN_T:  D_INTERNAL_DIO_SCAN_COUNT(ptrdiff_t)
        default:                D_INTERNAL_DIO_SCAN_COUNT(int)
    }
}

#undef D_INTERNAL_DIO_SCAN_COUNT

/**
 * @brief Counts the wide characters some bytes convert to.
 *
 * @param[in] _text  the bytes.
 * @param[in] _n     how many there are.
 * @return the count, or (size_t)-1 when the bytes do not convert.
 *
 * The count is the library's own conversion's, by mbrtowc. (size_t)-1 cannot
 * come of a field the library has just converted.
 */
static
size_t
d_internal_scan_wide_count(
    const char* _text,
    size_t      _n
)
{
    mbstate_t state = {0};
    size_t    chars = 0;

    for (size_t i = 0; i < _n; chars++)
    {
        const size_t step = mbrtowc(NULL,
                                    _text + i,
                                    _n - i,
                                    &state);

        // not a whole, valid character
        if ( (step == (size_t)-1) ||
             (step == (size_t)-2) )
        {
            return (size_t)-1;
        }

        i += (step == 0) ? 1 : step;
    }

    return chars;
}

/**
 * @brief Consumes white space up to the next other character or the end of
 *        input.
 *
 * @param[in,out] _src  the source, moved past the white space.
 *
 * A white-space directive cannot fail (C11 7.21.6.2p5): where the library
 * reports the end of input instead of running the %n, nothing was there to
 * consume, and whatever comes next meets the end itself.
 */
static
void
d_internal_scan_skip_space(
    struct dj_dio_scan_source* _src
)
{
    (void)d_internal_scan_run(_src,
                              " %n");

    return;
}

/**
 * @brief Says whether the next character belongs to a scanset.
 *
 * @param[in,out] _src   the source; on a stream, a matching character is
 *                       consumed.
 * @param[in]     _spec  the %[ specification.
 * @return 1 when it belongs; 0 when it does not, or when the heap refused a
 *         long scanset; EOF at the end of input.
 *
 * The library is asked, with a suppressed one-character %[, so its ranges and
 * locale decide. On a string nothing is consumed; on a stream a matching
 * character is, which only ever happens on the way to a matching failure.
 */
static
int
d_internal_scan_in_set(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec
)
{
    struct dj_dio_scan_fmt fmt    = { {0}, NULL };
    const char*            format = d_internal_scan_format(&fmt,
                                                           _spec,
                                                           1,
                                                           1);

    // only a scanset longer than the local buffer, with the heap refusing
    if (!format)
    {
        return 0;
    }

    int       count    = -1;
    const int returned = d_internal_scan_call(_src,
                                              format,
                                              &count);

    d_internal_scan_fmt_free(&fmt);

    // on a stream the character is gone; account for it
    if ( (count > 0) &&
         (_src->stream) )
    {
        _src->consumed += (size_t)count;
    }

    if (count > 0)
    {
        return 1;
    }

    return (returned == EOF) ? EOF : 0;
}

/**
 * @brief Runs a %c, %s or %[ directive into a buffer.
 *
 * @param[in,out] _src     the source, moved past the field.
 * @param[in]     _spec    the specification; its length modifier says whether
 *                         the buffer holds char or wchar_t.
 * @param[out]    _target  the buffer.
 * @param[in]     _width   the width to read with, 0 for none.
 * @return the step the directive came to; D_DIO_SCAN_VIOLATION when the heap
 *         refused a long scanset.
 */
static
enum dj_dio_scan_step
d_internal_scan_target_text(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    void*                          _target,
    size_t                         _width
)
{
    struct dj_dio_scan_fmt fmt    = { {0}, NULL };
    const char*            format = d_internal_scan_format(&fmt,
                                                           _spec,
                                                           0,
                                                           _width);

    // the heap refused a long scanset
    if (!format)
    {
        return D_DIO_SCAN_VIOLATION;
    }

    int       count    = -1;
    const int returned = (_spec->length == D_DIO_SCAN_LEN_L)
                       ? d_internal_scan_call(_src,
                                              format,
                                              (wchar_t*)_target,
                                              &count)
                       : d_internal_scan_call(_src,
                                              format,
                                              (char*)_target,
                                              &count);

    d_internal_scan_fmt_free(&fmt);

    return d_internal_scan_result(_src,
                                  returned,
                                  count);
}

/**
 * @brief Answers for a %c, %s or %[ whose buffer cannot hold its field.
 *
 * @param[in]  _src     the source.
 * @param[in]  _spec    the specification.
 * @param[out] _target  the buffer, left holding the empty string where it has
 *                      room for one and the conversion is a string's.
 * @param[in]  _size    the buffer's size in elements.
 * @return D_DIO_SCAN_INPUT when the input has run out; D_DIO_SCAN_MATCH
 *         otherwise.
 *
 * The answer is the one a buffer of any size would have met. A string's buffer
 * is left holding the empty string where it has room for one, so it is never
 * left unterminated.
 */
static
enum dj_dio_scan_step
d_internal_scan_too_small(
    const struct dj_dio_scan_source* _src,
    const struct dj_dio_scan_spec*   _spec,
    void*                            _target,
    size_t                           _size
)
{
    // a string conversion: terminate what is there
    if ( (_spec->conv != 'c') &&
         (_size != 0) )
    {
        if (_spec->length == D_DIO_SCAN_LEN_L)
        {
            ((wchar_t*)_target)[0] = L'\0';
        }
        else
        {
            ((char*)_target)[0] = '\0';
        }
    }

    return (d_internal_scan_peek(_src) == EOF) ? D_DIO_SCAN_INPUT
                                          : D_DIO_SCAN_MATCH;
}

/**
 * @brief Says whether the library counts a %lc's width in characters.
 *
 * @param[in] _field  a field that converts, in a string, with a character of
 *                    more than one byte in it.
 * @param[in] _bytes  the bytes it has.
 * @return 1 where the width counts characters, as glibc's does; 0 where it
 *         counts bytes, as musl's does.
 *
 * The library is asked with that very character: a %1lc takes the whole of it
 * where the width counts characters, and cannot where it counts bytes.
 */
static
int
d_internal_scan_width_is_chars(
    const char* _field,
    size_t      _bytes
)
{
    struct dj_dio_scan_source source = { _field, 0, NULL, 0 };
    mbstate_t                 state  = {0};
    size_t                    step   = 1;

    // on to the first character of more than one byte
    while (source.pos < _bytes)
    {
        step = mbrtowc(NULL,
                       _field + source.pos,
                       _bytes - source.pos,
                       &state);

        // this is the one, or the field does not convert after all
        if (step > 1)
        {
            break;
        }

        source.pos++;
    }

    int count = -1;

    (void)d_internal_scan_call(&source,
                               "%*1lc%n",
                               &count);

    return ( (count > 0) &&
             ((size_t)count == step) );
}

/**
 * @brief Says whether a %c or %lc that the library took met the end of input
 *        before its width.
 *
 * @param[in] _src    the source; a stream has been read past the field.
 * @param[in] _spec   the specification.
 * @param[in] _field  the field's first byte in a string, or NULL for a stream.
 * @param[in] _bytes  the bytes the field had.
 * @return 1 when the field is short of its width, 0 when it has all of it.
 *
 * %c takes exactly its width (C11 7.21.6.2p12), but glibc's stops short at the
 * end of input and reports success. A character has a byte at least, so fewer
 * bytes than the width are too few whatever the width counts, and a narrow
 * one's are its characters. A wide one with more can still be short of
 * characters. On a stream the end-of-file indicator tells: only a field that
 * lacks some reads on to the end. In a string the field has to end where the
 * text does, and its characters are counted, unless the library counts the
 * width in bytes, when the field has all of it.
 */
static
int
d_internal_scan_is_short(
    const struct dj_dio_scan_source* _src,
    const struct dj_dio_scan_spec*   _spec,
    const char*                      _field,
    size_t                           _bytes
)
{
    const size_t width = (_spec->width) ? _spec->width : 1;

    // fewer bytes than characters asked for
    if (_bytes < width)
    {
        return 1;
    }

    // a narrow field is all there
    if (_spec->length != D_DIO_SCAN_LEN_L)
    {
        return 0;
    }

    // a wide one on a stream
    if (!_field)
    {
        return (feof(_src->stream) != 0);
    }

    return ( (_field[_bytes] == '\0')                      &&
             (d_internal_scan_wide_count(_field,
                                         _bytes) < width)  &&
             (d_internal_scan_width_is_chars(_field,
                                             _bytes)) );
}

/**
 * @brief Runs a wide %lc, %ls or %l[ on a string, measuring the field before it
 *        is converted.
 *
 * @param[in,out] _src     the source, a string, moved past the field.
 * @param[in]     _spec    the specification.
 * @param[out]    _target  the wchar_t buffer.
 * @param[in]     _size    the buffer's size in elements.
 * @return the step the conversion came to.
 *
 * A string can be read twice: the field is measured first with the conversion
 * suppressed, its bytes counted back into wide characters, and only a field
 * that fits is converted, with the width the caller gave. Exact, whatever the
 * library counts its widths in.
 */
static
enum dj_dio_scan_step
d_internal_scan_text_measured(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    void*                          _target,
    size_t                         _size
)
{
    struct dj_dio_scan_fmt fmt    = { {0}, NULL };
    const char*            format = d_internal_scan_format(&fmt,
                                                           _spec,
                                                           1,
                                                           _spec->width);

    // the heap refused a long scanset
    if (!format)
    {
        return D_DIO_SCAN_VIOLATION;
    }

    int       count    = -1;
    const int returned = d_internal_scan_call(_src,
                                              format,
                                              &count);

    d_internal_scan_fmt_free(&fmt);

    // the field itself fails: as the plain conversion would, except that
    // %lc, which matches any character, fails only at the end of input or
    // on an encoding error, and both are input failures (C11 7.21.6.2p10)
    if (count < 0)
    {
        return ( (returned == EOF) ||
                 (_spec->conv == 'c') ) ? D_DIO_SCAN_INPUT
                                        : D_DIO_SCAN_MATCH;
    }

    const size_t chars  = d_internal_scan_wide_count(_src->text + _src->pos,
                                                     (size_t)count);
    const size_t needed = (_spec->conv == 'c') ? chars : chars + 1;

    // an unconvertible field, or one the buffer cannot hold
    if ( (chars == (size_t)-1) ||
         (_size < needed) )
    {
        return d_internal_scan_too_small(_src,
                                         _spec,
                                         _target,
                                         _size);
    }

    // %lc that the text ended before its width: an input failure, as %c's is
    if ( (_spec->conv == 'c') &&
         (d_internal_scan_is_short(_src,
                                   _spec,
                                   _src->text + _src->pos,
                                   (size_t)count)) )
    {
        return D_DIO_SCAN_INPUT;
    }

    return d_internal_scan_target_text(_src,
                                       _spec,
                                       _target,
                                       _spec->width);
}

/**
 * @brief Runs a %c or %lc into a buffer that must hold its whole width.
 *
 * @param[in,out] _src     the source, moved past the field.
 * @param[in]     _spec    the specification.
 * @param[out]    _target  the buffer.
 * @param[in]     _size    the buffer's size in elements.
 * @return the step the conversion came to: an input failure wherever the field
 *         itself fails; a matching failure for a buffer smaller than the width.
 *
 * %c and %lc need as many elements as their width (1 where none is given); a
 * buffer that has them cannot overrun.
 */
static
enum dj_dio_scan_step
d_internal_scan_char_bounded(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    void*                          _target,
    size_t                         _size
)
{
    const size_t width  = (_spec->width) ? _spec->width : 1;
    const size_t before = _src->consumed;

    // too small for the field
    if (_size < width)
    {
        return d_internal_scan_too_small(_src,
                                         _spec,
                                         _target,
                                         _size);
    }

    const enum dj_dio_scan_step step =
        d_internal_scan_target_text(_src,
                                    _spec,
                                    _target,
                                    _spec->width);

    // %c matches any character, so it fails only at the end of input,
    // on a read error or, for %lc, on an encoding error: input failures
    // all (C11 7.21.6.2p10), whatever the library called them
    if (step == D_DIO_SCAN_MATCH)
    {
        return D_DIO_SCAN_INPUT;
    }

    // the library took fewer than the width and said nothing: the input
    // failure it is. No wide one comes here from a string
    return ( (step == D_DIO_SCAN_OK) &&
             (d_internal_scan_is_short(_src,
                                       _spec,
                                       NULL,
                                       _src->consumed - before)) )
         ? D_DIO_SCAN_INPUT
         : step;
}

/**
 * @brief Runs a %c, %s or %[ whose field cannot be read twice, its width capped
 *        at the buffer's size.
 *
 * @param[in,out] _src     the source, moved past the field.
 * @param[in]     _spec    the specification.
 * @param[out]    _target  the buffer.
 * @param[in]     _size    the buffer's size in elements.
 * @return the step the conversion came to; a matching failure for a field
 *         longer than the buffer.
 *
 * Narrow conversions always come here; wide ones on a stream. %c goes to
 * d_internal_scan_char_bounded. A string conversion is read with the width
 * capped at the buffer's size less one, so it cannot overrun; if the cap, not
 * the caller's width, ended the field and the field goes on, the field was
 * too long, and that is a matching failure, not a truncation. Exact for
 * narrow conversions; for a wide one on a stream, exact where the library
 * counts widths in characters, as glibc does.
 */
static
enum dj_dio_scan_step
d_internal_scan_text_bounded(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    void*                          _target,
    size_t                         _size
)
{
    if (_spec->conv == 'c')
    {
        return d_internal_scan_char_bounded(_src,
                                            _spec,
                                            _target,
                                            _size);
    }

    // %s skips white space before its field; skip it here, so a peek sees
    // the field's first character
    if (_spec->conv == 's')
    {
        d_internal_scan_skip_space(_src);
    }

    // no room for a character and the terminator
    if (_size < 2)
    {
        return d_internal_scan_too_small(_src,
                                         _spec,
                                         _target,
                                         _size);
    }

    // capped one below INT_MAX: a buffer of 2 GiB or more would otherwise
    // give the library a width of INT_MAX, which is valid C, but which
    // AddressSanitizer's scanf interceptor turns into a size of INT_MAX + 1
    // and refuses as negative, aborting the run
    const size_t cap    = (_size - 1 < (size_t)INT_MAX - 1)
                        ? _size - 1
                        : (size_t)INT_MAX - 1;
    const int    capped = ( (_spec->width == 0) ||
                            (_spec->width > cap) );
    const enum dj_dio_scan_step step =
        d_internal_scan_target_text(_src,
                                    _spec,
                                    _target,
                                    capped ? cap : _spec->width);

    // a field the cap did not end, or one that did not match at all
    if ( (step != D_DIO_SCAN_OK) ||
         (!capped) )
    {
        return step;
    }

    // the cap ended it: does the field go on?
    const int next = (_spec->conv == 's') ? d_internal_scan_peek(_src)
                                          : d_internal_scan_in_set(_src,
                                                                   _spec);
    const int more = (_spec->conv == 's')
                   ? ( (next != EOF) &&
                       (!isspace(next)) )
                   : (next == 1);

    return more ? d_internal_scan_too_small(_src,
                                            _spec,
                                            _target,
                                            _size)
                : D_DIO_SCAN_OK;
}

/**
 * @brief Runs a %c, %s or %[ conversion, taking its buffer and the buffer's
 *        size from the arguments.
 *
 * @param[in,out] _src   the source, moved past the field.
 * @param[in]     _spec  the specification.
 * @param[in,out] _args  the arguments; the buffer and its size are taken from
 *                       them unless the conversion is suppressed.
 * @return the step the conversion came to; D_DIO_SCAN_VIOLATION for a null
 *         buffer, or when the heap refused a long scanset.
 *
 * Each takes its buffer, then the buffer's size in elements, as a size_t (Annex
 * K's rsize_t); a suppressed one takes neither. A wide one on a string goes to
 * d_internal_scan_text_measured, the rest to d_internal_scan_text_bounded.
 */
static
enum dj_dio_scan_step
d_internal_scan_text(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    va_list*                       _args
)
{
    // suppressed: no buffer, no size, nothing to hold to a size
    if (_spec->suppress)
    {
        struct dj_dio_scan_fmt fmt    = { {0}, NULL };
        const char*            format = d_internal_scan_format(&fmt,
                                                               _spec,
                                                               1,
                                                               _spec->width);

        // the heap refused a long scanset
        if (!format)
        {
            return D_DIO_SCAN_VIOLATION;
        }

        const char*  field  = (_src->stream) ? NULL
                                             : _src->text + _src->pos;
        const size_t before = _src->consumed;
        const enum dj_dio_scan_step step = d_internal_scan_run(_src,
                                                               format);

        d_internal_scan_fmt_free(&fmt);

        // %c takes its whole width whether or not it is kept, and matches any
        // character: refused or short, it met the end of input
        if ( (_spec->conv == 'c') &&
             ( (step == D_DIO_SCAN_MATCH)  ||
               ( (step == D_DIO_SCAN_OK) &&
                 (d_internal_scan_is_short(_src,
                                           _spec,
                                           field,
                                           _src->consumed - before)) ) ) )
        {
            return D_DIO_SCAN_INPUT;
        }

        return step;
    }

    void* target = (_spec->length == D_DIO_SCAN_LEN_L)
                 ? (void*)va_arg(*_args,
                                 wchar_t*)
                 : (void*)va_arg(*_args,
                                 char*);
    const size_t size = va_arg(*_args,
                               size_t);

    // a null buffer: a runtime-constraint violation (K.3.5.3.2p2)
    if (!target)
    {
        return D_DIO_SCAN_VIOLATION;
    }

    return ( (_spec->length == D_DIO_SCAN_LEN_L) &&
             (!_src->stream) )
         ? d_internal_scan_text_measured(_src,
                                         _spec,
                                         target,
                                         size)
         : d_internal_scan_text_bounded(_src,
                                        _spec,
                                        target,
                                        size);
}

/**
 * @brief Runs a run of ordinary characters, which must match the input exactly.
 *
 * @param[in,out] _src   the source, moved past what matched.
 * @param[in]     _text  the characters.
 * @param[in]     _n     how many there are.
 * @return the step the run came to; D_DIO_SCAN_VIOLATION when the heap refused
 *         a long literal.
 */
static
enum dj_dio_scan_step
d_internal_scan_literal(
    struct dj_dio_scan_source* _src,
    const char*                _text,
    size_t                     _n
)
{
    struct dj_dio_scan_fmt fmt    = { {0}, NULL };
    char*                  format = d_internal_scan_fmt_buffer(&fmt,
                                                               _n + 3);

    // the heap refused a long literal
    if (!format)
    {
        return D_DIO_SCAN_VIOLATION;
    }

    memcpy(format,
           _text,
           _n);
    memcpy(format + _n,
           "%n",
           3);

    const enum dj_dio_scan_step step = d_internal_scan_run(_src,
                                                           format);

    d_internal_scan_fmt_free(&fmt);

    return step;
}

/**
 * @brief Runs a numeric or %p conversion, suppressed or not.
 *
 * @param[in,out] _src   the source, moved past the field.
 * @param[in]     _spec  the specification.
 * @param[in,out] _args  the arguments; the next is taken as the target unless
 *                       the conversion is suppressed.
 * @return the step the conversion came to.
 *
 * A suppressed one stores nothing but its %n; the rest go to
 * d_internal_scan_value.
 */
static
enum dj_dio_scan_step
d_internal_scan_number(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    va_list*                       _args
)
{
    struct dj_dio_scan_fmt fmt    = { {0}, NULL };
    const char*            format = d_internal_scan_format(&fmt,
                                                           _spec,
                                                           _spec->suppress,
                                                           _spec->width);

    // a numeric format has no scanset, so the local buffer always holds it
    const enum dj_dio_scan_step step = (_spec->suppress)
                                     ? d_internal_scan_run(_src,
                                                           format)
                                     : d_internal_scan_value(_src,
                                                             _spec,
                                                             format,
                                                             _args);

    d_internal_scan_fmt_free(&fmt);

    return step;
}

/**
 * @brief Runs one conversion specification, and counts it.
 *
 * @param[in,out] _src        the source, moved past the field.
 * @param[in]     _spec       the specification.
 * @param[in,out] _args       the arguments.
 * @param[in,out] _assigned   the items assigned so far, one more for an
 *                            assignment.
 * @param[in,out] _converted  set to 1 when the conversion matched; left alone
 *                            otherwise.
 * @return the step the conversion came to.
 *
 * Whether a conversion has matched is what decides between EOF and a count when
 * input later runs out.
 */
static
enum dj_dio_scan_step
d_internal_scan_conversion(
    struct dj_dio_scan_source*     _src,
    const struct dj_dio_scan_spec* _spec,
    va_list*                       _args,
    int*                           _assigned,
    int*                           _converted
)
{
    if (_spec->conv == '%')
    {
        return d_internal_scan_run(_src,
                                   "%%%n");
    }

    if (_spec->conv == 'n')
    {
        return d_internal_scan_count(_src,
                                     _spec,
                                     _args);
    }

    // a text conversion takes a buffer and its size; the rest, one target
    const int                   text = (strchr("cs[",
                                               _spec->conv) != NULL);
    const enum dj_dio_scan_step step = (text) ? d_internal_scan_text(_src,
                                                                     _spec,
                                                                     _args)
                                              : d_internal_scan_number(_src,
                                                                       _spec,
                                                                       _args);

    // a conversion that matched
    if (step == D_DIO_SCAN_OK)
    {
        *_converted = 1;
        *_assigned += (_spec->suppress) ? 0 : 1;
    }

    return step;
}

/**
 * @brief Runs the next directive of the format, and moves past it.
 *
 * @param[in,out] _src        the source.
 * @param[in,out] _f          the format's place, moved past the directive.
 * @param[in,out] _args       the arguments.
 * @param[in,out] _assigned   the items assigned so far.
 * @param[in,out] _converted  set to 1 when a conversion matched; left alone
 *                            otherwise.
 * @return the step the directive came to; D_DIO_SCAN_VIOLATION for a
 *         specification the standard leaves undefined.
 *
 * A directive is white space, a run of ordinary characters, or a conversion
 * specification.
 */
static
enum dj_dio_scan_step
d_internal_scan_directive(
    struct dj_dio_scan_source* _src,
    const char**               _f,
    va_list*                   _args,
    int*                       _assigned,
    int*                       _converted
)
{
    const char* f = *_f;

    // white space: any amount in the format matches any amount of input
    if (isspace((unsigned char)*f))
    {
        while (isspace((unsigned char)*f))
        {
            f++;
        }

        *_f = f;
        d_internal_scan_skip_space(_src);

        return D_DIO_SCAN_OK;
    }

    // ordinary characters, up to the next white space or specification
    if (*f != '%')
    {
        while ( (*f != '\0')  &&
                (*f != '%')   &&
                (!isspace((unsigned char)*f)) )
        {
            f++;
        }

        const enum dj_dio_scan_step step = d_internal_scan_literal(_src,
                                                                   *_f,
                                                                   (size_t)(f - *_f));
        *_f = f;

        return step;
    }

    struct dj_dio_scan_spec spec = {0};
    const char*             next = d_internal_scan_parse(f,
                                                         &spec);

    // a specification the standard leaves undefined: refused as a constraint
    if (!next)
    {
        return D_DIO_SCAN_VIOLATION;
    }

    *_f = next;

    return d_internal_scan_conversion(_src,
                                      &spec,
                                      _args,
                                      _assigned,
                                      _converted);
}

/**
 * @brief Runs a format over a source, a directive at a time.
 *
 * @param[in,out] _src     the source.
 * @param[in]     _format  the format.
 * @param[in]     _argptr  the arguments, copied before they are read.
 * @return the items assigned; EOF on a runtime-constraint violation, or on an
 *         input failure before any conversion consumed input.
 *
 * A suppressed conversion counts as a conversion, as the standard has it (C11
 * 7.21.6.2p16, K.3.5.3.2p4): "5" against "%*d%d" returns 0 here, where glibc's
 * own sscanf returns EOF.
 */
static
int
d_internal_scan_engine(
    struct dj_dio_scan_source* _src,
    const char*                _format,
    va_list                    _argptr
)
{
    va_list args;
    int     assigned  = 0;
    int     converted = 0;
    int     result    = 0;
    int     done      = 0;

    // a local va_list: the helpers take its address, which C allows (7.16p3)
    va_copy(args,
            _argptr);

    const char* f = _format;

    // a directive at a time, until the format ends or a directive stops it
    while ( (*f != '\0') &&
            (!done) )
    {
        switch (d_internal_scan_directive(_src,
                                          &f,
                                          &args,
                                          &assigned,
                                          &converted))
        {
            case D_DIO_SCAN_VIOLATION:
                result = EOF;
                done   = 1;
                break;
            case D_DIO_SCAN_INPUT:
                result = (converted) ? assigned : EOF;
                done   = 1;
                break;
            case D_DIO_SCAN_MATCH:
                result = assigned;
                done   = 1;
                break;
            default:
                break;
        }
    }

    va_end(args);

    return (done) ? result : assigned;
}

// formatted input
/*
d_sscanf
  Collects the variadic arguments and defers to d_vsscanf.
*/
int
d_sscanf(
    const char* _buffer,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);
    const int result = d_vsscanf(_buffer,
                                 _format,
                                 args);
    va_end(args);

    return result;
}

/*
d_sscanf_s
  Collects the variadic arguments and defers to d_vsscanf_s.
*/
int
d_sscanf_s(
    const char* _buffer,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);
    const int result = d_vsscanf_s(_buffer,
                                   _format,
                                   args);
    va_end(args);

    return result;
}

/*
d_vsscanf
  Delegates to vsscanf.
*/
int
d_vsscanf(
    const char* _buffer,
    const char* _format,
    va_list     _argptr
)
{
    return vsscanf(_buffer,
                   _format,
                   _argptr);
}

/*
d_vsscanf_s
  The engine over a string. A null string or format is a runtime-constraint
violation (K.3.5.3.14p2): EOF, before anything is read.
*/
int
d_vsscanf_s(
    const char* _buffer,
    const char* _format,
    va_list     _argptr
)
{
    // runtime constraints: neither may be null
    if ( (!_buffer) ||
         (!_format) )
    {
        return EOF;
    }

    struct dj_dio_scan_source src = { _buffer, 0, NULL, 0 };

    return d_internal_scan_engine(&src,
                                  _format,
                                  _argptr);
}

/*
d_fscanf
  Collects the variadic arguments and calls vfscanf, after its fault point.
*/
int
d_fscanf(
    FILE*       _stream,
    const char* _format,
    ...
)
{
    D_INTERNAL_IO_FAULT_SCOPE;

    const int fault = D_INTERNAL_IO_FAULTED(D_IO_OP_READ,
                                            NULL,
                                            NULL,
                                            -1,
                                            _stream,
                                            NULL);

    // a test's fault point: the read fails before it starts
    if (fault != 0)
    {
        errno = fault;

        return EOF;
    }

    va_list args;

    va_start(args,
             _format);

    const int result = vfscanf(_stream,
                               _format,
                               args);

    va_end(args);

    return result;
}

/*
d_fscanf_s
  The engine over a stream, after its fault point; a null stream or format is
refused as at d_vsscanf_s.
*/
int
d_fscanf_s(
    FILE*       _stream,
    const char* _format,
    ...
)
{
    // runtime constraints: neither may be null
    if ( (!_stream) ||
         (!_format) )
    {
        return EOF;
    }

    D_INTERNAL_IO_FAULT_SCOPE;

    const int fault = D_INTERNAL_IO_FAULTED(D_IO_OP_READ,
                                            NULL,
                                            NULL,
                                            -1,
                                            _stream,
                                            NULL);

    // a test's fault point: the read fails before it starts
    if (fault != 0)
    {
        errno = fault;

        return EOF;
    }

    va_list args;

    va_start(args,
             _format);

    struct dj_dio_scan_source src    = { NULL, 0, _stream, 0 };
    const int                result = d_internal_scan_engine(&src,
                                                             _format,
                                                             args);

    va_end(args);

    return result;
}

// formatted output
/*
d_sprintf_s
  Collects the variadic arguments and defers to d_vsprintf_s.
*/
int
d_sprintf_s(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int result = d_vsprintf_s(_buffer,
                                    _size,
                                    _format,
                                    args);

    va_end(args);

    return result;
}

/*
d_vsprintf_s
  vsprintf_s where D_ENV_C_HAS_SCANF_S is set; otherwise vsnprintf, which
truncates where vsprintf_s would report the overflow. vsprintf_s is never
given a call its invalid-parameter handler would end the program over: a
NULL buffer or a size of 0 returns -1, and the output is measured first, on
a copy of the arguments, so that output that would not fit, or that cannot
be formatted, returns -1 with the buffer emptied, as vsprintf_s leaves it.
*/
int
d_vsprintf_s(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    va_list     _argptr
)
{
#if D_ENV_C_HAS_SCANF_S

    // no room to write: fail here, before vsprintf_s's handler would
    if ( (_buffer == NULL) ||
         (_size == 0) )
    {
        return -1;
    }

    // the output's length, measured on a copy so that _argptr stays unread
    va_list measure;

    va_copy(measure,
            _argptr);

    const int needed = vsnprintf(NULL,
                                 0,
                                 _format,
                                 measure);

    va_end(measure);

    // too long for the buffer, or not formattable: fail here too, the
    // buffer left empty as a failed vsprintf_s leaves it
    if ( (needed < 0) ||
         ((size_t)needed >= _size) )
    {
        _buffer[0] = '\0';

        return -1;
    }

    return vsprintf_s(_buffer,
                      _size,
                      _format,
                      _argptr);
#else

    // fallback: vsnprintf, which bounds the write to _size
    return vsnprintf(_buffer,
                     _size,
                     _format,
                     _argptr);
#endif
}

/*
d_snprintf
  Collects the variadic arguments and defers to d_vsnprintf.
*/
int
d_snprintf(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);
    const int result = d_vsnprintf(_buffer,
                                   _size,
                                   _format,
                                   args);
    va_end(args);

    return result;
}

/*
d_vsnprintf
  vsnprintf, except under MSVC before 2015, which has only _vsnprintf: that
one returns -1 and leaves the buffer unterminated when the output does not
fit.
*/
int
d_vsnprintf(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    va_list     _argptr
)
{
#if defined(D_ENV_COMPILER_MSVC) && (D_ENV_COMPILER_MAJOR < 14)

    // MSVC before 2015 has only _vsnprintf
    return _vsnprintf(_buffer,
                      _size,
                      _format,
                      _argptr);
#else

    return vsnprintf(_buffer,
                     _size,
                     _format,
                     _argptr);
#endif
}

/*
d_vformat_length
  The expansion's length, from a copy of the arguments: vsnprintf with no
buffer, or _vscprintf where MSVC's _vsnprintf cannot measure.
*/
int
d_vformat_length(
    const char* _format,
    va_list     _argptr
)
{
    va_list measure;

    va_copy(measure,
            _argptr);

#if defined(D_ENV_COMPILER_MSVC) && (D_ENV_COMPILER_MAJOR < 14)
    const int length = _vscprintf(_format,
                                  measure);
#else
    const int length = vsnprintf(NULL,
                                 0,
                                 _format,
                                 measure);
#endif

    va_end(measure);

    return length;
}

/*
d_vasprintf
  Measured on a copy of the arguments, then formatted once into storage of
exactly that size.
*/
int
d_vasprintf(
    char**      _out,
    const char* _format,
    va_list     _argptr
)
{
    *_out = NULL;

    const int length = d_vformat_length(_format,
                                        _argptr);

    // a format that cannot be expanded, or an expansion past int's range
    if ( (length < 0)  ||
         (length == INT_MAX) )
    {
        return -1;
    }

    char* const text = (char*)malloc((size_t)length + 1u);

    // no storage for it
    if (!text)
    {
        return -1;
    }

    // the second expansion must agree with the first
    if (d_vsnprintf(text,
                    (size_t)length + 1u,
                    _format,
                    _argptr) != length)
    {
        free(text);

        return -1;
    }

    *_out = text;

    return length;
}

/*
d_asprintf
  d_vasprintf over the arguments given.
*/
int
d_asprintf(
    char**      _out,
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int result = d_vasprintf(_out,
                                   _format,
                                   args);

    va_end(args);

    return result;
}

// character and string I/O
#if D_INTERNAL_DIO_HAS_GETS_S

/*
d_gets_s
  gets_s, where the C library has it (D_INTERNAL_DIO_HAS_GETS_S), after its
fault point.
*/
char*
d_gets_s(
    char*  _buffer,
    size_t _size
)
{
    // parameter validation
    if ( (!_buffer) ||
         (_size == 0) )
    {
        return NULL;
    }

    D_INTERNAL_IO_FAULT_SCOPE;

    const int fault = D_INTERNAL_IO_FAULTED(D_IO_OP_READ,
                                            NULL,
                                            NULL,
                                            -1,
                                            stdin,
                                            NULL);

    // a test's fault point: the read fails before it starts
    if (fault != 0)
    {
        errno = fault;

        return NULL;
    }

    char* result = gets_s(_buffer,
                          _size);

    return result;
}

#else

/*
d_gets_s
  Fallback: fgets from stdin, after its fault point, with the trailing newline
stripped. Unlike gets_s, a line longer than the buffer is not an error: its
first part is returned and the rest stays in stdin. _size is narrowed to int
for fgets.
*/
char*
d_gets_s(
    char*  _buffer,
    size_t _size
)
{
    // parameter validation
    if ( (!_buffer) ||
         (_size == 0) )
    {
        return NULL;
    }

    D_INTERNAL_IO_FAULT_SCOPE;

    const int fault = D_INTERNAL_IO_FAULTED(D_IO_OP_READ,
                                            NULL,
                                            NULL,
                                            -1,
                                            stdin,
                                            NULL);

    // a test's fault point: the read fails before it starts
    if (fault != 0)
    {
        errno = fault;

        return NULL;
    }

    // safe fallback using fgets
    char* result = fgets(_buffer,
                         (int)_size,
                         stdin);

    if (result)
    {
        const size_t len = strlen(_buffer);

        // remove trailing newline if present, similar to gets behavior
        if ( (len > 0) &&
             (_buffer[len - 1] == '\n') )
        {
            _buffer[len - 1] = '\0';
        }
    }

    return result;
}

#endif  // D_INTERNAL_DIO_HAS_GETS_S

/*
d_fputs
  Delegates to fputs, after its fault point: a fault fails it before it
writes, and a short write writes the part allowed and then fails as a full
disk does.
*/
int
d_fputs(
    const char* _str,
    FILE*       _stream
)
{
#if D_IO_HAS_FAULTS
    D_INTERNAL_IO_FAULT_SCOPE;

    const size_t length  = (_str) ? strlen(_str) : 0u;
    size_t       allowed = length;
    const int    fault   = d_io_fault_ask(D_IO_OP_WRITE,
                                          NULL,
                                          NULL,
                                          -1,
                                          _stream,
                                          &allowed);

    // a test's fault point: the write fails before it starts
    if (fault != 0)
    {
        errno = fault;

        return EOF;
    }

    // a short write: the part allowed, then the disk is full
    if (allowed < length)
    {
        (void)fwrite(_str,
                     1,
                     allowed,
                     _stream);
        errno = ENOSPC;

        return EOF;
    }
#endif  // D_IO_HAS_FAULTS

    return fputs(_str,
                 _stream);
}

/*
d_fgets
  Delegates to fgets, after its fault point: a fault fails it before it reads,
and a short read reads no more than the hook allows, one character at least.
*/
char*
d_fgets(
    char* _str,
    int   _num,
    FILE* _stream
)
{
#if D_IO_HAS_FAULTS
    D_INTERNAL_IO_FAULT_SCOPE;

    const size_t room    = (_num > 1) ? (size_t)(_num - 1) : 0u;
    size_t       allowed = room;
    const int    fault   = d_io_fault_ask(D_IO_OP_READ,
                                          NULL,
                                          NULL,
                                          -1,
                                          _stream,
                                          &allowed);

    // a test's fault point: the read fails before it starts
    if (fault != 0)
    {
        errno = fault;

        return NULL;
    }

    // a short read: no more than allowed, and something
    if (allowed < room)
    {
        return fgets(_str,
                     (int)((allowed > 0u) ? allowed : 1u) + 1,
                     _stream);
    }
#endif  // D_IO_HAS_FAULTS

    return fgets(_str,
                 _num,
                 _stream);
}

// error handling
/*
d_perror
  Delegates to perror.
*/
void
d_perror(
    const char* _s
)
{
    perror(_s);

    return;
}

/*
d_feof
  Delegates to feof.
*/
int
d_feof(
    FILE* _stream
)
{
    return feof(_stream);
}

/*
d_ferror
  Delegates to ferror.
*/
int
d_ferror(
    FILE* _stream
)
{
    return ferror(_stream);
}

/*
d_clearerr
  Delegates to clearerr.
*/
void
d_clearerr(
    FILE* _stream
)
{
    clearerr(_stream);

    return;
}

// fault points
#if D_IO_HAS_FAULTS
    // dj_internal_io_fault_process
    //   variable: the process's fault hook, which a thread without its own
    // asks.
    static const struct dj_io_fault_hook* dj_internal_io_fault_process = NULL;

    #if D_THREAD_LOCAL_AVAILABLE
        // dj_internal_io_fault_thread
        //   variable: the calling thread's own fault hook.
        static D_THREAD_LOCAL const struct dj_io_fault_hook*
            dj_internal_io_fault_thread = NULL;

        // dj_internal_io_fault_marks
        //   variable: how many of djinterp's I/O calls are under way on the
        // calling thread.
        static D_THREAD_LOCAL int dj_internal_io_fault_marks = 0;

        // dj_internal_io_fault_quiet
        //   variable: how many quiet stretches are under way on the calling
        // thread (d_io_fault_quiet).
        static D_THREAD_LOCAL int dj_internal_io_fault_quiet = 0;
    #else
        static int dj_internal_io_fault_marks = 0;
        static int dj_internal_io_fault_quiet = 0;
    #endif  // D_THREAD_LOCAL_AVAILABLE
#endif  // D_IO_HAS_FAULTS

// dj_internal_io_op_names
//   variable: each operation's name, in D_IO_OP_* order.
static const char* const dj_internal_io_op_names[D_IO_OP_COUNT] =
{
    "open",
    "close",
    "read",
    "write",
    "seek",
    "sync",
    "stat",
    "rename",
    "remove",
    "mkdir",
    "rmdir",
    "link",
    "lock",
    "truncate",
    "chmod",
    "copy",
    "temp",
    "dup",
    "chdir",
    "space",
    "pipe"
};

/*
d_io_fault_set
  The thread's own where the compiler has thread-local storage, else the
process's.
*/
const struct dj_io_fault_hook*
d_io_fault_set(
    const struct dj_io_fault_hook* _hook
)
{
#if ( (D_IO_HAS_FAULTS) &&                                                     \
      (D_THREAD_LOCAL_AVAILABLE) )
    const struct dj_io_fault_hook* const was = dj_internal_io_fault_thread;

    dj_internal_io_fault_thread = _hook;

    return was;
#else
    return d_io_fault_set_process(_hook);
#endif
}

/*
d_io_fault_set_process
  A plain variable: set it while no other thread does I/O.
*/
const struct dj_io_fault_hook*
d_io_fault_set_process(
    const struct dj_io_fault_hook* _hook
)
{
#if D_IO_HAS_FAULTS
    const struct dj_io_fault_hook* const was = dj_internal_io_fault_process;

    dj_internal_io_fault_process = _hook;

    return was;
#else
    (void)_hook;

    return NULL;
#endif  // D_IO_HAS_FAULTS
}

/*
d_io_fault_hook
  The thread's own first, then the process's.
*/
const struct dj_io_fault_hook*
d_io_fault_hook(void)
{
#if D_IO_HAS_FAULTS
    #if D_THREAD_LOCAL_AVAILABLE
        if (dj_internal_io_fault_thread)
        {
            return dj_internal_io_fault_thread;
        }
    #endif  // D_THREAD_LOCAL_AVAILABLE

    return dj_internal_io_fault_process;
#else
    return NULL;
#endif  // D_IO_HAS_FAULTS
}

/*
d_io_fault_ask
  The hook's answer, its count written back; while it decides, the calls it
makes are marked as djinterp's, so that a wrapped C library does not ask it
about them in turn.
*/
int
d_io_fault_ask(
    int         _op,
    const char* _path,
    const char* _target,
    int         _fd,
    const void* _stream,
    size_t*     _size
)
{
#if D_IO_HAS_FAULTS
    const struct dj_io_fault_hook* const hook = d_io_fault_hook();
    struct dj_io_fault_call              call;  // filled before it is read
    int                                  error = 0;

    // no hook, one that decides nothing, or a call that asked at its head
    if ( (!hook)       ||
         (!hook->ask)  ||
         (dj_internal_io_fault_quiet > 0) )
    {
        return 0;
    }

    call.op     = _op;
    call.path   = _path;
    call.target = _target;
    call.fd     = _fd;
    call.stream = _stream;
    call.size   = (_size) ? *_size : 0u;

    dj_internal_io_fault_marks++;
    error = hook->ask(hook->context,
                      &call);
    dj_internal_io_fault_marks--;

    // a short read or write, never a longer one
    if ( (_size)               &&
         (call.size < *_size) )
    {
        *_size = call.size;
    }

    return error;
#else
    (void)_op;
    (void)_path;
    (void)_target;
    (void)_fd;
    (void)_stream;
    (void)_size;

    return 0;
#endif  // D_IO_HAS_FAULTS
}

/*
d_io_fault_opened
  Told only where a hook listens.
*/
void
d_io_fault_opened(
    const char* _path,
    int         _fd,
    const void* _stream
)
{
#if D_IO_HAS_FAULTS
    const struct dj_io_fault_hook* const hook = d_io_fault_hook();
    struct dj_io_fault_call              call;  // filled before it is read

    // no hook, or one that does not listen
    if ( (!hook) ||
         (!hook->opened) )
    {
        return;
    }

    call.op     = D_IO_OP_OPEN;
    call.path   = _path;
    call.target = NULL;
    call.fd     = _fd;
    call.stream = _stream;
    call.size   = 0u;

    dj_internal_io_fault_marks++;
    hook->opened(hook->context,
                 &call);
    dj_internal_io_fault_marks--;
#else
    (void)_path;
    (void)_fd;
    (void)_stream;
#endif  // D_IO_HAS_FAULTS

    return;
}

/*
d_io_fault_closed
  Told only where a hook listens.
*/
void
d_io_fault_closed(
    int         _fd,
    const void* _stream
)
{
#if D_IO_HAS_FAULTS
    const struct dj_io_fault_hook* const hook = d_io_fault_hook();
    struct dj_io_fault_call              call;  // filled before it is read

    // no hook, or one that does not listen
    if ( (!hook) ||
         (!hook->closed) )
    {
        return;
    }

    call.op     = D_IO_OP_CLOSE;
    call.path   = NULL;
    call.target = NULL;
    call.fd     = _fd;
    call.stream = _stream;
    call.size   = 0u;

    dj_internal_io_fault_marks++;
    hook->closed(hook->context,
                 &call);
    dj_internal_io_fault_marks--;
#else
    (void)_fd;
    (void)_stream;
#endif  // D_IO_HAS_FAULTS

    return;
}

/*
d_io_fault_quiet
  A count, so stretches nest; never below 0.
*/
void
d_io_fault_quiet(
    int _on
)
{
#if D_IO_HAS_FAULTS
    if (_on)
    {
        dj_internal_io_fault_quiet++;
    }
    else if (dj_internal_io_fault_quiet > 0)
    {
        dj_internal_io_fault_quiet--;
    }
#else
    (void)_on;
#endif  // D_IO_HAS_FAULTS

    return;
}

/*
d_io_fault_enter
  Marked only while a hook is set: with none, nothing asks, and the C
library's wrappers need not be told.
*/
int
d_io_fault_enter(void)
{
#if D_IO_HAS_FAULTS
    // no hook: nothing to keep apart
    if (!d_io_fault_hook())
    {
        return 0;
    }

    dj_internal_io_fault_marks++;

    return 1;
#else
    return 0;
#endif  // D_IO_HAS_FAULTS
}

/*
d_io_fault_leave
  Only what was marked.
*/
void
d_io_fault_leave(
    const int* _entered
)
{
#if D_IO_HAS_FAULTS
    if ( (_entered)   &&
         (*_entered)  &&
         (dj_internal_io_fault_marks > 0) )
    {
        dj_internal_io_fault_marks--;
    }
#else
    (void)_entered;
#endif  // D_IO_HAS_FAULTS

    return;
}

/*
d_io_fault_depth
  The calling thread's marks.
*/
int
d_io_fault_depth(void)
{
#if D_IO_HAS_FAULTS
    return dj_internal_io_fault_marks;
#else
    return 0;
#endif  // D_IO_HAS_FAULTS
}

/*
d_io_op_name
  The table's, in range.
*/
const char*
d_io_op_name(
    int _op
)
{
    if ( (_op < 0) ||
         (_op >= D_IO_OP_COUNT) )
    {
        return "unknown";
    }

    return dj_internal_io_op_names[_op];
}

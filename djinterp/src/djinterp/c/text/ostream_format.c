/*******************************************************************************
* djinterp [text]                                               ostream_format.c
*
*   The locale-independent double, the double in a caller's locale, and
* printf, onto a stream; and the grouping record a number for people is
* written with, from the knobs, the caller's values or a locale.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/ostream_format.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.07
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/ostream_format.h"  // corresponding header
// std
#include <errno.h>   // errno, EINVAL, EILSEQ, ENOENT, ENOMEM, ERANGE
#include <float.h>   // DBL_MAX
#include <locale.h>  // localeconv, localeconv_l, struct lconv; newlocale,
                     // uselocale, freelocale or _create_locale,
                     // _free_locale, _configthreadlocale, setlocale
#include <stdarg.h>  // va_list, va_copy, va_start, va_end
#include <stdio.h>   // snprintf, snprintf_l, vsnprintf, _snprintf_s_l
#include <stdlib.h>  // _TRUNCATE
#include <string.h>  // memcpy, memmove, memset, strchr, strcmp, strlen,
                     // strstr
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add
#include "../../../../inc/djinterp/c/memory/mem_source.h"  // the heap
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"  // reserve
#include "../../../../inc/djinterp/config/c/text/cfg_ostream_format.h"  // knob
#include "../../../../inc/djinterp/config/cfg_common.h"  // D_CFG_NORM
#include "../../../../inc/djinterp/c/memory/mem_common.h"  // dj_mem_size
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/c/text/float_text.h"  // d_float_text_point
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t
// platform
#if defined(_MSC_VER)
    #include <intrin.h>  // _InterlockedCompareExchangePointer
#endif  // _MSC_VER


// D_INTERNAL_OSTREAM_FORMAT_LOCALE
//   resolved: the locale mechanism in effect - a D_CFG_OSTREAM_FORMAT_LOCALE_*
// selector, never AUTO. POSIX is keyed on what <locale.h> declared here
// (LC_NUMERIC_MASK comes with newlocale); WINDOWS on the Microsoft CRT.
#if (D_CFG_NORM(D_CFG_OSTREAM_FORMAT_LOCALE) !=                               \
     D_CFG_OSTREAM_FORMAT_LOCALE_AUTO)
    #define D_INTERNAL_OSTREAM_FORMAT_LOCALE                                   \
        D_CFG_NORM(D_CFG_OSTREAM_FORMAT_LOCALE)
#elif defined(_MSC_VER)
    #define D_INTERNAL_OSTREAM_FORMAT_LOCALE                                   \
        D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS
#elif defined(LC_NUMERIC_MASK)
    #define D_INTERNAL_OSTREAM_FORMAT_LOCALE                                   \
        D_CFG_OSTREAM_FORMAT_LOCALE_POSIX
#else
    #define D_INTERNAL_OSTREAM_FORMAT_LOCALE                                   \
        D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE
#endif

#if ( (D_INTERNAL_OSTREAM_FORMAT_LOCALE ==                                     \
       D_CFG_OSTREAM_FORMAT_LOCALE_POSIX) &&                                   \
      !defined(LC_NUMERIC_MASK) )
    #error "D_CFG_OSTREAM_FORMAT_LOCALE is POSIX; <locale.h> has no newlocale"
#endif

#if ( (D_INTERNAL_OSTREAM_FORMAT_LOCALE ==                                     \
       D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS) &&                                 \
      !defined(_MSC_VER) )
    #error "D_CFG_OSTREAM_FORMAT_LOCALE is WINDOWS, the Microsoft CRT's"
#endif

// D_INTERNAL_FORMAT_OBJECTS
//   resolved: 1 where the mechanism makes locale objects.
#if (D_INTERNAL_OSTREAM_FORMAT_LOCALE == D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE)
    #define D_INTERNAL_FORMAT_OBJECTS  0
#else
    #define D_INTERNAL_FORMAT_OBJECTS  1
#endif

// D_INTERNAL_FORMAT_SHARED
//   resolved: 1 where the C locale object can be made once and published
// without a lock: the compilers' atomic builtins. Elsewhere it is made for
// each call that needs it.
#if ( (D_INTERNAL_FORMAT_OBJECTS == 1) &&                                      \
      ( defined(__GNUC__) ||                                                   \
        defined(__clang__) ) )
    #define D_INTERNAL_FORMAT_SHARED  1
#elif ( (D_INTERNAL_FORMAT_OBJECTS == 1) &&                                    \
        defined(_MSC_VER) )
    #define D_INTERNAL_FORMAT_SHARED  1
#else
    #define D_INTERNAL_FORMAT_SHARED  0
#endif

// D_INTERNAL_FORMAT_ENOTSUP
//   constant: the errno for a named locale the build cannot make.
#if defined(ENOTSUP)
    #define D_INTERNAL_FORMAT_ENOTSUP  ENOTSUP
#else
    #define D_INTERNAL_FORMAT_ENOTSUP  EINVAL
#endif

// D_INTERNAL_FORMAT_PRECISION_MAX
//   constant: the largest precision a double is formatted with.
#define D_INTERNAL_FORMAT_PRECISION_MAX  64

// D_INTERNAL_FORMAT_DOUBLE_MAX
//   constant: the buffer a double is formatted into. The longest is %.64f of
// DBL_MAX: a sign, 309 digits, a point and 64 decimals, 375 bytes.
#define D_INTERNAL_FORMAT_DOUBLE_MAX     512

// D_INTERNAL_FORMAT_STACK
//   constant: what printf tries when the window has no room, before it
// allocates.
#define D_INTERNAL_FORMAT_STACK          256

// D_INTERNAL_FORMAT_WINDOW_MIN
//   constant: the least room in the window worth formatting into directly; a
// smaller window is skipped for the stack buffer rather than measured twice.
#define D_INTERNAL_FORMAT_WINDOW_MIN     32

/**
 * @brief Rewrites the locale's decimal point to '.'.
 *
 * @param[in,out] _text    NUL-terminated formatted text.
 * @param[in]     _length  its length.
 * @return the new length.
 *
 * printf's %f, %e and %g take nothing else from the locale - no grouping
 * without the ' flag, and the digits are always ASCII - so this one
 * substitution gives the C locale's text. The point can be more than one byte
 * (Pashto's is two), so the text after it moves up.
 */
static
size_t
d_internal_format_c_point(
    char*  _text,
    size_t _length
)
{
    char         point[D_FLOAT_TEXT_POINT_MAX];  // filled before it is read
    const size_t width = d_float_text_point(point);

    // the C locale's point already
    if ( (width == 1u) &&
         (point[0] == '.') )
    {
        return _length;
    }

    char* const found = strstr(_text,
                               point);

    if (found == NULL)
    {
        return _length;
    }

    *found = '.';
    memmove(found + 1,
            found + width,
            strlen(found + width) + 1u);

    return _length - (width - 1u);
}

/**
 * @brief Formats a double in the program's locale.
 *
 * @param[out] _out        the buffer.
 * @param[in]  _capacity   its size.
 * @param[in]  _value      the value; finite.
 * @param[in]  _style      'g', 'f' or 'e'.
 * @param[in]  _precision  the precision.
 * @return what snprintf returned.
 *
 * A literal format per style, so the compiler checks each.
 */
static
int
d_internal_format_plain(
    char*  _out,
    size_t _capacity,
    double _value,
    char   _style,
    int    _precision
)
{
    switch (_style)
    {
        case 'f':
        {
            return snprintf(_out,
                            _capacity,
                            "%.*f",
                            _precision,
                            _value);
        }
        case 'e':
        {
            return snprintf(_out,
                            _capacity,
                            "%.*e",
                            _precision,
                            _value);
        }
        default:
        {
            return snprintf(_out,
                            _capacity,
                            "%.*g",
                            _precision,
                            _value);
        }
    }
}

#if (D_INTERNAL_OSTREAM_FORMAT_LOCALE == D_CFG_OSTREAM_FORMAT_LOCALE_POSIX)

/**
 * @brief Makes a numeric locale object for a name, with newlocale.
 *
 * @param[in] _name  the locale's name.
 * @return the object, or NULL with errno set.
 */
static
void*
d_internal_format_locale_make(
    const char* _name
)
{
    const locale_t made = newlocale(LC_NUMERIC_MASK,
                                    _name,
                                    (locale_t)0);

    return (made == (locale_t)0) ? NULL : (void*)made;
}

/**
 * @brief Releases a locale object d_internal_format_locale_make made, with
 *        freelocale.
 *
 * @param[in] _handle  the object; not NULL.
 */
static
void
d_internal_format_locale_free(
    void* _handle
)
{
    freelocale((locale_t)_handle);

    return;
}

/**
 * @brief Formats a double, in the program's locale or in a locale object.
 *
 * @param[out] _out        the buffer.
 * @param[in]  _capacity   its size.
 * @param[in]  _value      the value; finite.
 * @param[in]  _style      'g', 'f' or 'e'.
 * @param[in]  _precision  the precision.
 * @param[in]  _handle     a locale object, or NULL for the program's locale.
 * @return what snprintf returned; negative when the locale could not be
 *         used, with errno set.
 *
 * The object is this thread's locale for the one call, and the thread's own
 * is put back. NetBSD has newlocale without uselocale: there the object goes
 * to its snprintf_l.
 */
static
int
d_internal_format_double(
    char*  _out,
    size_t _capacity,
    double _value,
    char   _style,
    int    _precision,
    void*  _handle
)
{
    if (_handle == NULL)
    {
        return d_internal_format_plain(_out,
                                       _capacity,
                                       _value,
                                       _style,
                                       _precision);
    }

#if defined(__NetBSD__)
    switch (_style)
    {
        case 'f':
        {
            return snprintf_l(_out,
                              _capacity,
                              (locale_t)_handle,
                              "%.*f",
                              _precision,
                              _value);
        }
        case 'e':
        {
            return snprintf_l(_out,
                              _capacity,
                              (locale_t)_handle,
                              "%.*e",
                              _precision,
                              _value);
        }
        default:
        {
            return snprintf_l(_out,
                              _capacity,
                              (locale_t)_handle,
                              "%.*g",
                              _precision,
                              _value);
        }
    }
#else
    const locale_t previous = uselocale((locale_t)_handle);

    if (previous == (locale_t)0)
    {
        return -1;
    }

    const int length = d_internal_format_plain(_out,
                                               _capacity,
                                               _value,
                                               _style,
                                               _precision);

    (void)uselocale(previous);

    return length;
#endif  // defined(__NetBSD__)
}

#elif (D_INTERNAL_OSTREAM_FORMAT_LOCALE == D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS)

/**
 * @brief Makes a numeric locale object for a name, with the Microsoft CRT's
 *        _create_locale.
 *
 * @param[in] _name  the locale's name.
 * @return the object, or NULL with errno set.
 */
static
void*
d_internal_format_locale_make(
    const char* _name
)
{
    return (void*)_create_locale(LC_NUMERIC,
                                 _name);
}

/**
 * @brief Releases a locale object d_internal_format_locale_make made, with
 *        _free_locale.
 *
 * @param[in] _handle  the object; not NULL.
 */
static
void
d_internal_format_locale_free(
    void* _handle
)
{
    _free_locale((_locale_t)_handle);

    return;
}

/**
 * @brief Formats a double, in the program's locale or in a locale object.
 *
 * @param[out] _out        the buffer.
 * @param[in]  _capacity   its size.
 * @param[in]  _value      the value; finite.
 * @param[in]  _style      'g', 'f' or 'e'.
 * @param[in]  _precision  the precision.
 * @param[in]  _handle     a locale object, or NULL for the program's locale.
 * @return what _snprintf_s_l or snprintf returned.
 *
 * The object goes to _snprintf_s_l, a literal format per style, so the
 * compiler checks each.
 */
static
int
d_internal_format_double(
    char*  _out,
    size_t _capacity,
    double _value,
    char   _style,
    int    _precision,
    void*  _handle
)
{
    if (_handle == NULL)
    {
        return d_internal_format_plain(_out,
                                       _capacity,
                                       _value,
                                       _style,
                                       _precision);
    }

    const _locale_t loc = (_locale_t)_handle;

    switch (_style)
    {
        case 'f':
        {
            return _snprintf_s_l(_out,
                                 _capacity,
                                 _TRUNCATE,
                                 "%.*f",
                                 loc,
                                 _precision,
                                 _value);
        }
        case 'e':
        {
            return _snprintf_s_l(_out,
                                 _capacity,
                                 _TRUNCATE,
                                 "%.*e",
                                 loc,
                                 _precision,
                                 _value);
        }
        default:
        {
            return _snprintf_s_l(_out,
                                 _capacity,
                                 _TRUNCATE,
                                 "%.*g",
                                 loc,
                                 _precision,
                                 _value);
        }
    }
}

#else  // D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE

/**
 * @brief Makes nothing: this build has no locale objects.
 *
 * @param[in] _name  the locale's name.
 * @return NULL, with errno as it was.
 */
static
void*
d_internal_format_locale_make(
    const char* _name
)
{
    (void)_name;

    return NULL;
}

/**
 * @brief Releases nothing: this build has no locale objects.
 *
 * @param[in] _handle  the object, of which there are none.
 */
static
void
d_internal_format_locale_free(
    void* _handle
)
{
    (void)_handle;

    return;
}

/**
 * @brief Formats a double in the program's locale: this build has no locale
 *        objects.
 *
 * @param[out] _out        the buffer.
 * @param[in]  _capacity   its size.
 * @param[in]  _value      the value; finite.
 * @param[in]  _style      'g', 'f' or 'e'.
 * @param[in]  _precision  the precision.
 * @param[in]  _handle     NULL, as there are no objects.
 * @return what snprintf returned.
 */
static
int
d_internal_format_double(
    char*  _out,
    size_t _capacity,
    double _value,
    char   _style,
    int    _precision,
    void*  _handle
)
{
    (void)_handle;

    return d_internal_format_plain(_out,
                                   _capacity,
                                   _value,
                                   _style,
                                   _precision);
}

#endif  // D_INTERNAL_OSTREAM_FORMAT_LOCALE

#if (D_INTERNAL_FORMAT_SHARED == 1)

// dj_internal_format_c_object
//   the C locale object every C-form double shares: made by the first call
// that needs it, published with a compare-and-swap, never released.
static void* dj_internal_format_c_object = NULL;

#if ( defined(__GNUC__) ||                                                     \
      defined(__clang__) )

/**
 * @brief The published C locale object, read with the compilers' atomic
 *        builtins.
 *
 * @return the object, or NULL while none is published.
 */
static
void*
d_internal_format_c_seen(void)
{
    return __atomic_load_n(&dj_internal_format_c_object,
                           __ATOMIC_ACQUIRE);
}

/**
 * @brief Publishes a C locale object, with the compilers' atomic builtins,
 *        unless one is published already.
 *
 * @param[in] _made  the object to publish; not NULL.
 * @return NULL when _made was published; otherwise the object already there.
 */
static
void*
d_internal_format_c_publish(
    void* _made
)
{
    void* expected = NULL;

    if (__atomic_compare_exchange_n(&dj_internal_format_c_object,
                                    &expected,
                                    _made,
                                    0,
                                    __ATOMIC_ACQ_REL,
                                    __ATOMIC_ACQUIRE))
    {
        return NULL;
    }

    return expected;
}

#else  // the Microsoft compiler's interlocked intrinsics

/**
 * @brief The published C locale object, read with
 *        _InterlockedCompareExchangePointer.
 *
 * @return the object, or NULL while none is published.
 */
static
void*
d_internal_format_c_seen(void)
{
    return _InterlockedCompareExchangePointer(&dj_internal_format_c_object,
                                              NULL,
                                              NULL);
}

/**
 * @brief Publishes a C locale object, with
 *        _InterlockedCompareExchangePointer, unless one is published already.
 *
 * @param[in] _made  the object to publish; not NULL.
 * @return NULL when _made was published; otherwise the object already there.
 */
static
void*
d_internal_format_c_publish(
    void* _made
)
{
    return _InterlockedCompareExchangePointer(&dj_internal_format_c_object,
                                              _made,
                                              NULL);
}

#endif  // __GNUC__ || __clang__

/**
 * @brief The shared C locale object, made and published on first use.
 *
 * @return the object, or NULL when it could not be made.
 *
 * Two threads may both make one; the one whose compare-and-swap loses
 * releases its own and takes the winner's, so exactly one is kept.
 */
static
void*
d_internal_format_c_shared(void)
{
    void* const seen = d_internal_format_c_seen();

    if (seen != NULL)
    {
        return seen;
    }

    void* const made = d_internal_format_locale_make("C");

    if (made == NULL)
    {
        return NULL;
    }

    void* const winner = d_internal_format_c_publish(made);

    if (winner == NULL)
    {
        return made;
    }

    d_internal_format_locale_free(made);

    return winner;
}

/**
 * @brief The C locale object a C-form double is formatted through: the
 *        shared one.
 *
 * @return the object, or NULL when it could not be made.
 */
static
void*
d_internal_format_c_acquire(void)
{
    return d_internal_format_c_shared();
}

/**
 * @brief Gives back what d_internal_format_c_acquire gave: the shared object
 *        is kept.
 *
 * @param[in] _handle  the object.
 */
static
void
d_internal_format_c_release(
    void* _handle
)
{
    (void)_handle;

    return;
}

#else  // !(D_INTERNAL_FORMAT_SHARED == 1)

/**
 * @brief The C locale object a C-form double is formatted through: one made
 *        for the call.
 *
 * @return the object, or NULL where this build makes none or it could not be
 *         made.
 */
static
void*
d_internal_format_c_acquire(void)
{
    return d_internal_format_locale_make("C");
}

/**
 * @brief Releases what d_internal_format_c_acquire made for the call.
 *
 * @param[in] _handle  the object; not NULL.
 */
static
void
d_internal_format_c_release(
    void* _handle
)
{
    d_internal_format_locale_free(_handle);

    return;
}

#endif  // D_INTERNAL_FORMAT_SHARED == 1

/**
 * @brief Formats a double in the C form.
 *
 * @param[out] _out        the buffer.
 * @param[in]  _capacity   its size.
 * @param[in]  _value      the value; finite.
 * @param[in]  _style      'g', 'f' or 'e'.
 * @param[in]  _precision  the precision.
 * @return the length, as snprintf's; negative on failure.
 *
 * Through the C locale object where there is one. Where there is none, or
 * it cannot be made, in the program's locale with its decimal point
 * rewritten: the C form still, though not proof against setlocale.
 */
static
int
d_internal_format_c_form(
    char*  _out,
    size_t _capacity,
    double _value,
    char   _style,
    int    _precision
)
{
    void* const handle = d_internal_format_c_acquire();

    if (handle != NULL)
    {
        const int length = d_internal_format_double(_out,
                                                    _capacity,
                                                    _value,
                                                    _style,
                                                    _precision,
                                                    handle);

        d_internal_format_c_release(handle);

        return length;
    }

    const int length = d_internal_format_double(_out,
                                                _capacity,
                                                _value,
                                                _style,
                                                _precision,
                                                NULL);

    if ( (length < 0) ||
         ((size_t)length >= _capacity) )
    {
        return length;
    }

    return (int)d_internal_format_c_point(_out,
                                          (size_t)length);
}

/*
d_ostream_write_double_l
  Not-a-number and the infinities are spelled here, because C libraries spell
them differently; they are told apart by comparison rather than by isnan and
isinf, whose MinGW macros narrow a double to float on one of their paths. A
finite value is formatted on the stack: snprintf's cost dwarfs the copy, and
the stack holds the longest one.
*/
int32_t
d_ostream_write_double_l(
    struct dj_ostream*              _os,
    double                          _value,
    char                            _style,
    int32_t                         _precision,
    const struct dj_ostream_locale* _locale
)
{
    // the readiness check
    if (d_ostream_write_slow(_os,
                             NULL,
                             0u) == 0)
    {
        return 0;
    }

    if ( ( (_style != 'g')  &&
           (_style != 'f')  &&
           (_style != 'e') ) ||
         ( (_locale != NULL)     &&
           (_locale->is_c == 0)  &&
           (_locale->handle == NULL) ) )
    {
        return d_ostream_fail(_os,
                              D_OSTREAM_INVALID,
                              EINVAL);
    }

    // not-a-number is the one value unequal to itself
    if (_value != _value)
    {
        return d_ostream_write(_os,
                               "nan",
                               3u);
    }

    if ( (_value > DBL_MAX) ||
         (_value < -DBL_MAX) )
    {
        return (_value < 0.0) ? d_ostream_write(_os,
                                                "-inf",
                                                4u)
                              : d_ostream_write(_os,
                                                "inf",
                                                3u);
    }

    const int precision = (_precision < 0)
                              ? 6
                              : ( (_precision > D_INTERNAL_FORMAT_PRECISION_MAX)
                                      ? D_INTERNAL_FORMAT_PRECISION_MAX
                                      : (int)_precision );
    char      text[D_INTERNAL_FORMAT_DOUBLE_MAX];  // filled before it is read
    const int length    = ( (_locale == NULL) ||
                            (_locale->is_c != 0) )
                              ? d_internal_format_c_form(
                                    text,
                                    sizeof(text),
                                    _value,
                                    _style,
                                    precision)
                              : d_internal_format_double(
                                    text,
                                    sizeof(text),
                                    _value,
                                    _style,
                                    precision,
                                    _locale->handle);

    if (length < 0)
    {
        return d_ostream_fail(_os,
                              D_OSTREAM_FAILED,
                              (errno != 0) ? (int32_t)errno : EINVAL);
    }

    if ((size_t)length >= sizeof(text))
    {
        return d_ostream_fail(_os,
                              D_OSTREAM_FAILED,
                              ERANGE);
    }

    return d_ostream_write(_os,
                           text,
                           (size_t)length);
}

/*
d_ostream_write_double
  The C form: d_ostream_write_double_l with no locale.
*/
int32_t
d_ostream_write_double(
    struct dj_ostream* _os,
    double             _value,
    char               _style,
    int32_t            _precision
)
{
    return d_ostream_write_double_l(_os,
                                    _value,
                                    _style,
                                    _precision,
                                    NULL);
}

/**
 * @brief Formats the whole of a printf's output into room the stream gives,
 *        or into the heap when it gives none.
 *
 * @param[in,out] _os      the stream.
 * @param[in]     _format  the format.
 * @param[in]     _args    the values; used once.
 * @param[in]     _length  the length the first pass measured.
 * @return as d_ostream_write().
 *
 * The second pass of an output too large for the first: room for the length
 * and its terminator, then the commit of the length alone, or, from a
 * transport too small to give that room, an allocation exactly as large.
 *
 * The allocation comes from the default memory source: an unset source,
 * resolved, which is what D_CFG_MEM_SOURCE_DEFAULT names. Where that is the
 * null source, every request is refused, and the output fails as any failed
 * allocation does. The release hands back the request's size and alignment,
 * as mem_source.h requires.
 */
static
int32_t
d_internal_format_long_vprintf(
    struct dj_ostream* _os,
    const char*        _format,
    va_list            _args,
    size_t             _length
)
{
    size_t size = 0u;

    // the length and its terminator; a length vsnprintf measured always fits
    if (d_ckd_add(&size,
                  _length,
                  1u))
    {
        return d_ostream_fail(_os,
                              D_OSTREAM_FAILED,
                              ENOMEM);
    }

    char* const room = d_ostream_reserve(_os,
                                         size);

    if (room != NULL)
    {
        (void)vsnprintf(room,
                        size,
                        _format,
                        _args);

        return d_ostream_commit(_os,
                                _length);
    }

    // the length came from vsnprintf's int, so the size fits dj_mem_size
    // at every width it can have
    const struct dj_mem_source unset  = { NULL, NULL };
    const struct dj_mem_source source = d_mem_source_resolve(&unset);
    const dj_mem_size          bytes  = (dj_mem_size)size;
    char* const                heap   =
        (char*)d_mem_source_allocate(&source,
                                     bytes,
                                     0u);

    if (heap == NULL)
    {
        return d_ostream_fail(_os,
                              D_OSTREAM_FAILED,
                              ENOMEM);
    }

    (void)vsnprintf(heap,
                    size,
                    _format,
                    _args);

    const int32_t result = d_ostream_write(_os,
                                           heap,
                                           _length);

    d_mem_source_release(&source,
                         heap,
                         bytes,
                         0u);

    return result;
}

/*
d_ostream_vprintf
  The first pass formats through a copy of the arguments into the window when
it has room worth trying - so most calls are formatted in place and only
committed - or into a stack buffer. Text that did not fit was measured by
that pass, and the second pass formats it, from the original arguments, into
room exactly that large. A window too small to try is never written to, so
nothing past its end is touched; vsnprintf writes its terminator inside the
room it was given, past what is committed.
*/
int32_t
d_ostream_vprintf(
    struct dj_ostream* _os,
    const char*        _format,
    va_list            _args
)
{
    // the readiness check
    if (d_ostream_write_slow(_os,
                             NULL,
                             0u) == 0)
    {
        return 0;
    }

    if (_format == NULL)
    {
        return d_ostream_fail(_os,
                              D_OSTREAM_INVALID,
                              EINVAL);
    }

    const size_t room     = (size_t)(_os->end - _os->cur);
    const int    in_place = (room >= D_INTERNAL_FORMAT_WINDOW_MIN) ? 1 : 0;
    char         stack[D_INTERNAL_FORMAT_STACK];  // filled before it is read
    char* const  target   = (in_place != 0) ? (char*)_os->cur : stack;
    const size_t capacity = (in_place != 0) ? room : sizeof(stack);
    va_list      copy;  // filled before it is read

    va_copy(copy,
            _args);

    const int length = vsnprintf(target,
                                 capacity,
                                 _format,
                                 copy);

    va_end(copy);

    if (length < 0)
    {
        return d_ostream_fail(_os,
                              D_OSTREAM_FAILED,
                              (errno != 0) ? (int32_t)errno : EILSEQ);
    }

    // it fitted: commit it in place, or write it from the stack
    if ((size_t)length < capacity)
    {
        return (in_place != 0)
                   ? d_ostream_commit(_os,
                                      (size_t)length)
                   : d_ostream_write(_os,
                                     stack,
                                     (size_t)length);
    }

    return d_internal_format_long_vprintf(_os,
                                          _format,
                                          _args,
                                          (size_t)length);
}

/*
d_ostream_printf
  Collects the variadic arguments and defers to d_ostream_vprintf.
*/
int32_t
d_ostream_printf(
    struct dj_ostream* _os,
    const char*        _format,
    ...
)
{
    va_list args;  // filled before it is read

    va_start(args,
             _format);

    const int32_t result = d_ostream_vprintf(_os,
                                             _format,
                                             args);

    va_end(args);

    return result;
}

/*
d_ostream_locale_init
  "C" and "POSIX" need no object under any mechanism: the C form is how a
double is written anyway.
*/
int32_t
d_ostream_locale_init(
    struct dj_ostream_locale* _locale,
    const char*               _name
)
{
    if (_locale == NULL)
    {
        errno = EINVAL;

        return 0;
    }

    _locale->handle = NULL;
    _locale->is_c   = 0;

    if (_name == NULL)
    {
        errno = EINVAL;

        return 0;
    }

    if ( (strcmp(_name,
                 "C") == 0) ||
         (strcmp(_name,
                 "POSIX") == 0) )
    {
        _locale->is_c = 1;

        return 1;
    }

    errno = 0;

    void* const made = d_internal_format_locale_make(_name);

    if (made == NULL)
    {
        // a locale the platform lacks, whatever it called it; none at all
        // where the build makes no objects
        if (errno != ENOMEM)
        {
            errno = (D_INTERNAL_FORMAT_OBJECTS == 1)
                        ? ENOENT
                        : D_INTERNAL_FORMAT_ENOTSUP;
        }

        return 0;
    }

    _locale->handle = made;

    return 1;
}

/*
d_ostream_locale_close
  Leaves the locale as a failed init does, so a second close is harmless.
*/
void
d_ostream_locale_close(
    struct dj_ostream_locale* _locale
)
{
    if (_locale == NULL)
    {
        return;
    }

    if (_locale->handle != NULL)
    {
        d_internal_format_locale_free(_locale->handle);
    }

    _locale->handle = NULL;
    _locale->is_c   = 0;

    return;
}

/*
d_ostream_locale_named
  What the build resolved, for a caller deciding whether to offer a choice.
*/
int32_t
d_ostream_locale_named(void)
{
    return (D_INTERNAL_FORMAT_OBJECTS == 1) ? 1 : 0;
}


//==============================================================================
// 1.  GROUPING
//==============================================================================

// the knobs fit their arrays: a longer one is a build error, not a cut text
D_STATIC_ASSERT(sizeof(D_CFG_OSTREAM_FORMAT_POINT) <= D_OSTREAM_GROUPING_TEXT,
                "D_CFG_OSTREAM_FORMAT_POINT is longer than seven bytes");
D_STATIC_ASSERT(sizeof(D_CFG_OSTREAM_FORMAT_SEPARATOR) <=
                    D_OSTREAM_GROUPING_TEXT,
                "D_CFG_OSTREAM_FORMAT_SEPARATOR is longer than seven bytes");
D_STATIC_ASSERT(sizeof(D_CFG_OSTREAM_FORMAT_SIZES) <= D_OSTREAM_GROUPING_TEXT,
                "D_CFG_OSTREAM_FORMAT_SIZES has more than seven groups");

/**
 * @brief The length of the well-formed UTF-8 sequence a text starts with.
 *
 * @param[in] _text  the text, not empty.
 * @param[in] _size  its length.
 * @return 1 to 4, or 0 for a sequence that is not well formed (RFC 3629).
 */
static
size_t
d_internal_grouping_utf8(
    const unsigned char* _text,
    size_t               _size
)
{
    const unsigned char lead = _text[0];
    unsigned char       low  = 0x80u;
    unsigned char       high = 0xBFu;
    size_t              need = 0u;

    // the continuation bytes a lead byte needs, and its second's range
    if (lead < 0x80u)
    {
        return 1u;
    }

    if ( (lead >= 0xC2u) &&
         (lead <= 0xDFu) )
    {
        need = 1u;
    }
    else if ( (lead >= 0xE0u) &&
              (lead <= 0xEFu) )
    {
        need = 2u;
        low  = (lead == 0xE0u) ? 0xA0u : 0x80u;
        high = (lead == 0xEDu) ? 0x9Fu : 0xBFu;
    }
    else if ( (lead >= 0xF0u) &&
              (lead <= 0xF4u) )
    {
        need = 3u;
        low  = (lead == 0xF0u) ? 0x90u : 0x80u;
        high = (lead == 0xF4u) ? 0x8Fu : 0xBFu;
    }
    else
    {
        return 0u;
    }

    if (_size <= need)
    {
        return 0u;
    }

    for (size_t i = 1u; i <= need; ++i)
    {
        if ( (_text[i] < ((i == 1u) ? low : 0x80u)) ||
             (_text[i] > ((i == 1u) ? high : 0xBFu)) )
        {
            return 0u;
        }
    }

    return need + 1u;
}

/**
 * @brief Whether a text may be a record's decimal point or separator.
 *
 * @param[in] _text      the text; NUL-terminated within the record's room.
 * @param[in] _empty_ok  1 when it may be empty.
 * @return 1 or 0.
 *
 * At most seven bytes of well-formed UTF-8, with no control character, and
 * nothing a reader could take for part of a number or a template: a digit,
 * a sign, a quote or a brace.
 */
static
int32_t
d_internal_grouping_text_ok(
    const char* _text,
    int32_t     _empty_ok
)
{
    size_t size = 0u;
    size_t i    = 0u;

    while ( (size < D_OSTREAM_GROUPING_TEXT) &&
            (_text[size] != '\0') )
    {
        ++size;
    }

    if ( (size >= D_OSTREAM_GROUPING_TEXT) ||
         ( (size == 0u) &&
           (_empty_ok == 0) ) )
    {
        return 0;
    }

    while (i < size)
    {
        const unsigned char c      = (unsigned char)_text[i];
        const size_t        length =
            d_internal_grouping_utf8((const unsigned char*)_text + i,
                                     size - i);

        if ( (length == 0u)  ||
             (c < 0x20u)     ||
             (c == 0x7Fu)    ||
             ( (c >= '0') &&
               (c <= '9') )  ||
             (strchr("\"{}+-",
                     (int)c) != NULL) )
        {
            return 0;
        }

        i += length;
    }

    return 1;
}

/**
 * @brief Whether a text may be a record's sizes.
 *
 * @param[in] _sizes  the sizes; NUL-terminated within the record's room.
 * @return 1 or 0.
 */
static
int32_t
d_internal_grouping_sizes_ok(
    const char* _sizes
)
{
    for (size_t i = 0u; i < D_OSTREAM_GROUPING_TEXT; ++i)
    {
        const unsigned char size = (unsigned char)_sizes[i];

        if (size == 0u)
        {
            return 1;
        }

        if (size > D_OSTREAM_GROUPING_STOP)
        {
            return 0;
        }
    }

    return 0;
}

/*
d_ostream_grouping_init
  The knobs, whose sizes the assertions above checked.
*/
void
d_ostream_grouping_init(
    struct dj_ostream_grouping* _grouping
)
{
    if (_grouping == NULL)
    {
        return;
    }

    memset(_grouping,
           0,
           sizeof(*_grouping));
    memcpy(_grouping->decimal_point,
           D_CFG_OSTREAM_FORMAT_POINT,
           sizeof(D_CFG_OSTREAM_FORMAT_POINT));
    memcpy(_grouping->separator,
           D_CFG_OSTREAM_FORMAT_SEPARATOR,
           sizeof(D_CFG_OSTREAM_FORMAT_SEPARATOR));
    memcpy(_grouping->sizes,
           D_CFG_OSTREAM_FORMAT_SIZES,
           sizeof(D_CFG_OSTREAM_FORMAT_SIZES));

    return;
}

/*
d_ostream_grouping_set
  Every text checked first, then copied whole, so a refused record is the
caller's as it was.
*/
int32_t
d_ostream_grouping_set(
    struct dj_ostream_grouping* _grouping,
    const char*                 _point,
    const char*                 _separator,
    const char*                 _sizes
)
{
    if ( (_grouping == NULL)   ||
         (_point == NULL)      ||
         (_separator == NULL)  ||
         (_sizes == NULL) )
    {
        return EINVAL;
    }

    if ( (d_internal_grouping_text_ok(_point,
                                      0) == 0)        ||
         (d_internal_grouping_text_ok(_separator,
                                      1) == 0)        ||
         (d_internal_grouping_sizes_ok(_sizes) == 0)  ||
         (strcmp(_point,
                 _separator) == 0) )
    {
        return EINVAL;
    }

    struct dj_ostream_grouping made;  // filled before it is read
    memset(&made,
           0,
           sizeof(made));
    memcpy(made.decimal_point,
           _point,
           strlen(_point) + 1u);
    memcpy(made.separator,
           _separator,
           strlen(_separator) + 1u);
    memcpy(made.sizes,
           _sizes,
           strlen(_sizes) + 1u);
    *_grouping = made;

    return 0;
}

/**
 * @brief Takes a record from the C library's numeric conventions.
 *
 * @param[out] _grouping  the record.
 * @param[in]  _conv      the conventions; NULL gives the C locale's.
 * @return 0, or ERANGE for texts the record cannot hold.
 *
 * The C library ends its grouping with CHAR_MAX, which is 127 or 255 as
 * char is signed or not; any size from 127 up is the record's STOP, and
 * ends the copy.
 */
static
int32_t
d_internal_grouping_take(
    struct dj_ostream_grouping* _grouping,
    const struct lconv*         _conv
)
{
    const char* point     = ".";
    const char* separator = "";
    const char* sizes     = "";
    size_t      count     = 0u;

    if (_conv != NULL)
    {
        point     = ( (_conv->decimal_point != NULL) &&
                      (_conv->decimal_point[0] != '\0') )
                      ? _conv->decimal_point
                      : ".";
        separator = (_conv->thousands_sep != NULL) ? _conv->thousands_sep : "";
        sizes     = (_conv->grouping != NULL) ? _conv->grouping : "";
    }

    char copied[D_OSTREAM_GROUPING_TEXT] = { 0 };
    // the sizes to the first that stops grouping
    while ( (sizes[count] != '\0') &&
            (count < (D_OSTREAM_GROUPING_TEXT - 1u)) )
    {
        const unsigned char size = (unsigned char)sizes[count];

        copied[count] = (char)( (size >= D_OSTREAM_GROUPING_STOP)
                                    ? D_OSTREAM_GROUPING_STOP
                                    : size );
        ++count;

        if (size >= D_OSTREAM_GROUPING_STOP)
        {
            break;
        }
    }

    copied[count] = '\0';

    if ( (strlen(point) >= D_OSTREAM_GROUPING_TEXT)      ||
         (strlen(separator) >= D_OSTREAM_GROUPING_TEXT)  ||
         ( (sizes[count] != '\0') &&
           ((unsigned char)copied[(count > 0u) ? (count - 1u) : 0u] !=
            D_OSTREAM_GROUPING_STOP) ) )
    {
        return ERANGE;
    }

    return (d_ostream_grouping_set(_grouping,
                                   point,
                                   separator,
                                   copied) == 0)
               ? 0
               : ERANGE;
}

#if (D_INTERNAL_OSTREAM_FORMAT_LOCALE == D_CFG_OSTREAM_FORMAT_LOCALE_POSIX)

/**
 * @brief Takes a record from a named locale's conventions, through a locale
 *        object of its own.
 *
 * @param[out] _grouping  the record.
 * @param[in]  _name      the locale's name.
 * @return 0, or an errno value as d_ostream_grouping_from_locale's.
 *
 * The object is this thread's locale while localeconv reads it, and the
 * thread's own is put back. NetBSD's localeconv_l reads the object itself.
 */
static
int32_t
d_internal_grouping_named(
    struct dj_ostream_grouping* _grouping,
    const char*                 _name
)
{
    const locale_t made = newlocale(LC_NUMERIC_MASK,
                                    _name,
                                    (locale_t)0);

    if (made == (locale_t)0)
    {
        return ENOENT;
    }

#if defined(__NetBSD__)
    const int32_t status = d_internal_grouping_take(_grouping,
                                                    localeconv_l(made));
#else
    const locale_t previous = uselocale(made);
    int32_t        status   = EINVAL;

    if (previous != (locale_t)0)
    {
        status = d_internal_grouping_take(_grouping,
                                          localeconv());
        (void)uselocale(previous);
    }
#endif  // defined(__NetBSD__)

    freelocale(made);

    return status;
}

#elif (D_INTERNAL_OSTREAM_FORMAT_LOCALE == D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS)

/**
 * @brief Takes a record from a named locale's conventions, through a locale
 *        of the thread's own.
 *
 * @param[out] _grouping  the record.
 * @param[in]  _name      the locale's name.
 * @return 0, or an errno value as d_ostream_grouping_from_locale's.
 *
 * The Microsoft CRT's localeconv reads no locale object, so the thread is
 * given a locale of its own for the read and the thread's setting is put
 * back; the program's locale is untouched.
 */
static
int32_t
d_internal_grouping_named(
    struct dj_ostream_grouping* _grouping,
    const char*                 _name
)
{
    char          saved[256];  // filled before it is read
    int32_t       status = ENOENT;
    const int     config = _configthreadlocale(_ENABLE_PER_THREAD_LOCALE);
    const char*   now    = (config == -1) ? NULL : setlocale(LC_NUMERIC,
                                                             NULL);
    const size_t  size   = (now != NULL) ? strlen(now) : sizeof(saved);

    if (size >= sizeof(saved))
    {
        status = (config == -1) ? EINVAL : ERANGE;
    }
    else
    {
        memcpy(saved,
               now,
               size + 1u);

        if (setlocale(LC_NUMERIC,
                      _name) != NULL)
        {
            status = d_internal_grouping_take(_grouping,
                                              localeconv());
            (void)setlocale(LC_NUMERIC,
                            saved);
        }
    }

    if ( (config != -1) &&
         (config != _ENABLE_PER_THREAD_LOCALE) )
    {
        (void)_configthreadlocale(config);
    }

    return status;
}

#else  // D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE

/**
 * @brief Takes no record: this build has no locale objects to read a named
 *        locale through.
 *
 * @param[out] _grouping  the record; untouched.
 * @param[in]  _name      the locale's name.
 * @return D_INTERNAL_FORMAT_ENOTSUP.
 */
static
int32_t
d_internal_grouping_named(
    struct dj_ostream_grouping* _grouping,
    const char*                 _name
)
{
    (void)_grouping;
    (void)_name;

    return D_INTERNAL_FORMAT_ENOTSUP;
}

#endif  // D_INTERNAL_OSTREAM_FORMAT_LOCALE

/*
d_ostream_grouping_from_locale
  "C" and "POSIX" need no locale: their decimal point is '.', and they group
nothing.
*/
int32_t
d_ostream_grouping_from_locale(
    struct dj_ostream_grouping* _grouping,
    const char*                 _name
)
{
    if (_grouping == NULL)
    {
        return EINVAL;
    }

    struct dj_ostream_grouping made;  // filled before it is read
    int32_t                    status = 0;
    if (_name == NULL)
    {
        status = d_internal_grouping_take(&made,
                                          localeconv());
    }
    else if ( (strcmp(_name,
                      "C") == 0) ||
              (strcmp(_name,
                      "POSIX") == 0) )
    {
        status = d_internal_grouping_take(&made,
                                          NULL);
    }
    else
    {
        status = d_internal_grouping_named(&made,
                                           _name);
    }

    if (status == 0)
    {
        *_grouping = made;
    }

    return status;
}

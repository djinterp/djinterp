/*******************************************************************************
* djinterp [option]                                                 option_env.c
*
*   An abstract machine's environment (option_env.h): frames of bindings over
* the option core, reading through scopes, sources and parents to the
* schema's defaults, and binding by value, by text, by script and from
* the environment.
*
*   A binding is a cell, and the core does the work. Adding, finding,
* writing, removing and compacting a binding are d_option_set_add, _find,
* _set, _remove and _compact; what this unit adds is the key - (scope <<
* 32) | (source << 28) | variable - and the text arena, which the core has
* no call for. Text set as text lives in the arena, and since neither
* unbinding nor rebinding gives bytes back, the arena is compacted when it
* fills: every live string slides down in address order, and the generation
* moves so a machine holding pointers into the arena knows.
*
*   A variable's ID names its frame. Bits 20 to 27 are the declaring frame's
* depth and the bits below its index there, so an id is resolved by walking
* up to the frame at that depth, and a frame's declarations can grow while
* frames beneath it hold bindings of theirs.
*
*   A bool can lack its true. A bool's row may list 1 as not built, as
* D_OPTION_ENV_BOOL_CAP_KNOB's does where its knob is 0: a binding of true,
* by value or by text, is then refused as an unbuilt value is.
*
*   Text is read in the C locale's form. Integers are read here, digit by
* digit, so a value means the same everywhere; a real is checked to be in C's
* form and then read by strtod with the locale's decimal point put in, and
* written by snprintf with it taken out.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/option/option_env.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/option/option_env.h"  // corresponding header
// std
#include <errno.h>   // errno, ENOENT, ERANGE
#include <locale.h>  // localeconv, struct lconv
#include <math.h>    // HUGE_VAL
#include <stdio.h>   // snprintf
#include <stdlib.h>  // strtod
#include <string.h>  // memchr, memcpy, memmove, strcmp, strlen, strncmp
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"              // framework root
#include "../../../../inc/djinterp/c/dstdlib.h"               // d_getenv_copy
#include "../../../../inc/djinterp/c/meta/type_info.h"        // D_TYPE_*
#include "../../../../inc/djinterp/c/option/option_common.h"  // d_option_*
#include "../../../../inc/djinterp/c/option/option_set_common.h"  // the set
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t,
                                                       // uintptr_t, INT64_MAX
// the threads' lock, where a build asks for it
#if D_CFG_OPTION_THREADSAFE
    #include "../../../../inc/djinterp/c/sync/datomic.h"  // the sequence
    #include "../../../../inc/djinterp/c/sync/dmutex.h"   // the mutex, a yield
    #include "../../../../inc/djinterp/env/c/env_vendor_attributes.h"  // D_THREAD_LOCAL
#endif  // D_CFG_OPTION_THREADSAFE


// the build's reader (cfg_option_env.h), declared whatever it names
int32_t
D_CFG_OPTION_ENV_GETENV(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
);

// D_INTERNAL_OPTION_ENV_STOCK_REPORT
//   constant: the report the plain imports pass: the stock report
// (option_env_report.c) with D_CFG_OPTION_ENV_IMPORT_REPORT 1, none with 0,
// so a program that never reports links neither it nor the stream's console.
#if D_CFG_OPTION_ENV_IMPORT_REPORT
    #define D_INTERNAL_OPTION_ENV_STOCK_REPORT  d_option_env_report_write
#else
    #define D_INTERNAL_OPTION_ENV_STOCK_REPORT  NULL
#endif

#if RE_STD_HAS_INT64

// D_INTERNAL_OPTION_ENV_DEPTH_SHIFT
//   constant: where an id's depth starts.
#define D_INTERNAL_OPTION_ENV_DEPTH_SHIFT  20u

// D_INTERNAL_OPTION_ENV_LOCAL
//   constant: the mask of an id's index in its frame.
#define D_INTERNAL_OPTION_ENV_LOCAL        0x000FFFFFu

// D_INTERNAL_OPTION_ENV_ID
//   constant: the mask of a whole variable id: depth and index, 28 bits.
#define D_INTERNAL_OPTION_ENV_ID           0x0FFFFFFFu

// D_INTERNAL_OPTION_ENV_MAKE_ID
//   macro: an id from a frame's depth and an index in it.
#define D_INTERNAL_OPTION_ENV_MAKE_ID(depth, index)                            \
    ((((uint32_t)(depth)) << D_INTERNAL_OPTION_ENV_DEPTH_SHIFT) |              \
     ((uint32_t)(index)))

// D_INTERNAL_OPTION_ENV_KEY
//   macro: a binding's key: its scope in the high half; its source, then its
// variable's id, in the low.
#define D_INTERNAL_OPTION_ENV_KEY(scope, source, var)                          \
    ((((uint64_t)(scope)) << 32) |                                             \
     (((uint64_t)(source)) << 28) |                                            \
     ((uint64_t)(var)))

// D_INTERNAL_OPTION_ENV_KEY_VAR
//   macro: a key's variable.
#define D_INTERNAL_OPTION_ENV_KEY_VAR(key)                                     \
    ((uint32_t)((key) & D_INTERNAL_OPTION_ENV_ID))

// D_INTERNAL_OPTION_ENV_KEY_SCOPE
//   macro: a key's scope.
#define D_INTERNAL_OPTION_ENV_KEY_SCOPE(key)                                   \
    ((uint32_t)((key) >> 32))

// D_INTERNAL_OPTION_ENV_KEY_SOURCE
//   macro: a key's source.
#define D_INTERNAL_OPTION_ENV_KEY_SOURCE(key)                                  \
    ((int32_t)(((key) >> 28) & 0x0Fu))

// D_INTERNAL_OPTION_ENV_SCRATCH
//   constant: the bytes a quoted value that is not TEXT, a real's text or an
// environment variable's name is read into.
#define D_INTERNAL_OPTION_ENV_SCRATCH  256

// D_INTERNAL_OPTION_ENV_NAME_MAX
//   constant: the longest name d_option_env_suggest measures.
#define D_INTERNAL_OPTION_ENV_NAME_MAX  63u

// dj_internal_option_env_kind_names
//   variable: the kinds' names, by value.
static const char* const dj_internal_option_env_kind_names[] =
{
    "unknown", "bool", "int", "real", "text", "choice", "flags"
};

// dj_internal_option_env_source_names
//   variable: the sources' names, by value.
static const char* const dj_internal_option_env_source_names[] =
{
    "default", "program", "file", "environment", "command line", "override"
};


//==============================================================================
// 1.  SMALL THINGS
//==============================================================================

// d_option_env_true
//   variable: true, by name, as a capped bool's row lists it unbuilt.
const struct dj_option_env_name d_option_env_true[1] =
{
    { "true", 1 }
};

/**
 * @brief Folds an ASCII letter to lower case, whatever the locale.
 *
 * @param[in] _c  the character.
 * @return the lower-case letter, or _c itself.
 */
static
char
d_internal_option_env_lower(
    char _c
)
{
    return ( (_c >= 'A') &&
             (_c <= 'Z') ) ? (char)(_c - 'A' + 'a') : _c;
}

/**
 * @brief Folds an ASCII letter to upper case, whatever the locale: how an
 *        environment variable's name is made from a setting's.
 *
 * @param[in] _c  the character.
 * @return the upper-case letter, or _c itself.
 */
static
char
d_internal_option_env_upper(
    char _c
)
{
    return ( (_c >= 'a') &&
             (_c <= 'z') ) ? (char)(_c - 'a' + 'A') : _c;
}

/**
 * @brief Whether a character is ASCII white space.
 *
 * @param[in] _c  the character.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_is_space(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\r')  ||
             (_c == '\n')  ||
             (_c == '\f')  ||
             (_c == '\v') ) ? 1 : 0;
}

/**
 * @brief Whether a character may be in a name.
 *
 * @param[in] _c  the character.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_is_name_char(
    char _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '_') ) ? 1 : 0;
}

/**
 * @brief Whether a NUL-terminated text is an identifier: not empty, not
 *        starting with a digit, name characters only.
 *
 * @param[in] _text  the text; may be null.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_is_identifier(
    const char* _text
)
{
    // an empty name, or one starting with a digit, is not an identifier
    if ( (_text == NULL)     ||
         (_text[0] == '\0')  ||
         ( (_text[0] >= '0') &&
           (_text[0] <= '9') ) )
    {
        return 0;
    }

    // every character a name character
    for (; *_text != '\0'; ++_text)
    {
        if (d_internal_option_env_is_name_char(*_text) == 0)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Whether a NUL-terminated name equals a counted one, exactly or
 *        ignoring ASCII case.
 *
 * @param[in] _name    the NUL-terminated name; may be null, which equals
 *                     nothing.
 * @param[in] _text    the counted one.
 * @param[in] _size    its length.
 * @param[in] _folded  1 to ignore case.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_equal(
    const char* _name,
    const char* _text,
    size_t      _size,
    int         _folded
)
{
    size_t i = 0u;

    // no name equals nothing
    if (_name == NULL)
    {
        return 0;
    }

    // byte by byte, folded where asked, to the counted size
    for (; i < _size; ++i)
    {
        if ( (_name[i] == '\0') ||
             ( (_folded != 0)
                   ? (d_internal_option_env_lower(_name[i]) !=
                      d_internal_option_env_lower(_text[i]))
                   : (_name[i] != _text[i]) ) )
        {
            return 0;
        }
    }

    return (_name[i] == '\0') ? 1 : 0;
}

/**
 * @brief Trims ASCII white space from both ends of a counted text.
 *
 * @param[in,out] _text  the text; moved past leading space.
 * @param[in,out] _size  its length; shortened.
 */
static
void
d_internal_option_env_trim(
    const char** _text,
    size_t*      _size
)
{
    // trim the blanks before
    while ( (*_size > 0u) &&
            (d_internal_option_env_is_space(**_text) != 0) )
    {
        ++*_text;
        --*_size;
    }

    // and the blanks after
    while ( (*_size > 0u) &&
            (d_internal_option_env_is_space((*_text)[*_size - 1u]) != 0) )
    {
        --*_size;
    }

    return;
}

/**
 * @brief A frame's ancestor at a depth, or the frame itself.
 *
 * @param[in] _env    the frame.
 * @param[in] _depth  the depth.
 * @return the frame, or null for a depth below the frame's.
 */
static
const struct dj_option_env*
d_internal_option_env_at_depth(
    const struct dj_option_env* _env,
    uint32_t                    _depth
)
{
    // no frame deeper than this one
    if (_depth > _env->depth)
    {
        return NULL;
    }

    // up to the frame at that depth
    for (uint32_t up = _env->depth - _depth; up > 0u; --up)
    {
        _env = _env->parent;
    }

    return _env;
}

/**
 * @brief A variable's declaration by id, from a frame that can see it.
 *
 * @param[in] _env  the frame.
 * @param[in] _var  the id.
 * @return the declaration, or null.
 */
static
const struct dj_option_env_var*
d_internal_option_env_decl(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    // an id with bits outside the id's is no variable
    if ((_var & ~D_INTERNAL_OPTION_ENV_ID) != 0u)
    {
        return NULL;
    }

    const struct dj_option_env* const frame =
        d_internal_option_env_at_depth(
            _env,
            _var >> D_INTERNAL_OPTION_ENV_DEPTH_SHIFT);
    const uint32_t                    index = _var &
                                              D_INTERNAL_OPTION_ENV_LOCAL;

    return ( (frame != NULL) &&
             (index < frame->var_count) ) ? frame->vars[index] : NULL;
}

/**
 * @brief Whether a frame can see a scope: the global one, or one an
 *        ancestor or the frame itself named.
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  the scope's id.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_scope_ok(
    const struct dj_option_env* _env,
    uint32_t                    _scope
)
{
    // the global scope is always fine
    if (_scope == D_OPTION_ENV_GLOBAL)
    {
        return 1;
    }

    const struct dj_option_env* const frame =
        d_internal_option_env_at_depth(
            _env,
            _scope >> D_INTERNAL_OPTION_ENV_DEPTH_SHIFT);
    const uint32_t                    index = _scope &
                                              D_INTERNAL_OPTION_ENV_LOCAL;

    return ( (frame != NULL)                &&
             (index >= 1u)                  &&
             (index <= frame->scope_count)  &&
             ((_scope >> D_INTERNAL_OPTION_ENV_DEPTH_SHIFT) <=
              D_OPTION_ENV_DEPTH_MAX) ) ? 1 : 0;
}

/**
 * @brief Checks a scope and a variable, and gives the declaration.
 *
 * @param[in]  _env    the frame; may be null.
 * @param[in]  _scope  the scope.
 * @param[in]  _var    the variable.
 * @param[out] _decl   its declaration.
 * @return D_OPTION_STATUS_OK, INVALID_ARGUMENT or KEY_ABSENT.
 */
static
int32_t
d_internal_option_env_check(
    const struct dj_option_env*      _env,
    uint32_t                         _scope,
    uint32_t                         _var,
    const struct dj_option_env_var** _decl
)
{
    // a frame is needed
    if (_env == NULL)
    {
        return (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
    }

    *_decl = d_internal_option_env_decl(_env,
                                        _var);

    // a name the frame does not declare, or a scope it cannot see
    if ( (*_decl == NULL) ||
         (d_internal_option_env_scope_ok(_env,
                                         _scope) == 0) )
    {
        return (int32_t)D_OPTION_STATUS_KEY_ABSENT;
    }

    return (int32_t)D_OPTION_STATUS_OK;
}

/**
 * @brief The bytes a kind's binding takes, which is also its alignment.
 *
 * @param[in] _kind  the kind.
 * @return the size.
 */
static
uint32_t
d_internal_option_env_size(
    int32_t _kind
)
{
    switch (_kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            return (uint32_t)sizeof(bool);
        case D_OPTION_ENV_KIND_REAL:
            return (uint32_t)sizeof(double);
        case D_OPTION_ENV_KIND_TEXT:
            return (uint32_t)sizeof(const char*);
        default:
            return (uint32_t)sizeof(int64_t);
    }
}

/**
 * @brief The type descriptor of a kind's binding.
 *
 * @param[in] _kind  the kind.
 * @return the descriptor.
 */
static
dj_type_info16
d_internal_option_env_type(
    int32_t _kind
)
{
    switch (_kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            return (dj_type_info16)D_TYPE_BOOL_();
        case D_OPTION_ENV_KIND_REAL:
            return (dj_type_info16)D_TYPE_DOUBLE_();
        case D_OPTION_ENV_KIND_TEXT:
            return (dj_type_info16)D_TYPE_MAKE_PTR(
                                       D_TYPE_SET_CONST(D_TYPE_CHAR_()),
                                       1);
        default:
            return (dj_type_info16)D_TYPE_LLONG_();
    }
}

/**
 * @brief The kind of the variable a frame's cell binds.
 *
 * @param[in] _env   the frame that holds the cell.
 * @param[in] _cell  the cell.
 * @return the kind, or 0 for a variable it cannot see.
 */
static
int32_t
d_internal_option_env_cell_kind(
    const struct dj_option_env* _env,
    const struct dj_option*     _cell
)
{
    const struct dj_option_env_var* const decl =
        d_internal_option_env_decl(_env,
                                   D_INTERNAL_OPTION_ENV_KEY_VAR(_cell->key));

    return (decl != NULL) ? decl->kind : 0;
}

/**
 * @brief The text a TEXT cell holds.
 *
 * @param[in] _env   the frame.
 * @param[in] _cell  the cell.
 * @return the pointer stored in it.
 */
static
const char*
d_internal_option_env_cell_text(
    const struct dj_option_env* _env,
    const struct dj_option*     _cell
)
{
    const char* text = NULL;

    memcpy(&text,
           _env->set.values + _cell->value_offset,
           sizeof(text));

    return text;
}

/**
 * @brief Whether a source is one a binding can have: PROGRAM to OVERRIDE.
 *
 * @param[in] _source  the source.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_source_ok(
    int32_t _source
)
{
    return ( (_source > D_OPTION_ENV_SOURCE_DEFAULT) &&
             (_source < D_OPTION_ENV_SOURCES) ) ? 1 : 0;
}

// the threads' lock (D_CFG_OPTION_THREADSAFE)
//------------------------------------------------------------------------------
// D_INTERNAL_OPTION_ENV_LOCK
//   constant: the lock built: 0 none, 1 the sequence lock, 2 the mutex.
// D_CFG_OPTION_THREADSAFE, but 1 builds as 2 where the platform has no
// atomics: none of datomic.h's backends, or only its __sync one without GCC's
// builtins.
#if ( (D_CFG_OPTION_THREADSAFE == 1)                    &&                    \
      (!D_ATOMIC_USE_STDATOMIC) && (!D_ATOMIC_USE_GNU)  &&                     \
      (!D_ATOMIC_USE_WINDOWS)                           &&                     \
      ( (!D_ATOMIC_USE_SYNC) || !defined(__GNUC__) ) )
    #define D_INTERNAL_OPTION_ENV_LOCK 2
    #pragma message("D_CFG_OPTION_THREADSAFE 1 builds as 2: no atomics")
#else
    #define D_INTERNAL_OPTION_ENV_LOCK D_CFG_OPTION_THREADSAFE
#endif

#if ( (D_INTERNAL_OPTION_ENV_LOCK != 0) && (!D_THREAD_LOCAL_AVAILABLE) )
    #error "D_CFG_OPTION_THREADSAFE needs thread-local storage"
#endif

#if ( (D_INTERNAL_OPTION_ENV_LOCK == 2)                     &&                \
      (!D_MUTEX_HAS_C11_THREADS) && (!D_MUTEX_HAS_PTHREAD)  &&                 \
      (!D_MUTEX_HAS_WINDOWS_THREADS) )
    #error "D_CFG_OPTION_THREADSAFE 2 needs a mutex: no threads here"
#endif

// D_INTERNAL_OPTION_ENV_TSAN
//   feature: true in a build under ThreadSanitizer, which is told that a
// read under the sequence lock reads what a change may be writing: the read
// is thrown away and run again when it did.
#if defined(__SANITIZE_THREAD__)
    #define D_INTERNAL_OPTION_ENV_TSAN 1
#elif defined(__has_feature)
    #if __has_feature(thread_sanitizer)
        #define D_INTERNAL_OPTION_ENV_TSAN 1
    #endif
#endif

#ifndef D_INTERNAL_OPTION_ENV_TSAN
    #define D_INTERNAL_OPTION_ENV_TSAN 0
#endif

#if ( (D_INTERNAL_OPTION_ENV_LOCK == 1) && D_INTERNAL_OPTION_ENV_TSAN )

// ThreadSanitizer's annotations, from its runtime: the reads between the two
// ignore the race a sequence lock's reader runs by design
void
AnnotateIgnoreReadsBegin(
    const char* _file,
    int         _line
);

void
AnnotateIgnoreReadsEnd(
    const char* _file,
    int         _line
);

    #define D_INTERNAL_OPTION_ENV_RACY_BEGIN()                                 \
        AnnotateIgnoreReadsBegin(__FILE__,                                     \
                                 __LINE__)
    #define D_INTERNAL_OPTION_ENV_RACY_END()                                   \
        AnnotateIgnoreReadsEnd(__FILE__,                                       \
                               __LINE__)
#else
    #define D_INTERNAL_OPTION_ENV_RACY_BEGIN()  ((void)0)
    #define D_INTERNAL_OPTION_ENV_RACY_END()    ((void)0)
#endif  // D_INTERNAL_OPTION_ENV_LOCK == 1 && D_INTERNAL_OPTION_ENV_TSAN

#if (D_INTERNAL_OPTION_ENV_LOCK != 0)

// dj_internal_option_env_held
//   variable: this thread's holds on the lock, so that a call made under it
// (a read inside a change, a change inside a change, or with the mutex
// anything inside anything) holds it again without waiting for itself.
static D_THREAD_LOCAL uint32_t dj_internal_option_env_held = 0u;

#endif  // D_INTERNAL_OPTION_ENV_LOCK != 0

#if (D_INTERNAL_OPTION_ENV_LOCK == 1)

// dj_internal_option_env_sequence
//   variable: the sequence, one for every frame: odd while a change runs,
// moved on by two by each change.
static dj_atomic_uint32 dj_internal_option_env_sequence;

/*
d_internal_option_env_write_begin
  A change begins: it waits for an even sequence and makes it odd in one
step, so changes take turns; then a fence, so a reader that sees anything
the change writes sees the odd sequence too.
*/
static
void
d_internal_option_env_write_begin(void)
{
    uint32_t seen = 0u;
    bool     taken = false;

    // a change inside a change holds the lock it has
    if (dj_internal_option_env_held++ != 0u)
    {
        return;
    }

    // until the sequence is even and this thread makes it odd
    while (!taken)
    {
        seen  = d_atomic_load_uint32_explicit(&dj_internal_option_env_sequence,
                                              D_MEMORY_ORDER_RELAXED);
        taken = ( ((seen & 1u) == 0u) &&
                  (d_atomic_compare_exchange_weak_uint32_explicit(
                       &dj_internal_option_env_sequence,
                       &seen,
                       seen + 1u,
                       D_MEMORY_ORDER_ACQUIRE,
                       D_MEMORY_ORDER_RELAXED)) );

        // another change runs: give it the processor
        if (!taken)
        {
            d_thread_yield();
        }
    }

    d_atomic_thread_fence(D_MEMORY_ORDER_RELEASE);

    return;
}

/*
d_internal_option_env_write_end
  A change ends: its last hold makes the sequence even again, publishing
what it wrote.
*/
static
void
d_internal_option_env_write_end(void)
{
    // the outermost hold lets the lock go
    if (--dj_internal_option_env_held == 0u)
    {
        (void)d_atomic_fetch_add_uint32_explicit(
                  &dj_internal_option_env_sequence,
                  1u,
                  D_MEMORY_ORDER_RELEASE);
    }

    return;
}

/*
d_internal_option_env_read_begin
  A read begins: it waits for an even sequence, no change running, and
gives it back for d_internal_option_env_read_end. Inside a change, the
change's own frames are read as they stand.
*/
static
uint32_t
d_internal_option_env_read_begin(void)
{
    uint32_t seen = 0u;

    // a read inside a change needs no lock of its own
    if (dj_internal_option_env_held != 0u)
    {
        return 0u;
    }

    seen = d_atomic_load_uint32_explicit(&dj_internal_option_env_sequence,
                                         D_MEMORY_ORDER_ACQUIRE);

    // odd: a change runs, so wait for it
    while ((seen & 1u) != 0u)
    {
        d_thread_yield();
        seen = d_atomic_load_uint32_explicit(&dj_internal_option_env_sequence,
                                             D_MEMORY_ORDER_ACQUIRE);
    }

    D_INTERNAL_OPTION_ENV_RACY_BEGIN();

    return seen;
}

/*
d_internal_option_env_read_end
  Whether a read stands: the sequence is still the one it began with, so no
change ran across it. A read that does not stand is thrown away and run
again.
*/
static
bool
d_internal_option_env_read_end(
    uint32_t _seen
)
{
    uint32_t now = 0u;

    // a read inside a change always stands
    if (dj_internal_option_env_held != 0u)
    {
        return true;
    }

    d_atomic_thread_fence(D_MEMORY_ORDER_ACQUIRE);
    now = d_atomic_load_uint32_explicit(&dj_internal_option_env_sequence,
                                        D_MEMORY_ORDER_RELAXED);
    D_INTERNAL_OPTION_ENV_RACY_END();

    return (now == _seen);
}

#elif (D_INTERNAL_OPTION_ENV_LOCK == 2)

// dj_internal_option_env_mutex
//   variable: the mutex, one for every frame, made on first use.
static dj_mutex_t dj_internal_option_env_mutex;

// dj_internal_option_env_once
//   variable: whether the mutex is made.
static dj_once_flag_t dj_internal_option_env_once = D_ONCE_FLAG_INIT;

/*
d_internal_option_env_mutex_make
  Makes the mutex, once.
*/
static
void
d_internal_option_env_mutex_make(void)
{
    (void)d_mutex_init(&dj_internal_option_env_mutex);

    return;
}

/*
d_internal_option_env_write_begin
  A change, or a read, begins: the mutex is locked, unless this thread holds
it already.
*/
static
void
d_internal_option_env_write_begin(void)
{
    // the outermost hold takes the mutex
    if (dj_internal_option_env_held++ == 0u)
    {
        d_call_once(&dj_internal_option_env_once,
                    d_internal_option_env_mutex_make);
        (void)d_mutex_lock(&dj_internal_option_env_mutex);
    }

    return;
}

/*
d_internal_option_env_write_end
  A change, or a read, ends: the last hold unlocks the mutex.
*/
static
void
d_internal_option_env_write_end(void)
{
    // the outermost hold lets the mutex go
    if (--dj_internal_option_env_held == 0u)
    {
        (void)d_mutex_unlock(&dj_internal_option_env_mutex);
    }

    return;
}

/*
d_internal_option_env_read_begin
  A read begins: under the mutex, as a change does.
*/
static
uint32_t
d_internal_option_env_read_begin(void)
{
    d_internal_option_env_write_begin();

    return 0u;
}

/*
d_internal_option_env_read_end
  A read ends, and always stands: nothing changed across it.
*/
static
bool
d_internal_option_env_read_end(
    uint32_t _seen
)
{
    (void)_seen;
    d_internal_option_env_write_end();

    return true;
}

#else

/*
d_internal_option_env_write_begin
  Without a lock, nothing: configure, then run.
*/
static
void
d_internal_option_env_write_begin(void)
{
    return;
}

/*
d_internal_option_env_write_end
  Without a lock, nothing.
*/
static
void
d_internal_option_env_write_end(void)
{
    return;
}

/*
d_internal_option_env_read_begin
  Without a lock, nothing to wait for.
*/
static
uint32_t
d_internal_option_env_read_begin(void)
{
    return 0u;
}

/*
d_internal_option_env_read_end
  Without a lock, every read stands.
*/
static
bool
d_internal_option_env_read_end(
    uint32_t _seen
)
{
    (void)_seen;

    return true;
}

#endif  // D_INTERNAL_OPTION_ENV_LOCK


//==============================================================================
// 2.  THE TEXT ARENA
//==============================================================================

/**
 * @brief Slides every live string in the arena down to its start, and
 *        follows one pointer the caller needs kept.
 *
 * @param[in,out] _env    the frame.
 * @param[in,out] _track  a pointer into the arena to follow, or null; set to
 *                        null when it is in no live string.
 *
 * The live strings are the frame's TEXT bindings that point into the arena,
 * moved in address order so each moves down. Two bindings may share a string;
 * both are pointed at its new place.
 */
static
void
d_internal_option_env_compact_text(
    struct dj_option_env* _env,
    const char**          _track
)
{
    const uintptr_t low   = (uintptr_t)_env->text;
    const uintptr_t high  = low + _env->text_used;
    uintptr_t       done  = 0u;
    int             first = 1;
    size_t          mark  = 0u;
    int             kept  = 0;

    // move the texts down in address order, lowest first
    for (;;)
    {
        const char* next = NULL;

        // the live string with the lowest address not yet moved
        for (uint32_t i = 0u; i < _env->set.count; ++i)
        {
            const struct dj_option* const cell = &_env->set.options[i];
            const char* const             text =
                (d_internal_option_env_cell_kind(_env,
                                                 cell) ==
                 D_OPTION_ENV_KIND_TEXT)
                    ? d_internal_option_env_cell_text(_env,
                                                      cell)
                    : NULL;
            const uintptr_t               at   = (uintptr_t)text;

            if ( (text != NULL)   &&
                 (at >= low)      &&
                 (at < high)      &&
                 ( (first != 0) ||
                   (at > done) )  &&
                 ( (next == NULL) ||
                   (at < (uintptr_t)next) ) )
            {
                next = text;
            }
        }

        // every text moved
        if (next == NULL)
        {
            break;
        }

        const size_t length = strlen(next) + 1u;
        char* const  place  = _env->text + mark;

        // the tracked pointer moves with the string it is in
        if ( (_track != NULL)                         &&
             (*_track != NULL)                        &&
             ((uintptr_t)*_track >= (uintptr_t)next)  &&
             ((uintptr_t)*_track < (uintptr_t)next + length) )
        {
            *_track = place + ((uintptr_t)*_track - (uintptr_t)next);
            kept    = 1;
        }

        memmove(place,
                next,
                length);

        // each text cell, pointed at its new place
        for (uint32_t i = 0u; i < _env->set.count; ++i)
        {
            const struct dj_option* const cell = &_env->set.options[i];

            if ( (d_internal_option_env_cell_kind(_env,
                                                  cell) ==
                  D_OPTION_ENV_KIND_TEXT) &&
                 (d_internal_option_env_cell_text(_env,
                                                  cell) == next) )
            {
                memcpy(_env->set.values + cell->value_offset,
                       &place,
                       sizeof(place));
            }
        }

        done  = (uintptr_t)next;
        first = 0;
        mark += length;
    }

    // a pointer the caller holds into a text moved follows it
    if ( (_track != NULL)             &&
         (*_track != NULL)            &&
         (kept == 0)                  &&
         ((uintptr_t)*_track >= low)  &&
         ((uintptr_t)*_track < high) )
    {
        *_track = NULL;
    }

    _env->text_used = mark;
    ++_env->generation;

    return;
}

/**
 * @brief Room in the arena for some text and its NUL, compacting it first
 *        when it is full.
 *
 * @param[in,out] _env    the frame.
 * @param[in]     _size   the text's length.
 * @param[in,out] _track  as d_internal_option_env_compact_text.
 * @return the room, or null when there is none.
 */
static
char*
d_internal_option_env_alloc(
    struct dj_option_env* _env,
    size_t                _size,
    const char**          _track
)
{
    // no room: compact the texts first
    if (_env->text_capacity - _env->text_used <= _size)
    {
        // under a lock a reader may hold any text, so nothing moves
        if (D_INTERNAL_OPTION_ENV_LOCK == 0)
        {
            d_internal_option_env_compact_text(_env,
                                               _track);
        }

        // still no room
        if (_env->text_capacity - _env->text_used <= _size)
        {
            return NULL;
        }
    }

    char* const room = _env->text + _env->text_used;

    _env->text_used += _size + 1u;

    return room;
}


//==============================================================================
// 3.  SETTING UP
//==============================================================================

/*
d_internal_option_env_init_unlocked
  The work of d_option_env_init, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_init_unlocked(
    struct dj_option_env*            _env,
    struct dj_option*                _options,
    unsigned char*                   _values,
    uint32_t                         _binding_capacity,
    uint32_t                         _value_capacity,
    const struct dj_option_env_var** _vars,
    uint32_t                         _var_capacity,
    char*                            _text,
    size_t                           _text_capacity
)
{
    if ( (_env == NULL)             ||
         ( (_binding_capacity != 0u) &&
           ( (_options == NULL) ||
             (_values == NULL) ) )  ||
         ( (_var_capacity != 0u) &&
           (_vars == NULL) )        ||
         ( (_text_capacity != 0u) &&
           (_text == NULL) ) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    _env->set           = d_option_set_view(_options,
                                            _values,
                                            _binding_capacity,
                                            _value_capacity);
    _env->parent        = NULL;
    _env->vars          = _vars;
    _env->scopes        = NULL;
    _env->name          = NULL;
    _env->text          = _text;
    _env->text_capacity = _text_capacity;
    _env->text_used     = 0u;
    _env->var_count     = 0u;
    _env->var_capacity  = (_var_capacity > D_INTERNAL_OPTION_ENV_LOCAL)
                              ? D_INTERNAL_OPTION_ENV_LOCAL
                              : _var_capacity;
    _env->scope_count   = 0u;
    _env->generation    = 0u;
    _env->depth          = 0u;
    _env->child_count    = 0u;
    _env->reader         = NULL;
    _env->reader_context = NULL;

    return d_option_ok(0u);
}

/*
d_option_env_init
  The bindings are an option set over the caller's two blocks; nothing else
needs more than zeroing.
*/
struct dj_option_result
d_option_env_init(
    struct dj_option_env*            _env,
    struct dj_option*                _options,
    unsigned char*                   _values,
    uint32_t                         _binding_capacity,
    uint32_t                         _value_capacity,
    const struct dj_option_env_var** _vars,
    uint32_t                         _var_capacity,
    char*                            _text,
    size_t                           _text_capacity
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_init_unlocked(_env,
                                                 _options,
                                                 _values,
                                                 _binding_capacity,
                                                 _value_capacity,
                                                 _vars,
                                                 _var_capacity,
                                                 _text,
                                                 _text_capacity);
    d_internal_option_env_write_end();

    return result;
}

/**
 * @brief Whether a value is one of a declaration's names: a choice's, or an
 *        int's named value.
 *
 * @param[in] _var    the declaration.
 * @param[in] _value  the value.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_is_named(
    const struct dj_option_env_var* _var,
    int64_t                         _value
)
{
    // the value is one of the declared names
    for (uint32_t i = 0u;
         ( (_var->names != NULL) &&
           (i < _var->name_count) );
         ++i)
    {
        if (_var->names[i].value == _value)
        {
            return 1;
        }
    }

    return 0;
}

// D_INTERNAL_OPTION_ENV_REFUSABLE
//   constant: the sources a row may refuse: every one but DEFAULT.
#define D_INTERNAL_OPTION_ENV_REFUSABLE                                        \
    ( (D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_OVERRIDE) << 1) -              \
      D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_PROGRAM) )

/**
 * @brief Whether a declaration is well formed: an identifier for a name and
 *        any alias, a known kind, names for a choice or flags, sources it
 *        may refuse, and a default the row itself accepts: an int's within
 *        its range or named.
 *
 * @param[in] _var  the declaration.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_well_formed(
    const struct dj_option_env_var* _var
)
{
    // the name and alias must be identifiers
    if ( (d_internal_option_env_is_identifier(_var->name) == 0)       ||
         ( (_var->alias != NULL) &&
           (d_internal_option_env_is_identifier(_var->alias) == 0) )  ||
         (_var->kind < D_OPTION_ENV_KIND_BOOL)                        ||
         (_var->kind > D_OPTION_ENV_KIND_FLAGS)                       ||
         ( (_var->unbuilt == NULL) &&
           (_var->unbuilt_count != 0u) )                              ||
         ( (_var->names == NULL) &&
           (_var->name_count != 0u) )                                 ||
         ( (_var->refused & ~D_INTERNAL_OPTION_ENV_REFUSABLE) != 0u ) )
    {
        return 0;
    }

    switch (_var->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
        {
            // 0 or 1, and not one its row lists as unbuilt
            for (uint32_t i = 0u; i < _var->unbuilt_count; ++i)
            {
                // a default that is not built is refused
                if (_var->unbuilt[i].value == _var->integer)
                {
                    return 0;
                }
            }

            return ( (_var->integer == 0) ||
                     (_var->integer == 1) ) ? 1 : 0;
        }
        case D_OPTION_ENV_KIND_INT:
            return ( ( (_var->minimum <= _var->integer) &&
                       (_var->integer <= _var->maximum) ) ||
                     (d_internal_option_env_is_named(_var,
                                                     _var->integer) != 0) )
                       ? 1 : 0;
        case D_OPTION_ENV_KIND_CHOICE:
            return d_internal_option_env_is_named(_var,
                                                  _var->integer);
        case D_OPTION_ENV_KIND_FLAGS:
        {
            int64_t mask = 0;

            // the bits every name covers
            for (uint32_t i = 0u;
                 ( (_var->names != NULL) &&
                   (i < _var->name_count) );
                 ++i)
            {
                mask |= _var->names[i].value;
            }

            return ( (_var->names != NULL)     &&
                     (_var->name_count != 0u)  &&
                     ((_var->integer & ~mask) == 0) ) ? 1 : 0;
        }
        default:
            return 1;
    }
}

/**
 * @brief Whether a variable is the one its name finds from the frame: one an
 *        inner declaration hides is not.
 *
 * @param[in] _env  the frame.
 * @param[in] _var  the variable, as d_option_env_var_id gives it.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_visible(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    const struct dj_option_env_var* const decl = d_option_env_var_at(_env,
                                                                     _var);
    const struct dj_option_result         seen =
        (decl != NULL) ? d_option_env_find(_env,
                                           decl->name,
                                           strlen(decl->name))
                       : d_option_fail((int32_t)D_OPTION_STATUS_KEY_ABSENT);

    return ( (seen.is_ok) &&
             (seen.payload.value == _var) ) ? 1 : 0;
}

#if D_CFG_OPTION_ENV_SCOPED_IMPORT

/**
 * @brief The id of a scope a frame along the chain names, when the frame
 *        sees it: a nearer scope of the same name hides it.
 *
 * @param[in] _env    the frame that looks.
 * @param[in] _frame  the frame that names it: _env or an ancestor.
 * @param[in] _index  its place among _frame's scopes.
 * @return the id; D_OPTION_ENV_GLOBAL when hidden.
 */
static
uint32_t
d_internal_option_env_scope_seen(
    const struct dj_option_env* _env,
    const struct dj_option_env* _frame,
    uint32_t                    _index
)
{
    const char* const             name  = _frame->scopes[_index];
    const uint32_t                id    =
        D_INTERNAL_OPTION_ENV_MAKE_ID(_frame->depth,
                                      _index + 1u);
    const struct dj_option_result found = d_option_env_find_scope(_env,
                                                                  name,
                                                                  strlen(name));

    return ( (found.is_ok) &&
             (found.payload.value == id) ) ? id : D_OPTION_ENV_GLOBAL;
}

/**
 * @brief The length of a prefix and the '_' after it, when a name begins
 *        with both, ASCII case aside, as an environment name is made.
 *
 * @param[in] _name    the name.
 * @param[in] _prefix  the prefix.
 * @return the length; 0 when the name does not begin so.
 */
static
size_t
d_internal_option_env_lead(
    const char* _name,
    const char* _prefix
)
{
    size_t at = 0u;

    // the name starts with the prefix, case folded
    for (; _prefix[at] != '\0'; ++at)
    {
        if (d_internal_option_env_upper(_name[at]) !=
            d_internal_option_env_upper(_prefix[at]))
        {
            return 0u;
        }
    }

    return (_name[at] == '_') ? at + 1u : 0u;
}

/**
 * @brief Whether two names make one environment name: alike, ASCII case
 *        aside.
 *
 * @param[in] _a  a name; may be null.
 * @param[in] _b  another; may be null.
 * @return 1 or 0; 0 when either is null.
 */
static
int
d_internal_option_env_same(
    const char* _a,
    const char* _b
)
{
    // no name is the same as nothing
    if ( (_a == NULL) ||
         (_b == NULL) )
    {
        return 0;
    }

    // compare upper-cased, to the first difference
    for (;
         ( (*_a != '\0') &&
           (d_internal_option_env_upper(*_a) ==
            d_internal_option_env_upper(*_b)) );
         ++_a, ++_b)
    {
    }

    return (d_internal_option_env_upper(*_a) ==
            d_internal_option_env_upper(*_b)) ? 1 : 0;
}

/**
 * @brief Whether a variable the frame sees has a name or an alias that
 *        makes the same environment name as a text.
 *
 * @param[in] _env   the frame.
 * @param[in] _text  the text.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_names_any(
    const struct dj_option_env* _env,
    const char*                 _text
)
{
    // any visible variable named the text, by name or alias
    for (uint32_t k = 0u; k < d_option_env_var_count(_env); ++k)
    {
        const uint32_t                        var  = d_option_env_var_id(_env,
                                                                         k);
        const struct dj_option_env_var* const decl = d_option_env_var_at(_env,
                                                                         var);

        if ( (d_internal_option_env_visible(_env,
                                            var) != 0) &&
             ( (d_internal_option_env_same(decl->name,
                                           _text) != 0) ||
               (d_internal_option_env_same(decl->alias,
                                           _text) != 0) ) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a variable the frame sees is named a text, '_' and one of
 *        another variable's names: scope_rest's VAR made again by scope's
 *        REST_VAR.
 *
 * @param[in] _env   the frame.
 * @param[in] _rest  the text: the longer scope's name past the shorter's.
 * @param[in] _decl  the other variable.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_joined(
    const struct dj_option_env*     _env,
    const char*                     _rest,
    const struct dj_option_env_var* _decl
)
{
    // each visible variable's names
    for (uint32_t k = 0u; k < d_option_env_var_count(_env); ++k)
    {
        const uint32_t                        var  = d_option_env_var_id(_env,
                                                                         k);
        const struct dj_option_env_var* const decl = d_option_env_var_at(_env,
                                                                         var);
        const char* const names[2] = { decl->name, decl->alias };

        // the name and the alias
        for (uint32_t n = 0u;
             ( (d_internal_option_env_visible(_env,
                                              var) != 0) &&
               (n < 2u) );
             ++n)
        {
            const size_t lead = (names[n] != NULL)
                ? d_internal_option_env_lead(names[n],
                                             _rest) : 0u;

            // the prefix joined to the declaration's name clashes
            if ( (lead != 0u) &&
                 ( (d_internal_option_env_same(names[n] + lead,
                                               _decl->name) != 0) ||
                   (d_internal_option_env_same(names[n] + lead,
                                               _decl->alias) != 0) ) )
            {
                return 1;
            }
        }
    }

    return 0;
}

/**
 * @brief Whether a scope's name, '_' and a variable's would make another
 *        variable's own name, or the name another scope and variable make:
 *        one environment name for two settings (option_env's decision 47).
 *
 * @param[in] _env    the frame.
 * @param[in] _scope  a scope the frame sees.
 * @return 1 when the scope makes a name twice; 0 otherwise.
 */
static
int
d_internal_option_env_scope_clashes(
    const struct dj_option_env* _env,
    const char*                 _scope
)
{
    // each visible variable's names
    for (uint32_t k = 0u; k < d_option_env_var_count(_env); ++k)
    {
        const uint32_t                        var  = d_option_env_var_id(_env,
                                                                         k);
        const struct dj_option_env_var* const decl = d_option_env_var_at(_env,
                                                                         var);
        const char* const names[2] = { decl->name, decl->alias };

        // the name and the alias
        for (uint32_t n = 0u;
             ( (d_internal_option_env_visible(_env,
                                              var) != 0) &&
               (n < 2u) );
             ++n)
        {
            const size_t lead = (names[n] != NULL)
                ? d_internal_option_env_lead(names[n],
                                             _scope) : 0u;

            // SCOPE_VAR against a variable named scope_var
            if ( (lead != 0u) &&
                 (d_internal_option_env_names_any(_env,
                                                  names[n] + lead) != 0) )
            {
                return 1;
            }
        }
    }

    // each scope each frame sees
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        for (uint32_t i = 0u; i < f->scope_count; ++i)
        {
            const size_t lead =
                (d_internal_option_env_scope_seen(_env,
                                                  f,
                                                  i) !=
                 D_OPTION_ENV_GLOBAL)
                    ? d_internal_option_env_lead(f->scopes[i],
                                                 _scope) : 0u;

            // SCOPE_REST_VAR: scope_rest's VAR against scope's REST_VAR
            for (uint32_t k = 0u;
                 ( (lead != 0u) &&
                   (k < d_option_env_var_count(_env)) );
                 ++k)
            {
                const uint32_t var = d_option_env_var_id(_env,
                                                         k);
                const struct dj_option_env_var* const decl =
                    d_option_env_var_at(_env,
                                        var);

                // a scope's name joined with a variable's would read as another
                if ( (d_internal_option_env_visible(_env,
                                                    var) != 0) &&
                     (d_internal_option_env_joined(_env,
                                                   f->scopes[i] + lead,
                                                   decl) != 0) )
                {
                    return 1;
                }
            }
        }
    }

    return 0;
}

/**
 * @brief Whether any scope the frame sees makes an environment name twice,
 *        so that an import could not tell two settings apart.
 *
 * @param[in] _env  the frame.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_import_clash(
    const struct dj_option_env* _env
)
{
    // each scope each frame sees
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        for (uint32_t i = 0u; i < f->scope_count; ++i)
        {
            // a scope seen whose joined names clash
            if ( (d_internal_option_env_scope_seen(_env,
                                                   f,
                                                   i) !=
                  D_OPTION_ENV_GLOBAL) &&
                 (d_internal_option_env_scope_clashes(_env,
                                                      f->scopes[i]) !=
                  0) )
            {
                return 1;
            }
        }
    }

    return 0;
}

#else

/**
 * @brief Whether any scope the frame sees makes an environment name twice,
 *        in a build without scoped imports, where no import can.
 *
 * @param[in] _env  the frame, unused.
 * @return 0.
 */
static
int
d_internal_option_env_import_clash(
    const struct dj_option_env* _env
)
{
    (void)_env;

    return 0;
}

#endif  // D_CFG_OPTION_ENV_SCOPED_IMPORT

/**
 * @brief Whether a frame itself declares a name, as a name or an alias.
 *
 * @param[in] _env   the frame.
 * @param[in] _name  the name, NUL-terminated; may be null.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_declares(
    const struct dj_option_env* _env,
    const char*                 _name
)
{
    const size_t size = (_name != NULL) ? strlen(_name) : 0u;

    // a variable declared here by the name or alias
    for (uint32_t i = 0u;
         ( (_name != NULL) &&
           (i < _env->var_count) );
         ++i)
    {
        if ( (d_internal_option_env_equal(_env->vars[i]->name,
                                          _name,
                                          size,
                                          0) != 0) ||
             (d_internal_option_env_equal(_env->vars[i]->alias,
                                          _name,
                                          size,
                                          0) != 0) )
        {
            return 1;
        }
    }

    return 0;
}

/*
d_internal_option_env_declare_unlocked
  The work of d_option_env_declare, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_declare_unlocked(
    struct dj_option_env*           _env,
    const struct dj_option_env_var* _var
)
{
    // a frame and a well-formed variable are needed
    if ( (_env == NULL)  ||
         (_var == NULL)  ||
         (d_internal_option_env_well_formed(_var) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a name or alias declared already is refused
    if ( (d_internal_option_env_declares(_env,
                                         _var->name) != 0) ||
         (d_internal_option_env_declares(_env,
                                         _var->alias) != 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    }

    // no room for another variable
    if (_env->var_count >= _env->var_capacity)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_CAPACITY);
    }

    _env->vars[_env->var_count++] = _var;

    // a name a scope already makes, made again, is refused (decision 47)
    if (d_internal_option_env_import_clash(_env) != 0)
    {
        --_env->var_count;

        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    }

    ++_env->generation;

    return d_option_ok(D_INTERNAL_OPTION_ENV_MAKE_ID(_env->depth,
                                                     _env->var_count - 1u));
}

/*
d_option_env_declare
  A declaration is checked whole before it is kept, and its default against
itself: a default the row would refuse is a declaration's bug, found here
rather than at the first read.
*/
struct dj_option_result
d_option_env_declare(
    struct dj_option_env*           _env,
    const struct dj_option_env_var* _var
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_declare_unlocked(_env,
                                                    _var);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_declare_all_unlocked
  The work of d_option_env_declare_all, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_declare_all_unlocked(
    struct dj_option_env*           _env,
    const struct dj_option_env_var* _schema,
    uint32_t                        _count
)
{
    // a frame is needed, and a schema where a count is given
    if ( (_env == NULL) ||
         ( (_schema == NULL) &&
           (_count != 0u) ) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    const uint32_t first = D_INTERNAL_OPTION_ENV_MAKE_ID(_env->depth,
                                                         _env->var_count);

    // declare each variable in turn
    for (uint32_t i = 0u; i < _count; ++i)
    {
        const struct dj_option_result result =
            d_option_env_declare(_env,
                                 &_schema[i]);

        // the first that fails stops the rest
        if (!result.is_ok)
        {
            return result;
        }
    }

    return d_option_ok(first);
}

/*
d_option_env_declare_all
  Row by row, stopping at the first refusal.
*/
struct dj_option_result
d_option_env_declare_all(
    struct dj_option_env*           _env,
    const struct dj_option_env_var* _schema,
    uint32_t                        _count
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_declare_all_unlocked(_env,
                                                        _schema,
                                                        _count);
    d_internal_option_env_write_end();

    return result;
}

/**
 * @brief Whether a row repeats a name an earlier row has.
 *
 * @param[in] _env  the frame.
 * @param[in] _i    the row's index.
 * @return 1 when a name or an alias of row _i is a name or an alias of a row
 *         before it, else 0.
 */
static
int
d_internal_option_env_twice(
    const struct dj_option_env* _env,
    uint32_t                    _i
)
{
    const struct dj_option_env_var* const row = _env->vars[_i];

    // each variable declared before this one
    for (uint32_t j = 0u; j < _i; ++j)
    {
        const struct dj_option_env_var* const before = _env->vars[j];
        const char* const names[2]  = { row->name, row->alias };

        // the name and the alias
        for (size_t k = 0u; k < 2u; ++k)
        {
            const size_t size = (names[k] != NULL) ? strlen(names[k]) : 0u;

            // a name declared twice
            if ( (names[k] != NULL) &&
                 ( (d_internal_option_env_equal(before->name,
                                                names[k],
                                                size,
                                                0) != 0) ||
                   (d_internal_option_env_equal(before->alias,
                                                names[k],
                                                size,
                                                0) != 0) ) )
            {
                return 1;
            }
        }
    }

    return 0;
}

/*
d_internal_option_env_verify_unlocked
  The work of d_option_env_verify, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_verify_unlocked(
    const struct dj_option_env* _env
)
{
    // a frame is needed
    if (_env == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // each variable well formed and declared once
    for (uint32_t i = 0u; i < _env->var_count; ++i)
    {
        if ( (_env->vars[i] == NULL) ||
             (d_internal_option_env_well_formed(_env->vars[i]) == 0) )
        {
            return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
        }

        // a name or alias declared twice
        if (d_internal_option_env_twice(_env,
                                        i) != 0)
        {
            return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
        }
    }

    // each scope an identifier, named once
    for (uint32_t s = 0u; s < _env->scope_count; ++s)
    {
        if (d_internal_option_env_is_identifier(_env->scopes[s]) == 0)
        {
            return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
        }

        // against each scope before it
        for (uint32_t r = 0u; r < s; ++r)
        {
            if (strcmp(_env->scopes[r],
                       _env->scopes[s]) == 0)
            {
                return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
            }
        }
    }

    // one environment name for two settings (decision 47)
    if (d_internal_option_env_import_clash(_env) != 0)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    }

    return d_option_ok(0u);
}

/*
d_option_env_verify
  The frame's own rows, then its scopes, then the names an import would
make: what declaring each row and naming the scopes would have refused.
*/
struct dj_option_result
d_option_env_verify(
    const struct dj_option_env* _env
)
{
    struct dj_option_result result = { 0 };
    uint32_t                seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_verify_unlocked(_env);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_set_scopes_unlocked
  The work of d_option_env_set_scopes, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_scopes_unlocked(
    struct dj_option_env* _env,
    const char* const*    _names,
    uint32_t              _count
)
{
    // a frame is needed, no more scopes than fit, and names for a count
    if ( (_env == NULL)                          ||
         (_count > D_INTERNAL_OPTION_ENV_LOCAL)  ||
         ( (_names == NULL) &&
           (_count != 0u) ) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    const char* const* const before       = _env->scopes;
    const uint32_t           before_count = _env->scope_count;

    _env->scopes      = _names;
    _env->scope_count = _count;

    // one environment name for two settings is refused (decision 47)
    if (d_internal_option_env_import_clash(_env) != 0)
    {
        _env->scopes      = before;
        _env->scope_count = before_count;

        return d_option_fail((int32_t)D_OPTION_STATUS_KEY_DUPLICATE);
    }

    ++_env->generation;

    return d_option_ok(D_INTERNAL_OPTION_ENV_MAKE_ID(_env->depth,
                                                     1u));
}

/*
d_option_env_set_scopes
  Borrowed, and checked for the frame and the count, and, with scoped
imports, for a name two settings would make: then the scopes are as they
were. A scope's name is matched as it is written.
*/
struct dj_option_result
d_option_env_set_scopes(
    struct dj_option_env* _env,
    const char* const*    _names,
    uint32_t              _count
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_scopes_unlocked(_env,
                                                       _names,
                                                       _count);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_set_parent_unlocked
  The work of d_option_env_set_parent, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_parent_unlocked(
    struct dj_option_env* _env,
    struct dj_option_env* _parent
)
{
    // a frame that has children cannot move
    if ( (_env == NULL) ||
         (_env->child_count != 0u) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a parent may not be the frame or below it
    for (const struct dj_option_env* f = _parent; f != NULL; f = f->parent)
    {
        if (f == _env)
        {
            return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
        }
    }

    // no deeper than the deepest frame allowed
    if ( (_parent != NULL) &&
         (_parent->depth >= D_OPTION_ENV_DEPTH_MAX) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_CAPACITY);
    }

    const uint32_t before = d_option_env_generation(_env);

    // the old parent loses a child
    if (_env->parent != NULL)
    {
        --_env->parent->child_count;
    }

    // the new one gains one
    if (_parent != NULL)
    {
        ++_parent->child_count;
    }

    d_option_set_clear(&_env->set);
    _env->text_used  = (D_INTERNAL_OPTION_ENV_LOCK == 0) ? 0u
                                                         : _env->text_used;
    _env->parent     = _parent;
    _env->depth      = (_parent != NULL) ? (_parent->depth + 1u) : 0u;
    _env->generation = before + 1u;

    return d_option_ok(0u);
}

/*
d_option_env_set_parent
  A frame with children is refused: their ids are built on its depth. The
frame's own bindings go - their ids may name the old chain's variables -
and its generation is set above the old chain's sum, so every sum read from
the new chain is above any a cache could hold.
*/
struct dj_option_result
d_option_env_set_parent(
    struct dj_option_env* _env,
    struct dj_option_env* _parent
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_parent_unlocked(_env,
                                                       _parent);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_set_name_unlocked
  The work of d_option_env_set_name, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_name_unlocked(
    struct dj_option_env* _env,
    const char*           _name
)
{
    // a frame is needed, and a name given must be an identifier
    if ( (_env == NULL) ||
         ( (_name != NULL) &&
           (d_internal_option_env_is_identifier(_name) == 0) ) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    _env->name = _name;
    ++_env->generation;

    return d_option_ok(0u);
}

/*
d_option_env_set_name
  Borrowed; an identifier, so a full name - "djin.variable" - can be read
back.
*/
struct dj_option_result
d_option_env_set_name(
    struct dj_option_env* _env,
    const char*           _name
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_name_unlocked(_env,
                                                     _name);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_clear_unlocked
  The work of d_option_env_clear, without the lock.
*/
static
void
d_internal_option_env_clear_unlocked(
    struct dj_option_env* _env
)
{
    // a frame given is cleared
    if (_env != NULL)
    {
        d_option_set_clear(&_env->set);

        // under a lock a reader may hold text, so the arena is not rewound
        if (D_INTERNAL_OPTION_ENV_LOCK == 0)
        {
            _env->text_used = 0u;
        }

        ++_env->generation;
    }

    return;
}

/*
d_option_env_clear
  The bindings and the arena both: nothing in the arena is live without a
binding.
*/
void
d_option_env_clear(
    struct dj_option_env* _env
)
{
    d_internal_option_env_write_begin();
    d_internal_option_env_clear_unlocked(_env);
    d_internal_option_env_write_end();

    return;
}

/*
d_internal_option_env_detach_unlocked
  The work of d_option_env_detach, without the lock.
*/
static
void
d_internal_option_env_detach_unlocked(
    struct dj_option_env* _env
)
{
    // a frame with a parent leaves it
    if ( (_env != NULL) &&
         (_env->parent != NULL) )
    {
        (void)d_option_env_set_parent(_env,
                                      NULL);
    }

    return;
}

/*
d_option_env_detach
  set_parent with no parent; a frame with children of its own stays.
*/
void
d_option_env_detach(
    struct dj_option_env* _env
)
{
    d_internal_option_env_write_begin();
    d_internal_option_env_detach_unlocked(_env);
    d_internal_option_env_write_end();

    return;
}

/*
d_internal_option_env_generation_unlocked
  The work of d_option_env_generation, without the lock.
*/
static
uint32_t
d_internal_option_env_generation_unlocked(
    const struct dj_option_env* _env
)
{
    uint32_t generation = 0u;

    // every frame's generation, up to the root
    for (; _env != NULL; _env = _env->parent)
    {
        generation += _env->generation;
    }

    return generation;
}

/*
d_option_env_generation
  The sum along the chain: any frame's change moves it, and sums of counters
that only rise never come back to a value they had.
*/
uint32_t
d_option_env_generation(
    const struct dj_option_env* _env
)
{
    uint32_t result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_generation_unlocked(_env);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_root_unlocked
  The work of d_option_env_root, without the lock.
*/
static
const struct dj_option_env*
d_internal_option_env_root_unlocked(
    const struct dj_option_env* _env
)
{
    // no frame has no root
    if (_env == NULL)
    {
        return NULL;
    }

    // up to the frame with no parent
    while (_env->parent != NULL)
    {
        _env = _env->parent;
    }

    return _env;
}

/*
d_option_env_root
  The frame with no parent.
*/
const struct dj_option_env*
d_option_env_root(
    const struct dj_option_env* _env
)
{
    const struct dj_option_env* result = NULL;
    uint32_t                    seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_root_unlocked(_env);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_option_env_kind_name
  A table by value.
*/
const char*
d_option_env_kind_name(
    int32_t _kind
)
{
    // a kind out of range has no name
    if ( (_kind < D_OPTION_ENV_KIND_BOOL) ||
         (_kind > D_OPTION_ENV_KIND_FLAGS) )
    {
        return dj_internal_option_env_kind_names[0];
    }

    return dj_internal_option_env_kind_names[_kind];
}

/*
d_option_env_source_name
  A table by value.
*/
const char*
d_option_env_source_name(
    int32_t _source
)
{
    // a source out of range has no name
    if ( (_source < D_OPTION_ENV_SOURCE_DEFAULT) ||
         (_source >= D_OPTION_ENV_SOURCES) )
    {
        return "unknown";
    }

    return dj_internal_option_env_source_names[_source];
}


//==============================================================================
// 4.  FINDING
//==============================================================================

/*
d_internal_option_env_var_count_unlocked
  The work of d_option_env_var_count, without the lock.
*/
static
uint32_t
d_internal_option_env_var_count_unlocked(
    const struct dj_option_env* _env
)
{
    uint32_t count = 0u;

    // every frame's variables, up to the root
    for (; _env != NULL; _env = _env->parent)
    {
        count += _env->var_count;
    }

    return count;
}

/*
d_option_env_var_count
  Every frame's own count, along the chain.
*/
uint32_t
d_option_env_var_count(
    const struct dj_option_env* _env
)
{
    uint32_t result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_var_count_unlocked(_env);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_var_id_unlocked
  The work of d_option_env_var_id, without the lock.
*/
static
uint32_t
d_internal_option_env_var_id_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _index
)
{
    uint32_t total = d_option_env_var_count(_env);

    // the frame that holds the index, nearest first
    for (; _env != NULL; _env = _env->parent)
    {
        const uint32_t base = total - _env->var_count;

        // an index past every variable names none
        if (_index >= total)
        {
            return D_OPTION_ENV_NONE;
        }

        // the index falls in this frame
        if (_index >= base)
        {
            return D_INTERNAL_OPTION_ENV_MAKE_ID(_env->depth,
                                                 _index - base);
        }

        total = base;
    }

    return D_OPTION_ENV_NONE;
}

/*
d_option_env_var_id
  Counted from the root down, found from the frame up: each frame's own
variables are the last of those it can see.
*/
uint32_t
d_option_env_var_id(
    const struct dj_option_env* _env,
    uint32_t                    _index
)
{
    uint32_t result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_var_id_unlocked(_env,
                                                       _index);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_var_index_unlocked
  The work of d_option_env_var_index, without the lock.
*/
static
uint32_t
d_internal_option_env_var_index_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    // a frame is needed, and a variable it knows
    if ( (_env == NULL) ||
         (d_internal_option_env_decl(_env,
                                     _var) == NULL) )
    {
        return D_OPTION_ENV_NONE;
    }

    const struct dj_option_env* const frame =
        d_internal_option_env_at_depth(
            _env,
            _var >> D_INTERNAL_OPTION_ENV_DEPTH_SHIFT);

    return d_option_env_var_count(frame->parent) +
           (_var & D_INTERNAL_OPTION_ENV_LOCAL);
}

/*
d_option_env_var_index
  The declaring frame's own index, after every variable its ancestors have.
*/
uint32_t
d_option_env_var_index(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    uint32_t result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_var_index_unlocked(_env,
                                                          _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_var_at_unlocked
  The work of d_option_env_var_at, without the lock.
*/
static
const struct dj_option_env_var*
d_internal_option_env_var_at_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    return (_env != NULL) ? d_internal_option_env_decl(_env,
                                                       _var) : NULL;
}

/*
d_option_env_var_at
  The declaring frame's row.
*/
const struct dj_option_env_var*
d_option_env_var_at(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    const struct dj_option_env_var* result = NULL;
    uint32_t                        seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_var_at_unlocked(_env,
                                                       _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_var_frame_unlocked
  The work of d_option_env_var_frame, without the lock.
*/
static
const struct dj_option_env*
d_internal_option_env_var_frame_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    // a variable the frame does not know has no frame
    if (d_option_env_var_at(_env,
                            _var) == NULL)
    {
        return NULL;
    }

    return d_internal_option_env_at_depth(
               _env,
               _var >> D_INTERNAL_OPTION_ENV_DEPTH_SHIFT);
}

/*
d_option_env_var_frame
  The ancestor at the id's depth, once the id is known to be good.
*/
const struct dj_option_env*
d_option_env_var_frame(
    const struct dj_option_env* _env,
    uint32_t                    _var
)
{
    const struct dj_option_env* result = NULL;
    uint32_t                    seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_var_frame_unlocked(_env,
                                                          _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_scope_name_unlocked
  The work of d_option_env_scope_name, without the lock.
*/
static
const char*
d_internal_option_env_scope_name_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope
)
{
    // no frame, the global scope or one the frame cannot see has no name
    if ( (_env == NULL)                   ||
         (_scope == D_OPTION_ENV_GLOBAL)  ||
         (d_internal_option_env_scope_ok(_env,
                                         _scope) == 0) )
    {
        return NULL;
    }

    const struct dj_option_env* const frame =
        d_internal_option_env_at_depth(
            _env,
            _scope >> D_INTERNAL_OPTION_ENV_DEPTH_SHIFT);

    return frame->scopes[(_scope & D_INTERNAL_OPTION_ENV_LOCAL) - 1u];
}

/*
d_option_env_scope_name
  The declaring frame's name for it.
*/
const char*
d_option_env_scope_name(
    const struct dj_option_env* _env,
    uint32_t                    _scope
)
{
    const char* result = NULL;
    uint32_t    seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_scope_name_unlocked(_env,
                                                           _scope);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_find_unlocked
  The work of d_option_env_find, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_find_unlocked(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
)
{
    // a frame and a name are both needed
    if ( (_env == NULL) ||
         (_name == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // each frame's variables, nearest first
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        for (uint32_t i = 0u; i < f->var_count; ++i)
        {
            // the name or the alias matches
            if ( (d_internal_option_env_equal(f->vars[i]->name,
                                              _name,
                                              _size,
                                              0) != 0) ||
                 (d_internal_option_env_equal(f->vars[i]->alias,
                                              _name,
                                              _size,
                                              0) != 0) )
            {
                return d_option_ok(D_INTERNAL_OPTION_ENV_MAKE_ID(f->depth,
                                                                 i));
            }
        }
    }

    return d_option_fail((int32_t)D_OPTION_STATUS_KEY_ABSENT);
}

/*
d_option_env_find
  Innermost frame first, by exact name, then alias: a frame's own name hides
an ancestor's. A linear search: names are found when text is read, not when
values are.
*/
struct dj_option_result
d_option_env_find(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
)
{
    struct dj_option_result result = { 0 };
    uint32_t                seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_find_unlocked(_env,
                                                     _name,
                                                     _size);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_find_scope_unlocked
  The work of d_option_env_find_scope, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_find_scope_unlocked(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
)
{
    // a frame and a name are both needed
    if ( (_env == NULL) ||
         (_name == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // each frame's scopes, nearest first
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        for (uint32_t i = 0u; i < f->scope_count; ++i)
        {
            if (d_internal_option_env_equal(f->scopes[i],
                                            _name,
                                            _size,
                                            0) != 0)
            {
                return d_option_ok(D_INTERNAL_OPTION_ENV_MAKE_ID(f->depth,
                                                                 i + 1u));
            }
        }
    }

    return d_option_fail((int32_t)D_OPTION_STATUS_KEY_ABSENT);
}

/*
d_option_env_find_scope
  As d_option_env_find, over the frames' scope names.
*/
struct dj_option_result
d_option_env_find_scope(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
)
{
    struct dj_option_result result = { 0 };
    uint32_t                seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_find_scope_unlocked(_env,
                                                           _name,
                                                           _size);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/**
 * @brief A name with the frame's own name and a '.' taken off its front,
 *        when it has them: "env_printer.style" in the frame env_printer.
 *
 * @param[in]     _env   the frame.
 * @param[in,out] _name  the name; moved past the qualifier.
 * @param[in,out] _size  its length; shortened.
 */
static
void
d_internal_option_env_unqualify(
    const struct dj_option_env* _env,
    const char**                _name,
    size_t*                     _size
)
{
    const size_t own = (_env->name != NULL) ? strlen(_env->name) : 0u;

    // a name that starts with the frame's own name and a dot drops it
    if ( (own != 0u)             &&
         (*_size > own + 1u)     &&
         ((*_name)[own] == '.')  &&
         (memcmp(*_name,
                 _env->name,
                 own) == 0) )
    {
        *_name += own + 1u;
        *_size -= own + 1u;
    }

    return;
}

/*
d_internal_option_env_resolve_unlocked
  The work of d_option_env_resolve, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_resolve_unlocked(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size,
    uint32_t*                   _scope
)
{
    // a frame, a name and a place for the scope are needed
    if ( (_env == NULL)   ||
         (_name == NULL)  ||
         (_scope == NULL) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    d_internal_option_env_unqualify(_env,
                                    &_name,
                                    &_size);
    *_scope = D_OPTION_ENV_GLOBAL;

    const char* const dot = (const char*)memchr(_name,
                                                '.',
                                                _size);

    // a name without a dot is global
    if (dot == NULL)
    {
        return d_option_env_find(_env,
                                 _name,
                                 _size);
    }

    const struct dj_option_result scope =
        d_option_env_find_scope(_env,
                                _name,
                                (size_t)(dot - _name));

    // a scope the frame cannot see
    if (!scope.is_ok)
    {
        return scope;
    }

    *_scope = scope.payload.value;

    return d_option_env_find(_env,
                             dot + 1,
                             _size - (size_t)(dot - _name) - 1u);
}

/*
d_option_env_resolve
  A frame's own name may lead; then a scope's, before the last '.'.
*/
struct dj_option_result
d_option_env_resolve(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size,
    uint32_t*                   _scope
)
{
    struct dj_option_result result = { 0 };
    uint32_t                seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_resolve_unlocked(_env,
                                                        _name,
                                                        _size,
                                                        _scope);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/**
 * @brief The edit distance between a name and a counted text, ignoring
 *        ASCII case, a swap of two neighbours counting one, capped.
 *
 * @param[in] _name  the name, NUL-terminated.
 * @param[in] _text  the text.
 * @param[in] _size  its length.
 * @return the distance; 9 for either longer than 63 characters.
 *
 * The optimal string alignment distance, over three rows of a table rather
 * than all of it.
 */
static
uint32_t
d_internal_option_env_distance(
    const char* _name,
    const char* _text,
    size_t      _size
)
{
    const size_t length = strlen(_name);
    uint32_t     rows[3][D_INTERNAL_OPTION_ENV_NAME_MAX + 2u] = { 0 };

    // names too long to measure are far apart
    if ( (length > D_INTERNAL_OPTION_ENV_NAME_MAX) ||
         (_size > D_INTERNAL_OPTION_ENV_NAME_MAX) )
    {
        return 9u;
    }

    // the first row: the cost of inserting each character
    for (size_t j = 0u; j <= _size; ++j)
    {
        rows[1][j] = (uint32_t)j;
    }

    // each row from the last two
    for (size_t i = 1u; i <= length; ++i)
    {
        uint32_t* const two  = rows[(i + 2u) % 3u];
        uint32_t* const one  = rows[i % 3u];
        uint32_t* const here = rows[(i + 1u) % 3u];
        const char      a    = d_internal_option_env_lower(_name[i - 1u]);

        here[0] = (uint32_t)i;

        // each column, the cheapest edit
        for (size_t j = 1u; j <= _size; ++j)
        {
            const char     b    = d_internal_option_env_lower(_text[j - 1u]);
            const uint32_t cost = (a == b) ? 0u : 1u;
            uint32_t       best = one[j - 1u] + cost;

            best = (one[j] + 1u < best) ? (one[j] + 1u) : best;
            best = (here[j - 1u] + 1u < best) ? (here[j - 1u] + 1u) : best;

            // a swap of the two last characters of each
            if ( (i > 1u)                                           &&
                 (j > 1u)                                           &&
                 (a == d_internal_option_env_lower(_text[j - 2u]))  &&
                 (d_internal_option_env_lower(_name[i - 2u]) == b)  &&
                 (two[j - 2u] + 1u < best) )
            {
                best = two[j - 2u] + 1u;
            }

            here[j] = best;
        }
    }

    return rows[(length + 1u) % 3u][_size];
}

/**
 * @brief The nearest of a frame chain's variable names and aliases, or of
 *        its scope names, to a counted text.
 *
 * @param[in] _env     the frame.
 * @param[in] _text    the text.
 * @param[in] _size    its length.
 * @param[in] _scopes  1 for the scope names, 0 for the variables'.
 * @return the nearest name within the threshold, or null.
 */
static
const char*
d_internal_option_env_nearest(
    const struct dj_option_env* _env,
    const char*                 _text,
    size_t                      _size,
    int                         _scopes
)
{
    const uint32_t limit = (_size <= 3u) ? 1u : 2u;
    const char*    best  = NULL;
    uint32_t       most  = limit + 1u;

    // each frame's names, nearest first
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        const uint32_t count = (_scopes != 0) ? f->scope_count
                                              : (2u * f->var_count);

        // each name, scopes or variables
        for (uint32_t i = 0u; i < count; ++i)
        {
            const char* const name =
                (_scopes != 0)   ? f->scopes[i]
                : ((i % 2u) == 0u) ? f->vars[i / 2u]->name
                : f->vars[i / 2u]->alias;
            const uint32_t    distance =
                (name != NULL)
                    ? d_internal_option_env_distance(name,
                                                     _text,
                                                     _size)
                    : 9u;

            // the nearest so far
            if (distance < most)
            {
                best = name;
                most = distance;
            }
        }
    }

    return best;
}

/*
d_option_env_distance
  The internal measure, for a caller that ranks names of its own.
*/
uint32_t
d_option_env_distance(
    const char* _name,
    const char* _text,
    size_t      _size
)
{
    // no name, or a text missing for a size, is far from anything
    if ( (_name == NULL) ||
         ( (_text == NULL) &&
           (_size != 0u) ) )
    {
        return 9u;
    }

    return d_internal_option_env_distance(_name,
                                          _text,
                                          _size);
}

/*
d_internal_option_env_suggest_unlocked
  The work of d_option_env_suggest, without the lock.
*/
static
const char*
d_internal_option_env_suggest_unlocked(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
)
{
    // a frame and a name are both needed
    if ( (_env == NULL) ||
         (_name == NULL) )
    {
        return NULL;
    }

    d_internal_option_env_unqualify(_env,
                                    &_name,
                                    &_size);

    const char* const dot = (const char*)memchr(_name,
                                                '.',
                                                _size);

    // a scope the frame cannot see is what is suggested for
    if ( (dot != NULL) &&
         (!d_option_env_find_scope(_env,
                                   _name,
                                   (size_t)(dot - _name)).is_ok) )
    {
        return d_internal_option_env_nearest(_env,
                                             _name,
                                             (size_t)(dot - _name),
                                             1);
    }

    // else the variable after the scope
    if (dot != NULL)
    {
        _size -= (size_t)(dot - _name) + 1u;
        _name  = dot + 1;
    }

    return d_internal_option_env_nearest(_env,
                                         _name,
                                         _size,
                                         0);
}

/*
d_option_env_suggest
  The part of the name that fails is the one measured: the scope before a
'.', when it is unknown, else the variable.
*/
const char*
d_option_env_suggest(
    const struct dj_option_env* _env,
    const char*                 _name,
    size_t                      _size
)
{
    const char* result = NULL;
    uint32_t    seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_suggest_unlocked(_env,
                                                        _name,
                                                        _size);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}


//==============================================================================
// 5.  READING
//==============================================================================

/**
 * @brief Reads a cell into a value, by the variable's kind.
 *
 * @param[in]  _env    the frame that holds the cell.
 * @param[in]  _cell   the cell.
 * @param[out] _value  the value; its kind already set.
 */
static
void
d_internal_option_env_read(
    const struct dj_option_env* _env,
    const struct dj_option*     _cell,
    struct dj_option_env_value* _value
)
{
    const unsigned char* const slot = _env->set.values + _cell->value_offset;

    switch (_value->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
        {
            bool flag = false;

            memcpy(&flag,
                   slot,
                   sizeof(flag));
            _value->integer = flag ? 1 : 0;
            break;
        }
        case D_OPTION_ENV_KIND_REAL:
            memcpy(&_value->real,
                   slot,
                   sizeof(_value->real));
            break;
        case D_OPTION_ENV_KIND_TEXT:
            memcpy(&_value->text,
                   slot,
                   sizeof(_value->text));
            break;
        default:
            memcpy(&_value->integer,
                   slot,
                   sizeof(_value->integer));
            break;
    }

    _value->bound  = 1;
    _value->source = D_INTERNAL_OPTION_ENV_KEY_SOURCE(_cell->key);
    _value->depth  = _env->depth;

    return;
}

/**
 * @brief Whether a cell bears on a variable in a scope: it binds the
 *        variable there, or globally.
 *
 * @param[in] _cell   the cell.
 * @param[in] _scope  the scope.
 * @param[in] _var    the variable.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_bears(
    const struct dj_option* _cell,
    uint32_t                _scope,
    uint32_t                _var
)
{
    const uint32_t scope = D_INTERNAL_OPTION_ENV_KEY_SCOPE(_cell->key);

    return ( (D_INTERNAL_OPTION_ENV_KEY_VAR(_cell->key) == _var) &&
             ( (scope == _scope) ||
               (scope == D_OPTION_ENV_GLOBAL) ) ) ? 1 : 0;
}

/**
 * @brief Whether one binding outranks another: higher standing; then, of
 *        equal standing, the deeper frame - the inner one - and in one
 *        frame the scoped binding.
 *
 * @param[in] _a        the one.
 * @param[in] _a_depth  its frame's depth.
 * @param[in] _b        the other.
 * @param[in] _b_depth  its frame's depth.
 * @return 1 when _a outranks _b.
 */
static
int
d_internal_option_env_outranks(
    const struct dj_option* _a,
    uint32_t                _a_depth,
    const struct dj_option* _b,
    uint32_t                _b_depth
)
{
    const int32_t a_source = D_INTERNAL_OPTION_ENV_KEY_SOURCE(_a->key);
    const int32_t b_source = D_INTERNAL_OPTION_ENV_KEY_SOURCE(_b->key);

    // a later source outranks an earlier one
    if (a_source != b_source)
    {
        return (a_source > b_source) ? 1 : 0;
    }

    // at one source, a deeper frame outranks a shallower
    if (_a_depth != _b_depth)
    {
        return (_a_depth > _b_depth) ? 1 : 0;
    }

    return ( (D_INTERNAL_OPTION_ENV_KEY_SCOPE(_a->key) !=
              D_OPTION_ENV_GLOBAL) &&
             (D_INTERNAL_OPTION_ENV_KEY_SCOPE(_b->key) ==
              D_OPTION_ENV_GLOBAL) ) ? 1 : 0;
}

/**
 * @brief The binding in force for a variable in a scope, through the chain.
 *
 * @param[in]  _env    the frame.
 * @param[in]  _scope  the scope.
 * @param[in]  _var    the variable.
 * @param[out] _frame  the frame that holds it.
 * @return the cell, or null when nothing binds the variable there.
 */
static
const struct dj_option*
d_internal_option_env_in_force(
    const struct dj_option_env*  _env,
    uint32_t                     _scope,
    uint32_t                     _var,
    const struct dj_option_env** _frame
)
{
    const struct dj_option* best = NULL;

    // the binding that wins, over every frame
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        // each binding of the frame
        for (uint32_t i = 0u; i < f->set.count; ++i)
        {
            const struct dj_option* const cell = &f->set.options[i];

            // a binding for the variable that outranks the best so far
            if ( (d_internal_option_env_bears(cell,
                                              _scope,
                                              _var) != 0) &&
                 ( (best == NULL) ||
                   (d_internal_option_env_outranks(cell,
                                                   f->depth,
                                                   best,
                                                   (*_frame)->depth) != 0) ) )
            {
                best    = cell;
                *_frame = f;
            }
        }
    }

    return best;
}

/**
 * @brief A variable's default as a value.
 *
 * @param[in]  _decl   the declaration.
 * @param[out] _value  the value.
 */
static
void
d_internal_option_env_default(
    const struct dj_option_env_var* _decl,
    struct dj_option_env_value*     _value
)
{
    _value->text    = _decl->text;
    _value->integer = _decl->integer;
    _value->real    = _decl->real;
    _value->kind    = _decl->kind;
    _value->bound   = 0;
    _value->source  = D_OPTION_ENV_SOURCE_DEFAULT;
    _value->depth   = D_OPTION_ENV_NONE;

    return;
}

/**
 * @brief A choice's value, or an int's, with its name for text where it has
 *        one; an int's value with no name has no text.
 *
 * @param[in]     _decl   the declaration.
 * @param[in,out] _value  the value.
 */
static
void
d_internal_option_env_name_value(
    const struct dj_option_env_var* _decl,
    struct dj_option_env_value*     _value
)
{
    // only choices and ints have named values
    if ( (_decl->kind != D_OPTION_ENV_KIND_CHOICE) &&
         (_decl->kind != D_OPTION_ENV_KIND_INT) )
    {
        return;
    }

    _value->text = NULL;

    // the name the value is known by
    for (uint32_t i = 0u; i < _decl->name_count; ++i)
    {
        if (_decl->names[i].value == _value->integer)
        {
            _value->text = _decl->names[i].name;
            break;
        }
    }

    return;
}

/*
d_internal_option_env_get_unlocked
  The work of d_option_env_get, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_get_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_value* _value
)
{
    const struct dj_option_env_var* decl  = NULL;
    const struct dj_option_env*     frame = NULL;

    // a place for the value is needed
    if (_value == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    const int32_t status = d_internal_option_env_check(_env,
                                                       _scope,
                                                       _var,
                                                       &decl);

    // a variable the frame cannot answer for
    if (status != (int32_t)D_OPTION_STATUS_OK)
    {
        return d_option_fail(status);
    }

    const struct dj_option* const cell = d_internal_option_env_in_force(_env,
                                                                        _scope,
                                                                        _var,
                                                                        &frame);

    d_internal_option_env_default(decl,
                                  _value);

    // a bound value is read, else the default stands
    if (cell != NULL)
    {
        d_internal_option_env_read(frame,
                                   cell,
                                   _value);
    }

    d_internal_option_env_name_value(decl,
                                     _value);

    return d_option_ok(_var);
}

/*
d_option_env_get
  The binding in force, read by the declaration's kind; the default when
there is none. A choice's text is its name, found here so every reader has
it.
*/
struct dj_option_result
d_option_env_get(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_value* _value
)
{
    struct dj_option_result result = { 0 };
    uint32_t                seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_get_unlocked(_env,
                                                    _scope,
                                                    _var,
                                                    _value);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_bool_unlocked
  The work of d_option_env_bool, without the lock.
*/
static
bool
d_internal_option_env_bool_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    struct dj_option_env_value value = { 0 };

    return ( (d_option_env_get(_env,
                               _scope,
                               _var,
                               &value).is_ok)        &&
             (value.kind == D_OPTION_ENV_KIND_BOOL)  &&
             (value.integer != 0) );
}

/*
d_option_env_bool
  As d_option_env_get, one member.
*/
bool
d_option_env_bool(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    bool     result = false;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_bool_unlocked(_env,
                                                     _scope,
                                                     _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_int_unlocked
  The work of d_option_env_int, without the lock.
*/
static
int64_t
d_internal_option_env_int_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    struct dj_option_env_value value = { 0 };

    if ( (!d_option_env_get(_env,
                            _scope,
                            _var,
                            &value).is_ok)       ||
         (value.kind == D_OPTION_ENV_KIND_BOOL)  ||
         (value.kind == D_OPTION_ENV_KIND_REAL)  ||
         (value.kind == D_OPTION_ENV_KIND_TEXT) )
    {
        return 0;
    }

    return value.integer;
}

/*
d_option_env_int
  As d_option_env_get, one member; 0 for REAL, TEXT and BOOL.
*/
int64_t
d_option_env_int(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    int64_t  result = 0;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_int_unlocked(_env,
                                                    _scope,
                                                    _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_real_unlocked
  The work of d_option_env_real, without the lock.
*/
static
double
d_internal_option_env_real_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    struct dj_option_env_value value = { 0 };

    return ( (d_option_env_get(_env,
                               _scope,
                               _var,
                               &value).is_ok) &&
             (value.kind == D_OPTION_ENV_KIND_REAL) )
               ? value.real
               : 0.0;
}

/*
d_option_env_real
  As d_option_env_get, one member; 0 for the other kinds.
*/
double
d_option_env_real(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    double   result = 0.0;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_real_unlocked(_env,
                                                     _scope,
                                                     _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_text_unlocked
  The work of d_option_env_text, without the lock.
*/
static
const char*
d_internal_option_env_text_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    struct dj_option_env_value value = { 0 };

    return ( (d_option_env_get(_env,
                               _scope,
                               _var,
                               &value).is_ok) &&
             ( (value.kind == D_OPTION_ENV_KIND_TEXT)    ||
               (value.kind == D_OPTION_ENV_KIND_CHOICE)  ||
               (value.kind == D_OPTION_ENV_KIND_INT) ) )
               ? value.text
               : NULL;
}

/*
d_option_env_text
  As d_option_env_get, one member; a choice's name, or an int's where its
  value has one; null for the rest.
*/
const char*
d_option_env_text(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    const char* result = NULL;
    uint32_t    seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_text_unlocked(_env,
                                                     _scope,
                                                     _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_source_unlocked
  The work of d_option_env_source, without the lock.
*/
static
int32_t
d_internal_option_env_source_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    struct dj_option_env_value value = { 0 };

    return d_option_env_get(_env,
                            _scope,
                            _var,
                            &value).is_ok ? value.source
                                                              : -1;
}

/*
d_option_env_source
  As d_option_env_get, the source alone.
*/
int32_t
d_option_env_source(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    int32_t  result = 0;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_source_unlocked(_env,
                                                       _scope,
                                                       _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_is_bound_unlocked
  The work of d_option_env_is_bound, without the lock.
*/
static
bool
d_internal_option_env_is_bound_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    const struct dj_option_env_var* decl = NULL;

    // a variable the frame cannot answer for is not bound
    if (d_internal_option_env_check(_env,
                                    _scope,
                                    _var,
                                    &decl) !=
        (int32_t)D_OPTION_STATUS_OK)
    {
        return false;
    }

    // a binding of this variable in this scope, in this frame
    for (uint32_t i = 0u; i < _env->set.count; ++i)
    {
        const uint64_t key = _env->set.options[i].key;

        if ( (D_INTERNAL_OPTION_ENV_KEY_VAR(key) == _var) &&
             (D_INTERNAL_OPTION_ENV_KEY_SCOPE(key) == _scope) )
        {
            return true;
        }
    }

    return false;
}

/*
d_option_env_is_bound
  This frame's cells for the exact scope, any source.
*/
bool
d_option_env_is_bound(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var
)
{
    bool     result = false;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_is_bound_unlocked(_env,
                                                         _scope,
                                                         _var);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_scope_is_bound_unlocked
  The work of d_option_env_scope_is_bound, without the lock.
*/
static
bool
d_internal_option_env_scope_is_bound_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope
)
{
    // each binding of each frame
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        for (uint32_t i = 0u; i < f->set.count; ++i)
        {
            // a binding in the scope
            if (D_INTERNAL_OPTION_ENV_KEY_SCOPE(f->set.options[i].key) ==
                _scope)
            {
                return true;
            }
        }
    }

    return false;
}

/*
d_option_env_scope_is_bound
  The scope is the high half of every key, so this is a scan of each frame's
cells; scope 0 is bound wherever anything is.
*/
bool
d_option_env_scope_is_bound(
    const struct dj_option_env* _env,
    uint32_t                    _scope
)
{
    bool     result = false;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_scope_is_bound_unlocked(_env,
                                                               _scope);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/**
 * @brief Puts one layer into a list kept in rank order, the list's last
 *        falling off when it is full.
 *
 * @param[in,out] _layers    the list.
 * @param[in]     _count     the layers in it.
 * @param[in]     _capacity  its room.
 * @param[in]     _layer     the new one.
 * @param[in]     _cell      its cell, for its rank.
 * @param[in,out] _cells     the cells of the layers in the list.
 */
static
void
d_internal_option_env_insert_layer(
    struct dj_option_env_layer*       _layers,
    size_t                            _count,
    size_t                            _capacity,
    const struct dj_option_env_layer* _layer,
    const struct dj_option*           _cell,
    const struct dj_option**          _cells
)
{
    size_t at = (_count < _capacity) ? _count : _capacity;

    // past every layer it does not outrank
    while ( (at > 0u) &&
            (d_internal_option_env_outranks(_cell,
                                            _layer->frame->depth,
                                            _cells[at - 1u],
                                            _layers[at - 1u].frame->depth)
             != 0) )
    {
        --at;
    }

    // no room for another layer
    if (at >= _capacity)
    {
        return;
    }

    const size_t moved = ( (_count < _capacity) ? _count : (_capacity - 1u) )
                         - at;

    memmove(&_layers[at + 1u],
            &_layers[at],
            moved * sizeof(*_layers));
    memmove(&_cells[at + 1u],
            &_cells[at],
            moved * sizeof(*_cells));
    _layers[at] = *_layer;
    _cells[at]  = _cell;

    return;
}

/*
d_internal_option_env_layers_unlocked
  The work of d_option_env_layers, without the lock.
*/
static
size_t
d_internal_option_env_layers_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_layer* _layers,
    size_t                      _capacity
)
{
    const struct dj_option_env_var* decl = NULL;
    const struct dj_option*         cells[64] = { 0 };
    size_t                          count    = 0u;
    const size_t                    capacity = (_capacity < 64u) ? _capacity
                                                                 : 64u;

    // a variable the frame answers for, and room for a count
    if ( (d_internal_option_env_check(_env,
                                      _scope,
                                      _var,
                                      &decl) !=
          (int32_t)D_OPTION_STATUS_OK) ||
         ( (_layers == NULL) &&
           (_capacity != 0u) ) )
    {
        return (size_t)-1;
    }

    // each binding of each frame
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        for (uint32_t i = 0u; i < f->set.count; ++i)
        {
            const struct dj_option* const cell = &f->set.options[i];
            struct dj_option_env_layer    layer = { 0 };

            // bindings of other variables are skipped
            if (d_internal_option_env_bears(cell,
                                            _scope,
                                            _var) == 0)
            {
                continue;
            }

            layer.frame = f;
            layer.scope = D_INTERNAL_OPTION_ENV_KEY_SCOPE(cell->key);
            layer.shown = 0;
            layer.knob  = NULL;
            d_internal_option_env_default(decl,
                                          &layer.value);
            d_internal_option_env_read(f,
                                       cell,
                                       &layer.value);
            d_internal_option_env_name_value(decl,
                                             &layer.value);
            d_internal_option_env_insert_layer(_layers,
                                               count,
                                               capacity,
                                               &layer,
                                               cell,
                                               cells);
            ++count;
        }
    }

    // the default, under them all: its declaring frame, and its knob
    if (count < capacity)
    {
        _layers[count].frame = d_option_env_var_frame(_env,
                                                      _var);
        _layers[count].scope = D_OPTION_ENV_GLOBAL;
        _layers[count].shown = 0;
        _layers[count].knob  = decl->knob;
        d_internal_option_env_default(decl,
                                      &_layers[count].value);
        d_internal_option_env_name_value(decl,
                                         &_layers[count].value);
    }

    ++count;

    // the winning layer is shown
    if (capacity > 0u)
    {
        _layers[0].shown = 1;
    }

    return count;
}

/*
d_option_env_layers
  Every bearing cell of the chain, put in rank order as it is found; the
ranking is the one d_option_env_get applies, so the first is the one in
force. The cells of the listed layers are kept beside them, on the stack, so
ranks are compared exactly; past 64 layers the list keeps the top 64. The
default comes last, below every binding, so a variable nothing binds has one
layer, and it is the one in force.
*/
size_t
d_option_env_layers(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_layer* _layers,
    size_t                      _capacity
)
{
    size_t   result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_layers_unlocked(_env,
                                                       _scope,
                                                       _var,
                                                       _layers,
                                                       _capacity);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}


//==============================================================================
// 6.  BINDING BY VALUE
//==============================================================================

/**
 * @brief Whether a variable accepts an integer: an INT in its range or among
 *        its named values, a CHOICE among its names, FLAGS among its bits; a
 *        value ruled but not built is refused by name.
 *
 * @param[in] _decl     the declaration.
 * @param[in] _integer  the value.
 * @return D_OPTION_STATUS_OK, INVALID_ARGUMENT or POLICY_REJECTED.
 */
static
int32_t
d_internal_option_env_accepts(
    const struct dj_option_env_var* _decl,
    int64_t                         _integer
)
{
    int64_t mask    = 0;
    int64_t unbuilt = 0;

    // a bool: any value, but one its row lists as unbuilt
    if (_decl->kind == D_OPTION_ENV_KIND_BOOL)
    {
        // a value whose name is not built is refused
        for (uint32_t i = 0u; i < _decl->unbuilt_count; ++i)
        {
            if (_decl->unbuilt[i].value == _integer)
            {
                return (int32_t)D_OPTION_STATUS_POLICY_REJECTED;
            }
        }

        return (int32_t)D_OPTION_STATUS_OK;
    }

    // an int must fall within its range or be named
    if (_decl->kind == D_OPTION_ENV_KIND_INT)
    {
        // within the range, or named; an unbuilt name's value is refused
        if ( ( (_integer >= _decl->minimum) &&
               (_integer <= _decl->maximum) ) ||
             (d_internal_option_env_is_named(_decl,
                                             _integer) != 0) )
        {
            return (int32_t)D_OPTION_STATUS_OK;
        }

        // a value whose name is not built is refused
        for (uint32_t i = 0u; i < _decl->unbuilt_count; ++i)
        {
            if (_decl->unbuilt[i].value == _integer)
            {
                return (int32_t)D_OPTION_STATUS_POLICY_REJECTED;
            }
        }

        return (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
    }

    // other kinds than choices and flags accept any value
    if ( (_decl->kind != D_OPTION_ENV_KIND_CHOICE) &&
         (_decl->kind != D_OPTION_ENV_KIND_FLAGS) )
    {
        return (int32_t)D_OPTION_STATUS_OK;
    }

    // the bits the names cover
    for (uint32_t i = 0u; i < _decl->name_count; ++i)
    {
        mask |= _decl->names[i].value;

        if ( (_decl->kind == D_OPTION_ENV_KIND_CHOICE) &&
             (_decl->names[i].value == _integer) )
        {
            return (int32_t)D_OPTION_STATUS_OK;
        }
    }

    // the bits names not built cover
    for (uint32_t i = 0u; i < _decl->unbuilt_count; ++i)
    {
        unbuilt |= _decl->unbuilt[i].value;

        if ( (_decl->kind == D_OPTION_ENV_KIND_CHOICE) &&
             (_decl->unbuilt[i].value == _integer) )
        {
            return (int32_t)D_OPTION_STATUS_POLICY_REJECTED;
        }
    }

    // a choice must be one of its names
    if (_decl->kind == D_OPTION_ENV_KIND_CHOICE)
    {
        return (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
    }

    // flags: bits no name has, of which some an unbuilt name has
    if ((_integer & ~mask) == 0)
    {
        return (int32_t)D_OPTION_STATUS_OK;
    }

    return ((_integer & ~mask & unbuilt) != 0)
               ? (int32_t)D_OPTION_STATUS_POLICY_REJECTED
               : (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
}

/**
 * @brief Whether a variable admits a value of a kind from a source: the
 *        variable and the scope exist, the kind is the variable's, the
 *        source is one, the row does not refuse it, and an integer is one
 *        the variable accepts. Binding and checking both ask here, so they
 *        cannot disagree.
 *
 * @param[in]  _env      the frame.
 * @param[in]  _scope    the scope.
 * @param[in]  _var      the variable.
 * @param[in]  _source   the source.
 * @param[in]  _kind     the kind offered; INT carries CHOICE and FLAGS.
 * @param[in]  _integer  the integer offered, for INT; null otherwise.
 * @param[out] _decl     the declaration, when there is one.
 * @return D_OPTION_STATUS_OK, or why not.
 */
static
int32_t
d_internal_option_env_admit(
    const struct dj_option_env*      _env,
    uint32_t                         _scope,
    uint32_t                         _var,
    int32_t                          _source,
    int32_t                          _kind,
    const int64_t*                   _integer,
    const struct dj_option_env_var** _decl
)
{
    const int32_t status = d_internal_option_env_check(_env,
                                                       _scope,
                                                       _var,
                                                       _decl);

    // a value the variable refuses
    if (status != (int32_t)D_OPTION_STATUS_OK)
    {
        return status;
    }

    // INT carries CHOICE and FLAGS, whose storage it is
    if ( ((*_decl)->kind != _kind) &&
         ( (_kind != D_OPTION_ENV_KIND_INT) ||
           ( ((*_decl)->kind != D_OPTION_ENV_KIND_CHOICE) &&
             ((*_decl)->kind != D_OPTION_ENV_KIND_FLAGS) ) ) )
    {
        return (int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH;
    }

    // a source out of range
    if (d_internal_option_env_source_ok(_source) == 0)
    {
        return (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
    }

    // a source the row refuses fails by name, as an unbuilt value does
    if (((*_decl)->refused & D_OPTION_ENV_REFUSES(_source)) != 0u)
    {
        return (int32_t)D_OPTION_STATUS_POLICY_REJECTED;
    }

    return (_integer != NULL)
               ? d_internal_option_env_accepts(*_decl,
                                               *_integer)
               : (int32_t)D_OPTION_STATUS_OK;
}

/**
 * @brief Stores an admitted value's bytes from a source: rewrites the
 *        frame's own cell for the source, or adds one, compacting the value
 *        block once if it is full.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _source  the source.
 * @param[in]     _decl    the declaration d_internal_option_env_admit gave.
 * @param[in]     _bytes   the value.
 * @return the variable's id, or why not.
 */
static
struct dj_option_result
d_internal_option_env_store(
    struct dj_option_env*           _env,
    uint32_t                        _scope,
    uint32_t                        _var,
    int32_t                         _source,
    const struct dj_option_env_var* _decl,
    const void*                     _bytes
)
{
    const struct dj_option_env_var* const decl = _decl;
    const uint64_t key  = D_INTERNAL_OPTION_ENV_KEY(_scope,
                                                    _source,
                                                    _var);
    const uint32_t size = d_internal_option_env_size(decl->kind);

    // a key not yet bound is added first
    if (!d_option_set_contains(&_env->set,
                               key))
    {
        struct dj_option_result added =
            d_option_set_add(&_env->set,
                             key,
                             (dj_type_info16)D_TYPE_ULLONG_(),
                             d_internal_option_env_type(decl->kind),
                             size,
                             size);

        // the holes unbinding left are given back once
        if ( (!added.is_ok) &&
             (added.payload.error ==
              (int32_t)D_OPTION_STATUS_VALUE_CAPACITY) )
        {
            (void)d_option_set_compact(&_env->set);
            added = d_option_set_add(&_env->set,
                                     key,
                                     (dj_type_info16)D_TYPE_ULLONG_(),
                                     d_internal_option_env_type(decl->kind),
                                     size,
                                     size);
        }

        // no room to bind it
        if (!added.is_ok)
        {
            return added;
        }
    }

    const struct dj_option_result written = d_option_set_set(&_env->set,
                                                             key,
                                                             _bytes,
                                                             (size_t)size);

    // the value would not write
    if (!written.is_ok)
    {
        return written;
    }

    ++_env->generation;

    return d_option_ok(_var);
}

/**
 * @brief Binds a value's bytes from a source, once the variable admits them.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _source  the source.
 * @param[in]     _kind    the kind the caller is binding.
 * @param[in]     _bytes   the value: an int64_t for INT.
 * @return the variable's id, or why not.
 */
static
struct dj_option_result
d_internal_option_env_bind(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int32_t               _source,
    int32_t               _kind,
    const void*           _bytes
)
{
    const struct dj_option_env_var* decl = NULL;
    // a bool is offered as 0 or 1, so a row that lacks its true can say so
    const int64_t flag = (_kind == D_OPTION_ENV_KIND_BOOL)
                             ? ((*(const bool*)_bytes) ? 1 : 0)
                             : 0;
    const int32_t status =
        d_internal_option_env_admit(_env,
                                    _scope,
                                    _var,
                                    _source,
                                    _kind,
                                    (_kind == D_OPTION_ENV_KIND_INT)
                                        ? (const int64_t*)_bytes
                                    : (_kind == D_OPTION_ENV_KIND_BOOL)
                                        ? &flag
                                        : NULL,
                                    &decl);

    // a value the variable refuses
    if (status != (int32_t)D_OPTION_STATUS_OK)
    {
        return d_option_fail(status);
    }

    return d_internal_option_env_store(_env,
                                       _scope,
                                       _var,
                                       _source,
                                       decl,
                                       _bytes);
}

/**
 * @brief Binds an integer - INT, CHOICE or FLAGS - from a source, once the
 *        variable accepts it.
 *
 * @param[in,out] _env      the frame.
 * @param[in]     _scope    the scope.
 * @param[in]     _var      the variable.
 * @param[in]     _source   the source.
 * @param[in]     _integer  the value.
 * @return as d_option_env_set_int.
 */
static
struct dj_option_result
d_internal_option_env_bind_int(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int32_t               _source,
    int64_t               _integer
)
{
    return d_internal_option_env_bind(_env,
                                      _scope,
                                      _var,
                                      _source,
                                      D_OPTION_ENV_KIND_INT,
                                      &_integer);
}

/*
d_internal_option_env_set_bool_unlocked
  The work of d_option_env_set_bool, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_bool_unlocked(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    bool                  _value
)
{
    return d_internal_option_env_bind(_env,
                                      _scope,
                                      _var,
                                      D_OPTION_ENV_SOURCE_PROGRAM,
                                      D_OPTION_ENV_KIND_BOOL,
                                      &_value);
}

/*
d_option_env_set_bool
  bool's own bytes, from the program.
*/
struct dj_option_result
d_option_env_set_bool(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    bool                  _value
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_bool_unlocked(_env,
                                                     _scope,
                                                     _var,
                                                     _value);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_set_int_unlocked
  The work of d_option_env_set_int, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_int_unlocked(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int64_t               _value
)
{
    return d_internal_option_env_bind_int(_env,
                                          _scope,
                                          _var,
                                          D_OPTION_ENV_SOURCE_PROGRAM,
                                          _value);
}

/*
d_option_env_set_int
  A choice must be one of its values, flags only bits its names have, and an
int in its range.
*/
struct dj_option_result
d_option_env_set_int(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int64_t               _value
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_int_unlocked(_env,
                                                    _scope,
                                                    _var,
                                                    _value);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_set_real_unlocked
  The work of d_option_env_set_real, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_real_unlocked(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    double                _value
)
{
    return d_internal_option_env_bind(_env,
                                      _scope,
                                      _var,
                                      D_OPTION_ENV_SOURCE_PROGRAM,
                                      D_OPTION_ENV_KIND_REAL,
                                      &_value);
}

/*
d_option_env_set_real
  double's own bytes, from the program.
*/
struct dj_option_result
d_option_env_set_real(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    double                _value
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_real_unlocked(_env,
                                                     _scope,
                                                     _var,
                                                     _value);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_set_text_unlocked
  The work of d_option_env_set_text, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_text_unlocked(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value
)
{
    return d_internal_option_env_bind(_env,
                                      _scope,
                                      _var,
                                      D_OPTION_ENV_SOURCE_PROGRAM,
                                      D_OPTION_ENV_KIND_TEXT,
                                      &_value);
}

/*
d_option_env_set_text
  The pointer is the binding; the text is the caller's.
*/
struct dj_option_result
d_option_env_set_text(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_text_unlocked(_env,
                                                     _scope,
                                                     _var,
                                                     _value);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_set_value_unlocked
  The work of d_option_env_set_value, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_value_unlocked(
    struct dj_option_env*             _env,
    uint32_t                          _scope,
    uint32_t                          _var,
    int32_t                           _source,
    const struct dj_option_env_value* _value
)
{
    // a value and a source in range are needed
    if ( (_value == NULL) ||
         (d_internal_option_env_source_ok(_source) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    switch (_value->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
        {
            const bool flag = (_value->integer != 0);

            return d_internal_option_env_bind(_env,
                                              _scope,
                                              _var,
                                              _source,
                                              D_OPTION_ENV_KIND_BOOL,
                                              &flag);
        }
        case D_OPTION_ENV_KIND_REAL:
            return d_internal_option_env_bind(_env,
                                              _scope,
                                              _var,
                                              _source,
                                              D_OPTION_ENV_KIND_REAL,
                                              &_value->real);
        case D_OPTION_ENV_KIND_TEXT:
            return d_internal_option_env_bind(_env,
                                              _scope,
                                              _var,
                                              _source,
                                              D_OPTION_ENV_KIND_TEXT,
                                              &_value->text);
        case D_OPTION_ENV_KIND_INT:
        case D_OPTION_ENV_KIND_CHOICE:
        case D_OPTION_ENV_KIND_FLAGS:
            return d_internal_option_env_bind_int(_env,
                                                  _scope,
                                                  _var,
                                                  _source,
                                                  _value->integer);
        default:
            return d_option_fail((int32_t)D_OPTION_STATUS_VALUE_TYPE_MISMATCH);
    }
}

/*
d_option_env_set_value
  The value's own kind decides which member is bound; INT goes through the
same acceptance as d_option_env_set_int.
*/
struct dj_option_result
d_option_env_set_value(
    struct dj_option_env*             _env,
    uint32_t                          _scope,
    uint32_t                          _var,
    int32_t                           _source,
    const struct dj_option_env_value* _value
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_value_unlocked(_env,
                                                      _scope,
                                                      _var,
                                                      _source,
                                                      _value);
    d_internal_option_env_write_end();

    return result;
}

/**
 * @brief Binds a TEXT variable from a source to a copy of some text, kept in
 *        the frame's arena.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _value   the text; need not end in a NUL.
 * @param[in]     _size    its length.
 * @param[in]     _source  the source.
 * @return as d_option_env_set_text_copy.
 *
 * The copy is admitted before the arena is touched, so a refused copy - the
 * kind, the source, a source the row refuses - costs no room. The source
 * may be in the arena itself - another binding's text - so the compaction
 * an allocation may run follows it.
 */
static
struct dj_option_result
d_internal_option_env_text_copy(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value,
    size_t                _size,
    int32_t               _source
)
{
    const struct dj_option_env_var* decl = NULL;

    // a text for its size, and a source in range, are needed
    if ( ( (_value == NULL) &&
           (_size != 0u) ) ||
         (d_internal_option_env_source_ok(_source) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    const int32_t status = d_internal_option_env_admit(_env,
                                                       _scope,
                                                       _var,
                                                       _source,
                                                       D_OPTION_ENV_KIND_TEXT,
                                                       NULL,
                                                       &decl);

    // a text the variable refuses
    if (status != (int32_t)D_OPTION_STATUS_OK)
    {
        return d_option_fail(status);
    }

    const char* source = _value;
    char* const room   = d_internal_option_env_alloc(_env,
                                                     _size,
                                                     &source);

    // no room for the text
    if ( (room == NULL) ||
         ( (_size != 0u) &&
           (source == NULL) ) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL);
    }

    // the text is copied in
    if (_size != 0u)
    {
        memmove(room,
                source,
                _size);
    }

    room[_size] = '\0';

    return d_internal_option_env_store(_env,
                                       _scope,
                                       _var,
                                       _source,
                                       decl,
                                       &room);
}

/*
d_internal_option_env_set_text_copy_unlocked
  The work of d_option_env_set_text_copy, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_text_copy_unlocked(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value,
    size_t                _size
)
{
    return d_internal_option_env_text_copy(_env,
                                           _scope,
                                           _var,
                                           _value,
                                           _size,
                                           D_OPTION_ENV_SOURCE_PROGRAM);
}

/*
d_option_env_set_text_copy
  From the program.
*/
struct dj_option_result
d_option_env_set_text_copy(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value,
    size_t                _size
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_text_copy_unlocked(_env,
                                                          _scope,
                                                          _var,
                                                          _value,
                                                          _size);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_unset_unlocked
  The work of d_option_env_unset, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_unset_unlocked(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var
)
{
    const struct dj_option_env_var* decl    = NULL;
    int                             removed = 0;
    const int32_t status = d_internal_option_env_check(_env,
                                                       _scope,
                                                       _var,
                                                       &decl);

    // a variable the frame cannot answer for
    if (status != (int32_t)D_OPTION_STATUS_OK)
    {
        return d_option_fail(status);
    }

    // every source's binding in the scope
    for (int32_t source = D_OPTION_ENV_SOURCE_PROGRAM;
         source < D_OPTION_ENV_SOURCES;
         ++source)
    {
        removed |= d_option_set_remove(&_env->set,
                                       D_INTERNAL_OPTION_ENV_KEY(_scope,
                                                                 source,
                                                                 _var))
                       .is_ok ? 1 : 0;
    }

    // a removal changes the generation
    if (removed != 0)
    {
        ++_env->generation;
    }

    return d_option_ok(_var);
}

/*
d_option_env_unset
  Each source's cell for the scope and the variable, removed in order by the
core, which moves no value; the holes wait for a compaction.
*/
struct dj_option_result
d_option_env_unset(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_unset_unlocked(_env,
                                                  _scope,
                                                  _var);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_unset_from_unlocked
  The work of d_option_env_unset_from, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_unset_from_unlocked(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int32_t               _source
)
{
    const struct dj_option_env_var* decl = NULL;
    const int32_t status = d_internal_option_env_check(_env,
                                                       _scope,
                                                       _var,
                                                       &decl);

    // a variable the frame cannot answer for
    if (status != (int32_t)D_OPTION_STATUS_OK)
    {
        return d_option_fail(status);
    }

    // a source out of range
    if (d_internal_option_env_source_ok(_source) == 0)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // a binding removed changes the generation
    if (d_option_set_remove(&_env->set,
                            D_INTERNAL_OPTION_ENV_KEY(_scope,
                                                      _source,
                                                      _var))
            .is_ok)
    {
        ++_env->generation;
    }

    return d_option_ok(_var);
}

/*
d_option_env_unset_from
  One source's cell.
*/
struct dj_option_result
d_option_env_unset_from(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    int32_t               _source
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_unset_from_unlocked(_env,
                                                       _scope,
                                                       _var,
                                                       _source);
    d_internal_option_env_write_end();

    return result;
}


//==============================================================================
// 7.  READING TEXT
//==============================================================================

/**
 * @brief Reads a bool: 1, true, yes, on, y; 0, false, no, off, n.
 *
 * @param[in]  _text   the text, trimmed.
 * @param[in]  _size   its length.
 * @param[out] _value  the value.
 * @return 1, or 0 for text that is none of them.
 */
static
int
d_internal_option_env_read_bool(
    const char* _text,
    size_t      _size,
    bool*       _value
)
{
    static const char* const YES[] = { "1", "true", "yes", "on", "y" };
    static const char* const NO[]  = { "0", "false", "no", "off", "n" };

    // the words that mean true
    for (size_t i = 0u; i < sizeof(YES) / sizeof(YES[0]); ++i)
    {
        if (d_internal_option_env_equal(YES[i],
                                        _text,
                                        _size,
                                        1) != 0)
        {
            *_value = true;

            return 1;
        }

        // the words that mean false
        if (d_internal_option_env_equal(NO[i],
                                        _text,
                                        _size,
                                        1) != 0)
        {
            *_value = false;

            return 1;
        }
    }

    return 0;
}

/**
 * @brief Reads an int64_t: a sign, then decimal, or 0x, 0o or 0b and digits
 *        of that base.
 *
 * @param[in]  _text   the text, trimmed.
 * @param[in]  _size   its length.
 * @param[out] _value  the value.
 * @return 1, or 0 for text that is not one, or one out of range.
 */
static
int
d_internal_option_env_read_int(
    const char* _text,
    size_t      _size,
    int64_t*    _value
)
{
    size_t   at        = 0u;
    int      negative  = 0;
    uint64_t base      = 10u;
    uint64_t magnitude = 0u;

    // a sign
    if ( (_size > 0u) &&
         ( (_text[0] == '+') ||
           (_text[0] == '-') ) )
    {
        negative = (_text[0] == '-');
        ++at;
    }

    // a base prefix
    if ( (at + 1u < _size) &&
         (_text[at] == '0') )
    {
        const char prefix = d_internal_option_env_lower(_text[at + 1u]);

        base = (prefix == 'x') ? 16u
             : (prefix == 'o') ? 8u
             : (prefix == 'b') ? 2u
             : 10u;

        // a 0x or 0b prefix, skipped
        if (base != 10u)
        {
            at += 2u;
        }
    }

    // a sign or prefix alone is no number
    if (at == _size)
    {
        return 0;
    }

    // each digit, in the base
    for (; at < _size; ++at)
    {
        const char c     = d_internal_option_env_lower(_text[at]);
        uint64_t   digit = 16u;

        // a decimal digit
        if ( (c >= '0') &&
             (c <= '9') )
        {
            digit = (uint64_t)(c - '0');
        }
        // a hex digit
        else if ( (c >= 'a') &&
                  (c <= 'f') )
        {
            digit = (uint64_t)(c - 'a') + 10u;
        }

        // a digit of the base, and no overflow
        if ( (digit >= base) ||
             (magnitude > (UINT64_MAX - digit) / base) )
        {
            return 0;
        }

        magnitude = (magnitude * base) + digit;
    }

    const uint64_t limit = (negative != 0)
                               ? ((uint64_t)INT64_MAX + 1u)
                               : (uint64_t)INT64_MAX;

    // past the range the sign allows
    if (magnitude > limit)
    {
        return 0;
    }

    *_value = (negative == 0)
                  ? (int64_t)magnitude
                  : ( (magnitude == limit)
                          ? INT64_MIN
                          : -(int64_t)magnitude );

    return 1;
}

/**
 * @brief Reads a double in the C locale's form, whatever the locale.
 *
 * @param[in]  _text   the text, trimmed.
 * @param[in]  _size   its length.
 * @param[out] _value  the value.
 * @return 1, or 0 for text that is not one, or one that overflows.
 *
 * The text is held to C's alphabet - digits, a sign, '.', an exponent -
 * or to inf, infinity and nan, so a locale's own form ("1,5") is refused, and
 * then copied with the locale's decimal point in place of '.' for strtod.
 */
static
int
d_internal_option_env_read_real(
    const char* _text,
    size_t      _size,
    double*     _value
)
{
    char                buffer[D_INTERNAL_OPTION_ENV_SCRATCH] = { 0 };
    const struct lconv* locale = localeconv();
    const char*         point  = ( (locale != NULL)                 &&
                                   (locale->decimal_point != NULL)  &&
                                   (locale->decimal_point[0] != '\0') )
                                     ? locale->decimal_point
                                     : ".";
    const size_t        point_size = strlen(point);
    const char*         body       = _text;
    size_t              body_size  = _size;
    size_t              at         = 0u;

    if ( (_size == 0u) ||
         (_size >= 64u) )
    {
        return 0;
    }

    if ( (body[0] == '+') ||
         (body[0] == '-') )
    {
        ++body;
        --body_size;
    }

    const int special =
        ( (d_internal_option_env_equal("inf",
                                       body,
                                       body_size,
                                       1) != 0)  ||
          (d_internal_option_env_equal("infinity",
                                       body,
                                       body_size,
                                       1) != 0)  ||
          (d_internal_option_env_equal("nan",
                                       body,
                                       body_size,
                                       1) != 0) );

    // copy the text, its point made the locale's
    for (size_t i = 0u; i < _size; ++i)
    {
        const char c = _text[i];

        // C's alphabet, or a special word as a whole
        if ( (special == 0) &&
             (!( ( (c >= '0') &&
                   (c <= '9') )  ||
                 (c == '+')      ||
                 (c == '-')      ||
                 (c == '.')      ||
                 (c == 'e')      ||
                 (c == 'E') )) )
        {
            return 0;
        }

        if (c == '.')
        {
            if (at + point_size >= sizeof(buffer))
            {
                return 0;
            }

            memcpy(buffer + at,
                   point,
                   point_size);
            at += point_size;
        }
        else
        {
            buffer[at++] = c;
        }
    }

    buffer[at] = '\0';

    char*     end   = NULL;
    const int saved = errno;

    errno = 0;

    const double value = strtod(buffer,
                                &end);
    const int    range = ( (errno == ERANGE) &&
                           ( (value == HUGE_VAL) ||
                             (value == -HUGE_VAL) ) );

    errno = saved;

    // a number not read whole, or out of range
    if ( (end != buffer + at) ||
         (range != 0) )
    {
        return 0;
    }

    *_value = value;

    return 1;
}

/**
 * @brief Whether a counted text names one of a list of names, ignoring case.
 *
 * @param[in]  _names  the names; may be null when _count is 0.
 * @param[in]  _count  how many.
 * @param[in]  _text   the text.
 * @param[in]  _size   its length.
 * @param[out] _value  the value of the one it names.
 * @return 1, or 0 when it names none.
 */
static
int
d_internal_option_env_names(
    const struct dj_option_env_name* _names,
    uint32_t                         _count,
    const char*                      _text,
    size_t                           _size,
    int64_t*                         _value
)
{
    // the value with the name, case folded
    for (uint32_t i = 0u; i < _count; ++i)
    {
        if (d_internal_option_env_equal(_names[i].name,
                                        _text,
                                        _size,
                                        1) != 0)
        {
            *_value = _names[i].value;

            return 1;
        }
    }

    return 0;
}

/**
 * @brief Reads a choice, or an int: one of its names, ignoring case, or a
 *        number; an unbuilt name is told apart, so it can be refused by name.
 *        An int with no names reads a number alone.
 *
 * @param[in]  _decl   the variable.
 * @param[in]  _text   the text, trimmed.
 * @param[in]  _size   its length.
 * @param[out] _value  the value.
 * @return D_OPTION_STATUS_OK, POLICY_REJECTED for an unbuilt name, or
 *         INVALID_ARGUMENT for text that is neither a name nor a number.
 */
static
int32_t
d_internal_option_env_read_choice(
    const struct dj_option_env_var* _decl,
    const char*                     _text,
    size_t                          _size,
    int64_t*                        _value
)
{
    // a name the variable has
    if (d_internal_option_env_names(_decl->names,
                                    _decl->name_count,
                                    _text,
                                    _size,
                                    _value) != 0)
    {
        return (int32_t)D_OPTION_STATUS_OK;
    }

    // a name not built is refused as such
    if (d_internal_option_env_names(_decl->unbuilt,
                                    _decl->unbuilt_count,
                                    _text,
                                    _size,
                                    _value) != 0)
    {
        return (int32_t)D_OPTION_STATUS_POLICY_REJECTED;
    }

    return (d_internal_option_env_read_int(_text,
                                           _size,
                                           _value) != 0)
               ? (int32_t)D_OPTION_STATUS_OK
               : (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
}

/**
 * @brief Reads one term of flags: a name, an unbuilt name or a number.
 *
 * @param[in]  _decl  the variable.
 * @param[in]  _text  the term.
 * @param[in]  _size  its length.
 * @param[out] _bits  its bits.
 * @return D_OPTION_STATUS_OK, POLICY_REJECTED or INVALID_ARGUMENT.
 */
static
int32_t
d_internal_option_env_read_term(
    const struct dj_option_env_var* _decl,
    const char*                     _text,
    size_t                          _size,
    int64_t*                        _bits
)
{
    // a name the variable has
    if (d_internal_option_env_names(_decl->names,
                                    _decl->name_count,
                                    _text,
                                    _size,
                                    _bits) != 0)
    {
        return (int32_t)D_OPTION_STATUS_OK;
    }

    // a name not built is refused as such
    if (d_internal_option_env_names(_decl->unbuilt,
                                    _decl->unbuilt_count,
                                    _text,
                                    _size,
                                    _bits) != 0)
    {
        return (int32_t)D_OPTION_STATUS_POLICY_REJECTED;
    }

    return (d_internal_option_env_read_int(_text,
                                           _size,
                                           _bits) != 0)
               ? (int32_t)D_OPTION_STATUS_OK
               : (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
}

/**
 * @brief Reads flags: terms - a name or a number, each with an optional
 *        '+' or '-' - separated by ',', '|' or space. Text starting with a
 *        sign edits the value in force; text without one starts from 0.
 *
 * @param[in]  _env    the frame.
 * @param[in]  _scope  the scope, for the value in force.
 * @param[in]  _var    the variable.
 * @param[in]  _decl   its declaration.
 * @param[in]  _text   the text, trimmed.
 * @param[in]  _size   its length.
 * @param[out] _value  the value.
 * @return D_OPTION_STATUS_OK, or why a term was refused; whether the bits
 *         are accepted is the binding's to say.
 */
static
int32_t
d_internal_option_env_read_flags(
    const struct dj_option_env*     _env,
    uint32_t                        _scope,
    uint32_t                        _var,
    const struct dj_option_env_var* _decl,
    const char*                     _text,
    size_t                          _size,
    int64_t*                        _value
)
{
    int64_t value = 0;
    size_t  at    = 0u;

    // a leading sign adds to or takes from the value in force
    if ( (_size > 0u) &&
         ( (_text[0] == '+') ||
           (_text[0] == '-') ) )
    {
        value = d_option_env_int(_env,
                                 _scope,
                                 _var);
    }

    // each name in the list, signed
    while (at < _size)
    {
        char    sign = '+';
        int64_t bits = 0;

        // skip separators, then one term
        while ( (at < _size) &&
                ( (_text[at] == ',')  ||
                  (_text[at] == '|')  ||
                  (d_internal_option_env_is_space(_text[at]) != 0) ) )
        {
            ++at;
        }

        // a list ending in blanks
        if (at == _size)
        {
            break;
        }

        // a sign before a name
        if ( (_text[at] == '+') ||
             (_text[at] == '-') )
        {
            sign = _text[at++];
        }

        const size_t start = at;

        // the name runs over name characters
        while ( (at < _size) &&
                (d_internal_option_env_is_name_char(_text[at]) != 0) )
        {
            ++at;
        }

        const int32_t status = (at == start)
            ? (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT
            : d_internal_option_env_read_term(_decl,
                                              _text + start,
                                              at - start,
                                              &bits);

        // a name the flags do not know
        if (status != (int32_t)D_OPTION_STATUS_OK)
        {
            return status;
        }

        value = (sign == '-') ? (value & ~bits) : (value | bits);
    }

    *_value = value;

    return (int32_t)D_OPTION_STATUS_OK;
}

/**
 * @brief Reads text as a variable's kind reads it, trimmed first, binding
 *        nothing: what binding from text and checking it both read. Not for
 *        TEXT, which is taken as it is.
 *
 * @param[in]  _env    the frame, for FLAGS' edit of the value in force.
 * @param[in]  _scope  the scope.
 * @param[in]  _var    the variable.
 * @param[in]  _decl   its declaration.
 * @param[in]  _text   the text.
 * @param[in]  _size   its length.
 * @param[out] _value  the value read, its kind the declaration's.
 * @return D_OPTION_STATUS_OK, or why the text was not read.
 */
static
int32_t
d_internal_option_env_parse(
    const struct dj_option_env*     _env,
    uint32_t                        _scope,
    uint32_t                        _var,
    const struct dj_option_env_var* _decl,
    const char*                     _text,
    size_t                          _size,
    struct dj_option_env_value*     _value
)
{
    const struct dj_option_env_var* const decl   = _decl;
    const char*                           text   = _text;
    size_t                                size   = _size;
    int32_t                               status = 0;
    bool                                  flag   = false;
    struct dj_option_env_value            parsed = { 0 };

    d_internal_option_env_trim(&text,
                               &size);
    d_internal_option_env_default(decl,
                                  &parsed);

    switch (decl->kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            status = (d_internal_option_env_read_bool(text,
                                                      size,
                                                      &flag) != 0)
                         ? (int32_t)D_OPTION_STATUS_OK
                         : (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
            parsed.integer = flag ? 1 : 0;
            break;
        case D_OPTION_ENV_KIND_INT:
            // a number, or one of the int's named values by its name
            status = d_internal_option_env_read_choice(decl,
                                                       text,
                                                       size,
                                                       &parsed.integer);
            break;
        case D_OPTION_ENV_KIND_REAL:
            status = (d_internal_option_env_read_real(text,
                                                      size,
                                                      &parsed.real) != 0)
                         ? (int32_t)D_OPTION_STATUS_OK
                         : (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
            break;
        case D_OPTION_ENV_KIND_CHOICE:
            status = d_internal_option_env_read_choice(decl,
                                                       text,
                                                       size,
                                                       &parsed.integer);
            break;
        default:
            status = d_internal_option_env_read_flags(_env,
                                                      _scope,
                                                      _var,
                                                      decl,
                                                      text,
                                                      size,
                                                      &parsed.integer);
            break;
    }

    *_value = parsed;

    return status;
}

/**
 * @brief Binds a variable from text, read as its kind reads it: TEXT copied
 *        as it is, the rest trimmed and read by d_internal_option_env_parse.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _value   the text.
 * @param[in]     _size    its length.
 * @param[in]     _source  the source.
 * @return as d_option_env_assign_from.
 */
static
struct dj_option_result
d_internal_option_env_assign(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _value,
    size_t                _size,
    int32_t               _source
)
{
    const struct dj_option_env_var* const decl = d_option_env_var_at(_env,
                                                                     _var);
    struct dj_option_env_value            value = { 0 };

    // a text is copied, any other kind read
    if (decl->kind == D_OPTION_ENV_KIND_TEXT)
    {
        return d_internal_option_env_text_copy(_env,
                                               _scope,
                                               _var,
                                               _value,
                                               _size,
                                               _source);
    }

    int32_t status = d_internal_option_env_parse(_env,
                                                 _scope,
                                                 _var,
                                                 decl,
                                                 _value,
                                                 _size,
                                                 &value);

    return (status == (int32_t)D_OPTION_STATUS_OK)
               ? d_option_env_set_value(_env,
                                        _scope,
                                        _var,
                                        _source,
                                        &value)
               : d_option_fail(status);
}

/*
d_internal_option_env_assign_from_unlocked
  The work of d_option_env_assign_from, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_assign_from_unlocked(
    struct dj_option_env* _env,
    const char*           _name,
    size_t                _name_size,
    const char*           _value,
    size_t                _value_size,
    int32_t               _source
)
{
    uint32_t scope = D_OPTION_ENV_GLOBAL;

    // a frame, a name, a value for its size and a source in range are needed
    if ( (_env == NULL)           ||
         (_name == NULL)          ||
         ( (_value == NULL) &&
           (_value_size != 0u) )  ||
         (d_internal_option_env_source_ok(_source) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    const struct dj_option_result found = d_option_env_resolve(_env,
                                                               _name,
                                                               _name_size,
                                                               &scope);

    // a name the frame does not know
    if (!found.is_ok)
    {
        return found;
    }

    return d_internal_option_env_assign(_env,
                                        scope,
                                        found.payload.value,
                                        (_value != NULL) ? _value : "",
                                        _value_size,
                                        _source);
}

/*
d_option_env_assign_from
  The name, with its scope, then the kind's reader.
*/
struct dj_option_result
d_option_env_assign_from(
    struct dj_option_env* _env,
    const char*           _name,
    size_t                _name_size,
    const char*           _value,
    size_t                _value_size,
    int32_t               _source
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_assign_from_unlocked(_env,
                                                        _name,
                                                        _name_size,
                                                        _value,
                                                        _value_size,
                                                        _source);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_assign_unlocked
  The work of d_option_env_assign, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_assign_unlocked(
    struct dj_option_env* _env,
    const char*           _name,
    size_t                _name_size,
    const char*           _value,
    size_t                _value_size
)
{
    return d_option_env_assign_from(_env,
                                    _name,
                                    _name_size,
                                    _value,
                                    _value_size,
                                    D_OPTION_ENV_SOURCE_PROGRAM);
}

/*
d_option_env_assign
  From the program.
*/
struct dj_option_result
d_option_env_assign(
    struct dj_option_env* _env,
    const char*           _name,
    size_t                _name_size,
    const char*           _value,
    size_t                _value_size
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_assign_unlocked(_env,
                                                   _name,
                                                   _name_size,
                                                   _value,
                                                   _value_size);
    d_internal_option_env_write_end();

    return result;
}


//==============================================================================
// 8.  STATEMENTS AND SCRIPTS
//==============================================================================

/**
 * @brief Reads one escape of a quoted value: the character after a
 *        backslash, or x and two hexadecimal digits.
 *
 * @param[in]     _text  the text between the quotes.
 * @param[in]     _size  its length.
 * @param[in,out] _at    the escape's first character, after the backslash;
 *                       moved to its last.
 * @param[out]    _out   the character it stands for.
 * @return 1, or 0 for an escape that is none.
 */
static
int
d_internal_option_env_escape(
    const char* _text,
    size_t      _size,
    size_t*     _at,
    char*       _out
)
{
    int64_t code = 0;

    switch (_text[*_at])
    {
        case '"':  *_out = '"';  return 1;
        case '\\': *_out = '\\'; return 1;
        case '\'': *_out = '\''; return 1;
        case 'n':  *_out = '\n'; return 1;
        case 'r':  *_out = '\r'; return 1;
        case 't':  *_out = '\t'; return 1;
        case '0':  *_out = '\0'; return 1;
        case 'x':  break;
        default:   return 0;
    }

    // x: exactly two hexadecimal digits
    if (*_at + 2u >= _size)
    {
        return 0;
    }

    const char digits[5] = { '0', 'x', _text[*_at + 1u], _text[*_at + 2u],
                             '\0' };

    // an escape needs four hex digits
    if (d_internal_option_env_read_int(digits,
                                       4u,
                                       &code) == 0)
    {
        return 0;
    }

    *_out = (char)(unsigned char)code;
    *_at += 2u;

    return 1;
}

/**
 * @brief Reads a quoted value's escapes into a buffer.
 *
 * @param[in]  _text      the text between the quotes.
 * @param[in]  _size      its length.
 * @param[out] _out       where; it needs at most _size bytes.
 * @param[out] _out_size  the bytes written.
 * @return 1, or 0 for an escape that is none.
 */
static
int
d_internal_option_env_unescape(
    const char* _text,
    size_t      _size,
    char*       _out,
    size_t*     _out_size
)
{
    size_t length = 0u;

    // each character, an escape read as what it stands for
    for (size_t i = 0u; i < _size; ++i)
    {
        char c = _text[i];

        // an escape: one character, or \xHH
        if ( (c == '\\') &&
             ( (++i == _size) ||
               (d_internal_option_env_escape(_text,
                                             _size,
                                             &i,
                                             &c) == 0) ) )
        {
            return 0;
        }

        _out[length++] = c;
    }

    *_out_size = length;

    return 1;
}

/**
 * @brief Binds a variable from a quoted value: the text between the quotes,
 *        its escapes read.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _scope   the scope.
 * @param[in]     _var     the variable.
 * @param[in]     _text    the text between the quotes.
 * @param[in]     _size    its length.
 * @param[in]     _source  the source.
 * @return as d_option_env_assign_from.
 *
 * A TEXT value is admitted, then read straight into the arena, where it will
 * live - it needs at most its quoted length - and bound there; any other is
 * read into a buffer here and then read as its kind. The quoted text may
 * itself be in the arena, so the allocation follows it through a compaction.
 */
static
struct dj_option_result
d_internal_option_env_quoted(
    struct dj_option_env* _env,
    uint32_t              _scope,
    uint32_t              _var,
    const char*           _text,
    size_t                _size,
    int32_t               _source
)
{
    const struct dj_option_env_var* const decl = d_option_env_var_at(_env,
                                                                     _var);
    size_t                                length = 0u;

    // a quoted text is copied unescaped
    if (decl->kind == D_OPTION_ENV_KIND_TEXT)
    {
        const struct dj_option_env_var* admitted = NULL;
        const int32_t status =
            d_internal_option_env_admit(_env,
                                        _scope,
                                        _var,
                                        _source,
                                        D_OPTION_ENV_KIND_TEXT,
                                        NULL,
                                        &admitted);

        // a text the variable refuses
        if (status != (int32_t)D_OPTION_STATUS_OK)
        {
            return d_option_fail(status);
        }

        const char* source = _text;
        char* const room   = d_internal_option_env_alloc(_env,
                                                         _size,
                                                         &source);

        // no room for the text
        if ( (room == NULL) ||
             ( (_size != 0u) &&
               (source == NULL) ) )
        {
            return d_option_fail((int32_t)D_OPTION_STATUS_BUFFER_TOO_SMALL);
        }

        // a refused escape leaves an empty string, reclaimed by compaction
        if (d_internal_option_env_unescape(source,
                                           _size,
                                           room,
                                           &length) == 0)
        {
            room[0] = '\0';

            return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
        }

        room[length] = '\0';

        return d_internal_option_env_store(_env,
                                           _scope,
                                           _var,
                                           _source,
                                           admitted,
                                           &room);
    }

    char scratch[D_INTERNAL_OPTION_ENV_SCRATCH] = { 0 };

    // other kinds read the text unescaped, if it fits
    if ( (_size > sizeof(scratch)) ||
         (d_internal_option_env_unescape(_text,
                                         _size,
                                         scratch,
                                         &length) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    return d_internal_option_env_assign(_env,
                                        _scope,
                                        _var,
                                        scratch,
                                        length,
                                        _source);
}

/**
 * @brief A statement whose name was found: "-name" removes the source's
 *        binding, "name" alone sets a bool, and "= value" assigns.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _text    the statement, trimmed.
 * @param[in]     _size    its length.
 * @param[in]     _at      where the name ended, past space.
 * @param[in]     _unset   1 when it began with '-'.
 * @param[in]     _scope   the name's scope.
 * @param[in]     _var     the name's variable.
 * @param[in]     _source  the source.
 * @return as d_option_env_put_from.
 */
static
struct dj_option_result
d_internal_option_env_act(
    struct dj_option_env* _env,
    const char*           _text,
    size_t                _size,
    size_t                _at,
    int                   _unset,
    uint32_t              _scope,
    uint32_t              _var,
    int32_t               _source
)
{
    size_t at = _at;

    // a name alone unsets, or sets a bool true
    if (at == _size)
    {
        if (_unset != 0)
        {
            return d_option_env_unset_from(_env,
                                           _scope,
                                           _var,
                                           _source);
        }

        const bool yes = true;

        return (d_option_env_var_at(_env,
                                    _var)->kind ==
                D_OPTION_ENV_KIND_BOOL)
                   ? d_internal_option_env_bind(_env,
                                                _scope,
                                                _var,
                                                _source,
                                                D_OPTION_ENV_KIND_BOOL,
                                                &yes)
                   : d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // an unset takes no value; anything else needs =
    if ( (_unset != 0) ||
         (_text[at] != '=') )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // past the = and the blanks after it
    do
    {
        ++at;
    } while ( (at < _size) &&
              (d_internal_option_env_is_space(_text[at]) != 0) );

    // an unquoted value is the rest; a quoted one must end the statement
    if ( (at == _size) ||
         (_text[at] != '"') )
    {
        return d_internal_option_env_assign(_env,
                                            _scope,
                                            _var,
                                            _text + at,
                                            _size - at,
                                            _source);
    }

    size_t close = at + 1u;

    // a quoted value runs to its closing quote
    while ( (close < _size) &&
            (_text[close] != '"') )
    {
        close += (_text[close] == '\\') ? 2u : 1u;
    }

    // text after the closing quote is refused
    if (close != _size - 1u)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    return d_internal_option_env_quoted(_env,
                                        _scope,
                                        _var,
                                        _text + at + 1u,
                                        close - at - 1u,
                                        _source);
}

/**
 * @brief Carries out one statement, given as a counted text.
 *
 * @param[in,out] _env     the frame.
 * @param[in]     _text    the statement.
 * @param[in]     _size    its length.
 * @param[in]     _source  the source.
 * @return as d_option_env_put_from.
 */
static
struct dj_option_result
d_internal_option_env_statement(
    struct dj_option_env* _env,
    const char*           _text,
    size_t                _size,
    int32_t               _source
)
{
    const char* text  = _text;
    size_t      size  = _size;
    uint32_t    scope = D_OPTION_ENV_GLOBAL;

    d_internal_option_env_trim(&text,
                               &size);

    const int unset = ( (size > 0u) &&
                        (text[0] == '-') ) ? 1 : 0;

    // the name: an identifier, with an optional "frame." and "scope."
    size_t at = (size_t)unset;

    // the name runs over name characters and dots
    while ( (at < size) &&
            ( (d_internal_option_env_is_name_char(text[at]) != 0) ||
              (text[at] == '.') ) )
    {
        ++at;
    }

    const struct dj_option_result var = d_option_env_resolve(_env,
                                                             text + unset,
                                                             at - (size_t)unset,
                                                             &scope);

    // skip the blanks after the name
    while ( (at < size) &&
            (d_internal_option_env_is_space(text[at]) != 0) )
    {
        ++at;
    }

    // a name the frame does not know
    if (!var.is_ok)
    {
        return (at == (size_t)unset)
                   ? d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT)
                   : var;
    }

    return d_internal_option_env_act(_env,
                                     text,
                                     size,
                                     at,
                                     unset,
                                     scope,
                                     var.payload.value,
                                     _source);
}

/*
d_internal_option_env_put_from_unlocked
  The work of d_option_env_put_from, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_put_from_unlocked(
    struct dj_option_env* _env,
    const char*           _statement,
    int32_t               _source
)
{
    // a frame, a statement and a source in range are needed
    if ( (_env == NULL)        ||
         (_statement == NULL)  ||
         (d_internal_option_env_source_ok(_source) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    return d_internal_option_env_statement(_env,
                                           _statement,
                                           strlen(_statement),
                                           _source);
}

/*
d_option_env_put_from
  One statement: the whole string.
*/
struct dj_option_result
d_option_env_put_from(
    struct dj_option_env* _env,
    const char*           _statement,
    int32_t               _source
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_put_from_unlocked(_env,
                                                     _statement,
                                                     _source);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_put_unlocked
  The work of d_option_env_put, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_put_unlocked(
    struct dj_option_env* _env,
    const char*           _statement
)
{
    return d_option_env_put_from(_env,
                                 _statement,
                                 D_OPTION_ENV_SOURCE_PROGRAM);
}

/*
d_option_env_put
  From the program.
*/
struct dj_option_result
d_option_env_put(
    struct dj_option_env* _env,
    const char*           _statement
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_put_unlocked(_env,
                                                _statement);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_put_n_from_unlocked
  The work of d_option_env_put_n_from, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_put_n_from_unlocked(
    struct dj_option_env* _env,
    const char*           _statement,
    size_t                _size,
    int32_t               _source
)
{
    // a frame, a statement for its size and a source in range are needed
    if ( (_env == NULL)     ||
         ( (_statement == NULL) &&
           (_size != 0u) )  ||
         (d_internal_option_env_source_ok(_source) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    return d_internal_option_env_statement(_env,
                                           (_statement != NULL) ? _statement
                                                                : "",
                                           _size,
                                           _source);
}

/*
d_option_env_put_n_from
  A counted statement: the same parser, given the length.
*/
struct dj_option_result
d_option_env_put_n_from(
    struct dj_option_env* _env,
    const char*           _statement,
    size_t                _size,
    int32_t               _source
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_put_n_from_unlocked(_env,
                                                       _statement,
                                                       _size,
                                                       _source);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_statement_end_unlocked
  The work of d_option_env_statement_end, without the lock.
*/
static
size_t
d_internal_option_env_statement_end_unlocked(
    const char* _script,
    size_t      _at
)
{
    // no script ends where it starts
    if (_script == NULL)
    {
        return _at;
    }

    int quoted = 0;

    // to a ; or a newline outside quotes
    while ( (_script[_at] != '\0') &&
            ( (quoted != 0) ||
              ( (_script[_at] != ';')   &&
                (_script[_at] != '\n')  &&
                (_script[_at] != '#') ) ) )
    {
        // an escape inside quotes skips the character after
        if ( (_script[_at] == '\\')  &&
             (quoted != 0)           &&
             (_script[_at + 1u] != '\0') )
        {
            ++_at;
        }
        // a quote opens or closes
        else if (_script[_at] == '"')
        {
            quoted = !quoted;
        }

        ++_at;
    }

    return _at;
}

/*
d_option_env_statement_end
  A backslash inside quotes escapes the next character, so an escaped quote
does not end the quoted text.
*/
size_t
d_option_env_statement_end(
    const char* _script,
    size_t      _at
)
{
    size_t result = 0u;

    d_internal_option_env_write_begin();
    result = d_internal_option_env_statement_end_unlocked(_script,
                                                          _at);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_load_from_unlocked
  The work of d_option_env_load_from, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_load_from_unlocked(
    struct dj_option_env* _env,
    const char*           _script,
    int32_t               _source,
    size_t*               _error_offset
)
{
    size_t   at    = 0u;
    uint32_t count = 0u;

    // a frame, a script and a source in range are needed
    if ( (_env == NULL)     ||
         (_script == NULL)  ||
         (d_internal_option_env_source_ok(_source) == 0) )
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    // each statement, to the script's end
    while (_script[at] != '\0')
    {
        const size_t start = at;

        at = d_option_env_statement_end(_script,
                                        at);

        const char* text = _script + start;
        size_t      size = at - start;

        d_internal_option_env_trim(&text,
                                   &size);

        // a statement with anything in it is put
        if (size > 0u)
        {
            const struct dj_option_result result =
                d_internal_option_env_statement(_env,
                                                text,
                                                size,
                                                _source);

            if (!result.is_ok)
            {
                // where the failing statement starts, when asked
                if (_error_offset != NULL)
                {
                    *_error_offset = (size_t)(text - _script);
                }

                return result;
            }

            ++count;
        }

        // a comment runs to its line's end
        if (_script[at] == '#')
        {
            // on to the line's end
            while ( (_script[at] != '\0') &&
                    (_script[at] != '\n') )
            {
                ++at;
            }
        }

        // and past it
        if (_script[at] != '\0')
        {
            ++at;
        }
    }

    return d_option_ok(count);
}

/*
d_option_env_load_from
  A statement ends at ';', a line break or '#' outside quotes; a comment
runs to its line's end. Empty statements are skipped.
*/
struct dj_option_result
d_option_env_load_from(
    struct dj_option_env* _env,
    const char*           _script,
    int32_t               _source,
    size_t*               _error_offset
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_load_from_unlocked(_env,
                                                      _script,
                                                      _source,
                                                      _error_offset);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_load_unlocked
  The work of d_option_env_load, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_load_unlocked(
    struct dj_option_env* _env,
    const char*           _script,
    size_t*               _error_offset
)
{
    return d_option_env_load_from(_env,
                                  _script,
                                  D_OPTION_ENV_SOURCE_PROGRAM,
                                  _error_offset);
}

/*
d_option_env_load
  From the program.
*/
struct dj_option_result
d_option_env_load(
    struct dj_option_env* _env,
    const char*           _script,
    size_t*               _error_offset
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_load_unlocked(_env,
                                                 _script,
                                                 _error_offset);
    d_internal_option_env_write_end();

    return result;
}

/**
 * @brief An environment variable's name for a declared name, in a scope or
 *        none: the prefix, then the scope's name upper-cased and '_', then
 *        the name upper-cased (option_env's decision 47).
 *
 * @param[in]  _prefix  the prefix.
 * @param[in]  _scope   the scope's name; null for none.
 * @param[in]  _name    the name; may be null.
 * @param[out] _key     where; D_INTERNAL_OPTION_ENV_SCRATCH bytes.
 * @return 1 when made; 0 for no name, or one too long to ask for.
 */
static
int
d_internal_option_env_key(
    const char* _prefix,
    const char* _scope,
    const char* _name,
    char*       _key
)
{
    const size_t length = strlen(_prefix);
    const size_t scope  = (_scope != NULL) ? strlen(_scope) + 1u : 0u;
    const size_t size   = (_name != NULL) ? strlen(_name) : 0u;
    size_t       at     = length;

    // no name, or a key too long for the buffer
    if ( (_name == NULL) ||
         (length + scope + size >= D_INTERNAL_OPTION_ENV_SCRATCH) )
    {
        return 0;
    }

    memcpy(_key,
           _prefix,
           length);

    // the scope in upper case
    for (size_t c = 0u; c + 1u < scope; ++c)
    {
        _key[at++] = d_internal_option_env_upper(_scope[c]);
    }

    // then a _ between scope and name
    if (scope != 0u)
    {
        _key[at++] = '_';
    }

    // the name in upper case, terminator and all
    for (size_t c = 0u; c <= size; ++c)
    {
        _key[at + c] = d_internal_option_env_upper(_name[c]);
    }

    return 1;
}

/**
 * @brief Asks for one variable through the reader the frame's chain gives, or
 *        the build's, D_CFG_OPTION_ENV_GETENV.
 *
 * @param[in]  _env     the frame.
 * @param[in]  _key     the variable's name.
 * @param[out] _value   where; D_CFG_OPTION_ENV_VALUE_MAX bytes.
 * @param[out] _length  the value's length, or the length it needs.
 * @return as fn_option_env_getenv: 1, 0 or -1; -1 too for a reader that
 *         claims a value as long as the room it was given, or longer.
 */
static
int32_t
d_internal_option_env_ask(
    const struct dj_option_env* _env,
    const char*                 _key,
    char*                       _value,
    size_t*                     _length
)
{
    fn_option_env_getenv reader  = D_CFG_OPTION_ENV_GETENV;
    void*                context = NULL;

    // the nearest frame's reader
    for (const struct dj_option_env* f = _env; f != NULL; f = f->parent)
    {
        if (f->reader != NULL)
        {
            reader  = f->reader;
            context = f->reader_context;

            break;
        }
    }

    *_length = 0u;
    int32_t read = reader(context,
                          _key,
                          _value,
                          (size_t)D_CFG_OPTION_ENV_VALUE_MAX,
                          _length);

    // a value as long as the buffer may have been cut
    if ( (read == 1) &&
         (*_length >= (size_t)D_CFG_OPTION_ENV_VALUE_MAX) )
    {
        return -1;
    }

    return (read == 1) ? 1 : ( (read == 0) ? 0 : -1 );
}

/*
d_option_env_getenv_c
  The runtime's d_getenv_copy, which is getenv_s under the Microsoft runtime
and getenv elsewhere. It asks first how long the value is, with no room, and
copies it only when it fits, so a room too small, or a variable unset, is
left as the caller had it. ERANGE is a room too small, with the length the
value needs; ENOENT is unset, and so is EINVAL, a name no variable can have
(null, empty, or holding an '='), as getenv answers it.
*/
int32_t
d_option_env_getenv_c(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
)
{
    size_t length = 0u;
    int    status = d_getenv_copy(_name,
                                  NULL,
                                  0u,
                                  &length);

    (void)_context;

    // a value measured to fit the buffer is copied into it
    if ( (status == ERANGE)  &&
         (_value != NULL)    &&
         (length < _size) )
    {
        status = d_getenv_copy(_name,
                               _value,
                               _size,
                               &length);
    }

    // its length, when asked
    if (_length != NULL)
    {
        *_length = length;
    }

    if (status == 0)
    {
        return 1;
    }

    return (status == ERANGE) ? -1 : 0;
}

/*
d_internal_option_env_set_getenv_unlocked
  The work of d_option_env_set_getenv, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_set_getenv_unlocked(
    struct dj_option_env* _env,
    fn_option_env_getenv  _reader,
    void*                 _context
)
{
    // a frame is needed
    if (_env == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    _env->reader         = _reader;
    _env->reader_context = (_reader != NULL) ? _context : NULL;

    return d_option_ok(0u);
}

/*
d_option_env_set_getenv
  Kept as given; a frame beneath sees it through its chain.
*/
struct dj_option_result
d_option_env_set_getenv(
    struct dj_option_env* _env,
    fn_option_env_getenv  _reader,
    void*                 _context
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_set_getenv_unlocked(_env,
                                                       _reader,
                                                       _context);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_reason_of_unlocked
  The work of d_option_env_reason_of, without the lock.
*/
static
int32_t
d_internal_option_env_reason_of_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    int32_t                     _source,
    const char*                 _value,
    size_t                      _size,
    int32_t                     _status
)
{
    const struct dj_option_env_var* decl = NULL;
    struct dj_option_env_value      value = { 0 };

    switch (_status)
    {
        case D_OPTION_STATUS_OK:
            return (int32_t)D_OPTION_ENV_REASON_NONE;
        case D_OPTION_STATUS_KEY_ABSENT:
        case D_OPTION_STATUS_KEY_TYPE_MISMATCH:
            return (int32_t)D_OPTION_ENV_REASON_NAME;
        case D_OPTION_STATUS_VALUE_TYPE_MISMATCH:
            return (int32_t)D_OPTION_ENV_REASON_KIND;
        case D_OPTION_STATUS_BUFFER_TOO_SMALL:
        case D_OPTION_STATUS_CAPACITY:
        case D_OPTION_STATUS_VALUE_CAPACITY:
        case D_OPTION_STATUS_NO_MEMORY:
            return (int32_t)D_OPTION_ENV_REASON_ROOM;
        case D_OPTION_STATUS_POLICY_REJECTED:
        case D_OPTION_STATUS_INVALID_ARGUMENT:
            break;
        default:
            return (int32_t)D_OPTION_ENV_REASON_ARGUMENT;
    }

    // a source out of range, or a variable the frame cannot answer for
    if ( (d_internal_option_env_source_ok(_source) == 0)  ||
         (d_internal_option_env_check(_env,
                                      _scope,
                                      _var,
                                      &decl) !=
          (int32_t)D_OPTION_STATUS_OK)                    ||
         ( (_value == NULL) &&
           (_size != 0u) ) )
    {
        return (int32_t)D_OPTION_ENV_REASON_ARGUMENT;
    }

    // a refusal by source, or by policy
    if (_status == (int32_t)D_OPTION_STATUS_POLICY_REJECTED)
    {
        return ((decl->refused & D_OPTION_ENV_REFUSES(_source)) != 0u)
                   ? (int32_t)D_OPTION_ENV_REASON_SOURCE
                   : (int32_t)D_OPTION_ENV_REASON_UNBUILT;
    }

    // a name a choice or flags lacks is not one of them, however it reads
    if ( (decl->kind == D_OPTION_ENV_KIND_CHOICE) ||
         (decl->kind == D_OPTION_ENV_KIND_FLAGS) )
    {
        return (int32_t)D_OPTION_ENV_REASON_CHOICE;
    }

    // a text could only be refused for its argument
    if (decl->kind == D_OPTION_ENV_KIND_TEXT)
    {
        return (int32_t)D_OPTION_ENV_REASON_ARGUMENT;
    }

    // an int read whole was refused by its range; otherwise by its reader
    return ( (decl->kind == D_OPTION_ENV_KIND_INT) &&
             (d_internal_option_env_parse(_env,
                                          _scope,
                                          _var,
                                          decl,
                                          (_value != NULL) ? _value : "",
                                          _size,
                                          &value) ==
              (int32_t)D_OPTION_STATUS_OK) )
               ? (int32_t)D_OPTION_ENV_REASON_RANGE
               : (int32_t)D_OPTION_ENV_REASON_TEXT;
}

/*
d_option_env_reason_of
  The status narrows the rule: a name, a kind and room have one each. A
refused source and an unbuilt value share POLICY_REJECTED, told apart by the
row's refused bits; INVALID_ARGUMENT is the kind's reader or the values it
accepts, told apart by reading the text again.
*/
int32_t
d_option_env_reason_of(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    int32_t                     _source,
    const char*                 _value,
    size_t                      _size,
    int32_t                     _status
)
{
    int32_t  result = 0;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_reason_of_unlocked(_env,
                                                          _scope,
                                                          _var,
                                                          _source,
                                                          _value,
                                                          _size,
                                                          _status);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

// dj_internal_option_env_reason_names
//   variable: each reason's stock words, by number.
static const char* const dj_internal_option_env_reason_names[] =
{
    "",
    "no such setting",
    "a value of another kind",
    "not taken from this source",
    "not built into this program",
    "out of range",
    "not one of its names",
    "not readable as its kind",
    "no room to bind it",
    "a bad argument",
    "no such djin"
};

/*
d_option_env_reason_name
  A table indexed by the reason, so a reason and its name cannot drift apart in
a switch; a number outside the table reads as "?".
*/
const char*
d_option_env_reason_name(
    int32_t _reason
)
{
    return ( (_reason >= 0) &&
             ((size_t)_reason <
                  (sizeof(dj_internal_option_env_reason_names) /
                   sizeof(dj_internal_option_env_reason_names[0]))) )
               ? dj_internal_option_env_reason_names[_reason]
               : "?";
}

/*
d_internal_option_env_refuses_unlocked
  The work of d_option_env_refuses, without the lock.
*/
static
int
d_internal_option_env_refuses_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    int32_t                     _source
)
{
    const struct dj_option_env_var* decl = NULL;

    // a source out of range, or a variable the frame cannot answer for
    if ( (d_internal_option_env_source_ok(_source) == 0) ||
         (d_internal_option_env_check(_env,
                                      _scope,
                                      _var,
                                      &decl) !=
          (int32_t)D_OPTION_STATUS_OK) )
    {
        return -1;
    }

    return ((decl->refused & D_OPTION_ENV_REFUSES(_source)) != 0u) ? 1 : 0;
}

/*
d_option_env_refuses
  The row as binding finds it, then its bit for the source.
*/
int
d_option_env_refuses(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    int32_t                     _source
)
{
    int      result = 0;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_refuses_unlocked(_env,
                                                        _scope,
                                                        _var,
                                                        _source);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/**
 * @brief A variable's full name as the registry resolves it.
 *
 * @param[in]  _env       the frame that declares it.
 * @param[in]  _name      the variable's name.
 * @param[out] _buffer    the full name, cut to fit and NUL-terminated.
 * @param[in]  _capacity  the buffer's room, in bytes.
 *
 * A djin's frame - one with a name and a parent - puts its name and a dot
 * before it; a root's, or a lone frame's, stands alone.
 */
static
void
d_internal_option_env_setting(
    const struct dj_option_env* _env,
    const char*                 _name,
    char*                       _buffer,
    size_t                      _capacity
)
{
    const int qualified = ( (_env->parent != NULL)  &&
                            (_env->name != NULL)    &&
                            (_env->name[0] != '\0') );

    (void)snprintf(_buffer,
                   _capacity,
                   qualified ? "%s.%s" : "%s%s",
                   qualified ? _env->name : "",
                   _name);

    return;
}

// dj_internal_option_env_import
//   struct: an import's state from one variable to the next: where it binds,
// whom it tells, what it has bound, and the room it reads a value into.
struct dj_internal_option_env_import
{
    struct dj_option_env*   env;
    const char*             prefix;
    fn_option_env_report    report;
    void*                   context;
    uint32_t                count;
    struct dj_option_result failure;
    char                    key[D_INTERNAL_OPTION_ENV_SCRATCH];
    char                    setting[D_INTERNAL_OPTION_ENV_SCRATCH];
    char                    value[D_CFG_OPTION_ENV_VALUE_MAX];
};

/**
 * @brief Keeps an import's first failure, and tells its report of a value
 *        it could not bind, under the variable's name as read and the
 *        setting's full name: "desc.shelf.ring" in a scope.
 *
 * @param[in,out] _import    the import; its key the name that was read.
 * @param[in]     _scope     the scope's name; null for none.
 * @param[in]     _scope_id  its id; D_OPTION_ENV_GLOBAL for none.
 * @param[in]     _var       the variable.
 * @param[in]     _value     the value as the report gives it.
 * @param[in]     _size      its length.
 * @param[in]     _result    the failure.
 */
static
void
d_internal_option_env_import_refused(
    struct dj_internal_option_env_import* _import,
    const char*                           _scope,
    uint32_t                              _scope_id,
    uint32_t                              _var,
    const char*                           _value,
    size_t                                _size,
    struct dj_option_result               _result
)
{
    const struct dj_option_env_var* const decl =
        d_option_env_var_at(_import->env,
                            _var);
    char                        name[D_INTERNAL_OPTION_ENV_SCRATCH] = { 0 };
    struct dj_option_env_report report = { 0 };

    // the first refusal is the one returned
    if (_import->failure.is_ok)
    {
        _import->failure = _result;
    }

    // nobody to tell
    if (_import->report == NULL)
    {
        return;
    }

    (void)snprintf(name,
                   sizeof(name),
                   (_scope != NULL) ? "%s.%s" : "%s%s",
                   (_scope != NULL) ? _scope : "",
                   decl->name);
    d_internal_option_env_setting(_import->env,
                                  name,
                                  _import->setting,
                                  sizeof(_import->setting));
    report.size     = (uint32_t)sizeof(report);
    report.source   = D_OPTION_ENV_SOURCE_ENVIRONMENT;
    report.variable = _import->key;
    report.value    = _value;
    report.setting  = _import->setting;
    report.frame    = _import->env;
    report.scope    = _scope_id;
    report.var      = _var;
    report.result   = _result;
    report.reason   = d_option_env_reason_of(_import->env,
                                             _scope_id,
                                             _var,
                                             D_OPTION_ENV_SOURCE_ENVIRONMENT,
                                             _value,
                                             _size,
                                             _result.payload.error);
    _import->report(_import->context,
                    &report);

    return;
}

/**
 * @brief Reads one variable in one scope, by its name and then its alias,
 *        and binds what it reads there, from the environment.
 *
 * @param[in,out] _import    the import.
 * @param[in]     _scope     the scope's name; null for none.
 * @param[in]     _scope_id  its id; D_OPTION_ENV_GLOBAL for none.
 * @param[in]     _var       the variable.
 */
static
void
d_internal_option_env_import_one(
    struct dj_internal_option_env_import* _import,
    const char*                           _scope,
    uint32_t                              _scope_id,
    uint32_t                              _var
)
{
    const struct dj_option_env_var* const decl =
        d_option_env_var_at(_import->env,
                            _var);
    size_t  length = 0u;
    int32_t read   = 0;
    char    size[48] = { 0 };

    // the variable by its name
    if (d_internal_option_env_key(_import->prefix,
                                  _scope,
                                  decl->name,
                                  _import->key) != 0)
    {
        read = d_internal_option_env_ask(_import->env,
                                         _import->key,
                                         _import->value,
                                         &length);
    }

    // else by its alias
    if ( (read == 0) &&
         (d_internal_option_env_key(_import->prefix,
                                    _scope,
                                    decl->alias,
                                    _import->key) != 0) )
    {
        read = d_internal_option_env_ask(_import->env,
                                         _import->key,
                                         _import->value,
                                         &length);
    }

    // neither is in the environment
    if (read == 0)
    {
        return;
    }

    // too long to hold: refused whole, and said by its length
    if (read < 0)
    {
        (void)snprintf(size,
                       sizeof(size),
                       "(%lu bytes)",
                       (unsigned long)length);
        d_internal_option_env_import_refused(
            _import,
            _scope,
            _scope_id,
            _var,
            size,
            strlen(size),
            d_option_fail((int32_t)D_OPTION_STATUS_CAPACITY));

        return;
    }

    const struct dj_option_result result =
        d_internal_option_env_assign(_import->env,
                                     _scope_id,
                                     _var,
                                     _import->value,
                                     length,
                                     D_OPTION_ENV_SOURCE_ENVIRONMENT);

    // a value taken is counted
    if (result.is_ok)
    {
        ++_import->count;

        return;
    }

    d_internal_option_env_import_refused(_import,
                                         _scope,
                                         _scope_id,
                                         _var,
                                         _import->value,
                                         length,
                                         result);

    return;
}

#if D_CFG_OPTION_ENV_SCOPED_IMPORT

/**
 * @brief Reads each visible variable in each scope the frame sees, as the
 *        global reads read it.
 *
 * @param[in,out] _import  the import under way.
 */
static
void
d_internal_option_env_import_scoped(
    struct dj_internal_option_env_import* _import
)
{
    struct dj_option_env* const env = _import->env;

    // each frame from this one out, and each scope it sees
    for (const struct dj_option_env* f = env; f != NULL; f = f->parent)
    {
        // each scope of the frame
        for (uint32_t i = 0u; i < f->scope_count; ++i)
        {
            const uint32_t scope = d_internal_option_env_scope_seen(env,
                                                                    f,
                                                                    i);

            // each variable, under the scope
            for (uint32_t k = 0u;
                 ( (scope != D_OPTION_ENV_GLOBAL) &&
                   (k < d_option_env_var_count(env)) );
                 ++k)
            {
                const uint32_t var = d_option_env_var_id(env,
                                                         k);

                if (d_internal_option_env_visible(env,
                                                  var) != 0)
                {
                    d_internal_option_env_import_one(_import,
                                                     f->scopes[i],
                                                     scope,
                                                     var);
                }
            }
        }
    }

    return;
}

#else

/**
 * @brief Reads nothing in scopes: scoped imports are not built.
 *
 * @param[in,out] _import  the import under way, unused.
 */
static
void
d_internal_option_env_import_scoped(
    struct dj_internal_option_env_import* _import
)
{
    (void)_import;

    return;
}

#endif  // D_CFG_OPTION_ENV_SCOPED_IMPORT

/*
d_internal_option_env_import_each_unlocked
  The work of d_option_env_import_each, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_import_each_unlocked(
    struct dj_option_env* _env,
    const char*           _prefix,
    fn_option_env_report  _report,
    void*                 _context
)
{
    struct dj_internal_option_env_import import = { 0 };

    // a frame is needed
    if (_env == NULL)
    {
        return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
    }

    import.env     = _env;
    import.prefix  = (_prefix != NULL) ? _prefix : "";
    import.report  = _report;
    import.context = _context;
    import.count   = 0u;
    import.failure = d_option_ok(0u);

    // each variable, global
    for (uint32_t k = 0u; k < d_option_env_var_count(_env); ++k)
    {
        const uint32_t var = d_option_env_var_id(_env,
                                                 k);

        if (d_internal_option_env_visible(_env,
                                          var) != 0)
        {
            d_internal_option_env_import_one(&import,
                                             NULL,
                                             D_OPTION_ENV_GLOBAL,
                                             var);
        }
    }

    // with scoped imports, the same in each scope the frame sees
    d_internal_option_env_import_scoped(&import);

    return import.failure.is_ok ? d_option_ok(import.count) : import.failure;
}

/*
d_option_env_import_each
  One read per visible variable that its name reaches - a name an inner
declaration hides is the inner one's - and one for its alias when the name
is unset; then, with D_CFG_OPTION_ENV_SCOPED_IMPORT, the same in each scope
the frame sees. Every variable is tried; each refusal goes to the report,
under the name that was read, and the first is the one returned.
*/
struct dj_option_result
d_option_env_import_each(
    struct dj_option_env* _env,
    const char*           _prefix,
    fn_option_env_report  _report,
    void*                 _context
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_import_each_unlocked(_env,
                                                        _prefix,
                                                        _report,
                                                        _context);
    d_internal_option_env_write_end();

    return result;
}

/*
d_internal_option_env_import_unlocked
  The work of d_option_env_import, without the lock.
*/
static
struct dj_option_result
d_internal_option_env_import_unlocked(
    struct dj_option_env* _env,
    const char*           _prefix
)
{
    return d_option_env_import_each(_env,
                                    _prefix,
                                    D_INTERNAL_OPTION_ENV_STOCK_REPORT,
                                    NULL);
}

/*
d_option_env_import
  Every failure but the first unreported, or each to the stock report, as
D_CFG_OPTION_ENV_IMPORT_REPORT says.
*/
struct dj_option_result
d_option_env_import(
    struct dj_option_env* _env,
    const char*           _prefix
)
{
    struct dj_option_result result = { 0 };

    d_internal_option_env_write_begin();
    result = d_internal_option_env_import_unlocked(_env,
                                                   _prefix);
    d_internal_option_env_write_end();

    return result;
}


//==============================================================================
// 9.  WRITING TEXT
//==============================================================================

/**
 * @brief Appends text to a bounded buffer, counting all of it.
 *
 * @param[out]    _buffer    the buffer; may be null when _capacity is 0.
 * @param[in]     _capacity  its size.
 * @param[in,out] _length    the text's length so far.
 * @param[in]     _text      what to append.
 * @param[in]     _size      its length.
 */
static
void
d_internal_option_env_append(
    char*       _buffer,
    size_t      _capacity,
    size_t*     _length,
    const char* _text,
    size_t      _size
)
{
    // copy what fits, leaving room for the terminator
    for (size_t i = 0u; i < _size; ++i)
    {
        if (*_length + 1u < _capacity)
        {
            _buffer[*_length] = _text[i];
        }

        ++*_length;
    }

    return;
}

/**
 * @brief Writes an int64_t in decimal into a buffer of 24 bytes.
 *
 * @param[out] _buffer  the buffer.
 * @param[in]  _value   the value.
 * @return the digits' length.
 */
static
size_t
d_internal_option_env_decimal(
    char    _buffer[24],
    int64_t _value
)
{
    char     digits[24] = { 0 };
    size_t   count     = 0u;
    size_t   length    = 0u;
    uint64_t magnitude = (_value < 0) ? ((uint64_t)0u - (uint64_t)_value)
                                      : (uint64_t)_value;

    // the digits, from the right
    do
    {
        digits[count++] = (char)('0' + (int)(magnitude % 10u));
        magnitude      /= 10u;
    } while (magnitude != 0u);

    // a negative value takes its sign
    if (_value < 0)
    {
        _buffer[length++] = '-';
    }

    // the digits in order
    while (count > 0u)
    {
        _buffer[length++] = digits[--count];
    }

    return length;
}

/**
 * @brief The name with the most bits a value still has, each of them in it.
 *
 * @param[in] _decl  the variable.
 * @param[in] _left  the bits still to name.
 * @return the name's index, or -1 when no name fits.
 */
static
int32_t
d_internal_option_env_widest(
    const struct dj_option_env_var* _decl,
    int64_t                         _left
)
{
    int32_t best       = -1;
    int     best_count = 0;

    // the name covering the most bits still left
    for (uint32_t i = 0u; i < _decl->name_count; ++i)
    {
        const int64_t bits  = _decl->names[i].value;
        int           count = 0;

        // a name with no bits, or bits not left, is passed over
        if ( (bits == 0) ||
             ((bits & ~_left) != 0) )
        {
            continue;
        }

        // its bits, counted
        for (uint64_t b = (uint64_t)bits; b != 0u; b &= b - 1u)
        {
            ++count;
        }

        if (count > best_count)
        {
            best       = (int32_t)i;
            best_count = count;
        }
    }

    return best;
}

/**
 * @brief Writes flags as names joined by '|': the name with the most bits
 *        that the value still has, each time, and any bits no name covers
 *        as one hexadecimal number.
 *
 * @param[in]     _decl      the variable.
 * @param[in]     _value     the value.
 * @param[out]    _buffer    as d_option_env_format.
 * @param[in]     _capacity  its size.
 * @param[in,out] _length    the text's length so far.
 */
static
void
d_internal_option_env_format_flags(
    const struct dj_option_env_var* _decl,
    int64_t                         _value,
    char*                           _buffer,
    size_t                          _capacity,
    size_t*                         _length
)
{
    static const char HEX[] = "0123456789abcdef";
    int64_t           left  = _value;
    const char*       zero  = "0";

    // names until no bits are left
    for (int first = 1; left != 0; first = 0)
    {
        const int32_t best = d_internal_option_env_widest(_decl,
                                                          left);

        // names after the first are separated
        if (first == 0)
        {
            d_internal_option_env_append(_buffer,
                                         _capacity,
                                         _length,
                                         "|",
                                         1u);
        }

        // bits no name covers, as one number
        if (best < 0)
        {
            char   digits[20] = { 0 };
            size_t count = 0u;

            // bits no name covers, in hex
            for (uint64_t rest = (uint64_t)left; rest != 0u; rest >>= 4)
            {
                digits[count++] = HEX[rest & 0x0Fu];
            }

            d_internal_option_env_append(_buffer,
                                         _capacity,
                                         _length,
                                         "0x",
                                         2u);

            while (count > 0u)
            {
                d_internal_option_env_append(_buffer,
                                             _capacity,
                                             _length,
                                             &digits[--count],
                                             1u);
            }

            return;
        }

        d_internal_option_env_append(_buffer,
                                     _capacity,
                                     _length,
                                     _decl->names[best].name,
                                     strlen(_decl->names[best].name));
        left &= ~_decl->names[best].value;
    }

    // nothing set: a name for 0, or 0
    if (_value == 0)
    {
        // a value of zero takes the name for zero
        for (uint32_t i = 0u; i < _decl->name_count; ++i)
        {
            if (_decl->names[i].value == 0)
            {
                zero = _decl->names[i].name;
                break;
            }
        }

        d_internal_option_env_append(_buffer,
                                     _capacity,
                                     _length,
                                     zero,
                                     strlen(zero));
    }

    return;
}

/**
 * @brief Writes a double so strtod reads it back exactly, in the fewest
 *        digits that do - "0.1", not "0.10000000000000001", as JSON's
 *        reals are written (the log's decision 51) - with '.' for the
 *        locale's decimal point.
 *
 * @param[in]     _real      the value.
 * @param[out]    _buffer    as d_option_env_format.
 * @param[in]     _capacity  its size.
 * @param[in,out] _length    the text's length so far.
 * @return 1, or 0 when snprintf failed.
 */
static
int
d_internal_option_env_format_real(
    double  _real,
    char*   _buffer,
    size_t  _capacity,
    size_t* _length
)
{
    char                number[64] = { 0 };
    const struct lconv* locale = localeconv();
    const char*         point  = ( (locale != NULL)                 &&
                                   (locale->decimal_point != NULL)  &&
                                   (locale->decimal_point[0] != '\0') )
                                     ? locale->decimal_point
                                     : ".";
    const size_t        point_size = strlen(point);
    int                 written    = -1;
    size_t              i          = 0u;

    // 15 digits read back most doubles; 17 reads back every one
    for (int digits = 15; digits <= 17; ++digits)
    {
        written = snprintf(number,
                           sizeof(number),
                           "%.*g",
                           digits,
                           _real);

        // stop at the fewest digits that read back, or on failure
        if ( (written < 0)                        ||
             ((size_t)written >= sizeof(number))  ||
             (strtod(number,
                     NULL) == _real) )
        {
            break;
        }
    }

    // a value that will not format
    if ( (written < 0) ||
         ((size_t)written >= sizeof(number)) )
    {
        return 0;
    }

    while (i < (size_t)written)
    {
        // the locale's point, written as C's
        if (strncmp(number + i,
                    point,
                    point_size) == 0)
        {
            d_internal_option_env_append(_buffer,
                                         _capacity,
                                         _length,
                                         ".",
                                         1u);
            i += point_size;
        }
        else
        {
            d_internal_option_env_append(_buffer,
                                         _capacity,
                                         _length,
                                         number + i,
                                         1u);
            ++i;
        }
    }

    return 1;
}

/**
 * @brief Whether a text must be quoted to be read back as it is: empty,
 *        with space at either end, or holding a statement's end (';', '#',
 *        a line break), a quote, a backslash or another control character.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its length.
 * @return 1 or 0.
 */
static
int
d_internal_option_env_needs_quotes(
    const char* _text,
    size_t      _size
)
{
    const size_t size = _size;

    // an empty text, or blanks at either end, needs quotes
    if ( (size == 0u)               ||
         (_text[0] == ' ')          ||
         (_text[0] == '\t')         ||
         (_text[size - 1u] == ' ')  ||
         (_text[size - 1u] == '\t') )
    {
        return 1;
    }

    // so does any character a script treats specially
    for (size_t i = 0u; i < size; ++i)
    {
        const unsigned char c = (unsigned char)_text[i];

        if ( (c == ';')   ||
             (c == '#')   ||
             (c == '"')   ||
             (c == '\\')  ||
             (c < 0x20u)  ||
             (c == 0x7Fu) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Appends a text in double quotes, with the escapes a quoted value
 *        reads: \" \\ \n \r \t, and \xHH for any other control character.
 *
 * @param[out]    _buffer    the buffer; may be null when _capacity is 0.
 * @param[in]     _capacity  its size.
 * @param[in,out] _length    the text's length so far.
 * @param[in]     _text      the text.
 * @param[in]     _size      its length.
 */
static
void
d_internal_option_env_append_quoted(
    char*       _buffer,
    size_t      _capacity,
    size_t*     _length,
    const char* _text,
    size_t      _size
)
{
    static const char hex[] = "0123456789ABCDEF";

    d_internal_option_env_append(_buffer,
                                 _capacity,
                                 _length,
                                 "\"",
                                 1u);

    // each character, escaped where it must be
    for (const char* at = _text; at < _text + _size; ++at)
    {
        const unsigned char c         = (unsigned char)*at;
        char                escape[4] = { '\\', '\0', '\0', '\0' };
        size_t              size      = 2u;

        switch (c)
        {
            case '"':  escape[1] = '"';  break;
            case '\\': escape[1] = '\\'; break;
            case '\n': escape[1] = 'n';  break;
            case '\r': escape[1] = 'r';  break;
            case '\t': escape[1] = 't';  break;
            default:
                // a control character, as a hex escape
                if ( (c < 0x20u) ||
                     (c == 0x7Fu) )
                {
                    escape[1] = 'x';
                    escape[2] = hex[c >> 4];
                    escape[3] = hex[c & 0x0Fu];
                    size      = 4u;
                }
                else
                {
                    escape[0] = (char)c;
                    size      = 1u;
                }

                break;
        }

        d_internal_option_env_append(_buffer,
                                     _capacity,
                                     _length,
                                     escape,
                                     size);
    }

    d_internal_option_env_append(_buffer,
                                 _capacity,
                                 _length,
                                 "\"",
                                 1u);

    return;
}

/**
 * @brief Writes a value as text d_option_env_assign reads back, through one
 *        bounded appender, so the length is counted whether or not it fits:
 *        what d_option_env_format, _format_quoted and _check all write.
 *
 * @param[in]  _decl       the variable's declaration.
 * @param[in]  _value      the value; an INT's or a CHOICE's name, if any, in
 *                         its text.
 * @param[in]  _text_size  TEXT's length; (size_t)-1 for a NUL-terminated
 *                         text.
 * @param[in]  _quoted     non-zero to quote a TEXT that needs it.
 * @param[out] _buffer     where; may be null when _capacity is 0.
 * @param[in]  _capacity   its size.
 * @return the text's length, as snprintf counts it; (size_t)-1 when a real
 *         could not be written.
 */
static
size_t
d_internal_option_env_format_value(
    const struct dj_option_env_var*   _decl,
    const struct dj_option_env_value* _value,
    size_t                            _text_size,
    int32_t                           _quoted,
    char*                             _buffer,
    size_t                            _capacity
)
{
    const struct dj_option_env_var* const decl  = _decl;
    const struct dj_option_env_value      value = *_value;
    char                                  number[24] = { 0 };
    size_t                                length = 0u;
    size_t                                size   = 0u;

    if ( (value.kind == D_OPTION_ENV_KIND_TEXT) &&
         (value.text != NULL) )
    {
        size = (_text_size == (size_t)-1) ? strlen(value.text) : _text_size;

        if ( (_quoted != 0) &&
             (d_internal_option_env_needs_quotes(value.text,
                                                 size) != 0) )
        {
            d_internal_option_env_append_quoted(_buffer,
                                                _capacity,
                                                &length,
                                                value.text,
                                                size);

            if (_capacity != 0u)
            {
                _buffer[(length < _capacity) ? length
                                             : (_capacity - 1u)] = '\0';
            }

            return length;
        }
    }

    switch (value.kind)
    {
        case D_OPTION_ENV_KIND_BOOL:
            d_internal_option_env_append(_buffer,
                                         _capacity,
                                         &length,
                                         (value.integer != 0) ? "true"
                                                              : "false",
                                         (value.integer != 0) ? 4u : 5u);
            break;
        case D_OPTION_ENV_KIND_REAL:
            if (d_internal_option_env_format_real(value.real,
                                                  _buffer,
                                                  _capacity,
                                                  &length) == 0)
            {
                return (size_t)-1;
            }

            break;
        case D_OPTION_ENV_KIND_TEXT:
            if (value.text != NULL)
            {
                d_internal_option_env_append(_buffer,
                                             _capacity,
                                             &length,
                                             value.text,
                                             size);
            }

            break;
        case D_OPTION_ENV_KIND_FLAGS:
            d_internal_option_env_format_flags(decl,
                                               value.integer,
                                               _buffer,
                                               _capacity,
                                               &length);
            break;
        default:
            // INT and CHOICE: the value's name where it has one, else its
            // number
            if (value.text != NULL)
            {
                d_internal_option_env_append(_buffer,
                                             _capacity,
                                             &length,
                                             value.text,
                                             strlen(value.text));
            }
            else
            {
                d_internal_option_env_append(
                    _buffer,
                    _capacity,
                    &length,
                    number,
                    d_internal_option_env_decimal(number,
                                                  value.integer));
            }

            break;
    }

    if (_capacity != 0u)
    {
        _buffer[(length < _capacity) ? length : (_capacity - 1u)] = '\0';
    }

    return length;
}

/*
d_internal_option_env_format_unlocked
  The work of d_option_env_format, without the lock.
*/
static
size_t
d_internal_option_env_format_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    char*                       _buffer,
    size_t                      _capacity
)
{
    struct dj_option_env_value value = { 0 };

    // a buffer for its capacity, and a value, are needed
    if ( ( (_buffer == NULL) &&
           (_capacity != 0u) ) ||
         (!d_option_env_get(_env,
                            _scope,
                            _var,
                            &value).is_ok) )
    {
        return (size_t)-1;
    }

    return d_internal_option_env_format_value(d_option_env_var_at(_env,
                                                                  _var),
                                              &value,
                                              (size_t)-1,
                                              0,
                                              _buffer,
                                              _capacity);
}

/*
d_option_env_format
  The value in force, as d_internal_option_env_format_value writes it.
*/
size_t
d_option_env_format(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    char*                       _buffer,
    size_t                      _capacity
)
{
    size_t   result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_format_unlocked(_env,
                                                       _scope,
                                                       _var,
                                                       _buffer,
                                                       _capacity);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/*
d_internal_option_env_format_quoted_unlocked
  The work of d_option_env_format_quoted, without the lock.
*/
static
size_t
d_internal_option_env_format_quoted_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    char*                       _buffer,
    size_t                      _capacity
)
{
    struct dj_option_env_value value = { 0 };

    // a buffer for its capacity, and a value, are needed
    if ( ( (_buffer == NULL) &&
           (_capacity != 0u) ) ||
         (!d_option_env_get(_env,
                            _scope,
                            _var,
                            &value).is_ok) )
    {
        return (size_t)-1;
    }

    return d_internal_option_env_format_value(d_option_env_var_at(_env,
                                                                  _var),
                                              &value,
                                              (size_t)-1,
                                              1,
                                              _buffer,
                                              _capacity);
}

/*
d_option_env_format_quoted
  d_option_env_format's text, but a TEXT value in quotes when it needs them.
*/
size_t
d_option_env_format_quoted(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    char*                       _buffer,
    size_t                      _capacity
)
{
    size_t   result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_format_quoted_unlocked(_env,
                                                              _scope,
                                                              _var,
                                                              _buffer,
                                                              _capacity);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}

/**
 * @brief Fills a check's record as far as the caller's size reaches.
 *
 * @param[out] _checked  the record; its size member says how far.
 * @param[in]  _env      the frame checked.
 * @param[in]  _scope    the scope.
 * @param[in]  _var      the variable.
 * @param[in]  _reason   the check's reason.
 *
 * Nothing is written for a null record, or one too small for its first
 * members.
 */
static
void
d_internal_option_env_checked(
    struct dj_option_env_checked* _checked,
    const struct dj_option_env*   _env,
    uint32_t                      _scope,
    uint32_t                      _var,
    int32_t                       _reason
)
{
    // nowhere to put the check, or too short for it
    if ( (_checked == NULL) ||
         (_checked->size < (uint32_t)sizeof(struct dj_option_env_checked)) )
    {
        return;
    }

    _checked->reason = _reason;
    _checked->frame  = _env;
    _checked->scope  = (_env != NULL) ? _scope : D_OPTION_ENV_GLOBAL;
    _checked->var    = _var;

    return;
}

/**
 * @brief The value a check reads, and whether the row admits it from the
 *        source: the row's default, then the text read as the row's kind.
 *
 * @param[in]  _env         the frame.
 * @param[in]  _scope       the scope the name resolved to.
 * @param[in]  _var         the variable's id.
 * @param[in]  _source      the source the value would come from.
 * @param[in]  _value       the text; null for none.
 * @param[in]  _value_size  its length in bytes.
 * @param[out] _decl        the variable's row, as admitting it found it.
 * @param[out] _out         the value read.
 * @return OK, or the status reading or admitting the value failed with.
 *
 * Text is taken as it is and every other kind read, as binding it would. An
 * integral kind's value is offered to the row's rules as an int, and a
 * bool's too, for a row that lacks its true.
 */
static
int32_t
d_internal_option_env_check_read(
    const struct dj_option_env*      _env,
    uint32_t                         _scope,
    uint32_t                         _var,
    int32_t                          _source,
    const char*                      _value,
    size_t                           _value_size,
    const struct dj_option_env_var** _decl,
    struct dj_option_env_value*      _out
)
{
    const struct dj_option_env_var* decl   = d_option_env_var_at(_env,
                                                                 _var);
    int32_t                         status = (int32_t)D_OPTION_STATUS_OK;

    d_internal_option_env_default(decl,
                                  _out);

    // text is the value as it stands; every other kind is read
    if (decl->kind == D_OPTION_ENV_KIND_TEXT)
    {
        _out->text = (_value != NULL) ? _value : "";
    }
    else
    {
        status = d_internal_option_env_parse(_env,
                                             _scope,
                                             _var,
                                             decl,
                                             (_value != NULL) ? _value : "",
                                             _value_size,
                                             _out);
    }

    // the row's rules, for the value read
    if (status == (int32_t)D_OPTION_STATUS_OK)
    {
        const bool integral = ( (decl->kind == D_OPTION_ENV_KIND_INT)     ||
                                (decl->kind == D_OPTION_ENV_KIND_CHOICE)  ||
                                (decl->kind == D_OPTION_ENV_KIND_FLAGS) );
        const bool offered  = ( (integral) ||
                                (decl->kind == D_OPTION_ENV_KIND_BOOL) );

        status = d_internal_option_env_admit(
                     _env,
                     _scope,
                     _var,
                     _source,
                     integral ? D_OPTION_ENV_KIND_INT : decl->kind,
                     offered ? &_out->integer : NULL,
                     &decl);
    }

    *_decl = decl;

    return status;
}

/*
d_internal_option_env_check_from_unlocked
  The work of d_option_env_check_from, without the lock.
*/
static
size_t
d_internal_option_env_check_from_unlocked(
    const struct dj_option_env*   _env,
    const char*                   _name,
    size_t                        _name_size,
    const char*                   _value,
    size_t                        _value_size,
    int32_t                       _source,
    char*                         _buffer,
    size_t                        _capacity,
    struct dj_option_result*      _result,
    struct dj_option_env_checked* _checked
)
{
    const struct dj_option_env_var* decl   = NULL;
    uint32_t                        scope  = D_OPTION_ENV_GLOBAL;
    int32_t                         status = (int32_t)D_OPTION_STATUS_OK;
    struct dj_option_env_value      value  = { 0 };

    // needed: a frame, a name, a value for its size, a buffer for its capacity
    if ( (_env == NULL)           ||
         (_name == NULL)          ||
         ( (_value == NULL) &&
           (_value_size != 0u) )  ||
         ( (_buffer == NULL) &&
           (_capacity != 0u) )    ||
         (d_internal_option_env_source_ok(_source) == 0) )
    {
        status = (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT;
    }

    // an empty answer until one is written
    if ( (_buffer != NULL) &&
         (_capacity != 0u) )
    {
        _buffer[0] = '\0';
    }

    // the name addressed this frame, found or not, once the arguments hold
    const bool addressed = (status == (int32_t)D_OPTION_STATUS_OK);

    struct dj_option_result found = addressed
                                        ? d_option_env_resolve(_env,
                                                               _name,
                                                               _name_size,
                                                               &scope)
                                        : d_option_fail(status);
    status = found.is_ok ? status : found.payload.error;

    // the value the text gives, read as the row's kind and admitted
    if (status == (int32_t)D_OPTION_STATUS_OK)
    {
        status = d_internal_option_env_check_read(_env,
                                                  scope,
                                                  found.payload.value,
                                                  _source,
                                                  _value,
                                                  _value_size,
                                                  &decl,
                                                  &value);
    }

    // the outcome, when asked
    if (_result != NULL)
    {
        *_result = (status == (int32_t)D_OPTION_STATUS_OK)
                       ? d_option_ok(found.payload.value)
                       : d_option_fail(status);
    }

    const uint32_t var = found.is_ok ? found.payload.value
                                     : D_OPTION_ENV_NONE;

    d_internal_option_env_checked(_checked,
                                  addressed ? _env : NULL,
                                  scope,
                                  var,
                                  d_option_env_reason_of(_env,
                                                         scope,
                                                         var,
                                                         _source,
                                                         _value,
                                                         _value_size,
                                                         status));

    // a value that would not be taken is not formatted
    if (status != (int32_t)D_OPTION_STATUS_OK)
    {
        return (size_t)-1;
    }

    d_internal_option_env_name_value(decl,
                                     &value);

    return d_internal_option_env_format_value(decl,
                                              &value,
                                              _value_size,
                                              1,
                                              _buffer,
                                              _capacity);
}

/*
d_option_env_check_from
  assign_from's resolving and reading, and binding's admission, with the
value written where assign_from would bind it: nothing is bound and nothing
is copied, so the frame is as it was.
*/
size_t
d_option_env_check_from(
    const struct dj_option_env*   _env,
    const char*                   _name,
    size_t                        _name_size,
    const char*                   _value,
    size_t                        _value_size,
    int32_t                       _source,
    char*                         _buffer,
    size_t                        _capacity,
    struct dj_option_result*      _result,
    struct dj_option_env_checked* _checked
)
{
    size_t   result = 0u;
    uint32_t seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_check_from_unlocked(_env,
                                                           _name,
                                                           _name_size,
                                                           _value,
                                                           _value_size,
                                                           _source,
                                                           _buffer,
                                                           _capacity,
                                                           _result,
                                                           _checked);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}


//==============================================================================
// 10.  READING ON A HOT PATH
//==============================================================================

/*
d_internal_option_env_cached_unlocked
  The work of d_option_env_cached, without the lock.
*/
static
const struct dj_option_env_value*
d_internal_option_env_cached_unlocked(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_cache* _cache
)
{
    // no cache
    if (_cache == NULL)
    {
        return NULL;
    }

    const uint32_t generation = d_option_env_generation(_env);

    // a cache empty or stale is filled again
    if ( (_cache->filled == 0) ||
         (_cache->generation != generation) )
    {
        // a value not got leaves the cache zeroed
        if (!d_option_env_get(_env,
                              _scope,
                              _var,
                              &_cache->value).is_ok)
        {
            memset(&_cache->value,
                   0,
                   sizeof(_cache->value));
        }

        _cache->generation = generation;
        _cache->filled     = 1;
    }

    return &_cache->value;
}

/*
d_option_env_cached
  One walk of the chain's counters; the read itself only when they moved. A
variable that does not exist leaves the value at kind 0, cached like any
other answer until the generation moves.
*/
const struct dj_option_env_value*
d_option_env_cached(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    uint32_t                    _var,
    struct dj_option_env_cache* _cache
)
{
    const struct dj_option_env_value* result = NULL;
    uint32_t                          seen = 0u;

    // read again while a change ran across the read
    do
    {
        seen = d_internal_option_env_read_begin();
        result = d_internal_option_env_cached_unlocked(_env,
                                                       _scope,
                                                       _var,
                                                       _cache);
    }
    while (!d_internal_option_env_read_end(seen));

    return result;
}


#endif  // RE_STD_HAS_INT64

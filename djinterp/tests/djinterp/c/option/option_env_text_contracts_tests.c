/*******************************************************************************
* djinterp [option]                            option_env_text_contracts_tests.c
*
*   The environment's text contracts, in DTest's C face: what option_env.h
* says of the text it reads and writes, held to its words over random scripts
* and values. A script loads as its statements put one by one do; a value
* written loads back as the value it was; a check answers as binding would,
* and binds nothing; a buffer too short gets what fits; and a text that holds
* a NUL, which a TEXT would be read cut short at, is refused by every way in.
*   The sequence of random numbers is the same each run.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_env_text_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./option_env_text_contracts_tests.h"  // corresponding header

// std
#include <math.h>    // isnan, ldexp
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, memcpy, memset, strcmp, strcspn, strlen,
                     // strpbrk, strspn
// djinterp
#include "../../../../inc/djinterp/c/option/option_env.h"  // under test
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_ENV_TEXT_ROOM
//   constant: the bytes a random script or value may take, and four times
// that for one written with every character escaped.
#define D_TESTS_ENV_TEXT_ROOM  256

// dj_tests_env_text_var
//   enum: the fixture's variables, in their table's order: one of each kind,
// an int whose range has names, a choice and a bool with a value not built,
// and a text that refuses a settings file.
enum dj_tests_env_text_var
{
    D_TESTS_ENV_TEXT_ON,
    D_TESTS_ENV_TEXT_COUNT,
    D_TESTS_ENV_TEXT_DEPTH,
    D_TESTS_ENV_TEXT_RATIO,
    D_TESTS_ENV_TEXT_TITLE,
    D_TESTS_ENV_TEXT_MODE,
    D_TESTS_ENV_TEXT_BITS,
    D_TESTS_ENV_TEXT_PLUGIN,
    D_TESTS_ENV_TEXT_CAP,
    D_TESTS_ENV_TEXT_VARS
};

static const struct dj_option_env_name dj_internal_env_text_modes[] =
{
    { "fast", 1 }, { "safe", 2 }, { "both-ways", 3 }
};
static const struct dj_option_env_name dj_internal_env_text_unbuilt[] =
{
    { "turbo", 9 }
};
static const struct dj_option_env_name dj_internal_env_text_bits[] =
{
    { "r", 1 }, { "w", 2 }, { "x", 4 }, { "all", 7 }
};
static const struct dj_option_env_name dj_internal_env_text_depths[] =
{
    { "unbounded", -1 }, { "none", 0 }
};
static const struct dj_option_env_var dj_internal_env_text_vars[] =
{
    D_OPTION_ENV_BOOL("on", 0, "a bool"),
    D_OPTION_ENV_INT("count", 5, "an int"),
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_INT, "depth",
                     dj_internal_env_text_depths, 2u, NULL, 0u, NULL, 10, 1,
                     100, 0.0, "deep", NULL, "an int with names, and an alias"),
    D_OPTION_ENV_REAL("ratio", 0.5, "a real"),
    D_OPTION_ENV_TEXT("title", NULL, "a text"),
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE, "mode",
                     dj_internal_env_text_modes, 3u,
                     dj_internal_env_text_unbuilt, 1u, NULL, 1, INT64_MIN,
                     INT64_MAX, 0.0, NULL, NULL, "a choice"),
    D_OPTION_ENV_FLAGS("bits", dj_internal_env_text_bits, 1, "flags"),
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_TEXT, "plugin", NULL, 0u,
                              NULL, 0u, "none", 0, INT64_MIN, INT64_MAX, 0.0,
                              NULL, NULL, "a text no file may give",
                              D_OPTION_ENV_REFUSES(D_OPTION_ENV_SOURCE_FILE)),
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL, "cap", NULL, 0u,
                     dj_option_env_true, 1u, NULL, 0, INT64_MIN, INT64_MAX,
                     0.0, NULL, NULL, "a bool whose true is not built")
};
static const char* const dj_internal_env_text_scopes[] = { "shelf", "book" };

// dj_tests_env_text_room
//   struct: a frame's storage, with room for each variable from each source
// in each scope.
D_OPTION_ENV_DECLARE(dj_tests_env_text_room,
                     256,
                     D_TESTS_ENV_TEXT_VARS,
                     4096);

// dj_tests_env_text
//   struct: a frame and its storage.
struct dj_tests_env_text
{
    struct dj_tests_env_text_room room;
    struct dj_option_env          env;
};

/**
 * @brief Makes a fixture's frame, with nothing bound.
 *
 * @param[out] _f  the fixture.
 */
static
void
d_internal_env_text_init(
    struct dj_tests_env_text* _f
)
{
    memset(_f,
           0,
           sizeof(*_f));
    (void)D_OPTION_ENV_VIEW(&_f->env,
                            _f->room);
    (void)d_option_env_declare_all(&_f->env,
                                   dj_internal_env_text_vars,
                                   (uint32_t)D_TESTS_ENV_TEXT_VARS);
    (void)d_option_env_set_scopes(&_f->env,
                                  dj_internal_env_text_scopes,
                                  2u);

    return;
}

/**
 * @brief A variable's value in force.
 *
 * @param[in] _f      the fixture.
 * @param[in] _scope  the scope.
 * @param[in] _var    the variable.
 * @return the value.
 */
static
struct dj_option_env_value
d_internal_env_text_get(
    const struct dj_tests_env_text* _f,
    uint32_t                        _scope,
    uint32_t                        _var
)
{
    struct dj_option_env_value value = { 0 };

    (void)d_option_env_get(&_f->env,
                           _scope,
                           _var,
                           &value);

    return value;
}

/**
 * @brief Whether two values are one: of one kind, and the same text, the same
 *        bits of a real or both no number, or the same integer.
 *
 * @param[in] _lhs  one value.
 * @param[in] _rhs  the other.
 * @return true when they are.
 */
static
bool
d_internal_env_text_same(
    const struct dj_option_env_value* _lhs,
    const struct dj_option_env_value* _rhs
)
{
    // each kind has its own member
    switch (_lhs->kind == _rhs->kind ? _lhs->kind : -1)
    {
        case -1:
            return false;
        case D_OPTION_ENV_KIND_REAL:
            return ( (memcmp(&_lhs->real,
                             &_rhs->real,
                             sizeof(_lhs->real)) == 0) ||
                     ( (isnan(_lhs->real)) &&
                       (isnan(_rhs->real)) ) );
        case D_OPTION_ENV_KIND_TEXT:
            return ( (_lhs->text == NULL) ||
                     (_rhs->text == NULL) )
                       ? (_lhs->text == _rhs->text)
                       : (strcmp(_lhs->text,
                                 _rhs->text) == 0);
        default:
            return (_lhs->integer == _rhs->integer);
    }
}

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
d_internal_env_text_next(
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
 * @brief Random bytes, most of them ones a script treats specially.
 *
 * @param[in,out] _state  the sequence's state.
 * @param[out]    _out    where; nothing ends it.
 * @param[in]     _most   the most bytes.
 * @param[in]     _nul    whether one may be a NUL.
 * @return how many.
 */
static
size_t
d_internal_env_text_bytes(
    uint32_t* _state,
    char*     _out,
    uint32_t  _most,
    bool      _nul
)
{
    static const char bytes[] =
        "ab x0123456789.eE+-|;#=\"\\'\n\r\t\v\f\x01\x1F\x7F\x80\xC3\xA9\xFF";
    const size_t size = d_internal_env_text_next(_state,
                                                 _most + 1u);

    // each byte; the array's own NUL is the last of them
    for (size_t i = 0u; i < size; ++i)
    {
        _out[i] = bytes[d_internal_env_text_next(
                            _state,
                            (uint32_t)sizeof(bytes) - (_nul ? 0u : 1u))];
    }

    return size;
}

/**
 * @brief A random text for a variable: one its row reads, three times in four;
 *        else one that some row reads or refuses by its own rule, or random
 *        bytes.
 *
 * @param[in,out] _state  the sequence's state.
 * @param[in]     _var    the variable.
 * @param[out]    _out    where, D_TESTS_ENV_TEXT_ROOM bytes; nothing ends it.
 * @param[in]     _nul    whether random bytes may hold a NUL.
 * @return its length.
 */
static
size_t
d_internal_env_text_value(
    uint32_t* _state,
    uint32_t  _var,
    char*     _out,
    bool      _nul
)
{
    static const char* const good[D_TESTS_ENV_TEXT_VARS][6] =
    {
        { "1", "0", "true", "off", "yes", "No" },
        { "-12", "0x1F", "0b101", "0o17", "9223372036854775807",
          "-9223372036854775808" },
        { "1", "100", "unbounded", "none", "+7", "0x10" },
        { "0.1", "-1e-7", "1e308", "inf", "nan", "5." },
        { "\"a;b # c\"", "\"\\x41\\n\\t\\\"\"", " two words ", "plain",
          "\"\"", "caf\xC3\xA9" },
        { "fast", "safe", "both-ways", "\"fast\"", " safe ", "safe" },
        { "r|x", "+w", "-r", "all", "r", "w|all" },
        { "a", "a/b.so", "\"\\\\x\"", "\"'\"", "=", "a=b" },
        { "0", "false", "off", "no", "0", "FALSE" }
    };
    static const char* const others[8] =
    {
        "9223372036854775808", "101", "1e999", "turbo", "r|q", "\"open",
        "\"\\q\"", "true"
    };
    const uint32_t which = d_internal_env_text_next(_state,
                                                    32u);

    // random bytes
    if (which >= 28u)
    {
        return d_internal_env_text_bytes(_state,
                                         _out,
                                         24u,
                                         _nul);
    }

    const char* const text = (which < 24u)
                                 ? good[_var][which % 6u]
                                 : others[d_internal_env_text_next(_state,
                                                                   8u)];
    const size_t      size = strlen(text);

    memcpy(_out,
           text,
           size);

    return size;
}

/**
 * @brief A random script: up to six statements, most of them a variable's name,
 *        with a scope or none, and a value, and some its name alone, its
 *        name to unset, or a value alone; and what is between them.
 *
 * @param[in,out] _state  the sequence's state.
 * @param[out]    _out    where, D_TESTS_ENV_TEXT_ROOM bytes; NUL-terminated.
 */
static
void
d_internal_env_text_script(
    uint32_t* _state,
    char*     _out
)
{
    static const char* const forms[] =
    {
        "%s", "-%s", "", "%s=", "%s = ", " %s =\t", "shelf.%s = ", "book.%s="
    };
    static const char* const tails[] =
    {
        ";", "\n", "# it's; a \"note\n", " ;"
    };
    const uint32_t count = d_internal_env_text_next(_state,
                                                    7u);
    size_t         at    = 0u;

    // each statement and what follows it, while the next is sure to fit
    for (uint32_t i = 0u;
         ( (i < count) &&
           (at < (D_TESTS_ENV_TEXT_ROOM - 96u)) );
         ++i)
    {
        const uint32_t form = d_internal_env_text_next(_state,
                                                       8u);
        const uint32_t var  = d_internal_env_text_next(
                                  _state,
                                  (uint32_t)D_TESTS_ENV_TEXT_VARS);

        at += (size_t)snprintf(_out + at,
                               32u,
                               forms[form],
                               dj_internal_env_text_vars[var].name);

        // a value, but after a name alone
        if (form >= 2u)
        {
            at += d_internal_env_text_value(_state,
                                            var,
                                            _out + at,
                                            false);
        }

        at += (size_t)snprintf(_out + at,
                               24u,
                               "%s",
                               tails[d_internal_env_text_next(_state,
                                                              4u)]);
    }

    _out[at] = '\0';

    return;
}

/**
 * @brief Binds a random value to a variable from the program, by value, so
 *        that no text is read.
 *
 * @param[in,out] _f      the fixture.
 * @param[in]     _var    the variable.
 * @param[in,out] _state  the sequence's state.
 * @return whether it was taken.
 */
static
bool
d_internal_env_text_bind(
    struct dj_tests_env_text* _f,
    uint32_t                  _var,
    uint32_t*                 _state
)
{
    const int64_t  high = (int64_t)d_internal_env_text_next(_state,
                                                            UINT32_MAX);
    const int64_t  low  = (int64_t)d_internal_env_text_next(_state,
                                                            UINT32_MAX);
    const uint32_t bits = d_internal_env_text_next(_state,
                                                   63u);
    const int64_t  sign = ((low % 2) == 0) ? 1 : -1;
    char           text[64] = { 0 };

    switch (_var)
    {
        case D_TESTS_ENV_TEXT_ON:
            return d_option_env_set_bool(&_f->env,
                                         D_OPTION_ENV_GLOBAL,
                                         _var,
                                         (low % 2) == 0).is_ok;
        case D_TESTS_ENV_TEXT_COUNT:
            return d_option_env_set_int(
                       &_f->env,
                       D_OPTION_ENV_GLOBAL,
                       _var,
                       sign * ((((high % INT32_MAX) << 32) + low) >>
                               bits)).is_ok;
        case D_TESTS_ENV_TEXT_DEPTH:
            return d_option_env_set_int(&_f->env,
                                        D_OPTION_ENV_GLOBAL,
                                        _var,
                                        (low % 102) - 1).is_ok;
        case D_TESTS_ENV_TEXT_RATIO:
            return d_option_env_set_real(
                       &_f->env,
                       D_OPTION_ENV_GLOBAL,
                       _var,
                       ldexp((double)(sign * high) +
                                 ((double)low / 4294967296.0),
                             (int)(high % 2000) - 1000)).is_ok;
        case D_TESTS_ENV_TEXT_MODE:
            return d_option_env_set_int(&_f->env,
                                        D_OPTION_ENV_GLOBAL,
                                        _var,
                                        1 + (low % 3)).is_ok;
        case D_TESTS_ENV_TEXT_BITS:
            return d_option_env_set_int(&_f->env,
                                        D_OPTION_ENV_GLOBAL,
                                        _var,
                                        low % 8).is_ok;
        default:
            return d_option_env_set_text_copy(
                       &_f->env,
                       D_OPTION_ENV_GLOBAL,
                       _var,
                       text,
                       d_internal_env_text_bytes(_state,
                                                 text,
                                                 (uint32_t)sizeof(text),
                                                 false)).is_ok;
    }
}


//==============================================================================
// 2.  SCRIPTS
//==============================================================================

/**
 * @brief A script's statements, put one by one as d_option_env_statement_end
 *        splits them, to the first that fails.
 *
 * @param[in,out] _f       the fixture.
 * @param[in]     _script  the script.
 * @param[out]    _offset  where the failing statement starts, past space.
 * @return how many were put; UINT32_MAX when one failed.
 */
static
uint32_t
d_internal_env_text_route(
    struct dj_tests_env_text* _f,
    const char*               _script,
    size_t*                   _offset
)
{
    uint32_t count = 0u;
    size_t   at    = 0u;

    // each statement, to the script's end
    while (_script[at] != '\0')
    {
        const size_t end = d_option_env_statement_end(_script,
                                                      at);

        at += strspn(_script + at,
                     " \t\r\v\f");

        // a statement with anything in it
        if (at < end)
        {
            // the first that fails ends it
            if (!d_option_env_put_n_from(&_f->env,
                                         _script + at,
                                         end - at,
                                         D_OPTION_ENV_SOURCE_FILE).is_ok)
            {
                *_offset = at;

                return UINT32_MAX;
            }

            ++count;
        }

        // past the comment, if any, and what ended it
        at  = (_script[end] == '#') ? (end + strcspn(_script + end,
                                                     "\n"))
                                    : end;
        at += (_script[at] != '\0') ? 1u : 0u;
    }

    return count;
}

/*
d_tests_env_text_scripts
  4,000 random scripts, each loaded whole and statement by statement.
  Tests the following:
  - every variable has the same value in every scope either way, where the
    script fails too: the statements before stay done
  - both fail or neither, at the same statement's start; else both count the
    same
  - the scripts reach both ends: many load, and many fail
*/
static
void
d_tests_env_text_scripts(
    struct dj_test_suite* _suite
)
{
    static const uint32_t           scopes[3] = { D_OPTION_ENV_GLOBAL, 0u, 1u };
    static struct dj_tests_env_text whole;
    static struct dj_tests_env_text parts;
    char                            script[D_TESTS_ENV_TEXT_ROOM] = { 0 };
    uint32_t                        state    = 20261229u;
    uint32_t                        wrong[2] = { 0u, 0u };
    uint32_t                        loaded   = 0u;

    (void)d_test_suite_test(_suite,
                            "a script is its statements");

    for (uint32_t i = 0u; i < 4000u; ++i)
    {
        size_t offsets[2] = { 0u, 0u };

        d_internal_env_text_script(&state,
                                   script);
        d_internal_env_text_init(&whole);
        d_internal_env_text_init(&parts);

        const struct dj_option_result result =
            d_option_env_load_from(&whole.env,
                                   script,
                                   D_OPTION_ENV_SOURCE_FILE,
                                   &offsets[0]);
        const uint32_t count = d_internal_env_text_route(&parts,
                                                         script,
                                                         &offsets[1]);

        // the same end
        loaded   += result.is_ok ? 1u : 0u;
        wrong[0] += ( (count != (result.is_ok ? result.payload.value
                                              : UINT32_MAX)) ||
                      ( (!result.is_ok) &&
                        (offsets[0] != offsets[1]) ) ) ? 1u : 0u;

        // the same values
        for (uint32_t var = 0u; var < (3u * D_TESTS_ENV_TEXT_VARS); ++var)
        {
            const struct dj_option_env_value lhs =
                d_internal_env_text_get(&whole,
                                        scopes[var % 3u],
                                        var / 3u);
            const struct dj_option_env_value rhs =
                d_internal_env_text_get(&parts,
                                        scopes[var % 3u],
                                        var / 3u);

            wrong[1] += d_internal_env_text_same(&lhs,
                                                 &rhs) ? 0u : 1u;
        }
    }

    D_TEST_CHECK_MSG(_suite,
                     "one end",
                     wrong[0] == 0u,
                     "both count the same, or fail at the same statement");
    D_TEST_CHECK_MSG(_suite,
                     "one result",
                     wrong[1] == 0u,
                     "every variable has the same value in every scope");
    D_TEST_CHECK_MSG(_suite,
                     "scripts of both kinds",
                     ( (loaded > 1000u) &&
                       (loaded < 3500u) ),
                     "many scripts load, and many fail");

    return;
}


//==============================================================================
// 3.  VALUES WRITTEN AND READ BACK
//==============================================================================

/**
 * @brief Whether a value written loads back as the value it was: by a
 *        statement alone, by one among others and a comment, and by the
 *        unquoted form assigned.
 *
 * @param[in]     _f     the fixture that holds the value.
 * @param[in]     _var   the variable.
 * @param[in,out] _back  a fixture to load it into.
 * @return true when all three do.
 */
static
bool
d_internal_env_text_returns(
    const struct dj_tests_env_text* _f,
    uint32_t                        _var,
    struct dj_tests_env_text*       _back
)
{
    static const char* const forms[2] =
    {
        "%s=%s", "deep = 7 # a;b\n\t %s \t=  %s # \"it\nshelf.count=9"
    };
    const char* const                name  = dj_internal_env_text_vars[_var]
                                                 .name;
    const struct dj_option_env_value value = d_internal_env_text_get(
                                                 _f,
                                                 D_OPTION_ENV_GLOBAL,
                                                 _var);
    char                             text[(4 * D_TESTS_ENV_TEXT_ROOM) + 64];
    char                             script[sizeof(text) + 64u];
    bool                             same = true;

    (void)d_option_env_format_quoted(&_f->env,
                                     D_OPTION_ENV_GLOBAL,
                                     _var,
                                     text,
                                     sizeof(text));

    // in a script, from a file, or the program where the row refuses one
    for (size_t i = 0u; i < 2u; ++i)
    {
        (void)snprintf(script,
                       sizeof(script),
                       forms[i],
                       name,
                       text);
        d_internal_env_text_init(_back);
        same = (d_option_env_load_from(
                    &_back->env,
                    script,
                    (_var == (uint32_t)D_TESTS_ENV_TEXT_PLUGIN)
                        ? D_OPTION_ENV_SOURCE_PROGRAM
                        : D_OPTION_ENV_SOURCE_FILE,
                    NULL).is_ok) &&
               (same);

        const struct dj_option_env_value back =
            d_internal_env_text_get(_back,
                                    D_OPTION_ENV_GLOBAL,
                                    _var);

        same = (d_internal_env_text_same(&value,
                                         &back)) &&
               (same);
    }

    const size_t size = d_option_env_format(&_f->env,
                                            D_OPTION_ENV_GLOBAL,
                                            _var,
                                            text,
                                            sizeof(text));

    d_internal_env_text_init(_back);
    same = (d_option_env_assign(&_back->env,
                                name,
                                strlen(name),
                                text,
                                size).is_ok) &&
           (same);

    const struct dj_option_env_value back = d_internal_env_text_get(
                                                _back,
                                                D_OPTION_ENV_GLOBAL,
                                                _var);

    return (d_internal_env_text_same(&value,
                                     &back)) &&
           (same);
}

/**
 * @brief Whether a buffer of each size gets what fits of a value written:
 *        the whole's length said, its start, a NUL within the size, and
 *        nothing past it.
 *
 * @param[in] _f    the fixture that holds the value.
 * @param[in] _var  the variable.
 * @return true when every size does.
 */
static
bool
d_internal_env_text_fits(
    const struct dj_tests_env_text* _f,
    uint32_t                        _var
)
{
    char   whole[(4 * D_TESTS_ENV_TEXT_ROOM) + 64];
    char   part[sizeof(whole) + 2u];
    size_t length = d_option_env_format_quoted(&_f->env,
                                               D_OPTION_ENV_GLOBAL,
                                               _var,
                                               whole,
                                               sizeof(whole));
    bool   right  = (length == strlen(whole))                   &&
                    (d_option_env_format_quoted(&_f->env,
                                                D_OPTION_ENV_GLOBAL,
                                                _var,
                                                NULL,
                                                0u) == length);

    for (size_t size = 1u; size <= (length + 1u); ++size)
    {
        memset(part,
               '?',
               sizeof(part));
        right = (d_option_env_format_quoted(&_f->env,
                                            D_OPTION_ENV_GLOBAL,
                                            _var,
                                            part,
                                            size) == length)  &&
                (part[size - 1u] == '\0')                     &&
                (part[size] == '?')                           &&
                (memcmp(part,
                        whole,
                        size - 1u) == 0)                      &&
                (right);
    }

    return right;
}

/**
 * @brief Whether a text is written in quotes just where the header has it so:
 *        empty, with space at either end, or holding a ';', a '#', a quote, a
 *        backslash or a control character, a line break among them.
 *
 * @param[in] _f    the fixture that holds the value.
 * @param[in] _var  the variable.
 * @return true when it is, and for a kind that is never quoted, or a null text,
 *         which writes nothing.
 */
static
bool
d_internal_env_text_quoted(
    const struct dj_tests_env_text* _f,
    uint32_t                        _var
)
{
    const struct dj_option_env_value value = d_internal_env_text_get(
                                                 _f,
                                                 D_OPTION_ENV_GLOBAL,
                                                 _var);
    char                             first[2] = { 0 };
    bool                             must     = false;
    const size_t                     length   = d_option_env_format_quoted(
                                                    &_f->env,
                                                    D_OPTION_ENV_GLOBAL,
                                                    _var,
                                                    first,
                                                    sizeof(first));

    // a kind that no quote is put on, or nothing to write
    if ( (value.kind != (int32_t)D_OPTION_ENV_KIND_TEXT) ||
         (value.text == NULL) )
    {
        return (first[0] != '"') &&
               ( (length == 0u) == (value.kind ==
                                    (int32_t)D_OPTION_ENV_KIND_TEXT) );
    }

    const size_t size = strlen(value.text);

    must = (size == 0u)                     ||
           (value.text[0] == ' ')           ||
           (value.text[size - 1u] == ' ')   ||
           (strpbrk(value.text,
                    ";#\"\\") != NULL);

    // a control character, anywhere
    for (size_t i = 0u; i < size; ++i)
    {
        const unsigned char c = (unsigned char)value.text[i];

        must = (must)       ||
               (c < 0x20u)  ||
               (c == 0x7Fu);
    }

    return (first[0] == '"') == must;
}

/*
d_tests_env_text_values
  2,000 random values of each variable, bound by value.
  Tests the following:
  - what d_option_env_format_quoted writes loads back as the same value, alone
    and among other statements and comments; what d_option_env_format writes
    is assigned back as it
  - a text is quoted where the header says that it must be, and only there
  - a buffer too short gets what fits and a NUL, and the length it needed
*/
static
void
d_tests_env_text_values(
    struct dj_test_suite* _suite
)
{
    static struct dj_tests_env_text held;
    static struct dj_tests_env_text back;
    uint32_t                        state    = 29122026u;
    uint32_t                        wrong[3] = { 0u, 0u, 0u };
    uint32_t                        bound    = 0u;

    (void)d_test_suite_test(_suite,
                            "a value written is read back");

    for (uint32_t i = 0u; i < (2000u * D_TESTS_ENV_TEXT_VARS); ++i)
    {
        const uint32_t var = i % (uint32_t)D_TESTS_ENV_TEXT_VARS;

        d_internal_env_text_init(&held);

        // a bool whose true is not built has its default alone
        if (var != (uint32_t)D_TESTS_ENV_TEXT_CAP)
        {
            bound += d_internal_env_text_bind(&held,
                                              var,
                                              &state) ? 1u : 0u;
        }

        wrong[0] += d_internal_env_text_returns(&held,
                                                var,
                                                &back) ? 0u : 1u;
        wrong[2] += d_internal_env_text_quoted(&held,
                                               var) ? 0u : 1u;

        // each size, of one value in ten
        if ((i / D_TESTS_ENV_TEXT_VARS) % 10u == 0u)
        {
            wrong[1] += d_internal_env_text_fits(&held,
                                                 var) ? 0u : 1u;
        }
    }

    D_TEST_CHECK_MSG(_suite,
                     "every value bound",
                     bound == (2000u * (D_TESTS_ENV_TEXT_VARS - 1u)),
                     "each random value is one its row takes");
    D_TEST_CHECK_MSG(_suite,
                     "read back",
                     wrong[0] == 0u,
                     "a value written loads as the value it was");
    D_TEST_CHECK_MSG(_suite,
                     "quotes",
                     wrong[2] == 0u,
                     "a text is quoted where it must be, and only there");
    D_TEST_CHECK_MSG(_suite,
                     "a short buffer",
                     wrong[1] == 0u,
                     "a buffer of each size gets what fits, and the length");

    return;
}


//==============================================================================
// 4.  CHECKS
//==============================================================================

/**
 * @brief Whether a check of a text answers as binding it then does, and binds
 *        nothing itself.
 *
 * @param[in,out] _f       the fixture.
 * @param[in]     _var     the variable.
 * @param[in]     _source  the source.
 * @param[in]     _value   the text.
 * @param[in]     _size    its length.
 * @param[out]    _taken   whether it was bound.
 * @return true when the two agree: on the status, on the reason, and on the
 *         text the value is written as.
 */
static
bool
d_internal_env_text_agrees(
    struct dj_tests_env_text* _f,
    uint32_t                  _var,
    int32_t                   _source,
    const char*               _value,
    size_t                    _size,
    bool*                     _taken
)
{
    const char* const            name     = dj_internal_env_text_vars[_var]
                                                .name;
    const uint32_t               before   = d_option_env_generation(&_f->env);
    struct dj_option_env_checked checked  = { 0 };
    struct dj_option_result      asked    = { 0 };
    char                         said[(4 * D_TESTS_ENV_TEXT_ROOM) + 64];
    char                         written[sizeof(said)];

    checked.size = (uint32_t)sizeof(checked);

    const size_t length = d_option_env_check_from(&_f->env,
                                                  name,
                                                  strlen(name),
                                                  _value,
                                                  _size,
                                                  _source,
                                                  said,
                                                  sizeof(said),
                                                  &asked,
                                                  &checked);
    const bool   still  = (d_option_env_generation(&_f->env) == before);

    const struct dj_option_result bound =
        d_option_env_assign_from(&_f->env,
                                 name,
                                 strlen(name),
                                 _value,
                                 _size,
                                 _source);

    *_taken = bound.is_ok;

    // a refusal: the same status, and the reason that status has
    if (!bound.is_ok)
    {
        return (still)                                               &&
               (!asked.is_ok)                                        &&
               (asked.payload.error == bound.payload.error)          &&
               (length == (size_t)-1)                                &&
               (said[0] == '\0')                                     &&
               (checked.reason != (int32_t)D_OPTION_ENV_REASON_NONE) &&
               (checked.reason ==
                d_option_env_reason_of(&_f->env,
                                       checked.scope,
                                       checked.var,
                                       _source,
                                       _value,
                                       _size,
                                       bound.payload.error));
    }

    // a value taken: the text it is written as, once bound
    return (still)                                                &&
           (asked.is_ok)                                          &&
           (asked.payload.value == _var)                          &&
           (checked.reason == (int32_t)D_OPTION_ENV_REASON_NONE)  &&
           (d_option_env_format_quoted(&_f->env,
                                       D_OPTION_ENV_GLOBAL,
                                       _var,
                                       written,
                                       sizeof(written)) == length)  &&
           (strcmp(said,
                   written) == 0);
}

/*
d_tests_env_text_checks
  20,000 random texts, each checked and then bound, from every source.
  Tests the following:
  - a check gives the status binding gives, the reason that status has, and
    the text the value is written as once bound; and binds nothing
  - the texts reach both ends: many are taken, and many refused
*/
static
void
d_tests_env_text_checks(
    struct dj_test_suite* _suite
)
{
    static struct dj_tests_env_text f;
    char                            value[D_TESTS_ENV_TEXT_ROOM] = { 0 };
    uint32_t                        state = 122926u;
    uint32_t                        wrong = 0u;
    uint32_t                        taken = 0u;

    (void)d_test_suite_test(_suite,
                            "a check answers as binding does");

    for (uint32_t i = 0u; i < 20000u; ++i)
    {
        const uint32_t var    = i % (uint32_t)D_TESTS_ENV_TEXT_VARS;
        const int32_t  source = (int32_t)(1u + d_internal_env_text_next(
                                                   &state,
                                                   5u));
        const size_t   size   = d_internal_env_text_value(&state,
                                                          var,
                                                          value,
                                                          true);
        bool           bound  = false;

        d_internal_env_text_init(&f);
        wrong += d_internal_env_text_agrees(&f,
                                            var,
                                            source,
                                            value,
                                            size,
                                            &bound) ? 0u : 1u;
        taken += bound ? 1u : 0u;
    }

    D_TEST_CHECK_MSG(_suite,
                     "one answer",
                     wrong == 0u,
                     "a check and a binding agree on every text");
    D_TEST_CHECK_MSG(_suite,
                     "texts of both kinds",
                     ( (taken > 4000u) &&
                       (taken < 16000u) ),
                     "many texts are taken, and many refused");

    return;
}


//==============================================================================
// 5.  A NUL
//==============================================================================

/*
d_tests_env_text_nul
  A TEXT given a NUL, by each way in.
  Tests the following:
  - a copy, a counted text, a quoted escape and a counted statement that hold
    one are refused as invalid, at its end as within it
  - the value it had stands, and a script stops there
  - a check refuses it too, and says that the text is not read
  - an escape of a 0 is none; a NUL as another kind's text is refused by it
*/
static
void
d_tests_env_text_nul(
    struct dj_test_suite* _suite
)
{
    static const char               statement[] = "title=\"a\0b\"";
    static struct dj_tests_env_text f;
    size_t                          offset = 0u;
    bool                            taken  = true;

    (void)d_test_suite_test(_suite,
                            "a NUL is refused");
    d_internal_env_text_init(&f);
    (void)d_option_env_put(&f.env,
                           "title=kept");

    D_TEST_CHECK_MSG(_suite,
                     "copied",
                     (d_option_env_set_text_copy(
                          &f.env,
                          D_OPTION_ENV_GLOBAL,
                          (uint32_t)D_TESTS_ENV_TEXT_TITLE,
                          "ab\0cd",
                          5u).payload.error ==
                      (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT),
                     "d_option_env_set_text_copy refuses one");
    D_TEST_CHECK_MSG(_suite,
                     "checked, and assigned",
                     ( (d_internal_env_text_agrees(
                            &f,
                            (uint32_t)D_TESTS_ENV_TEXT_TITLE,
                            D_OPTION_ENV_SOURCE_COMMAND_LINE,
                            "ab\0",
                            3u,
                            &taken))  &&
                       (!taken)       &&
                       (d_option_env_reason_of(
                            &f.env,
                            D_OPTION_ENV_GLOBAL,
                            (uint32_t)D_TESTS_ENV_TEXT_TITLE,
                            D_OPTION_ENV_SOURCE_COMMAND_LINE,
                            "ab\0",
                            3u,
                            (int32_t)D_OPTION_STATUS_INVALID_ARGUMENT) ==
                        (int32_t)D_OPTION_ENV_REASON_TEXT) ),
                     "at the end too, as text that is not read");
    D_TEST_CHECK_MSG(_suite,
                     "in quotes",
                     ( (!d_option_env_put(&f.env,
                                          "title=\"ab\\x00cd\"").is_ok)  &&
                       (!d_option_env_put(&f.env,
                                          "title=\"ab\\0\"").is_ok)      &&
                       (!d_option_env_put_n_from(
                             &f.env,
                             statement,
                             sizeof(statement) - 1u,
                             D_OPTION_ENV_SOURCE_PROGRAM).is_ok) ),
                     "by its escape, or as it is");
    D_TEST_CHECK_MSG(_suite,
                     "in a script",
                     ( (!d_option_env_load(&f.env,
                                           "on; title=\"\\x00\"; count=8",
                                           &offset).is_ok)   &&
                       (offset == 4u)                        &&
                       (d_option_env_bool(
                            &f.env,
                            D_OPTION_ENV_GLOBAL,
                            (uint32_t)D_TESTS_ENV_TEXT_ON))  &&
                       (d_option_env_int(
                            &f.env,
                            D_OPTION_ENV_GLOBAL,
                            (uint32_t)D_TESTS_ENV_TEXT_COUNT) == 5) ),
                     "the script stops there");
    D_TEST_CHECK_MSG(_suite,
                     "what it had",
                     strcmp(d_option_env_text(
                                &f.env,
                                D_OPTION_ENV_GLOBAL,
                                (uint32_t)D_TESTS_ENV_TEXT_TITLE),
                            "kept") == 0,
                     "a refusal leaves the value that stood");
    D_TEST_CHECK_MSG(_suite,
                     "other kinds",
                     ( (!d_option_env_assign(&f.env,
                                             "count",
                                             5u,
                                             "12\0",
                                             3u).is_ok) &&
                       (!d_option_env_assign(&f.env,
                                             "mode",
                                             4u,
                                             "fast\0",
                                             5u).is_ok) ),
                     "an int and a choice take no NUL either");

    return;
}


//==============================================================================
// 6.  THE SECTION
//==============================================================================

/*
d_tests_option_env_text_contracts
  The section: option's module, the environment's text block, each promise a
  test.
*/
void
d_tests_option_env_text_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "option");
    (void)d_test_suite_block(_suite,
                             "the environment's text contracts");

    d_tests_env_text_scripts(_suite);
    d_tests_env_text_values(_suite);
    d_tests_env_text_checks(_suite);
    d_tests_env_text_nul(_suite);

    return;
}

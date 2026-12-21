/*******************************************************************************
* djinterp [crypto]                                                 crypto_env.c
*
*   The run-time probe of crypto_env.h: djinterp's own provider and each
* system tool, opened, self-tested, recorded and closed; and the table a
* report is written as.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_env.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/crypto/c/crypto_env.h"  // corresponding header
// std
#include <string.h>  // memset, strlen, memcpy
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"        // providers
#include "../../../../../inc/djinterp/modules/crypto/env/env_crypto.h"  // D_ENV_CRYPTO_*
#include "./crypto_internal.h"                                          // the tools
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief Copies a version text into a tool's entry, cut to fit.
 *
 * @param[out] _tool     the entry.
 * @param[in]  _version  the text, or NULL.
 */
static void
d_internal_crypto_env_version(
    struct dj_crypto_env_tool* _tool,
    const char*                _version
)
{
    size_t length;

    memset(_tool->version, 0, sizeof(_tool->version));

    if (!_version)
    {
        return;
    }

    length = strlen(_version);

    if (length >= sizeof(_tool->version))
    {
        length = sizeof(_tool->version) - 1u;
    }

    memcpy(_tool->version, _version, length);

    return;
}

/*
d_crypto_env_probe
  The builtin provider's entry first; then each tool of the table, opened,
tested and closed, whether or not it passes.
*/
int
d_crypto_env_probe(
    struct dj_crypto_env_report* _report
)
{
    if (!_report)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    size_t                                count   = 0;
    const struct dj_crypto_internal_tool* tools   =
        d_crypto_internal_tools(&count);
    const struct dj_crypto_provider*      builtin = d_crypto_internal_builtin();
    struct dj_crypto_env_tool*            entry   = &_report->tools[0];
    size_t                                i;

    memset(_report, 0, sizeof(*_report));
    _report->size    = (uint32_t)sizeof(*_report);
    _report->backend = (uint32_t)D_INTERNAL_CRYPTO_BACKEND;
    _report->random  = D_ENV_CRYPTO_RANDOM_NAME;
    _report->loader  = (D_ENV_CRYPTO_LOADER == D_ENV_CRYPTO_LOADER_DLOPEN)
                           ? "dlopen"
                           : (D_ENV_CRYPTO_LOADER ==
                              D_ENV_CRYPTO_LOADER_WINDOWS)
                               ? "LoadLibraryExW"
                               : "none";

    // djinterp's own
    entry->name     = builtin->name;
    entry->compiled = 1;
    entry->present  = 1;
    entry->offered  = d_crypto_internal_builtin_algorithms();
    entry->passed   = d_crypto_internal_selftest(builtin, entry->offered);
    d_internal_crypto_env_version(entry, builtin->version);
    _report->count  = 1;

    // each system tool
    for (i = 0; ( (i < count) &&
                  (_report->count < D_CRYPTO_ENV_TOOLS_MAX) ); ++i)
    {
        struct dj_crypto_provider provider;

        entry           = &_report->tools[_report->count];
        entry->name     = tools[i].name;
        entry->compiled = tools[i].compiled ? 1u : 0u;
        _report->count += 1;

        if (!tools[i].compiled)
        {
            continue;
        }

        memset(&provider, 0, sizeof(provider));

        if (tools[i].open(&provider) != D_CRYPTO_STATUS_OK)
        {
            continue;
        }

        entry->present = 1;
        entry->offered = provider.algorithms;
        entry->passed  = d_crypto_internal_selftest(&provider,
                                                    provider.algorithms);
        d_internal_crypto_env_version(entry, provider.version);
        tools[i].close(&provider);
    }

    return D_CRYPTO_STATUS_OK;
}

// dj_internal_crypto_env_text
//   type: a text being written into a buffer that may be too small: what
// fits is written, and the length it would have had is counted.
struct dj_internal_crypto_env_text
{
    char*  out;
    size_t capacity;
    size_t length;
};

/**
 * @brief Appends a string to a text.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _s     the string.
 */
static void
d_internal_crypto_env_put(
    struct dj_internal_crypto_env_text* _text,
    const char*                         _s
)
{
    const size_t length = strlen(_s);

    if ( (_text->out) &&
         (_text->length < _text->capacity) )
    {
        const size_t room = _text->capacity - _text->length - 1u;
        const size_t take = (length < room) ? length : room;

        memcpy(_text->out + _text->length, _s, take);
        _text->out[_text->length + take] = '\0';
    }

    _text->length += length;

    return;
}

/**
 * @brief Appends a string padded with spaces to a width.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _s      the string.
 * @param[in]     _width  the width; a longer string is not cut.
 */
static void
d_internal_crypto_env_column(
    struct dj_internal_crypto_env_text* _text,
    const char*                         _s,
    size_t                              _width
)
{
    size_t length = strlen(_s);

    d_internal_crypto_env_put(_text, _s);

    while (length < _width)
    {
        d_internal_crypto_env_put(_text, " ");
        length += 1;
    }

    return;
}

/**
 * @brief Appends the names of the algorithms of a mask.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _mask  the mask.
 */
static void
d_internal_crypto_env_algorithms(
    struct dj_internal_crypto_env_text* _text,
    uint32_t                            _mask
)
{
    uint32_t alg;
    bool     first = true;

    for (alg = 1; alg < D_CRYPTO_ALG_COUNT; ++alg)
    {
        if ((_mask & D_CRYPTO_ALG_BIT(alg)) != 0)
        {
            if (!first)
            {
                d_internal_crypto_env_put(_text, " ");
            }

            d_internal_crypto_env_put(_text, d_crypto_alg_name(alg));
            first = false;
        }
    }

    if (first)
    {
        d_internal_crypto_env_put(_text, "-");
    }

    return;
}

/*
d_crypto_env_format
  A header of the report's settings, then a line a tool: its name, whether
it is built and present, its version, and what it passed; the algorithms
a tool offers but failed follow, after "failed:".
*/
int
d_crypto_env_format(
    const struct dj_crypto_env_report* _report,
    char*                              _out,
    size_t                             _capacity,
    size_t*                            _needed
)
{
    if (!_report)
    {
        return D_CRYPTO_STATUS_INVALID;
    }

    struct dj_internal_crypto_env_text text;
    uint32_t                           i;

    text.out      = (_capacity > 0) ? _out : NULL;
    text.capacity = _capacity;
    text.length   = 0;

    if (text.out)
    {
        text.out[0] = '\0';
    }

    d_internal_crypto_env_put(&text, "default backend: ");
    d_internal_crypto_env_put(&text,
                              d_crypto_backend_name(_report->backend));
    d_internal_crypto_env_put(&text, "\nrandom source:   ");
    d_internal_crypto_env_put(&text, _report->random);
    d_internal_crypto_env_put(&text, "\nlibrary loader:  ");
    d_internal_crypto_env_put(&text, _report->loader);
    d_internal_crypto_env_put(&text, "\n\n");
    d_internal_crypto_env_column(&text, "tool", 14);
    d_internal_crypto_env_column(&text, "built", 7);
    d_internal_crypto_env_column(&text, "present", 9);
    d_internal_crypto_env_column(&text, "version", 34);
    d_internal_crypto_env_put(&text, "passed\n");

    for (i = 0; ( (i < _report->count) &&
                  (i < D_CRYPTO_ENV_TOOLS_MAX) ); ++i)
    {
        const struct dj_crypto_env_tool* tool   = &_report->tools[i];
        const uint32_t                   failed = tool->offered &
                                                  ~tool->passed;

        d_internal_crypto_env_column(&text, tool->name ? tool->name : "?",
                                     14);
        d_internal_crypto_env_column(&text, tool->compiled ? "yes" : "no", 7);
        d_internal_crypto_env_column(&text, tool->present ? "yes" : "no", 9);
        d_internal_crypto_env_column(&text,
                                     (tool->version[0] != '\0')
                                         ? tool->version
                                         : "-",
                                     34);
        d_internal_crypto_env_algorithms(&text, tool->passed);

        if (failed != 0)
        {
            d_internal_crypto_env_put(&text, "  failed: ");
            d_internal_crypto_env_algorithms(&text, failed);
        }

        d_internal_crypto_env_put(&text, "\n");
    }

    if (_needed)
    {
        *_needed = text.length;
    }

    return (text.length < _capacity) ? D_CRYPTO_STATUS_OK
                                     : D_CRYPTO_STATUS_SIZE;
}

/*******************************************************************************
* djinterp [container]                                         registry_common.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/registry/registry_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.19
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/registry/registry_common.h"  // corresponding header
// std
#include <string.h>  // strcmp
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint16_t


//==============================================================================
// 1.  D_REGISTRY_STRCMP
//==============================================================================

/**
 * @brief ASCII-only lowercase conversion (locale-independent).
 *
 * @param[in] _c  the character to fold.
 * @return The lower-case form of `_c` when it is an ASCII upper-case letter,
 *         otherwise `_c` unchanged. Locale-independent by construction.
 */
static
unsigned char
d_internal_ascii_tolower(
    unsigned char _c
)
{
    if ( (_c >= (unsigned char)'A') &&
         (_c <= (unsigned char)'Z') )
    {
        return (unsigned char)(_c + (unsigned char)('a' - 'A'));
    }

    return _c;
}

/*
d_registry_strcmp
  strcmp with optional ASCII case-insensitivity. notes: - NULL handling: * both
NULL => 0 * NULL < non-NULL
*/
int
d_registry_strcmp(
    const char* _a,
    const char* _b,
    bool        _case_sensitive
)
{
    if ( _a == _b )
    {
        return 0;
    }

    if ( !_a )
    {
        return -1;
    }

    if ( !_b )
    {
        return 1;
    }

    if ( _case_sensitive )
    {
        return strcmp(_a,
                      _b);
    }

    {
        const unsigned char* a = (const unsigned char*)_a;
        const unsigned char* b = (const unsigned char*)_b;

        while ( (*a != 0u) &&
                (*b != 0u) )
        {
            const unsigned char ca = d_internal_ascii_tolower(*a);
            const unsigned char cb = d_internal_ascii_tolower(*b);

            if ( ca != cb )
            {
                return (int)ca - (int)cb;
            }

            ++a;
            ++b;
        }

        // one (or both) ended: compare terminators too (like strcmp).
        return (int)d_internal_ascii_tolower(
                        *a) - (int)d_internal_ascii_tolower(*b);
    }
}


//==============================================================================
// 2.  D_REGISTRY_SCHEMA_MAX_ENUM_KEY
//==============================================================================

/*
d_registry_schema_max_enum_key
  finds maximum enum_key in schema rows. return: max enum_key; returns 0 if
schema is NULL or schema_count is 0.
*/
uint16_t
d_registry_schema_max_enum_key(
    const struct dj_registry_schema_row* _schema,
    size_t                               _schema_count
)
{
    if ( (!_schema) ||
         (_schema_count == 0u) )
    {
        return 0u;
    }

    uint16_t max_key = _schema[0].enum_key;

    for ( size_t i = 1u; i < _schema_count; ++i )
    {
        const uint16_t k = _schema[i].enum_key;

        if ( k > max_key )
        {
            max_key = k;
        }
    }

    return max_key;
}

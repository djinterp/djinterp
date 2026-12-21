/*******************************************************************************
* djinterp [wasm]                                                         host.c
*
* option_env's environment reader over the host's d_host_getenv, where a
* module's only system is its host: it refuses a value too long for the
* caller's buffer and says how long it is, where getenv would hold it in a
* buffer of its own. Elsewhere this unit is empty.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/host.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/wasm/c/host.h"  // corresponding header

#if D_WASM_HAS_HOST

// std
#include <stddef.h>  // size_t, NULL
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // UINT32_MAX


/*
d_wasm_getenv
  The host's count is 32 bits, so a buffer larger than UINT32_MAX bytes is
offered as UINT32_MAX; with no buffer, only the length is asked for.
*/
int32_t
d_wasm_getenv(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
)
{
    // the host's count is 32 bits; a larger buffer is offered as its most
    const uint32_t size   = (_size > (size_t)UINT32_MAX) ? UINT32_MAX
                                                         : (uint32_t)_size;
    int32_t        answer = 0;

    (void)_context;

    if (_name == NULL)
    {
        return 0;
    }

    // with no buffer, only the length is asked for
    answer = d_host_getenv(_name,
                           _value,
                           (_value != NULL) ? size : 0u);

    if (answer < 0)
    {
        return 0;
    }

    if (_length != NULL)
    {
        *_length = (size_t)answer;
    }

    return ( (_value != NULL) &&
             ((uint32_t)answer < size) ) ? 1 : -1;
}

#else

// a unit with no declaration is not C
typedef int d_wasm_host_unused;


#endif  // D_WASM_HAS_HOST

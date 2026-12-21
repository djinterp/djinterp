/*******************************************************************************
* djinterp [wasm]                                                   probe_heap.c
*
* The heap held to D_CFG_WASM_HEAP_MAX: built against an archive whose
* library has it set (libc.sh sets 4 MiB), the module takes blocks of 64 KiB
* until malloc refuses one, and says whether the refusal came with ENOMEM
* and before the module's memory passed the limit; then it frees them all
* and takes them again, so that what was freed is used. Only a module can
* answer it, so there is no native run to compare with.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/probe_heap.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <errno.h>   // errno, ENOMEM
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // printf
#include <stdlib.h>  // malloc, free


// D_PROBE_HEAP_LIMIT
//   constant: the heap's limit the probe is built with, 4 MiB.
#define D_PROBE_HEAP_LIMIT (4u * 1024u * 1024u)

// D_PROBE_HEAP_BLOCK
//   constant: the size of each block the probe takes.
#define D_PROBE_HEAP_BLOCK (64u * 1024u)

// D_PROBE_HEAP_MOST
//   constant: the most blocks the probe takes.
#define D_PROBE_HEAP_MOST  128

/**
 * @brief Takes D_PROBE_HEAP_BLOCK-byte blocks until malloc refuses one or
 *        D_PROBE_HEAP_MOST are held.
 *
 * @param[out] _blocks  receives the blocks.
 * @param[out] _errno   receives errno after the last malloc.
 * @return the blocks taken.
 */
static
size_t
d_probe_heap_take(
    void** _blocks,
    int*   _errno
)
{
    size_t taken = 0u;

    errno = 0;

    while (taken < D_PROBE_HEAP_MOST)
    {
        _blocks[taken] = malloc(D_PROBE_HEAP_BLOCK);

        if (_blocks[taken] == NULL)
        {
            break;
        }

        ++taken;
    }

    *_errno = errno;

    return taken;
}

int
main(void)
{
    void*        blocks[D_PROBE_HEAP_MOST];
    int          error  = 0;
    const size_t first  = d_probe_heap_take(blocks,
                                            &error);
    const size_t memory = (size_t)__builtin_wasm_memory_size(0) * 65536u;

    printf("first: %zu blocks, refused %d, ENOMEM %d, memory %zu <= %u: %d\n",
           first, first < D_PROBE_HEAP_MOST, error == ENOMEM, memory,
           D_PROBE_HEAP_LIMIT, memory <= D_PROBE_HEAP_LIMIT);

    for (size_t i = 0; i < first; ++i)
    {
        free(blocks[i]);
    }

    const size_t second = d_probe_heap_take(blocks,
                                            &error);

    printf("again: %zu blocks, the same %d\n",
           second,
           second == first);

    return ( (first > 0u)                    &&
             (first < D_PROBE_HEAP_MOST)     &&
             (error == ENOMEM)               &&
             (memory <= D_PROBE_HEAP_LIMIT)  &&
             (second == first) ) ? 0 : 1;
}

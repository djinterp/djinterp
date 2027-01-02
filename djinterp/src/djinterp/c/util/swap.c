/*******************************************************************************
* djinterp [utility]                                                      swap.c
*
* The definition of swap.h's exchange.
*   The two widths a caller reordering scalars or pointers asks for are
* exchanged whole, through a local of that width. Any other size goes through a
* block on the stack, as many times as it takes.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/swap.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/c/util/swap.h"  // corresponding header

// std
#include <string.h>  // memcpy
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// D_INTERNAL_SWAP_BLOCK
//   constant: the size of the stack block that wide objects are exchanged
// through, in bytes. Sized to be worth a vectorised copy without making the
// frame notable; the exchange loops rather than requiring an object to fit, so
// no size is too large.
#define D_INTERNAL_SWAP_BLOCK   64

/*
d_memswap
  The two most common widths are handled first and whole: a caller reordering
scalars or pointers spends real time here, and a memcpy of a constant size is a
pair of register moves rather than a call. Everything else moves a block at a
time, so the copy stays word-sized without allocating.
  Aliased operands return at once rather than being refused: exchanging an
object with itself is wasteful, not wrong.
*/
void
d_memswap(
    void*  _first,
    void*  _second,
    size_t _size
)
{
    // nothing to exchange, or nothing to exchange it with
    if ( (!_first)   ||
         (!_second)  ||
         (_first == _second) )
    {
        return;
    }

    // the widths that dominate: a 32-bit scalar
    if (_size == sizeof(uint32_t))
    {
        uint32_t word;  // filled before it is read

        memcpy(&word,   _first,  sizeof(uint32_t));
        memcpy(_first,  _second, sizeof(uint32_t));
        memcpy(_second, &word,   sizeof(uint32_t));

        return;
    }

    // ...and a 64-bit scalar or a pointer
    if (_size == sizeof(uint64_t))
    {
        uint64_t word;  // filled before it is read

        memcpy(&word,   _first,  sizeof(uint64_t));
        memcpy(_first,  _second, sizeof(uint64_t));
        memcpy(_second, &word,   sizeof(uint64_t));

        return;
    }

    char block[D_INTERNAL_SWAP_BLOCK];  // filled before it is read

    char*  left      = (char*)_first;
    char*  right     = (char*)_second;
    size_t remaining = _size;

    // wide objects: a block at a time, so the copy stays word-sized
    while (remaining >= D_INTERNAL_SWAP_BLOCK)
    {
        memcpy(block, left,  D_INTERNAL_SWAP_BLOCK);
        memcpy(left,  right, D_INTERNAL_SWAP_BLOCK);
        memcpy(right, block, D_INTERNAL_SWAP_BLOCK);

        left      += D_INTERNAL_SWAP_BLOCK;
        right     += D_INTERNAL_SWAP_BLOCK;
        remaining -= D_INTERNAL_SWAP_BLOCK;
    }

    // the tail, if the size is not a whole number of blocks
    if (remaining != 0)
    {
        memcpy(block, left,  remaining);
        memcpy(left,  right, remaining);
        memcpy(right, block, remaining);
    }

    return;
}

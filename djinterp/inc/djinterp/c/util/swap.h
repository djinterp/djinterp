/*******************************************************************************
* djinterp [utility]                                                      swap.h
*
* Byte-wise exchange of two objects of equal size.
*   This is the operation memcpy leaves out: a swap is neither a copy nor a
* move, and every generic container operation that reorders elements needs one.
* It lives here rather than in the sort subsystem because sorting is not the
* only caller: partitioning, rotation, reversal, shuffling and heap sift-down
* all exchange without copying.
*
*   The common widths are exchanged whole, since a caller reordering an array of
* scalars or pointers spends a visible fraction of its time here and a
* fixed-size memcpy compiles to a pair of register moves. Anything else moves
* through a fixed stack block, which keeps the copy word-sized, allocates
* nothing, and loops rather than requiring an object to fit.
*
* HOW TO USE
* ----------
*   Include swap.h and pass the two objects and the size they share:
*
*     d_memswap(&rows[i], &rows[j], sizeof(rows[i]));
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/swap.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BYTE-WISE EXCHANGE
    ------------------
    1.  Two objects
         1.  d_memswap
*/

#ifndef DJINTERP_C_UTIL_SWAP_H
#define DJINTERP_C_UTIL_SWAP_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  BYTE-WISE EXCHANGE
//==============================================================================

// 1.1    Two objects
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Exchanges the contents of two objects of one size.
 *
 * @note An object may be exchanged with itself, which does nothing. Objects
 *       that overlap without being the same are undefined, as they are for
 *       memcpy.
 *
 * @param[in,out] _first   the first object, `_size` bytes; NULL does nothing.
 * @param[in,out] _second  the second object, `_size` bytes; NULL does nothing.
 * @param[in]     _size    the size of each object, in bytes; 0 does nothing.
 */
void
d_memswap(
    void*  _first,
    void*  _second,
    size_t _size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SWAP_H

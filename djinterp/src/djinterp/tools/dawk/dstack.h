/*******************************************************************************
* djinterp [tools]                                                      dstack.h
*
* How much of its stack a parse, a run or an explanation has used.
*   Each of dawk's walks over a program goes into what the program nests by
* calling itself, and how deep a program nests is its writer's choice. A count
* of levels cannot bound the stack, as a level costs from under 100 bytes to
* over 1,000, so each walk measures instead: it says where the stack stood when
* it began, and asks at each level whether it has used more than it may. Past
* that the program is refused in words, where it crashed before.
*   It is dawk's own, and no header of inc's names it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dstack.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE STACK
    ---------
    1.  Types
         1.  dj_internal_stack
    2.  Functions
*/

#ifndef DJINTERP_TOOLS_DAWK_DSTACK_H
#define DJINTERP_TOOLS_DAWK_DSTACK_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t, UINTPTR_MAX


//==============================================================================
// 1.  THE STACK
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_stack
//   struct: the stack a walk may use: `budget` bytes from `base`, which is
// where the stack stood when the walk began. Before d_internal_stack_begin the
// base is 0, and nothing is spent. Where the platform has no uintptr_t there
// is nothing to measure with, and nothing ever is.
struct dj_internal_stack
{
    size_t    budget;
#ifdef UINTPTR_MAX
    uintptr_t base;
#endif  // UINTPTR_MAX
};

// 1.2    Functions
//------------------------------------------------------------------------------
#ifdef UINTPTR_MAX
/**
 * @brief Says where the stack stands, to within a frame.
 *
 * @note GCC and Clang are asked for the frame's own address, since a local's
 *       is not always in the stack: the address sanitizer may keep it in a
 *       place of its own, to see it used after its function returned.
 *       Elsewhere it is a local's.
 *
 * @return an address in it.
 */
static
inline
uintptr_t
d_internal_stack_here(void)
{
#if defined(__GNUC__)
    return (uintptr_t)__builtin_frame_address(0);
#else
    volatile char   marker = 0;
    const uintptr_t here   = (uintptr_t)&marker;

    return here;
#endif  // __GNUC__
}
#endif  // UINTPTR_MAX

/**
 * @brief Begins a walk: what it uses of the stack is counted from here.
 *
 * @param[in,out] _stack  the walk's stack, whose budget stays.
 */
static
inline
void
d_internal_stack_begin(
    struct dj_internal_stack* _stack
)
{
#ifdef UINTPTR_MAX
    _stack->base = d_internal_stack_here();
#else
    (void)_stack;
#endif  // UINTPTR_MAX

    return;
}

/**
 * @brief Whether a walk has used more stack than its budget.
 *
 * @note What it has used is the distance from where the stack stood when it
 *       began to where it stands now, whichever way the stack grows.
 *
 * @param[in] _stack  the walk's stack.
 * @return true when it has; false otherwise, and for a walk not begun.
 */
static
inline
bool
d_internal_stack_spent(
    const struct dj_internal_stack* _stack
)
{
#ifdef UINTPTR_MAX
    const uintptr_t here = d_internal_stack_here();
    const uintptr_t used = (here < _stack->base) ? (_stack->base - here)
                                                 : (here - _stack->base);

    return ( (_stack->base != 0u) &&
             (used > _stack->budget) );
#else
    (void)_stack;

    return false;
#endif  // UINTPTR_MAX
}


#endif  // DJINTERP_TOOLS_DAWK_DSTACK_H

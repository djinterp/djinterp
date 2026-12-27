/*******************************************************************************
* djinterp [render]                                                   labels2d.h
*
* Room for words in a picture: which boxes are taken, so that a label is written
* where nothing is, moved to another side, or left out.
*   What is drawn first says where it is; each label then asks for a box, tries
* the next where that one is taken, and takes the one it gets.
*
* HOW TO USE
* ----------
*     struct dj_labels2d labels;
*
*     d_labels2d_init(&labels, plot);         // words are kept in it
*
*     for (each dot)
*     {
*         d_labels2d_take(&labels, dot);
*     }
*
*     if (d_labels2d_try(&labels, above, 0.0))
*     {
*         ...                                 // written there
*     }
*
*     d_labels2d_release(&labels);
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
* path:      /inc/djinterp/modules/render/c/labels2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LABELS
    ------
    1.  The type
         1.  dj_labels2d
    2.  Its life
         1.  d_labels2d_init
         2.  d_labels2d_release
         3.  d_labels2d_clear
    3.  Finding room
         1.  d_labels2d_is_free
         2.  d_labels2d_take
         3.  d_labels2d_try
         4.  d_labels2d_beside
*/

#ifndef DJINTERP_C_RENDER_LABELS2D_H
#define DJINTERP_C_RENDER_LABELS2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_rect2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LABELS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_labels2d
//   struct: where words may be, and where they may not.
struct dj_labels2d
{
    struct dj_rect2d  within;  // none for anywhere
    struct dj_rect2d* taken;
    uint32_t          count;
    uint32_t          room;
    bool              lost;    // memory ran out for a box
};

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins with nothing taken, and no memory.
 *
 * @param[out] _labels  the labels.
 * @param[in]  _within  the box they are kept in; one that holds nothing for
 *                      anywhere.
 */
D_STATIC_INLINE
void
d_labels2d_init(
    struct dj_labels2d* _labels,
    struct dj_rect2d    _within
)
{
    _labels->within = _within;
    _labels->taken  = NULL;
    _labels->count  = 0u;
    _labels->room   = 0u;
    _labels->lost   = false;

    return;
}

// 1.2.2
/**
 * @brief Frees the memory, and leaves nothing taken.
 *
 * @param[in,out] _labels  the labels.
 */
void
d_labels2d_release(
    struct dj_labels2d* _labels
);

// 1.2.3
/**
 * @brief Leaves nothing taken, and keeps the memory.
 *
 * @param[in,out] _labels  the labels.
 */
D_STATIC_INLINE
void
d_labels2d_clear(
    struct dj_labels2d* _labels
)
{
    _labels->count = 0u;
    _labels->lost  = false;

    return;
}

// 1.3    Finding room
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Whether a box is free: in the box the labels are kept in, and over
 *        nothing that is taken.
 *
 * @param[in] _labels  the labels.
 * @param[in] _box     the box.
 * @param[in] _apart   how much is to be between it and what is taken; 0 for
 *                     boxes that may touch.
 * @return true if so.
 */
bool
d_labels2d_is_free(
    const struct dj_labels2d* _labels,
    struct dj_rect2d          _box,
    double                    _apart
);

// 1.3.2
/**
 * @brief Says that something is where a box is.
 *
 * @param[in,out] _labels  the labels.
 * @param[in]     _box     the box, wherever it is.
 * @return true, or false without memory, and then nothing knows of it.
 */
bool
d_labels2d_take(
    struct dj_labels2d* _labels,
    struct dj_rect2d    _box
);

// 1.3.3
/**
 * @brief Takes a box, if it is free.
 *
 * @param[in,out] _labels  the labels.
 * @param[in]     _box     the box.
 * @param[in]     _apart   how much is to be between it and what is taken.
 * @return true if it was, and is now taken.
 */
bool
d_labels2d_try(
    struct dj_labels2d* _labels,
    struct dj_rect2d    _box,
    double              _apart
);

// 1.3.4
/**
 * @brief Finds room for words beside a box: to its right, to its left, over it
 *        or under; and where no line runs, if there is such a place.
 *
 * @param[in,out] _labels      the labels.
 * @param[in]     _of          what the words are of.
 * @param[in]     _size        how wide and how high they are.
 * @param[in]     _gap         how far from it they are.
 * @param[in]     _lines       the ends of the lines, two for each; may be NULL
 *                             for none.
 * @param[in]     _line_count  how many lines.
 * @param[out]    _out         receives the box of the words.
 * @return true if there was some, which is now taken.
 */
bool
d_labels2d_beside(
    struct dj_labels2d*      _labels,
    struct dj_rect2d         _of,
    struct dj_point2d        _size,
    double                   _gap,
    const struct dj_point2d* _lines,
    uint32_t                 _line_count,
    struct dj_rect2d*        _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_LABELS2D_H

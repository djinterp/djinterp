/*******************************************************************************
* djinterp [render]                                                     bins2d.h
*
* How often each size comes: numbers counted in bins, which are the steps of a
* scale, so that a bar for each stands where an axis has its numbers. A
* histogram is bars2d.h's bars on them.
*
* HOW TO USE
* ----------
*     const struct dj_scale2d bins = d_bins2d_of(least, most, 200u, 0.0, false);
*     double                  counts[D_BINS2D_MOST];
*
*     d_bins2d_fill(&bins, ages, 200u, counts);
*
*     run.values        = counts;
*     chart.place_count = d_bins2d_count(&bins);
*     options.bins      = &bins;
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
* path:      /inc/djinterp/modules/render/c/bins2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BINS
    ----
    1.  Making them
         1.  D_BINS2D_MOST
         2.  d_bins2d_of
    2.  Asking them
         1.  d_bins2d_count
         2.  d_bins2d_middle
         3.  d_bins2d_find
         4.  d_bins2d_fill
         5.  D_BINS2D_TEXT_MAX
         6.  d_bins2d_write
*/

#ifndef DJINTERP_C_RENDER_BINS2D_H
#define DJINTERP_C_RENDER_BINS2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
#include "./scale2d.h"                            // dj_scale2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  BINS
//==============================================================================

// 1.1    Making them
//------------------------------------------------------------------------------
// 1.1.1
// D_BINS2D_MOST
//   constant: more bins than there ever are, however many are asked for.
#define D_BINS2D_MOST 512u

// 1.1.2
/**
 * @brief Makes bins for some numbers: about as many as are asked for, or as the
 *        numbers are worth.
 *
 * @param[in] _least   the least of the numbers.
 * @param[in] _most    the most.
 * @param[in] _count   how many there are.
 * @param[in] _wanted  about how many bins; below 1 for as many as are right.
 * @param[in] _whole   whether no number has a fraction, for a bin to be as wide
 *                     as one at the least.
 * @return a scale, a step a bin.
 */
struct dj_scale2d
d_bins2d_of(
    double _least,
    double _most,
    size_t _count,
    double _wanted,
    bool   _whole
);

// 1.2    Asking them
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief How many bins there are.
 *
 * @param[in] _bins  the bins.
 * @return it.
 */
uint32_t
d_bins2d_count(
    const struct dj_scale2d* _bins
);

// 1.2.2
/**
 * @brief Where the middle of a bin is.
 *
 * @param[in] _bins  the bins.
 * @param[in] _at    which bin, from 0.
 * @return the number.
 */
D_STATIC_INLINE
double
d_bins2d_middle(
    const struct dj_scale2d* _bins,
    uint32_t                 _at
)
{
    return _bins->from + (_bins->step * ((double)_at + 0.5));
}

// 1.2.3
/**
 * @brief Which bin a number is in.
 *
 * @param[in] _bins   the bins.
 * @param[in] _value  the number.
 * @return the bin; how many there are for a number in none.
 */
uint32_t
d_bins2d_find(
    const struct dj_scale2d* _bins,
    double                   _value
);

// 1.2.4
/**
 * @brief Counts numbers.
 *
 * @param[in]  _bins     the bins.
 * @param[in]  _numbers  the numbers; one that is missing is not a number, and
 *                       is not counted.
 * @param[in]  _count    how many.
 * @param[out] _out      receives how many there are in each bin.
 * @return how many were in a bin.
 */
size_t
d_bins2d_fill(
    const struct dj_scale2d* _bins,
    const double*            _numbers,
    size_t                   _count,
    double*                  _out
);

// 1.2.5
// D_BINS2D_TEXT_MAX
//   constant: the room for what a bin is called, its end included.
#define D_BINS2D_TEXT_MAX ((D_NUMBER_TEXT_MAX * 2u) + 8u)

// 1.2.6
/**
 * @brief Writes from where to where a bin goes: "10 - 20 km", with a dash
 *        between them.
 *
 * @param[in]  _bins    the bins.
 * @param[in]  _format  how the numbers are written.
 * @param[in]  _at      which bin, from 0.
 * @param[out] _out     receives the text, terminated.
 * @return its length.
 */
size_t
d_bins2d_write(
    const struct dj_scale2d*     _bins,
    const struct dj_number_text* _format,
    uint32_t                     _at,
    char                         _out[D_BINS2D_TEXT_MAX]
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_BINS2D_H

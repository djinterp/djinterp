/*******************************************************************************
* djinterp [render]                                           matrix2d_options.h
*
* How a table of what is tied to what is drawn: the options of matrix2d.h, in a
* header of their own.
*
* HOW TO USE
* ----------
*     struct dj_matrix2d_options options;
*
*     d_matrix2d_options_init(&options);
*     options.symmetric = true;
*
* OPTIONS
* -------
*   dj_matrix2d_options:
*     symmetric  whether what goes one way goes the other too; false
*     grouped    whether what is of one group stands apart from the next, where
*                things of a group are side by side; false
*     words      whether the weight of a cell is written in it, where it fits:
*                D_CHART2D_WORDS_NONE for not, or else so; not
*     format     how a weight is written; with two decimals that are not zeros
*     ref        what the cell of a row and a column is called in a scene, by
*                the program's own rule: a function given state, the row and the
*                column; NULL for nothing
*     state      what it is given
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/matrix2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a matrix is drawn
         1.  dj_matrix2d_ref_fn
         2.  dj_matrix2d_options
         3.  d_matrix2d_options_init
*/

#ifndef DJINTERP_C_RENDER_MATRIX2D_OPTIONS_H
#define DJINTERP_C_RENDER_MATRIX2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
#include "./chart2d_options.h"                    // dj_chart2d_words
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a matrix is drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_matrix2d_ref_fn
//   type: what the cell of a row and a column is called; 0 for nothing.
typedef uint32_t (*dj_matrix2d_ref_fn)(const void* _state,
                                       uint32_t    _row,
                                       uint32_t    _column);

// 1.1.2
// dj_matrix2d_options
//   struct: how a matrix is drawn; what each does is under OPTIONS above.
struct dj_matrix2d_options
{
    bool                  symmetric;
    bool                  grouped;
    enum dj_chart2d_words words;
    struct dj_number_text format;
    dj_matrix2d_ref_fn    ref;
    const void*           state;
};

// 1.1.3
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_matrix2d_options_init(
    struct dj_matrix2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_MATRIX2D_OPTIONS_H

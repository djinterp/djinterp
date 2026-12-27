/*******************************************************************************
* djinterp [render]                                           matrix2d_options.c
*
*   The options' defaults (matrix2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/matrix2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/matrix2d_options.h"  // its header
// std
#include <stddef.h>  // NULL


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_matrix2d_options_init
  Each as its description says.
*/
void
d_matrix2d_options_init(
    struct dj_matrix2d_options* _options
)
{
    _options->symmetric        = false;
    _options->grouped          = false;
    _options->words            = D_CHART2D_WORDS_NONE;
    _options->format           = d_number_text_plain();
    _options->format.precision = 2;
    _options->format.trim      = true;
    _options->ref              = NULL;
    _options->state            = NULL;

    return;
}

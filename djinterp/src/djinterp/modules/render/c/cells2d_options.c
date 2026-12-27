/*******************************************************************************
* djinterp [render]                                            cells2d_options.c
*
*   The options' defaults, and what the environment says of a terminal
* (cells2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/cells2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/cells2d_options.h"  // its header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strstr
// djinterp
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_cells2d_options_init
  Each as its description says.
*/
void
d_cells2d_options_init(
    struct dj_cells2d_options* _options
)
{
    _options->columns    = 80u;
    _options->rows       = 0u;
    _options->aspect     = 2.0;
    _options->camera     = NULL;
    _options->colors     = D_CELLS2D_FULL;
    _options->ascii      = false;
    _options->background = true;

    return;
}

// VARIABLE_MAX
//   constant: the room for a variable's value; none of these is as long.
#define VARIABLE_MAX 128u

/**
 * @brief Whether a variable of the environment is set, and has some text in it.
 *
 * @param[in] _name  the variable's name.
 * @param[in] _text  the text; "" for any.
 * @return true if so.
 */
static
bool
d_internal_cells2d_environment(
    const char* _name,
    const char* _text
)
{
    char   value[VARIABLE_MAX] = "";
    size_t length              = 0u;

    (void)d_getenv_copy(_name,
                        value,
                        sizeof(value),
                        &length);

    return ( (length > 0u) &&
             (strstr(value,
                     _text) != NULL) );
}

/*
d_cells2d_options_of_terminal
  The names every terminal program goes by.
*/
void
d_cells2d_options_of_terminal(
    struct dj_cells2d_options* _options
)
{
    const bool        all    = d_internal_cells2d_environment("LC_ALL",
                                                              "");
    const bool        kind   = d_internal_cells2d_environment("LC_CTYPE",
                                                              "");
    const char* const locale = (all) ? "LC_ALL" : (kind) ? "LC_CTYPE" : "LANG";
    const bool        wide   = ( (d_internal_cells2d_environment(locale,
                                                                 "UTF-8"))  ||
                                 (d_internal_cells2d_environment(locale,
                                                                 "utf8"))   ||
                                 (d_internal_cells2d_environment(locale,
                                                                 "UTF8"))   ||
                                 (d_internal_cells2d_environment(locale,
                                                                 "utf-8")) );
    const bool        full   =
        ( (d_internal_cells2d_environment("COLORTERM",
                                          "truecolor")) ||
          (d_internal_cells2d_environment("COLORTERM",
                                          "24bit")) );

    _options->ascii  = !wide;
    _options->colors = (full)
                       ? D_CELLS2D_FULL
                       : (d_internal_cells2d_environment(
                                                      "TERM",
                                                      "256"))
                       ? D_CELLS2D_256
                       : D_CELLS2D_16;

    if ( (d_internal_cells2d_environment("NO_COLOR",
                                         "")) ||
         (d_internal_cells2d_environment("TERM",
                                         "dumb")) )
    {
        _options->colors = D_CELLS2D_MONO;
    }

    return;
}

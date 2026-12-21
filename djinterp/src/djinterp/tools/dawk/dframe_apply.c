/*******************************************************************************
* djinterp [tools]                                                dframe_apply.c
*
*   d_awk_frame_apply, which gives a run the awk frame's values in force, as
* its variables. It stands apart from the frame (dframe.c) because it calls
* the interpreter: a program that registers the frame, and runs no awk, links
* the frame alone, and nothing of the interpreter or its pipes.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dframe_apply.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dframe.h"  // corresponding header

#if RE_STD_HAS_INT64

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strlen
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"           // framework root
#include "../../../../inc/djinterp/c/option/option_env.h"  // d_option_env_text,
                                                           // D_OPTION_ENV_ID
#include "../../../../inc/djinterp/tools/dawk/dinterp.h"  // d_awk_interp_set_variable
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// dj_internal_awk_frame_names
//   table: the variable each row gives a run, in dj_awk_frame_row's order.
static const char* const dj_internal_awk_frame_names[] =
{
    "FS",
    "OFS",
    "RS",
    "ORS"
};

D_STATIC_ASSERT( (sizeof(dj_internal_awk_frame_names) /
                  sizeof(dj_internal_awk_frame_names[0])) ==
                     (size_t)D_AWK_FRAME_ROWS,
                 "a variable's name for each of the awk frame's rows");

/*
d_awk_frame_apply
  A row is found by its id in the awk frame, and the frame given must see that
very row there, the one the awk frame's own `vars` holds: a frame that is not
the awk frame or under it, or that declares a row of its own at that id, is
refused, so a value never comes from another frame's row of the same name.
*/
bool
d_awk_frame_apply(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    struct dj_awk_interp*       _interp
)
{
    // parameter validation first
    if (_interp == NULL)
    {
        return false;
    }

    const struct dj_option_env* const awk = d_awk_frame();
    const struct dj_option_env* const env = (_env != NULL) ? _env : awk;

    // each row, given to the run as its variable
    for (uint32_t row = 0u; row < (uint32_t)D_AWK_FRAME_ROWS; ++row)
    {
        const uint32_t id = D_OPTION_ENV_ID(awk->depth,
                                            row);

        // the frame must see the awk frame's own row at its id
        if (d_option_env_var_at(env,
                                id) != awk->vars[row])
        {
            return false;
        }

        const char* const text = d_option_env_text(env,
                                                   _scope,
                                                   id);

        // a row always has a value; none means the scope is not the frame's
        if ( (text == NULL) ||
             (!d_awk_interp_set_variable(_interp,
                                         dj_internal_awk_frame_names[row],
                                         text,
                                         strlen(text))) )
        {
            return false;
        }
    }

    return true;
}


#endif  // RE_STD_HAS_INT64

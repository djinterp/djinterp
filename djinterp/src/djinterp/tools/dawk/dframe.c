/*******************************************************************************
* djinterp [tools]                                                      dframe.c
*
*   The awk frame, declared by its initialiser so that it is ready before the
* program runs, and d_awk_frame_apply, which gives a run its values.
*
*
* path:      /src/djinterp/tools/dawk/dframe.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.08
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dframe.h"  // corresponding header

#if RE_STD_HAS_INT64

// std
#include <stddef.h>  // NULL
#include <string.h>  // strlen
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dinterp.h"  // set_variable


//==============================================================================
// THE ROWS
//==============================================================================

// D_INTERNAL_AWK_FRAME_BINDINGS
//   constant: the frame's room for bindings: one per source for each row, in
// the global scope and in a few named ones.
#define D_INTERNAL_AWK_FRAME_BINDINGS  64u
// D_INTERNAL_AWK_FRAME_TEXT
//   constant: the size of the arena for the bindings' texts, which a regular
// expression's RS may make long; the arena is compacted when it fills, so it
// holds what is bound now, not all that ever was.
#define D_INTERNAL_AWK_FRAME_TEXT      2048u

// D_INTERNAL_AWK_FRAME_ROWS
//   constant: the rows, in dj_awk_frame_row's order, each with no knob.
static const struct dj_option_env_var D_INTERNAL_AWK_FRAME_ROWS[] =
{
    D_OPTION_ENV_TEXT("fs",
                      " ",
                      "FS, the field separator: a space splits "
                      "at runs of blanks"),
    D_OPTION_ENV_TEXT("ofs",
                      " ",
                      "OFS, the output field separator"),
    D_OPTION_ENV_TEXT("rs",
                      "\n",
                      "RS, the record separator: empty for "
                      "paragraphs, longer for a regular "
                      "expression"),
    D_OPTION_ENV_TEXT("ors",
                      "\n",
                      "ORS, the output record separator")
};

// D_INTERNAL_AWK_FRAME_NAMES
//   constant: the variable each row gives a run, in the same order.
static const char* const D_INTERNAL_AWK_FRAME_NAMES[] =
{
    "FS",
    "OFS",
    "RS",
    "ORS"
};


//==============================================================================
// THE FRAME
//==============================================================================

// dj_internal_awk_frame_storage
//   struct: the frame's storage.
D_OPTION_ENV_DECLARE(dj_internal_awk_frame_storage,
                     D_INTERNAL_AWK_FRAME_BINDINGS,
                     D_AWK_FRAME_ROWS,
                     D_INTERNAL_AWK_FRAME_TEXT);

// dj_internal_awk_frame
//   struct: the frame and its storage, one object.
struct dj_internal_awk_frame
{
    struct dj_option_env                 frame;
    struct dj_internal_awk_frame_storage storage;
};

// dj_internal_awk_frame_object
//   object: the awk frame over its own storage, its rows declared.
static struct dj_internal_awk_frame dj_internal_awk_frame_object =
{
    .frame =
    {
        .set =
        {
            .options        = dj_internal_awk_frame_object.storage.option_block,
            .values         = (unsigned char*)
                              dj_internal_awk_frame_object.storage.value_block,
            .count          = 0u,
            .capacity       = (uint32_t)D_INTERNAL_AWK_FRAME_BINDINGS,
            .value_used     = 0u,
            .value_capacity = (uint32_t)(sizeof(uint64_t) *
                                         D_INTERNAL_AWK_FRAME_BINDINGS)
        },
        .vars          = dj_internal_awk_frame_object.storage.var_block,
        .scopes        = NULL,
        .name          = "awk",
        .text          = dj_internal_awk_frame_object.storage.text_block,
        .text_capacity = (size_t)D_INTERNAL_AWK_FRAME_TEXT,
        .var_count     = (uint32_t)D_AWK_FRAME_ROWS,
        .var_capacity  = (uint32_t)D_AWK_FRAME_ROWS,
        .scope_count   = 0u
    },
    .storage =
    {
        .var_block = { &D_INTERNAL_AWK_FRAME_ROWS[D_AWK_FRAME_FS],
                       &D_INTERNAL_AWK_FRAME_ROWS[D_AWK_FRAME_OFS],
                       &D_INTERNAL_AWK_FRAME_ROWS[D_AWK_FRAME_RS],
                       &D_INTERNAL_AWK_FRAME_ROWS[D_AWK_FRAME_ORS] }
    }
};


//==============================================================================
// THE CALLS
//==============================================================================

/*
d_awk_frame
  A static frame, its rows given their defaults before the first call.
*/
struct dj_option_env*
d_awk_frame(void)
{
    return &dj_internal_awk_frame_object.frame;
}

/*
d_awk_frame_apply
  A row is found by its id in the awk frame, and the frame given must see that
very row there: a frame that is not the awk frame or under it, or that
declares a row of its own at that id, is refused, so a value never comes from
another frame's row of the same name.
*/
bool
d_awk_frame_apply(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    struct dj_awk_interp*       _interp
)
{
    const struct dj_option_env* const awk = &dj_internal_awk_frame_object.frame;
    const struct dj_option_env* const env = (_env != NULL) ? _env : awk;
    uint32_t                          row = 0;

    // parameter validation first
    if (_interp == NULL)
    {
        return false;
    }

    for (row = 0u; row < (uint32_t)D_AWK_FRAME_ROWS; ++row)
    {
        const uint32_t    id   = D_OPTION_ENV_ID(awk->depth,
                                                 row);
        const char*       text = NULL;

        // the frame must see the awk frame's own row at its id
        if (d_option_env_var_at(env,
                                id) != &D_INTERNAL_AWK_FRAME_ROWS[row])
        {
            return false;
        }

        text = d_option_env_text(env,
                                 _scope,
                                 id);

        // a row always has a value; none means the scope is not the frame's
        if ( (text == NULL) ||
             (!d_awk_interp_set_variable(_interp,
                                         D_INTERNAL_AWK_FRAME_NAMES[row],
                                         text,
                                         strlen(text))) )
        {
            return false;
        }
    }

    return true;
}

#endif  // RE_STD_HAS_INT64

/*******************************************************************************
* djinterp [tools]                                                      dframe.c
*
*   The awk frame, declared by its initialiser so that it is ready before the
* program runs. d_awk_frame_apply, which gives a run its values, is in
* dframe_apply.c: it calls the interpreter, and a program that registers the
* frame without running awk links this unit alone.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dframe.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dframe.h"  // corresponding header

#if RE_STD_HAS_INT64

// std
#include <stddef.h>  // NULL
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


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

// dj_internal_awk_frame_rows
//   table: the rows, in dj_awk_frame_row's order, each with no knob.
static const struct dj_option_env_var dj_internal_awk_frame_rows[] =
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


//==============================================================================
// THE FRAME
//==============================================================================

// dj_internal_awk_frame_storage
//   struct: the frame's storage.
D_OPTION_ENV_DECLARE(dj_internal_awk_frame_storage,
                     D_INTERNAL_AWK_FRAME_BINDINGS,
                     D_AWK_FRAME_ROWS,
                     D_INTERNAL_AWK_FRAME_TEXT);

// dj_internal_awk_frame_state
//   struct: the frame and its storage, one object.
struct dj_internal_awk_frame_state
{
    struct dj_option_env                 frame;
    struct dj_internal_awk_frame_storage storage;
};

// dj_internal_awk_frame
//   object: the awk frame over its own storage, its rows declared.
static struct dj_internal_awk_frame_state dj_internal_awk_frame =
{
    .frame =
    {
        .set =
        {
            .options        = dj_internal_awk_frame.storage.option_block,
            .values         = (unsigned char*)
                              dj_internal_awk_frame.storage.value_block,
            .count          = 0u,
            .capacity       = (uint32_t)D_INTERNAL_AWK_FRAME_BINDINGS,
            .value_used     = 0u,
            .value_capacity = (uint32_t)(sizeof(uint64_t) *
                                         D_INTERNAL_AWK_FRAME_BINDINGS)
        },
        .vars          = dj_internal_awk_frame.storage.var_block,
        .scopes        = NULL,
        .name          = "awk",
        .text          = dj_internal_awk_frame.storage.text_block,
        .text_capacity = (size_t)D_INTERNAL_AWK_FRAME_TEXT,
        .var_count     = (uint32_t)D_AWK_FRAME_ROWS,
        .var_capacity  = (uint32_t)D_AWK_FRAME_ROWS,
        .scope_count   = 0u
    },
    .storage =
    {
        .var_block = { &dj_internal_awk_frame_rows[D_AWK_FRAME_FS],
                       &dj_internal_awk_frame_rows[D_AWK_FRAME_OFS],
                       &dj_internal_awk_frame_rows[D_AWK_FRAME_RS],
                       &dj_internal_awk_frame_rows[D_AWK_FRAME_ORS] }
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
    return &dj_internal_awk_frame.frame;
}


#endif  // RE_STD_HAS_INT64

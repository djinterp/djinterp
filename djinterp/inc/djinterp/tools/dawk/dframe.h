/*******************************************************************************
* djinterp [tools]                                                      dframe.h
*
*   The awk machine's settings, as djinterp's registry keeps them: a frame
* named awk, which awk's djin names as its settings, with four rows:
*     awk.fs   FS,  the field separator           a space
*     awk.ofs  OFS, the output field separator    a space
*     awk.rs   RS,  the record separator          a newline
*     awk.ors  ORS, the output record separator   a newline
* Each default is awk's own.
*
*   THE INTERPRETER DOES NOT READ THE FRAME. dinterp.h knows nothing of
* option_env, and dawk the tool keeps its own settings (dsettings.h).
* d_awk_frame_apply reads the rows' values in force and gives them to a run,
* once, before it starts, as -v gives a value. A program that changes FS
* changes its own variable, never the row, and a row changed while a run goes
* on changes nothing in it.
*   A row's text is the variable's value as it stands: no escape in it is
* decoded, where -v decodes its value's. A settings file's quoted value has
* decoded its own escapes already (option_env.h, d_option_env_put_from), so
* awk.fs="\t" is a tab, and awk.rs=\n is a backslash and an n.
*
* HOW TO USE
* ----------
* The frame is static and ready before the program runs. awk's djin names it
* as its settings, and d_djin_register registers it; a program with no djin
* registers it itself:
*     d_option_env_registry_add(d_option_env_registry(), d_awk_frame());
* and, for each run:
*     struct dj_awk_interp* run = d_awk_interp_new(program);
*
*     if ( (run) &&
*          (d_awk_frame_apply(NULL, D_OPTION_ENV_GLOBAL, run)) )
*     {
*         ... the call's own -v assigns, which then win over the rows ...
*         status = d_awk_interp_run(run);
*     }
*
* OPTIONS
* -------
*   The four rows above, set by their full names as every djin's settings
* are (option_env_registry.h): --awk.fs=: on the command line, say, or
* awk.rs="" in a settings file for paragraphs. No knob gives any of them
* another default: a build that wants another separator has its program, or
* its settings file, say so.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. On the option core's 64-bit floor, as
* option_env_registry.h is: where re_std has no 64-bit integer (RE_STD_HAS_INT64
* is 0), it declares nothing.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dframe.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FRAME
    ---------
    1.  Rows and access
         1.  dj_awk_frame_row
         2.  d_awk_frame
         3.  d_awk_frame_apply
*/

#ifndef DJINTERP_TOOLS_DAWK_DFRAME_H
#define DJINTERP_TOOLS_DAWK_DFRAME_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../c/option/option_env.h"  // dj_option_env, D_OPTION_ENV_GLOBAL

#if RE_STD_HAS_INT64

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus

// forward declarations
struct dj_awk_interp;


//==============================================================================
// 1.  THE FRAME
//==============================================================================

// 1.1    Rows and access
//------------------------------------------------------------------------------
// 1.1.1
// dj_awk_frame_row
//   enum: the frame's rows, in order: a row's index, so that its id is
// D_OPTION_ENV_ID(d_awk_frame()->depth, row).
enum dj_awk_frame_row
{
    D_AWK_FRAME_FS = 0,  // awk.fs,  FS
    D_AWK_FRAME_OFS,     // awk.ofs, OFS
    D_AWK_FRAME_RS,      // awk.rs,  RS
    D_AWK_FRAME_ORS,     // awk.ors, ORS
    D_AWK_FRAME_ROWS
};

// 1.1.2
// d_awk_frame
//   function: the awk frame, named awk: static, ready before the program
// runs, and never null.
/**
 * @brief The awk frame, named awk: static, ready before the program runs.
 *
 * @return the frame; never NULL.
 */
struct dj_option_env*
d_awk_frame(void);

// 1.1.3
// d_awk_frame_apply
//   function: gives a run the frame's values.
/**
 * @brief Gives a run the awk frame's values in force: FS, OFS, RS and ORS,
 *        each from its row.
 *
 * @note Call it once, after d_awk_interp_new and before the run's own -v
 *       assigns, so that they win over the rows, and before
 *       d_awk_interp_run, which runs BEGIN with the values.
 * @note Each value is input-derived text, as an assignment's is, and is
 *       given as it stands, with no escape decoded
 *       (d_awk_interp_set_variable).
 *
 * @param[in]     _env     the awk frame, or a frame under it, which reads
 *                         its rows through its own bindings; NULL for the
 *                         awk frame.
 * @param[in]     _scope   the scope to read in: D_OPTION_ENV_GLOBAL, or a
 *                         scope the frame can see.
 * @param[in,out] _interp  the run.
 * @return `true` if all four were given; `false` for no run, for a frame
 *         that does not see the awk frame's rows, or when memory ran out,
 *         and then the run may hold some of them: free it.
 */
bool
d_awk_frame_apply(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    struct dj_awk_interp*       _interp
);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_TOOLS_DAWK_DFRAME_H

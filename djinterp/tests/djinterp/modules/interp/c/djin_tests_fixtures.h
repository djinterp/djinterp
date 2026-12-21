/*******************************************************************************
* djinterp [interp]                                        djin_tests_fixtures.h
*
*   The suite's fixtures: a frame's room, the schema rows two test djins
* declare, the program's reserved names, and a frame made from rows in its
* room. They are defined in djin_tests_fixtures.c.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/interp/c/djin_tests_fixtures.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_INTERP_DJIN_TESTS_FIXTURES_H
#define DJINTERP_TESTS_INTERP_DJIN_TESTS_FIXTURES_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "./djin_tests.h"  // the suite, and djin.h
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// dj_tests_djin_room
//   struct: the room one test frame needs.
D_OPTION_ENV_DECLARE(dj_tests_djin_room,
                     16,
                     8,
                     256);

// the rows of the djin "awk" (four) and of the frame "printer" (one)
extern const struct dj_option_env_var dj_tests_djin_awk_rows[4];
extern const struct dj_option_env_var dj_tests_djin_printer_rows[1];

// the program's own command names, ending in a null
extern const char* const dj_tests_djin_reserved[];

// the djin "awk"'s two commands
extern const struct dj_djin_command dj_tests_djin_awk_commands[2];

/**
 * @brief Makes a frame named `_name` in `_room`, declaring `_rows`.
 *
 * @param[out] _frame  the frame.
 * @param[out] _room   the storage the frame's variables live in.
 * @param[in]  _name   the frame's name.
 * @param[in]  _rows   the rows it declares.
 * @param[in]  _count  how many rows there are.
 * @return true when the frame was made.
 */
bool
d_tests_djin_frame_make(
    struct dj_option_env*           _frame,
    struct dj_tests_djin_room*      _room,
    const char*                     _name,
    const struct dj_option_env_var* _rows,
    uint32_t                        _count
);


#endif  // DJINTERP_TESTS_INTERP_DJIN_TESTS_FIXTURES_H

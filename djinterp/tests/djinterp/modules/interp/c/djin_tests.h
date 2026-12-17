/*******************************************************************************
* djinterp [interp]                                                 djin_tests.h
*
*   The suite of modules/interp/djin.h, on DTest's C face: the set's checks
* of a djin's record, its registration of the djin's settings in a registry
* of the suite's own, the text the program's `list` and `describe` write, and
* the call record a command runs through, with a command's blocks.
* Each test makes its own registry and frames (djin_tests_set.c), so no test
* sees another's djins.
*
*
* path:      /tests/djinterp/modules/interp/c/djin_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SET
    -------
2.  AS TEXT
    -------
3.  THE CALL
    --------
4.  THE MODULE
    ----------
*/

#ifndef DJINTERP_TESTS_INTERP_DJIN_TESTS_H
#define DJINTERP_TESTS_INTERP_DJIN_TESTS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/interp/c/djin.h"  // under test
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


//==============================================================================
// 1.  THE SET
//==============================================================================

/**
 * @brief Tests d_djin_set_init.
 *
 * @note A null set, or null room with a capacity, is INVALID; a set is made
 *       empty, with no room or registry too.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_set_init(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests d_djin_register.
 *
 * @note A djin with commands, settings and a describe slot of desc's sink
 *       registers, and is listed; its frame is then the registry's djin of its
 *       name; a djin with neither registers without a registry.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_register(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests the records d_djin_register refuses.
 *
 * @note A null djin, another ABI, a short record, and names, versions,
 *       summaries or commands out of shape are INVALID, as is a settings frame
 *       named otherwise than the djin; a program's own name is RESERVED.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_register_refused(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests how d_djin_register registers a djin's settings.
 *
 * @note A frame already in the registry is taken as it is; another frame of the
 *       djin's name is a DUPLICATE, as is a second djin of a name; a full set
 *       is FULL; settings with no registry to put them in are SETTINGS.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_register_settings(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests finding a djin and a command.
 *
 * @note A djin is found by a name that need not end in a NUL; a command by
 *       name, an unknown one not; the statuses have their names.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_find(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs section 1's tests, in order.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_set_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  AS TEXT
//==============================================================================

/**
 * @brief Tests the list the program's `list` writes.
 *
 * @note The djins, a line each in the order registered, then the frames no djin
 *       names, as "settings only"; each column as wide as its widest entry, the
 *       last unpadded; no CR in it.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_write_list(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests the description the program's `describe` writes.
 *
 * @note A djin's heading, summary, commands and settings, to the byte: each
 *       setting's full name, kind, default, knob and help; a frame no djin
 *       names, as settings only; no CR in either.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_write_description(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests names and defaults longer than the room.
 *
 * @note A full name longer than the room shows as its 127 characters, ending in
 *       "..."; a text default as 95, its quote and 91 of its own, ending in
 *       "...".
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_write_long(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests text defaults that hold what a settings file escapes.
 *
 * @note A line feed, a return and a tab show as \n, \r and \t, a quote and a
 *       backslash after a backslash, and any other control character as \xHH,
 *       so that the row stays on its line.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_write_escaped(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests the writers' answers to a sink that refuses.
 *
 * @note Each answers -1 to a sink that takes less than it is given, or refuses
 *       any one write, and 0 when none is refused; and -1 to what it cannot
 *       write about: no set, no djin, a frame with no name.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_write_refused(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs section 2's tests, in order.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_text_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 3.  THE CALL
//==============================================================================

/**
 * @brief Tests the call record's layout.
 *
 * @note Its members in the order djin.h gives them, the two values last; its
 *       size covering every member.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_call_record(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests a command run through the call record.
 *
 * @note It reads the djin, the command and the value given, leaves the value it
 *       comes to in the program's, and returns the status `run` does; with no
 *       value, or one it cannot take, it says why and its output is nothing.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_call_run(
    struct dj_test_suite* _suite
);

/**
 * @brief Tests a command's blocks.
 *
 * @note A djin whose commands take each kind registers; a raw block's end is
 *       found in its dialect; a block of the language runs on an item
 *       through the call's `run_block`, and without one the command says so;
 *       the description says which commands take a block.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_call_blocks(
    struct dj_test_suite* _suite
);

/**
 * @brief Runs section 3's tests, in order.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_call_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 4.  THE MODULE
//==============================================================================

/**
 * @brief Runs every djin test, section by section, the set's first.
 *
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return whether every check held.
 */
bool
d_tests_djin_run_all(
    struct dj_test_suite* _suite
);

#endif  // DJINTERP_TESTS_INTERP_DJIN_TESTS_H

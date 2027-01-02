/*******************************************************************************
* djinterp [desc]                                                   desc_tests.h
*
*   The suite of c/desc's core, in DTest's C face: the sink a describer emits
* facts into, what it wants, how it stops and how it nests, the machine it
* writes to, and both describer forms; then the units engine, the machines,
* and the describers of memory's, filesys's, DTest's, db's and net's types,
* db's vendors' and net's protocols' options among them. The runner in its
* CMake leaf makes the suite and runs each section.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_DESC_TESTS_H
#define DJINTERP_TESTS_C_DESC_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds desc's core to a suite, under its module, each test in the block
 *        of desc.h.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's units engine, its derived facts, its djin and its macro
 *        layer to a suite, each test in the block of desc_units.h, in the
 *        module d_tests_desc opened.
 *
 * @note Call it after d_tests_desc.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_units(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's text, JSON and collecting machines, and describing to a
 *        stream as the options say, to a suite, each test in the block of
 *        desc_machines.h, in the module d_tests_desc opened.
 *
 * @note Call it after d_tests_desc_units.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_machines(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of memory's types to a suite: each type
 *        against its describer's record of it, then each describer's facts and
 *        prose, each test in the block of desc/of/mem_desc.h, in the module
 *        d_tests_desc opened.
 *
 * @note Call it after d_tests_desc_machines.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_mem(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of filesys's types to a suite, as
 *        d_tests_desc_of_mem adds memory's, in the block of
 *        desc/of/filesys_desc.h.
 *
 * @note Call it after d_tests_desc_of_mem.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_filesys(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of DTest's C types to a suite, in the block of
 *        desc/of/test_desc.h.
 *
 * @note Call it after d_tests_desc_of_filesys.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_test(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of db's common types to a suite, in the block
 *        of desc/of/db_desc.h.
 *
 * @note Call it after d_tests_desc_of_test.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_db(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of db's vendors' types to a suite, in the
 *        block of desc/of/db_vendor_desc.h; its secrets as the build's
 *        D_CFG_DESC_OF_DB_SECRETS shows them.
 *
 * @note Call it after d_tests_desc_of_db.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_db_vendor(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of net's common types to a suite, in the
 *        block of desc/of/net_desc.h; a URL's password and query as the
 *        build's D_CFG_DESC_OF_NET_SECRETS shows them.
 *
 * @note Call it after d_tests_desc_of_db_vendor.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_net(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of net's protocols' options to a suite, in
 *        the block of desc/of/net_options_desc.h; each password, token and
 *        proxy password as the build's D_CFG_DESC_OF_NET_SECRETS shows it.
 *
 * @note Call it after d_tests_desc_of_net.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_net_options(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds desc's describers of the containers' types to a suite, in the
 *        block of container_desc.h: a registry, an enum map and a pointer
 *        vector, their prose, their facts and what they hold.
 *
 * @note Call it after d_tests_desc_of_net_options.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_container(
    struct dj_test_suite* _suite
);

/**
 * @brief Adds the fixed registry of every type desc describes in its library
 *        to a suite, in the block of desc_of_registry: its rows, held to the
 *        describers' layout rows, and the names they are found by.
 *
 * @note Call it after d_tests_desc_of_container.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_of_registry(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_DESC_TESTS_H

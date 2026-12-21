/*******************************************************************************
* djinterp [dynload]                                             dynload_tests.h
*
*   The suite of modules/dynload, on DTest's C face: signatures read
* strictly and never accepted once changed, and made by a signer elsewhere
* through prepare and attach; modules loaded, referenced,
* used, unloaded (and gone from memory), unloaded automatically, kept
* resident, and loaded from several threads; every refusal a load can
* give; and the files themselves: links, special files, permissions and how
* the bytes reach the system's loader.
*   The suite signs its fixture modules (fixture/dynload_fixture.c, a
* variant per define) as it goes, with fixed keys, into a private directory
* of its own made under D_TESTS_DYNLOAD_WORK, and removes it at the end.
* It is built twice: against the library as configured, and with
* D_CFG_DYNLOAD_STAGE_PATH, so that both ways of staging a module are
* tested where the platform has both.
*   POSIX only: the fixtures and the file tests use POSIX calls.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/dynload_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#ifndef DJINTERP_TESTS_DYNLOAD_TESTS_H
#define DJINTERP_TESTS_DYNLOAD_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"                    // framework root
#include "../../../../../inc/djinterp/modules/crypto/c/ed25519.h"     // the suite's keys
#include "../../../../../inc/djinterp/modules/dynload/c/dynload.h"     // under test
#include "../../../../../inc/djinterp/modules/dynload/c/dynload_sig.h" // under test
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"     // DTest's C face


/******************************************************************************
 * I. SIGNATURES
 *****************************************************************************/

bool d_tests_dynload_sig_round_trip(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_sig_strict(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_sig_changes(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_sig_prepare_attach(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_versions(
    struct dj_test_suite* _suite
);

// I.   aggregation function
bool d_tests_dynload_sig_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * II. LOADING AND UNLOADING
 *****************************************************************************/

bool d_tests_dynload_load_basic(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_load_unload(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_load_auto_unload(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_load_resident(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_load_versions(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_load_capacity(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_load_threads(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_load_kept(
    struct dj_test_suite* _suite
);

// II.  aggregation function
bool d_tests_dynload_load_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * III. REFUSALS
 *****************************************************************************/

bool d_tests_dynload_refuse_lookup(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_refuse_signature(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_refuse_bytes(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_refuse_records(
    struct dj_test_suite* _suite
);

// III. aggregation function
bool d_tests_dynload_refuse_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * IV. FILES
 *****************************************************************************/

bool d_tests_dynload_files_links(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_files_special(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_files_permissions(
    struct dj_test_suite* _suite
);

bool d_tests_dynload_files_staging(
    struct dj_test_suite* _suite
);

// IV.  aggregation function
bool d_tests_dynload_files_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * FIXTURES
 *****************************************************************************/

// D_TESTS_DYNLOAD_METHOD_MEMORY, D_TESTS_DYNLOAD_METHOD_PATH
//   constant: how this build stages a module, as d_tests_dynload_method
// finds it.
#define D_TESTS_DYNLOAD_METHOD_MEMORY 0
#define D_TESTS_DYNLOAD_METHOD_PATH   1

// dj_tests_dynload_env
//   type: a test's private directory, its keys, and the host record its
// loaders give modules, which counts their init and fini.
struct dj_tests_dynload_env
{
    char                   dir[512];           // the private directory
    unsigned char          seed[32];           // the trusted key's secret
    unsigned char          other_seed[32];     // an untrusted key's secret
    struct dj_dynload_key  keys[1];            // the trusted key
    struct dj_dynload_host host;               // logs into the counts
    unsigned               inits;              // "init" lines logged
    unsigned               finis;              // "fini" lines logged
    unsigned               wrong;              // any other line
};

// dj_tests_fixture_math
//   type: the fixture's "fixture.math" table, version 1.
struct dj_tests_fixture_math
{
    int (*add)(int _a, int _b);
    int (*loads)(void);
};

// dj_tests_fixture_text
//   type: the fixture's "fixture.text" table, version 2.
struct dj_tests_fixture_text
{
    const char* (*name)(void);
};

/**
 * @brief Makes a private directory, mode 0700, and the keys and host.
 *
 * @param[out] _env  the environment.
 * @return true when the directory was made.
 */
bool d_tests_dynload_env_open(
    struct dj_tests_dynload_env* _env
);

/**
 * @brief Removes the private directory and everything in it, one level of
 *        subdirectories deep.
 *
 * @param[in,out] _env  the environment.
 */
void d_tests_dynload_env_close(
    struct dj_tests_dynload_env* _env
);

/**
 * @brief Makes a path in the private directory: the directory, '/', the
 *        name, then the suffix.
 *
 * @param[in]  _env     the environment.
 * @param[in]  _name    the name.
 * @param[in]  _suffix  the suffix, or NULL for none.
 * @param[out] _out     the room.
 * @param[in]  _size    its size.
 * @return _out.
 */
const char* d_tests_dynload_path(
    const struct dj_tests_dynload_env* _env,
    const char*                        _name,
    const char*                        _suffix,
    char*                              _out,
    size_t                             _size
);

/**
 * @brief Copies a built variant of the fixture into the private directory
 *        as NAME plus the platform's suffix, mode 0600.
 *
 * @param[in] _env      the environment.
 * @param[in] _variant  the variant's file name, without its suffix.
 * @param[in] _as       the module's name there.
 * @return true when it was copied.
 */
bool d_tests_dynload_place(
    const struct dj_tests_dynload_env* _env,
    const char*                        _variant,
    const char*                        _as
);

/**
 * @brief Signs a module in the private directory, writing its signature
 *        beside it.
 *
 * @param[in] _env       the environment.
 * @param[in] _as        the module's name there.
 * @param[in] _name      the name signed, or NULL for _as.
 * @param[in] _version   the version signed, or NULL for "1.2.3".
 * @param[in] _platform  the platform signed, or NULL for this one's.
 * @param[in] _seed      the key's secret, or NULL for the trusted one.
 * @return true when it was signed.
 */
bool d_tests_dynload_sign(
    const struct dj_tests_dynload_env* _env,
    const char*                        _as,
    const char*                        _name,
    const char*                        _version,
    const char*                        _platform,
    const unsigned char*               _seed
);

/**
 * @brief Places a variant and signs it, as it is.
 *
 * @param[in] _env      the environment.
 * @param[in] _variant  the variant's file name.
 * @param[in] _as       the module's name there, and the name signed.
 * @param[in] _version  the version signed, or NULL for "1.2.3".
 * @return true when both were done.
 */
bool d_tests_dynload_ready(
    const struct dj_tests_dynload_env* _env,
    const char*                        _variant,
    const char*                        _as,
    const char*                        _version
);

/**
 * @brief Writes a file in the private directory, mode 0600, replacing any
 *        of the name.
 *
 * @param[in] _env   the environment.
 * @param[in] _file  its name there, suffix and all.
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return true when written.
 */
bool d_tests_dynload_write(
    const struct dj_tests_dynload_env* _env,
    const char*                        _file,
    const void*                        _data,
    size_t                             _size
);

/**
 * @brief Changes one byte of a file in the private directory.
 *
 * @param[in] _env     the environment.
 * @param[in] _file    its name there, suffix and all.
 * @param[in] _offset  the byte's offset; past the end, a byte is added.
 * @param[in] _xor     what it is changed by.
 * @return true when changed.
 */
bool d_tests_dynload_poke(
    const struct dj_tests_dynload_env* _env,
    const char*                        _file,
    size_t                             _offset,
    unsigned char                      _xor
);

/**
 * @brief The text, in /proc/self/maps, that marks this build's staged
 *        modules: the memory file's name, or the private directory.
 *
 * @param[in]  _env   the environment.
 * @param[out] _out   the room.
 * @param[in]  _size  its size.
 * @return _out.
 */
const char* d_tests_dynload_needle(
    const struct dj_tests_dynload_env* _env,
    char*                              _out,
    size_t                             _size
);

/**
 * @brief Makes a loader over the private directory, trusting the
 *        environment's key and giving modules its host record.
 *
 * @param[in,out] _env       the environment.
 * @param[out]    _loader    the loader.
 * @param[out]    _room      its slots.
 * @param[in]     _capacity  how many.
 * @param[in]     _flags     D_DYNLOAD_AUTO_UNLOAD or 0.
 * @return as d_dynload_init.
 */
int d_tests_dynload_loader(
    struct dj_tests_dynload_env* _env,
    struct dj_dynload*           _loader,
    struct dj_dynload_slot*      _room,
    uint32_t                     _capacity,
    uint32_t                     _flags
);

/**
 * @brief Loads a module with room for the message, which is noted in the
 *        suite when the status is not the one expected.
 *
 * @param[in]  _suite     the suite, for the note.
 * @param[in]  _loader    the loader.
 * @param[in]  _name      the module's name.
 * @param[in]  _min       the oldest version taken, or NULL.
 * @param[in]  _expected  the status expected.
 * @param[out] _ref       the reference.
 * @return the status.
 */
int d_tests_dynload_load(
    struct dj_test_suite*  _suite,
    struct dj_dynload*     _loader,
    const char*            _name,
    const char*            _min,
    int                    _expected,
    struct dj_dynload_ref* _ref
);

/**
 * @brief Counts the lines of /proc/self/maps that hold a text.
 *
 * @param[in] _needle  the text.
 * @return the count; -1 where /proc/self/maps cannot be read.
 */
int d_tests_dynload_mapped(
    const char* _needle
);

/**
 * @brief Tells how this build stages a module on this machine, as
 *        dynload_file.c decides it.
 *
 * @return D_TESTS_DYNLOAD_METHOD_MEMORY or _PATH.
 */
int d_tests_dynload_method(void);

/**
 * @brief Tells whether every directory above the private directory would
 *        pass the path method's checks.
 *
 * @param[in] _env  the environment.
 * @return true when they would.
 */
bool d_tests_dynload_ancestors_safe(
    const struct dj_tests_dynload_env* _env
);

/******************************************************************************
 * RUNNER
 *****************************************************************************/

bool d_tests_dynload_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_DYNLOAD_TESTS_H

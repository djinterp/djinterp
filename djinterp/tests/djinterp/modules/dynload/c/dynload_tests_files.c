/*******************************************************************************
* djinterp [dynload]                                       dynload_tests_files.c
*
*   The files themselves: a module or signature that is a link, a FIFO or a
* directory; permissions and owners, which matter where the system's loader
* opens the module's path again and not where it is given the bytes read;
* and how the bytes reach the system's loader in each method.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/dynload_tests_files.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.26
*******************************************************************************/

// POSIX only: the build makes this suite off Windows alone
#if !defined(_WIN32)

// std
#include <stdio.h>   // rename, snprintf
#include <string.h>  // memset
// posix
#include <sys/stat.h>  // chmod, mkdir, mkfifo
#include <unistd.h>    // chown, geteuid, symlink, unlink
// djinterp
#include "./dynload_tests.h"  // the suite


/**
 * @brief Loads a module, checks the status, and unloads it where it
 *        loaded.
 *
 * @param[in]     _suite     the suite.
 * @param[in,out] _loader    the loader.
 * @param[in]     _name      the module's name.
 * @param[in]     _expected  the status expected.
 * @return true when the status was the one expected, and a loaded module
 *         unloaded again.
 */
static bool
d_tests_dynload_try(
    struct dj_test_suite* _suite,
    struct dj_dynload*    _loader,
    const char*           _name,
    int                   _expected
)
{
    struct dj_dynload_ref ref;
    const int             status = d_tests_dynload_load(_suite, _loader,
                                                        _name, NULL,
                                                        _expected, &ref);

    if (status == D_DYNLOAD_STATUS_OK)
    {
        (void)d_dynload_release(&ref);
        (void)d_dynload_unload(_loader, _name);
    }

    return (status == _expected) &&
           (d_dynload_count(_loader) == 0u);
}

/*
d_tests_dynload_files_links
  Tests the following:
  - a module that is a link to a rightly signed module is INSECURE
  - a signature that is a link to the right signature is INSECURE
  - a directory reached through a link is followed: the loader's
    directories are the program's to choose
*/
bool
d_tests_dynload_files_links(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    struct dj_dynload_options   options;
    const char*                 directories[1];
    char                        real[600];
    char                        target[600];
    char                        link_path[600];
    bool                        linked = false;
    bool                        result = true;

    d_test_suite_test(_suite, "files_links");
    d_test_suite_describe(_suite, "links to a module or signature refused");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))         &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0)         &&
                              (mkdir(d_tests_dynload_path(&env, "real", NULL,
                                                          real,
                                                          sizeof(real)),
                                     0700) == 0)                       &&
                              (d_tests_dynload_place(&env, "fixture",
                                                     "real/fixture"))  &&
                              (d_tests_dynload_sign(&env, "real/fixture",
                                                    "fixture", NULL, NULL,
                                                    NULL)),
                              "a module signed in real/") && result;

    // the module a link, its signature a copy
    linked = (symlink(d_tests_dynload_path(&env, "real/fixture",
                                           D_ENV_DYNLOAD_SUFFIX, target,
                                           sizeof(target)),
                      d_tests_dynload_path(&env, "fixture",
                                           D_ENV_DYNLOAD_SUFFIX, link_path,
                                           sizeof(link_path))) == 0);
    (void)d_tests_dynload_place(&env, "fixture", "copy");
    (void)d_tests_dynload_sign(&env, "copy", "fixture", NULL, NULL, NULL);
    (void)rename(d_tests_dynload_path(&env, "copy",
                                      D_ENV_DYNLOAD_SUFFIX
                                      D_ENV_DYNLOAD_SIGNATURE_SUFFIX,
                                      target, sizeof(target)),
                 d_tests_dynload_path(&env, "fixture",
                                      D_ENV_DYNLOAD_SUFFIX
                                      D_ENV_DYNLOAD_SIGNATURE_SUFFIX,
                                      link_path, sizeof(link_path)));

    result = D_TEST_CHECK_MSG(_suite, "module_link",
                              linked &&
                              d_tests_dynload_try(_suite, &loader, "fixture",
                                                  D_DYNLOAD_STATUS_INSECURE),
                              "a module that is a link is refused")     &&
             result;

    // the module a copy, its signature a link
    (void)unlink(d_tests_dynload_path(&env, "fixture", D_ENV_DYNLOAD_SUFFIX,
                                      link_path, sizeof(link_path)));
    (void)rename(d_tests_dynload_path(&env, "copy", D_ENV_DYNLOAD_SUFFIX,
                                      target, sizeof(target)),
                 link_path);
    (void)unlink(d_tests_dynload_path(&env, "fixture",
                                      D_ENV_DYNLOAD_SUFFIX
                                      D_ENV_DYNLOAD_SIGNATURE_SUFFIX,
                                      link_path, sizeof(link_path)));
    linked = (symlink(d_tests_dynload_path(&env, "real/fixture",
                                           D_ENV_DYNLOAD_SUFFIX
                                           D_ENV_DYNLOAD_SIGNATURE_SUFFIX,
                                           target, sizeof(target)),
                      link_path) == 0);

    result = D_TEST_CHECK_MSG(_suite, "signature_link",
                              linked &&
                              d_tests_dynload_try(_suite, &loader, "fixture",
                                                  D_DYNLOAD_STATUS_INSECURE),
                              "a signature that is a link is refused")  &&
             result;

    (void)d_dynload_fini(&loader);

    // a directory reached through a link
    linked = (symlink(real, d_tests_dynload_path(&env, "linked", NULL,
                                                 link_path,
                                                 sizeof(link_path))) == 0);
    directories[0] = link_path;
    d_dynload_options_init(&options);
    options.keys            = env.keys;
    options.key_count       = 1u;
    options.directories     = directories;
    options.directory_count = 1u;
    options.host            = &env.host;
    (void)d_dynload_init(&loader, &options, room, 2);

    result = D_TEST_CHECK_MSG(_suite, "directory_link",
                              linked &&
                              d_tests_dynload_try(_suite, &loader, "fixture",
                                                  D_DYNLOAD_STATUS_OK),
                              "a linked directory is followed") && result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_files_special
  Tests the following:
  - a FIFO in the module's place is INSECURE, and does not hold the loader
    waiting for a writer
  - a FIFO in the signature's place likewise
  - a directory in the module's place is INSECURE
*/
bool
d_tests_dynload_files_special(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    char                        path[600];
    bool                        result = true;

    d_test_suite_test(_suite, "files_special");
    d_test_suite_describe(_suite, "FIFOs and directories refused");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0)  &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL)),
                              "a module signed") && result;

    (void)d_tests_dynload_path(&env, "fixture", D_ENV_DYNLOAD_SUFFIX, path,
                               sizeof(path));
    (void)unlink(path);
    result = D_TEST_CHECK_MSG(_suite, "module_fifo",
                              (mkfifo(path, 0600) == 0) &&
                              (d_tests_dynload_try(_suite, &loader,
                                                   "fixture",
                                                   D_DYNLOAD_STATUS_INSECURE)),
                              "a FIFO module is refused at once") && result;

    (void)unlink(path);
    result = D_TEST_CHECK_MSG(_suite, "module_directory",
                              (mkdir(path, 0700) == 0) &&
                              (d_tests_dynload_try(_suite, &loader,
                                                   "fixture",
                                                   D_DYNLOAD_STATUS_INSECURE)),
                              "a directory module is refused") && result;

    (void)rmdir(path);
    (void)d_tests_dynload_ready(&env, "fixture", "fixture", NULL);
    (void)d_tests_dynload_path(&env, "fixture",
                               D_ENV_DYNLOAD_SUFFIX
                               D_ENV_DYNLOAD_SIGNATURE_SUFFIX,
                               path, sizeof(path));
    (void)unlink(path);
    result = D_TEST_CHECK_MSG(_suite, "signature_fifo",
                              (mkfifo(path, 0600) == 0) &&
                              (d_tests_dynload_try(_suite, &loader,
                                                   "fixture",
                                                   D_DYNLOAD_STATUS_INSECURE)),
                              "a FIFO signature is refused at once") &&
             result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_files_permissions
  Tests the following, where the method decides the answer:
  - a module others may write: INSECURE under the path method, whose
    system loader opens the path again; loaded under the memory method,
    whose system loader is given the sealed bytes that were read
  - a directory others may write above it: the same
  - a module owned by another user (only when run as root, who can make
    one): the same
*/
bool
d_tests_dynload_files_permissions(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader   = { 0 };
    struct dj_dynload_slot      room[2];
    char                        path[600];
    const bool                  memory   = (d_tests_dynload_method() ==
                                            D_TESTS_DYNLOAD_METHOD_MEMORY);
    const int                   expected = memory
                                               ? D_DYNLOAD_STATUS_OK
                                               : D_DYNLOAD_STATUS_INSECURE;
    bool                        result   = true;

    d_test_suite_test(_suite, "files_permissions");
    d_test_suite_describe(_suite, "writable or foreign files, by method");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0)  &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL)),
                              "a module signed") && result;

    (void)d_test_suite_note(_suite, "method: %s",
                            memory ? "memory" : "path");
    (void)d_tests_dynload_path(&env, "fixture", D_ENV_DYNLOAD_SUFFIX, path,
                               sizeof(path));

    result = D_TEST_CHECK_MSG(_suite, "safe",
                              d_tests_dynload_try(_suite, &loader, "fixture",
                                                  D_DYNLOAD_STATUS_OK),
                              "a safely kept module loads") && result;
    result = D_TEST_CHECK_MSG(_suite, "writable_file",
                              (chmod(path, 0666) == 0) &&
                              (d_tests_dynload_try(_suite, &loader,
                                                   "fixture", expected)),
                              "a module others may write") && result;
    (void)chmod(path, 0600);
    result = D_TEST_CHECK_MSG(_suite, "writable_directory",
                              (chmod(env.dir, 0777) == 0) &&
                              (d_tests_dynload_try(_suite, &loader,
                                                   "fixture", expected)),
                              "a directory others may write") && result;
    (void)chmod(env.dir, 0700);

    if (geteuid() == 0)
    {
        result = D_TEST_CHECK_MSG(_suite, "foreign_owner",
                                  (chown(path, 4321, 4321) == 0) &&
                                  (d_tests_dynload_try(_suite, &loader,
                                                       "fixture", expected)),
                                  "a module another user owns") && result;
        result = D_TEST_CHECK_MSG(_suite, "owner_restored",
                                  chown(path, 0, 0) == 0,
                                  "the module is root's again") && result;
    }
    else
    {
        (void)d_test_suite_note(_suite, "not root: no file of another "
                                "owner can be made; that check is left out");
    }

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_files_staging
  Tests the following:
  - under the memory method, the module is mapped from the sealed memory
    file and its file on disk is not mapped at all; the file may then be
    changed or removed without touching the module loaded
  - under the path method, it is mapped from its resolved path
*/
bool
d_tests_dynload_files_staging(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env         env;
    struct dj_dynload                   loader = { 0 };
    struct dj_dynload_slot              room[2];
    struct dj_dynload_ref               ref    = { 0 };
    const struct dj_tests_fixture_math* math;
    char                                path[600];
    char                                needle[600];
    const int                           memfd_before =
        d_tests_dynload_mapped("memfd:djinterp-module");
    bool                                result = true;

    d_test_suite_test(_suite, "files_staging");
    d_test_suite_describe(_suite, "the bytes read are the bytes loaded");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))          &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0)          &&
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_load(_suite, &loader,
                                                    "fixture", NULL, 0,
                                                    &ref) == 0),
                              "a module loaded") && result;

    (void)d_tests_dynload_path(&env, "fixture", D_ENV_DYNLOAD_SUFFIX, path,
                               sizeof(path));
    (void)snprintf(needle, sizeof(needle), "%s", path);

    if (d_tests_dynload_method() == D_TESTS_DYNLOAD_METHOD_MEMORY)
    {
        result = D_TEST_CHECK_MSG(_suite, "from_memory",
                                  (d_tests_dynload_mapped(
                                       "memfd:djinterp-module") >
                                   memfd_before) &&
                                  (d_tests_dynload_mapped(needle) == 0),
                                  "mapped from the memory file, not the "
                                  "disk") && result;

        // the file on disk changed, then removed
        (void)d_tests_dynload_poke(&env, "fixture" D_ENV_DYNLOAD_SUFFIX,
                                   64u, 0xFFu);
        (void)unlink(path);
        math = (const struct dj_tests_fixture_math*)
                   d_dynload_interface(&ref, "fixture.math", 1u,
                                       sizeof(*math));
        result = D_TEST_CHECK_MSG(_suite, "disk_irrelevant",
                                  (math) &&
                                  (math->add(20, 22) == 42),
                                  "the disk file no longer matters") &&
                 result;
    }
    else
    {
        result = D_TEST_CHECK_MSG(_suite, "from_path",
                                  d_tests_dynload_mapped(needle) > 0,
                                  "mapped from its resolved path") && result;
    }

    (void)d_dynload_release(&ref);
    result = D_TEST_CHECK_MSG(_suite, "unloaded",
                              (d_dynload_unload(&loader, "fixture") == 0)  &&
                              (d_tests_dynload_mapped(needle) == 0)        &&
                              (d_tests_dynload_mapped(
                                   "memfd:djinterp-module") == memfd_before),
                              "unloaded, nothing of it stays mapped") &&
             result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_files_all
  Section IV's aggregation.
*/
bool
d_tests_dynload_files_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "files");

    result = true;

    result = d_tests_dynload_files_links(_suite)       && result;
    result = d_tests_dynload_files_special(_suite)     && result;
    result = d_tests_dynload_files_permissions(_suite) && result;
    result = d_tests_dynload_files_staging(_suite)     && result;

    return result;
}


#endif  // !defined(_WIN32)

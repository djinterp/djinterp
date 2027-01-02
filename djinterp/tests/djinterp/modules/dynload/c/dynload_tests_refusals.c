/*******************************************************************************
* djinterp [dynload]                                    dynload_tests_refusals.c
*
*   Every refusal a load can give, each from a module or signature wrong in
* one way, and each leaving nothing behind: no module counted, no init run
* (but where init itself refused), nothing more mapped.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/dynload_tests_refusals.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.26
*******************************************************************************/

// POSIX only: the build makes this suite off Windows alone
#if !defined(_WIN32)

// std
#include <stdio.h>   // rename, snprintf
#include <string.h>  // memset, strlen, strstr
// posix
#include <sys/stat.h>  // mkdir
// djinterp
#include "./dynload_tests.h"  // the suite


// dj_tests_dynload_case
//   type: a module made wrong in one way, and the refusal it must give.
struct dj_tests_dynload_case
{
    const char* what;      // the check's name
    const char* variant;   // the fixture's variant
    const char* as;        // the module's name
    int         expected;  // the refusal
    unsigned    inits;     // init lines it must log
};

/**
 * @brief Loads a module that must be refused, and checks that the refusal
 *        is the one expected and that nothing was left behind.
 *
 * @param[in]     _suite     the suite.
 * @param[in,out] _env       the environment.
 * @param[in,out] _loader    the loader.
 * @param[in]     _name      the module's name.
 * @param[in]     _expected  the refusal.
 * @param[in]     _inits     init lines the attempt must log.
 * @return true when all held.
 */
static bool
d_tests_dynload_refused(
    struct dj_test_suite*        _suite,
    struct dj_tests_dynload_env* _env,
    struct dj_dynload*           _loader,
    const char*                  _name,
    int                          _expected,
    unsigned                     _inits
)
{
    struct dj_dynload_ref ref;
    char                  needle[600];
    const unsigned        inits  = _env->inits;
    const int             before =
        d_tests_dynload_mapped(d_tests_dynload_needle(_env, needle,
                                                      sizeof(needle)));

    memset(&ref, 0x5A, sizeof(ref));

    const int status = d_tests_dynload_load(_suite, _loader, _name, NULL,
                                            _expected, &ref);

    return (status == _expected)             &&
           (ref.loader == NULL)              &&
           (d_dynload_count(_loader) == 0u)  &&
           (_env->inits == inits + _inits)   &&
           (_env->finis == 0u)               &&
           (d_tests_dynload_mapped(needle) == before);
}

/*
d_tests_dynload_refuse_lookup
  Tests the following:
  - a name that is not a module's (empty, a capital, a slash, "..", a
    leading digit, 65 letters, NULL) is INVALID, before any file is looked
    at
  - a module no directory holds is NOT_FOUND; one without its signature is
    NO_SIGNATURE
  - the first directory holding the module decides: a refused module there
    is not passed over for a good one in the next
  - a request may name the file itself
*/
bool
d_tests_dynload_refuse_lookup(
    struct dj_test_suite* _suite
)
{
    static const char* const BAD[] =
    {
        "", "Fixture", "fix/ture", "..", "../fixture", "1fixture",
        "fix ture", "fixture.so",
        "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklm"
    };
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    struct dj_dynload_ref       ref    = { 0 };
    struct dj_dynload_options   options;
    struct dj_dynload_request   request;
    const char*                 directories[2];
    char                        first[600];
    char                        second[600];
    char                        from[600];
    char                        to[600];
    bool                        names  = true;
    bool                        result = true;
    size_t                      i;

    d_test_suite_test(_suite, "refuse_lookup");
    d_test_suite_describe(_suite, "names, missing files, the first found");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env)) &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0),
                              "a loader made") && result;

    for (i = 0; i < sizeof(BAD) / sizeof(BAD[0]); ++i)
    {
        names = d_tests_dynload_refused(_suite, &env, &loader, BAD[i],
                                        D_DYNLOAD_STATUS_INVALID, 0) &&
                names;
    }

    result = D_TEST_CHECK_MSG(_suite, "names",
                              names &&
                              (d_dynload_load(&loader, NULL, NULL, &ref) ==
                               D_DYNLOAD_STATUS_INVALID),
                              "a name not a module's is INVALID") && result;
    result = D_TEST_CHECK_MSG(_suite, "not_found",
                              d_tests_dynload_refused(
                                  _suite, &env, &loader, "absent",
                                  D_DYNLOAD_STATUS_NOT_FOUND, 0),
                              "no file is NOT_FOUND") && result;
    result = D_TEST_CHECK_MSG(_suite, "no_signature",
                              (d_tests_dynload_place(&env, "fixture",
                                                     "fixture")) &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_NO_SIGNATURE, 0)),
                              "no signature is NO_SIGNATURE") && result;

    (void)d_dynload_fini(&loader);

    // a good module in the second directory, a refused one in the first
    (void)d_tests_dynload_path(&env, "first", NULL, first, sizeof(first));
    (void)d_tests_dynload_path(&env, "second", NULL, second, sizeof(second));
    (void)mkdir(first, 0700);
    (void)mkdir(second, 0700);
    (void)d_tests_dynload_ready(&env, "fixture", "fixture", NULL);
    (void)rename(d_tests_dynload_path(&env, "fixture", D_ENV_DYNLOAD_SUFFIX,
                                      from, sizeof(from)),
                 d_tests_dynload_path(&env, "second/fixture",
                                      D_ENV_DYNLOAD_SUFFIX, to, sizeof(to)));
    (void)rename(d_tests_dynload_path(&env, "fixture",
                                      D_ENV_DYNLOAD_SUFFIX
                                      D_ENV_DYNLOAD_SIGNATURE_SUFFIX,
                                      from, sizeof(from)),
                 d_tests_dynload_path(&env, "second/fixture",
                                      D_ENV_DYNLOAD_SUFFIX
                                      D_ENV_DYNLOAD_SIGNATURE_SUFFIX,
                                      to, sizeof(to)));
    (void)d_tests_dynload_place(&env, "fixture", "first/fixture");
    (void)d_tests_dynload_sign(&env, "first/fixture", "fixture", NULL, NULL,
                               env.other_seed);

    directories[0] = first;
    directories[1] = second;
    d_dynload_options_init(&options);
    options.keys            = env.keys;
    options.key_count       = 1u;
    options.directories     = directories;
    options.directory_count = 2u;
    options.host            = &env.host;
    (void)d_dynload_init(&loader, &options, room, 2);

    result = D_TEST_CHECK_MSG(_suite, "first_decides",
                              d_tests_dynload_refused(
                                  _suite, &env, &loader, "fixture",
                                  D_DYNLOAD_STATUS_UNTRUSTED, 0),
                              "a refused module is not passed over") &&
             result;

    // the file named directly
    memset(&request, 0, sizeof(request));
    request.size = (uint32_t)sizeof(request);
    request.path = d_tests_dynload_path(&env, "second/fixture",
                                        D_ENV_DYNLOAD_SUFFIX, to, sizeof(to));
    result = D_TEST_CHECK_MSG(_suite, "path",
                              (d_dynload_load(&loader, "fixture", &request,
                                              &ref) == 0)     &&
                              (d_dynload_release(&ref) == 0)  &&
                              (d_dynload_unload(&loader, "fixture") == 0),
                              "a request may name the file") && result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_refuse_signature
  Tests the following, each with the module's bytes right:
  - a signature with a byte after its end, or empty, is MALFORMED
  - one whose signature line is changed by one digit is BAD_SIGNATURE
  - one by a key the program does not trust is UNTRUSTED
  - one for another module's name is NAME
  - one for another platform is PLATFORM
  - one larger than D_CFG_DYNLOAD_SIGNATURE_MAX is TOO_LARGE
*/
bool
d_tests_dynload_refuse_signature(
    struct dj_test_suite* _suite
)
{
    static const char NOTHING[1] = { 0 };
    static char       huge[D_CFG_DYNLOAD_SIGNATURE_MAX + 1u];
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader     = { 0 };
    struct dj_dynload_slot      room[2];
    const char*                 sig_file   = "fixture" D_ENV_DYNLOAD_SUFFIX
                                             D_ENV_DYNLOAD_SIGNATURE_SUFFIX;
    char                        path[600];
    char                        text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    FILE*                       file;
    size_t                      length     = 0;
    bool                        result     = true;

    d_test_suite_test(_suite, "refuse_signature");
    d_test_suite_describe(_suite, "signatures wrong in one way each");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env))    &&
                              (d_tests_dynload_place(&env, "fixture",
                                                     "fixture"))  &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0),
                              "a module placed, a loader made") && result;

    (void)d_tests_dynload_sign(&env, "fixture", NULL, NULL, NULL, NULL);
    result = D_TEST_CHECK_MSG(_suite, "trailing",
                              (d_tests_dynload_poke(&env, sig_file, 100000u,
                                                    (unsigned char)'\n')) &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_MALFORMED, 0)),
                              "a byte after the end is MALFORMED") && result;
    result = D_TEST_CHECK_MSG(_suite, "empty",
                              (d_tests_dynload_write(&env, sig_file, NOTHING,
                                                     0)) &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_MALFORMED, 0)),
                              "an empty signature is MALFORMED") && result;

    // one digit of the signature line, '0' and '1' swapped or the like
    (void)d_tests_dynload_sign(&env, "fixture", NULL, NULL, NULL, NULL);
    file = fopen(d_tests_dynload_path(&env, sig_file, NULL, path,
                                      sizeof(path)), "rb");
    if (file)
    {
        length = fread(text, 1, sizeof(text), file);
        (void)fclose(file);
    }

    {
        char* digit = strstr(text, "signature: ");

        digit    = digit ? digit + 20 : text;
        *digit   = (char)((*digit == '0') ? '1' : '0');
    }

    result = D_TEST_CHECK_MSG(_suite, "bad_signature",
                              (length > 0)                     &&
                              (d_tests_dynload_write(&env, sig_file, text,
                                                     length))  &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_BAD_SIGNATURE, 0)),
                              "a changed signature does not verify")      &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "untrusted",
                              (d_tests_dynload_sign(&env, "fixture", NULL,
                                                    NULL, NULL,
                                                    env.other_seed)) &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_UNTRUSTED, 0)),
                              "another key is UNTRUSTED") && result;
    result = D_TEST_CHECK_MSG(_suite, "name",
                              (d_tests_dynload_sign(&env, "fixture", "alpha",
                                                    NULL, NULL, NULL)) &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_NAME, 0)),
                              "another name is NAME") && result;
    result = D_TEST_CHECK_MSG(_suite, "platform",
                              (d_tests_dynload_sign(&env, "fixture", NULL,
                                                    NULL, "plan9-sparc",
                                                    NULL)) &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_PLATFORM, 0)),
                              "another platform is PLATFORM") && result;

    memset(huge, 'a', sizeof(huge));
    result = D_TEST_CHECK_MSG(_suite, "too_large",
                              (d_tests_dynload_write(&env, sig_file, huge,
                                                     sizeof(huge))) &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_TOO_LARGE, 0)),
                              "a signature past its limit is TOO_LARGE")  &&
             result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_refuse_bytes
  Tests the following, each with a right signature:
  - one byte of the module changed after signing is DIGEST
  - a byte added after signing is DIGEST
  - another module's bytes under this one's signature is DIGEST
  - bytes the system's loader cannot load, signed, are LOAD
*/
bool
d_tests_dynload_refuse_bytes(
    struct dj_test_suite* _suite
)
{
    static const char JUNK[] = "this is not a shared library\n";
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    const char*                 module = "fixture" D_ENV_DYNLOAD_SUFFIX;
    bool                        result = true;

    d_test_suite_test(_suite, "refuse_bytes");
    d_test_suite_describe(_suite, "bytes that are not the ones signed");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env)) &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0),
                              "a loader made") && result;
    result = D_TEST_CHECK_MSG(_suite, "changed",
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_poke(&env, module, 4000u,
                                                    0x01u))             &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_DIGEST, 0)),
                              "a changed byte is DIGEST") && result;
    result = D_TEST_CHECK_MSG(_suite, "grown",
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_poke(&env, module, 100000000u,
                                                    0x00u))             &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_DIGEST, 0)),
                              "an added byte is DIGEST") && result;
    result = D_TEST_CHECK_MSG(_suite, "swapped",
                              (d_tests_dynload_ready(&env, "fixture",
                                                     "fixture", NULL))  &&
                              (d_tests_dynload_place(&env, "fixture_old",
                                                     "fixture"))        &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "fixture",
                                   D_DYNLOAD_STATUS_DIGEST, 0)),
                              "another module's bytes are DIGEST") && result;
    result = D_TEST_CHECK_MSG(_suite, "not_a_library",
                              (d_tests_dynload_write(&env,
                                                     "junk"
                                                     D_ENV_DYNLOAD_SUFFIX,
                                                     JUNK,
                                                     sizeof(JUNK) - 1u))  &&
                              (d_tests_dynload_sign(&env, "junk", NULL, NULL,
                                                    NULL, NULL))          &&
                              (d_tests_dynload_refused(
                                   _suite, &env, &loader, "junk",
                                   D_DYNLOAD_STATUS_LOAD, 0)),
                              "signed bytes that are no library are LOAD") &&
             result;

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_refuse_records
  Tests the following, each a rightly signed module whose record is wrong
in one way, and each unloaded again:
  - no entry function, or an entry giving no record: NO_ENTRY
  - another ABI, or an interface listed twice: RECORD
  - another layout fingerprint: LAYOUT
  - a record naming another module: NAME
  - a record giving another version than the signed one: VERSION
  - an init that refuses: INIT, its init run once, its fini never
*/
bool
d_tests_dynload_refuse_records(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_dynload_case CASES[] =
    {
        { "no_entry",      "noentry",      "noentry",
          D_DYNLOAD_STATUS_NO_ENTRY, 0u },
        { "no_record",     "norecord",     "norecord",
          D_DYNLOAD_STATUS_NO_ENTRY, 0u },
        { "abi",           "badabi",       "badabi",
          D_DYNLOAD_STATUS_RECORD,   0u },
        { "duplicate",     "duplicate",    "duplicate",
          D_DYNLOAD_STATUS_RECORD,   0u },
        { "layout",        "badlayout",    "badlayout",
          D_DYNLOAD_STATUS_LAYOUT,   0u },
        { "record_name",   "wrongname",    "wrongname",
          D_DYNLOAD_STATUS_NAME,     0u },
        { "record_version", "wrongversion", "wrongversion",
          D_DYNLOAD_STATUS_VERSION,  0u },
        { "init",          "initfails",    "initfails",
          D_DYNLOAD_STATUS_INIT,     1u }
    };
    struct dj_tests_dynload_env env;
    struct dj_dynload           loader = { 0 };
    struct dj_dynload_slot      room[2];
    bool                        result = true;
    size_t                      i;

    d_test_suite_test(_suite, "refuse_records");
    d_test_suite_describe(_suite, "records wrong in one way each");

    result = D_TEST_CHECK_MSG(_suite, "setup",
                              (d_tests_dynload_env_open(&env)) &&
                              (d_tests_dynload_loader(&env, &loader, room, 2,
                                                      0) == 0),
                              "a loader made") && result;

    for (i = 0; i < sizeof(CASES) / sizeof(CASES[0]); ++i)
    {
        result = D_TEST_CHECK_MSG(_suite, CASES[i].what,
                                  (d_tests_dynload_ready(&env,
                                                         CASES[i].variant,
                                                         CASES[i].as,
                                                         NULL)) &&
                                  (d_tests_dynload_refused(_suite, &env,
                                                           &loader,
                                                           CASES[i].as,
                                                           CASES[i].expected,
                                                           CASES[i].inits)),
                                  "refused as it must be, nothing left") &&
                 result;
    }

    (void)d_dynload_fini(&loader);
    d_tests_dynload_env_close(&env);

    return result;
}

/*
d_tests_dynload_refuse_all
  Section III's aggregation.
*/
bool
d_tests_dynload_refuse_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "refusals");

    result = true;

    result = d_tests_dynload_refuse_lookup(_suite)    && result;
    result = d_tests_dynload_refuse_signature(_suite) && result;
    result = d_tests_dynload_refuse_bytes(_suite)     && result;
    result = d_tests_dynload_refuse_records(_suite)   && result;

    return result;
}


#endif  // !defined(_WIN32)

/*******************************************************************************
* djinterp [tools]                                              test_dsettings.c
*
* Exercises `dsettings.h`: the settings registry's promises.  Registration
* refuses a name or alias that is already taken; aliases resolve; values
* validate; a value yields only to a source of equal or higher standing, so
* application order cannot matter.
*
*
* requires:  C11
* path:      /tests/djinterp/tools/dawk/test_dsettings.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dsettings.h"  // corresponding header
// std
#include <stdio.h>   // printf
#include <string.h>  // strcmp, strstr


static int dj_internal_checks = 0;
static int dj_internal_failed = 0;

/**
 * @brief Counts one check, and names it when it fails.
 *
 * @param[in] _condition  whether the check held.
 * @param[in] _what       what it checked, printed when it did not hold.
 *
 * A failed check is named, so a green run says what it checked.
 */
static
void
d_tests_check(
    bool        _condition,
    const char* _what
)
{
    dj_internal_checks++;

    // a failed check is named
    if (!_condition)
    {
        dj_internal_failed++;
        printf("  FAIL  %s\n",
               _what);
    }

    return;
}

/*
d_tests_settings_register
  Registers the settings the other tests use.
  Tests the following:
  - a registration of new names is taken
  - a name already taken is refused
  - an alias already taken is refused
  - a default that fails its own definition is refused
  - a refused registration adds nothing
*/
static
void
d_tests_settings_register(
    struct dj_settings* _settings
)
{
    static const char* const modes[]   = { "first", "all", NULL };
    static const char* const unbuilt[] = { "layers", NULL };

    static const struct dj_setting_def defs[] =
    {
        { "fix", D_SETTING_BOOL, "false", NULL, NULL, 0, 0, NULL, "" },
        { "cascade.resolve", D_SETTING_ENUM, "first", modes, unbuilt, 0, 0,
          "resolve", "" },
        { "report.refusals", D_SETTING_INT, "8", NULL, NULL, 0, 100, NULL,
          "" }
    };
    static const struct dj_setting_def dup[] =
    {
        { "fix", D_SETTING_BOOL, "true", NULL, NULL, 0, 0, NULL, "" }
    };
    static const struct dj_setting_def clash[] =
    {
        { "x", D_SETTING_BOOL, "true", NULL, NULL, 0, 0, "resolve", "" }
    };
    static const struct dj_setting_def bad[] =
    {
        { "y", D_SETTING_INT, "999", NULL, NULL, 0, 10, NULL, "" }
    };

    d_tests_check(d_settings_register(_settings,
                                      defs,
                                      3),
                  "registers");
    d_tests_check(!d_settings_register(_settings,
                                       dup,
                                       1),
                  "a taken name is refused");
    d_tests_check(!d_settings_register(_settings,
                                       clash,
                                       1),
                  "a taken alias is refused");
    d_tests_check(!d_settings_register(_settings,
                                       bad,
                                       1),
                  "a default that fails its own definition is refused");
    d_tests_check(d_settings_count(_settings) == 3,
                  "refused registrations add nothing");

    return;
}

/*
d_tests_settings_aliases
  An alias stands for the setting it names.
  Tests the following:
  - an alias reads the real setting
  - an alias writes the real setting
*/
static
void
d_tests_settings_aliases(
    struct dj_settings* _settings
)
{
    char error[256] = {0};

    d_tests_check(d_settings_is(_settings,
                                "resolve",
                                "first"),
                  "alias reads the real setting");
    d_tests_check(d_settings_set(_settings,
                                 "resolve",
                                 "all",
                                 D_SETTING_SHEET,
                                 error,
                                 sizeof(error)),
                  "alias writes");
    d_tests_check(d_settings_is(_settings,
                                "cascade.resolve",
                                "all"),
                  "...the real setting");

    return;
}

/*
d_tests_settings_precedence
  A value yields only to a source of equal or higher standing: applied high
  first, then low, the low must not win.
  Tests the following:
  - a set from a lower source is accepted, but does not override
  - the source stays with the winner
  - a source of equal standing overrides
*/
static
void
d_tests_settings_precedence(
    struct dj_settings* _settings
)
{
    char error[256] = {0};

    d_tests_check(d_settings_set(_settings,
                                 "fix",
                                 "true",
                                 D_SETTING_COMMAND_LINE,
                                 error,
                                 sizeof(error)),
                  "cli set");
    d_tests_check(d_settings_set(_settings,
                                 "fix",
                                 "false",
                                 D_SETTING_SHEET,
                                 error,
                                 sizeof(error)),
                  "a lower source is accepted...");
    d_tests_check(d_settings_bool(_settings,
                                  "fix"),
                  "...but does not override a higher one");
    d_tests_check(d_settings_source(_settings,
                                    "fix") == D_SETTING_COMMAND_LINE,
                  "source stays with the winner");
    d_tests_check(d_settings_set(_settings,
                                 "report.refusals",
                                 "3",
                                 D_SETTING_ENVIRONMENT,
                                 error,
                                 sizeof(error)),
                  "env set");
    d_tests_check(d_settings_set(_settings,
                                 "report.refusals",
                                 "5",
                                 D_SETTING_ENVIRONMENT,
                                 error,
                                 sizeof(error)),
                  "equal standing");
    d_tests_check(d_settings_int(_settings,
                                 "report.refusals") == 5,
                  "equal standing overrides");

    return;
}

/*
d_tests_settings_refusals
  A value that fails its setting's definition is refused, and says why.
  Tests the following:
  - a flag that is no spelling of true or false
  - an integer out of range
  - a choice not yet built, refused as such
  - an unknown name, refused with the nearest one
  - a refused set changes nothing
*/
static
void
d_tests_settings_refusals(
    struct dj_settings* _settings
)
{
    char error[256] = {0};

    d_tests_check(!d_settings_set(_settings,
                                  "fix",
                                  "maybe",
                                  D_SETTING_COMMAND_LINE,
                                  error,
                                  sizeof(error)),
                  "bad flag refused");
    d_tests_check(!d_settings_set(_settings,
                                  "report.refusals",
                                  "101",
                                  D_SETTING_COMMAND_LINE,
                                  error,
                                  sizeof(error)),
                  "range enforced");
    d_tests_check(!d_settings_set(_settings,
                                  "cascade.resolve",
                                  "layers",
                                  D_SETTING_COMMAND_LINE,
                                  error,
                                  sizeof(error)),
                  "unbuilt refused");
    d_tests_check(strstr(error,
                         "not yet built") != NULL,
                  "...and says so");
    d_tests_check(!d_settings_set(_settings,
                                  "cascade.reslove",
                                  "all",
                                  D_SETTING_COMMAND_LINE,
                                  error,
                                  sizeof(error)),
                  "unknown refused");
    d_tests_check(strstr(error,
                         "did you mean 'cascade.resolve'") != NULL,
                  "...with the nearest name");
    d_tests_check(d_settings_int(_settings,
                                 "report.refusals") == 5,
                  "a refused set changes nothing");

    return;
}

/*
d_tests_settings_forms
  Values in the forms a command line writes them.
  Tests the following:
  - another spelling of false is taken, and stored in canonical form
  - a list of name=value pairs applies, each value landing
  - a list item without = is refused
*/
static
void
d_tests_settings_forms(
    struct dj_settings* _settings
)
{
    char error[256] = {0};

    d_tests_check(d_settings_set(_settings,
                                 "fix",
                                 "off",
                                 D_SETTING_COMMAND_LINE,
                                 error,
                                 sizeof(error)),
                  "spellings of false");
    d_tests_check(strcmp(d_settings_text(_settings,
                                         "fix"),
                         "false") == 0,
                  "stored in canonical form");
    d_tests_check(d_settings_apply(_settings,
                                   "fix=on, report.refusals=2",
                                   D_SETTING_COMMAND_LINE,
                                   error,
                                   sizeof(error)),
                  "list applies");
    d_tests_check( ( (d_settings_bool(_settings,
                                      "fix"))                 &&
                     (d_settings_int(_settings,
                                     "report.refusals") == 2) ),
                   "list values land");
    d_tests_check(!d_settings_apply(_settings,
                                    "fix",
                                    D_SETTING_COMMAND_LINE,
                                    error,
                                    sizeof(error)),
                  "list without = refused");

    return;
}

/*
d_tests_settings_options
  The shared command-line parser, one argument at a time.
  Tests the following:
  - --name sets a flag true, and --no-name false
  - --set consumes its argument
  - --alias=value sets the real setting
  - a positional, --settings and a lone `--` are left to the caller
  - an unknown setting is an error
*/
static
void
d_tests_settings_options(
    struct dj_settings* _settings
)
{
    char* argv[]     =
    {
        "prog", "--fix", "--no-fix", "--set", "report.refusals=7",
        "--resolve=first", "positional", "--settings", "--", "--bogus=1",
        NULL
    };
    char  error[256] = {0};
    int   at         = 1;

    d_tests_check( ( (d_settings_take_option(_settings,
                                             10,
                                             argv,
                                             &at,
                                             error,
                                             sizeof(error)) == 1) &&
                     (d_settings_bool(_settings,
                                      "fix")) ),
                   "--name sets a flag true");
    at = 2;
    d_tests_check( ( (d_settings_take_option(_settings,
                                             10,
                                             argv,
                                             &at,
                                             error,
                                             sizeof(error)) == 1) &&
                     (!d_settings_bool(_settings,
                                       "fix")) ),
                   "--no-name sets it false");
    at = 3;
    d_tests_check( ( (d_settings_take_option(_settings,
                                             10,
                                             argv,
                                             &at,
                                             error,
                                             sizeof(error)) == 1)  &&
                     (at == 4)                                     &&
                     (d_settings_int(_settings,
                                     "report.refusals") == 7) ),
                   "--set consumes its argument");
    at = 5;
    d_tests_check( ( (d_settings_take_option(_settings,
                                             10,
                                             argv,
                                             &at,
                                             error,
                                             sizeof(error)) == 1) &&
                     (d_settings_is(_settings,
                                    "cascade.resolve",
                                    "first")) ),
                   "--alias=value");
    at = 6;
    d_tests_check(d_settings_take_option(_settings,
                                         10,
                                         argv,
                                         &at,
                                         error,
                                         sizeof(error)) == 0,
                  "a positional is not taken");
    at = 7;
    d_tests_check(d_settings_take_option(_settings,
                                         10,
                                         argv,
                                         &at,
                                         error,
                                         sizeof(error)) == 0,
                  "--settings is left to the caller");
    at = 8;
    d_tests_check(d_settings_take_option(_settings,
                                         10,
                                         argv,
                                         &at,
                                         error,
                                         sizeof(error)) == 0,
                  "a lone -- is left to the caller");
    at = 9;
    d_tests_check(d_settings_take_option(_settings,
                                         10,
                                         argv,
                                         &at,
                                         error,
                                         sizeof(error)) == -1,
                  "an unknown setting is an error");

    return;
}

/*
main
  Runs the checks in order, on one registry: each test starts from the values
the one before it left.
*/
int
main(void)
{
    struct dj_settings* const settings = d_settings_new();

    d_tests_settings_register(settings);
    d_tests_settings_aliases(settings);
    d_tests_settings_precedence(settings);
    d_tests_settings_refusals(settings);
    d_tests_settings_forms(settings);
    d_tests_settings_options(settings);

    d_settings_free(settings);
    printf("%d checks, %d failed\n",
           dj_internal_checks,
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}

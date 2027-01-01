/*******************************************************************************
* djinterp [tools]                                            cli_plugin_tests.c
*
* The suite of the command-line kit's plugins, declared in
* cli_plugin_tests.h.
*   Finding is tested in a scratch directory of empty files named as modules
* are, by paths relative to it, so that what was searched is the same text
* everywhere. Loading and running take the probes from the modules'
* directory, by its path; a message that names a module's file is compared
* with that path in it. HOST is the program that runs them: `prog 1.2`, a
* plugin command for each probe, and `missing`, whose module was never
* built. KIT writes to the process's standard streams, which a case
* redirects to files for the run. What `--version --verbose` says is
* composed where it names a file - the runner's, a module's - or the kit's
* own build.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/cli/c/cli_plugin_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./cli_plugin_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // printf, snprintf, remove
#include <stdlib.h>   // free
#include <string.h>   // memset, strcmp, strlen, strncmp, strrchr, strstr
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"  // d_path_resolve
#include "../../../../../inc/djinterp/c/filesys/file_stat.h"  // d_file_is_regular
#include "../../../../../inc/djinterp/env/tools/cli/env_cli.h"  // D_ENV_CLI_*
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_common.h"  // buffers
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // the parser
#include "../../../../../inc/djinterp/tools/cli/c/cli_io.h"  // d_cli_free
#include "../../../../../inc/djinterp/tools/cli/c/cli_plugin.h"  // the plugin interface
#include "../../../../../inc/djinterp/tools/cli/c/cli_program.h"  // the program
#include "../../../modules/parse/c/cli/arg_parser/arg_tests_files.h"  // scratch directories
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // specs
#include "./cli_tests_support.h"  // checks, the environment, the streams
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_TESTS_CLI_PATH_MAX
//   constant: the longest path a case builds.
#define D_TESTS_CLI_PATH_MAX  1024

// D_TESTS_CLI_SEPARATOR
//   constant: what separates the directories of a list, as a string.
#if (D_ENV_CLI_PATH_LIST_SEPARATOR == ';')
    #define D_TESTS_CLI_SEPARATOR  ";"
#else
    #define D_TESTS_CLI_SEPARATOR  ":"
#endif

// D_TESTS_CLI_SLASH
//   constant: what the kit joins a directory and a name with, as a string:
// D_ENV_CLI_PATH_SEPARATOR.
#if (D_ENV_CLI_PATH_SEPARATOR == '\\')
    #define D_TESTS_CLI_SLASH  "\\"
#else
    #define D_TESTS_CLI_SLASH  "/"
#endif

// D_TESTS_CLI_MODULE
//   macro: a module's file name: `_name` and the platform's suffix. `_name`
// is a string literal the suffix's literal joins, so it is not parenthesized.
#define D_TESTS_CLI_MODULE(_name)  _name D_ENV_CLI_MODULE_SUFFIX

// dj_internal_tests_cli_modules
//   variable: the directory the probe modules are in, as the runner said.
static char dj_internal_tests_cli_modules[D_TESTS_CLI_PATH_MAX];

/*
d_tests_cli_plugin_modules
  The directory given, made absolute while the working directory is still
the one it was given from - the sections move into scratch directories,
and under Wine a path such as /tmp/x names the working directory's drive;
or the runner's own, its file's name cut off.
*/
void
d_tests_cli_plugin_modules(
    const char* _directory
)
{
    // the directory the runner was given
    if (_directory != NULL)
    {
        char* const whole = d_path_resolve(_directory,
                                           NULL,
                                           0u);

        (void)snprintf(dj_internal_tests_cli_modules,
                       sizeof(dj_internal_tests_cli_modules),
                       "%s",
                       (whole != NULL) ? whole : _directory);
        d_cli_free(whole);

        return;
    }

    char* executable = NULL;

    // the runner's own
    if (d_cli_executable_path(NULL,
                              &executable) == 0)
    {
        char* const slash = strrchr(executable,
                                    '/');
        char* const back  = strrchr(executable,
                                    '\\');
        char* const last  = ( (back != NULL) &&
                              ( (slash == NULL) ||
                                (back > slash) ) ) ? back : slash;

        // the runner's folder: its path up to the last separator
        if (last != NULL)
        {
            *last = '\0';
        }

        (void)snprintf(dj_internal_tests_cli_modules,
                       sizeof(dj_internal_tests_cli_modules),
                       "%s",
                       executable);
    }

    d_cli_free(executable);

    return;
}

/**
 * @brief The path of a probe module, as the kit joins it: the modules'
 *        directory, the separator, `prog-KIND` and the platform's suffix.
 *
 * @param[in]  _kind  the probe's kind: `probe`, `other`.
 * @param[out] _path  receives the path.
 * @param[in]  _size  the room in `_path`, at least 1.
 * @return `_path`; empty if the path does not fit in it.
 */
static
const char*
d_internal_cli_probe_path(
    const char* _kind,
    char*       _path,
    size_t      _size
)
{
    const int written = snprintf(_path,
                                 _size,
                                 "%s" D_TESTS_CLI_SLASH "prog-%s%s",
                                 dj_internal_tests_cli_modules,
                                 _kind,
                                 D_ENV_CLI_MODULE_SUFFIX);

    // a path the room cannot hold names no module: an empty one fails the
    // case that loads it, where a cut one could name another file
    if ( (written < 0) ||
         ((size_t)written >= _size) )
    {
        _path[0] = '\0';
    }

    return _path;
}

/**
 * @brief Whether a buffer holds the text given, whole.
 *
 * @param[in] _buffer  the buffer.
 * @param[in] _text    the text.
 * @return `true` if it does.
 */
static
bool
d_internal_cli_holds(
    const struct dj_arg_buffer* _buffer,
    const char*                 _text
)
{
    const size_t length = strlen(_text);

    return ( (_buffer->length == length) &&
             ( (length == 0u) ||
               (memcmp(_buffer->data,
                       _text,
                       length) == 0) ) );
}


//==============================================================================
// 1.  THE PROGRAM'S FILE
//==============================================================================

/*
d_tests_cli_plugin_executable
  The runner's file: there, a regular file, named by an absolute path; EINVAL
when there is nowhere to put it.
  Tests the following:
  - X01: the runner's own file, by an absolute path
  - X02: nowhere to put the path
*/
bool
d_tests_cli_plugin_executable(void)
{
    char*      path   = NULL;
    const int  status = d_cli_executable_path("ignored",
                                              &path);
    const bool whole  = ( (status == 0)   &&
                          (path != NULL)  &&
                          ( (path[0] == '/')      ||
                            ( (path[0] != '\0') &&
                              (path[1] == ':') )  ||
                            (path[0] == '\\') ) );
    bool       held   = D_TESTS_CLI_CHECK(( (whole) &&
                                            (d_file_is_regular(path) != 0) ),
                                          "X01",
                                          "the runner's own file, by an "
                                          "absolute path");

    d_cli_free(path);
    held = ( (D_TESTS_CLI_CHECK(d_cli_executable_path(NULL,
                                                      NULL) != 0,
                                "X02",
                                "nowhere to put the path")) &&
             (held) );

    return held;
}


//==============================================================================
// 2.  FINDING
//==============================================================================

#if (D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT == 1)

/**
 * @brief Finds a module of a program's command and compares where it was
 *        found and where it was looked for.
 *
 * @param[in] _tag         the case's tag.
 * @param[in] _program     the program.
 * @param[in] _list        PROGRAM_PLUGIN_PATH's value, or NULL to unset it.
 * @param[in] _executable  the program's file, or NULL.
 * @param[in] _found       where it must be found; NULL for nowhere.
 * @param[in] _searched    the directories it must have looked in, a line
 *                         each.
 * @return whether it held.
 */
static
bool
d_internal_cli_find_case(
    const char* _tag,
    const char* _program,
    const char* _list,
    const char* _executable,
    const char* _found,
    const char* _searched
)
{
    char variable[64] = {0};

    (void)snprintf(variable,
                   sizeof(variable),
                   "%s",
                   (strcmp(_program,
                           "prog") == 0)
                   ? "PROG_PLUGIN_PATH"
                   : "MY_TOOL_PLUGIN_PATH");
    (void)d_tests_cli_setenv(variable,
                             _list);

    struct dj_arg_buffer found    = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer searched = D_ARG_BUFFER_INIT;
    const int            status   = d_cli_plugin_find(_program,
                                                      "gui",
                                                      _executable,
                                                      &found,
                                                      &searched);
    const bool           held     = ( (_found != NULL)
                                      ? ( (status == D_ARG_OK) &&
                                          (d_internal_cli_holds(&found,
                                                                _found)) )
                                      : ( (status == D_ARG_ERROR_FILE) &&
                                          (found.length == 0u) ) );

    (void)d_tests_cli_setenv(variable,
                             NULL);

    const bool same = d_tests_cli_same(_tag,
                                       "searched",
                                       _searched,
                                       searched.data,
                                       searched.length);

    d_arg_buffer_release(&found);
    d_arg_buffer_release(&searched);

    return ( (D_TESTS_CLI_CHECK(held,
                                _tag,
                                "where the module was found")) &&
             (same) );
}

#endif  // the default's places

/**
 * @brief Finds `prog`'s module `gui`, told of directories to look in first,
 *        and compares where it was found and where it was looked for.
 *
 * @param[in] _tag         the case's tag.
 * @param[in] _path        the directories the run names; NULL for none.
 * @param[in] _list        PROG_PLUGIN_PATH's value, or NULL to unset it.
 * @param[in] _executable  the program's file, or NULL.
 * @param[in] _found       where it must be found; NULL for nowhere.
 * @param[in] _searched    the directories it must have looked in, a line
 *                         each.
 * @return whether it held.
 */
static
bool
d_internal_cli_find_with_case(
    const char* _tag,
    const char* _path,
    const char* _list,
    const char* _executable,
    const char* _found,
    const char* _searched
)
{
    (void)d_tests_cli_setenv("PROG_PLUGIN_PATH",
                             _list);

    struct dj_arg_buffer found    = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer searched = D_ARG_BUFFER_INIT;
    const int            status   = d_cli_plugin_find_with("prog",
                                                           "gui",
                                                           _executable,
                                                           _path,
                                                           &found,
                                                           &searched);
    const bool           held     = ( (_found != NULL)
                                      ? ( (status == D_ARG_OK) &&
                                          (d_internal_cli_holds(&found,
                                                                _found)) )
                                      : ( (status == D_ARG_ERROR_FILE) &&
                                          (found.length == 0u) ) );

    (void)d_tests_cli_setenv("PROG_PLUGIN_PATH",
                             NULL);

    const bool same = d_tests_cli_same(_tag,
                                       "searched",
                                       _searched,
                                       searched.data,
                                       searched.length);

    d_arg_buffer_release(&found);
    d_arg_buffer_release(&searched);

    return ( (D_TESTS_CLI_CHECK(held,
                                _tag,
                                "where the module was found, told where "
                                "first")) &&
             (same) );
}

/**
 * @brief Makes the scratch directory's modules: plain and tagged, in the
 *        list's directories, beside a program and in ../lib/prog, a
 *        directory named as a module, and another program's.
 *
 * @param[in,out] _files  the scratch directory.
 * @return whether everything was made.
 */
static
bool
d_internal_cli_find_files(
    struct dj_tests_arg_files* _files
)
{
    static const char* const folders[] =
    {
        "one", "two", "three", "empty", "bin", "lib", "lib/prog",
        "four", "three/" D_TESTS_CLI_MODULE("prog-gui")
    };
    static const char* const modules[] =
    {
        "one/" D_TESTS_CLI_MODULE("prog-gui-linux64"),
        "one/" D_TESTS_CLI_MODULE("prog-gui-win64"),
        "two/" D_TESTS_CLI_MODULE("prog-gui"),
        "lib/prog/" D_TESTS_CLI_MODULE("prog-gui"),
        "bin/" D_TESTS_CLI_MODULE("prog-tool"),
        "four/" D_TESTS_CLI_MODULE("my-tool-gui")
    };
    bool                     made      = true;

    // each folder
    for (size_t index = 0u;
         index < (sizeof(folders) / sizeof(folders[0]));
         ++index)
    {
        made = ( (d_tests_arg_files_folder(_files,
                                           folders[index])) &&
                 (made) );
    }

    // then each file that is not a module
    for (size_t index = 0u;
         index < (sizeof(modules) / sizeof(modules[0]));
         ++index)
    {
        made = ( (d_tests_arg_files_file(_files,
                                         modules[index],
                                         "not a module")) &&
                 (made) );
    }

    return made;
}

/**
 * @brief The cases of a list: its order, its empty entries, a directory
 *        ending in its separator, a name that is a directory, and the
 *        variable a program named with `-` reads.
 *
 * @return whether every case held.
 */
static
bool
d_internal_cli_find_lists(void)
{
#if (D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT == 0)
    // the build's own places may need no program's file, and are looked in
    // after these: the cases are the default's
    return true;
#elif (D_INTERNAL_CLI_PLUGIN_VARIABLE == 0)
    // the build reads no variable: its directories are not looked in
    return d_internal_cli_find_case("F01",
                                    "prog",
                                    "one" D_TESTS_CLI_SEPARATOR "two",
                                    NULL,
                                    NULL,
                                    "");
#else
    bool held = d_internal_cli_find_case(
                    "F01",
                    "prog",
                    "one" D_TESTS_CLI_SEPARATOR "two",
                    NULL,
                    "two" D_TESTS_CLI_SLASH D_TESTS_CLI_MODULE("prog-gui"),
                    "one\ntwo\n");

    held = ( (d_internal_cli_find_case("F02",
                                       "prog",
                                       D_TESTS_CLI_SEPARATOR
                                       D_TESTS_CLI_SEPARATOR "two"
                                       D_TESTS_CLI_SEPARATOR,
                                       NULL,
                                       "two" D_TESTS_CLI_SLASH
                                       D_TESTS_CLI_MODULE("prog-gui"),
                                       "two\n")) &&
             (held) );
    held = ( (d_internal_cli_find_case("F03",
                                       "prog",
                                       "two/",
                                       NULL,
                                       "two/" D_TESTS_CLI_MODULE("prog-gui"),
                                       "two/\n")) &&
             (held) );
    held = ( (d_internal_cli_find_case("F04",
                                       "prog",
                                       "three" D_TESTS_CLI_SEPARATOR "empty",
                                       NULL,
                                       NULL,
                                       "three\nempty\n")) &&
             (held) );
    held = ( (d_internal_cli_find_case("F05",
                                       "my-tool",
                                       "four",
                                       NULL,
                                       "four" D_TESTS_CLI_SLASH
                                       D_TESTS_CLI_MODULE("my-tool-gui"),
                                       "four\n")) &&
             (held) );

    return held;
#endif  // D_INTERNAL_CLI_PLUGIN_VARIABLE
}

#if ( (D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT == 0) ||                           \
      (D_INTERNAL_CLI_PLUGIN_VARIABLE == 0) )

/**
 * @brief The cases of the program's own file, where the build looks
 *        elsewhere or reads no variable: these places are the default's, so
 *        there is none to run.
 *
 * @return `true`.
 */
static
bool
d_internal_cli_find_beside(void)
{
    return true;
}

#else

/**
 * @brief The cases of the program's own file: its tag, its directory and
 *        ../lib/PROGRAM from it, a file named without a directory, `.exe`,
 *        which only Windows leaves out of the tag, and a program at the
 *        root, `/` or `C:\`, whose directory keeps its separator.
 *
 * @return whether every case held.
 */
static
bool
d_internal_cli_find_beside(void)
{
    bool held = d_internal_cli_find_case("F06",
                                         "prog",
                                         "one" D_TESTS_CLI_SEPARATOR "two",
                                         "bin/prog-linux64",
                                         "one" D_TESTS_CLI_SLASH
                                         D_TESTS_CLI_MODULE("prog-gui-linux64"),
                                         "one\n");

    held = ( (d_internal_cli_find_case("F07",
                                       "prog",
                                       NULL,
                                       "bin/prog",
                                       "bin" D_TESTS_CLI_SLASH ".."
                                       D_TESTS_CLI_SLASH "lib" D_TESTS_CLI_SLASH
                                       "prog" D_TESTS_CLI_SLASH
                                       D_TESTS_CLI_MODULE("prog-gui"),
                                       "bin\nbin" D_TESTS_CLI_SLASH ".."
                                       D_TESTS_CLI_SLASH "lib" D_TESTS_CLI_SLASH
                                       "prog\n")) &&
             (held) );
    held = ( (d_internal_cli_find_case("F08",
                                       "prog",
                                       NULL,
                                       "prog",
                                       NULL,
                                       "")) &&
             (held) );
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    held = ( (d_internal_cli_find_case("F09",
                                       "prog",
                                       "one",
                                       "bin\\prog-win64.EXE",
                                       "one" D_TESTS_CLI_SLASH
                                       D_TESTS_CLI_MODULE("prog-gui-win64"),
                                       "one\n")) &&
             (held) );
    held = ( (d_internal_cli_find_case("F10",
                                       "prog",
                                       NULL,
                                       "C:\\prog.exe",
                                       NULL,
                                       "C:\\\nC:\\..\\lib\\prog\n")) &&
             (held) );
#else
    held = ( (d_internal_cli_find_case("F09",
                                       "prog",
                                       "one",
                                       "prog-win64.exe",
                                       NULL,
                                       "one\n")) &&
             (held) );
    held = ( (d_internal_cli_find_case("F10",
                                       "prog",
                                       NULL,
                                       "/prog",
                                       NULL,
                                       "/\n/../lib/prog\n")) &&
             (held) );
#endif

    return held;
}

#endif  // the default's places

/**
 * @brief The cases of directories a run names (d_cli_plugin_find_with):
 *        looked in first, before the variable's, then the build's; an empty
 *        list is none.
 *
 * @return whether every case held.
 */
static
bool
d_internal_cli_find_told(void)
{
    bool held = d_internal_cli_find_with_case(
                    "F11",
                    "one" D_TESTS_CLI_SEPARATOR "two",
                    NULL,
                    NULL,
                    "two" D_TESTS_CLI_SLASH D_TESTS_CLI_MODULE("prog-gui"),
                    "one\ntwo\n");

#if (D_INTERNAL_CLI_PLUGIN_VARIABLE == 1)
    held = ( (d_internal_cli_find_with_case("F12",
                                            "three",
                                            "two",
                                            NULL,
                                            "two" D_TESTS_CLI_SLASH
                                            D_TESTS_CLI_MODULE("prog-gui"),
                                            "three\ntwo\n")) &&
             (held) );
    held = ( (d_internal_cli_find_with_case("F13",
                                            "",
                                            "two",
                                            NULL,
                                            "two" D_TESTS_CLI_SLASH
                                            D_TESTS_CLI_MODULE("prog-gui"),
                                            "two\n")) &&
             (held) );
#else
    held = ( (d_internal_cli_find_with_case("F12",
                                            "three",
                                            "two",
                                            NULL,
                                            NULL,
                                            "three\n")) &&
             (held) );
#endif

#if (D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT == 1)
    held = ( (d_internal_cli_find_with_case("F14",
                                            "empty",
                                            NULL,
                                            "bin/prog",
                                            "bin" D_TESTS_CLI_SLASH ".."
                                            D_TESTS_CLI_SLASH "lib"
                                            D_TESTS_CLI_SLASH "prog"
                                            D_TESTS_CLI_SLASH
                                            D_TESTS_CLI_MODULE("prog-gui"),
                                            "empty\nbin\nbin" D_TESTS_CLI_SLASH
                                            ".." D_TESTS_CLI_SLASH "lib"
                                            D_TESTS_CLI_SLASH "prog\n")) &&
             (held) );
#endif

    return held;
}

/*
d_tests_cli_plugin_finding
  The scratch directory's modules, found by the list, then by the program's own
file.
  Tests the following:
  - F01: the modules to find could not be made
  - makes the scratch directory's modules: plain and tagged, in the list's
    directories, beside a program and in ../lib/prog, a directory named as a
    module, and another program's
  - the cases of a list: its order, its empty entries, a directory ending in its
    separator, a name that is a directory, and the variable a program named with
    `-` reads
  - the cases of the program's own file: its tag, its directory and
    ../lib/PROGRAM from it, a file named without a directory, `.exe`, which only
    Windows leaves out of the tag, and a program at the root, `/` or `C:\`,
    whose directory keeps its separator
  - the cases of directories a run names (d_cli_plugin_find_with): looked in
    first, before the variable's, then the build's; an empty list is none
*/
bool
d_tests_cli_plugin_finding(void)
{
    struct dj_tests_arg_files files = {0};
    bool                      held  = d_tests_arg_files_enter(&files);

    // a scratch directory of modules
    if (!D_TESTS_CLI_CHECK(( (held) &&
                             (d_internal_cli_find_files(&files)) ),
                           "F01",
                           "the modules to find could not be made"))
    {
        d_tests_arg_files_leave(&files);

        return false;
    }

    held = d_internal_cli_find_lists();
    held = ( (d_internal_cli_find_beside()) &&
             (held) );
    held = ( (d_internal_cli_find_told()) &&
             (held) );
    d_tests_arg_files_leave(&files);

    return held;
}


//==============================================================================
// 3.  LOADING
//==============================================================================

/**
 * @brief Loads a probe and checks what came of it: the module and its
 *        record when it was taken; why, and no module, when it was not.
 *
 * @param[in] _tag      the case's tag.
 * @param[in] _path     the module's file.
 * @param[in] _version  the version it must belong to, or NULL for any.
 * @param[in] _status   the status the load must give.
 * @param[in] _why      why it must say it was refused; NULL for whatever
 *                      the system said, as long as it said something.
 * @return whether it held.
 */
static
bool
d_internal_cli_load_case(
    const char* _tag,
    const char* _path,
    const char* _version,
    int         _status,
    const char* _why
)
{
    struct dj_cli_module module = D_CLI_MODULE_INIT;
    struct dj_arg_buffer why    = D_ARG_BUFFER_INIT;
    const int            status = d_cli_module_load(&module,
                                                    _path,
                                                    "prog",
                                                    _version,
                                                    &why);
    bool                 held   = (status == _status);

    // taken: the record, and the path kept
    if (status == D_ARG_OK)
    {
        held = ( (held)                        &&
                 (module.handle != NULL)       &&
                 (module.plugin != NULL)       &&
                 (module.plugin->run != NULL)  &&
                 (strcmp(module.plugin->program,
                         "prog") == 0)         &&
                 (strcmp(module.path,
                         _path) == 0)          &&
                 (why.length == 0u) );
        d_cli_module_unload(&module);
        held = ( (held)                   &&
                 (module.handle == NULL)  &&
                 (module.plugin == NULL)  &&
                 (module.path == NULL) );
    }
    else
    {
        held = ( (held)                   &&
                 (module.handle == NULL)  &&
                 (module.path == NULL)    &&
                 ( (_why != NULL)
                   ? d_internal_cli_holds(&why,
                                          _why)
                   : (why.length > 0u) ) );
    }

    // a case that failed: said
    if (!D_TEST_EXPECT(held))
    {
        (void)D_TEST_NOTE("[%s] status %d, why: %.*s",
                          _tag,
                          status,
                          (int)why.length,
                          (why.data != NULL) ? why.data : "");
    }

    d_arg_buffer_release(&why);

    return D_TESTS_CLI_CHECK(held,
                             _tag,
                             "the module loaded, or refused and why");
}

/**
 * @brief The probes the host must refuse, each with its reason.
 *
 * @return whether every case held.
 */
static
bool
d_internal_cli_load_refused(void)
{
    char path[D_TESTS_CLI_PATH_MAX] = {0};
    bool held =
        d_internal_cli_load_case("L03",
                                 d_internal_cli_probe_path("other",
                                                           path,
                                                           sizeof(path)),
                                 "1.2",
                                 D_ARG_ERROR_INVALID,
                                 "it belongs to other, not prog");

    held = ( (d_internal_cli_load_case(
                  "L04",
                  d_internal_cli_probe_path("old",
                                            path,
                                            sizeof(path)),
                  "1.2",
                  D_ARG_ERROR_INVALID,
                  "it belongs to prog 0.9, and this is prog "
                  "1.2")) &&
             (held) );
    held = ( (d_internal_cli_load_case(
                  "L05",
                  d_internal_cli_probe_path("abi",
                                            path,
                                            sizeof(path)),
                  "1.2",
                  D_ARG_ERROR_INVALID,
                  "it was built for plugin interface 99, and "
                  "this program takes 1")) &&
             (held) );
    held = ( (d_internal_cli_load_case("L06",
                                       d_internal_cli_probe_path("short",
                                                                 path,
                                                                 sizeof(path)),
                                       "1.2",
                                       D_ARG_ERROR_INVALID,
                                       "its record is too short for its "
                                       "interface")) &&
             (held) );
    held = ( (d_internal_cli_load_case("L07",
                                       d_internal_cli_probe_path("idle",
                                                                 path,
                                                                 sizeof(path)),
                                       "1.2",
                                       D_ARG_ERROR_INVALID,
                                       "it has no work to run")) &&
             (held) );
    held = ( (d_internal_cli_load_case("L08",
                                       d_internal_cli_probe_path("null",
                                                                 path,
                                                                 sizeof(path)),
                                       "1.2",
                                       D_ARG_ERROR_INVALID,
                                       "its entry point returned no record")) &&
             (held) );
    held = ( (d_internal_cli_load_case("L09",
                                       d_internal_cli_probe_path("none",
                                                                 path,
                                                                 sizeof(path)),
                                       "1.2",
                                       D_ARG_ERROR_FILE,
                                       "it has no entry point "
                                       D_CLI_PLUGIN_ENTRY_NAME)) &&
             (held) );

    return held;
}

/*
d_tests_cli_plugin_loading
  PROBE taken, at its version and at any; the refused probes; then a file that
is no module and one that is not there, each with the system's words.
  Tests the following:
  - loads a probe and checks what came of it: the module and its record when it
    was taken; why, and no module, when it was not
  - the path of a probe module, as the kit joins it: the modules' directory, the
    separator, `prog-KIND` and the platform's suffix
  - the probes the host must refuse, each with its reason
  - L10: the scratch directory could not be made
*/
bool
d_tests_cli_plugin_loading(void)
{
    char path[D_TESTS_CLI_PATH_MAX] = {0};
    bool held                       =
        d_internal_cli_load_case("L01",
                                 d_internal_cli_probe_path("probe",
                                                           path,
                                                           sizeof(path)),
                                 "1.2",
                                 D_ARG_OK,
                                 NULL);

    held = ( (d_internal_cli_load_case("L02",
                                       d_internal_cli_probe_path("old",
                                                                 path,
                                                                 sizeof(path)),
                                       NULL,
                                       D_ARG_OK,
                                       NULL)) &&
             (held) );
    held = ( (d_internal_cli_load_refused()) &&
             (held) );
    struct dj_tests_arg_files files = {0};

    // a scratch directory for the file that is no module
    if (!D_TESTS_CLI_CHECK(d_tests_arg_files_enter(&files),
                           "L10",
                           "the scratch directory could not be made"))
    {
        return false;
    }

    held = ( ( (d_tests_arg_files_file(&files,
                                       D_TESTS_CLI_MODULE("prog-text"),
                                       "text, and no module")) &&
               (d_internal_cli_load_case("L10",
                                         D_TESTS_CLI_MODULE("./prog-text"),
                                         NULL,
                                         D_ARG_ERROR_FILE,
                                         NULL)) ) &&
             (held) );
    held = ( (d_internal_cli_load_case("L11",
                                       D_TESTS_CLI_MODULE("./prog-missing"),
                                       NULL,
                                       D_ARG_ERROR_FILE,
                                       NULL)) &&
             (held) );
    d_tests_arg_files_leave(&files);

    return held;
}


//==============================================================================
// 4.  RUNNING
//==============================================================================

/**
 * @brief A program with a plugin command for each probe, and one for a
 *        module never built, made with the program flags given.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @param[in]     _flags    D_CLI_PROGRAM_* flags, D_CLI_PROGRAM_COMMANDS
 *                          among them.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_host_with(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser,
    uint32_t               _flags
)
{
    static const char* const names[] =
    {
        "probe", "other", "old", "abi", "short", "idle", "null", "none",
        "kit", "missing"
    };
    bool                     made    = (d_cli_program_init(_program,
                                                           _parser,
                                                           "prog",
                                                           "1.2",
                                                           _flags) == D_ARG_OK);

    // each module, while the program holds
    for (size_t index = 0u;
         ( (made) &&
           (index < (sizeof(names) / sizeof(names[0]))) );
         ++index)
    {
        made = (d_cli_program_add_plugin(_program,
                                         NULL,
                                         names[index],
                                         "a probe") != NULL);
    }

    return made;
}

/**
 * @brief HOST: a program with a plugin command for each probe, and one for
 *        a module never built.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_host(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    return d_internal_cli_make_host_with(_program,
                                         _parser,
                                         D_CLI_PROGRAM_COMMANDS);
}

/**
 * @brief STYLED: HOST saying its errors without their word, keeping the
 *        argument parser's help, taking a prefix of a long name for the
 *        name, and writing a file it changes to standard output - the
 *        flags a host gives its modules.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_styled(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    return d_internal_cli_make_host_with(_program,
                                         _parser,
                                         D_CLI_PROGRAM_COMMANDS      |
                                         D_CLI_PROGRAM_PLAIN_ERRORS  |
                                         D_CLI_PROGRAM_PARSER_HELP   |
                                         D_CLI_PROGRAM_ABBREVIATIONS |
                                         D_CLI_PROGRAM_EDITS_TO_OUTPUT);
}

#if (D_INTERNAL_ARG_PARSER_RESPONSE_FILES == 1)
/**
 * @brief RESPONDING: HOST reading response files, which it reads before
 *        its modules are run.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_responding(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    return d_internal_cli_make_host_with(_program,
                                         _parser,
                                         D_CLI_PROGRAM_COMMANDS |
                                         D_CLI_PROGRAM_RESPONSE_FILES);
}

/**
 * @brief STYLED_RESPONDING: STYLED reading response files.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_styled_responding(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    return d_internal_cli_make_host_with(_program,
                                         _parser,
                                         D_CLI_PROGRAM_COMMANDS        |
                                         D_CLI_PROGRAM_PLAIN_ERRORS    |
                                         D_CLI_PROGRAM_PARSER_HELP     |
                                         D_CLI_PROGRAM_ABBREVIATIONS   |
                                         D_CLI_PROGRAM_EDITS_TO_OUTPUT |
                                         D_CLI_PROGRAM_RESPONSE_FILES);
}
#endif  // D_INTERNAL_ARG_PARSER_RESPONSE_FILES

/**
 * @brief LENIENT: HOST told to load a module of another version, with a
 *        warning.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_lenient(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    const bool made = d_internal_cli_make_host(_program,
                                               _parser);

    d_cli_program_set_plugin_versions(_program,
                                      (int)D_CLI_PLUGIN_VERSIONS_WARN);

    return made;
}

/**
 * @brief STRICT: HOST told to refuse a module of another version, whatever
 *        the build says.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_strict(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    const bool made = d_internal_cli_make_host(_program,
                                               _parser);

    d_cli_program_set_plugin_versions(_program,
                                      (int)D_CLI_PLUGIN_VERSIONS_REFUSE);

    return made;
}

/**
 * @brief TOLD: HOST told to look in the modules' directory first.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_told(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    return ( (d_internal_cli_make_host(_program,
                                       _parser)) &&
             (d_cli_program_set_plugin_path(_program,
                                            dj_internal_tests_cli_modules) ==
              D_ARG_OK) );
}

/**
 * @brief ELSEWHERE: HOST told to look first in two directories that do not
 *        hold its modules.
 *
 * @param[out]    _program  the program.
 * @param[in,out] _parser   its parser.
 * @return whether it was made.
 */
static
bool
d_internal_cli_make_elsewhere(
    struct dj_cli_program* _program,
    struct dj_arg_parser*  _parser
)
{
    return ( (d_internal_cli_make_host(_program,
                                       _parser)) &&
             (d_cli_program_set_plugin_path(_program,
                                            "a" D_TESTS_CLI_SEPARATOR "b") ==
              D_ARG_OK) );
}

#if (D_INTERNAL_CLI_PLUGIN_VARIABLE == 0)

/**
 * @brief Sets a program's modules' folder, where the build reads no
 *        variable, unless the program has one set.
 *
 * @param[in,out] _program  the program.
 */
static
void
d_internal_cli_modules_folder(
    struct dj_cli_program* _program
)
{
    // the modules' folder set by the program, where no variable is read
    if (_program->plugin_path == NULL)
    {
        (void)d_cli_program_set_plugin_path(_program,
                                            dj_internal_tests_cli_modules);
    }

    return;
}

#else

/**
 * @brief Leaves a program's modules' folder to the variable, which the
 *        build reads.
 *
 * @param[in,out] _program  unused.
 */
static
void
d_internal_cli_modules_folder(
    struct dj_cli_program* _program
)
{
    (void)_program;

    return;
}

#endif  // D_INTERNAL_CLI_PLUGIN_VARIABLE

/**
 * @brief Runs a host on a command line, PROG_PLUGIN_PATH the modules'
 *        directory, and gives back its status and what it wrote.
 *
 * @param[in]     _line    the command line.
 * @param[in]     _make    the host's fixture: HOST, or STYLED.
 * @param[out]    _status  receives the status.
 * @param[in,out] _out     receives the host's output.
 * @param[in,out] _err     receives the host's error output.
 * @return whether the host was made and run.
 */
static
bool
d_internal_cli_host_run(
    const char*           _line,
    dj_tests_cli_make_fn  _make,
    int*                  _status,
    struct dj_arg_buffer* _out,
    struct dj_arg_buffer* _err
)
{
    struct dj_tests_cli_words words   = {0};
    struct dj_cli_program     program = {0};
    struct dj_arg_parser      parser  = {0};

    // the words, and the host
    if ( (!d_tests_cli_split(_line,
                             &words)) ||
         (!d_tests_cli_start(&program,
                             &parser,
                             _make,
                             _out,
                             _err)) )
    {
        return false;
    }

    // the modules' directory, as the variable names it, or as the run does
    // where the build reads no variable
    (void)d_tests_cli_setenv("PROG_PLUGIN_PATH",
                             dj_internal_tests_cli_modules);
    d_internal_cli_modules_folder(&program);
    *_status = d_cli_program_run(&program,
                                 words.count,
                                 words.items);
    (void)d_tests_cli_setenv("PROG_PLUGIN_PATH",
                             NULL);
    d_tests_cli_finish(&program,
                       &parser);

    return true;
}

/**
 * @brief Runs PROBE through HOST and compares the status, the report the
 *        probe wrote, and the host's own output.
 *
 * @param[in] _tag     the case's tag.
 * @param[in] _make    the host's fixture: HOST, or STYLED.
 * @param[in] _line    the command line.
 * @param[in] _status  the status the run must give.
 * @param[in] _report  what the report must hold.
 * @return whether it held.
 */
static
bool
d_internal_cli_probe_case(
    const char*          _tag,
    dj_tests_cli_make_fn _make,
    const char*          _line,
    int                  _status,
    const char*          _report
)
{
    struct dj_arg_buffer out    = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer err    = D_ARG_BUFFER_INIT;
    int                  status = -1;
    size_t               length = 0u;
    const bool           ran    = d_internal_cli_host_run(_line,
                                                          _make,
                                                          &status,
                                                          &out,
                                                          &err);
    char* const          report = d_tests_cli_file_read("report.txt",
                                                        &length);
    bool                 held   =
        D_TESTS_CLI_CHECK(( (ran)                &&
                            (status == _status)  &&
                            (out.length == 0u)   &&
                            (err.length == 0u) ),
                          _tag,
                          "the probe's status, and nothing "
                          "from the host");

    held = ( (d_tests_cli_same(_tag,
                               "report",
                               _report,
                               report,
                               length)) &&
             (held) );

    free(report);
    (void)remove("report.txt");
    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    return held;
}

/**
 * @brief Runs a probe the host cannot run, and compares the status and the
 *        host's error output's first line.
 *
 * @param[in] _tag    the case's tag.
 * @param[in] _line   the command line.
 * @param[in] _first  the error output's first line.
 * @param[in] _notes  how many notes must follow it; (size_t)-1 for any
 *                    number, where the build's own places are not the
 *                    default's.
 * @return whether it held.
 */
static
bool
d_internal_cli_refused_case(
    const char* _tag,
    const char* _line,
    const char* _first,
    size_t      _notes
)
{
    struct dj_arg_buffer out    = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer err    = D_ARG_BUFFER_INIT;
    int                  status = -1;
    const bool           ran    =
        d_internal_cli_host_run(_line,
                                d_internal_cli_make_host,
                                &status,
                                &out,
                                &err);
    size_t               notes  = 0u;

    // each note of a folder looked in, counted
    for (const char* at = (err.data != NULL) ? err.data : "";
         (at = strstr(at,
                      "\nprog: note: looked in ")) != NULL;
         ++at)
    {
        ++notes;
    }

    const size_t length = strlen(_first);
    const bool   held   = ( (ran)                           &&
                            (status == D_CLI_EXIT_TROUBLE)  &&
                            (out.length == 0u)              &&
                            (err.length >= length)          &&
                            (strncmp(err.data,
                                     _first,
                                     length) == 0)          &&
                            ( (_notes == (size_t)-1) ||
                              (notes == _notes) ) );

    // a case that failed: said
    if (!D_TEST_EXPECT(held))
    {
        (void)D_TEST_NOTE("[%s] status %d, err: %.*s",
                          _tag,
                          status,
                          (int)err.length,
                          (err.data != NULL) ? err.data : "");
    }

    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    return D_TESTS_CLI_CHECK(held,
                             _tag,
                             "the module refused, and why");
}

// dj_internal_probe_plain
//   constant: what PROBE reports run as `prog probe report.txt 3 a --b`.
static const char dj_internal_probe_plain[] =
    "abi=1 size=whole program=prog version=1.2 command=prog probe\n"
    "module=" D_TESTS_CLI_MODULE("prog-probe") " executable=given "
    "verbosity=0 colour=0 flags=0\n"
    "argc=5 argv=[prog probe] [report.txt] [3] [a] [--b]\n"
    "ended=NULL\n";

// dj_internal_probe_loud
//   constant: what it reports run as `prog -vv --color=always probe
// report.txt`.
static const char dj_internal_probe_loud[] =
    "abi=1 size=whole program=prog version=1.2 command=prog probe\n"
    "module=" D_TESTS_CLI_MODULE("prog-probe") " executable=given "
    "verbosity=2 colour=1 flags=0\n"
    "argc=2 argv=[prog probe] [report.txt]\n"
    "ended=NULL\n";

// dj_internal_probe_styled
//   constant: what it reports run through STYLED as `prog probe
// report.txt`: the host's flags that shape what is read and written.
static const char dj_internal_probe_styled[] =
    "abi=1 size=whole program=prog version=1.2 command=prog probe\n"
    "module=" D_TESTS_CLI_MODULE("prog-probe") " executable=given "
    "verbosity=0 colour=0 flags=60\n"
    "argc=2 argv=[prog probe] [report.txt]\n"
    "ended=NULL\n";

// dj_internal_probe_own
//   constant: what it reports run as `prog probe report.txt 0 --help -v
// - x`: every argument after the command's name is the module's.
static const char dj_internal_probe_own[] =
    "abi=1 size=whole program=prog version=1.2 command=prog probe\n"
    "module=" D_TESTS_CLI_MODULE("prog-probe") " executable=given "
    "verbosity=0 colour=0 flags=0\n"
    "argc=7 argv=[prog probe] [report.txt] [0] [--help] [-v] [--] [x]\n"
    "ended=NULL\n";

/*
d_tests_cli_plugin_running
  PROBE run three ways; each refused probe through the host; a command whose
module was never built; and PROBE through STYLED, given the flags that shape
what is read and written.
  Tests the following:
  - U01: the scratch directory could not be made
  - runs PROBE through HOST and compares the status, the report the probe wrote,
    and the host's own output
  - the path of a probe module, as the kit joins it: the modules' directory, the
    separator, `prog-KIND` and the platform's suffix
  - runs a probe the host cannot run, and compares the status and the host's
    error output's first line
*/
bool
d_tests_cli_plugin_running(void)
{
    struct dj_tests_arg_files files = {0};
    bool                      held  = d_tests_arg_files_enter(&files);

    // a scratch directory for the probe's reports
    if (!D_TESTS_CLI_CHECK(held,
                           "U01",
                           "the scratch directory could not be made"))
    {
        return false;
    }

    held = d_internal_cli_probe_case("U01",
                                     d_internal_cli_make_host,
                                     "prog probe report.txt 3 a --b",
                                     3,
                                     dj_internal_probe_plain);
    held = ( (d_internal_cli_probe_case("U02",
                                        d_internal_cli_make_host,
                                        "prog -vv --color=always probe "
                                        "report.txt",
                                        0,
                                        dj_internal_probe_loud)) &&
             (held) );
    held =
        ( (d_internal_cli_probe_case("U03",
                                     d_internal_cli_make_host,
                                     "prog probe report.txt 0 --help -v -- x",
                                     0,
                                     dj_internal_probe_own)) &&
          (held) );

    char first[D_TESTS_CLI_PATH_MAX + 128u] = {0};
    char path[D_TESTS_CLI_PATH_MAX]         = {0};

    (void)snprintf(first,
                   sizeof(first),
                   "prog: error: cannot load '%s': it belongs to other, "
                   "not prog\n",
                   d_internal_cli_probe_path("other",
                                             path,
                                             sizeof(path)));
    held = ( (d_internal_cli_refused_case("U04",
                                          "prog other",
                                          first,
                                          0u)) &&
             (held) );
    held =
        ( (d_internal_cli_refused_case("U05",
                                       "prog missing",
                                       "prog: error: 'missing' is not "
                                       "installed: "
                                       D_TESTS_CLI_MODULE("prog-missing")
                                       " was not found\n"
                                       "prog: note: looked in ",
                                       (D_INTERNAL_CLI_PLUGIN_SEARCH_DEFAULT ==
                                        1)
                                       ? 3u
                                       : (size_t)-1)) &&
          (held) );
    held = ( (d_internal_cli_probe_case("U06",
                                        d_internal_cli_make_styled,
                                        "prog probe report.txt",
                                        0,
                                        dj_internal_probe_styled)) &&
             (held) );
    d_tests_arg_files_leave(&files);

    return held;
}


//==============================================================================
// 5.  A PROGRAM OF ITS OWN
//==============================================================================

/**
 * @brief Runs KIT through a host, its standard streams redirected to files,
 *        and compares the status and what it wrote to each.
 *
 * @param[in] _tag     the case's tag.
 * @param[in] _make    the host's fixture: HOST, or STYLED.
 * @param[in] _line    the command line.
 * @param[in] _status  the status the run must give.
 * @param[in] _out     what KIT must write to standard output.
 * @param[in] _err     what it must write to standard error.
 * @return whether it held.
 */
static
bool
d_internal_cli_kit_case(
    const char*          _tag,
    dj_tests_cli_make_fn _make,
    const char*          _line,
    int                  _status,
    const char*          _out,
    const char*          _err
)
{
    struct dj_arg_buffer out     = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer err     = D_ARG_BUFFER_INIT;
    int                  status  = -1;
    const int            saved_1 = d_tests_cli_redirect(1,
                                                        "kit.out");
    const int            saved_2 = d_tests_cli_redirect(2,
                                                        "kit.err");
    const bool           ran     = d_internal_cli_host_run(_line,
                                                           _make,
                                                           &status,
                                                           &out,
                                                           &err);

    d_tests_cli_restore(2,
                        saved_2);
    d_tests_cli_restore(1,
                        saved_1);

    size_t      written     = 0u;
    char* const stdout_text = d_tests_cli_file_read("kit.out",
                                                    &written);

    size_t      said        = 0u;
    char* const stderr_text = d_tests_cli_file_read("kit.err",
                                                    &said);
    bool        held        =
        D_TESTS_CLI_CHECK(( (saved_1 >= 0)       &&
                            (saved_2 >= 0)       &&
                            (ran)                &&
                            (status == _status)  &&
                            (out.length == 0u)   &&
                            (err.length == 0u) ),
                          _tag,
                          "the module's status, and nothing from "
                          "the host");

    held = ( (d_tests_cli_same(_tag,
                               "out",
                               _out,
                               stdout_text,
                               written)) &&
             (held) );
    held = ( (d_tests_cli_same(_tag,
                               "err",
                               _err,
                               stderr_text,
                               said)) &&
             (held) );

    free(stdout_text);
    free(stderr_text);
    (void)remove("kit.out");
    (void)remove("kit.err");
    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    return held;
}

// dj_internal_kit_help
//   constant: KIT's help, its usage under the host's command.
#if (D_INTERNAL_CLI_FORMATTER == 1)
static const char dj_internal_kit_help[] =
    "Usage: prog kit [OPTION]... NAME\n"
    "Say hello from a module.\n"
    "\n"
    "Arguments:\n"
    "  NAME                who to say hello to\n"
    "\n"
    "Options:\n"
    "  -q, --quiet         say nothing but errors\n"
    "  -v, --verbose       say more; twice, more again\n"
    "      --color[=WHEN]  colour diagnostics: auto (the default), always "
    "or never\n"
    "      --shout         say it in capitals\n"
    "  -h, --help          display this help and exit\n"
    "      --version       output version information and exit\n"
    "\n"
    "Exit status:\n"
    "  0  if it did what was asked, and the answer, if one was asked, is "
    "yes\n"
    "  1  if it did, and the answer is no\n"
    "  2  if there was trouble: the command line, a file, or the "
    "program\n";
#else
// where the kit's formatter is not built (D_CFG_CLI_FORMATTER 0), the
// argument parser lays the help out itself, and this is its layout.
static const char dj_internal_kit_help[] =
    "say hello from a module\n"
    "\n"
    "\n"
    "prog kit [OPTIONS] NAME\n"
    "\n"
    "\n"
    "POSITIONALS:\n"
    "  NAME REQUIRED               who to say hello to\n"
    "\n"
    "OPTIONS:\n"
    "  -h,     --help              display this help and exit\n"
    "          --version           output version information and exit\n"
    "  -q,     --quiet             say nothing but errors\n"
    "  -v,     --verbose           say more; twice, more again\n"
    "          --color{always} WHEN \n"
    "                              colour diagnostics: auto (the default), "
    "always or never\n"
    "          --shout             say it in capitals\n";
#endif

// dj_internal_kit_help_parser
//   constant: KIT's help through STYLED: the argument parser's own layout,
// as its host keeps.
static const char dj_internal_kit_help_parser[] =
    "say hello from a module\n"
    "\n"
    "\n"
    "prog kit [OPTIONS] NAME\n"
    "\n"
    "\n"
    "POSITIONALS:\n"
    "  NAME REQUIRED               who to say hello to\n"
    "\n"
    "OPTIONS:\n"
    "  -h,     --help              display this help and exit\n"
    "          --version           output version information and exit\n"
    "  -q,     --quiet             say nothing but errors\n"
    "  -v,     --verbose           say more; twice, more again\n"
    "          --color{always} WHEN \n"
    "                              colour diagnostics: auto (the default), "
    "always or never\n"
    "          --shout             say it in capitals\n";

// dj_internal_kit_help_responding / dj_internal_kit_help_parser_responding
//   constants: KIT's help through RESPONDING: `@FILE` among its options, its
// host having read them; and through STYLED reading response files, the
// argument parser's layout, `@FILE` last among its OPTIONS.
#if (D_INTERNAL_ARG_PARSER_RESPONSE_FILES == 1)
static const char dj_internal_kit_help_parser_responding[] =
    "say hello from a module\n"
    "\n"
    "\n"
    "prog kit [OPTIONS] NAME\n"
    "\n"
    "\n"
    "POSITIONALS:\n"
    "  NAME REQUIRED               who to say hello to\n"
    "\n"
    "OPTIONS:\n"
    "  -h,     --help              display this help and exit\n"
    "          --version           output version information and exit\n"
    "  -q,     --quiet             say nothing but errors\n"
    "  -v,     --verbose           say more; twice, more again\n"
    "          --color{always} WHEN \n"
    "                              colour diagnostics: auto (the default), "
    "always or never\n"
    "          --shout             say it in capitals\n"
    "  @FILE                       read more arguments from FILE, in its "
    "place\n";

#if (D_INTERNAL_CLI_FORMATTER == 1)
static const char dj_internal_kit_help_responding[] =
    "Usage: prog kit [OPTION]... NAME\n"
    "Say hello from a module.\n"
    "\n"
    "Arguments:\n"
    "  NAME                who to say hello to\n"
    "\n"
    "Options:\n"
    "  -q, --quiet         say nothing but errors\n"
    "  -v, --verbose       say more; twice, more again\n"
    "      --color[=WHEN]  colour diagnostics: auto (the default), always "
    "or never\n"
    "      --shout         say it in capitals\n"
    "  @FILE               read more arguments from FILE, in its place\n"
    "  -h, --help          display this help and exit\n"
    "      --version       output version information and exit\n"
    "\n"
    "Exit status:\n"
    "  0  if it did what was asked, and the answer, if one was asked, is "
    "yes\n"
    "  1  if it did, and the answer is no\n"
    "  2  if there was trouble: the command line, a file, or the "
    "program\n";
#else
// where the kit's formatter is not built (D_CFG_CLI_FORMATTER 0), the
// argument parser lays the help out itself, and this is its layout.
static const char dj_internal_kit_help_responding[] =
    "say hello from a module\n"
    "\n"
    "\n"
    "prog kit [OPTIONS] NAME\n"
    "\n"
    "\n"
    "POSITIONALS:\n"
    "  NAME REQUIRED               who to say hello to\n"
    "\n"
    "OPTIONS:\n"
    "  -h,     --help              display this help and exit\n"
    "          --version           output version information and exit\n"
    "  -q,     --quiet             say nothing but errors\n"
    "  -v,     --verbose           say more; twice, more again\n"
    "          --color{always} WHEN \n"
    "                              colour diagnostics: auto (the default), "
    "always or never\n"
    "          --shout             say it in capitals\n"
    "  @FILE                       read more arguments from FILE, in its "
    "place\n";
#endif
#endif

// dj_internal_kit_build
//   constant: what KIT says of its build, and its own line.
static const char dj_internal_kit_build[] =
    "compiler: Probe CC 4.5.6\n"
    "language: C99\n"
    "system: Probe OS, probe-64\n"
    "build: Release\n"
    "probe: kit\n";

/**
 * @brief Runs KIT's `--version --verbose` and compares what it says: the
 *        version's line; the host's file, as the system names it, and the
 *        module's, as the host found it; KIT's build; and its kit's.
 *
 * @param[in] _tag   the case's tag.
 * @param[in] _line  the command line.
 * @return whether it held.
 */
static
bool
d_internal_cli_kit_version(
    const char* _tag,
    const char* _line
)
{
    char       kit[256] = {0};
    char*      exe      = NULL;
    const bool named    = (d_cli_executable_path("prog",
                                                 &exe) == 0);

    d_tests_cli_kit_line(kit,
                         sizeof(kit));

    struct dj_arg_buffer expected                   = D_ARG_BUFFER_INIT;
    char                 path[D_TESTS_CLI_PATH_MAX] = {0};

    (void)d_arg_buffer_printf(&expected,
                              "prog 1.2\n%s%s%smodule: %s\n%s%s",
                              (named) ? "program: " : "",
                              (named) ? exe : "",
                              (named) ? "\n" : "",
                              d_internal_cli_probe_path("kit",
                                                        path,
                                                        sizeof(path)),
                              dj_internal_kit_build,
                              kit);
    d_cli_free(exe);

    const bool held = d_internal_cli_kit_case(_tag,
                                              d_internal_cli_make_host,
                                              _line,
                                              0,
                                              (expected.data != NULL)
                                              ? expected.data
                                              : "",
                                              "");

    d_arg_buffer_release(&expected);

    return held;
}

/**
 * @brief KIT through a host that reads response files: its help says
 *        `@FILE`, in the kit's layout and the parser's, and a file - one
 *        naming another, too - is read by the host, before KIT is run.
 *
 * @return whether every case held.
 */
static
bool
d_internal_cli_kit_responding(void)
{
    bool held = true;

#if (D_INTERNAL_ARG_PARSER_RESPONSE_FILES == 1)
    held = ( (D_TESTS_CLI_CHECK(( (d_tests_cli_file_write("args.txt",
                                                          "--shout world\n",
                                                          14u)) &&
                                  (d_tests_cli_file_write("inner.txt",
                                                          "@args.txt\n",
                                                          10u)) ),
                                "K12",
                                "the response files could not be made")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K12",
                                      d_internal_cli_make_responding,
                                      "prog kit --help",
                                      0,
                                      dj_internal_kit_help_responding,
                                      "")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K13",
                                      d_internal_cli_make_responding,
                                      "prog kit @args.txt",
                                      0,
                                      "HELLO world\n",
                                      "")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K14",
                                      d_internal_cli_make_responding,
                                      "prog kit @inner.txt",
                                      0,
                                      "HELLO world\n",
                                      "")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K15",
                                      d_internal_cli_make_styled_responding,
                                      "prog kit --help",
                                      0,
                                      dj_internal_kit_help_parser_responding,
                                      "")) &&
             (held) );
    (void)remove("args.txt");
    (void)remove("inner.txt");
#endif

    return held;
}

/*
d_tests_cli_plugin_kit
  KIT's work, its note at the host's `-v`, its help, its failures in the host's
colour, and its version, plain and with its build - `-v` its own, or the host's;
through STYLED, a failure without its word, help in the parser's layout and a
prefix taken for a long name, as the host has them; and through RESPONDING,
`@FILE` in its help and its files read by the host.
  Tests the following:
  - K01: the scratch directory could not be made
  - runs KIT through a host, its standard streams redirected to files, and
    compares the status and what it wrote to each
  - runs KIT's `--version --verbose` and compares what it says: the version's
    line; the host's file, as the system names it, and the module's, as the host
    found it; KIT's build; and its kit's
  - KIT through a host that reads response files: its help says `@FILE`, in the
    kit's layout and the parser's, and a file - one naming another, too - is
    read by the host, before KIT is run
*/
bool
d_tests_cli_plugin_kit(void)
{
    struct dj_tests_arg_files files = {0};
    bool                      held  = d_tests_arg_files_enter(&files);

    // a scratch directory for the streams' files
    if (!D_TESTS_CLI_CHECK(held,
                           "K01",
                           "the scratch directory could not be made"))
    {
        return false;
    }

    held = d_internal_cli_kit_case("K01",
                                   d_internal_cli_make_host,
                                   "prog kit --shout world",
                                   0,
                                   "HELLO world\n",
                                   "");
    held = ( (d_internal_cli_kit_case("K02",
                                      d_internal_cli_make_host,
                                      "prog -v kit world",
                                      0,
                                      "hello world\n",
                                      "prog: note: said hello\n")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K03",
                                      d_internal_cli_make_host,
                                      "prog kit --help",
                                      0,
                                      dj_internal_kit_help,
                                      "")) &&
             (held) );
    held = ( (d_internal_cli_kit_case(
                  "K04",
                  d_internal_cli_make_host,
                  "prog --color=always kit --frob world",
                  2,
                  "",
                  "\033[1mprog:\033[0m \033[1;31merror:\033[0m "
                  "kit: the following argument was not "
                  "expected: --frob\n"
                  "Try 'prog kit --help' for more "
                  "information.\n")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K05",
                                      d_internal_cli_make_host,
                                      "prog -q kit",
                                      2,
                                      "",
                                      "prog: error: kit: NAME is required\n"
                                      "Try 'prog kit --help' for more "
                                      "information.\n")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K06",
                                      d_internal_cli_make_host,
                                      "prog kit --version",
                                      0,
                                      "prog 1.2\n",
                                      "")) &&
             (held) );
    held = ( (d_internal_cli_kit_version("K07",
                                         "prog kit --version -v")) &&
             (held) );
    held = ( (d_internal_cli_kit_version("K08",
                                         "prog -v kit --version")) &&
             (held) );
    held = ( (d_internal_cli_kit_case(
                  "K09",
                  d_internal_cli_make_styled,
                  "prog kit --frob world",
                  2,
                  "",
                  "prog: kit: the following argument was not "
                  "expected: --frob\n"
                  "Try 'prog kit --help' for more "
                  "information.\n")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K10",
                                      d_internal_cli_make_styled,
                                      "prog kit --help",
                                      0,
                                      dj_internal_kit_help_parser,
                                      "")) &&
             (held) );
    held = ( (d_internal_cli_kit_case("K11",
                                      d_internal_cli_make_styled,
                                      "prog kit --sho world",
                                      0,
                                      "HELLO world\n",
                                      "")) &&
             (held) );
    held = ( (d_internal_cli_kit_responding()) &&
             (held) );
    d_tests_arg_files_leave(&files);

    return held;
}


//==============================================================================
// 6.  THE VERSION
//==============================================================================

/**
 * @brief What HOST's `--version --verbose` must say: the version's line;
 *        the runner's file, as the system names it; where each command's
 *        module would be loaded from - each probe's from the modules'
 *        directory, MISSING's not installed; or, where the kit has no
 *        loader, none - and the kit's line.
 *
 * @param[in,out] _expected  receives the text.
 */
static
void
d_internal_cli_host_version(
    struct dj_arg_buffer* _expected
)
{
    static const char* const names[] =
    {
        "probe", "other", "old", "abi", "short", "idle", "null", "none",
        "kit"
    };
    char*                    exe     = NULL;
    const bool               named   = (d_cli_executable_path("prog",
                                                              &exe) == 0);

    (void)d_arg_buffer_printf(_expected,
                              "prog 1.2\n%s%s%s",
                              (named) ? "program: " : "",
                              (named) ? exe : "",
                              (named) ? "\n" : "");
    d_cli_free(exe);

    char path[D_TESTS_CLI_PATH_MAX] = {0};

    // each module's version line
    for (size_t index = 0u;
         index < (sizeof(names) / sizeof(names[0]));
         ++index)
    {
        (void)d_arg_buffer_printf(_expected,
                                  "%s module: %s\n",
                                  names[index],
                                  (D_INTERNAL_CLI_PLUGINS == 1)
                                  ? d_internal_cli_probe_path(names[index],
                                                              path,
                                                              sizeof(path))
                                  : "built without plugins");
    }

    char kit[256] = {0};

    d_tests_cli_kit_line(kit,
                         sizeof(kit));
    (void)d_arg_buffer_printf(_expected,
                              "missing module: %s\n%s",
                              (D_INTERNAL_CLI_PLUGINS == 1)
                              ? "not installed"
                              : "built without plugins",
                              kit);

    return;
}

/*
d_tests_cli_plugin_version
  HOST's `--version`, the line alone; and its `--version --verbose`, with the
modules' directory along PROG_PLUGIN_PATH.
  Tests the following:
  - runs a host on a command line, PROG_PLUGIN_PATH the modules' directory, and
    gives back its status and what it wrote
  - P01: the version's line alone
  - whether a buffer holds the text given, whole
  - what HOST's `--version --verbose` must say: the version's line; the runner's
    file, as the system names it; where each command's module would be loaded
    from - each probe's from the modules' directory, MISSING's not installed;
    or, where the kit has no loader, none - and the kit's line
  - P02: the build, and nothing on the error output
*/
bool
d_tests_cli_plugin_version(void)
{
    struct dj_arg_buffer out    = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer err    = D_ARG_BUFFER_INIT;
    int                  status = -1;
    bool                 held   =
        d_internal_cli_host_run("prog --version",
                                d_internal_cli_make_host,
                                &status,
                                &out,
                                &err);

    held = D_TESTS_CLI_CHECK(( (held)                                &&
                               (status == D_CLI_EXIT_OK)             &&
                               (d_internal_cli_holds(&out,
                                                     "prog 1.2\n"))  &&
                               (err.length == 0u) ),
                             "P01",
                             "the version's line alone");
    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    struct dj_arg_buffer expected = D_ARG_BUFFER_INIT;

    d_internal_cli_host_version(&expected);
    held = ( (D_TESTS_CLI_CHECK(( (d_internal_cli_host_run(
                                       "prog --version -v",
                                       d_internal_cli_make_host,
                                       &status,
                                       &out,
                                       &err))                &&
                                  (status == D_CLI_EXIT_OK)  &&
                                  (err.length == 0u) ),
                                "P02",
                                "the build, and nothing on the error "
                                "output")) &&
             (held) );
    held = ( (d_tests_cli_same("P02",
                               "out",
                               (expected.data != NULL) ? expected.data : "",
                               out.data,
                               out.length)) &&
             (held) );
    d_arg_buffer_release(&expected);
    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    return held;
}


//==============================================================================
// 7.  THE MODULE'S SIDE
//==============================================================================

/**
 * @brief Makes a module's program from a host, parses a command line with
 *        it, and gives back the verbosity and colour it came to.
 *
 * @param[in]  _host       the host.
 * @param[in]  _line       the command line; NULL to parse nothing.
 * @param[out] _verbosity  receives the program's verbosity.
 * @param[out] _colour     receives its colour mode.
 * @return d_cli_program_init_plugin's status.
 */
static
int
d_internal_cli_module_with(
    const struct dj_cli_plugin_host* _host,
    const char*                      _line,
    int*                             _verbosity,
    int*                             _colour
)
{
    struct dj_cli_program program = {0};

    memset(&program,
           0,
           sizeof(program));

    struct dj_arg_parser parser = {0};

    // a parser, as the module makes one
    if (d_arg_parser_init(&parser,
                          "a module",
                          "prog gui") != D_ARG_OK)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    const int status = d_cli_program_init_plugin(&program,
                                                 &parser,
                                                 _host,
                                                 0u);

    struct dj_tests_cli_words words       = {0};
    int                       exit_status = 0;

    // made: parsed
    if ( (status == D_ARG_OK)  &&
         (_line != NULL)       &&
         (d_tests_cli_split(_line,
                            &words)) )
    {
        (void)d_cli_program_parse(&program,
                                  words.count,
                                  words.items,
                                  &exit_status);
    }

    *_verbosity = program.verbosity;
    *_colour    = program.colour;
    d_cli_program_release(&program);
    d_arg_parser_release(&parser);

    return status;
}

/**
 * @brief The hosts a module's program refuses: of another interface, with
 *        a record too short, with no program.
 *
 * @param[in] _host  a host that is one, as a module is given it.
 * @return whether every check held.
 */
static
bool
d_internal_cli_module_refused(
    const struct dj_cli_plugin_host* _host
)
{
    struct dj_cli_plugin_host host = *_host;

    host.abi = D_CLI_PLUGIN_ABI + 1u;

    int  verbosity = 0;
    int  colour    = 0;
    bool held      = true;
    held = ( (D_TESTS_CLI_CHECK(d_internal_cli_module_with(
                                  &host,
                                  NULL,
                                  &verbosity,
                                  &colour) == D_ARG_ERROR_BAD_ARGUMENT,
                                "S02",
                                "a host of another interface")) &&
             (held) );

    host      = *_host;
    host.size = 4u;
    held      = ( (D_TESTS_CLI_CHECK(d_internal_cli_module_with(
                                       &host,
                                       NULL,
                                       &verbosity,
                                       &colour) == D_ARG_ERROR_BAD_ARGUMENT,
                                     "S03",
                                     "a host's record too short")) &&
                  (held) );

    host         = *_host;
    host.program = NULL;

    return ( (D_TESTS_CLI_CHECK(d_internal_cli_module_with(
                                  &host,
                                  NULL,
                                  &verbosity,
                                  &colour) == D_ARG_ERROR_BAD_ARGUMENT,
                                "S04",
                                "a host with no program")) &&
             (held) );
}

/**
 * @brief Makes a module's program from a host, as a module makes one, and
 *        gives back the flags it was made with, and its parser's.
 *
 * @param[in]  _host     the host.
 * @param[in]  _own      the module's own D_CLI_PROGRAM_* flags.
 * @param[out] _flags    receives the program's flags.
 * @param[out] _reading  receives its parser's D_ARG_PARSER_* flags; may be
 *                       NULL.
 * @return what d_cli_program_init_plugin returned.
 */
static
int
d_internal_cli_module_reading(
    const struct dj_cli_plugin_host* _host,
    uint32_t                         _own,
    uint32_t*                        _flags,
    uint32_t*                        _reading
)
{
    struct dj_cli_program program = {0};

    memset(&program,
           0,
           sizeof(program));

    struct dj_arg_parser parser = {0};

    // a parser, as the module makes one
    if (d_arg_parser_init(&parser,
                          "a module",
                          "prog gui") != D_ARG_OK)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    const int status = d_cli_program_init_plugin(&program,
                                                 &parser,
                                                 _host,
                                                 _own);

    *_flags = program.flags;

    // the parser's flags, where they are asked for
    if (_reading != NULL)
    {
        *_reading = parser.flags;
    }

    d_cli_program_release(&program);
    d_arg_parser_release(&parser);

    return status;
}

/**
 * @brief d_internal_cli_module_reading, the parser's flags aside.
 *
 * @param[in]  _host   the host.
 * @param[in]  _own    the module's own D_CLI_PROGRAM_* flags.
 * @param[out] _flags  receives the program's flags.
 * @return what d_cli_program_init_plugin returned.
 */
static
int
d_internal_cli_module_flags(
    const struct dj_cli_plugin_host* _host,
    uint32_t                         _own,
    uint32_t*                        _flags
)
{
    return d_internal_cli_module_reading(_host,
                                         _own,
                                         _flags,
                                         NULL);
}

/**
 * @brief The host's flags a module's program takes: those that shape what
 *        is read and written, and whether the host read response files,
 *        joined to its own, and no others; none from a record of the first
 *        size, which has none, and which is still accepted; a record
 *        shorter than that refused; and the host's response files said by
 *        the module, never read by it again.
 *
 * @param[in] _host  a whole host.
 * @return whether every check held.
 */
static
bool
d_internal_cli_module_styles(
    const struct dj_cli_plugin_host* _host
)
{
    struct dj_cli_plugin_host host = *_host;

    host.flags = D_CLI_PROGRAM_COMMANDS       |
                 D_CLI_PROGRAM_RESPONSE_FILES |
                 D_CLI_PROGRAM_PARSER_HELP    |
                 D_CLI_PROGRAM_PLAIN_ERRORS   |
                 D_CLI_PROGRAM_ABBREVIATIONS  |
                 D_CLI_PROGRAM_EDITS_TO_OUTPUT;

    uint32_t flags = 0u;
    bool     held  =
        D_TESTS_CLI_CHECK(( (d_internal_cli_module_flags(&host,
                                                         0u,
                                                         &flags) == D_ARG_OK) &&
                            (flags == (D_CLI_PROGRAM_RESPONSE_FILES |
                                       D_CLI_PROGRAM_PARSER_HELP    |
                                       D_CLI_PROGRAM_PLAIN_ERRORS   |
                                       D_CLI_PROGRAM_ABBREVIATIONS  |
                                       D_CLI_PROGRAM_EDITS_TO_OUTPUT)) ),
                          "S05",
                          "a host's flags that shape what is read and written, "
                          "and no others");

    host.flags = D_CLI_PROGRAM_RESPONSE_FILES;

    uint32_t reading = 0u;
    held =
        ( (D_TESTS_CLI_CHECK(
               ( (d_internal_cli_module_reading(&host,
                                                0u,
                                                &flags,
                                                &reading) == D_ARG_OK)  &&
                 (flags == D_CLI_PROGRAM_RESPONSE_FILES)                &&
                 ((reading & D_ARG_PARSER_RESPONSE_FILES) == 0u) ),
               "S09",
               "the host's response files said, and not read "
               "again")) &&
          (held) );

    host.flags = D_CLI_PROGRAM_PLAIN_ERRORS;
    held       =
        ( (D_TESTS_CLI_CHECK(( (d_internal_cli_module_flags(
                                    &host,
                                    D_CLI_PROGRAM_COMMANDS,
                                    &flags) == D_ARG_OK) &&
                               (flags == (D_CLI_PROGRAM_COMMANDS |
                                          D_CLI_PROGRAM_PLAIN_ERRORS)) ),
                             "S06",
                             "the host's joined to the module's own")) &&
          (held) );

    host.size = (uint32_t)D_CLI_PLUGIN_HOST_FIRST_SIZE;
    held      =
        ( (D_TESTS_CLI_CHECK(( (d_internal_cli_module_flags(
                                    &host,
                                    0u,
                                    &flags) == D_ARG_OK) &&
                               (flags == 0u) ),
                             "S07",
                             "a record of the first size: taken, its flags not "
                             "read")) &&
          (held) );

    host.size = (uint32_t)D_CLI_PLUGIN_HOST_FIRST_SIZE - 1u;

    return ( (D_TESTS_CLI_CHECK(d_internal_cli_module_flags(
                                  &host,
                                  0u,
                                  &flags) == D_ARG_ERROR_BAD_ARGUMENT,
                                "S08",
                                "a record shorter than the first")) &&
             (held) );
}

/*
d_tests_cli_plugin_module_side
  The host's verbosity is where `-v` counts from, and `-q` still silences; its
colour holds until the module's own `--color`; a host that is not one is
refused; and the host's flags that shape what is written are the module's too,
where its record has them.
  Tests the following:
  - S01: the host's verbosity and colour, and the module's own
  - makes a module's program from a host, parses a command line with it, and
    gives back the verbosity and colour it came to
  - the hosts a module's program refuses: of another interface, with a record
    too short, with no program
  - the host's flags a module's program takes: those that shape what is read and
    written, and whether the host read response files, joined to its own, and no
    others; none from a record of the first size, which has none, and which is
    still accepted; a record shorter than that refused; and the host's response
    files said by the module, never read by it again
*/
bool
d_tests_cli_plugin_module_side(void)
{
    struct dj_cli_plugin_host host = {0};

    memset(&host,
           0,
           sizeof(host));
    host.abi       = D_CLI_PLUGIN_ABI;
    host.size      = (uint32_t)sizeof(host);
    host.program   = "prog";
    host.version   = "1.2";
    host.command   = "prog gui";
    host.verbosity = 2;
    host.colour    = (int)D_CLI_COLOUR_ALWAYS;

    int  verbosity = 0;
    int  colour    = 0;
    bool held      = true;
    held = ( (D_TESTS_CLI_CHECK(
                ( (d_internal_cli_module_with(&host,
                                              "prog-gui",
                                              &verbosity,
                                              &colour) == D_ARG_OK)  &&
                  (verbosity == 2)                                   &&
                  (colour == (int)D_CLI_COLOUR_ALWAYS)               &&
                  (d_internal_cli_module_with(&host,
                                              "prog-gui -v",
                                              &verbosity,
                                              &colour) == D_ARG_OK)  &&
                  (verbosity == 3)                                   &&
                  (d_internal_cli_module_with(&host,
                                              "prog-gui -q --color=never",
                                              &verbosity,
                                              &colour) == D_ARG_OK)  &&
                  (verbosity == -1)                                  &&
                  (colour == (int)D_CLI_COLOUR_NEVER) ),
                "S01",
                "the host's verbosity and colour, and the module's own")) &&
             (held) );

    held = ( (d_internal_cli_module_refused(&host)) &&
             (held) );

    return ( (d_internal_cli_module_styles(&host)) &&
             (held) );
}


//==============================================================================
// 8.  SETTINGS
//==============================================================================

/**
 * @brief Runs a host on a command line and compares its status, what it
 *        wrote to standard output, and its error output - whole, or the
 *        start of it.
 *
 * @param[in] _tag     the case's tag.
 * @param[in] _make    the host's fixture.
 * @param[in] _line    the command line.
 * @param[in] _status  the status the run must give.
 * @param[in] _err     what the error output must hold, or begin with.
 * @param[in] _whole   whether it must hold that and no more.
 * @return whether it held.
 */
static
bool
d_internal_cli_setting_case(
    const char*          _tag,
    dj_tests_cli_make_fn _make,
    const char*          _line,
    int                  _status,
    const char*          _err,
    bool                 _whole
)
{
    struct dj_arg_buffer out    = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer err    = D_ARG_BUFFER_INIT;
    int                  status = -1;
    const bool           ran    = d_internal_cli_host_run(_line,
                                                          _make,
                                                          &status,
                                                          &out,
                                                          &err);
    const size_t         length = strlen(_err);
    const char* const    said   = (err.data != NULL) ? err.data : "";
    const bool           held   = ( (ran)                       &&
                                    (status == _status)         &&
                                    (out.length == 0u)          &&
                                    (err.length >= length)      &&
                                    ( (!_whole) ||
                                      (err.length == length) )  &&
                                    (strncmp(said,
                                             _err,
                                             length) == 0) );

    // a case that failed: said
    if (!D_TEST_EXPECT(held))
    {
        (void)D_TEST_NOTE("[%s] status %d, err: %s",
                          _tag,
                          status,
                          said);
    }

    (void)remove("report.txt");
    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    return D_TESTS_CLI_CHECK(held,
                             _tag,
                             "the status, and what the host said");
}

/**
 * @brief A module of another version: refused as the build says, unless
 *        the program is told otherwise; loaded with a warning where it is
 *        told to, silent under `-q`; one of its own version without one;
 *        and one of another interface refused whatever it is told.
 *
 * @return whether every case held.
 */
static
bool
d_internal_cli_setting_versions(void)
{
    char path[D_TESTS_CLI_PATH_MAX] = {0};

    (void)d_internal_cli_probe_path("old",
                                    path,
                                    sizeof(path));

    char refused[D_TESTS_CLI_PATH_MAX + 128u] = {0};

    (void)snprintf(refused,
                   sizeof(refused),
                   "prog: error: cannot load '%s': it belongs to prog 0.9, "
                   "and this is prog 1.2\n",
                   path);

    char warned[D_TESTS_CLI_PATH_MAX + 128u] = {0};

    (void)snprintf(warned,
                   sizeof(warned),
                   "prog: warning: '%s' belongs to prog 0.9, and this is "
                   "prog 1.2; loading it all the same\n",
                   path);

    char abi[D_TESTS_CLI_PATH_MAX + 128u] = {0};

    (void)snprintf(abi,
                   sizeof(abi),
                   "prog: error: cannot load '%s': it was built for plugin "
                   "interface 99, and this program takes 1\n",
                   d_internal_cli_probe_path("abi",
                                             path,
                                             sizeof(path)));

#if (D_INTERNAL_CLI_PLUGIN_STRICT_VERSION == 1)
    bool held = d_internal_cli_setting_case("Z01",
                                            d_internal_cli_make_host,
                                            "prog old report.txt 4",
                                            D_CLI_EXIT_TROUBLE,
                                            refused,
                                            true);
#else
    bool held = d_internal_cli_setting_case("Z01",
                                            d_internal_cli_make_host,
                                            "prog old report.txt 4",
                                            4,
                                            warned,
                                            true);
#endif

    held = ( (d_internal_cli_setting_case("Z02",
                                          d_internal_cli_make_lenient,
                                          "prog old report.txt 4",
                                          4,
                                          warned,
                                          true)) &&
             (held) );
    held = ( (d_internal_cli_setting_case("Z03",
                                          d_internal_cli_make_lenient,
                                          "prog -q old report.txt 4",
                                          4,
                                          "",
                                          true)) &&
             (held) );
    held = ( (d_internal_cli_setting_case("Z04",
                                          d_internal_cli_make_lenient,
                                          "prog probe report.txt 5",
                                          5,
                                          "",
                                          true)) &&
             (held) );
    held = ( (d_internal_cli_setting_case("Z05",
                                          d_internal_cli_make_lenient,
                                          "prog abi",
                                          D_CLI_EXIT_TROUBLE,
                                          abi,
                                          true)) &&
             (held) );

    return ( (d_internal_cli_setting_case("Z06",
                                          d_internal_cli_make_strict,
                                          "prog old report.txt 4",
                                          D_CLI_EXIT_TROUBLE,
                                          refused,
                                          true)) &&
             (held) );
}

/**
 * @brief Directories a run names: looked in first, so that a module is
 *        found there with the variable naming nowhere; said first among
 *        the places looked in; what `--version -v` says, found as a run
 *        finds it; and the setting's own contract.
 *
 * @return whether every case held.
 */
static
bool
d_internal_cli_setting_path(void)
{
    // the runner's modules, looked in last where the build reads the
    // variable
    const char* const last = (D_INTERNAL_CLI_PLUGIN_VARIABLE == 1)
                             ? dj_internal_tests_cli_modules
                             : NULL;
    char              missing[D_TESTS_CLI_PATH_MAX + 256u] = {0};

    (void)snprintf(missing,
                   sizeof(missing),
                   "prog: error: 'missing' is not installed: "
                   D_TESTS_CLI_MODULE("prog-missing") " was not found\n"
                   "prog: note: looked in a\n"
                   "prog: note: looked in b\n"
                   "%s%s%s",
                   (last != NULL) ? "prog: note: looked in " : "",
                   (last != NULL) ? last : "",
                   (last != NULL) ? "\n" : "");

    char version[D_TESTS_CLI_PATH_MAX + 64u] = {0};
    char path[D_TESTS_CLI_PATH_MAX]          = {0};

    (void)snprintf(version,
                   sizeof(version),
                   "probe module: %s\n",
                   d_internal_cli_probe_path("probe",
                                             path,
                                             sizeof(path)));

    bool held = d_internal_cli_setting_case("Z07",
                                            d_internal_cli_make_told,
                                            "prog probe report.txt 6",
                                            6,
                                            "",
                                            true);

    held = ( (d_internal_cli_setting_case("Z08",
                                          d_internal_cli_make_elsewhere,
                                          "prog missing",
                                          D_CLI_EXIT_TROUBLE,
                                          missing,
                                          false)) &&
             (held) );

    // what the version says, the variable unset: found as told
    struct dj_arg_buffer  out     = D_ARG_BUFFER_INIT;
    struct dj_arg_buffer  err     = D_ARG_BUFFER_INIT;
    int                   said    = -1;
    const char* const     argv[]  = { "prog", "--version", "-v", NULL };
    struct dj_cli_program program = {0};
    struct dj_arg_parser  parser  = {0};

    // made: run
    if (d_tests_cli_start(&program,
                          &parser,
                          d_internal_cli_make_told,
                          &out,
                          &err))
    {
        said = d_cli_program_run(&program,
                                 3,
                                 argv);
        d_tests_cli_finish(&program,
                           &parser);
    }

    held = ( (D_TESTS_CLI_CHECK(
                ( (said == D_CLI_EXIT_OK)  &&
                  (out.data != NULL)       &&
                  (strstr(out.data,
                          version) != NULL) ),
                "Z09",
                "--version -v finds a module as a run is told to")) &&
             (held) );
    d_arg_buffer_release(&out);
    d_arg_buffer_release(&err);

    return held;
}

/**
 * @brief The settings' own contract: the list copied, cleared by NULL or an
 *        empty list, refused for no program; an unknown version rule the
 *        build's.
 *
 * @return whether every check held.
 */
static
bool
d_internal_cli_setting_contract(void)
{
    struct dj_cli_program program = {0};

    memset(&program,
           0,
           sizeof(program));

    char list[] = "x";
    bool kept   = (d_cli_program_set_plugin_path(&program,
                                                 list) == D_ARG_OK);

    list[0] = 'y';
    kept    = ( (kept)                                             &&
                (program.plugin_path != NULL)                      &&
                (strcmp(program.plugin_path,
                        "x") == 0)                                 &&
                (d_cli_program_set_plugin_path(&program,
                                               "") == D_ARG_OK)    &&
                (program.plugin_path == NULL)                      &&
                (d_cli_program_set_plugin_path(&program,
                                               "z") == D_ARG_OK)   &&
                (d_cli_program_set_plugin_path(&program,
                                               NULL) == D_ARG_OK)  &&
                (program.plugin_path == NULL)                      &&
                (d_cli_program_set_plugin_path(NULL,
                                               "x") ==
                 D_ARG_ERROR_BAD_ARGUMENT) );
    d_cli_program_set_plugin_versions(&program,
                                      (int)D_CLI_PLUGIN_VERSIONS_WARN);
    kept = ( (kept) &&
             (program.plugin_versions == (int)D_CLI_PLUGIN_VERSIONS_WARN) );
    d_cli_program_set_plugin_versions(&program,
                                      99);
    kept = ( (kept) &&
             (program.plugin_versions == (int)D_CLI_PLUGIN_VERSIONS_DEFAULT) );
    d_cli_program_set_plugin_versions(NULL,
                                      (int)D_CLI_PLUGIN_VERSIONS_WARN);
    (void)d_cli_program_set_plugin_path(&program,
                                        NULL);

    return D_TESTS_CLI_CHECK(kept,
                             "Z10",
                             "the settings copied, cleared and kept to "
                             "their values");
}

/*
d_tests_cli_plugin_settings
  What a program is told for its runs, over what the build says: the versions it
takes, and where it looks first.
  Tests the following:
  - Z01: the scratch directory could not be made
  - A module of another version: refused as the build says, unless the program
    is told otherwise; loaded with a warning where it is told to, silent under
    `-q`; one of its own version without one; and one of another interface
    refused whatever it is told
  - directories a run names: looked in first, so that a module is found there
    with the variable naming nowhere; said first among the places looked in;
    what `--version -v` says, found as a run finds it; and the setting's own
    contract
  - the settings' own contract: the list copied, cleared by NULL or an empty
    list, refused for no program; an unknown version rule the build's
*/
bool
d_tests_cli_plugin_settings(void)
{
    struct dj_tests_arg_files files = {0};
    bool                      held  = d_tests_arg_files_enter(&files);

    // a scratch directory for the probe's reports
    if (!D_TESTS_CLI_CHECK(held,
                           "Z01",
                           "the scratch directory could not be made"))
    {
        return false;
    }

    held = d_internal_cli_setting_versions();
    held = ( (d_internal_cli_setting_path()) &&
             (held) );
    held = ( (d_internal_cli_setting_contract()) &&
             (held) );
    d_tests_arg_files_leave(&files);

    return held;
}


//==============================================================================
// 9.  NULLS
//==============================================================================

/*
d_tests_cli_plugin_nulls
  A status, NULL or nothing for every pointer the calls need and were not given.
  Tests the following:
  - N01: a status or NULL for what the calls were not given
*/
bool
d_tests_cli_plugin_nulls(void)
{
    struct dj_cli_plugin_host host = {0};

    memset(&host,
           0,
           sizeof(host));
    host.abi     = D_CLI_PLUGIN_ABI;
    host.size    = (uint32_t)sizeof(host);
    host.program = "prog";
    d_cli_module_unload(NULL);

    struct dj_cli_module module = D_CLI_MODULE_INIT;

    d_cli_module_unload(&module);

    struct dj_arg_buffer found  = D_ARG_BUFFER_INIT;
    struct dj_arg_parser parser = {0};

    return D_TESTS_CLI_CHECK(
               ( (d_cli_plugin_find(NULL,
                                    "gui",
                                    NULL,
                                    &found,
                                    NULL) == D_ARG_ERROR_BAD_ARGUMENT)        &&
                 (d_cli_plugin_find("prog",
                                    NULL,
                                    NULL,
                                    &found,
                                    NULL) == D_ARG_ERROR_BAD_ARGUMENT)        &&
                 (d_cli_plugin_find("prog",
                                    "gui",
                                    NULL,
                                    NULL,
                                    NULL) == D_ARG_ERROR_BAD_ARGUMENT)        &&
                 (d_cli_module_load(NULL,
                                    "x",
                                    "prog",
                                    NULL,
                                    NULL) == D_ARG_ERROR_BAD_ARGUMENT)        &&
                 (d_cli_module_load(&module,
                                    NULL,
                                    "prog",
                                    NULL,
                                    NULL) == D_ARG_ERROR_BAD_ARGUMENT)        &&
                 (d_cli_module_load(&module,
                                    "x",
                                    NULL,
                                    NULL,
                                    NULL) == D_ARG_ERROR_BAD_ARGUMENT)        &&
                 (d_cli_program_add_plugin(NULL,
                                           NULL,
                                           "gui",
                                           "x") == NULL)                      &&
                 (d_cli_program_init_plugin(NULL,
                                            &parser,
                                            &host,
                                            0u) == D_ARG_ERROR_BAD_ARGUMENT)  &&
                 (d_cli_program_init_plugin(NULL,
                                            &parser,
                                            NULL,
                                            0u) == D_ARG_ERROR_BAD_ARGUMENT) ),
               "N01",
               "a status or NULL for what the calls were not given");
}


//==============================================================================
// THE SUITE
//==============================================================================

// dj_tests_cli_plugin
//   constant: the suite's sections, in the order they run; loading and
// running modules where the kit has a loader.
const struct dj_test_case_spec dj_tests_cli_plugin[] =
{
    { "cli_plugin_executable",
      "the runner's own file, by absolute path",
      d_tests_cli_plugin_executable, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_plugin_finding",
      "modules found by the list and by the program's file",
      d_tests_cli_plugin_finding, 0, NULL, NULL, __FILE__, __LINE__ },
#if (D_INTERNAL_CLI_PLUGINS == 1)
    { "cli_plugin_loading",
      "probes taken and refused, with the system's words",
      d_tests_cli_plugin_loading, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_plugin_running",
      "modules run through the host, and refused",
      d_tests_cli_plugin_running, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_plugin_kit",
      "a kit module's work, notes, help, failures and version",
      d_tests_cli_plugin_kit, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_plugin_settings",
      "the versions a program takes, and where it looks",
      d_tests_cli_plugin_settings, 0, NULL, NULL, __FILE__, __LINE__ },
#endif
    { "cli_plugin_version",
      "the host's --version, plain and verbose",
      d_tests_cli_plugin_version, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_plugin_module_side",
      "a module's program under its host's verbosity",
      d_tests_cli_plugin_module_side, 0, NULL, NULL, __FILE__, __LINE__ },
    { "cli_plugin_nulls",
      "every pointer not given",
      d_tests_cli_plugin_nulls, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_tests_cli_plugin_block
//   constant: dj_tests_cli_plugin as a block of the C face's spec form.
const struct dj_test_block_spec dj_tests_cli_plugin_block =
{
    "plugin",
    "the modules the kit loads (cli_plugin.c)",
    dj_tests_cli_plugin,
    sizeof(dj_tests_cli_plugin) / sizeof(dj_tests_cli_plugin[0]),
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

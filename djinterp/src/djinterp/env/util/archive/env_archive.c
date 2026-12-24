/*******************************************************************************
* djinterp [env]                                                   env_archive.c
*
*   Runtime implementations for the query declarations in env_archive.h. The
* notable one is d_env_archive_has_tool, a cross-platform PATH probe used to
* confirm an external archiver (e.g. "rar", "7z", "tar") is present before the
* archive layer shells out to it. The OS split is driven by the env.h flags.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/env/util/archive/env_archive.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "../../../../../inc/djinterp/env/util/archive/env_archive.h"  // corresponding header
#include "../../../../../inc/djinterp/env/util/compress/env_compress_link.h"  // link requests
// std
#include <stdio.h>   // printf
#include <stdlib.h>  // getenv, or _dupenv_s and free (the Microsoft runtime)
#include <string.h>  // memcpy, strchr, strlen
#if D_INTERNAL_ENV_ARCHIVE_OS_WINDOWS
    #include <io.h>        // _access
    #include <sys/stat.h>  // _stat
#elif !D_INTERNAL_ENV_ARCHIVE_OS_WASM_HOST
    #include <sys/stat.h>  // stat, S_ISREG
    #include <unistd.h>    // access, X_OK
#endif


// The three the tool probe (d_env_archive_has_tool) uses. They live here, not
// in env_archive.h, whose includers need none of them (decision 122).

// D_INTERNAL_ENV_ARCHIVE_ACCESS
//   macro (internal): 0 when the path p names a file the process may execute.
// A WebAssembly module whose only system is its host can run no program, so
// its test finds none.

// D_INTERNAL_ENV_ARCHIVE_PATH_SEP
//   constant (internal): the character that separates PATH's directories.

// D_INTERNAL_ENV_ARCHIVE_DIR_SEP
//   constant (internal): the character that separates a path's directories.
#if D_INTERNAL_ENV_ARCHIVE_OS_WINDOWS
    #define D_INTERNAL_ENV_ARCHIVE_ACCESS(p)  _access((p), 0)
    // D_INTERNAL_ENV_ARCHIVE_PATH_SEP
    //   constant: the separator between PATH's entries, as a char.
    #define D_INTERNAL_ENV_ARCHIVE_PATH_SEP   ';'
    // D_INTERNAL_ENV_ARCHIVE_DIR_SEP
    //   constant: the platform's directory separator, as a char.
    #define D_INTERNAL_ENV_ARCHIVE_DIR_SEP    '\\'
#elif D_INTERNAL_ENV_ARCHIVE_OS_WASM_HOST
    // D_INTERNAL_ENV_ARCHIVE_ACCESS
    //   macro: 0 if the program at path p exists (and, off Windows, can be
    // run); -1 where neither can be asked.
    #define D_INTERNAL_ENV_ARCHIVE_ACCESS(p)  ((void)(p), -1)
    // D_INTERNAL_ENV_ARCHIVE_PATH_SEP
    //   constant: the separator between PATH's entries, as a char.
    #define D_INTERNAL_ENV_ARCHIVE_PATH_SEP   ':'
    // D_INTERNAL_ENV_ARCHIVE_DIR_SEP
    //   constant: the platform's directory separator, as a char.
    #define D_INTERNAL_ENV_ARCHIVE_DIR_SEP    '/'
#else
    // D_INTERNAL_ENV_ARCHIVE_ACCESS
    //   macro: 0 if the program at path p exists (and, off Windows, can be
    // run); -1 where neither can be asked.
    #define D_INTERNAL_ENV_ARCHIVE_ACCESS(p)  access((p), X_OK)
    // D_INTERNAL_ENV_ARCHIVE_PATH_SEP
    //   constant: the separator between PATH's entries, as a char.
    #define D_INTERNAL_ENV_ARCHIVE_PATH_SEP   ':'
    // D_INTERNAL_ENV_ARCHIVE_DIR_SEP
    //   constant: the platform's directory separator, as a char.
    #define D_INTERNAL_ENV_ARCHIVE_DIR_SEP    '/'
#endif

/*
d_env_archive_backend_name
  A switch over the identifiers; an unknown one reads "none".
*/
const char*
d_env_archive_backend_name(
    int _backend
)
{
    switch (_backend)
    {
        case D_ENV_ARCHIVE_BACKEND_LIBARCHIVE: return "libarchive";
        case D_ENV_ARCHIVE_BACKEND_LIBZIP:     return "libzip";
        case D_ENV_ARCHIVE_BACKEND_MINIZIP_NG: return "minizip-ng";
        case D_ENV_ARCHIVE_BACKEND_MINIZIP:    return "minizip";
        case D_ENV_ARCHIVE_BACKEND_MINIZ:      return "miniz";
        case D_ENV_ARCHIVE_BACKEND_LIBTAR:     return "libtar";
        case D_ENV_ARCHIVE_BACKEND_LZMA_SDK:   return "lzma-sdk";
        case D_ENV_ARCHIVE_BACKEND_BIT7Z:      return "bit7z";
        case D_ENV_ARCHIVE_BACKEND_UNRAR:      return "unrar";
        case D_ENV_ARCHIVE_BACKEND_RAR_TOOL:   return "rar-tool";
        case D_ENV_ARCHIVE_BACKEND_BUILTIN:    return "builtin";
        case D_ENV_ARCHIVE_BACKEND_NONE:       return "none";
        default:                               return "none";
    }
}

/*
d_env_archive_libarchive_runtime_version
  libarchive's own archive_version_string where the build has libarchive.
*/
const char*
d_env_archive_libarchive_runtime_version(void)
{
#if D_ENV_ARCHIVE_HAVE_LIBARCHIVE
    return archive_version_string();
#else
    return "unavailable";
#endif
}

/**
 * @brief Says whether a path is a program: a file, and one the process may
 *        execute. A directory passes the second test alone, being searched
 *        with the same permission.
 *
 * @param[in] _path  the path.
 * @return 1 when it is, 0 when it is not or can't be asked.
 */
static
int
internal_tool_runs(
    const char* _path
)
{
#if D_INTERNAL_ENV_ARCHIVE_OS_WINDOWS
    struct _stat status;

    return ( (D_INTERNAL_ENV_ARCHIVE_ACCESS(_path) == 0)  &&
             (_stat(_path,
                    &status) == 0)                        &&
             ((status.st_mode & _S_IFMT) == _S_IFREG) ) ? 1 : 0;
#elif D_INTERNAL_ENV_ARCHIVE_OS_WASM_HOST
    return (D_INTERNAL_ENV_ARCHIVE_ACCESS(_path) == 0) ? 1 : 0;
#else
    struct stat status;

    return ( (D_INTERNAL_ENV_ARCHIVE_ACCESS(_path) == 0)  &&
             (stat(_path,
                   &status) == 0)                         &&
             S_ISREG(status.st_mode) ) ? 1 : 0;
#endif
}

/**
 * @brief Says whether a directory holds the named file, with a suffix if one is
 *        given.
 *
 * @param[in] _dir      the directory, not terminated.
 * @param[in] _dir_len  its length.
 * @param[in] _tool     the file name.
 * @param[in] _suffix   a suffix to add, such as ".exe", or NULL.
 * @return 1 when the joined path names a file the process may execute, 0 when
 *         it does not or the path would not fit 2048 bytes.
 */
static
int
internal_tool_exists_at(
    const char* _dir,
    size_t      _dir_len,
    const char* _tool,
    const char* _suffix
)
{
    const size_t tool_len = strlen(_tool);
    const size_t suf_len  = _suffix ? strlen(_suffix) : 0u;
    // dir + separator + tool + suffix + NUL
    const size_t need     = _dir_len + 1u + tool_len + suf_len + 1u;
    char         path[2048];  // filled before it is read

    if (need > sizeof(path))
    {
        return 0;
    }

    memcpy(path,
           _dir,
           _dir_len);
    path[_dir_len] = D_INTERNAL_ENV_ARCHIVE_DIR_SEP;
    memcpy(path + _dir_len + 1u,
           _tool,
           tool_len);

    if (suf_len > 0u)
    {
        memcpy(path + _dir_len + 1u + tool_len,
               _suffix,
               suf_len);
    }

    path[_dir_len + 1u + tool_len + suf_len] = '\0';

    return internal_tool_runs(path);
}

/**
 * @brief Walks a PATH list for a directory that holds the named executable.
 *
 * @param[in] _path_env   the PATH list, its directories separated as the
 *                        platform has it.
 * @param[in] _tool_name  the executable's name.
 * @return 1 when a directory holds it, 0 when none does.
 *
 * On Windows the bare name is tried, then .exe, .com and .bat.
 */
static
int
internal_tool_on_path(
    const char* _path_env,
    const char* _tool_name
)
{
    const char* cursor = _path_env;

    while (*cursor != '\0')
    {
        const char* end = strchr(cursor,
                                 D_INTERNAL_ENV_ARCHIVE_PATH_SEP);
        size_t      len = (end != NULL) ? (size_t)(end - cursor)
                                        : strlen(cursor);

        if (len > 0u)
        {
#if D_INTERNAL_ENV_ARCHIVE_OS_WINDOWS
            // try bare name, then .exe / .com / .bat
            if (internal_tool_exists_at(cursor,
                                        len,
                                        _tool_name,
                                        NULL)    ||
                internal_tool_exists_at(cursor,
                                        len,
                                        _tool_name,
                                        ".exe")  ||
                internal_tool_exists_at(cursor,
                                        len,
                                        _tool_name,
                                        ".com")  ||
                internal_tool_exists_at(cursor,
                                        len,
                                        _tool_name,
                                        ".bat"))
            {
                return 1;
            }
#else
            if (internal_tool_exists_at(cursor,
                                        len,
                                        _tool_name,
                                        NULL))
            {
                return 1;
            }
#endif
        }

        if (end == NULL)
        {
            break;
        }

        cursor = end + 1;
    }

    return 0;
}

/*
d_env_archive_has_tool
  A name with a separator is tested as it is; otherwise each PATH directory is
tried, on Windows with .exe, .com and .bat too. The Microsoft runtime deprecates
getenv, an error under /sdl, so there PATH is read through _dupenv_s's copy, as
the argument parser reads a variable.
*/
int
d_env_archive_has_tool(
    const char* _tool_name
)
{
    if ( (_tool_name == NULL) ||
         (_tool_name[0] == '\0') )
    {
        return 0;
    }

    // an explicit path (contains a separator) is tested directly
    if ( (strchr(_tool_name,
                 '/') != NULL) ||
         (strchr(_tool_name,
                 '\\') != NULL) )
    {
        return internal_tool_runs(_tool_name);
    }

#if D_ENV_COMPILER_MSVC_FAMILY
    {
        char*  path_env = NULL;
        size_t length   = 0u;
        int    found    = 0;

        if ( (_dupenv_s(&path_env,
                        &length,
                        "PATH") != 0) ||
             (path_env == NULL) )
        {
            return 0;
        }

        found = internal_tool_on_path(path_env,
                                      _tool_name);
        free(path_env);

        return found;
    }
#else
    {
        const char* path_env = getenv("PATH");

        return (path_env != NULL) ? internal_tool_on_path(path_env,
                                                          _tool_name)
                                  : 0;
    }
#endif
}

/*
d_env_archive_print_info
  One line for each backend, the tools found on PATH, then the read and write
matrix.
*/
void
d_env_archive_print_info(void)
{
    printf("djinterp archive backends:\n");

    printf("  libarchive : %s",
           D_ENV_ARCHIVE_HAVE_LIBARCHIVE ? "yes" : "no");
#if D_ENV_ARCHIVE_HAVE_LIBARCHIVE
    printf(" (runtime %s)",
           d_env_archive_libarchive_runtime_version());
#endif
    printf("\n");

    printf("  libzip     : %s\n",
           D_ENV_ARCHIVE_HAVE_LIBZIP ? "yes" : "no");
    printf("  minizip    : %s\n",
           D_ENV_ARCHIVE_HAVE_MINIZIP ? "yes" : "no");
    printf("  libtar     : %s\n",
           D_ENV_ARCHIVE_HAVE_LIBTAR ? "yes" : "no");
    printf("  lzma-sdk   : %s\n",
           D_ENV_ARCHIVE_HAVE_LZMA_SDK ? "yes" : "no");
    printf("  bit7z      : %s\n",
           D_ENV_ARCHIVE_HAVE_BIT7Z ? "yes" : "no");
    printf("  unrar lib  : %s\n",
           D_ENV_ARCHIVE_HAVE_UNRAR ? "yes" : "no");
    printf("  builtin tar/zip: %s / %s\n",
           D_ENV_ARCHIVE_HAVE_BUILTIN_TAR ? "yes" : "no",
           D_ENV_ARCHIVE_HAVE_BUILTIN_ZIP ? "yes" : "no");

    printf("  tools on PATH: rar=%d unrar=%d 7z=%d tar=%d\n",
           d_env_archive_has_tool("rar"),
           d_env_archive_has_tool("unrar"),
           d_env_archive_has_tool("7z"),
           d_env_archive_has_tool("tar"));

    printf("  zip   : read=%d write=%d\n",
           D_ENV_ARCHIVE_CAN_READ_ZIP,
           D_ENV_ARCHIVE_CAN_WRITE_ZIP);
    printf("  tar   : read=%d write=%d\n",
           D_ENV_ARCHIVE_CAN_READ_TAR,
           D_ENV_ARCHIVE_CAN_WRITE_TAR);
    printf("  gz    : read=%d write=%d\n",
           D_ENV_ARCHIVE_CAN_READ_GZ,
           D_ENV_ARCHIVE_CAN_WRITE_GZ);
    printf("  tar.gz: write=%d\n",
           D_ENV_ARCHIVE_CAN_WRITE_TGZ);
    printf("  7z    : read=%d write=%d\n",
           D_ENV_ARCHIVE_CAN_READ_7Z,
           D_ENV_ARCHIVE_CAN_WRITE_7Z);
    printf("  rar   : read=%d write=%d\n",
           D_ENV_ARCHIVE_CAN_READ_RAR,
           D_ENV_ARCHIVE_CAN_WRITE_RAR);

    return;
}

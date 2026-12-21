/*******************************************************************************
* djinterp [dynload]                                     dynload_tests_support.c
*
*   The suite's fixtures: its private directory, placing and signing the
* fixture's variants there, loaders over it, and reading what the process
* has mapped.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/dynload_tests_support.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

// POSIX only: the build makes this suite off Windows alone
#if !defined(_WIN32)

// std
#include <stdio.h>   // fopen, fread, fwrite, fgets, snprintf
#include <stdlib.h>  // free, mkdtemp, realloc, realpath
#include <string.h>  // memset, strcmp, strlen, strrchr, strstr
// posix
#include <dirent.h>     // opendir, readdir, closedir
#include <sys/stat.h>   // stat, lstat, chmod, S_IS*
#include <unistd.h>     // unlink, rmdir, geteuid
// djinterp
#include "./dynload_tests.h"  // the suite

#ifndef D_TESTS_DYNLOAD_WORK
    #define D_TESTS_DYNLOAD_WORK "."
#endif

#ifndef D_TESTS_DYNLOAD_MODULES
    #define D_TESTS_DYNLOAD_MODULES "."
#endif

#ifndef D_TESTS_DYNLOAD_BUILT_SUFFIX
    #define D_TESTS_DYNLOAD_BUILT_SUFFIX D_ENV_DYNLOAD_SUFFIX
#endif

/**
 * @brief The host's log: counts "init" and "fini", and anything else as
 *        wrong.
 *
 * @param[in] _context  the environment.
 * @param[in] _level    unused.
 * @param[in] _module   unused.
 * @param[in] _text     the line.
 */
static void
d_tests_dynload_log(
    void*       _context,
    uint32_t    _level,
    const char* _module,
    const char* _text
)
{
    struct dj_tests_dynload_env* env = (struct dj_tests_dynload_env*)_context;

    (void)_level;
    (void)_module;

    if (strcmp(_text, "init") == 0)
    {
        env->inits += 1u;
    }
    else if (strcmp(_text, "fini") == 0)
    {
        env->finis += 1u;
    }
    else
    {
        env->wrong += 1u;
    }

    return;
}

/*
d_tests_dynload_env_open
  The keys are fixed, so that a failure can be repeated.
*/
bool
d_tests_dynload_env_open(
    struct dj_tests_dynload_env* _env
)
{
    memset(_env, 0, sizeof(*_env));

    if (snprintf(_env->dir, sizeof(_env->dir), "%s/dynload_tests_XXXXXX",
                 D_TESTS_DYNLOAD_WORK) >= (int)sizeof(_env->dir))
    {
        return false;
    }

    if (!mkdtemp(_env->dir))
    {
        _env->dir[0] = '\0';

        return false;
    }

    (void)chmod(_env->dir, 0700);

    // as the system's loader will name it, links resolved
    char* real = realpath(_env->dir, NULL);

    if (real)
    {
        (void)snprintf(_env->dir, sizeof(_env->dir), "%s", real);
        free(real);
    }

    memset(_env->seed, 0x5A, sizeof(_env->seed));
    memset(_env->other_seed, 0xA5, sizeof(_env->other_seed));
    _env->keys[0].name = "suite";
    (void)d_crypto_ed25519_public(_env->seed, _env->keys[0].key);

    _env->host.abi      = D_DYNLOAD_ABI;
    _env->host.size     = (uint32_t)sizeof(_env->host);
    _env->host.version  = "test";
    _env->host.platform = D_ENV_DYNLOAD_PLATFORM;
    _env->host.context  = _env;
    _env->host.log      = d_tests_dynload_log;

    return true;
}

/**
 * @brief Removes a directory's entries, and the directory.
 *
 * @param[in] _dir    the directory.
 * @param[in] _depth  how many levels of subdirectories to go into.
 */
static void
d_tests_dynload_remove(
    const char* _dir,
    int         _depth
)
{
    DIR*           listing = opendir(_dir);
    struct dirent* entry;
    char           path[1024];
    struct stat    info;

    if (listing)
    {
        while ((entry = readdir(listing)) != NULL)
        {
            if ( (strcmp(entry->d_name, ".") == 0) ||
                 (strcmp(entry->d_name, "..") == 0) )
            {
                continue;
            }

            if (snprintf(path, sizeof(path), "%s/%s", _dir, entry->d_name) >=
                (int)sizeof(path))
            {
                continue;
            }

            if ( (lstat(path, &info) == 0)  &&
                 (S_ISDIR(info.st_mode))    &&
                 (_depth > 0) )
            {
                (void)chmod(path, 0700);
                d_tests_dynload_remove(path, _depth - 1);
            }
            else
            {
                (void)unlink(path);
            }
        }

        (void)closedir(listing);
    }

    (void)rmdir(_dir);

    return;
}

/*
d_tests_dynload_env_close
  Nothing is left behind, even after a failed test.
*/
void
d_tests_dynload_env_close(
    struct dj_tests_dynload_env* _env
)
{
    if (_env->dir[0] != '\0')
    {
        (void)chmod(_env->dir, 0700);
        d_tests_dynload_remove(_env->dir, 2);
        _env->dir[0] = '\0';
    }

    d_crypto_wipe(_env->seed, sizeof(_env->seed));
    d_crypto_wipe(_env->other_seed, sizeof(_env->other_seed));

    return;
}

/*
d_tests_dynload_path
  A path too long is cut; the suite's paths are short.
*/
const char*
d_tests_dynload_path(
    const struct dj_tests_dynload_env* _env,
    const char*                        _name,
    const char*                        _suffix,
    char*                              _out,
    size_t                             _size
)
{
    (void)snprintf(_out, _size, "%s/%s%s", _env->dir, _name,
                   _suffix ? _suffix : "");

    return _out;
}

/**
 * @brief Reads a whole file.
 *
 * @param[in]  _path  the file.
 * @param[out] _size  its size.
 * @return its bytes, to free; NULL where it cannot be read.
 */
static unsigned char*
d_tests_dynload_slurp(
    const char* _path,
    size_t*     _size
)
{
    FILE*          file = fopen(_path, "rb");
    unsigned char* data = NULL;
    size_t         room = 0;
    size_t         used = 0;

    if (!file)
    {
        return NULL;
    }

    for (;;)
    {
        if (used == room)
        {
            unsigned char* grown;

            room  = room ? room * 2u : 65536u;
            grown = (unsigned char*)realloc(data, room);

            if (!grown)
            {
                free(data);
                (void)fclose(file);

                return NULL;
            }

            data = grown;
        }

        const size_t got = fread(data + used, 1, room - used, file);

        used += got;

        if (got == 0)
        {
            break;
        }
    }

    (void)fclose(file);
    *_size = used;

    return data;
}

/**
 * @brief Writes a whole file, mode 0600.
 *
 * @param[in] _path  the file.
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return true when written.
 */
static bool
d_tests_dynload_spill(
    const char*          _path,
    const unsigned char* _data,
    size_t               _size
)
{
    FILE* file;

    (void)unlink(_path);
    file = fopen(_path, "wb");

    if (!file)
    {
        return false;
    }

    const bool written = (fwrite(_data, 1, _size, file) == _size);

    return (fclose(file) == 0)  &&
           written              &&
           (chmod(_path, 0600) == 0);
}

/*
d_tests_dynload_write
  A fresh file each time: an old one is unlinked first.
*/
bool
d_tests_dynload_write(
    const struct dj_tests_dynload_env* _env,
    const char*                        _file,
    const void*                        _data,
    size_t                             _size
)
{
    char path[1024];

    return d_tests_dynload_spill(d_tests_dynload_path(_env, _file, NULL, path,
                                                      sizeof(path)),
                                 (const unsigned char*)_data, _size);
}

/*
d_tests_dynload_poke
  Read, changed, written back whole.
*/
bool
d_tests_dynload_poke(
    const struct dj_tests_dynload_env* _env,
    const char*                        _file,
    size_t                             _offset,
    unsigned char                      _xor
)
{
    char           path[1024];
    size_t         size = 0;
    unsigned char* data;
    bool           done;

    data = d_tests_dynload_slurp(d_tests_dynload_path(_env, _file, NULL, path,
                                                      sizeof(path)),
                                 &size);

    if (!data)
    {
        return false;
    }

    if (_offset < size)
    {
        data[_offset] = (unsigned char)(data[_offset] ^ _xor);
        done = d_tests_dynload_spill(path, data, size);
    }
    else
    {
        unsigned char* grown = (unsigned char*)realloc(data, size + 1u);

        if (!grown)
        {
            free(data);

            return false;
        }

        data       = grown;
        data[size] = _xor;
        done       = d_tests_dynload_spill(path, data, size + 1u);
    }

    free(data);

    return done;
}

/*
d_tests_dynload_needle
  The memory file is named "djinterp-module", and the kernel shows it as
"/memfd:djinterp-module (deleted)".
*/
const char*
d_tests_dynload_needle(
    const struct dj_tests_dynload_env* _env,
    char*                              _out,
    size_t                             _size
)
{
    (void)snprintf(_out, _size, "%s",
                   (d_tests_dynload_method() == D_TESTS_DYNLOAD_METHOD_MEMORY)
                       ? "memfd:djinterp-module"
                       : _env->dir);

    return _out;
}

/*
d_tests_dynload_place
  A copy, not a link: the loader refuses links.
*/
bool
d_tests_dynload_place(
    const struct dj_tests_dynload_env* _env,
    const char*                        _variant,
    const char*                        _as
)
{
    char           from[1024];
    char           to[1024];
    size_t         size = 0;
    unsigned char* data;

    (void)snprintf(from, sizeof(from), "%s/%s%s", D_TESTS_DYNLOAD_MODULES,
                   _variant, D_TESTS_DYNLOAD_BUILT_SUFFIX);
    data = d_tests_dynload_slurp(from, &size);

    if (!data)
    {
        return false;
    }

    const bool placed =
        d_tests_dynload_spill(d_tests_dynload_path(_env, _as,
                                                   D_ENV_DYNLOAD_SUFFIX, to,
                                                   sizeof(to)),
                              data, size);

    free(data);

    return placed;
}

/*
d_tests_dynload_sign
  As dkey signs: the size and SHA-512 of the file as it is now.
*/
bool
d_tests_dynload_sign(
    const struct dj_tests_dynload_env* _env,
    const char*                        _as,
    const char*                        _name,
    const char*                        _version,
    const char*                        _platform,
    const unsigned char*               _seed
)
{
    struct dj_dynload_sig sig;
    char                  path[1024];
    char                  sig_path[1100];
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    size_t                length = 0;
    size_t                size   = 0;
    unsigned char*        data;

    data = d_tests_dynload_slurp(d_tests_dynload_path(_env, _as,
                                                      D_ENV_DYNLOAD_SUFFIX,
                                                      path, sizeof(path)),
                                 &size);

    if (!data)
    {
        return false;
    }

    memset(&sig, 0, sizeof(sig));
    (void)snprintf(sig.name, sizeof(sig.name), "%s", _name ? _name : _as);
    (void)snprintf(sig.version, sizeof(sig.version), "%s",
                   _version ? _version : "1.2.3");
    (void)snprintf(sig.platform, sizeof(sig.platform), "%s",
                   _platform ? _platform : D_ENV_DYNLOAD_PLATFORM);
    sig.abi  = D_DYNLOAD_ABI;
    sig.size = size;

    const int hashed = d_crypto_hash(NULL, D_CRYPTO_ALG_SHA512, data, size,
                                     sig.digest, sizeof(sig.digest));

    free(data);

    if ( (hashed != D_CRYPTO_STATUS_OK) ||
         (d_dynload_sig_write(NULL, &sig, _seed ? _seed : _env->seed, text,
                              sizeof(text), &length) !=
          D_DYNLOAD_STATUS_OK) )
    {
        return false;
    }

    (void)snprintf(sig_path, sizeof(sig_path), "%s%s", path,
                   D_ENV_DYNLOAD_SIGNATURE_SUFFIX);

    return d_tests_dynload_spill(sig_path, (const unsigned char*)text,
                                 length);
}

/*
d_tests_dynload_ready
  The common case: the variant as the name, signed rightly.
*/
bool
d_tests_dynload_ready(
    const struct dj_tests_dynload_env* _env,
    const char*                        _variant,
    const char*                        _as,
    const char*                        _version
)
{
    return d_tests_dynload_place(_env, _variant, _as) &&
           d_tests_dynload_sign(_env, _as, NULL, _version, NULL, NULL);
}

/*
d_tests_dynload_loader
  The options point into the environment, which outlives the loader.
*/
int
d_tests_dynload_loader(
    struct dj_tests_dynload_env* _env,
    struct dj_dynload*           _loader,
    struct dj_dynload_slot*      _room,
    uint32_t                     _capacity,
    uint32_t                     _flags
)
{
    static const char*        directories[1];
    struct dj_dynload_options options;

    directories[0] = _env->dir;

    d_dynload_options_init(&options);
    options.flags           = _flags;
    options.keys            = _env->keys;
    options.key_count       = 1u;
    options.directories     = directories;
    options.directory_count = 1u;
    options.host            = &_env->host;

    return d_dynload_init(_loader, &options, _room, _capacity);
}

/*
d_tests_dynload_load
  The message is kept as a note only when the answer was not the one
expected, so that a failure says what the loader said.
*/
int
d_tests_dynload_load(
    struct dj_test_suite*  _suite,
    struct dj_dynload*     _loader,
    const char*            _name,
    const char*            _min,
    int                    _expected,
    struct dj_dynload_ref* _ref
)
{
    struct dj_dynload_request request;
    char                      message[512];

    memset(&request, 0, sizeof(request));
    message[0]           = '\0';
    request.size         = (uint32_t)sizeof(request);
    request.min_version  = _min;
    request.message      = message;
    request.message_size = sizeof(message);

    const int status = d_dynload_load(_loader, _name, &request, _ref);

    if (status != _expected)
    {
        (void)d_test_suite_note(_suite, "load %s: %s, not %s (%s)", _name,
                                d_dynload_status_name(status),
                                d_dynload_status_name(_expected), message);
    }

    return status;
}

/*
d_tests_dynload_mapped
  Read line by line; a line longer than the buffer is read in pieces, each
counted, which is harmless for the short names the suite looks for.
*/
int
d_tests_dynload_mapped(
    const char* _needle
)
{
    FILE* maps = fopen("/proc/self/maps", "r");
    char  line[4096];
    int   count = 0;

    if (!maps)
    {
        return -1;
    }

    while (fgets(line, sizeof(line), maps))
    {
        if (strstr(line, _needle))
        {
            ++count;
        }
    }

    (void)fclose(maps);

    return count;
}

/*
d_tests_dynload_method
  dynload_file.c's choice: a memory file where the build asks for one, the
platform has memfd_create, and /proc is mounted.
*/
int
d_tests_dynload_method(void)
{
    struct stat proc;

    if ( (D_INTERNAL_DYNLOAD_STAGE == D_CFG_DYNLOAD_STAGE_MEMORY)  &&
         (D_ENV_DYNLOAD_HAS_MEMFD)                                 &&
         (stat("/proc/self/fd", &proc) == 0)                       &&
         (S_ISDIR(proc.st_mode)) )
    {
        return D_TESTS_DYNLOAD_METHOD_MEMORY;
    }

    return D_TESTS_DYNLOAD_METHOD_PATH;
}

/*
d_tests_dynload_ancestors_safe
  The path method's rule: owned by root or the effective user, and
writable by neither group nor others.
*/
bool
d_tests_dynload_ancestors_safe(
    const struct dj_tests_dynload_env* _env
)
{
    char        path[1024];
    char*       real = realpath(_env->dir, NULL);
    struct stat info;
    size_t      end;

    if (!real)
    {
        return false;
    }

    (void)snprintf(path, sizeof(path), "%s", real);
    free(real);
    end = strlen(path);

    while (end > 0)
    {
        char* slash = strrchr(path, '/');

        if (!slash)
        {
            break;
        }

        end = (size_t)(slash - path);
        path[(end == 0) ? 1u : end] = '\0';

        if ( (stat(path, &info) != 0)        ||
             ( (info.st_uid != 0) &&
               (info.st_uid != geteuid()) )  ||
             ((info.st_mode & (S_IWGRP | S_IWOTH)) != 0) )
        {
            return false;
        }
    }

    return true;
}


#endif  // !defined(_WIN32)

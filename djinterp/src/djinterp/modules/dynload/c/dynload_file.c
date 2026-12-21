/*******************************************************************************
* djinterp [dynload]                                              dynload_file.c
*
*   The dynload module's platform layer (dynload_internal.h): opening files
* without following links, reading a module once while hashing it, and
* handing exactly the bytes read to the system's loader.
*   POSIX. Every file is opened with O_NOFOLLOW, so a link in its last
* component is refused, and with O_NONBLOCK until it is known to be a
* regular file, so a FIFO planted in its place cannot hold the loader. A
* module is then staged in one of two ways (cfg_dynload.h, 1.1):
*     - memory: on Linux and Android, where memfd_create is in the C library
*       and /proc is mounted, each byte read is also written to a memory
*       file, which is sealed against every change once the digest matches,
*       and the system's loader opens it as /proc/self/fd/N. Nothing on disk
*       is read twice. The memory file stays open while the module is
*       loaded, and for good where the system's loader keeps the module
*       after it is unloaded, so that no later file takes its number.
*     - path: the system's loader opens the module's resolved path. The file
*       and every directory above it must belong to root or to the effective
*       user and be writable by neither group nor others, so that no one
*       else can replace the file between its reading and its loading; and
*       the path must still name the file that was read, by device and inode,
*       just before it is loaded.
*   Either way, a name the system's loader already holds an object by is
* never handed to it: glibc gives back the object it holds for a name it
* knows, without opening the file the name now names, so the bytes checked
* would not be the bytes run. The memory method steps around such a name
* with another descriptor of the memory file; the path method refuses
* (D_DYNLOAD_STATUS_LOAD), as for a module linked not to be unloaded that
* is loaded again from the path it was loaded from before.
*   Windows. A module is opened with FILE_FLAG_OPEN_REPARSE_POINT, so a link
* is seen and refused, and shared for reading only. It stays open from
* before it is read until after LoadLibraryExW has loaded it, so no one can
* write it, rename it or delete it meanwhile; and the file the loader opened
* is checked, by volume and file index, to be the one read. The loader is
* told to look for the module's own dependencies in its directory and in
* System32 only.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/dynload/c/dynload_file.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dynload_internal.h"  // corresponding header
// std
#include <errno.h>   // errno, EINTR, ENOENT, ENOTDIR, ELOOP, EMLINK
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free, realpath
#include <string.h>  // memcpy, memset, strlen, strrchr
// djinterp
#include "../../../../../inc/djinterp/modules/dynload/env/env_dynload.h"  // D_ENV_DYNLOAD_*

#if defined(_WIN32)
    // windows
    #include <windows.h>    // CreateFileW, ReadFile, LoadLibraryExW, ...
#elif (D_ENV_DYNLOAD_LOADER == D_ENV_DYNLOAD_LOADER_DLOPEN)
    // posix
    #include <dlfcn.h>      // dlopen, dlsym, dlclose, dlerror
    #include <fcntl.h>      // open, fcntl, O_*
    #include <sys/stat.h>   // fstat, stat, S_IS*
    #include <unistd.h>     // read, write, close, geteuid
#endif


// D_INTERNAL_DYNLOAD_CHUNK
//   constant: the bytes read from a module at a time.
#define D_INTERNAL_DYNLOAD_CHUNK 16384u

#if defined(_WIN32)

/**
 * @brief Converts a UTF-8 path to a full UTF-16 path.
 *
 * @param[in]  _path   the path.
 * @param[out] _full   room for the full path.
 * @param[in]  _count  its size in wide characters.
 * @return 1 on success, 0 otherwise.
 */
static int
d_internal_dynload_wide(
    const char* _path,
    wchar_t*    _full,
    DWORD       _count
)
{
    wchar_t wide[D_CFG_DYNLOAD_PATH_MAX];

    if (MultiByteToWideChar(CP_UTF8,
                            MB_ERR_INVALID_CHARS,
                            _path,
                            -1,
                            wide,
                            (int)(sizeof(wide) / sizeof(wide[0]))) == 0)
    {
        return 0;
    }

    const DWORD length = GetFullPathNameW(wide, _count, _full, NULL);

    return ( (length > 0) &&
             (length < _count) ) ? 1 : 0;
}

/**
 * @brief Opens a path that must be a regular file on disk, shared for
 *        reading only, without following a link.
 *
 * @param[in]  _path          the path.
 * @param[out] _handle        the handle.
 * @param[out] _size          the file's size.
 * @param[out] _message       room for why it failed, or NULL.
 * @param[in]  _message_size  its size.
 * @return D_DYNLOAD_STATUS_OK, _NOT_FOUND, _INSECURE, _TOO_LARGE or
 *         _SYSTEM.
 */
static int
d_internal_dynload_open_regular(
    const char* _path,
    HANDLE*     _handle,
    size_t*     _size,
    char*       _message,
    size_t      _message_size
)
{
    wchar_t full[D_CFG_DYNLOAD_PATH_MAX];

    if (!d_internal_dynload_wide(_path, full,
                                 (DWORD)(sizeof(full) / sizeof(full[0]))))
    {
        d_internal_dynload_say(_message, _message_size, "bad path", _path);

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    HANDLE handle = CreateFileW(full,
                                GENERIC_READ,
                                FILE_SHARE_READ,
                                NULL,
                                OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL |
                                FILE_FLAG_OPEN_REPARSE_POINT |
                                FILE_FLAG_SEQUENTIAL_SCAN,
                                NULL);

    if (handle == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();

        if ( (error == ERROR_FILE_NOT_FOUND) ||
             (error == ERROR_PATH_NOT_FOUND) )
        {
            d_internal_dynload_say(_message, _message_size, "no such file",
                                   _path);

            return D_DYNLOAD_STATUS_NOT_FOUND;
        }

        d_internal_dynload_say(_message, _message_size,
                               (error == ERROR_SHARING_VIOLATION)
                                   ? "refused, open for writing elsewhere"
                                   : "cannot open",
                               _path);

        return (error == ERROR_SHARING_VIOLATION) ? D_DYNLOAD_STATUS_INSECURE
                                                  : D_DYNLOAD_STATUS_SYSTEM;
    }

    BY_HANDLE_FILE_INFORMATION info;

    if ( (!GetFileInformationByHandle(handle, &info))                 ||
         ((info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT |
                                    FILE_ATTRIBUTE_DIRECTORY)) != 0)  ||
         (GetFileType(handle) != FILE_TYPE_DISK) )
    {
        (void)CloseHandle(handle);
        d_internal_dynload_say(_message, _message_size,
                               "refused, a link or not a regular file",
                               _path);

        return D_DYNLOAD_STATUS_INSECURE;
    }

    const unsigned long long size =
        ((unsigned long long)info.nFileSizeHigh << 32) |
        (unsigned long long)info.nFileSizeLow;

    if (size > (unsigned long long)D_INTERNAL_DYNLOAD_MODULE_MAX)
    {
        (void)CloseHandle(handle);
        d_internal_dynload_say(_message, _message_size, "too large", _path);

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    *_handle = handle;
    *_size   = (size_t)size;

    return D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Reads from a handle.
 *
 * @param[in]  _handle  the handle.
 * @param[out] _out     the room.
 * @param[in]  _size    its size, at most a DWORD's.
 * @return the bytes read, 0 at the end, -1 on failure.
 */
static long
d_internal_dynload_read(
    HANDLE _handle,
    void*  _out,
    DWORD  _size
)
{
    DWORD got = 0;

    if (!ReadFile(_handle, _out, _size, &got, NULL))
    {
        return -1;
    }

    return (long)got;
}

/*
d_internal_dynload_exists
  GetFileAttributesW, which does not follow a link.
*/
int
d_internal_dynload_exists(
    const char* _path
)
{
    wchar_t full[D_CFG_DYNLOAD_PATH_MAX];

    if (!d_internal_dynload_wide(_path, full,
                                 (DWORD)(sizeof(full) / sizeof(full[0]))))
    {
        return -1;
    }

    if (GetFileAttributesW(full) != INVALID_FILE_ATTRIBUTES)
    {
        return 1;
    }

    const DWORD error = GetLastError();

    return ( (error == ERROR_FILE_NOT_FOUND) ||
             (error == ERROR_PATH_NOT_FOUND) ) ? 0 : -1;
}

/*
d_internal_dynload_read_text
  Read to its end, so a file that grows past the room is refused.
*/
int
d_internal_dynload_read_text(
    const char* _path,
    char*       _out,
    size_t      _capacity,
    size_t*     _length,
    char*       _message,
    size_t      _message_size
)
{
    HANDLE    handle = INVALID_HANDLE_VALUE;
    size_t    size   = 0;
    const int status = d_internal_dynload_open_regular(_path,
                                                       &handle,
                                                       &size,
                                                       _message,
                                                       _message_size);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    size_t total = 0;

    for (;;)
    {
        char         extra;
        const size_t room = _capacity - total;
        const long   got  = (room > 0)
                                ? d_internal_dynload_read(handle,
                                                          _out + total,
                                                          (DWORD)room)
                                : d_internal_dynload_read(handle, &extra, 1);

        if (got < 0)
        {
            (void)CloseHandle(handle);
            d_internal_dynload_say(_message, _message_size, "cannot read",
                                   _path);

            return D_DYNLOAD_STATUS_SYSTEM;
        }

        if (got == 0)
        {
            break;
        }

        if (room == 0)
        {
            (void)CloseHandle(handle);
            d_internal_dynload_say(_message, _message_size, "too large",
                                   _path);

            return D_DYNLOAD_STATUS_TOO_LARGE;
        }

        total += (size_t)got;
    }

    (void)CloseHandle(handle);
    *_length = total;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_internal_dynload_open
  Windows always loads by path; the handle, shared for reading only, keeps
the file as it was read until it is loaded.
*/
int
d_internal_dynload_open(
    const char*                      _path,
    size_t                           _max,
    struct dj_internal_dynload_file* _file,
    char*                            _message,
    size_t                           _message_size
)
{
    HANDLE handle = INVALID_HANDLE_VALUE;

    memset(_file, 0, sizeof(*_file));
    _file->fd     = -1;
    _file->stage  = -1;
    _file->method = D_INTERNAL_DYNLOAD_METHOD_PATH;

    const size_t length = strlen(_path);
    const int    status = d_internal_dynload_open_regular(_path,
                                                          &handle,
                                                          &_file->size,
                                                          _message,
                                                          _message_size);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    if ( (_file->size > _max) ||
         (length >= sizeof(_file->load_path)) )
    {
        (void)CloseHandle(handle);
        d_internal_dynload_say(_message, _message_size, "too large", _path);

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    memcpy(_file->load_path, _path, length + 1u);
    _file->handle = (void*)handle;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_internal_dynload_digest
  One pass through the handle.
*/
int
d_internal_dynload_digest(
    struct dj_internal_dynload_file* _file,
    const struct dj_crypto*          _crypto,
    unsigned char*                   _digest,
    char*                            _message,
    size_t                           _message_size
)
{
    struct dj_crypto_hash hash;
    unsigned char         buffer[D_INTERNAL_DYNLOAD_CHUNK];
    size_t                total = 0;

    if (d_crypto_hash_begin(_crypto, &hash, D_CRYPTO_ALG_SHA512) !=
        D_CRYPTO_STATUS_OK)
    {
        d_internal_dynload_say(_message, _message_size,
                               "SHA-512 is not available", NULL);

        return D_DYNLOAD_STATUS_SYSTEM;
    }

    for (;;)
    {
        const long got = d_internal_dynload_read((HANDLE)_file->handle,
                                                 buffer,
                                                 (DWORD)sizeof(buffer));

        if (got < 0)
        {
            d_crypto_hash_abort(&hash);
            d_internal_dynload_say(_message, _message_size,
                                   "cannot read the module", NULL);

            return D_DYNLOAD_STATUS_SYSTEM;
        }

        if (got == 0)
        {
            break;
        }

        total += (size_t)got;

        if ( (total > _file->size) ||
             (d_crypto_hash_update(&hash, buffer, (size_t)got) !=
              D_CRYPTO_STATUS_OK) )
        {
            d_crypto_hash_abort(&hash);
            d_internal_dynload_say(_message, _message_size,
                                   "cannot hash the module", NULL);

            return D_DYNLOAD_STATUS_DIGEST;
        }
    }

    if ( (total != _file->size) ||
         (d_crypto_hash_finish(&hash, _digest, D_CRYPTO_SHA512_BYTES) !=
          D_CRYPTO_STATUS_OK) )
    {
        d_crypto_hash_abort(&hash);
        d_internal_dynload_say(_message, _message_size,
                               "the module changed while it was read", NULL);

        return D_DYNLOAD_STATUS_DIGEST;
    }

    return D_DYNLOAD_STATUS_OK;
}

/*
d_internal_dynload_close
  The handle, once.
*/
void
d_internal_dynload_close(
    struct dj_internal_dynload_file* _file
)
{
    if (_file->handle)
    {
        (void)CloseHandle((HANDLE)_file->handle);
        _file->handle = NULL;
    }

    return;
}

/**
 * @brief Tells whether a path still names the file a handle holds, by
 *        volume and file index.
 *
 * @param[in] _handle  the handle.
 * @param[in] _full    the full path.
 * @return 1 when it does.
 */
static int
d_internal_dynload_same_file(
    HANDLE         _handle,
    const wchar_t* _full
)
{
    BY_HANDLE_FILE_INFORMATION held;
    BY_HANDLE_FILE_INFORMATION named;
    HANDLE                     other = CreateFileW(_full,
                                                   FILE_READ_ATTRIBUTES,
                                                   FILE_SHARE_READ |
                                                   FILE_SHARE_WRITE |
                                                   FILE_SHARE_DELETE,
                                                   NULL,
                                                   OPEN_EXISTING,
                                                   FILE_FLAG_OPEN_REPARSE_POINT,
                                                   NULL);
    int                        same  = 0;

    if (other == INVALID_HANDLE_VALUE)
    {
        return 0;
    }

    if ( (GetFileInformationByHandle(_handle, &held))               &&
         (GetFileInformationByHandle(other, &named))                &&
         (held.dwVolumeSerialNumber == named.dwVolumeSerialNumber)  &&
         (held.nFileIndexHigh == named.nFileIndexHigh)              &&
         (held.nFileIndexLow == named.nFileIndexLow) )
    {
        same = 1;
    }

    (void)CloseHandle(other);

    return same;
}

/*
d_internal_dynload_library_open
  LoadLibraryExW on the full path, with the module's own directory and
System32 as the only places its dependencies are looked for, once no module
of that path is in memory already; then the file it loaded is checked to be
the one held.
*/
int
d_internal_dynload_library_open(
    struct dj_internal_dynload_file* _file,
    void**                           _library,
    int*                             _stage,
    char*                            _message,
    size_t                           _message_size
)
{
    wchar_t full[D_CFG_DYNLOAD_PATH_MAX];

    *_library = NULL;
    *_stage   = -1;

    if (!d_internal_dynload_wide(_file->load_path, full,
                                 (DWORD)(sizeof(full) / sizeof(full[0]))))
    {
        d_internal_dynload_say(_message, _message_size, "bad path",
                               _file->load_path);

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    // a module loaded from this path before and still in memory is what
    // LoadLibraryExW would give back, rather than the file read
    HMODULE held = NULL;

    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           full,
                           &held))
    {
        d_internal_dynload_say(_message, _message_size,
                               "refused, a module loaded from this path "
                               "before is still in memory",
                               _file->load_path);

        return D_DYNLOAD_STATUS_LOAD;
    }

    HMODULE module = LoadLibraryExW(full,
                                    NULL,
                                    LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                                    LOAD_LIBRARY_SEARCH_SYSTEM32);

    if (!module)
    {
        char error[32];

        (void)snprintf(error, sizeof(error), "error %lu",
                       (unsigned long)GetLastError());
        d_internal_dynload_say(_message, _message_size,
                               "the system's loader refused it", error);

        return D_DYNLOAD_STATUS_LOAD;
    }

    if (!d_internal_dynload_same_file((HANDLE)_file->handle, full))
    {
        (void)FreeLibrary(module);
        d_internal_dynload_say(_message, _message_size,
                               "refused, changed after it was read",
                               _file->load_path);

        return D_DYNLOAD_STATUS_INSECURE;
    }

    *_library = (void*)module;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_internal_dynload_library_symbol
  GetProcAddress's address, copied into the function pointer's storage.
*/
int
d_internal_dynload_library_symbol(
    void*       _library,
    const char* _name,
    void*       _function,
    size_t      _size
)
{
    if ( (!_library)   ||
         (!_function)  ||
         (_size != sizeof(FARPROC)) )
    {
        return 0;
    }

    FARPROC address = GetProcAddress((HMODULE)_library, _name);

    memset(_function, 0, _size);

    if (!address)
    {
        return 0;
    }

    memcpy(_function, &address, _size);

    return 1;
}

/*
d_internal_dynload_library_close
  FreeLibrary.
*/
void
d_internal_dynload_library_close(
    void* _library,
    int   _stage
)
{
    (void)_stage;

    if (_library)
    {
        (void)FreeLibrary((HMODULE)_library);
    }

    return;
}

#elif (D_ENV_DYNLOAD_LOADER == D_ENV_DYNLOAD_LOADER_DLOPEN)

// D_INTERNAL_DYNLOAD_MFD_*, D_INTERNAL_DYNLOAD_F_*
//   constant: Linux's memfd_create flags and fcntl seals, which its headers
// declare only under _GNU_SOURCE; their values are the kernel's ABI.
#define D_INTERNAL_DYNLOAD_MFD_CLOEXEC       0x0001u
#define D_INTERNAL_DYNLOAD_MFD_ALLOW_SEALING 0x0002u
#define D_INTERNAL_DYNLOAD_F_ADD_SEALS       1033
#define D_INTERNAL_DYNLOAD_F_SEAL_ALL        (0x1 | 0x2 | 0x4 | 0x8)

/**
 * @brief Opens a path that must be a regular file, without following a
 *        link and without blocking on a FIFO.
 *
 * @param[in]  _path          the path.
 * @param[out] _fd            the descriptor.
 * @param[out] _info          the file's status.
 * @param[out] _message       room for why it failed, or NULL.
 * @param[in]  _message_size  its size.
 * @return D_DYNLOAD_STATUS_OK, _NOT_FOUND, _INSECURE or _SYSTEM.
 */
static int
d_internal_dynload_open_regular(
    const char*  _path,
    int*         _fd,
    struct stat* _info,
    char*        _message,
    size_t       _message_size
)
{
    int fd = -1;

    // open, retrying a signal
    do
    {
        fd = open(_path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    }
    while ( (fd < 0) &&
            (errno == EINTR) );

    if (fd < 0)
    {
        if ( (errno == ENOENT) ||
             (errno == ENOTDIR) )
        {
            d_internal_dynload_say(_message, _message_size, "no such file",
                                   _path);

            return D_DYNLOAD_STATUS_NOT_FOUND;
        }

        // O_NOFOLLOW's refusal of a link: ELOOP, or EMLINK on FreeBSD
        if ( (errno == ELOOP) ||
             (errno == EMLINK) )
        {
            d_internal_dynload_say(_message, _message_size,
                                   "refused, a link", _path);

            return D_DYNLOAD_STATUS_INSECURE;
        }

        d_internal_dynload_say(_message, _message_size, "cannot open",
                               _path);

        return D_DYNLOAD_STATUS_SYSTEM;
    }

    if (fstat(fd, _info) != 0)
    {
        (void)close(fd);
        d_internal_dynload_say(_message, _message_size, "cannot stat",
                               _path);

        return D_DYNLOAD_STATUS_SYSTEM;
    }

    if (!S_ISREG(_info->st_mode))
    {
        (void)close(fd);
        d_internal_dynload_say(_message, _message_size,
                               "refused, not a regular file", _path);

        return D_DYNLOAD_STATUS_INSECURE;
    }

    const int flags = fcntl(fd, F_GETFL);

    // reads block again, now that it is known to be a file
    if ( (flags < 0) ||
         (fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) != 0) )
    {
        (void)close(fd);
        d_internal_dynload_say(_message, _message_size, "cannot set flags",
                               _path);

        return D_DYNLOAD_STATUS_SYSTEM;
    }

    *_fd = fd;

    return D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Reads from a descriptor, retrying a signal.
 *
 * @param[in]  _fd    the descriptor.
 * @param[out] _out   the room.
 * @param[in]  _size  its size.
 * @return the bytes read, 0 at the end, -1 on failure.
 */
static ssize_t
d_internal_dynload_read(
    int    _fd,
    void*  _out,
    size_t _size
)
{
    ssize_t got = -1;

    do
    {
        got = read(_fd, _out, _size);
    }
    while ( (got < 0) &&
            (errno == EINTR) );

    return got;
}

/**
 * @brief Writes all of a buffer to a descriptor.
 *
 * @param[in] _fd    the descriptor.
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return 1 when all were written, 0 otherwise.
 */
static int
d_internal_dynload_write_all(
    int                  _fd,
    const unsigned char* _data,
    size_t               _size
)
{
    size_t done = 0;

    while (done < _size)
    {
        const ssize_t put = write(_fd, _data + done, _size - done);

        if (put < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return 0;
        }

        done += (size_t)put;
    }

    return 1;
}

/**
 * @brief Tells whether a file's owner and mode let no untrusted user
 *        change it.
 *
 * @param[in] _info  the file's status.
 * @return 1 when it belongs to root or the effective user and neither its
 *         group nor others may write it.
 */
static int
d_internal_dynload_owned_safely(
    const struct stat* _info
)
{
    const uid_t me = geteuid();

    return ( ( (_info->st_uid == 0) ||
               (_info->st_uid == me) ) &&
             ((_info->st_mode & (S_IWGRP | S_IWOTH)) == 0) ) ? 1 : 0;
}

/**
 * @brief Checks the path method's conditions: the file, and each directory
 *        above its resolved path, safely owned; the path still the file.
 *
 * @param[in]  _path          the path as given.
 * @param[in]  _info          the open file's status.
 * @param[out] _resolved      room for the resolved path.
 * @param[in]  _capacity      its size.
 * @param[out] _message       room for why it failed, or NULL.
 * @param[in]  _message_size  its size.
 * @return D_DYNLOAD_STATUS_OK, _INSECURE, _TOO_LARGE or _SYSTEM.
 */
static int
d_internal_dynload_secure_path(
    const char*        _path,
    const struct stat* _info,
    char*              _resolved,
    size_t             _capacity,
    char*              _message,
    size_t             _message_size
)
{
    if (!d_internal_dynload_owned_safely(_info))
    {
        d_internal_dynload_say(_message, _message_size,
                               "refused, writable or owned by another user",
                               _path);

        return D_DYNLOAD_STATUS_INSECURE;
    }

    char* real = realpath(_path, NULL);

    if (!real)
    {
        d_internal_dynload_say(_message, _message_size, "cannot resolve",
                               _path);

        return D_DYNLOAD_STATUS_SYSTEM;
    }

    const size_t length = strlen(real);

    if (length >= _capacity)
    {
        free(real);
        d_internal_dynload_say(_message, _message_size, "path too long",
                               _path);

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    memcpy(_resolved, real, length + 1u);
    free(real);

    struct stat now;

    // the resolved path names the file that was opened
    if ( (stat(_resolved, &now) != 0)   ||
         (now.st_dev != _info->st_dev)  ||
         (now.st_ino != _info->st_ino) )
    {
        d_internal_dynload_say(_message, _message_size,
                               "refused, changed while it was opened",
                               _resolved);

        return D_DYNLOAD_STATUS_INSECURE;
    }

    char   directory[D_CFG_DYNLOAD_PATH_MAX];
    size_t end = length;

    memcpy(directory, _resolved, length + 1u);

    // each directory above it, up to the root
    while (end > 0)
    {
        char* slash = strrchr(directory, '/');

        if (!slash)
        {
            break;
        }

        end = (size_t)(slash - directory);
        directory[(end == 0) ? 1u : end] = '\0';

        if ( (stat(directory, &now) != 0)  ||
             (!S_ISDIR(now.st_mode))       ||
             (!d_internal_dynload_owned_safely(&now)) )
        {
            d_internal_dynload_say(_message, _message_size,
                                   "refused, a directory above it is "
                                   "writable or owned by another user",
                                   directory);

            return D_DYNLOAD_STATUS_INSECURE;
        }
    }

    return D_DYNLOAD_STATUS_OK;
}

/**
 * @brief Makes a memory file that can be sealed, where the platform has
 *        one and /proc to open it by.
 *
 * @return its descriptor, or -1 where there is none.
 *
 * memfd_create is looked for in the program's C library at run time,
 * since glibc declares it only under _GNU_SOURCE and only from 2.27.
 */
static int
d_internal_dynload_memfd(void)
{
    struct stat proc;

    if ( (D_INTERNAL_DYNLOAD_STAGE != D_CFG_DYNLOAD_STAGE_MEMORY)  ||
         (!D_ENV_DYNLOAD_HAS_MEMFD)                                ||
         (stat("/proc/self/fd", &proc) != 0)                       ||
         (!S_ISDIR(proc.st_mode)) )
    {
        return -1;
    }

    void* self = dlopen(NULL, RTLD_NOW);

    if (!self)
    {
        return -1;
    }

    int (*create)(const char*, unsigned int) = NULL;
    void* address                            = dlsym(self, "memfd_create");

    if (address)
    {
        memcpy(&create, &address, sizeof(create));
    }

    (void)dlclose(self);

    if (!create)
    {
        return -1;
    }

    return create("djinterp-module",
                  D_INTERNAL_DYNLOAD_MFD_CLOEXEC |
                  D_INTERNAL_DYNLOAD_MFD_ALLOW_SEALING);
}

/*
d_internal_dynload_exists
  lstat, so that a link is something, not what it points to.
*/
int
d_internal_dynload_exists(
    const char* _path
)
{
    struct stat info;

    if (lstat(_path, &info) == 0)
    {
        return 1;
    }

    return ( (errno == ENOENT) ||
             (errno == ENOTDIR) ) ? 0 : -1;
}

/*
d_internal_dynload_read_text
  The file is read to its end, so a file that grows past the room while it
is read is refused rather than cut.
*/
int
d_internal_dynload_read_text(
    const char* _path,
    char*       _out,
    size_t      _capacity,
    size_t*     _length,
    char*       _message,
    size_t      _message_size
)
{
    struct stat info;
    int         fd     = -1;
    const int   status = d_internal_dynload_open_regular(_path,
                                                         &fd,
                                                         &info,
                                                         _message,
                                                         _message_size);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    size_t total = 0;

    for (;;)
    {
        char          extra;
        const size_t  room = _capacity - total;
        const ssize_t got  = (room > 0)
                                 ? d_internal_dynload_read(fd,
                                                           _out + total,
                                                           room)
                                 : d_internal_dynload_read(fd, &extra, 1);

        if (got < 0)
        {
            (void)close(fd);
            d_internal_dynload_say(_message, _message_size, "cannot read",
                                   _path);

            return D_DYNLOAD_STATUS_SYSTEM;
        }

        if (got == 0)
        {
            break;
        }

        // a byte past the room
        if (room == 0)
        {
            (void)close(fd);
            d_internal_dynload_say(_message, _message_size, "too large",
                                   _path);

            return D_DYNLOAD_STATUS_TOO_LARGE;
        }

        total += (size_t)got;
    }

    (void)close(fd);
    *_length = total;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_internal_dynload_open
  The file is opened first; the method is chosen after, the memory file
where there is one and the path checks where there is not.
*/
int
d_internal_dynload_open(
    const char*                      _path,
    size_t                           _max,
    struct dj_internal_dynload_file* _file,
    char*                            _message,
    size_t                           _message_size
)
{
    struct stat info;

    memset(_file, 0, sizeof(*_file));
    _file->fd    = -1;
    _file->stage = -1;

    int status = d_internal_dynload_open_regular(_path,
                                                 &_file->fd,
                                                 &info,
                                                 _message,
                                                 _message_size);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    if ( (info.st_size < 0) ||
         ((unsigned long long)info.st_size > (unsigned long long)_max) )
    {
        d_internal_dynload_close(_file);
        d_internal_dynload_say(_message, _message_size, "too large", _path);

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    _file->size  = (size_t)info.st_size;
    _file->stage = d_internal_dynload_memfd();

    if (_file->stage >= 0)
    {
        _file->method = D_INTERNAL_DYNLOAD_METHOD_MEMORY;
        (void)snprintf(_file->load_path,
                       sizeof(_file->load_path),
                       "/proc/self/fd/%d",
                       _file->stage);

        return D_DYNLOAD_STATUS_OK;
    }

    _file->method = D_INTERNAL_DYNLOAD_METHOD_PATH;
    status        = d_internal_dynload_secure_path(_path,
                                                   &info,
                                                   _file->load_path,
                                                   sizeof(_file->load_path),
                                                   _message,
                                                   _message_size);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        d_internal_dynload_close(_file);
    }

    return status;
}

/*
d_internal_dynload_digest
  One pass: each chunk is hashed and, under the memory method, written to
the memory file. A file that ends before or after the size it had when it
was opened has changed while it was read, and is refused.
*/
int
d_internal_dynload_digest(
    struct dj_internal_dynload_file* _file,
    const struct dj_crypto*          _crypto,
    unsigned char*                   _digest,
    char*                            _message,
    size_t                           _message_size
)
{
    struct dj_crypto_hash hash;
    unsigned char         buffer[D_INTERNAL_DYNLOAD_CHUNK];
    size_t                total = 0;

    if (d_crypto_hash_begin(_crypto, &hash, D_CRYPTO_ALG_SHA512) !=
        D_CRYPTO_STATUS_OK)
    {
        d_internal_dynload_say(_message, _message_size,
                               "SHA-512 is not available", NULL);

        return D_DYNLOAD_STATUS_SYSTEM;
    }

    for (;;)
    {
        const ssize_t got = d_internal_dynload_read(_file->fd,
                                                    buffer,
                                                    sizeof(buffer));

        if (got < 0)
        {
            d_crypto_hash_abort(&hash);
            d_internal_dynload_say(_message, _message_size,
                                   "cannot read the module", NULL);

            return D_DYNLOAD_STATUS_SYSTEM;
        }

        if (got == 0)
        {
            break;
        }

        total += (size_t)got;

        if (total > _file->size)
        {
            d_crypto_hash_abort(&hash);
            d_internal_dynload_say(_message, _message_size,
                                   "the module grew while it was read",
                                   NULL);

            return D_DYNLOAD_STATUS_DIGEST;
        }

        if ( (d_crypto_hash_update(&hash, buffer, (size_t)got) !=
              D_CRYPTO_STATUS_OK) ||
             ( (_file->stage >= 0) &&
               (!d_internal_dynload_write_all(_file->stage,
                                              buffer,
                                              (size_t)got)) ) )
        {
            d_crypto_hash_abort(&hash);
            d_internal_dynload_say(_message, _message_size,
                                   "cannot hash or stage the module", NULL);

            return D_DYNLOAD_STATUS_SYSTEM;
        }
    }

    if (total != _file->size)
    {
        d_crypto_hash_abort(&hash);
        d_internal_dynload_say(_message, _message_size,
                               "the module shrank while it was read", NULL);

        return D_DYNLOAD_STATUS_DIGEST;
    }

    if (d_crypto_hash_finish(&hash, _digest, D_CRYPTO_SHA512_BYTES) !=
        D_CRYPTO_STATUS_OK)
    {
        d_internal_dynload_say(_message, _message_size,
                               "cannot finish the module's hash", NULL);

        return D_DYNLOAD_STATUS_SYSTEM;
    }

    return D_DYNLOAD_STATUS_OK;
}

/*
d_internal_dynload_close
  Both descriptors, each once.
*/
void
d_internal_dynload_close(
    struct dj_internal_dynload_file* _file
)
{
    if (_file->fd >= 0)
    {
        (void)close(_file->fd);
        _file->fd = -1;
    }

    if (_file->stage >= 0)
    {
        (void)close(_file->stage);
        _file->stage = -1;
    }

    return;
}

// D_INTERNAL_DYNLOAD_RENAMES
//   constant: how many other descriptors of a memory file are tried when the
// system's loader already holds an object by its /proc name.
#define D_INTERNAL_DYNLOAD_RENAMES 8

/**
 * @brief Tells whether the system's loader holds an object by a name, which
 *        dlopen would give back instead of loading the file the name now
 *        names.
 *
 * @note glibc matches a path against the names of loaded objects before it
 *       opens the file, so a module whose descriptor's number, or whose
 *       path, an object still in memory was loaded by is not loaded at all:
 *       the old object is. RTLD_NOLOAD asks without loading anything.
 *       Where the platform has no RTLD_NOLOAD the answer is no, and the
 *       record's checks (its name and version against the signed ones)
 *       are what stands in the way of the wrong module.
 *
 * @param[in] _path  the name.
 * @return 1 when it holds one.
 */
static int
d_internal_dynload_name_taken(
    const char* _path
)
{
#if defined(RTLD_NOLOAD)
    void* held = dlopen(_path, RTLD_NOW | RTLD_LOCAL | RTLD_NOLOAD);

    if (held)
    {
        (void)dlclose(held);

        return 1;
    }
#else
    (void)_path;
#endif

    return 0;
}

/**
 * @brief Gives a memory file a /proc name no loaded object has, trying
 *        other descriptors of it where its own is taken.
 *
 * @param[in,out] _file   the file: its stage and load path are changed to
 *                        the descriptor chosen.
 * @param[out]    _extra  the descriptors made and not chosen, to close.
 * @param[out]    _count  how many.
 * @return 1 when a free name was found.
 */
static int
d_internal_dynload_free_name(
    struct dj_internal_dynload_file* _file,
    int*                             _extra,
    int*                             _count
)
{
    int tries;

    *_count = 0;

    for (tries = 0; tries < D_INTERNAL_DYNLOAD_RENAMES; ++tries)
    {
        if (!d_internal_dynload_name_taken(_file->load_path))
        {
            return 1;
        }

        // the old descriptor stays open, so the new one has another number
        const int other = fcntl(_file->stage, F_DUPFD_CLOEXEC, 0);

        if (other < 0)
        {
            return 0;
        }

        _extra[(*_count)++] = _file->stage;
        _file->stage        = other;
        (void)snprintf(_file->load_path,
                       sizeof(_file->load_path),
                       "/proc/self/fd/%d",
                       other);
    }

    return !d_internal_dynload_name_taken(_file->load_path);
}

/*
d_internal_dynload_library_open
  Under the memory method the memory file is sealed first, so not even this
process can change it, and given a /proc name no loaded object has; under
the path method the path is checked once more to still be the file read,
and refused where an object loaded from it before is still in memory.
RTLD_NOW binds every symbol now, so a module with one it cannot resolve
fails here rather than in the middle of a call; RTLD_LOCAL keeps its
symbols out of every other library's way. The memory file then belongs to
the library, and is closed when it is.
*/
int
d_internal_dynload_library_open(
    struct dj_internal_dynload_file* _file,
    void**                           _library,
    int*                             _stage,
    char*                            _message,
    size_t                           _message_size
)
{
    int extra[D_INTERNAL_DYNLOAD_RENAMES];
    int count = 0;
    int i;

    *_library = NULL;
    *_stage   = -1;

    if (_file->method == D_INTERNAL_DYNLOAD_METHOD_MEMORY)
    {
        if (fcntl(_file->stage,
                  D_INTERNAL_DYNLOAD_F_ADD_SEALS,
                  D_INTERNAL_DYNLOAD_F_SEAL_ALL) != 0)
        {
            d_internal_dynload_say(_message, _message_size,
                                   "cannot seal the staged module", NULL);

            return D_DYNLOAD_STATUS_SYSTEM;
        }

        const int named = d_internal_dynload_free_name(_file, extra, &count);

        for (i = 0; i < count; ++i)
        {
            (void)close(extra[i]);
        }

        if (!named)
        {
            d_internal_dynload_say(_message, _message_size,
                                   "the system's loader holds another "
                                   "module by every name tried",
                                   _file->load_path);

            return D_DYNLOAD_STATUS_LOAD;
        }
    }
    else
    {
        struct stat opened;
        struct stat now;

        if ( (fstat(_file->fd, &opened) != 0)     ||
             (stat(_file->load_path, &now) != 0)  ||
             (now.st_dev != opened.st_dev)        ||
             (now.st_ino != opened.st_ino) )
        {
            d_internal_dynload_say(_message, _message_size,
                                   "refused, changed after it was read",
                                   _file->load_path);

            return D_DYNLOAD_STATUS_INSECURE;
        }

        if (d_internal_dynload_name_taken(_file->load_path))
        {
            d_internal_dynload_say(_message, _message_size,
                                   "refused, a module loaded from this path "
                                   "before is still in memory",
                                   _file->load_path);

            return D_DYNLOAD_STATUS_LOAD;
        }
    }

    void* library = dlopen(_file->load_path, RTLD_NOW | RTLD_LOCAL);

    if (!library)
    {
        const char* why = dlerror();

        d_internal_dynload_say(_message, _message_size,
                               "the system's loader refused it",
                               why ? why : _file->load_path);

        return D_DYNLOAD_STATUS_LOAD;
    }

    // the memory file is the library's from here
    *_library    = library;
    *_stage      = _file->stage;
    _file->stage = -1;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_internal_dynload_library_symbol
  dlsym's address, copied into the function pointer's storage.
*/
int
d_internal_dynload_library_symbol(
    void*       _library,
    const char* _name,
    void*       _function,
    size_t      _size
)
{
    if ( (!_library)   ||
         (!_function)  ||
         (_size != sizeof(void*)) )
    {
        return 0;
    }

    void* address = dlsym(_library, _name);

    memset(_function, 0, _size);

    if (!address)
    {
        return 0;
    }

    memcpy(_function, &address, _size);

    return 1;
}

/*
d_internal_dynload_library_close
  dlclose, then the memory file is closed, unless the system's loader kept
the module (a library marked not to be unloaded, or one something else
holds): its /proc name then still names it, so the descriptor is kept
open for good, and no later file can take its number and be mistaken for
it.
*/
void
d_internal_dynload_library_close(
    void* _library,
    int   _stage
)
{
    if (_library)
    {
        (void)dlclose(_library);
    }

    if (_stage >= 0)
    {
        char name[64];

        (void)snprintf(name, sizeof(name), "/proc/self/fd/%d", _stage);

        if (!d_internal_dynload_name_taken(name))
        {
            (void)close(_stage);
        }
    }

    return;
}

#else

/*
d_internal_dynload_exists
  Nothing can be loaded, so nothing is looked for.
*/
int
d_internal_dynload_exists(
    const char* _path
)
{
    (void)_path;

    return 0;
}

/*
d_internal_dynload_read_text
  No files are read here.
*/
int
d_internal_dynload_read_text(
    const char* _path,
    char*       _out,
    size_t      _capacity,
    size_t*     _length,
    char*       _message,
    size_t      _message_size
)
{
    (void)_path;
    (void)_out;
    (void)_capacity;
    (void)_length;
    d_internal_dynload_say(_message, _message_size,
                           "this platform loads no modules", NULL);

    return D_DYNLOAD_STATUS_UNSUPPORTED;
}

/*
d_internal_dynload_open
  No module can be opened here.
*/
int
d_internal_dynload_open(
    const char*                      _path,
    size_t                           _max,
    struct dj_internal_dynload_file* _file,
    char*                            _message,
    size_t                           _message_size
)
{
    (void)_path;
    (void)_max;
    memset(_file, 0, sizeof(*_file));
    _file->fd    = -1;
    _file->stage = -1;
    d_internal_dynload_say(_message, _message_size,
                           "this platform loads no modules", NULL);

    return D_DYNLOAD_STATUS_UNSUPPORTED;
}

/*
d_internal_dynload_digest
  Never reached.
*/
int
d_internal_dynload_digest(
    struct dj_internal_dynload_file* _file,
    const struct dj_crypto*          _crypto,
    unsigned char*                   _digest,
    char*                            _message,
    size_t                           _message_size
)
{
    (void)_file;
    (void)_crypto;
    (void)_digest;
    (void)_message;
    (void)_message_size;

    return D_DYNLOAD_STATUS_UNSUPPORTED;
}

/*
d_internal_dynload_close
  Nothing is open.
*/
void
d_internal_dynload_close(
    struct dj_internal_dynload_file* _file
)
{
    (void)_file;

    return;
}

/*
d_internal_dynload_library_open
  Never reached.
*/
int
d_internal_dynload_library_open(
    struct dj_internal_dynload_file* _file,
    void**                           _library,
    int*                             _stage,
    char*                            _message,
    size_t                           _message_size
)
{
    (void)_file;
    (void)_message;
    (void)_message_size;
    *_library = NULL;
    *_stage   = -1;

    return D_DYNLOAD_STATUS_UNSUPPORTED;
}

/*
d_internal_dynload_library_symbol
  Nothing to find.
*/
int
d_internal_dynload_library_symbol(
    void*       _library,
    const char* _name,
    void*       _function,
    size_t      _size
)
{
    (void)_library;
    (void)_name;
    (void)_function;
    (void)_size;

    return 0;
}

/*
d_internal_dynload_library_close
  Nothing to close.
*/
void
d_internal_dynload_library_close(
    void* _library,
    int   _stage
)
{
    (void)_library;
    (void)_stage;

    return;
}


#endif

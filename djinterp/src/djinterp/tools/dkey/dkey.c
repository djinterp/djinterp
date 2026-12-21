/*******************************************************************************
* djinterp [tools]                                                        dkey.c
*
*   dkey: makes Ed25519 keys and keeps the secret ones encrypted, signs
* djinterp modules, here or with a key held elsewhere, verifies them as a
* loader would, and reports what cryptographic tools a machine has.
*
*     dkey gen SECRET PUBLIC
*     dkey passwd SECRET
*     dkey public KEY
*     dkey import DEVICE_KEY PUBLIC
*     dkey sign SECRET MODULE --name NAME --version VERSION
*               [--platform PLATFORM] [--output FILE]
*     dkey prepare PUBLIC MODULE --name NAME --version VERSION
*                  [--platform PLATFORM] [--output FILE]
*     dkey attach PUBLIC MODULE SIGNATURE [--input FILE] [--output FILE]
*                 [--name NAME] [--version VERSION] [--platform PLATFORM]
*     dkey verify PUBLIC MODULE [--name NAME] [--platform PLATFORM]
*     dkey env
*
*   Every command takes --backend builtin|system|auto, the crypto backend
* it works with (crypto.h); builtin by default.
*   Secret keys. gen asks twice for a passphrase, 8 bytes at least, and keeps
* the key encrypted with it. scrypt (N = 2^20, r = 8, p = 1; --kdf-log2
* chooses another power, 14 to 20) turns the passphrase and a random salt
* into 64 bytes: the first 32 are XORed with the key, the other 32 key an
* HMAC-SHA-256 over the file, so a wrong passphrase or a changed file is
* refused rather than giving a wrong key. The file, five lines:
*
*     djinterp-ed25519-secret-key 2
*     scrypt: 20 8 1
*     salt: <64 lowercase hexadecimal digits>
*     secret: <64 digits: the key XOR the first 32 bytes>
*     check: <64 digits: the HMAC of the four lines above>
*
* --no-passphrase keeps the key in the clear instead: "djinterp-ed25519-
* secret-key 1", then the key's 64 digits. passwd changes the passphrase,
* or converts a key to or from the clear. A passphrase is asked for on the
* terminal with echo off, or read from --passphrase-file (passwd's new one
* from --new-passphrase-file): the file's first line, the file private to
* its owner as a secret key file must be.
*   Files. gen never overwrites a file, and makes the secret one readable by
* its owner alone; every command refuses, on a POSIX system, a secret key
* or passphrase file that anyone else can read or that is not the user's
* own. On Windows such a file takes its directory's access control, which
* is the user's to keep private.
*   Signing here. sign hashes the module, writes its signature
* (dynload_sig.h) and reads it back as a loader will before it replaces
* MODULE.djsig, which it does by renaming a new file over it, so a signature
* is never seen half written.
*   Signing elsewhere. A key in a hardware token, an HSM or a key service
* that signs plain Ed25519 never leaves it. import makes a public key file
* from the key's public half (32 raw bytes, 64 hexadecimal digits, or DER
* SubjectPublicKeyInfo); prepare writes MODULE.tosign, the bytes to sign as
* they are; attach takes the 64-byte signature of them (raw, or 128
* hexadecimal digits), checks it, the key and the module's bytes, and
* writes MODULE.djsig as sign would.
*   Checks. Given to attach or verify, --name and --platform must be the
* signature's; given to attach, --version must be too.
*   Exit status: 0 when the command did what it was asked (for verify: the
* module verifies); 1 when it did not; 2 for a usage error.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dkey/dkey.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/
// std
#include <errno.h>   // errno, EINTR
#include <stdio.h>   // fprintf, fputs, printf, snprintf, rename
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcmp, memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"                         // framework root
#include "../../../../inc/djinterp/c/dversion.h"                         // D_VERSION_STRING
#include "../../../../inc/djinterp/modules/crypto/c/crypto.h"            // dj_crypto
#include "../../../../inc/djinterp/modules/crypto/c/crypto_env.h"        // the probe
#include "../../../../inc/djinterp/modules/crypto/c/ed25519.h"           // key checks
#include "../../../../inc/djinterp/modules/dynload/c/dynload_sig.h"      // signatures
#include "../../../../inc/djinterp/modules/dynload/env/env_dynload.h"    // the platform
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

#if defined(_WIN32)
    // windows
    #include <windows.h>  // CreateFileW, ReadFile, WriteFile, MoveFileExW
#else
    // posix
    #include <fcntl.h>     // open, O_*
    #include <signal.h>    // sigaction, raise, signal
    #include <sys/stat.h>  // fstat, lstat, S_ISREG, S_IRWXG, S_IRWXO
    #include <termios.h>   // tcgetattr, tcsetattr, ECHO
    #include <unistd.h>    // read, write, close, fsync, geteuid, unlink
#endif


// D_DKEY_EXIT_*
//   constant: the exit statuses.
#define D_DKEY_EXIT_OK      0
#define D_DKEY_EXIT_FAILED  1
#define D_DKEY_EXIT_USAGE   2

// D_DKEY_SECRET_MAGIC, D_DKEY_SEALED_MAGIC, D_DKEY_PUBLIC_MAGIC
//   constant: the key files' first lines: a secret key in the clear, one
// encrypted with a passphrase, a public key.
#define D_DKEY_SECRET_MAGIC "djinterp-ed25519-secret-key 1"
#define D_DKEY_SEALED_MAGIC "djinterp-ed25519-secret-key 2"
#define D_DKEY_PUBLIC_MAGIC "djinterp-ed25519-public-key 1"

// D_DKEY_CHUNK
//   constant: the bytes read from a module at a time.
#define D_DKEY_CHUNK 65536u

// D_DKEY_PASSPHRASE_MIN, D_DKEY_PASSPHRASE_ROOM
//   constant: the shortest new passphrase, and the room for one (its
// longest is a byte less).
#define D_DKEY_PASSPHRASE_MIN  8u
#define D_DKEY_PASSPHRASE_ROOM 1024u

// D_DKEY_KDF_LOG2_MIN, D_DKEY_KDF_LOG2_MAX
//   constant: the powers --kdf-log2 may choose for scrypt's N: 16 MiB to
// 1 GiB with r = 8.
#define D_DKEY_KDF_LOG2_MIN D_CRYPTO_SCRYPT_LOG2_N_INTERACTIVE
#define D_DKEY_KDF_LOG2_MAX D_CRYPTO_SCRYPT_LOG2_N_SENSITIVE

// D_DKEY_TOSIGN_SUFFIX
//   constant: what prepare adds to a module's name for the bytes to sign.
#define D_DKEY_TOSIGN_SUFFIX ".tosign"

// dj_dkey_args
//   type: the command line, read.
struct dj_dkey_args
{
    const char* command;
    const char* positional[3];
    int         count;
    const char* name;
    const char* version;
    const char* platform;
    const char* output;
    const char* input;
    const char* backend;
    const char* passphrase_file;
    const char* new_passphrase_file;
    const char* kdf_log2;
    int         no_passphrase;
};

// dj_dkey_file
//   type: a file open for reading.
struct dj_dkey_file
{
#if defined(_WIN32)
    HANDLE handle;
#else
    int    fd;
#endif
};

/**
 * @brief Prints the usage text.
 *
 * @param[in] _stream  where.
 */
static void
d_dkey_usage(
    FILE* _stream
)
{
    fputs("usage: dkey gen SECRET PUBLIC\n"
          "       dkey passwd SECRET\n"
          "       dkey public KEY\n"
          "       dkey import DEVICE_KEY PUBLIC\n"
          "       dkey sign SECRET MODULE --name NAME --version VERSION\n"
          "                 [--platform PLATFORM] [--output FILE]\n"
          "       dkey prepare PUBLIC MODULE --name NAME --version VERSION\n"
          "                 [--platform PLATFORM] [--output FILE]\n"
          "       dkey attach PUBLIC MODULE SIGNATURE [--input FILE] "
          "[--output FILE]\n"
          "                 [--name NAME] [--version VERSION] "
          "[--platform PLATFORM]\n"
          "       dkey verify PUBLIC MODULE [--name NAME] "
          "[--platform PLATFORM]\n"
          "       dkey env\n"
          "options: --backend builtin|system|auto  (default builtin)\n"
          "         --passphrase-file FILE      the passphrase, not asked\n"
          "         --new-passphrase-file FILE  passwd's new passphrase\n"
          "         --no-passphrase             gen, passwd: no encryption\n"
          "         --kdf-log2 N                gen, passwd: scrypt's N = "
          "2^N, 14 to 20\n"
          "                                     (default 20: 1 GiB)\n",
          _stream);

    return;
}

#if defined(_WIN32)

/**
 * @brief Converts a UTF-8 path to UTF-16.
 *
 * @param[in]  _path  the path.
 * @param[out] _wide  room for it.
 * @param[in]  _size  its size in characters.
 * @return 1 on success.
 */
static int
d_dkey_wide(
    const char* _path,
    wchar_t*    _wide,
    int         _size
)
{
    return (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, _path, -1,
                                _wide, _size) > 0) ? 1 : 0;
}

/**
 * @brief Opens a regular file for reading, without following a link.
 *
 * @param[in]  _path    the path.
 * @param[out] _file    the file.
 * @param[out] _size    its size.
 * @param[in]  _secret  unused on Windows.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_open(
    const char*          _path,
    struct dj_dkey_file* _file,
    size_t*              _size,
    int                  _secret
)
{
    wchar_t                    wide[4096];
    BY_HANDLE_FILE_INFORMATION info;

    (void)_secret;

    if (!d_dkey_wide(_path, wide, 4096))
    {
        fprintf(stderr, "dkey: bad path: %s\n", _path);

        return 0;
    }

    _file->handle = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ, NULL,
                                OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL |
                                FILE_FLAG_OPEN_REPARSE_POINT,
                                NULL);

    if (_file->handle == INVALID_HANDLE_VALUE)
    {
        fprintf(stderr, "dkey: cannot open %s (error %lu)\n", _path,
                (unsigned long)GetLastError());

        return 0;
    }

    if ( (!GetFileInformationByHandle(_file->handle, &info)) ||
         ((info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT |
                                    FILE_ATTRIBUTE_DIRECTORY)) != 0) )
    {
        (void)CloseHandle(_file->handle);
        fprintf(stderr, "dkey: refused, a link or not a file: %s\n",
                _path);

        return 0;
    }

    *_size = (size_t)(((unsigned long long)info.nFileSizeHigh << 32) |
                      (unsigned long long)info.nFileSizeLow);

    return 1;
}

/**
 * @brief Reads from a file.
 *
 * @param[in]  _file  the file.
 * @param[out] _out   the room.
 * @param[in]  _size  its size.
 * @return the bytes read, 0 at the end, -1 on failure.
 */
static long
d_dkey_read(
    struct dj_dkey_file* _file,
    void*                _out,
    size_t               _size
)
{
    DWORD got = 0;

    if (!ReadFile(_file->handle, _out, (DWORD)_size, &got, NULL))
    {
        return -1;
    }

    return (long)got;
}

/**
 * @brief Closes a file.
 *
 * @param[in] _file  the file.
 */
static void
d_dkey_close(
    struct dj_dkey_file* _file
)
{
    (void)CloseHandle(_file->handle);

    return;
}

/**
 * @brief Writes a file: a new one, or one that replaces another by a
 *        rename.
 *
 * @param[in] _path     the path.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @param[in] _secret   unused on Windows.
 * @param[in] _replace  1 to replace a file that is there.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_write(
    const char* _path,
    const void* _data,
    size_t      _size,
    int         _secret,
    int         _replace
)
{
    char    temporary[4096];
    wchar_t wide[4096];
    wchar_t final_wide[4096];
    DWORD   put = 0;

    (void)_secret;

    if ( (snprintf(temporary, sizeof(temporary), "%s.new", _path) >=
          (int)sizeof(temporary))                                  ||
         (!d_dkey_wide(_replace ? temporary : _path, wide, 4096))  ||
         (!d_dkey_wide(_path, final_wide, 4096)) )
    {
        fprintf(stderr, "dkey: bad path: %s\n", _path);

        return 0;
    }

    HANDLE handle = CreateFileW(wide, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                                FILE_ATTRIBUTE_NORMAL, NULL);

    if (handle == INVALID_HANDLE_VALUE)
    {
        fprintf(stderr, "dkey: cannot create %s (error %lu)\n", _path,
                (unsigned long)GetLastError());

        return 0;
    }

    if ( (!WriteFile(handle, _data, (DWORD)_size, &put, NULL))  ||
         (put != (DWORD)_size)                                  ||
         (!FlushFileBuffers(handle)) )
    {
        (void)CloseHandle(handle);
        (void)DeleteFileW(wide);
        fprintf(stderr, "dkey: cannot write %s\n", _path);

        return 0;
    }

    (void)CloseHandle(handle);

    if ( (_replace) &&
         (!MoveFileExW(wide, final_wide, MOVEFILE_REPLACE_EXISTING |
                                         MOVEFILE_WRITE_THROUGH)) )
    {
        (void)DeleteFileW(wide);
        fprintf(stderr, "dkey: cannot replace %s\n", _path);

        return 0;
    }

    return 1;
}

/**
 * @brief Tells whether a path names anything, a link included.
 *
 * @param[in] _path  the path.
 * @return 1 when it does, or when it cannot be told.
 */
static int
d_dkey_exists(
    const char* _path
)
{
    wchar_t wide[4096];

    if (!d_dkey_wide(_path, wide, 4096))
    {
        return 1;
    }

    return (GetFileAttributesW(wide) != INVALID_FILE_ATTRIBUTES) ? 1 : 0;
}

// the console's input and its mode while a passphrase is asked for, so
// that a Ctrl-C puts the echo back
static HANDLE d_dkey_console_in   = INVALID_HANDLE_VALUE;
static DWORD  d_dkey_console_mode = 0;

/**
 * @brief Puts the console's echo back as the process is stopped.
 *
 * @param[in] _type  unused.
 * @return FALSE: the next handler, the default, stops the process.
 */
static BOOL WINAPI
d_dkey_console_signal(
    DWORD _type
)
{
    (void)_type;

    if (d_dkey_console_in != INVALID_HANDLE_VALUE)
    {
        (void)SetConsoleMode(d_dkey_console_in, d_dkey_console_mode);
    }

    return FALSE;
}

/**
 * @brief Asks on the console for a line, without echoing it, as UTF-8.
 *
 * @param[in]  _prompt    what to ask.
 * @param[out] _out       the room, NUL-terminated.
 * @param[in]  _capacity  its size.
 * @param[out] _length    the line's length.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_ask(
    const char* _prompt,
    char*       _out,
    size_t      _capacity,
    size_t*     _length
)
{
    wchar_t wide[D_DKEY_PASSPHRASE_ROOM];
    DWORD   got  = 0;
    DWORD   put  = 0;
    int     ok   = 0;
    HANDLE  in   = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                               OPEN_EXISTING, 0, NULL);
    HANDLE  out  = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                               OPEN_EXISTING, 0, NULL);

    if ( (in == INVALID_HANDLE_VALUE)   ||
         (out == INVALID_HANDLE_VALUE)  ||
         (!GetConsoleMode(in, &d_dkey_console_mode)) )
    {
        if (in != INVALID_HANDLE_VALUE)
        {
            (void)CloseHandle(in);
        }

        if (out != INVALID_HANDLE_VALUE)
        {
            (void)CloseHandle(out);
        }

        fputs("dkey: no console to ask for a passphrase on; use "
              "--passphrase-file\n", stderr);

        return 0;
    }

    d_dkey_console_in = in;
    (void)SetConsoleCtrlHandler(d_dkey_console_signal, TRUE);

    if (SetConsoleMode(in, (d_dkey_console_mode & ~(DWORD)ENABLE_ECHO_INPUT) |
                           ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT))
    {
        (void)WriteConsoleA(out, _prompt, (DWORD)strlen(_prompt), &put, NULL);
        ok = ReadConsoleW(in, wide, (DWORD)(D_DKEY_PASSPHRASE_ROOM - 1u),
                          &got, NULL)
                 ? 1
                 : 0;
        (void)SetConsoleMode(in, d_dkey_console_mode);
        (void)WriteConsoleA(out, "\r\n", 2, &put, NULL);
    }

    (void)SetConsoleCtrlHandler(d_dkey_console_signal, FALSE);
    d_dkey_console_in = INVALID_HANDLE_VALUE;
    (void)CloseHandle(in);
    (void)CloseHandle(out);

    // the line ends with CR LF; without them it did not fit
    if ( (ok)                      &&
         (got >= 2)                &&
         (wide[got - 1] == L'\n')  &&
         (wide[got - 2] == L'\r') )
    {
        const int size = WideCharToMultiByte(CP_UTF8, 0, wide, (int)got - 2,
                                             _out, (int)_capacity - 1, NULL,
                                             NULL);

        ok = ( (size > 0) ||
               (got == 2) ) ? 1 : 0;

        if (ok)
        {
            _out[(size > 0) ? size : 0] = '\0';
            *_length = (size > 0) ? (size_t)size : 0u;
        }
    }
    else
    {
        ok = 0;
    }

    SecureZeroMemory(wide, sizeof(wide));

    if (!ok)
    {
        fputs("dkey: no passphrase read (too long, or not text)\n", stderr);
    }

    return ok;
}

#else

/**
 * @brief Opens a regular file for reading, without following a link; a
 *        secret key file must be the user's own and private.
 *
 * @param[in]  _path    the path.
 * @param[out] _file    the file.
 * @param[out] _size    its size.
 * @param[in]  _secret  1 for a secret key file.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_open(
    const char*          _path,
    struct dj_dkey_file* _file,
    size_t*              _size,
    int                  _secret
)
{
    struct stat info;

    _file->fd = open(_path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);

    if (_file->fd < 0)
    {
        fprintf(stderr, "dkey: cannot open %s\n", _path);

        return 0;
    }

    if ( (fstat(_file->fd, &info) != 0)  ||
         (!S_ISREG(info.st_mode))        ||
         (info.st_size < 0) )
    {
        (void)close(_file->fd);
        fprintf(stderr, "dkey: refused, not a regular file: %s\n", _path);

        return 0;
    }

    if ( (_secret) &&
         ( (info.st_uid != geteuid()) ||
           ((info.st_mode & (S_IRWXG | S_IRWXO)) != 0) ) )
    {
        (void)close(_file->fd);
        fprintf(stderr,
                "dkey: refused: %s is not private to its owner "
                "(chmod 600 it)\n",
                _path);

        return 0;
    }

    *_size = (size_t)info.st_size;

    return 1;
}

/**
 * @brief Reads from a file, retrying a signal.
 *
 * @param[in]  _file  the file.
 * @param[out] _out   the room.
 * @param[in]  _size  its size.
 * @return the bytes read, 0 at the end, -1 on failure.
 */
static long
d_dkey_read(
    struct dj_dkey_file* _file,
    void*                _out,
    size_t               _size
)
{
    ssize_t got = -1;

    do
    {
        got = read(_file->fd, _out, _size);
    }
    while ( (got < 0) &&
            (errno == EINTR) );

    return (long)got;
}

/**
 * @brief Closes a file.
 *
 * @param[in] _file  the file.
 */
static void
d_dkey_close(
    struct dj_dkey_file* _file
)
{
    (void)close(_file->fd);

    return;
}

/**
 * @brief Writes a file: a new one, made exclusively, or one that replaces
 *        another by a rename. A secret is made readable by its owner alone.
 *
 * @param[in] _path     the path.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @param[in] _secret   1 for a secret key file.
 * @param[in] _replace  1 to replace a file that is there.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_write(
    const char* _path,
    const void* _data,
    size_t      _size,
    int         _secret,
    int         _replace
)
{
    char temporary[4096];

    if (snprintf(temporary, sizeof(temporary), "%s.new", _path) >=
        (int)sizeof(temporary))
    {
        fprintf(stderr, "dkey: path too long: %s\n", _path);

        return 0;
    }

    const char* target = _replace ? temporary : _path;
    const int   fd     = open(target,
                              O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW |
                              O_CLOEXEC,
                              _secret ? 0600 : 0644);

    if (fd < 0)
    {
        fprintf(stderr, "dkey: cannot create %s (is it there already?)\n",
                target);

        return 0;
    }

    size_t done = 0;

    while (done < _size)
    {
        const ssize_t put = write(fd, (const char*)_data + done,
                                  _size - done);

        if (put < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            break;
        }

        done += (size_t)put;
    }

    if ( (done != _size) ||
         (fsync(fd) != 0) )
    {
        (void)close(fd);
        (void)unlink(target);
        fprintf(stderr, "dkey: cannot write %s\n", target);

        return 0;
    }

    (void)close(fd);

    if ( (_replace) &&
         (rename(temporary, _path) != 0) )
    {
        (void)unlink(temporary);
        fprintf(stderr, "dkey: cannot replace %s\n", _path);

        return 0;
    }

    return 1;
}

/**
 * @brief Tells whether a path names anything, a link included.
 *
 * @param[in] _path  the path.
 * @return 1 when it does, or when it cannot be told.
 */
static int
d_dkey_exists(
    const char* _path
)
{
    struct stat info;

    return ( (lstat(_path, &info) == 0) ||
             (errno != ENOENT) ) ? 1 : 0;
}

// the terminal and its settings while a passphrase is asked for, so that a
// signal puts the echo back before it stops the process
static int            d_dkey_tty_fd = -1;
static struct termios d_dkey_tty_saved;

/**
 * @brief Puts the terminal's echo back, then lets the signal stop the
 *        process as it would have. Only async-signal-safe calls.
 *
 * @param[in] _signal  the signal.
 */
static void
d_dkey_tty_signal(
    int _signal
)
{
    if (d_dkey_tty_fd >= 0)
    {
        (void)tcsetattr(d_dkey_tty_fd, TCSAFLUSH, &d_dkey_tty_saved);
    }

    (void)signal(_signal, SIG_DFL);
    (void)raise(_signal);

    return;
}

/**
 * @brief Asks on the terminal for a line, without echoing it. Nothing is
 *        read with echo on: where it cannot be turned off, nothing is read.
 *
 * @param[in]  _prompt    what to ask.
 * @param[out] _out       the room, NUL-terminated.
 * @param[in]  _capacity  its size.
 * @param[out] _length    the line's length.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_ask(
    const char* _prompt,
    char*       _out,
    size_t      _capacity,
    size_t*     _length
)
{
    static const int SIGNALS[4] = { SIGINT, SIGTERM, SIGHUP, SIGQUIT };
    struct sigaction caught;
    struct sigaction previous[4];
    struct termios   quiet;
    size_t           used     = 0;
    int              too_long = 0;
    int              i;
    char             c;

    const int fd = open("/dev/tty", O_RDWR | O_NOCTTY | O_CLOEXEC);

    if (fd < 0)
    {
        fputs("dkey: no terminal to ask for a passphrase on; use "
              "--passphrase-file\n", stderr);

        return 0;
    }

    if (tcgetattr(fd, &d_dkey_tty_saved) != 0)
    {
        (void)close(fd);
        fputs("dkey: cannot turn off the terminal's echo\n", stderr);

        return 0;
    }

    quiet          = d_dkey_tty_saved;
    quiet.c_lflag &= (tcflag_t)~(tcflag_t)(ECHO | ECHOE | ECHOK);
    quiet.c_lflag |= (tcflag_t)ECHONL;

    memset(&caught, 0, sizeof(caught));
    caught.sa_handler = d_dkey_tty_signal;
    (void)sigemptyset(&caught.sa_mask);
    d_dkey_tty_fd = fd;

    for (i = 0; i < 4; ++i)
    {
        (void)sigaction(SIGNALS[i], &caught, &previous[i]);
    }

    if (tcsetattr(fd, TCSAFLUSH, &quiet) == 0)
    {
        const ssize_t shown = write(fd, _prompt, strlen(_prompt));

        (void)shown;

        for (;;)
        {
            const ssize_t got = read(fd, &c, 1);

            if ( (got < 0) &&
                 (errno == EINTR) )
            {
                continue;
            }

            if ( (got <= 0) ||
                 (c == '\n') )
            {
                break;
            }

            if (used + 1u < _capacity)
            {
                _out[used++] = c;
            }
            else
            {
                too_long = 1;
            }
        }

        (void)tcsetattr(fd, TCSAFLUSH, &d_dkey_tty_saved);
    }
    else
    {
        too_long = -1;
    }

    d_dkey_tty_fd = -1;

    for (i = 0; i < 4; ++i)
    {
        (void)sigaction(SIGNALS[i], &previous[i], NULL);
    }

    (void)close(fd);

    if ( (used > 0) &&
         (_out[used - 1u] == '\r') )
    {
        --used;
    }

    _out[used] = '\0';

    if (too_long != 0)
    {
        d_crypto_wipe(_out, _capacity);
        fputs((too_long > 0) ? "dkey: the passphrase is too long\n"
                             : "dkey: cannot turn off the terminal's echo\n",
              stderr);

        return 0;
    }

    *_length = used;

    return 1;
}

#endif

/**
 * @brief Reads a small file whole, NUL-terminated.
 *
 * @param[in]  _path      the path.
 * @param[out] _out       the room.
 * @param[in]  _capacity  its size.
 * @param[out] _length    the bytes read.
 * @param[in]  _secret    1 for a secret key file.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_read_small(
    const char* _path,
    char*       _out,
    size_t      _capacity,
    size_t*     _length,
    int         _secret
)
{
    struct dj_dkey_file file;
    size_t              size  = 0;
    size_t              total = 0;

    if (!d_dkey_open(_path, &file, &size, _secret))
    {
        return 0;
    }

    if (size >= _capacity)
    {
        d_dkey_close(&file);
        fprintf(stderr, "dkey: too large: %s\n", _path);

        return 0;
    }

    for (;;)
    {
        const long got = d_dkey_read(&file, _out + total,
                                     _capacity - 1u - total);

        if (got < 0)
        {
            d_dkey_close(&file);
            fprintf(stderr, "dkey: cannot read %s\n", _path);

            return 0;
        }

        if (got == 0)
        {
            break;
        }

        total += (size_t)got;

        if (total >= (_capacity - 1u))
        {
            d_dkey_close(&file);
            fprintf(stderr, "dkey: too large: %s\n", _path);

            return 0;
        }
    }

    d_dkey_close(&file);
    _out[total] = '\0';
    *_length    = total;

    return 1;
}

/**
 * @brief Reads a key in the clear: its first line, then 64 lowercase
 *        hexadecimal digits, then a newline, and nothing else.
 *
 * @param[in]  _text    the file's text.
 * @param[in]  _length  its length.
 * @param[in]  _magic   the first line it must have.
 * @param[out] _key     32 bytes.
 * @return 1 when the text is in that shape.
 */
static int
d_dkey_plain_key(
    const char*    _text,
    size_t         _length,
    const char*    _magic,
    unsigned char* _key
)
{
    const size_t magic = strlen(_magic);
    size_t       i;

    if ( (_length != magic + 1u + 64u + 1u)   ||
         (memcmp(_text, _magic, magic) != 0)  ||
         (_text[magic] != '\n')               ||
         (_text[_length - 1u] != '\n') )
    {
        return 0;
    }

    for (i = magic + 1u; i < _length - 1u; ++i)
    {
        if ( !( ( (_text[i] >= '0') && (_text[i] <= '9') ) ||
                ( (_text[i] >= 'a') && (_text[i] <= 'f') ) ) )
        {
            return 0;
        }
    }

    return (d_crypto_hex_decode(_text + magic + 1u, 64, _key, 32) ==
            D_CRYPTO_STATUS_OK) ? 1 : 0;
}

/**
 * @brief Reads a key file in the clear.
 *
 * @param[in]  _path    the path.
 * @param[in]  _magic   the first line it must have.
 * @param[out] _key     32 bytes.
 * @param[in]  _secret  1 for a secret key file.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_read_key(
    const char*    _path,
    const char*    _magic,
    unsigned char* _key,
    int            _secret
)
{
    char   text[256];
    size_t length = 0;
    int    ok;

    if (!d_dkey_read_small(_path, text, sizeof(text), &length, _secret))
    {
        return 0;
    }

    ok = d_dkey_plain_key(text, length, _magic, _key);
    d_crypto_wipe(text, sizeof(text));

    if (!ok)
    {
        fprintf(stderr, "dkey: not a key file of this kind: %s\n", _path);
    }

    return ok;
}

/**
 * @brief Writes a key file in the clear.
 *
 * @param[in] _path     the path.
 * @param[in] _magic    its first line.
 * @param[in] _key      32 bytes.
 * @param[in] _secret   1 for a secret key file.
 * @param[in] _replace  1 to replace a file that is there.
 * @return 1 on success.
 */
static int
d_dkey_write_key(
    const char*          _path,
    const char*          _magic,
    const unsigned char* _key,
    int                  _secret,
    int                  _replace
)
{
    char text[256];
    char hex[65];
    int  ok = 0;

    if (d_crypto_hex_encode(_key, 32, hex, sizeof(hex)) == D_CRYPTO_STATUS_OK)
    {
        const int length = snprintf(text, sizeof(text), "%s\n%s\n", _magic,
                                    hex);

        ok = ( (length > 0) &&
               (d_dkey_write(_path, text, (size_t)length, _secret,
                             _replace)) );
    }

    d_crypto_wipe(text, sizeof(text));
    d_crypto_wipe(hex, sizeof(hex));

    return ok;
}

/**
 * @brief Reads a public key file, and refuses a key no signature may be
 *        trusted under (small order, or not canonical).
 *
 * @param[in]  _path  the path.
 * @param[out] _key   32 bytes.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_read_public(
    const char*    _path,
    unsigned char* _key
)
{
    if (!d_dkey_read_key(_path, D_DKEY_PUBLIC_MAGIC, _key, 0))
    {
        return 0;
    }

    if (d_crypto_ed25519_check_public(_key) != D_CRYPTO_STATUS_OK)
    {
        fprintf(stderr, "dkey: refused: %s holds a key no signature may be "
                "trusted under\n", _path);

        return 0;
    }

    return 1;
}

/**
 * @brief Gets a passphrase: a file's first line, or asked on the terminal.
 *
 * @param[in]  _file    the file, private to its owner, or NULL to ask.
 * @param[in]  _prompt  what to ask.
 * @param[out] _out     D_DKEY_PASSPHRASE_ROOM bytes, NUL-terminated.
 * @param[out] _length  its length.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_passphrase(
    const char* _file,
    const char* _prompt,
    char*       _out,
    size_t*     _length
)
{
    size_t length = 0;

    if (!_file)
    {
        return d_dkey_ask(_prompt, _out, D_DKEY_PASSPHRASE_ROOM, _length);
    }

    if (!d_dkey_read_small(_file, _out, D_DKEY_PASSPHRASE_ROOM, &length, 1))
    {
        return 0;
    }

    // the first line, without its line end
    const char* end  = (const char*)memchr(_out, '\n', length);
    size_t      line = end ? (size_t)(end - _out) : length;

    if ( (line > 0) &&
         (_out[line - 1u] == '\r') )
    {
        --line;
    }

    memset(_out + line, 0, D_DKEY_PASSPHRASE_ROOM - line);
    *_length = line;

    return 1;
}

/**
 * @brief Gets a new passphrase: from a file, or asked twice on the
 *        terminal; at least D_DKEY_PASSPHRASE_MIN bytes either way.
 *
 * @param[in]  _file    the file, or NULL to ask.
 * @param[in]  _path    the key file it is for, named in the question.
 * @param[out] _out     D_DKEY_PASSPHRASE_ROOM bytes, NUL-terminated.
 * @param[out] _length  its length.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_new_passphrase(
    const char* _file,
    const char* _path,
    char*       _out,
    size_t*     _length
)
{
    char   prompt[4200];
    char   again[D_DKEY_PASSPHRASE_ROOM];
    size_t again_length = 0;
    int    same;

    (void)snprintf(prompt, sizeof(prompt), "new passphrase for %s: ",
                   _path);

    if (!d_dkey_passphrase(_file, prompt, _out, _length))
    {
        return 0;
    }

    if (*_length < D_DKEY_PASSPHRASE_MIN)
    {
        d_crypto_wipe(_out, D_DKEY_PASSPHRASE_ROOM);
        fprintf(stderr, "dkey: a passphrase needs %u bytes at least\n",
                (unsigned)D_DKEY_PASSPHRASE_MIN);

        return 0;
    }

    // a file is read once; a person types it twice
    if (_file)
    {
        return 1;
    }

    if (!d_dkey_ask("the same again: ", again, sizeof(again),
                    &again_length))
    {
        d_crypto_wipe(_out, D_DKEY_PASSPHRASE_ROOM);

        return 0;
    }

    same = ( (again_length == *_length) &&
             (d_crypto_equal(again, _out, again_length)) );
    d_crypto_wipe(again, sizeof(again));

    if (!same)
    {
        d_crypto_wipe(_out, D_DKEY_PASSPHRASE_ROOM);
        fputs("dkey: the two passphrases differ\n", stderr);

        return 0;
    }

    return 1;
}

/**
 * @brief Reads --kdf-log2: 14 to 20, written plainly; 20 when absent.
 *
 * @param[in]  _args    the command line.
 * @param[out] _log2_n  the power.
 * @return 1 when it is in range and fits with the other options; a
 *         message is printed otherwise.
 */
static int
d_dkey_kdf(
    const struct dj_dkey_args* _args,
    uint32_t*                  _log2_n
)
{
    const char* text = _args->kdf_log2;

    *_log2_n = D_DKEY_KDF_LOG2_MAX;

    if (!text)
    {
        return 1;
    }

    if ( (!_args->no_passphrase)  &&
         (text[0] >= '1')         &&
         (text[0] <= '9')         &&
         ( (text[1] == '\0') ||
           ( (text[1] >= '0')  &&
             (text[1] <= '9')  &&
             (text[2] == '\0') ) ) )
    {
        *_log2_n = (uint32_t)(text[0] - '0');

        if (text[1] != '\0')
        {
            *_log2_n = *_log2_n * 10u + (uint32_t)(text[1] - '0');
        }

        if ( (*_log2_n >= D_DKEY_KDF_LOG2_MIN) &&
             (*_log2_n <= D_DKEY_KDF_LOG2_MAX) )
        {
            return 1;
        }
    }

    fprintf(stderr, "dkey: --kdf-log2 takes a number from %u to %u, and "
            "a passphrase\n", (unsigned)D_DKEY_KDF_LOG2_MIN,
            (unsigned)D_DKEY_KDF_LOG2_MAX);

    return 0;
}

/**
 * @brief Derives an encrypted key's 64 bytes from its passphrase: the 32
 *        the key is XORed with, then the check's HMAC key.
 *
 * @param[in]  _crypto      the context.
 * @param[in]  _passphrase  the passphrase.
 * @param[in]  _length      its length.
 * @param[in]  _salt        32 bytes.
 * @param[in]  _log2_n      log2 of scrypt's N.
 * @param[in]  _r           scrypt's r.
 * @param[in]  _p           scrypt's p.
 * @param[out] _out         64 bytes.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_derive(
    const struct dj_crypto* _crypto,
    const char*             _passphrase,
    size_t                  _length,
    const unsigned char*    _salt,
    uint32_t                _log2_n,
    uint32_t                _r,
    uint32_t                _p,
    unsigned char*          _out
)
{
    const int           status = d_crypto_scrypt(_crypto, _passphrase,
                                                 _length, _salt, 32,
                                                 _log2_n, _r, _p, _out, 64);
    const unsigned long mib    = (unsigned long)
                                 (((uint64_t)128u * _r << _log2_n) >> 20);

    if (status == D_CRYPTO_STATUS_OK)
    {
        return 1;
    }

    if (status == D_CRYPTO_STATUS_SIZE)
    {
        fprintf(stderr, "dkey: scrypt at N = 2^%u needs %lu MiB, more than "
                "this build allows\n", (unsigned)_log2_n, mib);
    }
    else if (status == D_CRYPTO_STATUS_SYSTEM)
    {
        fprintf(stderr, "dkey: not enough memory for scrypt at N = 2^%u "
                "(%lu MiB)\n", (unsigned)_log2_n, mib);
    }
    else
    {
        fprintf(stderr, "dkey: scrypt failed: %s\n",
                d_crypto_status_name(status));
    }

    return 0;
}

/**
 * @brief Takes one line of a text: the prefix it must start with, and what
 *        follows up to its newline.
 *
 * @param[in,out] _at      where the line starts; moved past its newline.
 * @param[in]     _end     where the text ends.
 * @param[in]     _prefix  what the line must start with.
 * @param[out]    _value   what follows the prefix.
 * @param[out]    _size    its length.
 * @return 1 when the line is there, with its prefix and its newline.
 */
static int
d_dkey_line(
    const char** _at,
    const char*  _end,
    const char*  _prefix,
    const char** _value,
    size_t*      _size
)
{
    const size_t prefix = strlen(_prefix);
    const char*  newline;

    if ( ((size_t)(_end - *_at) <= prefix) ||
         (memcmp(*_at, _prefix, prefix) != 0) )
    {
        return 0;
    }

    newline = (const char*)memchr(*_at + prefix, '\n',
                                  (size_t)(_end - *_at) - prefix);

    if (!newline)
    {
        return 0;
    }

    *_value = *_at + prefix;
    *_size  = (size_t)(newline - *_value);
    *_at    = newline + 1;

    return 1;
}

/**
 * @brief Reads 64 lowercase hexadecimal digits into 32 bytes.
 *
 * @param[in]  _text  the digits.
 * @param[in]  _size  how many there are.
 * @param[out] _out   32 bytes.
 * @return 1 when there are exactly 64 such digits.
 */
static int
d_dkey_hex32(
    const char*    _text,
    size_t         _size,
    unsigned char* _out
)
{
    size_t i;

    if (_size != 64u)
    {
        return 0;
    }

    for (i = 0; i < 64u; ++i)
    {
        if ( !( ( (_text[i] >= '0') && (_text[i] <= '9') ) ||
                ( (_text[i] >= 'a') && (_text[i] <= 'f') ) ) )
        {
            return 0;
        }
    }

    return (d_crypto_hex_decode(_text, 64, _out, 32) == D_CRYPTO_STATUS_OK)
               ? 1
               : 0;
}

/**
 * @brief Reads scrypt's line: "N R P", three plain numbers, log2 N from 10
 *        to 30, r from 1 to 64, p from 1 to 16.
 *
 * @param[in]  _text    the line's value.
 * @param[in]  _size    its length.
 * @param[out] _log2_n  log2 of N.
 * @param[out] _r       r.
 * @param[out] _p       p.
 * @return 1 when it is in that shape and those ranges.
 */
static int
d_dkey_kdf_line(
    const char* _text,
    size_t      _size,
    uint32_t*   _log2_n,
    uint32_t*   _r,
    uint32_t*   _p
)
{
    uint32_t values[3] = { 0, 0, 0 };
    size_t   i         = 0;
    int      k;

    for (k = 0; k < 3; ++k)
    {
        const size_t start = i;

        while ( (i < _size)        &&
                (_text[i] >= '0')  &&
                (_text[i] <= '9')  &&
                (i - start < 2u) )
        {
            values[k] = values[k] * 10u + (uint32_t)(_text[i] - '0');
            ++i;
        }

        if ( (i == start)               ||
             ( (_text[start] == '0') )  ||
             ( (k < 2) &&
               ( (i >= _size) ||
                 (_text[i] != ' ') ) ) )
        {
            return 0;
        }

        if (k < 2)
        {
            ++i;
        }
    }

    *_log2_n = values[0];
    *_r      = values[1];
    *_p      = values[2];

    return ( (i == _size)       &&
             (*_log2_n >= 10u)  &&
             (*_log2_n <= 30u)  &&
             (*_r >= 1u)        &&
             (*_r <= 64u)       &&
             (*_p >= 1u)        &&
             (*_p <= 16u) ) ? 1 : 0;
}

/**
 * @brief Writes an encrypted secret key's text: a random salt, scrypt's
 *        64 bytes from it and the passphrase, the key XORed with the first
 *        32, and the check, an HMAC-SHA-256 keyed with the other 32 over
 *        the four lines before it.
 *
 * @param[in]  _crypto      the context.
 * @param[in]  _seed        the key, 32 bytes.
 * @param[in]  _passphrase  the passphrase.
 * @param[in]  _length      its length.
 * @param[in]  _log2_n      log2 of scrypt's N.
 * @param[out] _out         the room for the text.
 * @param[in]  _capacity    its size.
 * @param[out] _out_length  the text's length.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_seal(
    const struct dj_crypto* _crypto,
    const unsigned char*    _seed,
    const char*             _passphrase,
    size_t                  _length,
    uint32_t                _log2_n,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _out_length
)
{
    unsigned char salt[32];
    unsigned char derived[64];
    unsigned char secret[32];
    unsigned char check[32];
    char          salt_hex[65];
    char          secret_hex[65];
    char          check_hex[65];
    int           head = -1;
    int           tail = -1;
    int           i;

    if (d_crypto_random(_crypto, salt, sizeof(salt)) != D_CRYPTO_STATUS_OK)
    {
        fputs("dkey: no random bytes for a salt\n", stderr);

        return 0;
    }

    if (!d_dkey_derive(_crypto, _passphrase, _length, salt, _log2_n,
                       D_CRYPTO_SCRYPT_R, D_CRYPTO_SCRYPT_P, derived))
    {
        return 0;
    }

    for (i = 0; i < 32; ++i)
    {
        secret[i] = (unsigned char)(_seed[i] ^ derived[i]);
    }

    (void)d_crypto_hex_encode(salt, 32, salt_hex, sizeof(salt_hex));
    (void)d_crypto_hex_encode(secret, 32, secret_hex, sizeof(secret_hex));

    head = snprintf(_out, _capacity, "%s\nscrypt: %u %u %u\nsalt: %s\n"
                    "secret: %s\n", D_DKEY_SEALED_MAGIC, (unsigned)_log2_n,
                    (unsigned)D_CRYPTO_SCRYPT_R, (unsigned)D_CRYPTO_SCRYPT_P,
                    salt_hex, secret_hex);

    if ( (head > 0)                  &&
         ((size_t)head < _capacity)  &&
         (d_crypto_mac(_crypto, D_CRYPTO_ALG_SHA256, derived + 32, 32, _out,
                       (size_t)head, check, sizeof(check)) ==
          D_CRYPTO_STATUS_OK) )
    {
        (void)d_crypto_hex_encode(check, 32, check_hex, sizeof(check_hex));
        tail = snprintf(_out + head, _capacity - (size_t)head,
                        "check: %s\n", check_hex);
    }

    d_crypto_wipe(derived, sizeof(derived));
    d_crypto_wipe(secret, sizeof(secret));
    d_crypto_wipe(secret_hex, sizeof(secret_hex));

    if ( (tail <= 0) ||
         ((size_t)tail >= _capacity - (size_t)head) )
    {
        fputs("dkey: cannot write the encrypted key\n", stderr);

        return 0;
    }

    *_out_length = (size_t)head + (size_t)tail;

    return 1;
}

/**
 * @brief Reads an encrypted secret key's text, strictly, and recovers the
 *        key with its passphrase, once the check has matched.
 *
 * @param[in]  _crypto      the context.
 * @param[in]  _path        the file, named in messages.
 * @param[in]  _text        its text.
 * @param[in]  _length      its length.
 * @param[in]  _passphrase  the passphrase.
 * @param[in]  _pass_size   its length.
 * @param[out] _seed        the key, 32 bytes.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_unseal(
    const struct dj_crypto* _crypto,
    const char*             _path,
    const char*             _text,
    size_t                  _length,
    const char*             _passphrase,
    size_t                  _pass_size,
    unsigned char*          _seed
)
{
    const char*   at  = _text;
    const char*   end = _text + _length;
    const char*   value;
    size_t        size    = 0;
    size_t        checked = 0;
    uint32_t      log2_n  = 0;
    uint32_t      r       = 0;
    uint32_t      p       = 0;
    unsigned char salt[32];
    unsigned char secret[32];
    unsigned char check[32];
    unsigned char derived[64];
    unsigned char tag[32];
    int           ok;
    int           i;

    // the first line is the magic and its newline, taken whole
    ok = ( ((size_t)(end - at) > strlen(D_DKEY_SEALED_MAGIC)) &&
           (memcmp(at, D_DKEY_SEALED_MAGIC "\n",
                   strlen(D_DKEY_SEALED_MAGIC) + 1u) == 0) );
    at += ok ? strlen(D_DKEY_SEALED_MAGIC) + 1u : 0u;

    ok = ok                                                  &&
         (d_dkey_line(&at, end, "scrypt: ", &value, &size))  &&
         (d_dkey_kdf_line(value, size, &log2_n, &r, &p))     &&
         (d_dkey_line(&at, end, "salt: ", &value, &size))    &&
         (d_dkey_hex32(value, size, salt))                   &&
         (d_dkey_line(&at, end, "secret: ", &value, &size))  &&
         (d_dkey_hex32(value, size, secret));
    checked = (size_t)(at - _text);
    ok = ok                                                  &&
         (d_dkey_line(&at, end, "check: ", &value, &size))   &&
         (d_dkey_hex32(value, size, check))                  &&
         (at == end);

    if (!ok)
    {
        fprintf(stderr, "dkey: not a key file of this kind: %s\n", _path);

        return 0;
    }

    if (!d_dkey_derive(_crypto, _passphrase, _pass_size, salt, log2_n, r, p,
                       derived))
    {
        return 0;
    }

    ok = ( (d_crypto_mac(_crypto, D_CRYPTO_ALG_SHA256, derived + 32, 32,
                         _text, checked, tag, sizeof(tag)) ==
            D_CRYPTO_STATUS_OK) &&
           (d_crypto_equal(tag, check, sizeof(tag))) );

    if (ok)
    {
        for (i = 0; i < 32; ++i)
        {
            _seed[i] = (unsigned char)(secret[i] ^ derived[i]);
        }
    }

    d_crypto_wipe(derived, sizeof(derived));
    d_crypto_wipe(tag, sizeof(tag));

    if (!ok)
    {
        fprintf(stderr, "dkey: wrong passphrase for %s, or the file was "
                "changed\n", _path);
    }

    return ok;
}

/**
 * @brief Reads a secret key file, in the clear or encrypted; for an
 *        encrypted one, gets its passphrase (--passphrase-file, or asked).
 *
 * @param[in]  _crypto  the context.
 * @param[in]  _args    the command line.
 * @param[in]  _path    the file.
 * @param[out] _seed    the key, 32 bytes.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_read_secret(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args,
    const char*                _path,
    unsigned char*             _seed
)
{
    char   text[512];
    char   passphrase[D_DKEY_PASSPHRASE_ROOM];
    char   prompt[4200];
    size_t length      = 0;
    size_t pass_length = 0;
    int    ok          = 0;

    if (!d_dkey_read_small(_path, text, sizeof(text), &length, 1))
    {
        return 0;
    }

    if (d_dkey_plain_key(text, length, D_DKEY_SECRET_MAGIC, _seed))
    {
        ok = 1;
    }
    else if ( (length > strlen(D_DKEY_SEALED_MAGIC)) &&
              (memcmp(text, D_DKEY_SEALED_MAGIC "\n",
                      strlen(D_DKEY_SEALED_MAGIC) + 1u) == 0) )
    {
        (void)snprintf(prompt, sizeof(prompt), "passphrase for %s: ", _path);

        ok = ( (d_dkey_passphrase(_args->passphrase_file, prompt, passphrase,
                                  &pass_length)) &&
               (d_dkey_unseal(_crypto, _path, text, length, passphrase,
                              pass_length, _seed)) );
        d_crypto_wipe(passphrase, sizeof(passphrase));
    }
    else
    {
        fprintf(stderr, "dkey: not a secret key file: %s\n", _path);
    }

    d_crypto_wipe(text, sizeof(text));

    return ok;
}

/**
 * @brief Writes a secret key file: encrypted with a passphrase, or, with
 *        none, in the clear. An encrypted one is decrypted again before it
 *        is written, so that a file is never written its passphrase cannot
 *        open.
 *
 * @param[in] _crypto      the context.
 * @param[in] _path        the file.
 * @param[in] _seed        the key, 32 bytes.
 * @param[in] _passphrase  the passphrase, or NULL for none.
 * @param[in] _length      its length.
 * @param[in] _log2_n      log2 of scrypt's N.
 * @param[in] _replace     1 to replace the file that is there.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_write_secret(
    const struct dj_crypto* _crypto,
    const char*             _path,
    const unsigned char*    _seed,
    const char*             _passphrase,
    size_t                  _length,
    uint32_t                _log2_n,
    int                     _replace
)
{
    char          text[512];
    unsigned char again[32];
    size_t        length = 0;
    int           ok;

    if (!_passphrase)
    {
        ok = d_dkey_write_key(_path, D_DKEY_SECRET_MAGIC, _seed, 1, _replace);

        if (ok)
        {
            fprintf(stderr, "dkey: warning: %s is not encrypted; anyone who "
                    "can read it can sign as you\n", _path);
        }

        return ok;
    }

    ok = ( (d_dkey_seal(_crypto, _seed, _passphrase, _length, _log2_n, text,
                        sizeof(text), &length))  &&
           (d_dkey_unseal(_crypto, _path, text, length, _passphrase, _length,
                          again))                &&
           (d_crypto_equal(again, _seed, sizeof(again))) );
    d_crypto_wipe(again, sizeof(again));

    if (!ok)
    {
        fprintf(stderr, "dkey: the encrypted key did not read back; nothing "
                "written to %s\n", _path);
    }
    else
    {
        ok = d_dkey_write(_path, text, length, 1, _replace);
    }

    d_crypto_wipe(text, sizeof(text));

    return ok;
}

/**
 * @brief Hashes a module with SHA-512, as a loader does.
 *
 * @param[in]  _crypto  the context.
 * @param[in]  _path    the module.
 * @param[out] _digest  64 bytes.
 * @param[out] _size    its size.
 * @return 1 on success; a message is printed otherwise.
 */
static int
d_dkey_hash(
    const struct dj_crypto* _crypto,
    const char*             _path,
    unsigned char*          _digest,
    size_t*                 _size
)
{
    struct dj_dkey_file   file;
    struct dj_crypto_hash hash;
    size_t                size  = 0;
    size_t                total = 0;

    unsigned char* buffer = (unsigned char*)malloc(D_DKEY_CHUNK);

    if (!buffer)
    {
        fputs("dkey: out of memory\n", stderr);

        return 0;
    }

    if (!d_dkey_open(_path, &file, &size, 0))
    {
        free(buffer);

        return 0;
    }

    if (d_crypto_hash_begin(_crypto, &hash, D_CRYPTO_ALG_SHA512) !=
        D_CRYPTO_STATUS_OK)
    {
        d_dkey_close(&file);
        free(buffer);
        fputs("dkey: SHA-512 is not available\n", stderr);

        return 0;
    }

    for (;;)
    {
        const long got = d_dkey_read(&file, buffer, D_DKEY_CHUNK);

        if ( (got < 0) ||
             ( (got > 0) &&
               (d_crypto_hash_update(&hash, buffer, (size_t)got) !=
                D_CRYPTO_STATUS_OK) ) )
        {
            d_crypto_hash_abort(&hash);
            d_dkey_close(&file);
            free(buffer);
            fprintf(stderr, "dkey: cannot read %s\n", _path);

            return 0;
        }

        if (got == 0)
        {
            break;
        }

        total += (size_t)got;
    }

    d_dkey_close(&file);
    free(buffer);

    if ( (total != size) ||
         (d_crypto_hash_finish(&hash, _digest, 64) != D_CRYPTO_STATUS_OK) )
    {
        d_crypto_hash_abort(&hash);
        fprintf(stderr, "dkey: %s changed while it was read\n", _path);

        return 0;
    }

    *_size = total;

    return 1;
}

/**
 * @brief Prints a public key: hexadecimal, and a C initializer for a
 *        program's dj_dynload_key.
 *
 * @param[in] _key  32 bytes.
 */
static void
d_dkey_print_public(
    const unsigned char* _key
)
{
    char hex[65];
    int  i;

    (void)d_crypto_hex_encode(_key, 32, hex, sizeof(hex));
    printf("key: %s\n", hex);
    printf("c:   {");

    for (i = 0; i < 32; ++i)
    {
        printf("%s0x%02x%s",
               ((i % 8) == 0) ? "\n       " : " ",
               (unsigned)_key[i],
               (i < 31) ? "," : "");
    }

    printf("\n     }\n");

    return;
}

/**
 * @brief gen: a new key pair, in two new files; the secret one encrypted
 *        unless --no-passphrase.
 *
 * @param[in] _crypto  the context.
 * @param[in] _args    the command line.
 * @return an exit status.
 */
static int
d_dkey_gen(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    unsigned char seed[32];
    unsigned char public_key[32];
    char          passphrase[D_DKEY_PASSPHRASE_ROOM];
    size_t        length = 0;
    uint32_t      log2_n = 0;
    int           status;

    if ( (_args->count != 2) ||
         ( (_args->no_passphrase) &&
           (_args->passphrase_file) ) )
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if (!d_dkey_kdf(_args, &log2_n))
    {
        return D_DKEY_EXIT_USAGE;
    }

    if ( (d_dkey_exists(_args->positional[0])) ||
         (d_dkey_exists(_args->positional[1])) )
    {
        fputs("dkey: refused: gen never overwrites a file, and SECRET or "
              "PUBLIC is there\n", stderr);

        return D_DKEY_EXIT_FAILED;
    }

    if ( (!_args->no_passphrase) &&
         (!d_dkey_new_passphrase(_args->passphrase_file,
                                 _args->positional[0], passphrase,
                                 &length)) )
    {
        return D_DKEY_EXIT_FAILED;
    }

    status = d_crypto_keypair(_crypto, D_CRYPTO_ALG_ED25519, seed,
                              sizeof(seed), public_key, sizeof(public_key));

    if (status != D_CRYPTO_STATUS_OK)
    {
        d_crypto_wipe(passphrase, sizeof(passphrase));
        fprintf(stderr, "dkey: cannot make a key: %s\n",
                d_crypto_status_name(status));

        return D_DKEY_EXIT_FAILED;
    }

    status = d_dkey_write_secret(_crypto, _args->positional[0], seed,
                                 _args->no_passphrase ? NULL : passphrase,
                                 length, log2_n, 0)
                 ? D_DKEY_EXIT_OK
                 : D_DKEY_EXIT_FAILED;
    d_crypto_wipe(seed, sizeof(seed));
    d_crypto_wipe(passphrase, sizeof(passphrase));

    if (status != D_DKEY_EXIT_OK)
    {
        return status;
    }

    if (!d_dkey_write_key(_args->positional[1], D_DKEY_PUBLIC_MAGIC,
                          public_key, 0, 0))
    {
        fprintf(stderr, "dkey: %s was written, but not its public key, "
                "which is:\n", _args->positional[0]);
        d_dkey_print_public(public_key);

        return D_DKEY_EXIT_FAILED;
    }

    if (_args->no_passphrase)
    {
        printf("made %s (in the clear) and %s\n", _args->positional[0],
               _args->positional[1]);
    }
    else
    {
        printf("made %s (encrypted; scrypt N = 2^%u) and %s\n",
               _args->positional[0], (unsigned)log2_n,
               _args->positional[1]);
    }

    return D_DKEY_EXIT_OK;
}

/**
 * @brief passwd: a secret key file's passphrase changed, given, or taken
 *        away; the file is replaced by a rename.
 *
 * @param[in] _crypto  the context.
 * @param[in] _args    the command line.
 * @return an exit status.
 */
static int
d_dkey_passwd(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    unsigned char seed[32];
    char          passphrase[D_DKEY_PASSPHRASE_ROOM];
    size_t        length = 0;
    uint32_t      log2_n = 0;
    int           ok;

    if ( (_args->count != 1) ||
         ( (_args->no_passphrase) &&
           (_args->new_passphrase_file) ) )
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if (!d_dkey_kdf(_args, &log2_n))
    {
        return D_DKEY_EXIT_USAGE;
    }

    if (!d_dkey_read_secret(_crypto, _args, _args->positional[0], seed))
    {
        return D_DKEY_EXIT_FAILED;
    }

    ok = ( (_args->no_passphrase) ||
           (d_dkey_new_passphrase(_args->new_passphrase_file,
                                  _args->positional[0], passphrase,
                                  &length)) ) &&
         (d_dkey_write_secret(_crypto, _args->positional[0], seed,
                              _args->no_passphrase ? NULL : passphrase,
                              length, log2_n, 1));
    d_crypto_wipe(seed, sizeof(seed));
    d_crypto_wipe(passphrase, sizeof(passphrase));

    if (!ok)
    {
        return D_DKEY_EXIT_FAILED;
    }

    if (_args->no_passphrase)
    {
        printf("%s is now in the clear\n", _args->positional[0]);
    }
    else
    {
        printf("%s is encrypted with its new passphrase (scrypt N = 2^%u)\n",
               _args->positional[0], (unsigned)log2_n);
    }

    return D_DKEY_EXIT_OK;
}

/**
 * @brief public: the public key in a key file: a public one's, or a secret
 *        one's, derived (an encrypted one needs its passphrase).
 *
 * @param[in] _crypto  the context.
 * @param[in] _args    the command line.
 * @return an exit status.
 */
static int
d_dkey_public(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    unsigned char seed[32];
    unsigned char public_key[32];
    char          head[512];
    size_t        length = 0;

    if (_args->count != 1)
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    // which kind: the first line says; a secret one is read again, with
    // the checks a secret key file gets
    memset(head, 0, sizeof(head));

    if (!d_dkey_read_small(_args->positional[0], head, sizeof(head), &length,
                           0))
    {
        return D_DKEY_EXIT_FAILED;
    }

    if ( (length > strlen(D_DKEY_PUBLIC_MAGIC)) &&
         (memcmp(head, D_DKEY_PUBLIC_MAGIC "\n",
                 strlen(D_DKEY_PUBLIC_MAGIC) + 1u) == 0) )
    {
        d_crypto_wipe(head, sizeof(head));

        if (!d_dkey_read_public(_args->positional[0], public_key))
        {
            return D_DKEY_EXIT_FAILED;
        }
    }
    else
    {
        d_crypto_wipe(head, sizeof(head));

        if (!d_dkey_read_secret(_crypto, _args, _args->positional[0], seed))
        {
            return D_DKEY_EXIT_FAILED;
        }

        const int status = d_crypto_sign_public(_crypto, D_CRYPTO_ALG_ED25519,
                                                seed, sizeof(seed),
                                                public_key,
                                                sizeof(public_key));

        d_crypto_wipe(seed, sizeof(seed));

        if (status != D_CRYPTO_STATUS_OK)
        {
            fprintf(stderr, "dkey: %s\n", d_crypto_status_name(status));

            return D_DKEY_EXIT_FAILED;
        }
    }

    d_dkey_print_public(public_key);

    return D_DKEY_EXIT_OK;
}

/**
 * @brief Strips one line end, LF or CR LF, from the end of a text.
 *
 * @param[in]     _text    the text.
 * @param[in,out] _length  its length.
 */
static void
d_dkey_chomp(
    const char* _text,
    size_t*     _length
)
{
    if ( (*_length > 0) &&
         (_text[*_length - 1u] == '\n') )
    {
        *_length -= 1u;

        if ( (*_length > 0) &&
             (_text[*_length - 1u] == '\r') )
        {
            *_length -= 1u;
        }
    }

    return;
}

/**
 * @brief import: a public key file made from a key's public half as a
 *        token, an HSM or a key service gives it: 32 raw bytes, 64
 *        hexadecimal digits, or DER SubjectPublicKeyInfo.
 *
 * @param[in] _crypto  unused.
 * @param[in] _args    the command line.
 * @return an exit status.
 */
static int
d_dkey_import(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    // SEQUENCE { SEQUENCE { OID 1.3.101.112 } BIT STRING (32 bytes) }
    static const unsigned char DER[12] =
    {
        0x30, 0x2a, 0x30, 0x05, 0x06, 0x03, 0x2b, 0x65, 0x70, 0x03, 0x21, 0x00
    };
    unsigned char key[32];
    char          data[4096];
    size_t        length = 0;
    int           ok     = 0;

    (void)_crypto;

    if (_args->count != 2)
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if (!d_dkey_read_small(_args->positional[0], data, sizeof(data), &length,
                           0))
    {
        return D_DKEY_EXIT_FAILED;
    }

    if (length == 32u)
    {
        memcpy(key, data, 32);
        ok = 1;
    }
    else if ( (length == 44u) &&
              (memcmp(data, DER, sizeof(DER)) == 0) )
    {
        memcpy(key, data + sizeof(DER), 32);
        ok = 1;
    }
    else
    {
        d_dkey_chomp(data, &length);
        ok = ( (length == 64u) &&
               (d_crypto_hex_decode(data, 64, key, 32) ==
                D_CRYPTO_STATUS_OK) );
    }

    if (!ok)
    {
        fprintf(stderr, "dkey: not a raw, hexadecimal or DER Ed25519 public "
                "key: %s (for PEM: openssl pkey -pubin -outform DER)\n",
                _args->positional[0]);

        return D_DKEY_EXIT_FAILED;
    }

    if (d_crypto_ed25519_check_public(key) != D_CRYPTO_STATUS_OK)
    {
        fprintf(stderr, "dkey: refused: %s holds a key no signature may be "
                "trusted under\n", _args->positional[0]);

        return D_DKEY_EXIT_FAILED;
    }

    if (!d_dkey_write_key(_args->positional[1], D_DKEY_PUBLIC_MAGIC, key, 0,
                          0))
    {
        return D_DKEY_EXIT_FAILED;
    }

    d_dkey_print_public(key);

    return D_DKEY_EXIT_OK;
}

/**
 * @brief Copies a string into a signature's field.
 *
 * @param[out] _field  the field.
 * @param[in]  _size   its size.
 * @param[in]  _value  the string.
 * @return 1 when it fits.
 */
static int
d_dkey_field(
    char*       _field,
    size_t      _size,
    const char* _value
)
{
    const size_t length = strlen(_value);

    if (length >= _size)
    {
        return 0;
    }

    memcpy(_field, _value, length + 1u);

    return 1;
}

/**
 * @brief Fills a signature's name, version, platform and ABI from the
 *        command line, and checks them as a signature's are checked, before
 *        a module is read or a passphrase asked for.
 *
 * @param[in]  _args  the command line.
 * @param[out] _sig   the fields, zeroed first.
 * @return 1 when they are in shape; a message is printed otherwise.
 */
static int
d_dkey_fields(
    const struct dj_dkey_args* _args,
    struct dj_dynload_sig*     _sig
)
{
    char     text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    size_t   length = 0;
    uint32_t parts[3];
    int      status;

    memset(_sig, 0, sizeof(*_sig));

    if ( (!d_dkey_field(_sig->name, sizeof(_sig->name), _args->name))  ||
         (!d_dkey_field(_sig->version, sizeof(_sig->version),
                        _args->version))                               ||
         (!d_dkey_field(_sig->platform, sizeof(_sig->platform),
                        _args->platform ? _args->platform
                                        : D_ENV_DYNLOAD_PLATFORM)) )
    {
        fputs("dkey: a name, version or platform is too long\n", stderr);

        return 0;
    }

    _sig->abi = D_DYNLOAD_ABI;

    // the signature's own checks, with a stand-in for the module's size
    _sig->size = 1u;
    status     = d_dynload_sig_prepare(_sig, text, sizeof(text), &length);
    _sig->size = 0u;

    if (status == D_DYNLOAD_STATUS_OK)
    {
        return 1;
    }

    if (d_dynload_version_parse(_sig->version, parts) != D_DYNLOAD_STATUS_OK)
    {
        fprintf(stderr, "dkey: --version takes MAJOR.MINOR.PATCH, such as "
                "1.0.0, with no leading zeros: not %s\n", _sig->version);
    }
    else
    {
        fprintf(stderr, "dkey: --name takes a lowercase letter, then "
                "lowercase letters, digits and '_'; --platform takes "
                "lowercase letters, digits, '_' and '-': not %s for %s\n",
                _sig->name, _sig->platform);
    }

    return 0;
}

/**
 * @brief Checks a module's size, read by d_dkey_hash: 1 byte at least, and
 *        no more than a loader of this build accepts.
 *
 * @param[in] _path  the module.
 * @param[in] _size  its size.
 * @return 1 when a signature may be made for it; a message is printed
 *         otherwise.
 */
static int
d_dkey_module_size(
    const char* _path,
    size_t      _size
)
{
    if (_size == 0)
    {
        fprintf(stderr, "dkey: refused: %s is empty\n", _path);

        return 0;
    }

    if (_size > (size_t)D_INTERNAL_DYNLOAD_MODULE_MAX)
    {
        fprintf(stderr, "dkey: refused: %s is larger than a loader accepts "
                "(D_CFG_DYNLOAD_MODULE_MAX: %lu bytes)\n", _path,
                (unsigned long)D_INTERNAL_DYNLOAD_MODULE_MAX);

        return 0;
    }

    return 1;
}

/**
 * @brief Makes a path: a file's, with a suffix.
 *
 * @param[out] _out     the room.
 * @param[in]  _size    its size.
 * @param[in]  _path    the file.
 * @param[in]  _suffix  the suffix.
 * @return 1 when it fits; a message is printed otherwise.
 */
static int
d_dkey_beside(
    char*       _out,
    size_t      _size,
    const char* _path,
    const char* _suffix
)
{
    if (snprintf(_out, _size, "%s%s", _path, _suffix) >= (int)_size)
    {
        fputs("dkey: path too long\n", stderr);

        return 0;
    }

    return 1;
}

/**
 * @brief sign: a module's signature, written beside it.
 *
 * @param[in] _crypto  the context.
 * @param[in] _args    the command line.
 * @return an exit status.
 */
static int
d_dkey_sign(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    struct dj_dynload_sig sig;
    unsigned char         seed[32];
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  path[4096];
    size_t                length = 0;

    if ( (_args->count != 2)  ||
         (!_args->name)       ||
         (!_args->version) )
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if ( (!d_dkey_fields(_args, &sig)) ||
         (!d_dkey_beside(path, sizeof(path), _args->positional[1],
                         D_ENV_DYNLOAD_SIGNATURE_SUFFIX)) )
    {
        return D_DKEY_EXIT_USAGE;
    }

    if ( (!d_dkey_hash(_crypto, _args->positional[1], sig.digest,
                       &sig.size))                              ||
         (!d_dkey_module_size(_args->positional[1], sig.size))  ||
         (!d_dkey_read_secret(_crypto, _args, _args->positional[0], seed)) )
    {
        return D_DKEY_EXIT_FAILED;
    }

    const int status = d_dynload_sig_write(_crypto, &sig, seed, text,
                                           sizeof(text), &length);

    d_crypto_wipe(seed, sizeof(seed));

    if (status != D_DYNLOAD_STATUS_OK)
    {
        fprintf(stderr, "dkey: cannot sign: %s\n",
                d_dynload_status_name(status));

        return D_DKEY_EXIT_FAILED;
    }

    if (!d_dkey_write(_args->output ? _args->output : path, text, length,
                      0, 1))
    {
        return D_DKEY_EXIT_FAILED;
    }

    printf("signed %s %s for %s: %s\n", sig.name, sig.version, sig.platform,
           _args->output ? _args->output : path);

    return D_DKEY_EXIT_OK;
}

/**
 * @brief prepare: the bytes a key held elsewhere must sign, as they are,
 *        written to MODULE.tosign.
 *
 * @param[in] _crypto  the context.
 * @param[in] _args    the command line.
 * @return an exit status.
 */
static int
d_dkey_prepare(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    struct dj_dynload_sig sig;
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  path[4096];
    size_t                length = 0;

    if ( (_args->count != 2)  ||
         (!_args->name)       ||
         (!_args->version) )
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if ( (!d_dkey_fields(_args, &sig)) ||
         (!d_dkey_beside(path, sizeof(path), _args->positional[1],
                         D_DKEY_TOSIGN_SUFFIX)) )
    {
        return D_DKEY_EXIT_USAGE;
    }

    if ( (!d_dkey_read_public(_args->positional[0], sig.key))  ||
         (!d_dkey_hash(_crypto, _args->positional[1], sig.digest,
                       &sig.size))                             ||
         (!d_dkey_module_size(_args->positional[1], sig.size)) )
    {
        return D_DKEY_EXIT_FAILED;
    }

    const int status = d_dynload_sig_prepare(&sig, text, sizeof(text),
                                             &length);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        fprintf(stderr, "dkey: cannot prepare: %s\n",
                d_dynload_status_name(status));

        return D_DKEY_EXIT_FAILED;
    }

    if (!d_dkey_write(_args->output ? _args->output : path, text, length,
                      0, 1))
    {
        return D_DKEY_EXIT_FAILED;
    }

    printf("prepared %s %s for %s: %s, %lu bytes to sign as they are\n",
           sig.name, sig.version, sig.platform,
           _args->output ? _args->output : path, (unsigned long)length);

    return D_DKEY_EXIT_OK;
}

/**
 * @brief attach: a signature made elsewhere, checked against the prepared
 *        bytes, the public key and the module, then written as MODULE.djsig.
 *
 * @param[in] _crypto  the context.
 * @param[in] _args    the command line.
 * @return an exit status.
 */
static int
d_dkey_attach(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    struct dj_dynload_sig sig;
    unsigned char         public_key[32];
    unsigned char         signature[64];
    unsigned char         digest[64];
    char                  prepared[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  given[512];
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX];
    char                  input[4096];
    char                  path[4096];
    size_t                prepared_length = 0;
    size_t                given_length    = 0;
    size_t                length          = 0;
    size_t                size            = 0;
    int                   status;

    if (_args->count != 3)
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if ( (!d_dkey_beside(input, sizeof(input), _args->positional[1],
                         D_DKEY_TOSIGN_SUFFIX)) ||
         (!d_dkey_beside(path, sizeof(path), _args->positional[1],
                         D_ENV_DYNLOAD_SIGNATURE_SUFFIX)) )
    {
        return D_DKEY_EXIT_USAGE;
    }

    if ( (!d_dkey_read_public(_args->positional[0], public_key))      ||
         (!d_dkey_read_small(_args->input ? _args->input : input, prepared,
                             sizeof(prepared), &prepared_length, 0))  ||
         (!d_dkey_read_small(_args->positional[2], given, sizeof(given),
                             &given_length, 0)) )
    {
        return D_DKEY_EXIT_FAILED;
    }

    // the signature: 64 raw bytes, or 128 hexadecimal digits
    if (given_length != 64u)
    {
        d_dkey_chomp(given, &given_length);

        if ( (given_length != 128u) ||
             (d_crypto_hex_decode(given, 128, signature, 64) !=
              D_CRYPTO_STATUS_OK) )
        {
            fprintf(stderr, "dkey: not a 64-byte signature, raw or in "
                    "hexadecimal: %s\n", _args->positional[2]);

            return D_DKEY_EXIT_FAILED;
        }
    }
    else
    {
        memcpy(signature, given, 64);
    }

    status = d_dynload_sig_attach(_crypto, prepared, prepared_length,
                                  signature, text, sizeof(text), &length,
                                  &sig);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        if (status == D_DYNLOAD_STATUS_MALFORMED)
        {
            fprintf(stderr, "dkey: %s is not what dkey prepare writes\n",
                    _args->input ? _args->input : input);
        }
        else if (status == D_DYNLOAD_STATUS_BAD_SIGNATURE)
        {
            fprintf(stderr, "dkey: the signature does not verify: it is not "
                    "the key's signature of exactly the prepared bytes\n");
        }
        else
        {
            fprintf(stderr, "dkey: cannot attach: %s\n",
                    d_dynload_status_name(status));
        }

        return D_DKEY_EXIT_FAILED;
    }

    if (memcmp(sig.key, public_key, sizeof(public_key)) != 0)
    {
        fprintf(stderr, "dkey: refused: prepared for another key than %s\n",
                _args->positional[0]);

        return D_DKEY_EXIT_FAILED;
    }

    if ( ( (_args->name) &&
           (strcmp(_args->name, sig.name) != 0) )        ||
         ( (_args->version) &&
           (strcmp(_args->version, sig.version) != 0) )  ||
         ( (_args->platform) &&
           (strcmp(_args->platform, sig.platform) != 0) ) )
    {
        fprintf(stderr, "dkey: refused: prepared as %s %s for %s\n",
                sig.name, sig.version, sig.platform);

        return D_DKEY_EXIT_FAILED;
    }

    if (!d_dkey_hash(_crypto, _args->positional[1], digest, &size))
    {
        return D_DKEY_EXIT_FAILED;
    }

    if ( (size != sig.size) ||
         (!d_crypto_equal(digest, sig.digest, sizeof(digest))) )
    {
        fprintf(stderr, "dkey: refused: %s is not the module that was "
                "prepared (changed since?)\n", _args->positional[1]);

        return D_DKEY_EXIT_FAILED;
    }

    if (!d_dkey_write(_args->output ? _args->output : path, text, length,
                      0, 1))
    {
        return D_DKEY_EXIT_FAILED;
    }

    printf("signed %s %s for %s: %s\n", sig.name, sig.version, sig.platform,
           _args->output ? _args->output : path);

    return D_DKEY_EXIT_OK;
}

/**
 * @brief verify: a module checked against its signature and a public key,
 *        as a loader checks it.
 *
 * @param[in] _crypto  the context.
 * @param[in] _args    the command line.
 * @return an exit status: 0 only for a module that verifies.
 */
static int
d_dkey_verify(
    const struct dj_crypto*    _crypto,
    const struct dj_dkey_args* _args
)
{
    struct dj_dynload_sig sig;
    unsigned char         public_key[32];
    unsigned char         digest[64];
    char                  text[D_CFG_DYNLOAD_SIGNATURE_MAX + 1];
    char                  path[4096];
    size_t                length = 0;
    size_t                size   = 0;

    if (_args->count != 2)
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if (!d_dkey_beside(path, sizeof(path), _args->positional[1],
                       D_ENV_DYNLOAD_SIGNATURE_SUFFIX))
    {
        return D_DKEY_EXIT_USAGE;
    }

    if ( (!d_dkey_read_public(_args->positional[0], public_key)) ||
         (!d_dkey_read_small(path, text, sizeof(text), &length, 0)) )
    {
        return D_DKEY_EXIT_FAILED;
    }

    if (d_dynload_sig_parse(text, length, &sig) != D_DYNLOAD_STATUS_OK)
    {
        fprintf(stderr, "dkey: FAILED: malformed signature: %s\n", path);

        return D_DKEY_EXIT_FAILED;
    }

    if (memcmp(sig.key, public_key, sizeof(public_key)) != 0)
    {
        fprintf(stderr, "dkey: FAILED: signed by another key: %s\n", path);

        return D_DKEY_EXIT_FAILED;
    }

    if (d_dynload_sig_verify(_crypto, text, length, &sig) !=
        D_DYNLOAD_STATUS_OK)
    {
        fprintf(stderr, "dkey: FAILED: the signature does not verify: "
                "%s\n", path);

        return D_DKEY_EXIT_FAILED;
    }

    if ( ( (_args->name) &&
           (strcmp(_args->name, sig.name) != 0) ) ||
         ( (_args->platform) &&
           (strcmp(_args->platform, sig.platform) != 0) ) )
    {
        fprintf(stderr, "dkey: FAILED: signed as %s for %s\n", sig.name,
                sig.platform);

        return D_DKEY_EXIT_FAILED;
    }

    if (!d_dkey_hash(_crypto, _args->positional[1], digest, &size))
    {
        return D_DKEY_EXIT_FAILED;
    }

    if ( (size != sig.size) ||
         (!d_crypto_equal(digest, sig.digest, sizeof(digest))) )
    {
        fprintf(stderr, "dkey: FAILED: the module's bytes are not the "
                "signed ones: %s\n", _args->positional[1]);

        return D_DKEY_EXIT_FAILED;
    }

    printf("ok: %s %s for %s\n", sig.name, sig.version, sig.platform);

    return D_DKEY_EXIT_OK;
}

/**
 * @brief env: what cryptographic tools this machine has.
 *
 * @param[in] _args  the command line.
 * @return an exit status.
 */
static int
d_dkey_env(
    const struct dj_dkey_args* _args
)
{
    struct dj_crypto_env_report report;
    char                        text[4096];
    size_t                      needed = 0;

    if (_args->count != 0)
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    (void)d_crypto_env_probe(&report);
    (void)d_crypto_env_format(&report, text, sizeof(text), &needed);
    fputs(text, stdout);
    printf("module platform: %s\n", D_ENV_DYNLOAD_PLATFORM);

    return D_DKEY_EXIT_OK;
}

/**
 * @brief Reads the command line.
 *
 * @param[in]  _argc  the count.
 * @param[in]  _argv  the arguments.
 * @param[out] _args  what they say.
 * @return 1 when they are in shape.
 */
static int
d_dkey_parse(
    int                  _argc,
    char**               _argv,
    struct dj_dkey_args* _args
)
{
    int i;

    memset(_args, 0, sizeof(*_args));

    for (i = 1; i < _argc; ++i)
    {
        const char*  arg    = _argv[i];
        const char** option = NULL;

        if (strcmp(arg, "--name") == 0)
        {
            option = &_args->name;
        }
        else if (strcmp(arg, "--version") == 0)
        {
            option = &_args->version;
        }
        else if (strcmp(arg, "--platform") == 0)
        {
            option = &_args->platform;
        }
        else if (strcmp(arg, "--output") == 0)
        {
            option = &_args->output;
        }
        else if (strcmp(arg, "--input") == 0)
        {
            option = &_args->input;
        }
        else if (strcmp(arg, "--backend") == 0)
        {
            option = &_args->backend;
        }
        else if (strcmp(arg, "--passphrase-file") == 0)
        {
            option = &_args->passphrase_file;
        }
        else if (strcmp(arg, "--new-passphrase-file") == 0)
        {
            option = &_args->new_passphrase_file;
        }
        else if (strcmp(arg, "--kdf-log2") == 0)
        {
            option = &_args->kdf_log2;
        }
        else if (strcmp(arg, "--no-passphrase") == 0)
        {
            if (_args->no_passphrase)
            {
                return 0;
            }

            _args->no_passphrase = 1;

            continue;
        }

        if (option)
        {
            if ( (i + 1 >= _argc) ||
                 (*option) )
            {
                return 0;
            }

            *option = _argv[++i];
        }
        else if ( (arg[0] == '-') &&
                  (arg[1] != '\0') )
        {
            return 0;
        }
        else if (!_args->command)
        {
            _args->command = arg;
        }
        else if (_args->count < 3)
        {
            _args->positional[_args->count] = arg;
            _args->count += 1;
        }
        else
        {
            return 0;
        }
    }

    return _args->command != NULL;
}

/*
main
  The command line, the crypto context its --backend asks for, and the
command.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    struct dj_dkey_args args;
    struct dj_crypto    crypto;
    uint32_t            backend = D_CRYPTO_BACKEND_BUILTIN;
    int                 status;

    if ( (_argc == 2) &&
         ( (strcmp(_argv[1], "--help") == 0) ||
           (strcmp(_argv[1], "-h") == 0) ) )
    {
        d_dkey_usage(stdout);

        return D_DKEY_EXIT_OK;
    }

    if ( (_argc == 2) &&
         (strcmp(_argv[1], "--version") == 0) )
    {
        printf("dkey (djinterp %s), modules for %s\n", D_VERSION_STRING,
               D_ENV_DYNLOAD_PLATFORM);

        return D_DKEY_EXIT_OK;
    }

    if ( (!d_dkey_parse(_argc, _argv, &args)) ||
         ( (args.backend) &&
           (d_crypto_backend_parse(args.backend, &backend) !=
            D_CRYPTO_STATUS_OK) ) )
    {
        d_dkey_usage(stderr);

        return D_DKEY_EXIT_USAGE;
    }

    if (d_crypto_init(&crypto, backend) != D_CRYPTO_STATUS_OK)
    {
        fputs("dkey: cannot make a crypto context\n", stderr);

        return D_DKEY_EXIT_FAILED;
    }

    if (strcmp(args.command, "gen") == 0)
    {
        status = d_dkey_gen(&crypto, &args);
    }
    else if (strcmp(args.command, "passwd") == 0)
    {
        status = d_dkey_passwd(&crypto, &args);
    }
    else if (strcmp(args.command, "public") == 0)
    {
        status = d_dkey_public(&crypto, &args);
    }
    else if (strcmp(args.command, "import") == 0)
    {
        status = d_dkey_import(&crypto, &args);
    }
    else if (strcmp(args.command, "sign") == 0)
    {
        status = d_dkey_sign(&crypto, &args);
    }
    else if (strcmp(args.command, "prepare") == 0)
    {
        status = d_dkey_prepare(&crypto, &args);
    }
    else if (strcmp(args.command, "attach") == 0)
    {
        status = d_dkey_attach(&crypto, &args);
    }
    else if (strcmp(args.command, "verify") == 0)
    {
        status = d_dkey_verify(&crypto, &args);
    }
    else if (strcmp(args.command, "env") == 0)
    {
        status = d_dkey_env(&args);
    }
    else
    {
        d_dkey_usage(stderr);
        status = D_DKEY_EXIT_USAGE;
    }

    d_crypto_fini(&crypto);

    return status;
}

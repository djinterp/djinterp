/*******************************************************************************
* djinterp [wasm]                                                       string.c
*
* The <string.h> functions. memcpy, memmove and memset lower to
* bulk-memory instructions; the rest are loops over bytes.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/string.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <string.h>  // corresponding header
#include <errno.h>   // its names, for strerror
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf


/*
memcpy
  As C's memcpy.
*/
void*
memcpy(
    void*       _dst,
    const void* _src,
    size_t      _size
)
{
    __builtin_memcpy(_dst,
                     _src,
                     _size);

    return _dst;
}

/*
memmove
  As C's memmove.
*/
void*
memmove(
    void*       _dst,
    const void* _src,
    size_t      _size
)
{
    __builtin_memmove(_dst,
                      _src,
                      _size);

    return _dst;
}

/*
memset
  As C's memset.
*/
void*
memset(
    void*  _dst,
    int    _byte,
    size_t _size
)
{
    __builtin_memset(_dst,
                     _byte,
                     _size);

    return _dst;
}

/*
memcmp
  As C's memcmp.
*/
int
memcmp(
    const void* _a,
    const void* _b,
    size_t      _size
)
{
    const unsigned char* a = (const unsigned char*)_a;
    const unsigned char* b = (const unsigned char*)_b;

    for (size_t i = 0; i < _size; ++i)
    {
        if (a[i] != b[i])
        {
            return (int)a[i] - (int)b[i];
        }
    }

    return 0;
}

/*
memchr
  As C's memchr.
*/
void*
memchr(
    const void* _block,
    int         _byte,
    size_t      _size
)
{
    const unsigned char* p = (const unsigned char*)_block;

    for (size_t i = 0; i < _size; ++i)
    {
        if (p[i] == (unsigned char)_byte)
        {
            return (void*)(p + i);
        }
    }

    return NULL;
}

/*
strlen
  As C's strlen.
*/
size_t
strlen(
    const char* _text
)
{
    size_t n = 0;

    while (_text[n] != '\0')
    {
        ++n;
    }

    return n;
}

/*
strcmp
  As C's strcmp.
*/
int
strcmp(
    const char* _a,
    const char* _b
)
{
    while ( (*_a != '\0') &&
            (*_a == *_b) )
    {
        ++_a;
        ++_b;
    }

    return (int)(unsigned char)*_a - (int)(unsigned char)*_b;
}

/*
strncmp
  As C's strncmp.
*/
int
strncmp(
    const char* _a,
    const char* _b,
    size_t      _size
)
{
    for (size_t i = 0; i < _size; ++i)
    {
        if ( (_a[i] != _b[i]) ||
             (_a[i] == '\0') )
        {
            return (int)(unsigned char)_a[i] - (int)(unsigned char)_b[i];
        }
    }

    return 0;
}

/*
strchr
  As C's strchr.
*/
char*
strchr(
    const char* _text,
    int         _c
)
{
    for (;; ++_text)
    {
        if (*_text == (char)_c)
        {
            return (char*)_text;
        }

        if (*_text == '\0')
        {
            return NULL;
        }
    }
}

/*
strrchr
  As C's strrchr.
*/
char*
strrchr(
    const char* _text,
    int         _c
)
{
    const char* found = NULL;

    for (;; ++_text)
    {
        if (*_text == (char)_c)
        {
            found = _text;
        }

        if (*_text == '\0')
        {
            return (char*)found;
        }
    }
}

/*
strstr
  As C's strstr.
*/
char*
strstr(
    const char* _text,
    const char* _part
)
{
    const size_t n = strlen(_part);

    for (; *_text != '\0'; ++_text)
    {
        if (strncmp(_text,
                    _part,
                    n) == 0)
        {
            return (char*)_text;
        }
    }

    return (n == 0) ? (char*)_text : NULL;
}

/*
strspn
  As C's strspn.
*/
size_t
strspn(
    const char* _text,
    const char* _set
)
{
    size_t n = 0;

    while ( (_text[n] != '\0') &&
            (strchr(_set,
                    _text[n]) != NULL) )
    {
        ++n;
    }

    return n;
}

/*
strcspn
  As C's strcspn.
*/
size_t
strcspn(
    const char* _text,
    const char* _set
)
{
    size_t n = 0;

    while ( (_text[n] != '\0') &&
            (strchr(_set,
                    _text[n]) == NULL) )
    {
        ++n;
    }

    return n;
}

/*
strcpy
  As C's strcpy.
*/
char*
strcpy(
    char*       _dst,
    const char* _src
)
{
    memcpy(_dst,
           _src,
           strlen(_src) + 1u);

    return _dst;
}

/*
strncpy
  As C's strncpy.
*/
char*
strncpy(
    char*       _dst,
    const char* _src,
    size_t      _size
)
{
    size_t i = 0;

    // the source, up to its terminator or _size
    while ( (i < _size) &&
            (_src[i] != '\0') )
    {
        _dst[i] = _src[i];
        ++i;
    }

    for (; i < _size; ++i)
    {
        _dst[i] = '\0';
    }

    return _dst;
}

/*
strpbrk
  As C's strpbrk.
*/
char*
strpbrk(
    const char* _text,
    const char* _set
)
{
    _text += strcspn(_text,
                     _set);

    return (*_text != '\0') ? (char*)_text : NULL;
}

// what each of errno.h's names means, in a few words
static const struct
{
    int         number;
    const char* text;
} g_errors[] = {
    { 0, "No error" },
    { E2BIG, "An argument list too long" },
    { EACCES, "Permission denied" },
    { EADDRINUSE, "The address is in use" },
    { EADDRNOTAVAIL, "The address is not available" },
    { EAFNOSUPPORT, "The address family is not supported" },
    { EAGAIN, "Not now: try again" },
    { EALREADY, "Already under way" },
    { EBADF, "No such stream" },
    { EBADMSG, "A bad message" },
    { EBUSY, "Busy" },
    { ECANCELED, "Cancelled" },
    { ECHILD, "No child" },
    { ECONNABORTED, "The connection was aborted" },
    { ECONNREFUSED, "The connection was refused" },
    { ECONNRESET, "The connection was reset" },
    { EDEADLK, "It would deadlock" },
    { EDESTADDRREQ, "A destination is needed" },
    { EDOM, "An argument outside a function's domain" },
    { EDQUOT, "Over quota" },
    { EEXIST, "It exists already" },
    { EFAULT, "A bad address" },
    { EFBIG, "A file too large" },
    { EHOSTUNREACH, "The host is unreachable" },
    { EIDRM, "The identifier was removed" },
    { EILSEQ, "Bytes that are not a character" },
    { EINPROGRESS, "In progress" },
    { EINTR, "Interrupted" },
    { EINVAL, "An argument no call accepts" },
    { EIO, "The device failed" },
    { EISCONN, "Already connected" },
    { EISDIR, "A directory" },
    { ELOOP, "Too many links" },
    { EMFILE, "Too many open files" },
    { EMLINK, "Too many links to it" },
    { EMSGSIZE, "A message too long" },
    { EMULTIHOP, "Multihop" },
    { ENAMETOOLONG, "A name too long" },
    { ENETDOWN, "The network is down" },
    { ENETRESET, "The network dropped it" },
    { ENETUNREACH, "The network is unreachable" },
    { ENFILE, "Too many open files in all" },
    { ENOBUFS, "No buffer space" },
    { ENODEV, "No such device" },
    { ENOENT, "No such file" },
    { ENOEXEC, "Not an executable" },
    { ENOLCK, "No lock left" },
    { ENOLINK, "The link is gone" },
    { ENOMEM, "No memory left to give" },
    { ENOMSG, "No such message" },
    { ENOPROTOOPT, "No such protocol option" },
    { ENOSPC, "The host had nowhere to put the bytes" },
    { ENOSYS, "The host does not offer this" },
    { ENOTCONN, "Not connected" },
    { ENOTDIR, "Not a directory" },
    { ENOTEMPTY, "Not empty" },
    { ENOTRECOVERABLE, "Not recoverable" },
    { ENOTSOCK, "Not a socket" },
    { ENOTSUP, "Not supported" },
    { ENOTTY, "Not a terminal" },
    { ENXIO, "No such device or address" },
    { EOVERFLOW, "A value too large for its type" },
    { EOWNERDEAD, "Its owner died" },
    { EPERM, "Not permitted" },
    { EPIPE, "The reader is gone" },
    { EPROTO, "A protocol error" },
    { EPROTONOSUPPORT, "The protocol is not supported" },
    { EPROTOTYPE, "The wrong protocol" },
    { ERANGE, "A result too large or too small to hold" },
    { EROFS, "Read only" },
    { ESPIPE, "It cannot seek" },
    { ESRCH, "No such process" },
    { ESTALE, "Stale" },
    { ETIMEDOUT, "Timed out" },
    { ETXTBSY, "The text is busy" },
    { EXDEV, "Across devices" },
    { ENOTCAPABLE, "Not capable" },
};

/*
strerror
  Strerror: a number that is none of them is "Unknown error N", held until
the next such call
*/
char*
strerror(
    int _errno
)
{
    static char unknown[32];  // filled before it is read

    for (size_t i = 0; i < sizeof(g_errors) / sizeof(g_errors[0]); ++i)
    {
        if (g_errors[i].number == _errno)
        {
            return (char*)g_errors[i].text;
        }
    }

    snprintf(unknown,
             sizeof(unknown),
             "Unknown error %d",
             _errno);

    return unknown;
}

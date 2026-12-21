/*******************************************************************************
* djinterp [wasm]                                                         file.c
*
* Files, for a wasm32 build: those the host holds, read through its
* d_host_read, and none written.
*   fopen opens a file for reading ("r", "rb"), when the host holds it: NULL
* with ENOENT when it holds no such file, and ENOSYS when it holds no files
* at all. A mode that would write ("w", "a", "+") gets NULL and EROFS, as do
* remove, rename and tmpfile: to a module, its host's files are read only.
* A stream reads ahead a buffer at a time, and fseek, ftell, rewind, ungetc
* (one byte) and feof work as C has them; SEEK_END reads the file through
* to find its end. freopen gets NULL and ENOSYS.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/file.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <stdio.h>     // corresponding header
#include <errno.h>     // errno, EBADF, EINVAL, ENOENT, ENOSYS, EROFS, ...
#include <limits.h>    // LONG_MAX
#include <stddef.h>    // size_t, NULL
#include <stdint.h>    // int32_t, uint32_t
#include <stdlib.h>    // malloc, free
#include <string.h>    // strlen, strchr, memcpy
#include "internal.h"  // the stream, d_host_read


//==============================================================================
// 1.  OPENING AND CLOSING
//==============================================================================

/**
 * @brief The errno a failed d_host_read means.
 *
 * @param[in] _answer  d_host_read's answer.
 * @return ENOSYS for -2, ENOENT for -1, EIO for any other.
 *
 * What a failed d_host_read means.
 */
static
int
d_libc_read_error(
    int32_t _answer
)
{
    return (_answer == -2) ? ENOSYS
         : (_answer == -1) ? ENOENT
                           : EIO;
}

/*
fopen
  As C's fopen, for reading only: a mode that would write gets NULL, with
EROFS.
*/
FILE*
fopen(
    const char* _name,
    const char* _mode
)
{
    unsigned char probe = 0u;

    if ( (_name == NULL)    ||
         (_mode == NULL)    ||
         (_mode[0] != 'r')  ||
         (strchr(_mode,
                 '+') != NULL) )
    {
        errno = ( (_name == NULL) ||
                  (_mode == NULL) ) ? EINVAL : EROFS;

        return NULL;
    }

    // a read of no bytes says whether the host holds it
    const int32_t answer = d_host_read(_name,
                                       0u,
                                       &probe,
                                       0u);

    if (answer < 0)
    {
        errno = d_libc_read_error(answer);

        return NULL;
    }

    const size_t length = strlen(_name);
    FILE*        stream = (FILE*)malloc(sizeof(FILE) + D_LIBC_READ_AHEAD);
    char*        name   = (char*)malloc(length + 1u);

    if ( (stream == NULL) ||
         (name == NULL) )
    {
        free(stream);
        free(name);

        return NULL;
    }

    __builtin_memcpy(name,
                     _name,
                     length + 1u);
    stream->handle = D_LIBC_STREAM_FILE;
    stream->error  = 0;
    stream->eof    = 0;
    stream->name   = name;
    stream->buffer = (unsigned char*)(stream + 1);
    stream->base   = 0u;
    stream->held   = 0u;
    stream->at     = 0u;
    stream->pushed = EOF;

    return stream;
}

/*
fclose
  As C's fclose.
*/
int
fclose(
    FILE* _stream
)
{
    if (_stream == NULL)
    {
        errno = EBADF;

        return EOF;
    }

    // standard output and standard error stay
    if (_stream->handle == D_LIBC_STREAM_FILE)
    {
        free(_stream->name);
        free(_stream);
    }

    return 0;
}

/*
freopen
  NULL, with ENOSYS: a stream is not reopened.
*/
FILE*
freopen(
    const char* _name,
    const char* _mode,
    FILE*       _stream
)
{
    (void)_name;
    (void)_mode;
    (void)_stream;
    errno = ENOSYS;

    return NULL;
}

/*
remove
  -1, with EROFS: to a module, its host's files are read only.
*/
int
remove(
    const char* _name
)
{
    (void)_name;
    errno = EROFS;

    return -1;
}

/*
rename
  -1, with EROFS: to a module, its host's files are read only.
*/
int
rename(
    const char* _old,
    const char* _new
)
{
    (void)_old;
    (void)_new;
    errno = EROFS;

    return -1;
}

/*
tmpfile
  NULL, with EROFS: to a module, its host's files are read only.
*/
FILE*
tmpfile(void)
{
    errno = EROFS;

    return NULL;
}


//==============================================================================
// 2.  READING
//==============================================================================

/**
 * @brief Says whether a stream is a file's.
 *
 * @param[in,out] _stream  the stream; its error is set when it is not a file's.
 * @return nonzero for a file stream; 0, with errno EBADF, otherwise.
 *
 * A file stream, or EBADF and the stream's error.
 */
static
int
d_libc_readable(
    FILE* _stream
)
{
    if ( (_stream != NULL) &&
         (_stream->handle == D_LIBC_STREAM_FILE) )
    {
        return 1;
    }

    errno = EBADF;

    if (_stream != NULL)
    {
        _stream->error = 1;
    }

    return 0;
}

/**
 * @brief Reads the next buffer of a file.
 *
 * @param[in,out] _stream  the stream.
 * @return 1 when the buffer holds bytes; 0 at the end of the file; -1 for an
 *         error.
 *
 * The next buffer of the file; 1 when it holds bytes, 0 at the end, -1 for an
 * error.
 */
static
int
d_libc_fill(
    FILE* _stream
)
{
    _stream->base += _stream->held;
    _stream->held  = 0u;
    _stream->at    = 0u;

    const int32_t answer = d_host_read(_stream->name, _stream->base,
                                       _stream->buffer, D_LIBC_READ_AHEAD);

    if (answer < 0)
    {
        errno          = d_libc_read_error(answer);
        _stream->error = 1;

        return -1;
    }

    if (answer == 0)
    {
        _stream->eof = 1;

        return 0;
    }

    _stream->held = ((uint32_t)answer < D_LIBC_READ_AHEAD) ? (uint32_t)answer
                                                           : D_LIBC_READ_AHEAD;

    return 1;
}

/*
fgetc
  As C's fgetc.
*/
int
fgetc(
    FILE* _stream
)
{
    if (!d_libc_readable(_stream))
    {
        return EOF;
    }

    if (_stream->pushed != EOF)
    {
        const int c = _stream->pushed;

        _stream->pushed = EOF;

        return c;
    }

    if ( (_stream->at == _stream->held) &&
         (d_libc_fill(_stream) <= 0) )
    {
        return EOF;
    }

    return _stream->buffer[_stream->at++];
}

/*
getc
  As C's getc.
*/
int
getc(
    FILE* _stream
)
{
    return fgetc(_stream);
}

/*
ungetc
  As C's ungetc.
*/
int
ungetc(
    int   _c,
    FILE* _stream
)
{
    if ( (_c == EOF)                  ||
         (!d_libc_readable(_stream))  ||
         (_stream->pushed != EOF) )
    {
        return EOF;
    }

    _stream->pushed = (unsigned char)_c;
    _stream->eof    = 0;

    return (unsigned char)_c;
}

/*
fgets
  As C's fgets.
*/
char*
fgets(
    char* _text,
    int   _size,
    FILE* _stream
)
{
    int n = 0;
    int c = 0;

    if (_size <= 0)
    {
        return NULL;
    }

    while (n < _size - 1)
    {
        c = fgetc(_stream);

        if (c == EOF)
        {
            break;
        }

        _text[n++] = (char)c;

        if (c == '\n')
        {
            break;
        }
    }

    // nothing read before the end, or a read that failed, gives NULL
    if ( (n == 0) ||
         ( (c == EOF)         &&
           (_stream != NULL)  &&
           (!_stream->eof) ) )
    {
        return NULL;
    }

    _text[n] = '\0';

    return _text;
}

/*
fread
  As C's fread.
*/
size_t
fread(
    void*  _data,
    size_t _size,
    size_t _count,
    FILE*  _stream
)
{
    unsigned char* out  = (unsigned char*)_data;
    size_t         want = 0u;
    size_t         done = 0u;

    if ( (_size == 0u)   ||
         (_count == 0u)  ||
         (!d_libc_readable(_stream)) )
    {
        return 0u;
    }

    if (_count > (size_t)-1 / _size)
    {
        errno          = EINVAL;
        _stream->error = 1;

        return 0u;
    }

    want = _size * _count;

    if ( (_stream->pushed != EOF) &&
         (done < want) )
    {
        out[done++]     = (unsigned char)_stream->pushed;
        _stream->pushed = EOF;
    }

    while (done < want)
    {
        if ( (_stream->at == _stream->held) &&
             (d_libc_fill(_stream) <= 0) )
        {
            break;
        }

        const size_t ready = _stream->held - _stream->at;
        const size_t part  = (want - done < ready) ? want - done : ready;

        __builtin_memcpy(out + done,
                         _stream->buffer + _stream->at,
                         part);
        _stream->at += (uint32_t)part;
        done        += part;
    }

    return done / _size;
}


//==============================================================================
// 3.  THE PLACE
//==============================================================================

/**
 * @brief A file's length, read through to its end.
 *
 * @param[in,out] _stream  the stream.
 * @return the length in bytes; -1 for an error.
 *
 * A file's length, read through to its end.
 */
static
long
d_libc_length(
    FILE* _stream
)
{
    uint32_t length = 0u;

    for (;;)
    {
        const int32_t answer = d_host_read(_stream->name, length,
                                           _stream->buffer,
                                           D_LIBC_READ_AHEAD);

        if (answer < 0)
        {
            errno = d_libc_read_error(answer);

            return -1;
        }

        if (answer == 0)
        {
            return (long)length;
        }

        length += (uint32_t)answer;
    }
}

/**
 * @brief Where the next byte read from a file comes from.
 *
 * @param[in] _stream  the stream.
 * @return the place, in bytes from the file's start, one less while ungetc's
 *         byte is held.
 *
 * Where the next byte read comes from.
 */
static
long
d_libc_place(
    const FILE* _stream
)
{
    const long place = (long)(_stream->base + _stream->at);

    return (_stream->pushed != EOF) ? place - 1 : place;
}

/*
ftell
  As C's ftell.
*/
long
ftell(
    FILE* _stream
)
{
    if ( (_stream == NULL) ||
         (_stream->handle != D_LIBC_STREAM_FILE) )
    {
        errno = (_stream == NULL) ? EBADF : ESPIPE;

        return -1L;
    }

    return d_libc_place(_stream);
}

/*
fseek
  As C's fseek.
*/
int
fseek(
    FILE* _stream,
    long  _offset,
    int   _whence
)
{
    long from = 0;

    if ( (_stream == NULL) ||
         (_stream->handle != D_LIBC_STREAM_FILE) )
    {
        errno = (_stream == NULL) ? EBADF : ESPIPE;

        return -1;
    }

    if (_whence == SEEK_CUR)
    {
        from = d_libc_place(_stream);
    }
    else if (_whence == SEEK_END)
    {
        from = d_libc_length(_stream);

        if (from < 0)
        {
            _stream->error = 1;

            return -1;
        }
    }
    else if (_whence != SEEK_SET)
    {
        errno = EINVAL;

        return -1;
    }

    if ( ( (_offset < 0) &&
           (from + _offset < 0) ) ||
         ( (_offset > 0) &&
           (from > LONG_MAX - _offset) ) )
    {
        errno = EINVAL;

        return -1;
    }

    // the buffer is dropped; the next read starts at the new place
    _stream->base   = (uint32_t)(from + _offset);
    _stream->held   = 0u;
    _stream->at     = 0u;
    _stream->pushed = EOF;
    _stream->eof    = 0;

    return 0;
}

/*
rewind
  As C's rewind.
*/
void
rewind(
    FILE* _stream
)
{
    if (fseek(_stream,
              0L,
              SEEK_SET) == 0)
    {
        _stream->error = 0;
    }

    return;
}

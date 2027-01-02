/*******************************************************************************
* djinterp [text]                                                  text_source.c
*
* Text source: the text, whether the source owns it, and the offset where each
* line starts, found in one pass when the source is made.
*   A line is found from an offset by binary search over those starts.
*   Whole files are c/filesys's: d_file_read_all reads one, and
* d_file_write_all_with replaces one in one step and waits for the device. ISO C
* can do neither of those two, so where it is all there is, a part file is
* renamed over the target here.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/text_source.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.17
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_source.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memchr, strlen
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul
#include "../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_read_all, d_file_write_all_with
#include "../../../../inc/djinterp/c/filesys/file_ops.h"  // d_file_rename,
                                                          // d_file_unlink
#include "../../../../inc/djinterp/config/c/filesys/cfg_file_common.h"  // D_CFG_FILE_FREE, D_FILE_BACKEND_IS_STDC
#include "../../../../inc/djinterp/env/c/env_errno.h"  // errno, ENOMEM,
                                                       // ENAMETOOLONG


// dj_text_source
//   struct: the text; the copy, when the source owns one; and the offset
// where each line starts, in order.
struct dj_text_source
{
    const char* text;
    size_t      length;
    char*       owned;   // the text, when it is the source's own; else NULL
    size_t*     starts;  // where each line starts; NULL when there are none
    size_t      lines;
};

/**
 * @brief Counts the lines, then records where each starts: at 0, and after each
 *        newline that is not the text's last byte.
 *
 * @param[in,out] _source  the source, its text set.
 * @return true, or false without memory.
 */
static
bool
d_internal_text_source_index(
    struct dj_text_source* _source
)
{
    const char* const text  = _source->text;
    const size_t      total = _source->length;
    size_t            lines = 0u;
    size_t            at    = 0u;

    // each line runs to its newline, or to the end of the text
    while (at < total)
    {
        const char* const newline =
            (const char*)memchr(text + at,
                                '\n',
                                total - at);

        ++lines;
        at = (newline) ? (size_t)(newline - text) + 1u : total;
    }

    _source->lines = lines;

    if (lines == 0u)
    {
        return true;
    }

    size_t bytes;  // filled before it is read
    if (d_ckd_mul(&bytes,
                  lines,
                  sizeof(size_t)))
    {
        return false;
    }

    _source->starts = (size_t*)malloc(bytes);

    if (!_source->starts)
    {
        return false;
    }

    size_t line = 0u;
    for (at = 0u, line = 0u; line < lines; ++line)
    {
        _source->starts[line] = at;
        const char* newline = (const char*)memchr(text + at,
                                                  '\n',
                                                  total - at);
        at = (newline) ? (size_t)(newline - text) + 1u : total;
    }

    return true;
}

/**
 * @brief A source over _text, owned or not, with its lines indexed.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length in bytes.
 * @param[in] _owned   the text again when the source owns it, else NULL.
 * @return the source; NULL without memory.
 */
static
struct dj_text_source*
d_internal_text_source_make(
    const char* _text,
    size_t      _length,
    char*       _owned
)
{
    struct dj_text_source* const source =
        (struct dj_text_source*)malloc(sizeof(struct dj_text_source));

    if (!source)
    {
        return NULL;
    }

    source->text   = (_text) ? _text : "";
    source->length = _length;
    source->owned  = _owned;
    source->starts = NULL;
    source->lines  = 0u;

    if (!d_internal_text_source_index(source))
    {
        free(source);

        return NULL;
    }

    return source;
}

/*
d_text_source_new
  Copies the text, terminated, and indexes the copy.
*/
struct dj_text_source*
d_text_source_new(
    const char* _text,
    size_t      _length
)
{
    size_t bytes;  // filled before it is read

    // parameter validation first
    if ( ( (!_text) &&
           (_length > 0u) ) ||
         (d_ckd_add(&bytes,
                    _length,
                    1u)) )
    {
        return NULL;
    }

    char* copy = (char*)malloc(bytes);

    if (!copy)
    {
        return NULL;
    }

    if (_length > 0u)
    {
        memcpy(copy,
               _text,
               _length);
    }

    copy[_length]                 = '\0';
    struct dj_text_source* source = d_internal_text_source_make(copy,
                                                                _length,
                                                                copy);

    if (!source)
    {
        free(copy);
    }

    return source;
}

/*
d_text_source_borrow
  Indexes the caller's text, which must outlive the source.
*/
struct dj_text_source*
d_text_source_borrow(
    const char* _text,
    size_t      _length
)
{
    // parameter validation first
    if ( (!_text) &&
         (_length > 0u) )
    {
        return NULL;
    }

    return d_internal_text_source_make(_text,
                                       _length,
                                       NULL);
}

/*
d_text_source_read
  Reads the file whole, and gives the source the text.
*/
struct dj_text_source*
d_text_source_read(
    const char* _path
)
{
    size_t      length;  // filled before it is read
    char* const text = d_text_read(_path,
                                   &length);

    if (!text)
    {
        return NULL;
    }

    struct dj_text_source* source = d_internal_text_source_make(text,
                                                                length,
                                                                text);

    if (!source)
    {
        free(text);
    }

    return source;
}

/*
d_text_source_free
  Accepts NULL, as free does.
*/
void
d_text_source_free(
    struct dj_text_source* _source
)
{
    if (!_source)
    {
        return;
    }

    free(_source->owned);
    free(_source->starts);
    free(_source);

    return;
}

/*
d_text_source_text
  The text and its length.
*/
const char*
d_text_source_text(
    const struct dj_text_source* _source,
    size_t*                      _out_length
)
{
    if (_out_length)
    {
        *_out_length = (_source) ? _source->length : 0u;
    }

    return (_source) ? _source->text : NULL;
}

/*
d_text_source_line_count
  The lines the index found.
*/
size_t
d_text_source_line_count(
    const struct dj_text_source* _source
)
{
    return (_source) ? _source->lines : 0u;
}

/*
d_text_source_line
  A line ends where the next starts, less its newline; the last ends at its
newline, if it has one, or at the text's end.
*/
bool
d_text_source_line(
    const struct dj_text_source* _source,
    size_t                       _line,
    size_t*                      _out_start,
    size_t*                      _out_end
)
{
    // parameter validation first
    if ( (!_source)     ||
         (_line == 0u)  ||
         (_line > _source->lines) )
    {
        return false;
    }

    size_t start = _source->starts[_line - 1u];

    size_t end = 0u;
    if (_line < _source->lines)
    {
        end = _source->starts[_line] - 1u;
    }
    else
    {
        end = _source->length;

        if ( (end > start) &&
             (_source->text[end - 1u] == '\n') )
        {
            --end;
        }
    }

    if (_out_start)
    {
        *_out_start = start;
    }

    if (_out_end)
    {
        *_out_end = end;
    }

    return true;
}

/*
d_text_source_locate
  The line is the last whose start is at or before the offset. The text's
end past a final newline, or of an empty text, opens the line after.
*/
bool
d_text_source_locate(
    const struct dj_text_source* _source,
    size_t                       _offset,
    size_t*                      _out_line,
    size_t*                      _out_column
)
{
    // parameter validation first
    if ( (!_source) ||
         (_offset > _source->length) )
    {
        return false;
    }

    size_t line   = 0u;
    size_t column = 0u;
    if ( (_source->lines == 0u) ||
         ( (_offset == _source->length) &&
           (_source->text[_offset - 1u] == '\n') ) )
    {
        line   = _source->lines + 1u;
        column = 1u;
    }
    else
    {
        size_t low  = 0u;
        size_t high = _source->lines;

        // the last start at or before the offset: starts[low] <= _offset
        while ((high - low) > 1u)
        {
            const size_t middle = low + ((high - low) / 2u);

            if (_source->starts[middle] <= _offset)
            {
                low = middle;
            }
            else
            {
                high = middle;
            }
        }

        line   = low + 1u;
        column = (_offset - _source->starts[low]) + 1u;
    }

    if (_out_line)
    {
        *_out_line = line;
    }

    if (_out_column)
    {
        *_out_column = column;
    }

    return true;
}

/*
d_text_read
  c/filesys reads the file, whole, into a block of its own allocator's, which
a build may choose, as it may choose to leave the terminator off. The caller
frees the text with free and may read it as a string, so it is given a block of
malloc's: the text's length exactly, and the terminator.
*/
char*
d_text_read(
    const char* _path,
    size_t*     _out_length
)
{
    size_t length = 0u;

    if (_out_length)
    {
        *_out_length = 0u;
    }

    char* const whole = (_path) ? (char*)d_file_read_all(_path,
                                                         &length)
                                : NULL;

    // a file that cannot be opened, or read through, has no text
    if (!whole)
    {
        return NULL;
    }

    char*  text = NULL;
    size_t bytes;  // filled before it is read
    if (!d_ckd_add(&bytes,
                   length,
                   1u))
    {
        text = (char*)malloc(bytes);
    }

    // the text is terminated, so a part of it can be given as a string
    if (text)
    {
        memcpy(text,
               whole,
               length);
        text[length] = '\0';

        if (_out_length)
        {
            *_out_length = length;
        }
    }

    D_CFG_FILE_FREE(whole);

    return text;
}

/**
 * @brief Writes why a write failed, when the caller gave room for it.
 *
 * @param[out] _problem   the caller's buffer; may be NULL.
 * @param[in]  _capacity  its size in bytes.
 * @param[in]  _what      what failed.
 * @param[in]  _path      the file's path.
 */
static
void
d_internal_text_problem(
    char*       _problem,
    size_t      _capacity,
    const char* _what,
    const char* _path
)
{
    if ( (_problem) &&
         (_capacity > 0u) )
    {
        (void)snprintf(_problem,
                       _capacity,
                       "%s: %s",
                       _what,
                       _path);
    }

    return;
}

#if D_FILE_BACKEND_IS_STDC

/**
 * @brief Writes a text to a part file, and renames that over its target.
 *
 * @param[in]  _part      the part file's path.
 * @param[in]  _path      the target's path.
 * @param[in]  _text      the text; may be NULL when _length is 0.
 * @param[in]  _length    its length in bytes.
 * @param[out] _problem   receives why it failed; may be NULL.
 * @param[in]  _capacity  _problem's size.
 * @return true when the target holds the text, else false.
 *
 * ISO C leaves open whether a rename replaces a file. Where it does not, the
 * old text is removed to let the new one through. The part file goes when the
 * target still holds its old text; once that is removed, the part file is the
 * only copy of either, and is left where it is.
 */
static
bool
d_internal_text_promote(
    const char* _part,
    const char* _path,
    const char* _text,
    size_t      _length,
    char*       _problem,
    size_t      _capacity
)
{
    // the new file replaces the old only once it is whole
    if (d_file_write_all_with(_part,
                              _text,
                              _length,
                              D_FILE_WRITE_IN_PLACE |
                                  D_FILE_WRITE_NO_SYNC) != 0)
    {
        (void)d_file_unlink(_part);
        d_internal_text_problem(_problem,
                                _capacity,
                                "cannot write",
                                _part);

        return false;
    }

    // a rename that replaces is all there is to do
    if (d_file_rename(_part,
                      _path,
                      1) == 0)
    {
        return true;
    }

    if (d_file_unlink(_path) != 0)
    {
        (void)d_file_unlink(_part);
        d_internal_text_problem(_problem,
                                _capacity,
                                "cannot replace",
                                _path);

        return false;
    }

    if (d_file_rename(_part,
                      _path,
                      1) != 0)
    {
        d_internal_text_problem(_problem,
                                _capacity,
                                "old text removed; new text left in",
                                _part);

        return false;
    }

    return true;
}

/**
 * @brief Replaces a file's text by way of `<path>.part`
 *        (d_internal_text_promote).
 *
 * @param[in]  _path      the file's path.
 * @param[in]  _text      the text; may be NULL when _length is 0.
 * @param[in]  _length    its length in bytes.
 * @param[out] _problem   receives why it failed; may be NULL.
 * @param[in]  _capacity  _problem's size.
 * @return true when the file holds the text, else false.
 */
static
bool
d_internal_text_replace(
    const char* _path,
    const char* _text,
    size_t      _length,
    char*       _problem,
    size_t      _capacity
)
{
    size_t span;  // filled before it is read
    if (d_ckd_add(&span,
                  strlen(_path),
                  sizeof(".part")))
    {
        d_internal_text_problem(_problem,
                                _capacity,
                                "path too long",
                                _path);

        return false;
    }

    char* const part = (char*)malloc(span);

    // the part file's name needs room of its own
    if (!part)
    {
        d_internal_text_problem(_problem,
                                _capacity,
                                "out of memory",
                                _path);

        return false;
    }

    (void)snprintf(part,
                   span,
                   "%s.part",
                   _path);

    const bool written = d_internal_text_promote(part,
                                                 _path,
                                                 _text,
                                                 _length,
                                                 _problem,
                                                 _capacity);

    free(part);

    return written;
}

#else

/**
 * @brief Replaces a file's text in one step, and waits for the device.
 *
 * @param[in]  _path      the file's path.
 * @param[in]  _text      the text; may be NULL when _length is 0.
 * @param[in]  _length    its length in bytes.
 * @param[out] _problem   receives why it failed; may be NULL.
 * @param[in]  _capacity  _problem's size.
 * @return true when the file holds the text, else false.
 *
 * What the build chose for d_file_write_all is not asked: the call says that
 * the file is replaced and that its bytes are on the device.
 */
static
bool
d_internal_text_replace(
    const char* _path,
    const char* _text,
    size_t      _length,
    char*       _problem,
    size_t      _capacity
)
{
    if (d_file_write_all_with(_path,
                              _text,
                              _length,
                              D_FILE_WRITE_ATOMIC | D_FILE_WRITE_SYNC) == 0)
    {
        return true;
    }

    const char* what = "cannot write";

    // the two reasons that are not the file's
    if (errno == ENOMEM)
    {
        what = "out of memory";
    }
    else if (errno == ENAMETOOLONG)
    {
        what = "path too long";
    }

    d_internal_text_problem(_problem,
                            _capacity,
                            what,
                            _path);

    return false;
}

#endif  // D_FILE_BACKEND_IS_STDC

/*
d_text_write
  The old text is replaced and never rewritten (d_internal_text_replace), so
that no reader and no crash sees a part of either.
*/
bool
d_text_write(
    const char* _path,
    const char* _text,
    size_t      _length,
    char*       _problem,
    size_t      _capacity
)
{
    // parameter validation first
    if ( (!_path) ||
         ( (!_text) &&
           (_length > 0u) ) )
    {
        d_internal_text_problem(_problem,
                                _capacity,
                                "bad argument",
                                (_path) ? _path : "(null)");

        return false;
    }

    return d_internal_text_replace(_path,
                                   _text,
                                   _length,
                                   _problem,
                                   _capacity);
}

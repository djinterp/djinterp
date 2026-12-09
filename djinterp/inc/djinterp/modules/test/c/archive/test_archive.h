/*******************************************************************************
* djinterp [c][test.archive]                                      test_archive.h
*
* Checks of archives, for any C suite.
*   The C face of DTest's archive helpers: for verifying what the archive
* kernel makes, from any suite whose module writes or reads an archive, not
* only the kernel's own. A suite states facts about the bytes without working
* out the containers' layouts again: make entries, round-trip a set through a
* format, confirm the payload survived, and sniff a blob's shape (is it a zip,
* a gzip or a ustar; how many members does its directory claim; which method
* did each entry use).
*
*   It offers what the C++ face, test_archive.hpp, offers, over the kernel's
* struct dj_archive_entry rather than the facade's entry:
*
*     entries   d_test_archive_entry and its three short forms; finding one
*               by name, a trailing '/' aside; counting files and
*               directories; a file's bytes; and whether a set of files came
*               back whole;
*     formats   the sniffers the C++ face takes from archive_detect.hpp
*               (the zip directory, its members' methods, the gzip framing,
*               the ustar magic, a tar's end), and the round trip.
*
*   What it is not: an assertion framework, or a test. It gives plain bools,
* statuses and counts that a suite hands to its own checks. The sniffers are
* lenient probes of structure: they confirm "this looks like format X with N
* members", not exactness to the bit.
*
*   An entry borrows its name and bytes, as the kernel's does: nothing here
* copies a payload. The round trip allocates the extracted entries and their
* arena, which d_test_archive_extracted_free gives back; nothing else
* allocates. Every function is D_INLINE: the helpers are header-only, as the
* C++ face's are, so a suite links the archive kernel it is testing and
* nothing of DTest's. The kernel's option comparisons need no wrapper in C.
* The C++ face matches names through d_test_archive_names_match.
*
* HOW TO USE
* ----------
*     struct dj_archive_entry items[2];
*
*     items[0] = d_test_archive_text_entry("a.txt", "alpha");
*     items[1] = d_test_archive_dir_entry("sub");
*     d_test_archive_roundtrip_preserves_files(D_FORMAT_ID_ZIP, items, 2,
*                                              NULL);
*
* OPTIONS
* -------
*   A round trip takes a struct dj_archive_options; NULL is the kernel's
* defaults.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/c/archive/test_archive.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRIES
    -------
    1.  Making them
    2.  Finding them
    3.  Their payloads
2.  FORMATS
    -------
    1.  The sniffers
    2.  Round trips
*/

#ifndef DJINTERP_C_TEST_ARCHIVE_H
#define DJINTERP_C_TEST_ARCHIVE_H 1

// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // strlen, memcmp, memcpy
// djinterp
#include "../../../../c/djinterp.h"                       // framework root
#include "../../../../c/util/archive/archive_common.h"    // dj_archive_entry
#include "../../../../c/util/compress/compress_common.h"  // dj_pack_status
#include "../../../../c/util/sink_common.h"               // dj_pack_sink
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENTRIES
//==============================================================================


// 1.1    Making them
//------------------------------------------------------------------------------

/**
 * @brief Makes an archive entry with every field given, rather than filling
 *        the struct field by field at each call site.
 *
 * @param[in] _name          its path in the archive ('/' between parts), a C
 *                           string; borrowed.
 * @param[in] _data          its contents; not read for a directory; borrowed.
 * @param[in] _size          how many bytes.
 * @param[in] _is_directory  whether it is a directory (no data).
 * @param[in] _mode          its Unix permission bits; 0 lets the writer
 *                           choose.
 * @param[in] _mtime         its time in Unix epoch seconds; 0 lets the writer
 *                           choose.
 * @return the entry, borrowing `_name` and `_data`.
 */
D_INLINE
struct dj_archive_entry
d_test_archive_entry(
    const char* _name,
    const void* _data,
    size_t      _size,
    bool        _is_directory,
    uint32_t    _mode,
    int64_t     _mtime
)
{
    struct dj_archive_entry e = D_ARCHIVE_ENTRY_INIT;

    e.name.data    = _name;
    e.name.length  = (_name != NULL) ? strlen(_name)
                                     : 0u;
    e.data.data    = _is_directory ? NULL
                                   : _data;
    e.data.size    = _is_directory ? 0u
                                   : _size;
    e.is_directory = _is_directory ? 1
                                   : 0;
    e.mode         = _mode;
    e.mtime        = _mtime;

    return e;
}

/**
 * @brief Makes a regular file's entry, with the default mode and time.
 *
 * @param[in] _name  its path in the archive; borrowed.
 * @param[in] _data  its contents, which may hold NULs; borrowed.
 * @param[in] _size  how many bytes.
 * @return the entry.
 */
D_INLINE
struct dj_archive_entry
d_test_archive_file_entry(
    const char* _name,
    const void* _data,
    size_t      _size
)
{
    return d_test_archive_entry(_name,
                                _data,
                                _size,
                                false,
                                0u,
                                0);
}

/**
 * @brief Makes a regular file's entry whose contents are the C string
 *        `_text`, its NUL left out: d_test_archive_file_entry for text, for
 *        reading's sake.
 *
 * @param[in] _name  its path in the archive; borrowed.
 * @param[in] _text  its contents; borrowed.
 * @return the entry.
 */
D_INLINE
struct dj_archive_entry
d_test_archive_text_entry(
    const char* _name,
    const char* _text
)
{
    return d_test_archive_entry(_name,
                                _text,
                                (_text != NULL) ? strlen(_text)
                                                : 0u,
                                false,
                                0u,
                                0);
}

/**
 * @brief Makes a directory's entry (no data), with the default mode and time.
 *
 * @param[in] _name  its path in the archive; borrowed.
 * @return the entry.
 */
D_INLINE
struct dj_archive_entry
d_test_archive_dir_entry(
    const char* _name
)
{
    return d_test_archive_entry(_name,
                                NULL,
                                0u,
                                true,
                                0u,
                                0);
}

// 1.2    Finding them
//------------------------------------------------------------------------------

/**
 * @brief Gives the length of a name without one trailing '/', so a
 *        directory's name compares equal whether or not a format added it
 *        (zip stores "dir/"; tar, and the entry given, may hold "dir").
 *
 * @param[in] _name    the name; `NULL` only when `_length` is 0.
 * @param[in] _length  its length.
 * @return the length, one less when the last character is '/'.
 */
D_INLINE
size_t
d_test_archive_name_length(
    const char* _name,
    size_t      _length
)
{
    // one trailing separator, dropped
    if ( (_name != NULL)   &&
         (_length > 0u)    &&
         (_name[_length - 1u] == '/') )
    {
        return (_length - 1u);
    }

    return _length;
}

/**
 * @brief Says whether two names are one, a trailing '/' aside on either.
 *
 * @param[in] _a         a name.
 * @param[in] _a_length  its length.
 * @param[in] _b         another.
 * @param[in] _b_length  its length.
 * @return `true` when they match.
 */
D_INLINE
bool
d_test_archive_names_match(
    const char* _a,
    size_t      _a_length,
    const char* _b,
    size_t      _b_length
)
{
    const size_t a = d_test_archive_name_length(_a,
                                                _a_length);
    const size_t b = d_test_archive_name_length(_b,
                                                _b_length);

    return ( (a == b) &&
             ( (a == 0u) ||
               (memcmp(_a,
                       _b,
                       a) == 0) ) );
}

/**
 * @brief Finds the first entry named `_name`, a trailing '/' aside.
 *
 * @param[in] _items  the entries; `NULL` only when `_count` is 0.
 * @param[in] _count  how many.
 * @param[in] _name   the name, a C string.
 * @return the entry, or `NULL` when there is none.
 */
D_INLINE
const struct dj_archive_entry*
d_test_archive_find_entry(
    const struct dj_archive_entry* _items,
    size_t                         _count,
    const char*                    _name
)
{
    const size_t length = (_name != NULL) ? strlen(_name)
                                          : 0u;
    size_t       i      = 0;

    // no entries, or no name
    if ( (_items == NULL) ||
         (_name == NULL) )
    {
        return NULL;
    }

    // the first whose name matches
    for (i = 0; i < _count; ++i)
    {
        if (d_test_archive_names_match(_items[i].name.data,
                                       _items[i].name.length,
                                       _name,
                                       length))
        {
            return &_items[i];
        }
    }

    return NULL;
}

/**
 * @brief Says whether an entry named `_name` is there, a trailing '/' aside.
 *
 * @param[in] _items  the entries.
 * @param[in] _count  how many.
 * @param[in] _name   the name.
 * @return `true` when one is.
 */
D_INLINE
bool
d_test_archive_has_entry(
    const struct dj_archive_entry* _items,
    size_t                         _count,
    const char*                    _name
)
{
    return (d_test_archive_find_entry(_items,
                                      _count,
                                      _name) != NULL);
}

/**
 * @brief Counts the regular files among `_items`.
 *
 * @param[in] _items  the entries.
 * @param[in] _count  how many.
 * @return how many are not directories.
 */
D_INLINE
size_t
d_test_archive_count_files(
    const struct dj_archive_entry* _items,
    size_t                         _count
)
{
    size_t n = 0;
    size_t i = 0;

    // no entries
    if (_items == NULL)
    {
        return 0u;
    }

    // each entry that is not a directory
    for (i = 0; i < _count; ++i)
    {
        if (_items[i].is_directory == 0)
        {
            ++n;
        }
    }

    return n;
}

/**
 * @brief Counts the directories among `_items`.
 *
 * @param[in] _items  the entries.
 * @param[in] _count  how many.
 * @return how many are directories.
 */
D_INLINE
size_t
d_test_archive_count_dirs(
    const struct dj_archive_entry* _items,
    size_t                         _count
)
{
    return (_items != NULL) ? (_count - d_test_archive_count_files(_items,
                                                                   _count))
                            : 0u;
}

// 1.3    Their payloads
//------------------------------------------------------------------------------

/**
 * @brief Gives the contents of the regular file named `_name`, a trailing
 *        '/' aside.
 *
 * @param[in]  _items     the entries.
 * @param[in]  _count     how many.
 * @param[in]  _name      the file's name.
 * @param[out] _out_data  its bytes, borrowed from the entry; left alone when
 *                        there is no such file. `NULL` is accepted.
 * @param[out] _out_size  how many; left alone likewise. `NULL` is accepted.
 * @return `true` when a regular file of that name was found.
 */
D_INLINE
bool
d_test_archive_file_data(
    const struct dj_archive_entry* _items,
    size_t                         _count,
    const char*                    _name,
    const void**                   _out_data,
    size_t*                        _out_size
)
{
    const struct dj_archive_entry* e = d_test_archive_find_entry(_items,
                                                                 _count,
                                                                 _name);

    // no such entry, or a directory
    if ( (e == NULL) ||
         (e->is_directory != 0) )
    {
        return false;
    }

    if (_out_data != NULL)
    {
        *_out_data = e->data.data;
    }

    if (_out_size != NULL)
    {
        *_out_size = e->data.size;
    }

    return true;
}

/**
 * @brief Says whether every regular file of `_original` is in `_restored`
 *        with the same bytes, matched by name (a trailing '/' aside), order,
 *        mode and time aside.
 *
 * @param[in] _original        the entries given to the writer.
 * @param[in] _original_count  how many.
 * @param[in] _restored        the entries the reader gave back.
 * @param[in] _restored_count  how many.
 * @return `true` when each original file has its equal in `_restored`.
 *
 * The round trip's payload check for the formats that carry names (zip, tar,
 * tar.gz, 7z); gzip carries no name, and is checked by its data alone.
 */
D_INLINE
bool
d_test_archive_files_preserved(
    const struct dj_archive_entry* _original,
    size_t                         _original_count,
    const struct dj_archive_entry* _restored,
    size_t                         _restored_count
)
{
    size_t i = 0;

    // nothing given
    if (_original == NULL)
    {
        return true;
    }

    // nothing given back
    if (_restored == NULL)
    {
        _restored_count = 0u;
    }

    // each original file
    for (i = 0; i < _original_count; ++i)
    {
        const struct dj_archive_entry* src = &_original[i];
        const struct dj_archive_entry* got = NULL;
        size_t                         j   = 0;

        // directories carry no payload; how one is written is the format's
        if (src->is_directory != 0)
        {
            continue;
        }

        // its namesake, by the name's own length (a name holds no NUL here)
        for (j = 0; j < _restored_count; ++j)
        {
            if (d_test_archive_names_match(_restored[j].name.data,
                                           _restored[j].name.length,
                                           src->name.data,
                                           src->name.length))
            {
                got = &_restored[j];

                break;
            }
        }

        // missing, a directory now, or other bytes
        if ( (got == NULL)                          ||
             (got->is_directory != 0)               ||
             (got->data.size != src->data.size)     ||
             ( (src->data.size > 0u) &&
               (memcmp(got->data.data,
                       src->data.data,
                       src->data.size) != 0) ) )
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 2.  FORMATS
//==============================================================================


// 2.1    The sniffers
//------------------------------------------------------------------------------
//   lenient probes of structure, over the bytes alone. Two are not the
// kernel's answers, on purpose, as in the C++ face: looks_like_zip demands a
// findable end-of-central-directory (the kernel answers on the first four
// bytes, so it takes a truncated zip), and tar_has_ustar_magic asks only
// about the magic (the kernel wants a whole 512-byte record before it answers
// for tar). The kernel's own answers are d_format_signature_matches and
// d_format_detect, which need no wrapper.

// D_TEST_ARCHIVE_NOT_FOUND
//   constant: what d_test_archive_zip_find_eocd gives when there is no
// end-of-central-directory.
#define D_TEST_ARCHIVE_NOT_FOUND  ((size_t)-1)

/**
 * @brief Reads a 16-bit little-endian value at `_at`; the caller holds
 *        `_at + 2` within the bytes.
 *
 * @param[in] _p   the bytes.
 * @param[in] _at  the low byte's offset.
 * @return the value.
 */
D_INLINE
uint32_t
d_test_archive_read_u16_le(
    const unsigned char* _p,
    size_t               _at
)
{
    return ( (uint32_t)_p[_at] |
             ((uint32_t)_p[_at + 1u] << 8) );
}

/**
 * @brief Reads a 32-bit little-endian value at `_at`; the caller holds
 *        `_at + 4` within the bytes.
 *
 * @param[in] _p   the bytes.
 * @param[in] _at  the low byte's offset.
 * @return the value.
 */
D_INLINE
uint32_t
d_test_archive_read_u32_le(
    const unsigned char* _p,
    size_t               _at
)
{
    return ( (uint32_t)_p[_at]                |
             ((uint32_t)_p[_at + 1u] << 8)    |
             ((uint32_t)_p[_at + 2u] << 16)   |
             ((uint32_t)_p[_at + 3u] << 24) );
}

/**
 * @brief Finds the zip end-of-central-directory record, scanning backward for
 *        its "PK\5\6" signature from the last place a 22-byte record can
 *        begin.
 *
 * @param[in] _data  the candidate archive.
 * @param[in] _size  its size.
 * @return the record's offset, or D_TEST_ARCHIVE_NOT_FOUND.
 */
D_INLINE
size_t
d_test_archive_zip_find_eocd(
    const void* _data,
    size_t      _size
)
{
    const unsigned char* p = (const unsigned char*)_data;
    size_t               i = 0;

    // the smallest record is 22 bytes
    if ( (p == NULL) ||
         (_size < 22u) )
    {
        return D_TEST_ARCHIVE_NOT_FOUND;
    }

    // backward from the last place one can begin
    for (i = (_size - 22u) + 1u; i-- > 0u; )
    {
        if ( (p[i]      == (unsigned char)'P') &&
             (p[i + 1u] == (unsigned char)'K') &&
             (p[i + 2u] == 0x05u)              &&
             (p[i + 3u] == 0x06u) )
        {
            return i;
        }
    }

    return D_TEST_ARCHIVE_NOT_FOUND;
}

/**
 * @brief Says whether the bytes look like a whole zip: its front signature
 *        and a findable end-of-central-directory.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return `true` when both are there; a zip cut before its directory is not.
 */
D_INLINE
bool
d_test_archive_looks_like_zip(
    const void* _data,
    size_t      _size
)
{
    const size_t eocd = d_test_archive_zip_find_eocd(_data,
                                                     _size);

    return ( (d_format_signature_matches(D_FORMAT_ID_ZIP,
                                         _data,
                                         _size) != 0) &&
             (eocd != D_TEST_ARCHIVE_NOT_FOUND) );
}

/**
 * @brief Says whether the bytes carry the gzip framing (1F 8B 08): the
 *        kernel's answer.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return `true` when they do.
 */
D_INLINE
bool
d_test_archive_looks_like_gzip(
    const void* _data,
    size_t      _size
)
{
    return (d_format_signature_matches(D_FORMAT_ID_GZ,
                                       _data,
                                       _size) != 0);
}

/**
 * @brief Gives the member count a zip's end-of-central-directory claims (its
 *        "total entries"), so a suite can hold a writer to how many files it
 *        wrote without extracting.
 *
 * @param[in] _data  the zip.
 * @param[in] _size  its size.
 * @return the count, or -1 when there is no end-of-central-directory.
 */
D_INLINE
long
d_test_archive_zip_total_entries(
    const void* _data,
    size_t      _size
)
{
    const size_t eocd = d_test_archive_zip_find_eocd(_data,
                                                     _size);

    // no directory's end
    if (eocd == D_TEST_ARCHIVE_NOT_FOUND)
    {
        return -1L;
    }

    // the total of all disks, ten bytes into the record
    return (long)d_test_archive_read_u16_le((const unsigned char*)_data,
                                            eocd + 10u);
}

/**
 * @brief Walks a zip's local file headers from the front, giving each
 *        member's compression method (0 stored, 8 deflate), as far as the
 *        central directory.
 *
 * @param[in]  _data       the zip.
 * @param[in]  _size       its size.
 * @param[out] _out        the methods, in order; `NULL` with a `_capacity`
 *                         of 0 only counts.
 * @param[in]  _capacity   how many `_out` holds; those past it are counted,
 *                         not kept.
 * @param[out] _out_count  how many local headers there were; `NULL` is
 *                         accepted.
 * @return `true` when the chain of local headers parsed without running past
 *         the end.
 */
D_INLINE
bool
d_test_archive_zip_local_methods(
    const void*   _data,
    size_t        _size,
    unsigned int* _out,
    size_t        _capacity,
    size_t*       _out_count
)
{
    const unsigned char* in    = (const unsigned char*)_data;
    size_t               pos   = 0;
    size_t               count = 0;
    bool                 whole = true;

    // each local header, until the central directory
    while ( (in != NULL) &&
            ((pos + 4u) <= _size) &&
            (d_test_archive_read_u32_le(in,
                                        pos) == 0x04034B50u) )
    {
        uint32_t method    = 0u;
        uint32_t comp_size = 0u;
        size_t   data_at   = 0;

        // a local header is 30 bytes before its name, extra and data
        if ((pos + 30u) > _size)
        {
            whole = false;

            break;
        }

        method    = d_test_archive_read_u16_le(in,
                                               pos + 8u);
        comp_size = d_test_archive_read_u32_le(in,
                                               pos + 18u);
        data_at   = pos + 30u +
                    (size_t)d_test_archive_read_u16_le(in,
                                                       pos + 26u) +
                    (size_t)d_test_archive_read_u16_le(in,
                                                       pos + 28u);

        // the member's data runs past the end
        if ( (data_at > _size) ||
             ((size_t)comp_size > (_size - data_at)) )
        {
            whole = false;

            break;
        }

        if ( (_out != NULL) &&
             (count < _capacity) )
        {
            _out[count] = (unsigned int)method;
        }

        ++count;
        pos = data_at + (size_t)comp_size;
    }

    if (_out_count != NULL)
    {
        *_out_count = count;
    }

    return whole;
}

/**
 * @brief Says whether the bytes carry the ustar magic at byte 257, and
 *        nothing more: a 300-byte fragment holding it answers `true`.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return `true` when the magic is there.
 */
D_INLINE
bool
d_test_archive_tar_has_ustar_magic(
    const void* _data,
    size_t      _size
)
{
    return ( (_data != NULL) &&
             (_size >= 263u) &&
             (memcmp((const unsigned char*)_data + 257u,
                     "ustar",
                     5u) == 0) );
}

/**
 * @brief Says whether a tar ends with the two 512-byte zero blocks it must
 *        end with.
 *
 * @param[in] _data  the tar.
 * @param[in] _size  its size.
 * @return `true` when its last 1024 bytes are all zero.
 */
D_INLINE
bool
d_test_archive_tar_is_terminated(
    const void* _data,
    size_t      _size
)
{
    const unsigned char* p = (const unsigned char*)_data;
    size_t               i = 0;

    // too short to end so
    if ( (p == NULL) ||
         (_size < 1024u) )
    {
        return false;
    }

    // each byte of the last two blocks
    for (i = _size - 1024u; i < _size; ++i)
    {
        if (p[i] != 0u)
        {
            return false;
        }
    }

    return true;
}

// 2.2    Round trips
//------------------------------------------------------------------------------

// dj_test_archive_extracted
//   struct: what a round trip extracted: the entries, whose names and bytes
// point into `arena`. d_test_archive_extracted_free gives both back.
struct dj_test_archive_extracted
{
    struct dj_archive_entry* entries;  // the members, in the container's order
    size_t                   count;    // how many
    void*                    arena;    // their names and bytes
};

// D_TEST_ARCHIVE_EXTRACTED_INIT
//   constant: an initializer for an empty extraction.
#define D_TEST_ARCHIVE_EXTRACTED_INIT  { NULL, 0u, NULL }

/**
 * @brief Gives back what a round trip extracted, and empties the record.
 *
 * @param[in,out] _extracted  the record; `NULL` is accepted.
 */
D_INLINE
void
d_test_archive_extracted_free(
    struct dj_test_archive_extracted* _extracted
)
{
    // no record
    if (_extracted == NULL)
    {
        return;
    }

    free(_extracted->entries);
    free(_extracted->arena);
    _extracted->entries = NULL;
    _extracted->count   = 0u;
    _extracted->arena   = NULL;

    return;
}

// dj_test_archive_bytes
//   struct: the context of the sink a round trip writes the container
// through, kept in memory grown with realloc. `failed` records a growth that
// failed.
struct dj_test_archive_bytes
{
    unsigned char* data;      // the bytes kept
    size_t         size;      // how many
    size_t         capacity;  // how many fit
    bool           failed;    // whether a growth failed
};

// D_TEST_ARCHIVE_BYTES_INIT
//   constant: an initializer for no bytes kept.
#define D_TEST_ARCHIVE_BYTES_INIT  { NULL, 0u, 0u, false }

/**
 * @brief Keeps `_size` bytes of `_data` in a struct dj_test_archive_bytes.
 *
 * @param[in,out] _context  the struct dj_test_archive_bytes.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return `_size` when they were kept; 0 when the memory was not there,
 *         which ends the write.
 */
D_INLINE
size_t
d_test_archive_bytes_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_test_archive_bytes* b    =
        (struct dj_test_archive_bytes*)_context;
    size_t                        want = 0;

    // nothing to keep
    if ( (b == NULL) ||
         (_size == 0u) )
    {
        return _size;
    }

    // too many to count, or a growth already failed
    if ( (b->failed) ||
         (_size > (SIZE_MAX - b->size)) )
    {
        b->failed = true;

        return 0u;
    }

    want = (b->size + _size);

    // grown to twice what it holds, or to the need, whichever is more
    if (want > b->capacity)
    {
        size_t         cap  = (b->capacity > (SIZE_MAX / 2u))
                                  ? SIZE_MAX
                                  : (b->capacity * 2u);
        unsigned char* more = NULL;

        // twice was not enough
        if (cap < want)
        {
            cap = want;
        }

        more = (unsigned char*)realloc(b->data,
                                       cap);

        // the memory was not there
        if (more == NULL)
        {
            b->failed = true;

            return 0u;
        }

        b->data     = more;
        b->capacity = cap;
    }

    memcpy(b->data + b->size,
           _data,
           _size);
    b->size = want;

    return _size;
}

/**
 * @brief Writes `_in` as a `_format` container into `_out`, as the C++
 *        facade drives the kernel: the stage it asks for, then the container
 *        through a sink.
 *
 * @warning Allocates the container, which the caller frees (`_out->data`).
 *
 * @param[in]     _format   the format.
 * @param[in]     _in       the entries.
 * @param[in]     _count    how many.
 * @param[in]     _options  the archive's options; `NULL` for the kernel's
 *                          defaults.
 * @param[in,out] _out      where the bytes go, from
 *                          D_TEST_ARCHIVE_BYTES_INIT; they are appended.
 * @return D_PACK_STATUS_OK, the kernel's status, D_PACK_STATUS_NO_MEMORY when
 *         memory could not be had, or D_PACK_STATUS_INVALID_ARGUMENT for no
 *         `_out`.
 */
D_INLINE
enum dj_pack_status
d_test_archive_write(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _in,
    size_t                           _count,
    const struct dj_archive_options* _options,
    struct dj_test_archive_bytes*    _out
)
{
    struct dj_pack_sink sink  = { NULL, NULL };
    void*               stage = NULL;
    size_t              need  = 0;
    enum dj_pack_status s     = D_PACK_STATUS_OK;

    // nowhere to write
    if (_out == NULL)
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    // the scratch the writer asks for
    s = d_archive_stage_size(_format,
                             _in,
                             _count,
                             _options,
                             &need);

    if (s != D_PACK_STATUS_OK)
    {
        return s;
    }

    if (need > 0u)
    {
        stage = malloc(need);

        if (stage == NULL)
        {
            return D_PACK_STATUS_NO_MEMORY;
        }
    }

    // the container, through the sink
    sink.write   = d_test_archive_bytes_write;
    sink.context = _out;

    s = d_archive_create_staged_to_sink(_format,
                                        _in,
                                        _count,
                                        _options,
                                        stage,
                                        need,
                                        sink,
                                        NULL);
    free(stage);

    return (_out->failed) ? D_PACK_STATUS_NO_MEMORY
                          : s;
}

/**
 * @brief Archives `_in` in `_format` and at once extracts it into
 *        `_out_extracted`; the container's bytes between are dropped.
 *
 * @warning Allocates the container while it lives, and the extraction, which
 *          the caller gives back with d_test_archive_extracted_free.
 *
 * @param[in]  _format          the format.
 * @param[in]  _in              the entries to archive.
 * @param[in]  _count           how many.
 * @param[in]  _options         the archive's options, for writing and
 *                              reading; `NULL` for the kernel's defaults.
 * @param[out] _out_extracted   the entries extracted; empty unless the
 *                              status is D_PACK_STATUS_OK.
 * @return D_PACK_STATUS_OK when both halves succeed, otherwise the first
 *         status that failed (so a codec that is not there is
 *         D_PACK_STATUS_UNAVAILABLE, not a crash); D_PACK_STATUS_NO_MEMORY
 *         when memory could not be had, and D_PACK_STATUS_INVALID_ARGUMENT
 *         for no record.
 *
 * It drives the kernel as the C++ facade does: the container written
 * (d_test_archive_write), then the layout measured and the extraction
 * filled.
 */
D_INLINE
enum dj_pack_status
d_test_archive_roundtrip(
    enum dj_format_id                 _format,
    const struct dj_archive_entry*    _in,
    size_t                            _count,
    const struct dj_archive_options*  _options,
    struct dj_test_archive_extracted* _out_extracted
)
{
    struct dj_test_archive_bytes blob   = D_TEST_ARCHIVE_BYTES_INIT;
    struct dj_archive_layout     layout = { 0u, 0u };
    enum dj_pack_status          s      = D_PACK_STATUS_OK;

    // no record to fill
    if (_out_extracted == NULL)
    {
        return D_PACK_STATUS_INVALID_ARGUMENT;
    }

    _out_extracted->entries = NULL;
    _out_extracted->count   = 0u;
    _out_extracted->arena   = NULL;

    // the container
    s = d_test_archive_write(_format,
                             _in,
                             _count,
                             _options,
                             &blob);

    // the layout, then the extraction
    if (s == D_PACK_STATUS_OK)
    {
        s = d_archive_measure(_format,
                              blob.data,
                              blob.size,
                              _options,
                              &layout);
    }

    if ( (s == D_PACK_STATUS_OK) &&
         (layout.entry_count > 0u) )
    {
        _out_extracted->entries = (struct dj_archive_entry*)malloc(
            layout.entry_count * sizeof(struct dj_archive_entry));
        _out_extracted->arena   = malloc((layout.arena_size > 0u)
                                             ? layout.arena_size
                                             : 1u);

        if ( (_out_extracted->entries == NULL) ||
             (_out_extracted->arena == NULL) )
        {
            s = D_PACK_STATUS_NO_MEMORY;
        }
        else
        {
            s = d_archive_extract(_format,
                                  blob.data,
                                  blob.size,
                                  _options,
                                  _out_extracted->entries,
                                  layout.entry_count,
                                  _out_extracted->arena,
                                  (layout.arena_size > 0u) ? layout.arena_size
                                                           : 1u,
                                  &layout);
        }

        if (s == D_PACK_STATUS_OK)
        {
            _out_extracted->count = layout.entry_count;
        }
        else
        {
            d_test_archive_extracted_free(_out_extracted);
        }
    }

    free(blob.data);

    return s;
}

/**
 * @brief Round-trips `_in` through `_format` and confirms every regular file
 *        came back with the same bytes (d_test_archive_files_preserved).
 *
 * @warning Allocates, for the round trip's length.
 *
 * @param[in] _format   the format; one that carries names, so not gzip.
 * @param[in] _in       the entries.
 * @param[in] _count    how many.
 * @param[in] _options  the archive's options; `NULL` for the defaults.
 * @return `true` when the round trip succeeded and every file's bytes were
 *         kept.
 */
D_INLINE
bool
d_test_archive_roundtrip_preserves_files(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _in,
    size_t                           _count,
    const struct dj_archive_options* _options
)
{
    struct dj_test_archive_extracted out = D_TEST_ARCHIVE_EXTRACTED_INIT;
    bool                             kept = false;

    // the round trip failed
    if (d_test_archive_roundtrip(_format,
                                 _in,
                                 _count,
                                 _options,
                                 &out) != D_PACK_STATUS_OK)
    {
        return false;
    }

    kept = d_test_archive_files_preserved(_in,
                                          _count,
                                          out.entries,
                                          out.count);
    d_test_archive_extracted_free(&out);

    return kept;
}


D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_ARCHIVE_H

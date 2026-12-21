/*******************************************************************************
* djinterp [utility]                                            archive_detect.c
*
* The structure probes of archive_detect.h: the zip directory's end found by a
* backward scan, its claimed count and its members' methods read in place,
* the gzip framing asked of the kernel, and the tar magic and end read
* directly.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/archive/archive_detect.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/archive/archive_detect.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcmp
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"                     // framework root
#include "../../../../../inc/djinterp/c/util/archive/archive_common.h"  // d_format_signature_matches
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/*
d_archive_zip_find_eocd
  Finds the zip end-of-central-directory record, scanning backward for its
"PK\5\6" signature from the last place a 22-byte record can begin.
*/
size_t
d_archive_zip_find_eocd(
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
        return D_ARCHIVE_NOT_FOUND;
    }

    // backward from the last place one can begin
    for (i = (_size - 22u) + 1u; i-- > 0u; )
    {
        if ( (p[i]      == (unsigned char)'P')  &&
             (p[i + 1u] == (unsigned char)'K')  &&
             (p[i + 2u] == 0x05u)               &&
             (p[i + 3u] == 0x06u) )
        {
            return i;
        }
    }

    return D_ARCHIVE_NOT_FOUND;
}

/*
d_archive_looks_like_zip
  Says whether the bytes look like a whole zip: its front signature and a
findable end-of-central-directory.
*/
bool
d_archive_looks_like_zip(
    const void* _data,
    size_t      _size
)
{
    const size_t eocd = d_archive_zip_find_eocd(_data,
                                                     _size);

    return ( (d_format_signature_matches(D_FORMAT_ID_ZIP,
                                         _data,
                                         _size) != 0) &&
             (eocd != D_ARCHIVE_NOT_FOUND) );
}

/*
d_archive_looks_like_gzip
  Says whether the bytes carry the gzip framing (1F 8B 08): the kernel's
answer.
*/
bool
d_archive_looks_like_gzip(
    const void* _data,
    size_t      _size
)
{
    return (d_format_signature_matches(D_FORMAT_ID_GZ,
                                       _data,
                                       _size) != 0);
}

/*
d_archive_zip_total_entries
  Gives the member count a zip's end-of-central-directory claims (its "total
entries"), so a suite can hold a writer to how many files it wrote without
extracting.
*/
long
d_archive_zip_total_entries(
    const void* _data,
    size_t      _size
)
{
    const size_t eocd = d_archive_zip_find_eocd(_data,
                                                     _size);

    // no directory's end
    if (eocd == D_ARCHIVE_NOT_FOUND)
    {
        return -1L;
    }

    // the total of all disks, ten bytes into the record
    return (long)d_internal_archive_read_u16_le((const unsigned char*)_data,
                                            eocd + 10u);
}

/*
d_archive_zip_local_methods
  Walks a zip's local file headers from the front, giving each member's
compression method (0 stored, 8 deflate), as far as the central directory.
*/
bool
d_archive_zip_local_methods(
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
    while ( (in != NULL)           &&
            ((pos + 4u) <= _size)  &&
            (d_internal_archive_read_u32_le(in,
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

        method    = d_internal_archive_read_u16_le(in,
                                                   pos + 8u);
        comp_size = d_internal_archive_read_u32_le(in,
                                                   pos + 18u);
        data_at   = pos + 30u +
                    (size_t)d_internal_archive_read_u16_le(in,
                                                           pos + 26u) +
                    (size_t)d_internal_archive_read_u16_le(in,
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

/*
d_archive_tar_has_ustar_magic
  Says whether the bytes carry the ustar magic at byte 257, and nothing more:
a 300-byte fragment holding it answers `true`.
*/
bool
d_archive_tar_has_ustar_magic(
    const void* _data,
    size_t      _size
)
{
    return ( (_data != NULL)  &&
             (_size >= 263u)  &&
             (memcmp((const unsigned char*)_data + 257u,
                     "ustar",
                     5u) == 0) );
}

/*
d_archive_tar_is_terminated
  Says whether a tar ends with the two 512-byte zero blocks it must end with.
*/
bool
d_archive_tar_is_terminated(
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

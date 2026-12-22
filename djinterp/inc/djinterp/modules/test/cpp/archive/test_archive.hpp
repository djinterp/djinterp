/*******************************************************************************
* djinterp [test.archive]                                       test_archive.hpp
*
* Checks of the archive facade's output, for any suite.
*   Helpers, light on dependencies, for verifying what the archive facade
* (cpp/util/archive/archive.hpp) makes: any suite whose module writes or reads
* an archive, not only archive.hpp's own, can state facts about the bytes
* without working out the containers' layouts again: make sample entries,
* round-trip a set through a format, confirm the payload survived, and sniff a
* blob's shape (is it really a zip, a gzip or a ustar; how many members does
* its directory claim; which method did each entry use).
*
*   Why it lives here, not in one suite. Several modules lean on archiving (the
* report's packaging, the bundle writers, the archive module itself), and
* their tests all need the same few checks, so they are gathered once in
* djinterp::test beside the other shared test helpers. Everything here is
* built on archive.hpp's public surface only (entry, entry_list, byte_blob,
* the format tags, try_archive, try_extract, format_is_writable), so it adds
* no dependency a caller of the facade does not have, and never reaches into
* archive.cpp.
*
*   What it is not: an assertion framework, or a test. It gives plain bools,
* statuses and counts that a suite hands to its own check macros. The
* sniffers are lenient probes of structure (the front signature and the
* trailing end-of-central-directory for zip, the magic bytes for gzip, the
* ustar magic for tar): they confirm "this looks like format X with N
* members", not exactness to the bit, which belongs to a suite of its own.
*
*   The C face, c/archive/test_archive.h, holds the same checks over the
* kernel's entries; this face matches names through its
* d_test_archive_names_match, so finding an entry allocates nothing. The rest
* stays C++, as the facade's entry owns its name and bytes and the kernel's
* borrows them: sharing more would mean copying.
*   Its floor is C++11, djinterp.hpp's; it includes nothing of a third party.
* It reports what the facade reports, so on a build without a codec (gz, say)
* a caller sees status_unavailable, not a false failure.
*
* HOW TO USE
* ----------
*   Make entries (make_file_entry, make_text_entry, make_dir_entry), round-trip
* them through a format with roundtrip, and check what came back with
* has_entry, file_data and files_preserved.
*
* OPTIONS
* -------
*   The archive_options roundtrip takes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/archive/test_archive.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.22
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

#ifndef DJINTERP_TEST_ARCHIVE_HPP
#define DJINTERP_TEST_ARCHIVE_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"                     // framework root
#include "../../../../cpp/util/archive/archive.hpp"         // entry, formats
#include "../../../../cpp/util/archive/archive_detect.hpp"  // the sniffers
#include "../../../../cpp/util/archive/archive_options.hpp"  // DArchiveOptions
#include "../../../../cpp/util/compress/compress.hpp"       // byte_blob,
                                                            // DPackStatus
#include "../../c/archive/test_archive.h"  // d_test_archive_names_match


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  ENTRIES
//==============================================================================

// 1.1    Making them
//------------------------------------------------------------------------------

/**
 * @brief Makes an archive entry with every field given, rather than filling
 *        the struct field by field at each call site.
 *
 * @warning Allocates.
 *
 * @param[in] _name          its path in the archive ('/' between parts).
 * @param[in] _data          its contents; not read for a directory.
 * @param[in] _is_directory  whether it is a directory (no data).
 * @param[in] _mode          its Unix permission bits; 0 lets the writer
 *                           choose.
 * @param[in] _mtime         its time in Unix epoch seconds; 0 lets the writer
 *                           choose "now".
 * @return the entry.
 */
D_INLINE
DArchiveEntry
make_entry(
    const std::string& _name,
    const byte_blob&   _data,
    bool               _is_directory,
    unsigned int       _mode,
    long               _mtime
)
{
    DArchiveEntry e{};

    e.name         = _name;
    e.data         = _data;
    e.is_directory = _is_directory;
    e.mode         = _mode;
    e.mtime        = _mtime;

    return e;
}

/**
 * @brief Makes a regular file's entry, with the default mode and time.
 *
 * @warning Allocates.
 *
 * @param[in] _name  its path in the archive.
 * @param[in] _data  its contents, which may hold NULs.
 * @return the entry.
 */
D_INLINE
DArchiveEntry
make_file_entry(
    const std::string& _name,
    const byte_blob&   _data
)
{
    return make_entry(_name,
                      _data,
                      false,
                      0u,
                      0L);
}

/**
 * @brief Makes a regular file's entry whose contents are `_text`:
 *        make_file_entry for a string, for reading's sake.
 *
 * @warning Allocates.
 *
 * @param[in] _name  its path in the archive.
 * @param[in] _text  its contents.
 * @return the entry.
 */
D_INLINE
DArchiveEntry
make_text_entry(
    const std::string& _name,
    const std::string& _text
)
{
    return make_entry(_name,
                      _text,
                      false,
                      0u,
                      0L);
}

/**
 * @brief Makes a directory's entry (no data), with the default mode and time.
 *
 * @warning Allocates.
 *
 * @param[in] _name  its path in the archive.
 * @return the entry.
 */
D_INLINE
DArchiveEntry
make_dir_entry(
    const std::string& _name
)
{
    return make_entry(_name,
                      byte_blob(),
                      true,
                      0u,
                      0L);
}

// 1.2    Finding them
//------------------------------------------------------------------------------

/**
 * @brief Drops one trailing '/', so a directory's name compares equal whether
 *        or not a format added it (zip stores "dir/"; tar, and the entry
 *        given, may hold "dir").
 *
 * @warning Allocates.
 *
 * @param[in] _name  an entry's name.
 * @return the name without one trailing '/' (the C face's
 *         d_test_archive_name_length).
 */
D_INLINE
std::string
normalize_name(
    const std::string& _name
)
{
    return _name.substr(0,
                        d_test_archive_name_length(_name.data(),
                                                   _name.size()));
}

/**
 * @brief Finds the first entry named `_name`, a trailing '/' aside
 *        (normalize_name).
 *
 * @param[in] _items  the entries.
 * @param[in] _name   the name.
 * @return the entry, or `nullptr` when there is none.
 *
 * Names are matched in place by the C face's d_test_archive_names_match, so
 * nothing is allocated.
 */
D_INLINE
const DArchiveEntry*
find_entry(
    const entry_list&  _items,
    const std::string& _name
)
{
    std::size_t i = 0;

    // the first whose name matches
    for (i = 0; i < _items.size(); ++i)
    {
        if (d_test_archive_names_match(_items[i].name.data(),
                                       _items[i].name.size(),
                                       _name.data(),
                                       _name.size()))
        {
            return &_items[i];
        }
    }

    return nullptr;
}

/**
 * @brief Says whether an entry named `_name` is there, a trailing '/' aside.
 *
 * @param[in] _items  the entries.
 * @param[in] _name   the name.
 * @return `true` when one is.
 */
D_INLINE
bool
has_entry(
    const entry_list&  _items,
    const std::string& _name
)
{
    return (find_entry(_items,
                       _name) != nullptr);
}

/**
 * @brief Counts the regular files among `_items`.
 *
 * @param[in] _items  the entries.
 * @return how many are not directories.
 */
D_INLINE
std::size_t
count_files(
    const entry_list& _items
)
{
    std::size_t n = 0;
    std::size_t i = 0;

    // each entry that is not a directory
    for (i = 0; i < _items.size(); ++i)
    {
        if (!_items[i].is_directory)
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
 * @return how many are directories.
 */
D_INLINE
std::size_t
count_dirs(
    const entry_list& _items
)
{
    std::size_t n = 0;
    std::size_t i = 0;

    // each entry that is a directory
    for (i = 0; i < _items.size(); ++i)
    {
        if (_items[i].is_directory)
        {
            ++n;
        }
    }

    return n;
}

// 1.3    Their payloads
//------------------------------------------------------------------------------

/**
 * @brief Copies the contents of the regular file named `_name`, a trailing '/'
 *        aside, into `_out`.
 *
 * @warning Allocates.
 *
 * @param[in]  _items  the entries.
 * @param[in]  _name   the file's name.
 * @param[out] _out    its contents; left alone when there is no such file.
 * @return `true` when a regular file of that name was found.
 */
D_INLINE
bool
file_data(
    const entry_list&  _items,
    const std::string& _name,
    byte_blob&         _out
)
{
    const DArchiveEntry* e = find_entry(_items,
                                _name);

    // no such entry, or a directory
    if ( (e == nullptr) ||
         (e->is_directory) )
    {
        return false;
    }

    _out = e->data;

    return true;
}

/**
 * @brief Says whether every regular file of `_original` is in `_restored`
 *        with the same bytes, matched by name (a trailing '/' aside), order,
 *        mode and time aside.
 *
 * @param[in] _original  the entries given to the writer.
 * @param[in] _restored  the entries the reader gave back.
 * @return `true` when each original file has its equal in `_restored`.
 *
 * The round trip's payload check for the formats that carry names (zip, tar,
 * tar.gz, 7z); gzip carries no name, and is checked by its data alone.
 */
D_INLINE
bool
files_preserved(
    const entry_list& _original,
    const entry_list& _restored
)
{
    std::size_t i = 0;

    // each original file
    for (i = 0; i < _original.size(); ++i)
    {
        const DArchiveEntry& src = _original[i];

        // directories carry no payload; how one is written is the format's
        if (src.is_directory)
        {
            continue;
        }

        const DArchiveEntry* got = find_entry(_restored,
                                      src.name);

        // missing, a directory now, or other bytes
        if ( (got == nullptr)     ||
             (got->is_directory)  ||
             (got->data != src.data) )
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
//   the sniffers moved to cpp/util/archive/archive_detect.hpp, where telling
// containers apart sits beside the formats; they are re-exported here, so
// every dt:: call site goes on compiling. Two are not mere forwards to the
// kernel, as the detect header says: looks_like_zip keeps its demand for an
// end-of-central-directory (the kernel answers on the first four bytes, so
// it takes a truncated zip), and tar_has_ustar_magic asks only about the
// magic (the kernel wants a whole 512-byte record before it answers for tar).
// Both are the contracts callers have been checking.

using ::djinterp::looks_like_zip;
using ::djinterp::looks_like_gzip;
using ::djinterp::tar_has_ustar_magic;
using ::djinterp::tar_is_terminated;
using ::djinterp::zip_find_eocd;
using ::djinterp::zip_total_entries;
using ::djinterp::zip_local_methods;
using ::djinterp::format_signature_matches;
using ::djinterp::format_signature_length;
using ::djinterp::detect_format;

// 2.2    Round trips
//------------------------------------------------------------------------------

/**
 * @brief Archives `_in` in `Format` and at once extracts it into `_out`; the
 *        container's bytes between are dropped.
 *
 * @warning Allocates.
 *
 * @tparam Format  the format's tag.
 * @param[in]  _in   the entries to archive.
 * @param[out] _out  the entries extracted; meaningful only on status_ok.
 * @param[in]  _opt  the archive's options; the facade's defaults unless
 *                   given.
 * @return status_ok when both halves succeed, otherwise the first status that
 *         failed (so a codec that is not there is status_unavailable, not a
 *         crash).
 *
 * A caller that needs the bytes calls try_archive and try_extract itself.
 */
template<typename Format>
DPackStatus
roundtrip(
    const entry_list&      _in,
    entry_list&            _out,
    const DArchiveOptions& _opt = DArchiveOptions()
)
{
    byte_blob         blob{};
    const DPackStatus s = try_archive<Format>(_in,
                                              blob,
                                              _opt);

    // the archiving failed
    if (s != status_ok)
    {
        return s;
    }

    return try_extract<Format>(blob,
                               _out);
}

/**
 * @brief Round-trips `_in` through `Format` and confirms every regular file
 *        came back with the same bytes (files_preserved).
 *
 * @warning Allocates.
 *
 * @tparam Format  the format's tag; one that carries names, so not gzip.
 * @param[in] _in   the entries.
 * @param[in] _opt  the archive's options; the facade's defaults unless given.
 * @return `true` when the round trip succeeded and every file's bytes were
 *         kept.
 */
template<typename Format>
bool
roundtrip_preserves_files(
    const entry_list&      _in,
    const DArchiveOptions& _opt = DArchiveOptions()
)
{
    entry_list        out{};
    const DPackStatus s = roundtrip<Format>(_in,
                                            out,
                                            _opt);

    // the round trip failed
    if (s != status_ok)
    {
        return false;
    }

    return files_preserved(_in,
                           out);
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_ARCHIVE_HPP

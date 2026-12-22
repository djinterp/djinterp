/*******************************************************************************
* djinterp [utility]                                                 archive.cpp
*
* The C++ facade's dispatch leaves - four adapters, and nothing else.
*
*   What this file used to be. tar and zip writers, plus libarchive / libzip /
* minizip / 7-Zip / unrar bindings, each behind its own #if. All of it now lives
* once in archive_common.c, which the C fork compiles too. The dependency-free
* ustar and ZIP writers and readers went with it, which is what closed the
* `builtin` defect: tar and zip no longer depend on which third-party headers
* happen to be installed on the build machine.
*
*   What an adapter does. Lower the C++ types to the kernel's borrowed forms,
* call in, and - for extraction - lift the result back. Nothing here decides a
* default, selects a backend, or knows what a container looks like.
*
*   Where the allocation lives, and why that is correct. The kernel allocates
* nothing; it takes caller-owned regions. This file is the C++ face, std::vector
* and std::string are its native vocabulary, and it is the right place for the
* regions the kernel asks for: an extraction's entry array and the byte arena
* the entries point into, and a create's stage. Pushing them down into the
* kernel would put an allocator in tier 0, where every other module would then
* inherit it.
*
*   Extraction is measure-then-fill, and the retry loop is the interesting part:
* the kernel reports both region sizes before the fact, so there is exactly one
* growth step and never a guess-and-double.
*
*   Creation is staged: the kernel says how big a stage the members need, and
* this file supplies one. A tar.gz's tar is written there, then compressed from
* there; a ZIP keeps its plans and scratch there, and compresses each member
* once. Formats that need no stage get none. Reading a tar.gz needs no stage at
* all: the kernel inflates it straight through its tar reader.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/cpp/util/archive/archive.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../../../inc/djinterp/cpp/util/archive/archive.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/env/util/compress/env_compress_link.h"  // MSVC link requests for the codecs found


NS_DJINTERP

namespace internal
{

/**
 * @brief Appends a sink write's bytes to a byte_blob.
 *
 * @param[in,out] _context  the byte_blob; null makes the write a no-op.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return _size, or 0 when _context is null.
 *
 * Same shape as compress.cpp's, and deliberately not shared with it: exporting
 * a sink implementation from either translation unit would put it in the
 * public surface, where a caller could bind to it and depend on it.
 */
static
std::size_t
entry_sink_write(
    void*       _context,
    const void* _data,
    std::size_t _size
)
{
    byte_blob* out = static_cast<byte_blob*>(_context);

    if (out == 0)
    {
        return 0;
    }

    out->append(static_cast<const char*>(_data),
                _size);

    return _size;
}

/**
 * @brief The kernel's view of one entry.
 *
 * @param[in] _e  the entry; it must outlive every use of the result.
 * @return a dj_archive_entry whose spans all BORROW from _e.
 */
static
dj_archive_entry
lower_entry(
    const DArchiveEntry& _e
)
{
    dj_archive_entry out = dj_archive_entry();

    out.name.data     = _e.name.empty() ? (const char*)0 : _e.name.data();
    out.name.length   = _e.name.size();
    out.data.data     = _e.data.empty() ? (const void*)0 : _e.data.data();
    out.data.size     = _e.data.size();
    out.is_directory  = _e.is_directory ? 1 : 0;
    out.mode          = (uint32_t)_e.mode;
    // widen deliberately: `long` is 32 bits on LLP64 and 64 on LP64, so the
    // kernel pins int64_t and the conversion happens exactly here.
    out.mtime         = (int64_t)_e.mtime;

    return out;
}

/**
 * @brief A C++ entry from the kernel's borrowed form.
 *
 * @param[in] _e  the kernel's entry.
 * @return an entry holding COPIES of _e's name and data.
 *
 * Copies, because the kernel's spans point into an arena the caller is about
 * to discard.
 */
static
DArchiveEntry
lift_entry(
    const dj_archive_entry& _e
)
{
    DArchiveEntry out;

    if ( (_e.name.data != 0) &&
         (_e.name.length != 0) )
    {
        out.name.assign(_e.name.data,
                        _e.name.length);
    }

    if ( (_e.data.data != 0) &&
         (_e.data.size != 0) )
    {
        out.data.assign(static_cast<const char*>(_e.data.data),
                        _e.data.size);
    }

    out.is_directory = (_e.is_directory != 0);
    out.mode         = (unsigned int)_e.mode;
    out.mtime        = (long)_e.mtime;

    return out;
}

/*
archive_create
  Build an archive of [_items, _items + _count) in format _fmt into _out.

  _out is CLEARED first: the kernel appends, so a caller reusing a blob would
otherwise concatenate two archives into a file that is valid up to the first
end-of-archive marker and silently truncated after it.

Parameter(s):
  _fmt:   the container format.
  _items: the members, in order; may be null when _count is 0.
  _count: how many.
  _opt:   the tuning; UNSET knobs are resolved by the kernel.
  _out:   receives the container bytes.
Return:
  status_ok, or the kernel's status unchanged.

*/
DPackStatus
archive_create(
    format_id              _fmt,
    const DArchiveEntry*   _items,
    std::size_t            _count,
    const DArchiveOptions& _opt,
    byte_blob&             _out
)
{
    std::vector<dj_archive_entry> lowered;
    std::vector<unsigned char>    stage;
    dj_archive_options            opt  = _opt.lower();
    std::size_t                   need = 0;

    _out.clear();

    // a null base names no members: with a count it is a malformed request,
    // and lowering it would read through the null pointer
    if ( (_items == 0) &&
         (_count != 0) )
    {
        return status_invalid_argument;
    }

    lowered.reserve(_count);

    for (std::size_t i = 0; i < _count; ++i)
    {
        lowered.push_back(lower_entry(_items[i]));
    }

    // an empty vector must not be indexed; pass a null base with count 0
    const dj_archive_entry* base =
        lowered.empty() ? (const dj_archive_entry*)0 : &lowered[0];

    // the stage: a tar.gz's tar, a ZIP's plans and scratch, so that a ZIP
    // compresses each member once; nothing for the other formats
    DPackStatus s = d_archive_stage_size(_fmt,
                                         base,
                                         _count,
                                         &opt,
                                         &need);

    if (s != status_ok)
    {
        return s;
    }

    stage.resize(need);

    dj_pack_sink sink = { &entry_sink_write, &_out };

    return d_archive_create_staged_to_sink(_fmt,
                                           base,
                                           _count,
                                           &opt,
                                           stage.empty() ? (void*)0 : &stage[0],
                                           stage.size(),
                                           sink,
                                           0);
}

/*
archive_extract
  Extract the archive in [_in, _in + _n) of format _fmt into _out.

  Measure, then fill.  The kernel reports the entry count and the arena size
before the fact, so the two regions are sized once and there is no
guess-and-double loop.  A second BUFFER_TOO_SMALL after growing to the reported
size would mean the kernel disagreed with itself, so it is surfaced rather than
retried again.

Parameter(s):
  _fmt: the container format.
  _in:  the archive bytes.
  _n:   how many.
  _out: receives the members; cleared first.
Return:
  status_ok, or the kernel's status unchanged.

*/
DPackStatus
archive_extract(
    format_id   _fmt,
    const char* _in,
    std::size_t _n,
    entry_list& _out
)
{
    DArchiveOptions               defaults;
    dj_archive_options            opt = defaults.lower();
    dj_archive_layout             layout;  // filled before it is read
    std::vector<dj_archive_entry> slots;
    std::vector<char>             arena;

    _out.clear();

    DPackStatus s = d_archive_measure(_fmt,
                                      _in,
                                      _n,
                                      &opt,
                                      &layout);

    if (s != status_ok)
    {
        return s;
    }

    if (layout.entry_count == 0)
    {
        return status_ok;
    }

    slots.resize(layout.entry_count);
    arena.resize(layout.arena_size ? layout.arena_size : 1);

    s = d_archive_extract(_fmt,
                          _in,
                          _n,
                          &opt,
                          &slots[0],
                          slots.size(),
                          &arena[0],
                          arena.size(),
                          &layout);

    if (s != status_ok)
    {
        return s;
    }

    _out.reserve(layout.entry_count);

    for (std::size_t i = 0; i < layout.entry_count; ++i)
    {
        _out.push_back(lift_entry(slots[i]));
    }

    return status_ok;
}

/*
format_can_write
  Runtime write capability of a format id.

Parameter(s):
  _fmt: the format to query.
Return:
  true when this build can create that format.

*/
bool
format_can_write(
    format_id _fmt
)
{
    return (d_format_is_writable(_fmt) != 0);
}

/*
format_can_read
  Runtime read capability of a format id.

  Kept separate from write capability on purpose: RAR is readable by several
backends and writable by none, so a single "supported" predicate would make a
writer report that formal fact as though the format were unknown.

Parameter(s):
  _fmt: the format to query.
Return:
  true when this build can read that format.

*/
bool
format_can_read(
    format_id _fmt
)
{
    return (d_format_is_readable(_fmt) != 0);
}

}  // namespace internal

NS_END  // djinterp

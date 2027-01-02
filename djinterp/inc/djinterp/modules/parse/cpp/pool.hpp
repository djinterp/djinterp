/*******************************************************************************
* djinterp [parse]                                                      pool.hpp
*
*   The C++ face of the intern pool declared in pool.h.
*   `DPool` derives from dj_parse_pool, adds no data member, and is asserted
* layout-identical - so a C stage interns into a C++ pool by taking its
* address.  What the C++ side adds is lifetime and the two typed spellings of
* an intern, since a blob and a string differ only in whether the terminator
* travels with them and getting that wrong is silent.
*
*   `DFixedPool<Bytes, Entries>` carries its own storage, for a stage that must
* not allocate.
*
* HOW TO USE
* ----------
*   Declare a DPool, or a DFixedPool<Bytes, Entries> where a stage must not
* allocate, intern blobs and strings, and pass its address to a C stage.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_ knobs it reads, each described where it is set:
* D_CFG_PARSE_POOL_HEAP, set in modules/parse/config/c/cfg_parse.h.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/pool.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/

#ifndef DJINTERP_PARSE_POOL_HPP
#define DJINTERP_PARSE_POOL_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::is_standard_layout
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./charset.hpp"              // parse::charset, and NS_PARSE
#include "../c/pool.h"                // the C pool this layer faces
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t,
                                                       // uint64_t


NS_DJINTERP
NS_PARSE

// DPool
//   class: the blob store and its table, with lifetime.  Move-only: two owners
// of one blob store is not a thing worth supporting, and every index handed
// out refers into exactly one pool.
class DPool : public dj_parse_pool
{
public:
    // DPool
    //   constructor: an empty pool owning nothing, which interns nothing.
    DPool() noexcept
    {
        d_parse_pool_init(this, nullptr, 0u, nullptr, 0u);
    }

    // DPool
    //   constructor: a pool over caller-supplied storage.
    DPool(
        char*                _bytes,
        re_std::uint32_t     _byte_capacity,
        dj_parse_pool_entry* _entries,
        re_std::uint32_t     _entry_capacity
    ) noexcept
    {
        d_parse_pool_init(this,
                          _bytes,
                          _byte_capacity,
                          _entries,
                          _entry_capacity);
    }

    DPool(
        const DPool& _other
    ) = delete;
    DPool& operator=(
        const DPool& _other
    ) = delete;

    // DPool
    //   constructor: takes over another pool's storage and ownership.
    DPool(
        DPool&& _other
    ) noexcept
        : dj_parse_pool(_other)
    {
        d_parse_pool_init(&_other, nullptr, 0u, nullptr, 0u);
    }

    // operator=
    //   function: releases this pool, then takes over another's.
    DPool&
    operator=(
        DPool&& _other
    ) noexcept
    {
        // guard against self-move, which would release the storage being taken
        if (this != &_other)
        {
            d_parse_pool_release(this);

            static_cast<dj_parse_pool&>(*this) = _other;

            d_parse_pool_init(&_other, nullptr, 0u, nullptr, 0u);
        }

        return *this;
    }

    // ~pool
    //   destructor: releases any storage this pool owns.
    ~DPool() noexcept
    {
        d_parse_pool_release(this);
    }

#if (D_INTERNAL_PARSE_POOL_HEAP == 1)
    // reserve
    //   function: replaces this pool's storage with storage it allocates and
    // owns, which then grows on demand.  Returns false if refused.
    D_NODISCARD bool reserve(
        re_std::uint32_t _byte_capacity  = 0u,
        re_std::uint32_t _entry_capacity = 0u
    ) noexcept
    {
        d_parse_pool_release(this);

        return (d_parse_pool_init_heap(this,
                                       _byte_capacity,
                                       _entry_capacity) == 0);
    }
#endif  // D_INTERNAL_PARSE_POOL_HEAP

    // intern
    //   function: the index of a blob, adding it if it is not already present.
    re_std::uint32_t intern(
        const void*      _data,
        re_std::uint32_t _length
    ) noexcept
    {
        return d_parse_pool_intern(this, _data, _length);
    }

    // intern
    //   function: the index of a string, terminator included.
    re_std::uint32_t intern(
        const char* _text
    ) noexcept
    {
        return d_parse_pool_intern_string(this, _text);
    }

    // intern
    //   function: the index of a character class, stored as its own bytes.
    re_std::uint32_t intern(
        const dj_parse_charset& _set
    ) noexcept
    {
        return d_parse_pool_intern(this, _set.bits, D_PARSE_CHARSET_BYTES);
    }

    // find
    //   accessor: the index of a blob already interned, without adding one.
    re_std::uint32_t find(
        const void*      _data,
        re_std::uint32_t _length
    ) const noexcept
    {
        return d_parse_pool_find(this, _data, _length);
    }

    // data
    //   accessor: the bytes of an interned blob, or null.
    const void* data(
        re_std::uint32_t _index
    ) const noexcept
    {
        return d_parse_pool_data(this, _index);
    }

    // length
    //   accessor: the length of an interned blob, or 0.
    re_std::uint32_t length(
        re_std::uint32_t _index
    ) const noexcept
    {
        return d_parse_pool_length(this, _index);
    }

    // text
    //   accessor: an interned string, or "".  Never null.
    const char* text(
        re_std::uint32_t _index
    ) const noexcept
    {
        return d_parse_pool_string(this, _index);
    }

    // set
    //   accessor: an interned character class, or null when the index names a
    // blob of another size.
    const dj_parse_charset* set(
        re_std::uint32_t _index
    ) const noexcept
    {
        if (length(_index) != D_PARSE_CHARSET_BYTES)
        {
            return nullptr;
        }

        return static_cast<const dj_parse_charset*>(data(_index));
    }

    // clear
    //   function: empties the pool for reuse, keeping its storage.
    //   CAUTION: every index handed out becomes meaningless.
    void clear() noexcept
    {
        d_parse_pool_reset(this);

        return;
    }

    // size
    //   accessor: how many blobs are interned.
    D_CONSTEXPR_CPP14
    re_std::uint32_t size() const noexcept
    {
        return count;
    }

    // digest
    //   accessor: a 64-bit key over everything the pool holds.
    re_std::uint64_t digest() const noexcept
    {
        return d_parse_pool_hash(this);
    }
};

// DFixedPool
//   class: a pool carrying its own storage, for a stage that must not
// allocate.  Not layout-identical to the C pool, because it adds the arrays as
// members; it converts through its base as any derived class does.
template<re_std::uint32_t Bytes,
         re_std::uint32_t Entries>
class DFixedPool : public DPool
{
public:
    // DFixedPool
    //   constructor: binds the embedded arrays as this pool's storage.
    DFixedPool() noexcept
    {
        d_parse_pool_init(this, m_bytes, Bytes, m_entries, Entries);
    }

private:
    char                m_bytes[Bytes];
    dj_parse_pool_entry m_entries[Entries];
};

//   The claim this header makes is that its type costs nothing over the C one.
D_STATIC_ASSERT(sizeof(DPool) == sizeof(dj_parse_pool),
                "parse::pool must add no data member");
D_STATIC_ASSERT(alignof(DPool) == alignof(dj_parse_pool),
                "parse::pool must add no data member");
D_STATIC_ASSERT(std::is_standard_layout<DPool>::value,
                "parse::pool must remain standard-layout");

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_POOL_HPP

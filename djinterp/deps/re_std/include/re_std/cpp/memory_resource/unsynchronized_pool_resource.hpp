/*******************************************************************************
* re_std [memory_resource]                      unsynchronized_pool_resource.hpp
*
* memory from pools of blocks:
*   One pool for each size of block, 8, 16, 32 bytes and so on, and what is
* asked for comes from the first whose blocks are large enough. What is given
* back goes back to its pool, and is the next that the pool gives. So containers
* of nodes, which ask for many pieces of a few sizes, get them in the time of a
* few instructions and next to each other. A pool that has no block left asks
* the resource behind it for a chunk of them, each of twice as many as the one
* before it.
*
*   What is larger than the largest block, or is to be aligned to more than 64
* bytes, goes to the resource behind the pools by itself.
*
*   All of it goes back when the resource is released or destroyed, what has not
* been given back to the pools, too. Only one thread may use it at a time;
* ./synchronized_pool_resource.hpp is for more.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::unsynchronized_pool_resource, part of
* re_std's <memory_resource>. std has it from C++17, and re_std at every level.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/memory_resource/unsynchronized_pool_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_UNSYNCHRONIZED_POOL_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_UNSYNCHRONIZED_POOL_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../type_traits/alignment_of.hpp"  // alignment_of
#include "./default_resource.hpp"           // get_default_resource
#include "./memory_resource.hpp"            // memory_resource
#include "./pool_options.hpp"               // pool_options
#include "./resource_size.hpp"              // resource_size

// std
#include <cstddef>  // size_t
#include <new>      // placement new


namespace re_std
{

namespace pmr
{

// unsynchronized_pool_resource
//   class: that resource.
class unsynchronized_pool_resource
    : public memory_resource
{
public:
    // ---------------------------------------------------------------
    // construction
    // ---------------------------------------------------------------

    /**
     * @brief Makes pools that ask the default resource. They ask for nothing
     *        before they are asked.
     */
    unsynchronized_pool_resource()
        : m_upstream(pmr::get_default_resource()),
          m_options(settled(pool_options())),
          m_count(pool_of(m_options.largest_required_pool_block) + 1),
          m_pools(0),
          m_pieces(0)
    {}

    /**
     * @brief Makes pools that ask a resource.
     *
     * @param[in] _upstream  that resource, not null.
     */
    explicit
    unsynchronized_pool_resource(
        memory_resource* _upstream
    )
        : m_upstream(_upstream),
          m_options(settled(pool_options())),
          m_count(pool_of(m_options.largest_required_pool_block) + 1),
          m_pools(0),
          m_pieces(0)
    {}

    /**
     * @brief Makes pools with options, that ask the default resource.
     *
     * @param[in] _options  the options.
     */
    explicit
    unsynchronized_pool_resource(
        const pool_options& _options
    )
        : m_upstream(pmr::get_default_resource()),
          m_options(settled(_options)),
          m_count(pool_of(m_options.largest_required_pool_block) + 1),
          m_pools(0),
          m_pieces(0)
    {}

    /**
     * @brief Makes pools with options, that ask a resource.
     *
     * @param[in] _options   the options.
     * @param[in] _upstream  that resource, not null.
     */
    unsynchronized_pool_resource(
        const pool_options& _options,
        memory_resource*    _upstream
    )
        : m_upstream(_upstream),
          m_options(settled(_options)),
          m_count(pool_of(m_options.largest_required_pool_block) + 1),
          m_pools(0),
          m_pieces(0)
    {}

    /**
     * @brief Gives back all that it has.
     */
    virtual
    ~unsynchronized_pool_resource()
    {
        release();
    }

    // ---------------------------------------------------------------
    // what it has
    // ---------------------------------------------------------------

    /**
     * @brief Gives back all that it has, whatever has not been given back to
     *        it.
     */
    void
    release()
    {
        if (m_pools != 0)
        {
            for (std::size_t i = 0; i < m_count; ++i)
            {
                m_release(m_pools[i],
                          block_size(i));
            }

            m_upstream->deallocate(m_pools,
                                   m_count * sizeof(pool),
                                   alignment_of<pool>::value);
            m_pools = 0;
        }

        while (m_pieces != 0)
        {
            piece* const      last      = m_pieces;
            const std::size_t size      = last->size;
            const std::size_t alignment = last->alignment;
            char* const       room      =
                reinterpret_cast<char*>(last) - (size - sizeof(piece));

            m_pieces = last->before;
            m_upstream->deallocate(room,
                                   size,
                                   alignment);
        }

        return;
    }

    /**
     * @brief Finds the resource that the pools ask.
     *
     * @return a pointer to it.
     */
    memory_resource*
    upstream_resource() const
    {
        return m_upstream;
    }

    /**
     * @brief Finds the options, as they came to be: the largest block is a
     *        power of two, and what was left to re_std is settled.
     *
     * @return the options.
     */
    pool_options
    options() const
    {
        return m_options;
    }

protected:
    /**
     * @brief Gives a block of a pool, or a piece from the resource behind them
     *        where no pool has blocks for it.
     *
     * @param[in] _bytes      how much.
     * @param[in] _alignment  the alignment.
     * @return the block; throws what the resource behind the pools throws.
     */
    virtual
    void*
    do_allocate(
        std::size_t _bytes,
        std::size_t _alignment
    ) RE_STD_OVERRIDE
    {
        const std::size_t size = (_bytes > _alignment) ? _bytes : _alignment;

        if ( (size > m_options.largest_required_pool_block) ||
             (_alignment > widest_alignment) )
        {
            return m_give_piece(_bytes,
                                _alignment);
        }

        if (m_pools == 0)
        {
            m_make_pools();
        }

        const std::size_t number = pool_of(size);
        pool&             source = m_pools[number];

        if (source.given_back != 0)
        {
            block* const first = source.given_back;

            source.given_back = first->after;

            return first;
        }

        if (source.fresh == source.end)
        {
            m_make_chunk(source,
                         block_size(number));
        }

        char* const first = source.fresh;

        source.fresh += block_size(number);

        return first;
    }

    /**
     * @brief Takes a block back into its pool, or gives a piece back to where
     *        it is from.
     *
     * @param[in] _memory     the block or the piece.
     * @param[in] _bytes      how much, as do_allocate was told.
     * @param[in] _alignment  the alignment, as do_allocate was told.
     */
    virtual
    void
    do_deallocate(
        void*       _memory,
        std::size_t _bytes,
        std::size_t _alignment
    ) RE_STD_OVERRIDE
    {
        const std::size_t size = (_bytes > _alignment) ? _bytes : _alignment;

        if ( (size > m_options.largest_required_pool_block) ||
             (_alignment > widest_alignment) )
        {
            m_take_piece(static_cast<char*>(_memory),
                         _bytes);

            return;
        }

        pool&        source = m_pools[pool_of(size)];
        block* const first  = ::new (_memory) block;

        first->after      = source.given_back;
        source.given_back = first;

        return;
    }

    /**
     * @brief Tests whether another resource is this one.
     *
     * @param[in] _other  the other resource.
     * @return whether.
     */
    virtual
    bool
    do_is_equal(
        const memory_resource& _other
    ) const RE_STD_NOEXCEPT RE_STD_OVERRIDE
    {
        return (this == &_other);
    }

private:
    // block
    //   struct: what is noted in a block that was given back.
    struct block
    {
        // after
        //   member: the one that was given back before it.
        block* after;
    };

    // chunk
    //   struct: what is noted behind the blocks of a chunk.
    struct chunk
    {
        // before, size
        //   member: the chunk before it, and its size, with this note.
        chunk*      before;
        std::size_t size;
    };

    // pool
    //   struct: the blocks of one size.
    struct pool
    {
        // given_back
        //   member: the blocks that were, the last one first.
        block* given_back;

        // fresh, end
        //   member: the blocks of the last chunk that no one had yet.
        char* fresh;
        char* end;

        // chunks, blocks
        //   member: the last chunk, and how many blocks the next one has.
        chunk*      chunks;
        std::size_t blocks;
    };

    // piece
    //   struct: what is noted behind a piece from the resource itself.
    struct piece
    {
        // before, after
        //   member: the piece that was given before it, and the one after.
        piece* before;
        piece* after;

        // size, alignment
        //   member: what the resource was asked for, with this note.
        std::size_t size;
        std::size_t alignment;
    };

    // smallest_block, widest_alignment
    //   constant: the size of the blocks of the first pool, a power of two that
    // has room for the note in one, and the widest alignment that a block has.
    static const std::size_t smallest_block   = 8;
    static const std::size_t widest_alignment = 64;

    // default_block, most_block, first_chunk, most_chunk
    //   constant: the largest block where the options leave it open and where
    // they ask for more, and how large the first chunk of a pool is, and how
    // large one gets, as far as whole blocks can say.
    static const std::size_t default_block = 4096;
    static const std::size_t most_block    = std::size_t(1) << 22;
    static const std::size_t first_chunk   = 1024;
    static const std::size_t most_chunk    = std::size_t(1) << 20;

    /**
     * @brief Finds the size of a pool's blocks.
     *
     * @param[in] _number  the pool's number.
     * @return the size.
     */
    static
    std::size_t
    block_size(
        std::size_t _number
    ) RE_STD_NOEXCEPT
    {
        return smallest_block << _number;
    }

    /**
     * @brief Finds the first pool whose blocks are large enough.
     *
     * @param[in] _size  for this.
     * @return the pool's number.
     */
    static
    std::size_t
    pool_of(
        std::size_t _size
    ) RE_STD_NOEXCEPT
    {
        if (_size <= smallest_block)
        {
            return 0;
        }

        #if ( defined(__GNUC__) || defined(__clang__) )
            // the bits of the size less one, but for the three of a smallest
            // block
            return ( (8 * sizeof(unsigned long)) - 3 -
                     static_cast<std::size_t>(__builtin_clzl(
                         static_cast<unsigned long>(_size - 1))) );
        #else
            std::size_t number = 1;

            while (block_size(number) < _size)
            {
                ++number;
            }

            return number;
        #endif
    }

    /**
     * @brief Settles what options leave open.
     *
     * @param[in] _options  the options.
     * @return the options that there will be.
     */
    static
    pool_options
    settled(
        pool_options _options
    ) RE_STD_NOEXCEPT
    {
        std::size_t& largest = _options.largest_required_pool_block;
        std::size_t& most    = _options.max_blocks_per_chunk;

        if (largest == 0)
        {
            largest = default_block;
        }

        largest = (largest > most_block) ? std::size_t(most_block)
                                         : block_size(pool_of(largest));

        if ( (most == 0) ||
             (most > most_chunk / smallest_block) )
        {
            most = most_chunk / smallest_block;
        }

        return _options;
    }

    /**
     * @brief Makes the pools, which have no block yet.
     */
    void
    m_make_pools()
    {
        pool* const pools = static_cast<pool*>(
            m_upstream->allocate(m_count * sizeof(pool),
                                 alignment_of<pool>::value));

        for (std::size_t i = 0; i < m_count; ++i)
        {
            void* const       place = pools + i;
            pool* const       made  = ::new (place) pool;
            const std::size_t first = first_chunk / block_size(i);

            made->given_back = 0;
            made->fresh      = 0;
            made->end        = 0;
            made->chunks     = 0;
            made->blocks     = m_limited((first == 0) ? 1 : first,
                                         block_size(i));
        }

        m_pools = pools;

        return;
    }

    /**
     * @brief Limits the blocks of a chunk.
     *
     * @param[in] _blocks  how many there would be.
     * @param[in] _size    the size of one.
     * @return how many there will be.
     */
    std::size_t
    m_limited(
        std::size_t _blocks,
        std::size_t _size
    ) const RE_STD_NOEXCEPT
    {
        const std::size_t whole = most_chunk / _size;
        const std::size_t most  = m_options.max_blocks_per_chunk;
        std::size_t       count = _blocks;

        if (count > most)
        {
            count = most;
        }

        if (count > whole)
        {
            count = (whole == 0) ? 1 : whole;
        }

        return count;
    }

    /**
     * @brief Finds how a chunk is aligned: as its blocks are.
     *
     * @param[in] _size  the size of a block.
     * @return the alignment.
     */
    static
    std::size_t
    chunk_alignment(
        std::size_t _size
    ) RE_STD_NOEXCEPT
    {
        return (_size > widest_alignment) ? std::size_t(widest_alignment)
                                          : _size;
    }

    /**
     * @brief Asks for a chunk of blocks for a pool that has none.
     *
     * @param[in,out] _pool  the pool.
     * @param[in]     _size  the size of a block.
     */
    void
    m_make_chunk(
        pool&       _pool,
        std::size_t _size
    )
    {
        const std::size_t room  = _pool.blocks * _size;
        const std::size_t size  = room + sizeof(chunk);
        char* const       given = static_cast<char*>(
            m_upstream->allocate(size,
                                 chunk_alignment(_size)));
        chunk* const      note  =
            ::new (static_cast<void*>(given + room)) chunk;

        note->before = _pool.chunks;
        note->size   = size;
        _pool.chunks = note;
        _pool.fresh  = given;
        _pool.end    = given + room;
        _pool.blocks = m_limited(2 * _pool.blocks,
                                 _size);

        return;
    }

    /**
     * @brief Gives the chunks of a pool back.
     *
     * @param[in] _pool  the pool.
     * @param[in] _size  the size of a block.
     */
    void
    m_release(
        const pool& _pool,
        std::size_t _size
    )
    {
        chunk* last = _pool.chunks;

        while (last != 0)
        {
            chunk* const      before = last->before;
            const std::size_t size   = last->size;

            m_upstream->deallocate(
                reinterpret_cast<char*>(last) - (size - sizeof(chunk)),
                size,
                chunk_alignment(_size));
            last = before;
        }

        return;
    }

    /**
     * @brief Gives a piece from the resource itself, and notes it.
     *
     * @param[in] _bytes      how much.
     * @param[in] _alignment  the alignment.
     * @return the piece.
     */
    void*
    m_give_piece(
        std::size_t _bytes,
        std::size_t _alignment
    )
    {
        typedef re_std::internal::resource_size sizes;

        const std::size_t room      =
            sizes::rounded(_bytes,
                           alignment_of<piece>::value);
        const std::size_t size      = sizes::sum(room,
                                                 sizeof(piece));
        const std::size_t alignment =
            (_alignment > alignment_of<piece>::value)
                ? _alignment
                : static_cast<std::size_t>(alignment_of<piece>::value);
        char* const       given     =
            static_cast<char*>(m_upstream->allocate(size,
                                                    alignment));
        piece* const      note      =
            ::new (static_cast<void*>(given + room)) piece;

        note->before    = m_pieces;
        note->after     = 0;
        note->size      = size;
        note->alignment = alignment;

        if (m_pieces != 0)
        {
            m_pieces->after = note;
        }

        m_pieces = note;

        return given;
    }

    /**
     * @brief Gives such a piece back.
     *
     * @param[in] _piece  the piece.
     * @param[in] _bytes  how much it is.
     */
    void
    m_take_piece(
        char*       _piece,
        std::size_t _bytes
    )
    {
        const std::size_t room =
            re_std::internal::resource_size::rounded(
                _bytes,
                alignment_of<piece>::value);
        piece* const      note = reinterpret_cast<piece*>(_piece + room);

        if (note->before != 0)
        {
            note->before->after = note->after;
        }

        if (note->after != 0)
        {
            note->after->before = note->before;
        }
        else
        {
            m_pieces = note->before;
        }

        m_upstream->deallocate(_piece,
                               note->size,
                               note->alignment);

        return;
    }

private:
    // there is one owner of the chunks
    RE_STD_DELETED_FN(
        unsynchronized_pool_resource(const unsynchronized_pool_resource&))
    RE_STD_DELETED_FN(
        unsynchronized_pool_resource&
        operator=(const unsynchronized_pool_resource&))

    // m_upstream, m_options
    //   member: the resource behind the pools, and the options.
    memory_resource* m_upstream;
    pool_options     m_options;

    // m_count, m_pools, m_pieces
    //   member: how many pools there are, the pools, once there are any, and
    // the last piece that went by them.
    std::size_t m_count;
    pool*       m_pools;
    piece*      m_pieces;
};

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_UNSYNCHRONIZED_POOL_RESOURCE_HPP

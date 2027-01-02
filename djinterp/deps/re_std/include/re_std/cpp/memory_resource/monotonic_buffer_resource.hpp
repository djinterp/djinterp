/*******************************************************************************
* re_std [memory_resource]                         monotonic_buffer_resource.hpp
*
* memory that is only given, and taken back all at once:
*   It gives one piece after the other from a buffer, and takes none back until
* it is released or destroyed. That is as fast as it gets, for what is built up,
* used and thrown away: a request, a frame, a parse tree. The first buffer may
* be the program's own, on the stack, too. When it is used up the resource
* behind it is asked for another, each twice as large as the one before it.
*
*   Only one thread may use it at a time.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::monotonic_buffer_resource, part of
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
* path:      /include/re_std/cpp/memory_resource/monotonic_buffer_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_MONOTONIC_BUFFER_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_MONOTONIC_BUFFER_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../type_traits/alignment_of.hpp"  // alignment_of
#include "./default_resource.hpp"           // get_default_resource
#include "./memory_resource.hpp"            // memory_resource
#include "./resource_size.hpp"              // resource_size

// std
#include <cstddef>  // size_t
#include <new>      // placement new


namespace re_std
{

namespace pmr
{

// monotonic_buffer_resource
//   class: that resource.
class monotonic_buffer_resource
    : public memory_resource
{
public:
    // ---------------------------------------------------------------
    // construction
    // ---------------------------------------------------------------

    /**
     * @brief Makes one that asks the default resource when it is asked first.
     */
    monotonic_buffer_resource()
        : m_upstream(pmr::get_default_resource()),
          m_buffers(0),
          m_initial(0),
          m_initial_size(0),
          m_first_size(first_size),
          m_at(0),
          m_left(0),
          m_next_size(first_size)
    {}

    /**
     * @brief Makes one that asks a resource when it is asked first.
     *
     * @param[in] _upstream  that resource, not null.
     */
    explicit
    monotonic_buffer_resource(
        memory_resource* _upstream
    )
        : m_upstream(_upstream),
          m_buffers(0),
          m_initial(0),
          m_initial_size(0),
          m_first_size(first_size),
          m_at(0),
          m_left(0),
          m_next_size(first_size)
    {}

    /**
     * @brief Makes one whose first buffer has at least a size.
     *
     * @param[in] _size  that size, more than 0.
     */
    explicit
    monotonic_buffer_resource(
        std::size_t _size
    )
        : m_upstream(pmr::get_default_resource()),
          m_buffers(0),
          m_initial(0),
          m_initial_size(0),
          m_first_size(_size),
          m_at(0),
          m_left(0),
          m_next_size(_size)
    {}

    /**
     * @brief Makes one whose first buffer has at least a size, and comes from a
     *        resource.
     *
     * @param[in] _size      that size, more than 0.
     * @param[in] _upstream  that resource, not null.
     */
    monotonic_buffer_resource(
        std::size_t      _size,
        memory_resource* _upstream
    )
        : m_upstream(_upstream),
          m_buffers(0),
          m_initial(0),
          m_initial_size(0),
          m_first_size(_size),
          m_at(0),
          m_left(0),
          m_next_size(_size)
    {}

    /**
     * @brief Makes one whose first buffer is the program's.
     *
     * @param[in] _buffer  the buffer, which must be there as long as this is.
     * @param[in] _size    its size.
     */
    monotonic_buffer_resource(
        void*       _buffer,
        std::size_t _size
    )
        : m_upstream(pmr::get_default_resource()),
          m_buffers(0),
          m_initial(static_cast<char*>(_buffer)),
          m_initial_size((_buffer != 0) ? _size : 0),
          m_first_size(after(_buffer, _size)),
          m_at(m_initial),
          m_left(m_initial_size),
          m_next_size(m_first_size)
    {}

    /**
     * @brief Makes one whose first buffer is the program's, and the next one a
     *        resource's.
     *
     * @param[in] _buffer    the buffer, which must be there as long as this is.
     * @param[in] _size      its size.
     * @param[in] _upstream  that resource, not null.
     */
    monotonic_buffer_resource(
        void*            _buffer,
        std::size_t      _size,
        memory_resource* _upstream
    )
        : m_upstream(_upstream),
          m_buffers(0),
          m_initial(static_cast<char*>(_buffer)),
          m_initial_size((_buffer != 0) ? _size : 0),
          m_first_size(after(_buffer, _size)),
          m_at(m_initial),
          m_left(m_initial_size),
          m_next_size(m_first_size)
    {}

    /**
     * @brief Gives back all that it has.
     */
    virtual
    ~monotonic_buffer_resource()
    {
        release();
    }

    // ---------------------------------------------------------------
    // what it has
    // ---------------------------------------------------------------

    /**
     * @brief Gives back all that it has, whatever was given of it, and begins
     *        anew: with the program's buffer, if there is one.
     */
    void
    release()
    {
        while (m_buffers != 0)
        {
            buffer* const     last      = m_buffers;
            char* const       room      = last->room;
            const std::size_t size      = last->size;
            const std::size_t alignment = last->alignment;

            m_buffers = last->before;
            m_upstream->deallocate(room,
                                   size,
                                   alignment);
        }

        m_at        = m_initial;
        m_left      = m_initial_size;
        m_next_size = m_first_size;

        return;
    }

    /**
     * @brief Finds the resource that it asks for buffers.
     *
     * @return a pointer to it.
     */
    memory_resource*
    upstream_resource() const
    {
        return m_upstream;
    }

protected:
    /**
     * @brief Gives a piece of the buffer, or of a new one where it does not fit
     *        into that.
     *
     * @param[in] _bytes      how much.
     * @param[in] _alignment  the alignment.
     * @return the piece; throws what the resource behind it throws.
     */
    virtual
    void*
    do_allocate(
        std::size_t _bytes,
        std::size_t _alignment
    ) RE_STD_OVERRIDE
    {
        typedef re_std::internal::resource_size sizes;

        // two pieces of no size are to be in two places
        const std::size_t bytes = (_bytes != 0) ? _bytes : 1;
        void* const       piece = m_take(bytes,
                                         _alignment);

        if (piece != 0)
        {
            return piece;
        }

        // the note goes behind the buffer, so that the piece begins where the
        // buffer does, as it is aligned
        const std::size_t room      =
            sizes::rounded((bytes > m_next_size) ? bytes : m_next_size,
                           alignment_of<buffer>::value);
        const std::size_t size      = sizes::sum(room,
                                                 sizeof(buffer));
        const std::size_t alignment =
            (_alignment > alignment_of<buffer>::value)
                ? _alignment
                : static_cast<std::size_t>(alignment_of<buffer>::value);
        char* const       given     =
            static_cast<char*>(m_upstream->allocate(size,
                                                    alignment));
        buffer* const     note      =
            ::new (static_cast<void*>(given + room)) buffer;

        note->before    = m_buffers;
        note->room      = given;
        note->size      = size;
        note->alignment = alignment;
        m_buffers       = note;
        m_next_size     = sizes::twice(room);
        m_at            = given + bytes;
        m_left          = room - bytes;

        return given;
    }

    /**
     * @brief Does nothing: what is given stays so until release.
     */
    virtual
    void
    do_deallocate(
        void*,
        std::size_t,
        std::size_t
    ) RE_STD_OVERRIDE
    {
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
    // buffer
    //   struct: what is noted at the end of a buffer from the resource.
    struct buffer
    {
        // before
        //   member: the buffer before it.
        buffer* before;

        // room, size, alignment
        //   member: what the resource gave, and was asked for.
        char*       room;
        std::size_t size;
        std::size_t alignment;
    };

    // first_size
    //   constant: the size of the first buffer where none is asked for.
    static const std::size_t first_size = 128 * sizeof(void*);

    /**
     * @brief Finds the size of the buffer that comes after the program's.
     *
     * @param[in] _buffer  the program's.
     * @param[in] _size    its size.
     * @return twice that; the size itself where there is only a size.
     */
    static
    std::size_t
    after(
        const void* _buffer,
        std::size_t _size
    )
    {
        if (_buffer == 0)
        {
            return _size;
        }

        return re_std::internal::resource_size::twice(_size);
    }

    /**
     * @brief Gives a piece of the buffer that is in use.
     *
     * @param[in] _bytes      how much.
     * @param[in] _alignment  the alignment.
     * @return the piece; null where it does not fit.
     */
    void*
    m_take(
        std::size_t _bytes,
        std::size_t _alignment
    )
    {
        const std::size_t skip =
            re_std::internal::resource_size::to_alignment(m_at,
                                                          _alignment);

        if ( (m_at == 0)      ||
             (m_left < skip)  ||
             (m_left - skip < _bytes) )
        {
            return 0;
        }

        char* const piece = m_at + skip;

        m_at    = piece + _bytes;
        m_left -= skip + _bytes;

        return piece;
    }

    // there is one owner of the buffers
    RE_STD_DELETED_FN(
        monotonic_buffer_resource(const monotonic_buffer_resource&))
    RE_STD_DELETED_FN(
        monotonic_buffer_resource& operator=(const monotonic_buffer_resource&))

    // m_upstream, m_buffers
    //   member: the resource behind it, and the last buffer from there.
    memory_resource* m_upstream;
    buffer*          m_buffers;

    // m_initial, m_initial_size, m_first_size
    //   member: the program's buffer and its size, and the size of the first
    // buffer after it: what release goes back to.
    char*       m_initial;
    std::size_t m_initial_size;
    std::size_t m_first_size;

    // m_at, m_left, m_next_size
    //   member: where the next piece may begin and how much is left there, and
    // the size of the next buffer.
    char*       m_at;
    std::size_t m_left;
    std::size_t m_next_size;
};

}  // namespace pmr

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_MONOTONIC_BUFFER_RESOURCE_HPP

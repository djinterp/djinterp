/*******************************************************************************
* djinterp [container]                                        array_iterator.hpp
*
* Circular, chunk and window iterators over contiguous storage.
*   Thin zero-overhead wrappers for patterns unique to contiguous array storage:
*     DCircularIterator<T>   - wraps around a fixed-capacity buffer,
*                              enabling ring-buffer iteration from any
*                              head position.
*     DChunkIterator<Iter>   - groups a flat sequence into fixed-size
*                              sub-ranges (chunks), each exposed as a
*                              (data, size) pair.
*     DWindowIterator<Iter>  - slides a fixed-width window across the
*                              sequence, yielding overlapping
*                              sub-ranges.  [make_window_iterator,
*                              make_window_end) yields only full
*                              windows: none when the sequence is
*                              shorter than the window.
*   Preconditions: a chunk or window size of at least 1, and a circular
* iterator's capacity of at least 1.
*   All iterators are constexpr-capable and satisfy at least the ForwardIterator
* structural requirements.
*   Portability. C++11 baseline. Mutating constexpr operations require C++14
* relaxed constexpr; on C++11, the iterator is constexpr-constructible but
* mutators degrade to non-constexpr (handled by the same D_CONSTEXPR macro used
* in constexpr_iterator.hpp).
*
* HOW TO USE
* ----------
*   Include it and wrap a buffer with DCircularIterator for ring traversal,
* DChunkIterator for fixed-size chunks (each a DChunkRef), or DWindowIterator
* (make_window_iterator / make_window_end) for overlapping windows.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++14 it is empty.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/cpp/container/array/array_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.24
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTEXPR FEATURE GATE (mutators)
    ---------------------------------
2.  VOCABULARY: DChunkRef / DWindowRef
    ----------------------------------
3.  DCircularIterator
    -----------------
4.  DChunkIterator
    --------------
5.  DWindowIterator
    ---------------
6.  FACTORY FUNCTIONS
    -----------------
*/

#ifndef DJINTERP_CONTAINER_ARRAY_ITERATOR_HPP
#define DJINTERP_CONTAINER_ARRAY_ITERATOR_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>   // std::size_t, std::ptrdiff_t
#include <iterator>  // std::iterator_traits, std::forward_iterator_tag
// djinterp
#include "../../djinterp.hpp"  // framework root


//==============================================================================
// 1.  CONSTEXPR FEATURE GATE (mutators)
//==============================================================================

// D_INTERNAL_AIT_CONSTEXPR
//   macro (internal): D_CONSTEXPR where a constexpr member may change its
// object, from C++14, and empty below.
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    #define D_INTERNAL_AIT_CONSTEXPR D_CONSTEXPR
#else
    #define D_INTERNAL_AIT_CONSTEXPR
#endif

NS_DJINTERP


//==============================================================================
// 2.  VOCABULARY: DChunkRef / DWindowRef
//==============================================================================
// Lightweight non-owning views yielded by DChunkIterator
// and DWindowIterator on dereference.

// DChunkRef
//   struct: a (pointer, size) pair describing one chunk.
template<typename Type>
struct DChunkRef
{
    const Type* m_data;
    std::size_t  m_size;

    D_CONSTEXPR
    const Type& operator[](
        std::size_t _i
    ) const D_NOEXCEPT
    {
        return m_data[_i];
    }

    D_CONSTEXPR
    const Type* begin() const D_NOEXCEPT
    {
        return m_data;
    }

    D_CONSTEXPR
    const Type* end() const D_NOEXCEPT
    {
        return (m_data + m_size);
    }

    D_CONSTEXPR
    bool empty() const D_NOEXCEPT
    {
        return (m_size == 0);
    }
};

// DWindowRef
//   alias: a sliding window is structurally identical to a chunk - reuse the
// type.
#if D_ENV_CPP_FEATURE_LANG_ALIAS_TEMPLATES
    template<typename Type>
    using DWindowRef = DChunkRef<Type>;
#endif


//==============================================================================
// 3.  DCircularIterator
//==============================================================================

// DCircularIterator
//   class: iterates over a contiguous buffer with wrap- around semantics.
// Given a buffer of capacity N starting at base, a head offset, and a logical
// index, accesses base[(head + index) % capacity].
template<typename Type>
class DCircularIterator
{
public:
    using value_type        = Type;
    using difference_type   = std::ptrdiff_t;
    using pointer           = const Type*;
    using reference         = const Type&;
    using iterator_category = std::random_access_iterator_tag;

    D_CONSTEXPR
    DCircularIterator() D_NOEXCEPT
        : m_base(nullptr),
          m_capacity(0),
          m_head(0),
          m_index(0)
    {}

    D_CONSTEXPR
    DCircularIterator(
        const Type* _base,
        std::size_t _capacity,
        std::size_t _head,
        std::size_t _index
    ) D_NOEXCEPT
        : m_base(_base),
          m_capacity(_capacity),
          m_head(_head),
          m_index(_index)
    {}

    // --- dereference ---

    D_CONSTEXPR
    reference operator*() const D_NOEXCEPT
    {
        return m_base[physical_index()];
    }

    D_CONSTEXPR
    pointer operator->() const D_NOEXCEPT
    {
        return &m_base[physical_index()];
    }

    D_CONSTEXPR
    reference operator[](
        difference_type _n
    ) const D_NOEXCEPT
    {
        return m_base[
            ((m_head + m_index +
              static_cast<std::size_t>(_n)) % m_capacity)];
    }

    // --- increment / decrement ---

    D_INTERNAL_AIT_CONSTEXPR
    DCircularIterator& operator++() D_NOEXCEPT
    {
        ++m_index;

        return *this;
    }

    D_INTERNAL_AIT_CONSTEXPR
    DCircularIterator operator++(
        int
    ) D_NOEXCEPT
    {
        DCircularIterator tmp = *this;
        ++m_index;

        return tmp;
    }

    D_INTERNAL_AIT_CONSTEXPR
    DCircularIterator& operator--() D_NOEXCEPT
    {
        --m_index;

        return *this;
    }

    D_INTERNAL_AIT_CONSTEXPR
    DCircularIterator operator--(
        int
    ) D_NOEXCEPT
    {
        DCircularIterator tmp = *this;
        --m_index;

        return tmp;
    }

    // --- arithmetic ---

    D_INTERNAL_AIT_CONSTEXPR
    DCircularIterator& operator+=(
        difference_type _n
    ) D_NOEXCEPT
    {
        m_index += static_cast<std::size_t>(_n);

        return *this;
    }

    D_INTERNAL_AIT_CONSTEXPR
    DCircularIterator& operator-=(
        difference_type _n
    ) D_NOEXCEPT
    {
        m_index -= static_cast<std::size_t>(_n);

        return *this;
    }

    friend D_CONSTEXPR
    DCircularIterator operator+(
        DCircularIterator _it,
        difference_type   _n
    ) D_NOEXCEPT
    {
        return DCircularIterator(_it.m_base,
                                 _it.m_capacity,
                                 _it.m_head,
                                 _it.m_index + static_cast<std::size_t>(_n));
    }

    friend D_CONSTEXPR
    DCircularIterator operator+(
        difference_type   _n,
        DCircularIterator _it
    ) D_NOEXCEPT
    {
        return DCircularIterator(_it.m_base,
                                 _it.m_capacity,
                                 _it.m_head,
                                 _it.m_index + static_cast<std::size_t>(_n));
    }

    friend D_CONSTEXPR
    DCircularIterator operator-(
        DCircularIterator _it,
        difference_type   _n
    ) D_NOEXCEPT
    {
        return DCircularIterator(_it.m_base,
                                 _it.m_capacity,
                                 _it.m_head,
                                 _it.m_index - static_cast<std::size_t>(_n));
    }

    friend D_CONSTEXPR
    difference_type operator-(
        DCircularIterator _a,
        DCircularIterator _b
    ) D_NOEXCEPT
    {
        return ( static_cast<difference_type>(_a.m_index) -
                 static_cast<difference_type>(_b.m_index) );
    }

    // --- comparison ---

    friend D_CONSTEXPR
    bool operator==(
        DCircularIterator _a,
        DCircularIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_index == _b.m_index);
    }

    friend D_CONSTEXPR
    bool operator!=(
        DCircularIterator _a,
        DCircularIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_index != _b.m_index);
    }

    friend D_CONSTEXPR
    bool operator<(
        DCircularIterator _a,
        DCircularIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_index < _b.m_index);
    }

    friend D_CONSTEXPR
    bool operator<=(
        DCircularIterator _a,
        DCircularIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_index <= _b.m_index);
    }

    friend D_CONSTEXPR
    bool operator>(
        DCircularIterator _a,
        DCircularIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_index > _b.m_index);
    }

    friend D_CONSTEXPR
    bool operator>=(
        DCircularIterator _a,
        DCircularIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_index >= _b.m_index);
    }

    // --- accessors ---

    D_CONSTEXPR
    std::size_t logical_index() const D_NOEXCEPT
    {
        return m_index;
    }

    D_CONSTEXPR
    std::size_t physical_index() const D_NOEXCEPT
    {
        return ((m_head + m_index) % m_capacity);
    }

    D_CONSTEXPR
    std::size_t capacity() const D_NOEXCEPT
    {
        return m_capacity;
    }

private:
    const Type* m_base;
    std::size_t  m_capacity;
    std::size_t  m_head;
    std::size_t  m_index;
};


//==============================================================================
// 4.  DChunkIterator
//==============================================================================

// DChunkIterator
//   class: groups a flat contiguous range into non- overlapping chunks of
// m_chunk_size elements. The last chunk may be smaller.
template<typename Iterator>
class DChunkIterator
{
public:
    using base_value_type =
        typename std::iterator_traits<Iterator>::value_type;
    using value_type        = DChunkRef<base_value_type>;
    using difference_type   = std::ptrdiff_t;
    using reference         = value_type;
    using pointer           = const value_type*;
    using iterator_category = std::forward_iterator_tag;

    D_CONSTEXPR
    DChunkIterator() D_NOEXCEPT
        : m_current(),
          m_end(),
          m_chunk_size(0)
    {}

    D_CONSTEXPR
    DChunkIterator(
        Iterator    _current,
        Iterator    _end,
        std::size_t _chunk_size
    ) D_NOEXCEPT
        : m_current(_current),
          m_end(_end),
          m_chunk_size(_chunk_size)
    {}

    D_CONSTEXPR
    value_type operator*() const D_NOEXCEPT
    {
        const std::size_t remaining =
            static_cast<std::size_t>(m_end - m_current);
        const std::size_t actual =
            (remaining < m_chunk_size)
                ? remaining
                : m_chunk_size;

        return value_type{ &(*m_current), actual };
    }

    D_INTERNAL_AIT_CONSTEXPR
    DChunkIterator& operator++() D_NOEXCEPT
    {
        const std::size_t remaining =
            static_cast<std::size_t>(m_end - m_current);
        const std::size_t advance =
            (remaining < m_chunk_size)
                ? remaining
                : m_chunk_size;

        m_current += static_cast<typename
            std::iterator_traits<Iterator>::difference_type>(advance);

        return *this;
    }

    D_INTERNAL_AIT_CONSTEXPR
    DChunkIterator operator++(
        int
    ) D_NOEXCEPT
    {
        DChunkIterator tmp = *this;
        ++(*this);

        return tmp;
    }

    friend D_CONSTEXPR
    bool operator==(
        DChunkIterator _a,
        DChunkIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_current == _b.m_current);
    }

    friend D_CONSTEXPR
    bool operator!=(
        DChunkIterator _a,
        DChunkIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_current != _b.m_current);
    }

    D_CONSTEXPR
    Iterator base() const D_NOEXCEPT
    {
        return m_current;
    }

    D_CONSTEXPR
    std::size_t chunk_size() const D_NOEXCEPT
    {
        return m_chunk_size;
    }

private:
    Iterator    m_current;
    Iterator    m_end;
    std::size_t m_chunk_size;
};


//==============================================================================
// 5.  DWindowIterator
//==============================================================================

// DWindowIterator
//   class: slides a fixed-width window across a contiguous range, yielding
// overlapping sub-ranges. Advances by 1 element per increment.
template<typename Iterator>
class DWindowIterator
{
public:
    using base_value_type =
        typename std::iterator_traits<Iterator>::value_type;
    using value_type        = DChunkRef<base_value_type>;
    using difference_type   = std::ptrdiff_t;
    using reference         = value_type;
    using pointer           = const value_type*;
    using iterator_category = std::forward_iterator_tag;

    D_CONSTEXPR
    DWindowIterator() D_NOEXCEPT
        : m_current(),
          m_end(),
          m_window_size(0)
    {}

    D_CONSTEXPR
    DWindowIterator(
        Iterator    _current,
        Iterator    _end,
        std::size_t _window_size
    ) D_NOEXCEPT
        : m_current(_current),
          m_end(_end),
          m_window_size(_window_size)
    {}

    D_CONSTEXPR
    value_type operator*() const D_NOEXCEPT
    {
        const std::size_t remaining =
            static_cast<std::size_t>(m_end - m_current);
        const std::size_t actual =
            (remaining < m_window_size)
                ? remaining
                : m_window_size;

        return value_type{ &(*m_current), actual };
    }

    D_INTERNAL_AIT_CONSTEXPR
    DWindowIterator& operator++() D_NOEXCEPT
    {
        ++m_current;

        return *this;
    }

    D_INTERNAL_AIT_CONSTEXPR
    DWindowIterator operator++(
        int
    ) D_NOEXCEPT
    {
        DWindowIterator tmp = *this;
        ++m_current;

        return tmp;
    }

    friend D_CONSTEXPR
    bool operator==(
        DWindowIterator _a,
        DWindowIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_current == _b.m_current);
    }

    friend D_CONSTEXPR
    bool operator!=(
        DWindowIterator _a,
        DWindowIterator _b
    ) D_NOEXCEPT
    {
        return (_a.m_current != _b.m_current);
    }

    D_CONSTEXPR
    Iterator base() const D_NOEXCEPT
    {
        return m_current;
    }

    D_CONSTEXPR
    std::size_t window_size() const D_NOEXCEPT
    {
        return m_window_size;
    }

private:
    Iterator    m_current;
    Iterator    m_end;
    std::size_t m_window_size;
};


//==============================================================================
// 6.  FACTORY FUNCTIONS
//==============================================================================

// make_circular_iterator
//   factory: constructs a DCircularIterator over a fixed buffer.
template<typename Type>
D_CONSTEXPR
DCircularIterator<Type>
make_circular_iterator(
    const Type* _base,
    std::size_t _capacity,
    std::size_t _head,
    std::size_t _index
) D_NOEXCEPT
{
    return DCircularIterator<Type>(_base,
                                   _capacity,
                                   _head,
                                   _index);
}

// make_chunk_iterator
//   factory: constructs the begin DChunkIterator.
template<typename Iterator>
D_CONSTEXPR
DChunkIterator<Iterator>
make_chunk_iterator(
    Iterator    _begin,
    Iterator    _end,
    std::size_t _chunk_size
) D_NOEXCEPT
{
    return DChunkIterator<Iterator>(_begin,
                                    _end,
                                    _chunk_size);
}

// make_chunk_end
//   factory: constructs the past-the-end DChunkIterator.
template<typename Iterator>
D_CONSTEXPR
DChunkIterator<Iterator>
make_chunk_end(
    Iterator    _end,
    std::size_t _chunk_size
) D_NOEXCEPT
{
    return DChunkIterator<Iterator>(_end,
                                    _end,
                                    _chunk_size);
}

// make_window_iterator
//   factory: constructs the begin DWindowIterator.  When the sequence is
// shorter than the window there is no full window, so it returns the same
// iterator as make_window_end and the range is empty.
template<typename Iterator>
D_CONSTEXPR
DWindowIterator<Iterator>
make_window_iterator(
    Iterator    _begin,
    Iterator    _end,
    std::size_t _window_size
) D_NOEXCEPT
{
    return ( static_cast<std::size_t>(_end - _begin) < _window_size )
               ? DWindowIterator<Iterator>(_end,
                                           _end,
                                           _window_size)
               : DWindowIterator<Iterator>(_begin,
                                           _end,
                                           _window_size);
}

// make_window_end
//   factory: constructs the past-the-end DWindowIterator. The end iterator is
// positioned so the last full window's first element is at (end - window_size
// + 1).
template<typename Iterator>
D_INTERNAL_AIT_CONSTEXPR
DWindowIterator<Iterator>
make_window_end(
    Iterator    _begin,
    Iterator    _end,
    std::size_t _window_size
) D_NOEXCEPT
{
    const std::size_t dist = static_cast<std::size_t>(_end - _begin);

    // not enough data for any full window - return _end
    if (dist < _window_size)
    {
        return DWindowIterator<Iterator>(_end,
                                         _end,
                                         _window_size);
    }

    Iterator last_start = _begin +
        static_cast<typename
            std::iterator_traits<Iterator>::difference_type>(
            dist - _window_size + 1);

    return DWindowIterator<Iterator>(last_start,
                                     _end,
                                     _window_size);
}

NS_END  // djinterp

#undef D_INTERNAL_AIT_CONSTEXPR

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ARRAY_ITERATOR_HPP

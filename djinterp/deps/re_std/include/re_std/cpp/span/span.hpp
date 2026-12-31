/*******************************************************************************
* re_std [span]                                                         span.hpp
*
* class template span:
*   Non-owning view over a contiguous sequence of objects. Mirrors
* std::span<ElementType, Extent> (C++20), back-ported to C++11. Carries a
* compile-time Extent when known (zero storage overhead beyond the
* pointer) and falls back to a run-time size when Extent is
* dynamic_extent.
*
*   Tiered surface: the full accessor / subview API is available from
* C++11. constexpr coverage widens with the language tier (C++11 single-
* return members are constexpr; reverse-iterator factories become
* constexpr from C++17, matching std::reverse_iterator's constexpr-ness).
* The ranges borrowed/view opt-ins are span_range_opt_in.hpp's.
*
* HOW TO USE
* ----------
*   Include this header for re_std::span and re_std::extent, part of re_std's
* <span>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/span/span.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_SPAN_HPP
#define RE_STD_SPAN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t, ptrdiff_t

#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible,
                                           // remove_cv
#include "../array/array.hpp"              // array (for the array constructors)
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator,
                                             // for rbegin and rend

#include "./dynamic_extent.hpp"  // dynamic_extent


// reverse-iterator factories are constexpr only where the underlying
// reverse_iterator is constexpr-constructible (C++17 in std).
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
#  define RE_STD_INTERNAL_SPAN_REV_CONSTEXPR RE_STD_CONSTEXPR
#else
#  define RE_STD_INTERNAL_SPAN_REV_CONSTEXPR
#endif

namespace re_std
{

template<typename    Type,
         std::size_t Extent = dynamic_extent>
class span;

// =============================================================================
// INTERNAL STORAGE
// =============================================================================

namespace internal
{

    // is_span
    //   trait: whether a type is a span or an array, which have constructors
    // of their own.
    template<typename Type>
    struct is_span
        : re_std::is_array<Type>
    {};

    // is_span<span<Type, Extent>>
    //   struct: it is.
    template<typename    Type,
             std::size_t Extent>
    struct is_span<span<Type, Extent> >
        : re_std::true_type
    {};

    // is_span<array<Type, Size>>
    //   struct: it is an array.
    template<typename    Type,
             std::size_t Size>
    struct is_span<array<Type, Size> >
        : re_std::true_type
    {};

    // spans_range
    //   trait: whether a span of Element can view a Range: it has data() and
    // size(), its elements are Element's, but for const, and it outlives the
    // call or is only read.
    template<typename Range,
             typename Element,
             typename = void>
    struct spans_range
        : re_std::false_type
    {};

    // spans_range<Range, Element>
    //   struct: Range has both.
    template<typename Range,
             typename Element>
    struct spans_range<
        Range, Element,
        typename re_std::void_t<
            decltype(re_std::declval<Range&>().data()),
            decltype(re_std::declval<Range&>().size())> >
        : re_std::integral_constant<
              bool,
              ( (!is_span<typename re_std::remove_cv<
                     typename re_std::remove_reference<Range>::type>::type
                     >::value)               &&
                (re_std::is_convertible<
                     typename re_std::remove_pointer<
                         decltype(re_std::declval<Range&>().data())
                     >::type (*)[],
                     Element (*)[]>::value)  &&
                ( (re_std::is_lvalue_reference<Range>::value) ||
                  (re_std::is_const<Element>::value) ) )>
    {};

    // span_storage
    //   struct: holds the pointer and, for the dynamic case, the size.
    // The fixed-extent primary template stores only the pointer; the
    // size is the compile-time Extent. This keeps a fixed-extent span
    // the size of a single pointer.
    template<typename Type,
             std::size_t Extent>
    struct span_storage
    {
        Type* m_ptr;

        /**
         * @brief Makes the storage of a fixed-extent span that points to
         *        nothing.
         */
        RE_STD_CONSTEXPR
        span_storage()
            : m_ptr(0)
        {}

        /**
         * @brief Makes the storage of a fixed-extent span over _ptr; the size
         *        is the extent.
         *
         * @param[in] _ptr  the first element.
         */
        RE_STD_CONSTEXPR
        span_storage(Type* _ptr, std::size_t /*size*/) : m_ptr(_ptr)
        {}

        /**
         * @brief Returns the fixed extent.
         *
         * @return Extent.
         */
        RE_STD_CONSTEXPR
        std::size_t size() const
        {
            return Extent;
        }
    };

    // span_storage<Type, dynamic_extent>
    //   struct: specialization that additionally tracks a run-time size.
    template<typename Type>
    struct span_storage<Type, dynamic_extent>
    {
        Type*       m_ptr;
        std::size_t m_size;

        /**
         * @brief Makes the storage of a dynamic span that points to nothing and
         *        holds no element.
         */
        RE_STD_CONSTEXPR
        span_storage()
            : m_ptr(0),
              m_size(0)
        {}

        /**
         * @brief Makes the storage of a dynamic span over _size elements from
         *        _ptr.
         *
         * @param[in] _ptr   the first element.
         * @param[in] _size  how many elements.
         */
        RE_STD_CONSTEXPR
        span_storage(
            Type*       _ptr,
            std::size_t _size
        )
            : m_ptr(_ptr),
              m_size(_size)
        {}

        /**
         * @brief Returns the number of elements.
         *
         * @return the size given when it was made.
         */
        RE_STD_CONSTEXPR
        std::size_t size() const
        {
            return m_size;
        }
    };

}  // internal
// =============================================================================
// span<Type, Extent>
// =============================================================================

// span
//   class: non-owning view over Extent contiguous Type objects (or a
// run-time count when Extent == dynamic_extent).
template<typename Type,
         std::size_t Extent>
class span
{
public:

    // member types

    // element_type
    //   type: Type, the element type, cv-qualifiers kept.
    typedef Type element_type;

    // value_type
    //   type: Type without its cv-qualifiers.
    typedef typename remove_cv<Type>::type value_type;

    // size_type
    //   type: std::size_t.
    typedef std::size_t size_type;

    // difference_type
    //   type: std::ptrdiff_t.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: Type*.
    typedef Type* pointer;

    // const_pointer
    //   type: const Type*.
    typedef const Type* const_pointer;

    // reference
    //   type: Type&.
    typedef Type& reference;

    // const_reference
    //   type: const Type&.
    typedef const Type& const_reference;

    // iterator
    //   type: Type*: the iterator is a raw pointer.
    typedef Type* iterator;

    // reverse_iterator
    //   type: reverse_iterator over iterator.
    typedef re_std::reverse_iterator<iterator> reverse_iterator;

    // extent
    //   constant: the compile-time extent (dynamic_extent when run-time).
    static RE_STD_CONSTEXPR size_type extent = Extent;

    // -------------------------------------------------------------------------
    // constructors
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty span: only where a span of no element is valid,
     *        Extent 0 or dynamic.
     */
    template<std::size_t E = Extent,
             typename re_std::enable_if<(E == dynamic_extent || E == 0),
                                       int>::type = 0>
    RE_STD_CONSTEXPR
    span() noexcept
        : m_store()
    {}

    /**
     * @brief Makes a span over _count elements from _ptr.
     *
     * @param[in] _ptr    the first element.
     * @param[in] _count  how many elements.
     * @pre    [_ptr, _ptr + _count) is a valid range; for a fixed extent,
     *         _count == Extent.
     */
    RE_STD_CONSTEXPR
    span(
        pointer   _ptr,
        size_type _count
    )
        : m_store(_ptr, _count)
    {}

    /**
     * @brief Makes a span over the half-open range [_first, _last).
     *
     * @param[in] _first  the first element.
     * @param[in] _last   one past the last element.
     * @pre    [_first, _last) is a valid range; for a fixed extent, its length
     *         is Extent.
     */
    RE_STD_CONSTEXPR
    span(
        pointer _first,
        pointer _last
    )
        : m_store(_first, static_cast<size_type>(_last - _first))
    {}

    /**
     * @brief Makes a span over a C array of N elements; a fixed extent must be
     *        N.
     *
     * @param[in,out] _arr  the C array.
     */
    template<std::size_t N,
             typename re_std::enable_if<(Extent == dynamic_extent
                                        || Extent == N),
                                       int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        element_type (&_arr)[N]
    ) noexcept
        : m_store(_arr, N)
    {}

    /**
     * @brief Makes a span over a re_std::array.
     *
     * @note    Only where U(*)[] converts to element_type(*)[]: the
     *          qualification conversion std requires.
     *
     * @param[in,out] _arr  the array.
     */
    template<typename U,
             std::size_t N,
             typename re_std::enable_if<
                 (Extent == dynamic_extent || Extent == N)
                 && re_std::is_convertible<U (*)[],
                                          element_type (*)[]>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        array<U, N>& _arr
    ) noexcept
        : m_store(_arr.data(), N)
    {}

    /**
     * @brief Makes a span over a const re_std::array.
     *
     * @param[in] _arr  the array.
     */
    template<typename U,
             std::size_t N,
             typename re_std::enable_if<
                 (Extent == dynamic_extent || Extent == N)
                 && re_std::is_convertible<const U (*)[],
                                          element_type (*)[]>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        const array<U, N>& _arr
    ) noexcept
        : m_store(_arr.data(), N)
    {}

    /**
     * @brief Makes a span from another span, converting its element type or
     *        erasing its extent.
     *
     * @param[in] _other  the span to view.
     */
    template<typename U,
             std::size_t N,
             typename re_std::enable_if<
                 (Extent == dynamic_extent || N == dynamic_extent
                  || Extent == N)
                 && re_std::is_convertible<U (*)[],
                                          element_type (*)[]>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        const span<U, N>& _other
    ) noexcept
        : m_store(_other.data(), _other.size())
    {}

    /**
     * @brief Views a range that has data() and size(), such as a std::vector.
     *
     * @note Its elements must be this span's, but for const; a range that ends
     *       with the call is taken only by a span that reads.
     *
     * @param[in] _range  the range.
     */
    template<typename Range,
             typename re_std::enable_if<
                 ( (Extent == dynamic_extent) &&
                   (internal::spans_range<Range, element_type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        Range&& _range
    )
        : m_store(_range.data(), static_cast<size_type>(_range.size()))
    {}

    /**
     * @brief Views a range of a known length, by name.
     *
     * @note Its elements must be this span's, but for const; a range that ends
     *       with the call is taken only by a span that reads.
     *
     * @param[in] _range  the range. It must have Extent elements.
     */
    template<typename Range,
             typename re_std::enable_if<
                 ( (Extent != dynamic_extent) &&
                   (internal::spans_range<Range, element_type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    span(
        Range&& _range
    )
        : m_store(_range.data(), static_cast<size_type>(_range.size()))
    {}

    // copy ctor / copy assignment are the implicit, defaulted versions
    // (trivial: pointer, plus size for the dynamic specialization).

    // -------------------------------------------------------------------------
    // iterators
    // -------------------------------------------------------------------------

    /**
     * @brief Returns an iterator to the first element.
     *
     * @return an iterator to the first element; equal to end() when empty.
     */
    RE_STD_CONSTEXPR
    iterator begin() const noexcept
    {
        return data();
    }

    /**
     * @brief Returns an iterator one past the last element.
     *
     * @return an iterator one past the last element.
     */
    RE_STD_CONSTEXPR
    iterator end() const noexcept
    {
        return data() + size();
    }

    /**
     * @brief Returns a reverse iterator to the last element.
     *
     * @return a reverse iterator to the last element; equal to rend() when
     *         empty.
     */
    RE_STD_INTERNAL_SPAN_REV_CONSTEXPR reverse_iterator rbegin() const noexcept
    {
        return reverse_iterator(end());
    }

    /**
     * @brief Returns a reverse iterator one before the first element.
     *
     * @return a reverse iterator one before the first element.
     */
    RE_STD_INTERNAL_SPAN_REV_CONSTEXPR reverse_iterator rend() const noexcept
    {
        return reverse_iterator(begin());
    }

    // -------------------------------------------------------------------------
    // element access
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the first element.
     *
     * @pre The span is not empty.
     * @return a reference to the first element.
     */
    RE_STD_CONSTEXPR
    reference front() const
    {
        return *data();
    }

    /**
     * @brief Returns the last element.
     *
     * @pre The span is not empty.
     * @return a reference to the last element.
     */
    RE_STD_CONSTEXPR
    reference back() const
    {
        return *(data() + (size() - 1));
    }

    /**
     * @brief Returns the element at _idx, unchecked.
     *
     * @param[in] _idx  the index.
     * @pre    _idx < size().
     * @return a reference to the element at _idx.
     */
    RE_STD_CONSTEXPR
    reference operator[](
        size_type _idx
    ) const
    {
        return data()[_idx];
    }

    /**
     * @brief Returns a pointer to the first element.
     *
     * @return the pointer the span views from.
     */
    RE_STD_CONSTEXPR
    pointer data() const noexcept
    {
        return m_store.m_ptr;
    }

    // -------------------------------------------------------------------------
    // observers
    // -------------------------------------------------------------------------

    /**
     * @brief Returns the number of elements.
     *
     * @return the number of elements viewed.
     */
    RE_STD_CONSTEXPR
    size_type size() const noexcept
    {
        return m_store.size();
    }

    /**
     * @brief Returns the size of the elements in bytes.
     *
     * @return size() * sizeof(element_type).
     */
    RE_STD_CONSTEXPR
    size_type size_bytes() const noexcept
    {
        return m_store.size() * sizeof(element_type);
    }

    /**
     * @brief Tests whether the span views no element.
     *
     * @return true when size() is 0.
     */
    RE_STD_CONSTEXPR
    bool empty() const noexcept
    {
        return m_store.size() == 0;
    }

    // -------------------------------------------------------------------------
    // subviews
    // -------------------------------------------------------------------------

    /**
     * @brief Returns a fixed-extent span of the first Count elements.
     *
     * @pre Count <= size().
     * @return a span<element_type, Count> over the first Count elements.
     */
    template<std::size_t Count>
    RE_STD_CONSTEXPR
    span<element_type, Count> first() const
    {
        return span<element_type, Count>(data(),
                                         Count);
    }

    /**
     * @brief Returns a dynamic span of the first _count elements.
     *
     * @param[in] _count  how many elements.
     * @pre    _count <= size().
     * @return a dynamic span over the first _count elements.
     */
    RE_STD_CONSTEXPR
    span<element_type, dynamic_extent> first(
        size_type _count
    ) const
    {
        return span<element_type, dynamic_extent>(data(),
                                                  _count);
    }

    /**
     * @brief Returns a fixed-extent span of the last Count elements.
     *
     * @pre Count <= size().
     * @return a span<element_type, Count> over the last Count elements.
     */
    template<std::size_t Count>
    RE_STD_CONSTEXPR
    span<element_type, Count> last() const
    {
        return span<element_type, Count>(data() + (size() - Count),
                                         Count);
    }

    /**
     * @brief Returns a dynamic span of the last _count elements.
     *
     * @param[in] _count  how many elements.
     * @pre    _count <= size().
     * @return a dynamic span over the last _count elements.
     */
    RE_STD_CONSTEXPR
    span<element_type, dynamic_extent> last(
        size_type _count
    ) const
    { return span<element_type, dynamic_extent>(data() + (size() - _count),
                                                _count); }

    /**
     * @brief Returns the span of Count elements from Offset, both fixed at
     *        compile time.
     *
     * @pre Offset <= size(), and Count <= size() - Offset unless Count is
     *      dynamic_extent.
     * @return the subspan; its extent is Count, else Extent - Offset for a
     *         fixed parent, else dynamic.
     */
    template<std::size_t Offset,
             std::size_t Count = dynamic_extent>
    RE_STD_CONSTEXPR
    span<element_type,
         (Count != dynamic_extent
              ? Count
              : (Extent != dynamic_extent ? Extent - Offset
                                           : dynamic_extent))> subspan() const
    {
        return span<element_type,
                    (Count != dynamic_extent
                         ? Count
                         : (Extent != dynamic_extent ? Extent - Offset
                                                      : dynamic_extent))>(
            data() + Offset,
            (Count != dynamic_extent ? Count : size() - Offset));
    }

    /**
     * @brief Returns the dynamic span of _count elements from _offset;
     *        dynamic_extent means to the end.
     *
     * @param[in] _offset  the first element's index.
     * @param[in] _count   how many elements, or dynamic_extent.
     * @pre    _offset <= size(), and _count <= size() - _offset unless it is
     *         dynamic_extent.
     * @return the dynamic subspan.
     */
    RE_STD_CONSTEXPR
    span<element_type, dynamic_extent> subspan(
        size_type _offset,
        size_type _count = dynamic_extent
    ) const
    {
        return span<element_type, dynamic_extent>(
            data() + _offset,
            (_count == dynamic_extent ? size() - _offset : _count));
    }

private:

    internal::span_storage<Type, Extent> m_store;
};

// out-of-class definition of the static extent constant. Needed only on
// pre-C++17 tiers, where the in-class initializer is a declaration and a
// separate definition is required if extent is ODR-used (e.g. bound to a
// reference). On C++17+ the member is implicitly inline and a separate
// definition would be a deprecated, redundant redeclaration.
#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
template<typename Type,
         std::size_t Extent>
RE_STD_CONSTEXPR typename span<Type, Extent>::size_type
    span<Type, Extent>::extent;
#endif

// =============================================================================
// DEDUCTION GUIDES (C++17+)
// =============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

/**
 * @brief Deduces span<Type, N> from a C array (C++17).
 */
template<typename Type,
         std::size_t N>
span(
    Type (&)[N]
) -> span<Type, N>;

/**
 * @brief Deduces span<Type, N> from a re_std::array (C++17).
 */
template<typename Type,
         std::size_t N>
span(
    array<Type, N>&
) -> span<Type, N>;

/**
 * @brief Deduces span<const Type, N> from a const re_std::array (C++17).
 */
template<typename Type,
         std::size_t N>
span(
    const array<Type, N>&
) -> span<const Type, N>;

/**
 * @brief Deduces a dynamic span<Type> from a pointer and a count (C++17).
 */
template<typename Type>
span(
    Type*,
    std::size_t
) -> span<Type>;

/**
 * @brief Deduces a dynamic span<Type> from two pointers (C++17).
 */
template<typename Type>
span(
    Type*,
    Type*
) -> span<Type>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std
#undef RE_STD_INTERNAL_SPAN_REV_CONSTEXPR

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SPAN_HPP

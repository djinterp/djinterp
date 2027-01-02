/*******************************************************************************
* djinterp [re_std]                                                     span.hpp
*
* span:
*   Elements that lie side by side, seen and not owned: a pointer to the first,
* and how many they are, as C++26 has it, from C++11 on. Where the type says how
* many, it is the pointer alone. Made of a pointer or another iterator with a
* count or an end, of an array, of a range whose elements lie side by side, and
* of another span. The iterator is a pointer.
*   Below C++20 the iterators of std's containers do not say that their elements
* lie side by side: there a range is asked for data and size.
*
* HOW TO USE
* ----------
*   Include this header for re_std::span, part of re_std's <span>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/span/span.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.04
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IT IS MADE FROM
    --------------------
2.  SPAN
    ----
3.  DEDUCTION GUIDES
    ----------------
*/

#ifndef RE_STD_SPAN_HPP
#define RE_STD_SPAN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t, ptrdiff_t
// re_std
#include "../array/array.hpp"                // array
#include "../iterator/iter_reference_t.hpp"  // iter_reference_t
#include "../iterator/iterator_checks.hpp"   // is_contiguous_iterator
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
#include "../memory/to_address.hpp"          // to_address
#include "../ranges/range_checks.hpp"        // is_borrowed_range
#include "../ranges/range_reference_t.hpp"   // range_reference_t
#include "../ranges/range_side_by_side.hpp"  // is_side_by_side
#include "../ranges/ranges_access.hpp"       // ranges::data, size
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/declval.hpp"            // declval
#include "./dynamic_extent.hpp"              // dynamic_extent

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <stdexcept>  // std::out_of_range
#else
    // std
    #include <cstdlib>  // std::abort
#endif


namespace re_std
{

template<typename    Type,
         std::size_t Extent = dynamic_extent>
class span;


//==============================================================================
// 1.  WHAT IT IS MADE FROM
//==============================================================================

namespace internal
{

    // spans_elements
    //   trait: whether a span of an Element can view an array of a Given: where
    // the two are the same but for const and volatile, which may be added.
    template<typename Given,
             typename Element>
    struct spans_elements
        : is_convertible<Given (*)[], Element (*)[]>
    {};

    // spans_iterator
    //   trait: whether a span of an Element can begin at an Iter: one whose
    // elements lie side by side.
    template<typename Iter,
             typename Element,
             bool     IsAsked = is_contiguous_iterator<Iter>::value>
    struct spans_iterator
        : false_type
    {};

    // spans_iterator<Iter, Element, true>
    //   trait: where its elements are the span's.
    template<typename Iter,
             typename Element>
    struct spans_iterator<Iter, Element, true>
        : spans_elements<
              typename remove_reference<iter_reference_t<Iter> >::type,
              Element>
    {};

    // spans_until
    //   trait: whether it can end at an End: one whose distance from the Iter
    // is known, and that is no number.
    template<typename End,
             typename Iter>
    struct spans_until
        : conjunction<is_sized_sentinel_for<End, Iter>,
                      negation<is_convertible<End, std::size_t> > >
    {};

    // is_span
    //   trait: whether a type is a span, or an array of either kind: what has a
    // constructor of its own.
    template<typename Type>
    struct is_span
        : is_array<Type>
    {};

    // is_span<span<Type, Extent>>
    //   trait: true.
    template<typename    Type,
             std::size_t Extent>
    struct is_span<span<Type, Extent> >
        : true_type
    {};

    // is_span<array<Type, Size>>
    //   trait: true.
    template<typename    Type,
             std::size_t Size>
    struct is_span<array<Type, Size> >
        : true_type
    {};

    // spans_range
    //   trait: whether a span of an Element is made of a Range: one that has no
    // constructor of its own, and that outlives the call or is only read.
    template<typename Range,
             typename Element,
             bool     IsAsked =
                 ( (!is_span<typename remove_cvref<Range>::type>::value) &&
                   (is_side_by_side<Range>::value) )>
    struct spans_range
        : false_type
    {};

    // spans_range<Range, Element, true>
    //   trait: where its elements are the span's.
    template<typename Range,
             typename Element>
    struct spans_range<Range, Element, true>
        : conjunction<
              disjunction<is_borrowed_range<Range>, is_const<Element> >,
              spans_elements<
                  typename remove_reference<
                      ranges::range_reference_t<Range> >::type,
                  Element> >
    {};

    // span_storage
    //   struct: a pointer, and how many elements where the type does not say.
    // Here it does: Extent.
    template<typename    Type,
             std::size_t Extent>
    struct span_storage
    {
        Type* m_ptr;

        /**
         * @brief Makes one that points nowhere.
         */
        RE_STD_CONSTEXPR
        span_storage() RE_STD_NOEXCEPT
            : m_ptr(nullptr)
        {}

        /**
         * @brief Makes one that points to a first element.
         *
         * @param[in] _ptr  the first element.
         */
        RE_STD_CONSTEXPR
        span_storage(
            Type* _ptr,
            std::size_t
        ) RE_STD_NOEXCEPT
            : m_ptr(_ptr)
        {}

        /**
         * @brief Says how many elements there are.
         *
         * @return Extent.
         */
        RE_STD_CONSTEXPR
        std::size_t
        size() const RE_STD_NOEXCEPT
        {
            return Extent;
        }
    };

    // span_storage<Type, dynamic_extent>
    //   struct: the same where the number is known when the program runs.
    template<typename Type>
    struct span_storage<Type, dynamic_extent>
    {
        Type*       m_ptr;
        std::size_t m_size;

        /**
         * @brief Makes one of no elements.
         */
        RE_STD_CONSTEXPR
        span_storage() RE_STD_NOEXCEPT
            : m_ptr(nullptr),
              m_size(0)
        {}

        /**
         * @brief Makes one of so many elements.
         *
         * @param[in] _ptr   the first element.
         * @param[in] _size  how many.
         */
        RE_STD_CONSTEXPR
        span_storage(
            Type*       _ptr,
            std::size_t _size
        ) RE_STD_NOEXCEPT
            : m_ptr(_ptr),
              m_size(_size)
        {}

        /**
         * @brief Says how many elements there are.
         *
         * @return how many.
         */
        RE_STD_CONSTEXPR
        std::size_t
        size() const RE_STD_NOEXCEPT
        {
            return m_size;
        }
    };

    /**
     * @brief Says that there is no such element: throws std::out_of_range, or
     *        ends the program where there are no exceptions.
     */
    inline void
    span_out_of_range()
    {
    #if RE_STD_HAS_EXCEPTIONS
        throw std::out_of_range("re_std::span::at: there is no such element");
    #else
        std::abort();
    #endif
    }

}  // internal


//==============================================================================
// 2.  SPAN
//==============================================================================

// span
//   class: elements that lie side by side, seen and not owned: a pointer to
// the first, and how many they are, which is in the type where Extent says it.
template<typename    Type,
         std::size_t Extent>
class span
{
public:
    // element_type
    //   type: Type.
    typedef Type element_type;

    // value_type
    //   type: Type without const and volatile.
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
    //   type: Type*.
    typedef Type* iterator;

    // const_iterator
    //   type: the same that nothing can be changed by: a pointer as well, so
    // that a class can have a span of itself, whose end is not reached yet. std
    // has a basic_const_iterator of the pointer.
    typedef const Type* const_iterator;

    // reverse_iterator
    //   type: one that goes from the last to the first.
    typedef re_std::reverse_iterator<iterator> reverse_iterator;

    // const_reverse_iterator
    //   type: the same that nothing can be changed by.
    typedef re_std::reverse_iterator<const_iterator> const_reverse_iterator;

    // extent
    //   constant: how many elements, or dynamic_extent where the type does not
    // say.
    static RE_STD_CONSTEXPR size_type extent = Extent;

    /**
     * @brief Makes one of no elements, where the type allows none.
     */
    template<std::size_t Known = Extent,
             typename enable_if<
                 ( (Known == dynamic_extent) ||
                   (Known == 0) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span() RE_STD_NOEXCEPT
        : m_store()
    {}

    /**
     * @brief Makes one of so many elements.
     *
     * @param[in] _first  the first element.
     * @param[in] _count  how many.
     */
    template<typename    Iter,
             std::size_t Known = Extent,
             typename enable_if<
                 ( (Known == dynamic_extent) &&
                   (internal::spans_iterator<Iter, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        Iter      _first,
        size_type _count
    )
        : m_store(re_std::to_address(_first), _count)
    {}

    /**
     * @brief Makes one of so many elements, by name: the type says how many
     *        they have to be.
     *
     * @param[in] _first  the first element.
     * @param[in] _count  how many.
     */
    template<typename    Iter,
             std::size_t Known = Extent,
             typename enable_if<
                 ( (Known != dynamic_extent) &&
                   (internal::spans_iterator<Iter, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    span(
        Iter      _first,
        size_type _count
    )
        : m_store(re_std::to_address(_first), _count)
    {}

    /**
     * @brief Makes one of the elements up to an end.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   the end.
     */
    template<typename    Iter,
             typename    End,
             std::size_t Known = Extent,
             typename enable_if<
                 ( (Known == dynamic_extent)                      &&
                   (internal::spans_iterator<Iter, Type>::value)  &&
                   (internal::spans_until<End, Iter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        Iter _first,
        End  _last
    )
        : m_store(re_std::to_address(_first),
                  static_cast<size_type>(_last - _first))
    {}

    /**
     * @brief Makes one of the elements up to an end, by name: the type says how
     *        many they have to be.
     *
     * @param[in] _first  the first element.
     * @param[in] _last   the end.
     */
    template<typename    Iter,
             typename    End,
             std::size_t Known = Extent,
             typename enable_if<
                 ( (Known != dynamic_extent)                      &&
                   (internal::spans_iterator<Iter, Type>::value)  &&
                   (internal::spans_until<End, Iter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    span(
        Iter _first,
        End  _last
    )
        : m_store(re_std::to_address(_first),
                  static_cast<size_type>(_last - _first))
    {}

    /**
     * @brief Makes one of an array: of as many elements as the type says, where
     *        it does.
     *
     * @param[in] _array  the array.
     */
    template<std::size_t Size,
             typename enable_if<
                 ( (Extent == dynamic_extent) ||
                   (Extent == Size) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        element_type (&_array)[Size]
    ) RE_STD_NOEXCEPT
        : m_store(_array, Size)
    {}

    /**
     * @brief Makes one of a re_std::array: of as many elements as the type
     *        says, where it does.
     *
     * @param[in] _array  the array.
     */
    template<typename    Other,
             std::size_t Size,
             typename enable_if<
                 ( ( (Extent == dynamic_extent) ||
                     (Extent == Size) ) &&
                   (internal::spans_elements<Other, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        array<Other, Size>& _array
    ) RE_STD_NOEXCEPT
        : m_store(_array.data(), Size)
    {}

    /**
     * @brief Makes one of a re_std::array, which is const: of as many elements
     *        as the type says, where it does.
     *
     * @param[in] _array  the array.
     */
    template<typename    Other,
             std::size_t Size,
             typename enable_if<
                 ( ( (Extent == dynamic_extent) ||
                     (Extent == Size) ) &&
                   (internal::spans_elements<const Other, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        const array<Other, Size>& _array
    ) RE_STD_NOEXCEPT
        : m_store(_array.data(), Size)
    {}

    /**
     * @brief Makes one of a range whose elements lie side by side: one that
     *        stays, or one that is gone after the call, for reading.
     *
     * @param[in] _range  the range.
     */
    template<typename    Range,
             std::size_t Known = Extent,
             typename enable_if<
                 ( (Known == dynamic_extent) &&
                   (internal::spans_range<Range, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        Range&& _range
    )
        : m_store(ranges::data(_range),
                  static_cast<size_type>(ranges::size(_range)))
    {}

    /**
     * @brief Makes one of a range whose elements lie side by side: one that
     *        stays, or one that is gone after the call, for reading, by name:
     *        the type says how many they have to be.
     *
     * @param[in] _range  the range.
     */
    template<typename    Range,
             std::size_t Known = Extent,
             typename enable_if<
                 ( (Known != dynamic_extent) &&
                   (internal::spans_range<Range, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    span(
        Range&& _range
    )
        : m_store(ranges::data(_range),
                  static_cast<size_type>(ranges::size(_range)))
    {}

    /**
     * @brief Makes one of what another span sees.
     *
     * @param[in] _other  the other one.
     */
    template<typename    Given,
             std::size_t Other,
             typename enable_if<
                 ( ( (Extent == dynamic_extent) ||
                     ( (Other != dynamic_extent) &&
                       (Extent == Other) ) ) &&
                   (internal::spans_elements<Given, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    span(
        const span<Given, Other>& _other
    ) RE_STD_NOEXCEPT
        : m_store(_other.data(), _other.size())
    {}

    /**
     * @brief Makes one of what another span sees, by name, where only this one
     *        says how many they have to be.
     *
     * @param[in] _other  the other one.
     */
    template<typename    Given,
             std::size_t Other,
             typename enable_if<
                 ( (Extent != dynamic_extent)  &&
                   (Other == dynamic_extent)   &&
                   (internal::spans_elements<Given, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    span(
        const span<Given, Other>& _other
    ) RE_STD_NOEXCEPT
        : m_store(_other.data(), _other.size())
    {}

    span(
        const span&
    ) = default;

    span&
    operator=(
        const span&
    ) = default;

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    iterator
    begin() const RE_STD_NOEXCEPT
    {
        return data();
    }

    /**
     * @brief Gives the end.
     *
     * @return an iterator past the last element.
     */
    RE_STD_CONSTEXPR
    iterator
    end() const RE_STD_NOEXCEPT
    {
        return data() + size();
    }

    /**
     * @brief Gives an iterator to the last element, which goes to the first.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP17
    reverse_iterator
    rbegin() const RE_STD_NOEXCEPT
    {
        return reverse_iterator(end());
    }

    /**
     * @brief Gives the end for such an iterator.
     *
     * @return an iterator before the first element.
     */
    RE_STD_CONSTEXPR_CPP17
    reverse_iterator
    rend() const RE_STD_NOEXCEPT
    {
        return reverse_iterator(begin());
    }

    /**
     * @brief Gives begin, that nothing can be changed by.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    const_iterator
    cbegin() const RE_STD_NOEXCEPT
    {
        return begin();
    }

    /**
     * @brief Gives end, that nothing can be changed by.
     *
     * @return an iterator past the last element.
     */
    RE_STD_CONSTEXPR
    const_iterator
    cend() const RE_STD_NOEXCEPT
    {
        return end();
    }

    /**
     * @brief Gives rbegin, that nothing can be changed by.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP17
    const_reverse_iterator
    crbegin() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(cend());
    }

    /**
     * @brief Gives rend, that nothing can be changed by.
     *
     * @return an iterator before the first element.
     */
    RE_STD_CONSTEXPR_CPP17
    const_reverse_iterator
    crend() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(cbegin());
    }

    /**
     * @brief Gives the first element.
     *
     * @pre   There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    reference
    front() const
    {
        return *data();
    }

    /**
     * @brief Gives the last element.
     *
     * @pre   There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    reference
    back() const
    {
        return *(data() + (size() - 1));
    }

    /**
     * @brief Gives an element.
     *
     * @param[in] _index  its number.
     * @pre   _index is less than size().
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    reference
    operator[](
        size_type _index
    ) const
    {
        return data()[_index];
    }

    /**
     * @brief Gives an element, or says that there is none: by throwing
     *        std::out_of_range.
     *
     * @param[in] _index  its number.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    reference
    at(
        size_type _index
    ) const
    {
        if (_index >= size())
        {
            internal::span_out_of_range();
        }

        return data()[_index];
    }

    /**
     * @brief Gives a pointer to the first element.
     *
     * @return the pointer.
     */
    RE_STD_CONSTEXPR
    pointer
    data() const RE_STD_NOEXCEPT
    {
        return m_store.m_ptr;
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return how many.
     */
    RE_STD_CONSTEXPR
    size_type
    size() const RE_STD_NOEXCEPT
    {
        return m_store.size();
    }

    /**
     * @brief Says how many bytes the elements take.
     *
     * @return how many.
     */
    RE_STD_CONSTEXPR
    size_type
    size_bytes() const RE_STD_NOEXCEPT
    {
        return size() * sizeof(element_type);
    }

    /**
     * @brief Says whether there is no element.
     *
     * @return true if there is none.
     */
    RE_STD_CONSTEXPR
    bool
    empty() const RE_STD_NOEXCEPT
    {
        return (size() == 0);
    }

    /**
     * @brief Gives the first Count elements.
     *
     * @pre   Count is not greater than size().
     * @return a span of them.
     */
    template<std::size_t Count>
    RE_STD_CONSTEXPR
    span<element_type, Count>
    first() const
    {
        return span<element_type, Count>(data(), Count);
    }

    /**
     * @brief Gives the first so many elements.
     *
     * @param[in] _count  how many.
     * @pre   _count is not greater than size().
     * @return a span of them.
     */
    RE_STD_CONSTEXPR
    span<element_type, dynamic_extent>
    first(
        size_type _count
    ) const
    {
        return span<element_type, dynamic_extent>(data(), _count);
    }

    /**
     * @brief Gives the last Count elements.
     *
     * @pre   Count is not greater than size().
     * @return a span of them.
     */
    template<std::size_t Count>
    RE_STD_CONSTEXPR
    span<element_type, Count>
    last() const
    {
        return span<element_type, Count>(data() + (size() - Count), Count);
    }

    /**
     * @brief Gives the last so many elements.
     *
     * @param[in] _count  how many.
     * @pre   _count is not greater than size().
     * @return a span of them.
     */
    RE_STD_CONSTEXPR
    span<element_type, dynamic_extent>
    last(
        size_type _count
    ) const
    {
        return span<element_type, dynamic_extent>(
            data() + (size() - _count),
            _count);
    }

    // subspan_extent
    //   constant: how many elements the subspan has that begins at Offset and
    // has Count, or all that are left where that is dynamic_extent.
    template<std::size_t Offset,
             std::size_t Count>
    struct subspan_extent
        : integral_constant<std::size_t,
                            ( (Count != dynamic_extent)
                              ? Count
                              : ( (Extent != dynamic_extent)
                                  ? (Extent - Offset)
                                  : dynamic_extent ) )>
    {};

    /**
     * @brief Gives Count elements from the one numbered Offset on, or all from
     *        there on.
     *
     * @pre   Offset is not greater than size(), nor is Count than what is left.
     * @return a span of them.
     */
    template<std::size_t Offset,
             std::size_t Count = dynamic_extent>
    RE_STD_CONSTEXPR
    span<element_type, subspan_extent<Offset, Count>::value>
    subspan() const
    {
        return span<element_type, subspan_extent<Offset, Count>::value>(
            data() + Offset,
            ( (Count != dynamic_extent)
              ? Count
              : (size() - Offset) ));
    }

    /**
     * @brief Gives so many elements from one on, or all from there on.
     *
     * @param[in] _offset  the number of the first.
     * @param[in] _count   how many, or dynamic_extent.
     * @pre   _offset is not greater than size(), nor is _count than what is
     *        left.
     * @return a span of them.
     */
    RE_STD_CONSTEXPR
    span<element_type, dynamic_extent>
    subspan(
        size_type _offset,
        size_type _count = dynamic_extent
    ) const
    {
        return span<element_type, dynamic_extent>(
            data() + _offset,
            ( (_count != dynamic_extent)
              ? _count
              : (size() - _offset) ));
    }

private:
    internal::span_storage<Type, Extent> m_store;
};

#if !RE_STD_LANG_IS_CPP17_OR_HIGHER

// extent
//   constant: its definition, which C++17 has where it is declared.
template<typename    Type,
         std::size_t Extent>
RE_STD_CONSTEXPR typename span<Type, Extent>::size_type
span<Type, Extent>::extent;

#endif


//==============================================================================
// 3.  DEDUCTION GUIDES
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

namespace internal
{

    // known_count
    //   trait: the extent that the type of a count says; it does not, unless it
    // stands for a constant.
    template<typename Count,
             typename = void>
    struct known_count
        : integral_constant<std::size_t, dynamic_extent>
    {};

    // known_count<Count, enable_if_t<...>>
    //   trait: one that does, as integral_constant.
    template<typename Count>
    struct known_count<
        Count,
        enable_if_t<
            ( (is_integral<remove_cvref_t<decltype(Count::value)> >::value)  &&
              (!is_same<bool,
                        remove_cvref_t<decltype(Count::value)> >::value)     &&
              (is_convertible<Count, decltype(Count::value)>::value)         &&
              (bool_constant<(Count() == Count::value)>::value) )> >
        : integral_constant<std::size_t,
                            static_cast<std::size_t>(Count::value)>
    {};

}  // internal

/**
 * @brief Deduces a span of what an iterator gives.
 */
template<typename Iter,
         typename End,
         enable_if_t<internal::is_contiguous_iterator<Iter>::value, int> = 0>
span(
    Iter,
    End
) -> span<remove_reference_t<iter_reference_t<Iter> >,
          internal::known_count<End>::value>;

/**
 * @brief Deduces a span of an array, of as many elements.
 */
template<typename    Type,
         std::size_t Size>
span(
    Type (&)[Size]
) -> span<Type, Size>;

/**
 * @brief Deduces a span of a re_std::array, of as many elements.
 */
template<typename    Type,
         std::size_t Size>
span(
    array<Type, Size>&
) -> span<Type, Size>;

/**
 * @brief Deduces a span of a const re_std::array, of as many elements.
 */
template<typename    Type,
         std::size_t Size>
span(
    const array<Type, Size>&
) -> span<const Type, Size>;

/**
 * @brief Deduces a span of a range's elements.
 */
template<typename Range,
         enable_if_t<internal::is_side_by_side<Range>::value, int> = 0>
span(
    Range&&
) -> span<remove_reference_t<ranges::range_reference_t<Range> > >;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SPAN_HPP

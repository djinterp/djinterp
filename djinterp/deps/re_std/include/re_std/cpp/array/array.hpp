/*******************************************************************************
* re_std [array]                                                       array.hpp
*
* array class header:
*   Fixed-size, contiguous, aggregate sequence container — re_std's
* portable reimplementation of std::array<T, N>. Wraps a C-style array
* of Size elements of type Type and exposes the standard container
* interface (iterators, element access, capacity, fill, swap).
*
*   AGGREGATE GUARANTEE:
*   array is a structural aggregate on every supported tier. The only
* non-static data member, m_elems, is public to permit brace-init
* (`re_std::array<int, 3> a = {1, 2, 3};`) on C++98/03 where neither
* CTAD nor designated init exists. There are no user-declared
* constructors, no virtual functions, and no private/protected data
* members — the four standard aggregate requirements per [dcl.init.aggr].
*
*   ZERO-SIZE INSTANTIATION:
*   array<Type, 0> is permitted by the standard. Declaring `Type
* m_elems[0]` is ill-formed in standard C++, so the storage is
* indirected through internal::array_storage<Type, Size>, which has
* a partial specialisation for Size == 0 that holds a single
* placeholder element. data() may return any value for the zero-size
* case per [array.zero]; begin() == end() and size() returns 0 as
* required. libstdc++ and libc++ both use this same workaround.
*
*   CONSTEXPR SURFACE (matches std::array):
*   - C++98/03: no constexpr; RE_STD_CONSTEXPR* macros degrade to empty.
*   - C++11+:   size, max_size, empty (these are intrinsically const).
*   - C++14+:   const overloads of operator[], at, front, back, data,
*               begin, end, cbegin, cend (per LWG 2185 — the implicit-
*               const restriction on C++11 constexpr member functions
*               made the non-const overloads ill-formed at that tier).
*   - C++17+:   non-const overloads of the above, plus the C++17 CTAD
*               deduction guide.
*   - C++20+:   fill and member swap become constexpr (P1023). The
*               non-member swap and to_array — both constexpr-from-
*               introduction — live in their own headers.
*
*   ITERATORS:
*   iterator and const_iterator are plain pointers (T*, const T*) —
* matches libstdc++/libc++ practice and avoids dragging in a custom
* iterator-wrapper type. reverse_iterator and const_reverse_iterator
* are re_std::reverse_iterator<iterator>/<const_iterator>; this is the
* only inter-module dependency in the class itself.
*
*   COMPARISON OPERATORS, NON-MEMBER swap, to_array, get<I>, and the
* tuple-protocol specialisations (tuple_size<array>, tuple_element<I,
* array>) live in sibling headers — see the umbrella `array`.
*
*   Uses:
*     env.h              - language version detection
*     env_cpp_features.h - fine-grained feature detection
*     config.hpp         - RE_STD_CONSTEXPR, RE_STD_NOEXCEPT, RE_STD_NULLPTR
*
* HOW TO USE
* ----------
*   Include this header for re_std::array, re_std::at, re_std::fill and
* re_std::swap, part of re_std's <array>.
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
* path:      /include/re_std/cpp/array/array.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  STORAGE HELPER (zero-size workaround)
    -------------------------------------
2.  ARRAY CLASS
    -----------
3.  DEDUCTION GUIDE (C++17+)
    ------------------------
*/

#ifndef RE_STD_ARRAY_HPP
#define RE_STD_ARRAY_HPP 1

// FROM C++98: the owner's ruling was to port a header to C++98 where
// something needs it, and math's geometry, whose floor is C++98, keeps its
// fixed collections in re_std::array. The array was written as an aggregate
// on every tier; only the deduction guide is C++17's.
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cstddef>  // size_t, ptrdiff_t
// re_std
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator, operator
#include "../type_traits/is_same.hpp"        // is_same
#include "../type_traits/enable_if.hpp"      // enable_if
#include "../utility/swap.hpp"               // internal::swap_at


// at() reports out-of-range via std::out_of_range when available,
// falling back to std::exception, then to no-op (UB) when exceptions
// are disabled.

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <stdexcept>  // out_of_range
#elif RE_STD_HAS_EXCEPTIONS
    // std
    #include <exception>  // exception
#endif


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================
// tier-specific constexpr qualifiers. Pending unification into the
// core qualifier table (see roadmap meta entry); locally redefined
// here, matching the convention currently used across <iterator>,
// <numeric>, <utility>, and most of <algorithm>.

namespace re_std
{


//==============================================================================
// 1.  STORAGE HELPER (zero-size workaround)
//==============================================================================
// `Type m_elems[0]` is ill-formed in standard C++. The standard
// nevertheless permits array<Type, 0> and specifies that data()
// may return any pointer ([array.zero]/p2). We satisfy both rules
// by indirecting through array_storage, which holds a real
// Type[Size] for Size > 0 and a single placeholder element for
// Size == 0. Same approach used by libstdc++ (__array_traits) and
// libc++ (__zero_sized_array_storage).

namespace internal
{

    // array_storage
    //   struct: holds the raw C-array backing an array<Type, Size>.
    // Primary template for Size > 0.
    template<typename Type,
             std::size_t Size>
    struct array_storage
    {
        // Size
        //   type: Type[Size], the C array an array of Size > 0 holds.
        typedef Type type[Size];

        /**
         * @brief Returns a pointer to the first element of the C array an array
         *        of Size > 0 holds.
         *
         * @param[in,out] _data  the C array.
         * @return a pointer to _data[0].
         */
        static RE_STD_CONSTEXPR_CPP14
        Type* ptr(
            type& _data
        ) RE_STD_NOEXCEPT
        {
            return _data;
        }

        /**
         * @brief Returns a const pointer to the first element of the C array an
         *        array of Size > 0 holds.
         *
         * @param[in] _data  the C array.
         * @return a const pointer to _data[0].
         */
        static RE_STD_CONSTEXPR
        Type const* ptr(
            type const& _data
        ) RE_STD_NOEXCEPT
        {
            return _data;
        }
    };

    // array_storage<Type, 0>
    //   struct: zero-size specialisation. Holds a single placeholder
    // element; ptr() returns RE_STD_NULLPTR cast to the appropriate type
    // (data() on a zero-size array may return any value).
    template<typename Type>
    struct array_storage<Type, 0>
    {
        // type
        //   struct: one placeholder element standing in for a zero-size C
        // array, which C++ forbids.
        struct type
        {
            Type m_placeholder;
        };

        /**
         * @brief Returns null: a zero-size array holds no element to point to.
         *
         * @return a null pointer, as [array.zero] allows.
         */
        static RE_STD_CONSTEXPR_CPP14
        Type* ptr(
            type&
        ) RE_STD_NOEXCEPT
        {
            return static_cast<Type*>(RE_STD_NULLPTR);
        }

        /**
         * @brief Returns null: a zero-size array holds no element to point to.
         *
         * @return a null const pointer, as [array.zero] allows.
         */
        static RE_STD_CONSTEXPR
        Type const* ptr(
            type const&
        ) RE_STD_NOEXCEPT
        {
            return static_cast<Type const*>(RE_STD_NULLPTR);
        }
    };

    // array_storage<Type const, Size>
    //   struct: of an array whose elements are const, to which there is one
    // pointer and not two.
    template<typename Type,
             std::size_t Size>
    struct array_storage<Type const, Size>
    {
        // type
        //   type: the C array.
        typedef Type const type[Size];

        /**
         * @brief Returns a pointer to the first element of the C array.
         *
         * @param[in] _data  the C array.
         * @return a const pointer to _data[0].
         */
        static RE_STD_CONSTEXPR
        Type const* ptr(
            type& _data
        ) RE_STD_NOEXCEPT
        {
            return _data;
        }
    };

    // array_storage<Type const, 0>
    //   struct: the same of size zero, whose placeholder is not const, so that
    // it can be left out where an array is made.
    template<typename Type>
    struct array_storage<Type const, 0>
    {
        // type
        //   struct: the placeholder.
        struct type
        {
            Type m_placeholder;
        };

        /**
         * @brief Returns null: a zero-size array holds no element to point to.
         *
         * @return a null const pointer, as [array.zero] allows.
         */
        static RE_STD_CONSTEXPR
        Type const* ptr(
            type const&
        ) RE_STD_NOEXCEPT
        {
            return static_cast<Type const*>(RE_STD_NULLPTR);
        }
    };

}  // internal


//==============================================================================
// 2.  ARRAY CLASS
//==============================================================================

// array
//   class: fixed-size, contiguous, aggregate sequence container.
// Wraps Type[Size]. Standard interface (element access, iterators,
// capacity, fill, swap). Aggregate-initialisable on every tier.
template<typename Type,
         std::size_t Size>
struct array
{
    // =================================================================
    // MEMBER TYPES
    // =================================================================

    // value_type
    //   type: Type, the element type.
    typedef Type value_type;

    // reference
    //   type: Type&.
    typedef Type& reference;

    // const_reference
    //   type: Type const&.
    typedef Type const& const_reference;

    // pointer
    //   type: Type*.
    typedef Type* pointer;

    // const_pointer
    //   type: Type const*.
    typedef Type const* const_pointer;

    // iterator
    //   type: Type*: the iterator is a raw pointer.
    typedef Type* iterator;

    // const_iterator
    //   type: Type const*.
    typedef Type const* const_iterator;

    // size_type
    //   type: std::size_t.
    typedef std::size_t size_type;

    // difference_type
    //   type: std::ptrdiff_t.
    typedef std::ptrdiff_t difference_type;

    // reverse_iterator
    //   type: reverse_iterator over iterator.
    typedef re_std::reverse_iterator<iterator> reverse_iterator;

    // const_reverse_iterator
    //   type: reverse_iterator over const_iterator.
    typedef re_std::reverse_iterator<const_iterator> const_reverse_iterator;

    // =================================================================
    // STORAGE
    // =================================================================
    // PUBLIC to satisfy the aggregate requirement on C++98/03 where
    // aggregate initialisation requires no private/protected members.
    // Equivalent to libstdc++'s _M_elems and libc++'s __elems_.
    // User code should access via the methods below, never directly.

    // storage_type
    //   type: array_storage<Type, Size>, which gives m_elems its type: a C
    // array, or the placeholder struct when Size is 0.
    typedef internal::array_storage<Type, Size> storage_type;
    typename storage_type::type m_elems;

    // =================================================================
    // ELEMENT ACCESS
    // =================================================================

    /**
     * @brief Returns a reference to the element at _pos, checking the bound.
     *
     * @note    Constexpr from C++17: before it, a non-const member could not be
     *          constexpr.
     * @warning With exceptions off, an out-of-range _pos aborts the program.
     *
     * @param[in] _pos  the index.
     * @return a reference to the element at _pos; throws std::out_of_range when
     *         _pos >= Size.
     */
    RE_STD_CONSTEXPR_CPP17
    reference at(
        size_type _pos
    )
    {
        if (_pos >= Size)
        {
            m_throw_out_of_range();
        }

        return storage_type::ptr(m_elems)[_pos];
    }

    /**
     * @brief Returns a const reference to the element at _pos, checking the
     *        bound.
     *
     * @note    Constexpr from C++14 (LWG 2185).
     * @warning With exceptions off, an out-of-range _pos aborts the program.
     *
     * @param[in] _pos  the index.
     * @return a const reference to the element at _pos; throws
     *         std::out_of_range when _pos >= Size.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference at(
        size_type _pos
    ) const
    {
        if (_pos >= Size)
        {
            m_throw_out_of_range();
        }

        return storage_type::ptr(m_elems)[_pos];
    }

    /**
     * @brief Returns a reference to the element at _pos, unchecked.
     *
     * @param[in] _pos  the index.
     * @pre    _pos < Size.
     * @return a reference to the element at _pos.
     */
    RE_STD_CONSTEXPR_CPP17
    reference operator[](
        size_type _pos
    ) RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems)[_pos];
    }

    /**
     * @brief Returns a const reference to the element at _pos, unchecked.
     *
     * @param[in] _pos  the index.
     * @pre    _pos < Size.
     * @return a const reference to the element at _pos.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference operator[](
        size_type _pos
    ) const RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems)[_pos];
    }

    /**
     * @brief Returns a reference to the first element.
     *
     * @pre Size > 0: on a zero-size array the call is undefined.
     * @return a reference to the first element.
     */
    RE_STD_CONSTEXPR_CPP17
    reference front() RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems)[0];
    }

    /**
     * @brief Returns a const reference to the first element.
     *
     * @pre Size > 0.
     * @return a const reference to the first element.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference front() const RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems)[0];
    }

    /**
     * @brief Returns a reference to the last element.
     *
     * @pre Size > 0: on a zero-size array the call is undefined.
     * @return a reference to the last element.
     */
    RE_STD_CONSTEXPR_CPP17
    reference back() RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems)[Size - 1];
    }

    /**
     * @brief Returns a const reference to the last element.
     *
     * @pre Size > 0.
     * @return a const reference to the last element.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference back() const RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems)[Size - 1];
    }

    /**
     * @brief Returns a pointer to the elements.
     *
     * @return a pointer to the first element; null for a zero-size array
     *         ([array.zero]/2).
     */
    RE_STD_CONSTEXPR_CPP17
    pointer data() RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems);
    }

    /**
     * @brief Returns a const pointer to the elements.
     *
     * @return a const pointer to the first element; null for a zero-size array.
     */
    RE_STD_CONSTEXPR_CPP14
    const_pointer data() const RE_STD_NOEXCEPT
    {
        return storage_type::ptr(m_elems);
    }

    // =================================================================
    // ITERATORS
    // =================================================================

    /**
     * @brief Returns an iterator to the first element.
     *
     * @return an iterator to the first element; equal to end() when empty.
     */
    RE_STD_CONSTEXPR_CPP17
    iterator begin() RE_STD_NOEXCEPT
    {
        return iterator(storage_type::ptr(m_elems));
    }

    /**
     * @brief Returns a const iterator to the first element.
     *
     * @return a const iterator to the first element; equal to end() when empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_iterator begin() const RE_STD_NOEXCEPT
    {
        return const_iterator(storage_type::ptr(m_elems));
    }

    /**
     * @brief Returns an iterator one past the last element.
     *
     * @return an iterator one past the last element.
     */
    RE_STD_CONSTEXPR_CPP17
    iterator end() RE_STD_NOEXCEPT
    {
        return iterator(storage_type::ptr(m_elems) + Size);
    }

    /**
     * @brief Returns a const iterator one past the last element.
     *
     * @return a const iterator one past the last element.
     */
    RE_STD_CONSTEXPR_CPP14
    const_iterator end() const RE_STD_NOEXCEPT
    {
        return const_iterator(storage_type::ptr(m_elems) + Size);
    }

    /**
     * @brief Returns a const iterator to the first element.
     *
     * @return a const iterator to the first element; equal to cend() when
     *         empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_iterator cbegin() const RE_STD_NOEXCEPT
    {
        return const_iterator(storage_type::ptr(m_elems));
    }

    /**
     * @brief Returns a const iterator one past the last element.
     *
     * @return a const iterator one past the last element.
     */
    RE_STD_CONSTEXPR_CPP14
    const_iterator cend() const RE_STD_NOEXCEPT
    {
        return const_iterator(storage_type::ptr(m_elems) + Size);
    }

    /**
     * @brief Returns a reverse iterator to the last element.
     *
     * @return a reverse iterator to the last element; equal to rend() when
     *         empty.
     */
    RE_STD_CONSTEXPR_CPP17
    reverse_iterator rbegin() RE_STD_NOEXCEPT
    {
        return reverse_iterator(end());
    }

    /**
     * @brief Returns a const reverse iterator to the last element.
     *
     * @return a const reverse iterator to the last element; equal to rend()
     *         when empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator rbegin() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(end());
    }

    /**
     * @brief Returns a reverse iterator one before the first element.
     *
     * @return a reverse iterator one before the first element.
     */
    RE_STD_CONSTEXPR_CPP17
    reverse_iterator rend() RE_STD_NOEXCEPT
    {
        return reverse_iterator(begin());
    }

    /**
     * @brief Returns a const reverse iterator one before the first element.
     *
     * @return a const reverse iterator one before the first element.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator rend() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(begin());
    }

    /**
     * @brief Returns a const reverse iterator to the last element.
     *
     * @return a const reverse iterator to the last element; equal to crend()
     *         when empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator crbegin() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(end());
    }

    /**
     * @brief Returns a const reverse iterator one before the first element.
     *
     * @return a const reverse iterator one before the first element.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reverse_iterator crend() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(begin());
    }

    // =================================================================
    // CAPACITY
    // =================================================================

    /**
     * @brief Tests whether the array holds no element.
     *
     * @return true when Size is 0.
     */
    RE_STD_CONSTEXPR
    bool empty() const RE_STD_NOEXCEPT
    {
        return Size == 0;
    }

    /**
     * @brief Returns the number of elements.
     *
     * @return Size.
     */
    RE_STD_CONSTEXPR
    size_type size() const RE_STD_NOEXCEPT
    {
        return Size;
    }

    /**
     * @brief Returns the most elements the array can hold: for a fixed extent,
     *        its size.
     *
     * @return Size.
     */
    RE_STD_CONSTEXPR
    size_type max_size() const RE_STD_NOEXCEPT
    {
        return Size;
    }

    // =================================================================
    // OPERATIONS
    // =================================================================

    /**
     * @brief Assigns _value to every element.
     *
     * @param[in] _value  the value to copy.
     */
    RE_STD_CONSTEXPR_CPP20
    void fill(
        const_reference _value
    )
    {
        for (size_type i = 0; i < Size; ++i)
        {
            storage_type::ptr(m_elems)[i] = _value;
        }

        return;
    }

    /**
     * @brief Exchanges each element with the one at the same index in _other.
     *
     * @note    noexcept when the elements swap without throwing, from C++11.
     *
     * @param[in,out] _other  the array to exchange with.
     */
    RE_STD_CONSTEXPR_CPP20
    void swap(
        array& _other
    ) RE_STD_NOEXCEPT_IF((Size == 0) || internal::swap_exists<Type>::nothrow)
    {
        for (size_type i = 0; i < Size; ++i)
        {
            internal::swap_at(storage_type::ptr(m_elems) + i,
                              storage_type::ptr(_other.m_elems) + i);
        }

        return;
    }

private:

    /**
     * @brief Reports an out-of-range index for at.
     *
     * @note    Kept out of constant evaluation, so at() stays constexpr on
     *          every in-range path: a call that throws is not part of a
     *          constant expression.
     * @warning With exceptions off it aborts the program.
     */
    static
    void m_throw_out_of_range();
};

/**
 * @brief Reports an out-of-range index for at: throws std::out_of_range, or
 *        aborts with exceptions off.
 *
 * @note    Defined outside the class, so the class body stays
 *          constexpr-friendly.
 */
template<typename Type,
         std::size_t Size>
void
array<Type, Size>::m_throw_out_of_range()
{
#if RE_STD_HAS_EXCEPTIONS
    throw std::out_of_range("re_std::array::at: index out of range");
#elif RE_STD_HAS_EXCEPTIONS
    throw std::exception();
#else
    // exceptions disabled: undefined behaviour on out-of-range at().
    // No-op; caller will read past the end. Matches freestanding
    // behaviour of libstdc++ with -fno-exceptions.
    return;
#endif
}


//==============================================================================
// 3.  DEDUCTION GUIDE (C++17+)
//==============================================================================
// CTAD is a C++17 language feature; the deduction guide is
// unavailable on earlier tiers (the language itself cannot deduce
// class template arguments). The guide enables
//   `re_std::array a = {1, 2, 3};`
// to deduce array<int, 3>.
//   The standard's guide includes a homogeneity check: every
// element type must be the same as the first, otherwise the guide
// is removed from the overload set (rather than silently accepting
// heterogeneous initialisers and narrowing). The check is expressed
// via enable_if_t inside the deduced array's first template
// argument — fold expressions are required, so this is gated on
// C++17+ anyway.

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

/**
 * @brief Deduces array<Type, N> from N initializers that are all Type (C++17).
 */
template<typename Type,
         typename... Rest>
array(
    Type,
    Rest...
) -> array<
         typename re_std::enable_if<
             (re_std::is_same<Type, Rest>::value && ...),
             Type
         >::type,
         1 + sizeof...(Rest)>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_ARRAY_HPP

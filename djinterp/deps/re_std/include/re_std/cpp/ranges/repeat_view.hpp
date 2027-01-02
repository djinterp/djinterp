/*******************************************************************************
* re_std [ranges]                                                repeat_view.hpp
*
* repeat_view header:
*   Provides the C++23 repeat adaptor. repeat_view<T, Bound> yields
* the same value Bound times (bounded form, with a count) or
* forever (unbounded form, with Bound = unreachable_sentinel_t).
* The stored value is shared across all dereferences.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + nested iterator + sentinel.
*   - Two forms: repeat_view<T, ptrdiff_t> (bounded) and
*     repeat_view<T, unreachable_sentinel_t> (unbounded).
*   - T is stored inside internal::movable_box<T>. The
*     view's default ctor is well-formed for ANY T — non-default-
*     constructible T leaves the box empty (dereferencing iterators
*     on such a view is UB until the value ctor populates the box).
*     The C++23 spec achieves the same with its exposition-only
*     movable-box; re_std's is internal::movable_box.
*   - Specialises enable_borrowed_range to true on both forms —
*     the iterators carry their position by value (and a pointer to
*     the shared T inside the view); they remain valid past the
*     view's destruction so long as T's storage outlives the
*     dereferences (the iterator stores a pointer to the view's
*     internal T, so this only holds when the view itself is still
*     alive at deref time; users should not extract iterators past
*     view lifetime).
*
*   COLOCATED:
*   re_std::views::repeat(value, n) — bounded.
*   re_std::views::repeat(value)    — unbounded.
*
* HOW TO USE
* ----------
*   Include this header for re_std::repeat_view and re_std::views::repeat, part
* of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/repeat_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REPEAT_VIEW (PRIMARY TEMPLATE — BOUNDED FORM)
    ---------------------------------------------
    1.  Nested iterator
2.  REPEAT_VIEW<T, UNREACHABLE_SENTINEL_T>  (UNBOUNDED SPECIALISATION)
    ------------------------------------------------------------------
3.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
4.  VIEWS::REPEAT
    -------------
*/

#ifndef RE_STD_RANGES_REPEAT_VIEW_HPP
#define RE_STD_RANGES_REPEAT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // ptrdiff_t

#include "../type_traits/type_traits.hpp"   // decay
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./view_interface.hpp"             // view_interface
#include "./unreachable_sentinel_t.hpp"     // unreachable_sentinel_t
#include "./enable_borrowed_range.hpp"      // enable_borrowed_range
#include "./movable_box.hpp"                // movable_box
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  REPEAT_VIEW (PRIMARY TEMPLATE — BOUNDED FORM)
//==============================================================================

// repeat_view<T, Bound>
//   class: the bounded form. Bound defaults to std::ptrdiff_t.
template<typename T,
         typename Bound = std::ptrdiff_t>
class repeat_view : public view_interface<repeat_view<T, Bound> >
{
public:
    // value_type
    //   type: the type of the view's elements.
    typedef T value_type;

    // bound_type
    //   type: the type of the bound.
    typedef Bound bound_type;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: the repeat_view's iterator.
    class iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef random_access_iterator_tag iterator_category;

        // value_type
        //   type: the type of an element.
        typedef T value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef Bound difference_type;

        // pointer
        //   type: what operator-> gives.
        typedef T const* pointer;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef T const& reference;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_value(RE_STD_NULLPTR),
              m_pos(0)
        {}

        /**
         * @brief Constructs an iterator at index _p, reading the value at _v.
         *
         * @param[in] _v  the view's value; the view must outlive the iterator.
         * @param[in] _p  the index, from 0.
         */
        RE_STD_CONSTEXPR
        iterator(
            T const* _v,
            Bound    _p
        )
            : m_value(_v),
              m_pos(_p)
        {}

        /**
         * @brief Returns the repeated value.
         *
         * @return a const reference to it.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return *m_value;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator++()
        {
            ++m_pos;

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator operator++(
            int
        )
        {
            iterator tmp = *this;
            ++m_pos;

            return tmp;
        }

        /**
         * @brief Moves the iterator back to the previous element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator--()
        {
            --m_pos;

            return *this;
        }

        /**
         * @brief Moves the iterator back to the previous element.
         *
         * @return the iterator as it was before the decrement.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator operator--(
            int
        )
        {
            iterator tmp = *this;
            --m_pos;

            return tmp;
        }

        /**
         * @brief Advances the iterator by _n elements.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator+=(
            difference_type _n
        )
        {
            m_pos += _n;

            return *this;
        }

        /**
         * @brief Moves the iterator back by _n elements.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator-=(
            difference_type _n
        )
        {
            m_pos -= _n;

            return *this;
        }

        /**
         * @brief Returns an iterator _n elements past this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator+(
            difference_type _n
        ) const
        {
            return iterator(m_value,
                            m_pos + _n);
        }

        /**
         * @brief Returns an iterator _n elements past _it.
         *
         * @param[in] _n  the number of elements to move.
         * @param[in] _it  the iterator to start from.
         * @return the moved iterator.
         */
        friend RE_STD_CONSTEXPR
        iterator operator+(
            difference_type _n,
            iterator        _it
        )
        {
            return _it + _n;
        }

        /**
         * @brief Returns an iterator _n elements before this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator-(
            difference_type _n
        ) const
        {
            return iterator(m_value,
                            m_pos - _n);
        }

        /**
         * @brief Measures the distance between two positions.
         *
         * @param[in] _rhs  the position to measure from.
         * @return the number of elements from _rhs to this.
         */
        RE_STD_CONSTEXPR
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return m_pos - _rhs.m_pos;
        }

        /**
         * @brief Returns the repeated value, whatever the offset.
         *
         * @return a const reference to it.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type
        ) const
        {
            return *m_value;
        }

        /**
         * @brief Compares two iterators for equality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when both refer to the same position.
         */
        RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _rhs
        ) const
        {
            return m_pos == _rhs.m_pos;
        }

        /**
         * @brief Compares two iterators for inequality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when they refer to different positions.
         */
        RE_STD_CONSTEXPR
        bool operator!=(
            iterator const& _rhs
        ) const
        {
            return m_pos != _rhs.m_pos;
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is before _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator<(
            iterator const& _rhs
        ) const
        {
            return m_pos < _rhs.m_pos;
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is not after _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator<=(
            iterator const& _rhs
        ) const
        {
            return m_pos <= _rhs.m_pos;
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is after _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator>(
            iterator const& _rhs
        ) const
        {
            return m_pos > _rhs.m_pos;
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is not before _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator>=(
            iterator const& _rhs
        ) const
        {
            return m_pos >= _rhs.m_pos;
        }

    private:
        T const* m_value;
        Bound    m_pos;
    };

    /**
     * @brief Constructs the view of no copies of a value-initialized T.
     */
    RE_STD_CONSTEXPR
    repeat_view()
        : m_value(),
          m_bound(0)
    {}

    /**
     * @brief Constructs the view of _bound copies of _value.
     *
     * @param[in] _value  the value to repeat.
     * @param[in] _bound  the number of copies; not negative.
     */
    RE_STD_CONSTEXPR
    repeat_view(
        T     _value,
        Bound _bound
    )
        : m_value(static_cast<T&&>(_value)),
          m_bound(_bound)
    {}

    /**
     * @brief Returns an iterator at index 0.
     *
     * @return the first position.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(&(*m_value),
                        Bound(0));
    }

    /**
     * @brief Returns an iterator at the bound.
     *
     * @return the end position.
     */
    RE_STD_CONSTEXPR
    iterator end() const
    {
        return iterator(&(*m_value),
                        m_bound);
    }

    /**
     * @brief Returns the bound.
     *
     * @return the number of copies.
     */
    RE_STD_CONSTEXPR
    Bound size() const RE_STD_NOEXCEPT
    {
        return m_bound;
    }

private:
    internal::movable_box<T> m_value;
    Bound                    m_bound;
};


//==============================================================================
// 2.  REPEAT_VIEW<T, UNREACHABLE_SENTINEL_T>  (UNBOUNDED SPECIALISATION)
//==============================================================================

// repeat_view<T, unreachable_sentinel_t>
//   class: the endless form: no bound, its end the unreachable sentinel.
template<typename T>
class repeat_view<T, unreachable_sentinel_t>
    : public view_interface<repeat_view<T, unreachable_sentinel_t> >
{
public:
    // value_type
    //   type: the type of the view's elements.
    typedef T value_type;

    // iterator
    //   class: identical surface to the bounded form's iterator,
    // but with a std::ptrdiff_t position (since no bound limits the
    // value's range).
    class iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef random_access_iterator_tag iterator_category;

        // value_type
        //   type: the type of an element.
        typedef T value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef std::ptrdiff_t difference_type;

        // pointer
        //   type: what operator-> gives.
        typedef T const* pointer;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef T const& reference;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_value(RE_STD_NULLPTR),
              m_pos(0)
        {}

        /**
         * @brief Constructs an iterator at index _p, reading the value at _v.
         *
         * @param[in] _v  the view's value; the view must outlive the iterator.
         * @param[in] _p  the index, from 0.
         */
        RE_STD_CONSTEXPR
        iterator(
            T const*       _v,
            std::ptrdiff_t _p
        )
            : m_value(_v),
              m_pos(_p)
        {}

        /**
         * @brief Returns the repeated value.
         *
         * @return a const reference to it.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return *m_value;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 inline
        iterator& operator++()
        {
            ++m_pos;

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        RE_STD_CONSTEXPR_CPP14 inline
        iterator operator++(
            int
        )
        {
            iterator tmp = *this;
            ++m_pos;

            return tmp;
        }

        /**
         * @brief Moves the iterator back to the previous element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 inline
        iterator& operator--()
        {
            --m_pos;

            return *this;
        }

        /**
         * @brief Advances the iterator by _n elements.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 inline
        iterator& operator+=(
            difference_type _n
        )
        {
            m_pos += _n;

            return *this;
        }

        /**
         * @brief Moves the iterator back by _n elements.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 inline
        iterator& operator-=(
            difference_type _n
        )
        {
            m_pos -= _n;

            return *this;
        }

        /**
         * @brief Returns an iterator _n elements past this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator+(
            difference_type _n
        ) const
        {
            return iterator(m_value,
                            m_pos + _n);
        }

        /**
         * @brief Returns an iterator _n elements before this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator-(
            difference_type _n
        ) const
        {
            return iterator(m_value,
                            m_pos - _n);
        }

        /**
         * @brief Measures the distance between two positions.
         *
         * @param[in] _rhs  the position to measure from.
         * @return the number of elements from _rhs to this.
         */
        RE_STD_CONSTEXPR
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return m_pos - _rhs.m_pos;
        }

        /**
         * @brief Returns the repeated value, whatever the offset.
         *
         * @return a const reference to it.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type
        ) const
        {
            return *m_value;
        }

        /**
         * @brief Compares two iterators for equality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when both refer to the same position.
         */
        RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _rhs
        ) const
        {
            return m_pos == _rhs.m_pos;
        }

        /**
         * @brief Compares two iterators for inequality.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when they refer to different positions.
         */
        RE_STD_CONSTEXPR
        bool operator!=(
            iterator const& _rhs
        ) const
        {
            return m_pos != _rhs.m_pos;
        }

    private:
        T const*       m_value;
        std::ptrdiff_t m_pos;
    };

    /**
     * @brief Constructs the endless view of a value-initialized T.
     */
    RE_STD_CONSTEXPR
    repeat_view()
        : m_value()
    {}

    /**
     * @brief Constructs the endless view of _value, repeated.
     *
     * @param[in] _value  the value to repeat.
     */
    RE_STD_CONSTEXPR explicit
    repeat_view(
        T _value
    )
        : m_value(static_cast<T&&>(_value))
    {}

    /**
     * @brief Returns an iterator at index 0.
     *
     * @return the first position.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(&(*m_value),
                        0);
    }

    /**
     * @brief Returns the unreachable sentinel: the view does not end.
     *
     * @return unreachable_sentinel.
     */
    RE_STD_CONSTEXPR
    unreachable_sentinel_t end() const RE_STD_NOEXCEPT
    {
        return unreachable_sentinel_t();
    }

    // size and empty deliberately omitted — infinite.

private:
    internal::movable_box<T> m_value;
};


//==============================================================================
// 3.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// repeat_view is technically NOT borrowed in the std sense — the
// iterators hold a pointer to the view's stored T. We do NOT
// specialise enable_borrowed_range so the default (false) applies.
// Users who need iterators that survive the view must materialise.


//==============================================================================
// 4.  VIEWS::REPEAT
//==============================================================================

namespace views
{
    /**
     * @brief Repeats _value _bound times, as views::repeat does.
     *
     * @param[in] _value  the value, copied or moved into the view.
     * @param[in] _bound  the number of copies; not negative.
     * @return a repeat_view of _bound copies.
     */
    template<typename T>
    RE_STD_CONSTEXPR_INLINE
    repeat_view<typename decay<T>::type, std::ptrdiff_t>
    repeat(
        T&&            _value,
        std::ptrdiff_t _bound
    )
    {
        return repeat_view<typename decay<T>::type, std::ptrdiff_t>(
            static_cast<T&&>(_value),
            _bound
        );
    }

    /**
     * @brief Repeats _value endlessly, as views::repeat does.
     *
     * @param[in] _value  the value, copied or moved into the view.
     * @return an endless repeat_view.
     */
    template<typename T>
    RE_STD_CONSTEXPR_INLINE
    repeat_view<typename decay<T>::type, unreachable_sentinel_t>
    repeat(
        T&& _value
    )
    {
        return repeat_view<typename decay<T>::type, unreachable_sentinel_t>(
            static_cast<T&&>(_value)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_REPEAT_VIEW_HPP

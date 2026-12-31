/*******************************************************************************
* re_std [ranges]                                                  iota_view.hpp
*
* iota_view header:
*   Provides the C++20 arithmetic-sequence view. iota_view<W, W>
* generates the half-open interval [start, bound) by repeated
* operator++ on a stored W value. The most common use is iterating
* an integer range without an explicit container — re_std::views::
* iota(0, 10) yields the values 0..9 lazily.
*
*   PORTABILITY:
*   - Requires CRTP + view_interface + nested-iterator templates,
*     available C++11+.
*   - Specialises enable_borrowed_range<iota_view<W, B>> to true —
*     the iterators hold the current value by copy, not a reference
*     to the iota_view itself, so they remain valid past the view's
*     lifetime.
*
*   FORMS SHIPPED:
*   - Bounded:   iota_view<W, W>{start, bound} — half-open
*                interval [start, bound). common_range when W == W.
*   - Unbounded: iota_view<W, unreachable_sentinel_t>{start} —
*                infinite view starting at start. Pair with
*                take_view / take_while_view / similar to terminate.
*
*   COLOCATED:
*   re_std::views::iota(start, bound) — bounded form.
*   re_std::views::iota(start)        — unbounded form.
*
*   DIFFERENCE TYPE:
*   The nested iterator's difference_type is std::ptrdiff_t rather
* than the C++20 iota-diff-t machinery. For users iterating with a
* size_t W on a machine where ptrdiff_t is narrower than size_t the
* full-range difference may not be representable; that boundary case
* is documented in coverage_data.py and not enforced here.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iota_view and re_std::views::iota, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/iota_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IOTA_VIEW
    ---------
    1.  Nested iterator
2.  IOTA_VIEW<W, UNREACHABLE_SENTINEL_T>  (UNBOUNDED SPECIALISATION)
    ----------------------------------------------------------------
3.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
4.  VIEWS::IOTA (COLOCATED CPO-LIKE HELPER)
    ---------------------------------------
*/

#ifndef RE_STD_RANGES_IOTA_VIEW_HPP
#define RE_STD_RANGES_IOTA_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // ptrdiff_t

#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./view_interface.hpp"             // view_interface
#include "./enable_borrowed_range.hpp"      // enable_borrowed_range
#include "./unreachable_sentinel_t.hpp"     // unreachable_sentinel_t


namespace re_std
{


//==============================================================================
// 1.  IOTA_VIEW
//==============================================================================

// iota_view<W, Bound>
//   class: half-open interval [start, bound) over W. Only the
// common form (Bound == W) is supplied here.
template<typename W,
         typename Bound = W>
class iota_view : public view_interface<iota_view<W, Bound> >
{
public:
    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: counts W via operator++ / --. random-access by
    // default — the underlying W is assumed to support +, -, <
    // arithmetic.
    class iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef random_access_iterator_tag iterator_category;

        // value_type
        //   type: the type of an element.
        typedef W value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef std::ptrdiff_t difference_type;

        // pointer
        //   type: what operator-> gives.
        typedef W const* pointer;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef W reference;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_value()
        {}

        /**
         * @brief Constructs an iterator at the value _v.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        iterator(
            W _v
        )
            : m_value(_v)
        {}

        /**
         * @brief Returns the current value, by copy: the view's reference type
         *        is W itself.
         *
         * @return the value.
         */
        RE_STD_CONSTEXPR
        W operator*() const
        {
            return m_value;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator++()
        {
            ++m_value;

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
            ++m_value;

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
            --m_value;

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
            --m_value;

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
            m_value = static_cast<W>(m_value + static_cast<W>(_n));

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
            m_value = static_cast<W>(m_value - static_cast<W>(_n));

            return *this;
        }

        /**
         * @brief Returns an iterator _n elements past this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR_INLINE
        iterator operator+(
            difference_type _n
        ) const
        {
            return iterator(static_cast<W>(m_value + static_cast<W>(_n)));
        }

        /**
         * @brief Returns an iterator _n elements past _it.
         *
         * @param[in] _n  the number of elements to move.
         * @param[in] _it  the iterator to start from.
         * @return the moved iterator.
         */
        friend RE_STD_CONSTEXPR_INLINE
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
        RE_STD_CONSTEXPR_INLINE
        iterator operator-(
            difference_type _n
        ) const
        {
            return iterator(static_cast<W>(m_value - static_cast<W>(_n)));
        }

        /**
         * @brief Measures the distance between two positions.
         *
         * @param[in] _rhs  the position to measure from.
         * @return the number of elements from _rhs to this.
         */
        RE_STD_CONSTEXPR_INLINE
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return static_cast<difference_type>(m_value)
                 - static_cast<difference_type>(_rhs.m_value);
        }

        /**
         * @brief Returns the value _n steps from the current one.
         *
         * @param[in] _n  the offset.
         * @return the current value plus _n.
         */
        RE_STD_CONSTEXPR
        W operator[](
            difference_type _n
        ) const
        {
            return static_cast<W>(m_value + static_cast<W>(_n));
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
            return m_value == _rhs.m_value;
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
            return m_value != _rhs.m_value;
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
            return m_value < _rhs.m_value;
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
            return m_value <= _rhs.m_value;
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
            return m_value > _rhs.m_value;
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
            return m_value >= _rhs.m_value;
        }

    private:
        W m_value;
    };

    /**
     * @brief Constructs the empty view from a value-initialized W to itself.
     */
    RE_STD_CONSTEXPR
    iota_view()
        : m_start(),
          m_bound()
    {}

    /**
     * @brief Constructs the view of the values from _start up to, not
     *        including, _bound.
     *
     * @param[in] _start  the first value.
     * @param[in] _bound  the value past the last.
     */
    RE_STD_CONSTEXPR
    iota_view(
        W     _start,
        Bound _bound
    )
        : m_start(_start),
          m_bound(_bound)
    {}

    /**
     * @brief Returns an iterator at the first value.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(m_start);
    }

    /**
     * @brief Returns an iterator at the bound.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    iterator end() const
    {
        return iterator(static_cast<W>(m_bound));
    }

    /**
     * @brief Returns the bound minus the first value, as a std::size_t, where W
     *        can be subtracted.
     *
     * @return the number of values.
     */
    RE_STD_CONSTEXPR
    std::size_t size() const
    {
        return static_cast<std::size_t>(
            static_cast<W>(m_bound) - m_start
        );
    }

    /**
     * @brief Tests whether the first value is the bound. Hides view_interface's
     *        empty().
     *
     * @return true when the view has no values.
     */
    RE_STD_CONSTEXPR
    bool empty() const
    {
        return (m_start == static_cast<W>(m_bound));
    }

private:
    W      m_start;
    Bound m_bound;
};


//==============================================================================
// 2.  IOTA_VIEW<W, UNREACHABLE_SENTINEL_T>  (UNBOUNDED SPECIALISATION)
//==============================================================================

// iota_view<W, unreachable_sentinel_t>
//   class: unbounded arithmetic-sequence view. Counts from _start
// upward without an upper bound; end() returns
// unreachable_sentinel_t which never compares equal to the iterator.
// Iteration terminates only when the caller stops calling operator++.
// note: shares the iterator class structure of the primary template
// for consistency, defined inline here to keep file-per-symbol
// granularity (no shared internal helper file).
template<typename W>
class iota_view<W, unreachable_sentinel_t>
    : public view_interface<iota_view<W, unreachable_sentinel_t> >
{
public:
    // iterator
    //   class: identical surface to the bounded form's iterator.
    class iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef random_access_iterator_tag iterator_category;

        // value_type
        //   type: the type of an element.
        typedef W value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef std::ptrdiff_t difference_type;

        // pointer
        //   type: what operator-> gives.
        typedef W const* pointer;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef W reference;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_value()
        {}

        /**
         * @brief Constructs an iterator at the value _v.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR explicit
        iterator(
            W _v
        )
            : m_value(_v)
        {}

        /**
         * @brief Returns the current value, by copy: the view's reference type
         *        is W itself.
         *
         * @return the value.
         */
        RE_STD_CONSTEXPR
        W operator*() const
        {
            return m_value;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator++()
        {
            ++m_value;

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
            ++m_value;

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
            --m_value;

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
            --m_value;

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
            m_value = static_cast<W>(m_value + static_cast<W>(_n));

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
            m_value = static_cast<W>(m_value - static_cast<W>(_n));

            return *this;
        }

        /**
         * @brief Returns an iterator _n elements past this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR_INLINE
        iterator operator+(
            difference_type _n
        ) const
        {
            return iterator(static_cast<W>(m_value + static_cast<W>(_n)));
        }

        /**
         * @brief Returns an iterator _n elements past _it.
         *
         * @param[in] _n  the number of elements to move.
         * @param[in] _it  the iterator to start from.
         * @return the moved iterator.
         */
        friend RE_STD_CONSTEXPR_INLINE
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
        RE_STD_CONSTEXPR_INLINE
        iterator operator-(
            difference_type _n
        ) const
        {
            return iterator(static_cast<W>(m_value - static_cast<W>(_n)));
        }

        /**
         * @brief Measures the distance between two positions.
         *
         * @param[in] _rhs  the position to measure from.
         * @return the number of elements from _rhs to this.
         */
        RE_STD_CONSTEXPR_INLINE
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return static_cast<difference_type>(m_value)
                 - static_cast<difference_type>(_rhs.m_value);
        }

        /**
         * @brief Returns the value _n steps from the current one.
         *
         * @param[in] _n  the offset.
         * @return the current value plus _n.
         */
        RE_STD_CONSTEXPR
        W operator[](
            difference_type _n
        ) const
        {
            return static_cast<W>(m_value + static_cast<W>(_n));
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
            return m_value == _rhs.m_value;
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
            return m_value != _rhs.m_value;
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
            return m_value < _rhs.m_value;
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
            return m_value <= _rhs.m_value;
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
            return m_value > _rhs.m_value;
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
            return m_value >= _rhs.m_value;
        }

    private:
        W m_value;
    };

    /**
     * @brief Constructs the endless view from a value-initialized W.
     */
    RE_STD_CONSTEXPR
    iota_view()
        : m_start()
    {}

    /**
     * @brief Constructs the endless view of the values from _start on.
     *
     * @param[in] _start  the first value.
     */
    RE_STD_CONSTEXPR explicit
    iota_view(
        W _start
    )
        : m_start(_start)
    {}

    /**
     * @brief Returns an iterator at the first value.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(m_start);
    }

    /**
     * @brief Returns the unreachable sentinel: the view does not end.
     *
     * @note Pair it with views::take, views::take_while or the like for a
     *       finite range.
     *
     * @return unreachable_sentinel.
     */
    RE_STD_CONSTEXPR
    unreachable_sentinel_t end() const RE_STD_NOEXCEPT
    {
        return unreachable_sentinel_t();
    }

    // size and empty are deliberately omitted — the view has no
    // finite size and is never empty (provided W is incrementable).

private:
    W m_start;
};


//==============================================================================
// 3.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<iota_view<W, B>>
//   trait: iota_view's iterators hold their position by value, so
// they remain valid past the iota_view's destruction.
template<typename W,
         typename Bound>
struct enable_borrowed_range<iota_view<W, Bound> >
    : true_type
{};


//==============================================================================
// 4.  VIEWS::IOTA (COLOCATED CPO-LIKE HELPER)
//==============================================================================

namespace views
{
    /**
     * @brief Returns the view of the values from _start up to, not including,
     *        _bound, as views::iota does.
     *
     * @param[in] _start  the first value.
     * @param[in] _bound  the value past the last.
     * @return an iota_view<W, W>.
     */
    template<typename W>
    RE_STD_CONSTEXPR_INLINE
    iota_view<W, W>
    iota(
        W _start,
        W _bound
    )
    {
        return iota_view<W, W>(_start,
                               _bound);
    }

    /**
     * @brief Returns the endless view of the values from _start on, as
     *        views::iota does.
     *
     * @note Pair it with views::take, views::take_while or the like for a
     *       finite range.
     *
     * @param[in] _start  the first value.
     * @return an endless iota_view.
     */
    template<typename W>
    RE_STD_CONSTEXPR_INLINE
    iota_view<W, unreachable_sentinel_t>
    iota(
        W _start
    )
    {
        return iota_view<W, unreachable_sentinel_t>(_start);
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_IOTA_VIEW_HPP

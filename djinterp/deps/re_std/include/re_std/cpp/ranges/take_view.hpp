/*******************************************************************************
* re_std [ranges]                                                  take_view.hpp
*
* take_view header:
*   Provides the C++20 prefix adaptor. take_view<V> presents the
* first N elements of an underlying view V, or all of V if it has
* fewer than N elements. Used as the slicing primitive for many
* range-based algorithms.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom internal sentinel.
*   - The C++20 standard formulates take_view's iterator as
*     iterator_t<V> when V is a sized random-access range, and
*     counted_iterator<iterator_t<V>> otherwise. re_std has not yet
*     shipped counted_iterator (deferred in <iterator> Phase 7c),
*     so we use an internal counter-style sentinel: begin() returns
*     iterator_t<V> as-is, end() returns a sentinel that compares
*     equal when either (a) the underlying iterator has reached the
*     underlying end, or (b) N elements have been visited.
*     The sentinel form is correct for every underlying category;
*     the C++20 spec's optimisation (use plain iterator_t<V> for
*     random-access) is not yet applied — every take_view::iterator
*     pays a 1-word count overhead.
*
*   COLOCATED:
*   re_std::views::take(r, n) — function template that constructs
* take_view over views::all(r).
*
* HOW TO USE
* ----------
*   Include this header for re_std::take_view and re_std::views::take, part of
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
* path:      /include/re_std/cpp/ranges/take_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TAKE_VIEW
    ---------
    1.  Nested iterator
    2.  Nested sentinel
2.  TAKE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    -----------------------------------------
3.  VIEWS::TAKE
    -----------
*/

#ifndef RE_STD_RANGES_TAKE_VIEW_HPP
#define RE_STD_RANGES_TAKE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"   // conditional, integral_constant
#include "./common_range.hpp"               // common_range
#include "./random_access_range.hpp"        // random_access_range
#include "./sized_range.hpp"                // sized_range
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./range_difference_t.hpp"         // range_difference_t
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  TAKE_VIEW
//==============================================================================

// take_view<View>
//   class: yields the first _n elements of View. If View has fewer
// than _n elements, yields all of them.
template<typename View>
class take_view : public view_interface<take_view<View> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // difference_type
    //   type: the signed distance between two of the view's iterators.
    typedef typename iterator_traits<
                          iterator_t<View>
                      >::difference_type           difference_type;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: pairs the underlying view's iterator with a remaining
    // count. Operator++ advances the underlying iterator and
    // decrements the count.
    class iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::iterator_category   iterator_category;

        // value_type
        //   type: the type of an element.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::value_type          value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type     difference_type;

        // pointer
        //   type: what operator-> gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::pointer             pointer;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::reference           reference;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_it(),
              m_remaining(0)
        {}

        /**
         * @brief Constructs an iterator at _it with _remaining elements still
         *        to take.
         *
         * @param[in] _it  the position in the underlying range.
         * @param[in] _remaining  the number of elements the view still takes
         *                        from _it.
         */
        RE_STD_CONSTEXPR
        iterator(
            iterator_t<View> _it,
            difference_type  _remaining
        )
            : m_it(_it),
              m_remaining(_remaining)
        {}

        /**
         * @brief Returns the underlying iterator, to unwrap after the take.
         *
         * @return a copy of the underlying iterator.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> base() const
        {
            return m_it;
        }

        /**
         * @brief Returns the number of elements still to take. A non-standard
         *        accessor, for the sentinel.
         *
         * @return the remaining count.
         */
        RE_STD_CONSTEXPR
        difference_type count() const RE_STD_NOEXCEPT
        {
            return m_remaining;
        }

        /**
         * @brief Returns the element the iterator refers to.
         *
         * @return the current element.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return *m_it;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator++()
        {
            ++m_it;
            --m_remaining;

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
            ++m_it;
            --m_remaining;

            return tmp;
        }

        /**
         * @brief Moves the iterator back to the previous element.
         *
         * @note This and what follows compile only where the underlying
         *       iterator has the operation.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
        iterator& operator--()
        {
            --m_it;
            ++m_remaining;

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
            --(*this);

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
            m_it        += _n;
            m_remaining -= _n;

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
            m_it        -= _n;
            m_remaining += _n;

            return *this;
        }

        /**
         * @brief Returns an iterator _n elements ahead.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator+(
            difference_type _n
        ) const
        {
            return iterator(m_it + _n,
                            m_remaining - _n);
        }

        /**
         * @brief Returns an iterator _n elements ahead.
         *
         * @param[in] _n  the number of elements to move.
         * @param[in] _it  the iterator to start from.
         * @return the moved iterator.
         */
        friend RE_STD_CONSTEXPR
        iterator operator+(
            difference_type _n,
            iterator const& _it
        )
        {
            return _it + _n;
        }

        /**
         * @brief Returns an iterator _n elements back.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR
        iterator operator-(
            difference_type _n
        ) const
        {
            return iterator(m_it - _n,
                            m_remaining + _n);
        }

        /**
         * @brief Measures the distance between two iterators, by their counts.
         *
         * @param[in] _rhs  the iterator to measure from.
         * @return the number of elements from _rhs to this one.
         */
        RE_STD_CONSTEXPR
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return _rhs.m_remaining - m_remaining;
        }

        /**
         * @brief Returns the element _n positions from the iterator.
         *
         * @param[in] _n  the offset.
         * @return the element there.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type _n
        ) const
        {
            return m_it[_n];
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
            return (m_it == _rhs.m_it);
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
            return (m_it != _rhs.m_it);
        }

        /**
         * @brief Tests whether the iterator is before _rhs.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is before _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator<(
            iterator const& _rhs
        ) const
        {
            return (_rhs.m_remaining < m_remaining);
        }

        /**
         * @brief Tests whether the iterator is not after _rhs.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is not after _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator<=(
            iterator const& _rhs
        ) const
        {
            return (_rhs.m_remaining <= m_remaining);
        }

        /**
         * @brief Tests whether the iterator is after _rhs.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is after _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator>(
            iterator const& _rhs
        ) const
        {
            return (_rhs.m_remaining > m_remaining);
        }

        /**
         * @brief Tests whether the iterator is not before _rhs.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is not before _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator>=(
            iterator const& _rhs
        ) const
        {
            return (_rhs.m_remaining >= m_remaining);
        }

    private:
        iterator_t<View> m_it;
        difference_type  m_remaining;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: holds the underlying view's end sentinel. Equality
    // with iterator triggers when EITHER the iterator has reached
    // the underlying end OR its remaining count has dropped to 0.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        RE_STD_CONSTEXPR
        sentinel()
            : m_end()
        {}

        /**
         * @brief Constructs a sentinel at the underlying range's end.
         *
         * @param[in] _e  the underlying view's sentinel.
         */
        RE_STD_CONSTEXPR explicit
        sentinel(
            sentinel_t<View> _e
        )
            : m_end(_e)
        {}

        /**
         * @brief Returns the underlying sentinel.
         *
         * @return a copy of the underlying sentinel.
         */
        RE_STD_CONSTEXPR
        sentinel_t<View> base() const
        {
            return m_end;
        }

        /**
         * @brief Tests whether the iterator is at the end: no element left to
         *        take, or the underlying end.
         *
         * @param[in] _it  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at the end of the view.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _it,
            sentinel const& _s
        )
        {
            return ( (_it.count() <= 0) ||
                     (_it.base() == _s.m_end) );
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _it  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is short of the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            iterator const& _it,
            sentinel const& _s
        )
        {
            return !(_it == _s);
        }

        /**
         * @brief Tests whether the iterator is at the end: no element left to
         *        take, or the underlying end.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end of the view.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            sentinel const& _s,
            iterator const& _it
        )
        {
            return (_it == _s);
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the iterator.
         * @return true when the iterator is short of the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            sentinel const& _s,
            iterator const& _it
        )
        {
            return !(_it == _s);
        }

    private:
        sentinel_t<View> m_end;
    };

    // is_common
    //   type: true_type where the end can be reached in one step, so that the
    // view can be walked back from its end.
    typedef integral_constant<bool,
                              ( random_access_range<View>::value &&
                                sized_range<View>::value )> is_common;

    // end_type
    //   type: what end() gives: an iterator where the end can be one, and a
    // sentinel elsewhere.
    typedef typename conditional<is_common::value,
                                 iterator,
                                 sentinel>::type end_type;

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    take_view()
        : m_base(),
          m_count(0)
    {}

    /**
     * @brief Constructs the view that keeps the first _n elements of _base.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _n  the number of elements to keep; not negative.
     */
    RE_STD_CONSTEXPR
    take_view(
        View            _base,
        difference_type _n
    )
        : m_base(static_cast<View&&>(_base)),
          m_count(_n)
    {}

    /**
     * @brief Returns the underlying view, as C++20 has it for composing
     *        adaptors.
     *
     * @return a copy of the underlying view.
     */
    RE_STD_CONSTEXPR
    View base() const
    {
        return m_base;
    }

    /**
     * @brief Returns an iterator at the underlying view's first element,
     *        holding the count.
     *
     * @return an iterator to the first element.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(re_std::begin(m_range()),
                        m_count);
    }

    /**
     * @brief Returns the end of the view: the count from the start, or the
     *        underlying end if that comes first.
     *
     * @return the position past the last element.
     */
    end_type end() const
    {
        return m_make_end(is_common());
    }

    /**
     * @brief Returns the count, or the underlying view's size if that is less.
     *
     * @note It exists only where the underlying view is sized.
     *
     * @return the number of elements.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR_CPP14
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        typedef decltype(re_std::size(m_range())) size_type;
        size_type s = re_std::size(m_range());
        size_type n = static_cast<size_type>(m_count);

        return (s < n) ? s : n;
    }

private:
    /**
     * @brief Returns the base as the range this view's iterators walk, which
     *        begin() needs on a const view as well.
     *
     * @return the base, not const.
     */
    RE_STD_CONSTEXPR
    View& m_range() const
    {
        return const_cast<View&>(m_base);
    }

    /**
     * @brief Returns the end as an iterator.
     *
     * @return an iterator past the last element.
     */
    iterator m_make_end(
        true_type
    ) const
    {
        const difference_type taken = static_cast<difference_type>(size());

        return iterator(re_std::begin(m_range()) + taken,
                        m_count - taken);
    }

    /**
     * @brief Returns the end as a sentinel.
     *
     * @return a sentinel past the last element.
     */
    RE_STD_CONSTEXPR
    sentinel m_make_end(
        false_type
    ) const
    {
        return sentinel(re_std::end(m_range()));
    }

    View            m_base;
    difference_type m_count;
};


//==============================================================================
// 2.  TAKE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// take_closure
//   class: the bound form of views::take. Holds a count and, when
// invoked, constructs a take_view from views::all of the argument
// plus the stored count. Constructs the take_view directly rather
// than calling back through views::take to avoid the forward-
// reference at template parse time.
template<typename N>
struct take_closure : range_adaptor_closure<take_closure<N> >
{
    /**
     * @brief Constructs the closure with a value-initialized count.
     */
    RE_STD_CONSTEXPR
    take_closure()
        : m_count()
    {}

    /**
     * @brief Constructs the closure holding _n.
     *
     * @param[in] _n  the number of elements to keep; not negative.
     */
    RE_STD_CONSTEXPR explicit
    take_closure(
        N _n
    )
        : m_count(_n)
    {}

    /**
     * @brief Keeps the first N elements of _r, N being the held count.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a take_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    take_view<typename internal::all_dispatch<R>::type> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename iterator_traits<
                              iterator_t<typename remove_reference<R>::type>
                          >::difference_type             diff_type;

        return take_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<diff_type>(m_count)
        );
    }

    N m_count;
};

}  // internal


//==============================================================================
// 3.  VIEWS::TAKE
//==============================================================================

namespace views
{
    /**
     * @brief Keeps the first _n elements of _r, as views::take does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _n  the number of elements to keep; not negative.
     * @return a take_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    take_view<typename internal::all_dispatch<R>::type>
    take(
        R&& _r,
        typename iterator_traits<
                     iterator_t<typename remove_reference<R>::type>
                 >::difference_type                                     _n
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return take_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            _n
        );
    }

    /**
     * @brief Binds _n for a pipe: r | views::take(_n) keeps the first _n
     *        elements of r.
     *
     * @param[in] _n  the number of elements to keep; not negative.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename N>
    RE_STD_CONSTEXPR_INLINE
    internal::take_closure<typename decay<N>::type>
    take(
        N&& _n
    )
    {
        return internal::take_closure<typename decay<N>::type>(
            static_cast<N&&>(_n)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_TAKE_VIEW_HPP

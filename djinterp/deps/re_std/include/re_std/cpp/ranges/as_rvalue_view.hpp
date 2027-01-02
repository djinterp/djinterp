/*******************************************************************************
* re_std [ranges]                                             as_rvalue_view.hpp
*
* as_rvalue_view header:
*   Provides the C++23 rvalue-projection adaptor. as_rvalue_view<V>
* presents an underlying view V with each element exposed as an
* rvalue reference, so that iterating over it moves out of the
* underlying storage rather than copying. Equivalent to applying
* std::move to *it on every dereference.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator + sentinel.
*   - Does not depend on the (not-yet-shipped) ranges::iter_move
*     CPO — the rvalue reference is computed directly via
*     static_cast on the underlying iterator's reference. For an
*     underlying reference of T& this yields T&&; for T&& it remains
*     T&&; for a prvalue T it remains T (no meaningful move).
*   - enable_borrowed_range<as_rvalue_view<V>> inherits from
*     enable_borrowed_range<V> — the iterator carries no state
*     beyond the underlying iterator.
*
*   PIPE SYNTAX:
*   Colocates re_std::views::as_rvalue as a range_adaptor_closure
* instance. Both forms work:
*       views::as_rvalue(vec)   // direct
*       vec | views::as_rvalue  // pipe
*
* HOW TO USE
* ----------
*   Include this header for re_std::as_rvalue_view, re_std::views::as_rvalue_fn
* and re_std::views::as_rvalue, part of re_std's <ranges>; it needs C++11 or
* later.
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
* path:      /include/re_std/cpp/ranges/as_rvalue_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AS_RVALUE_VIEW
    --------------
    1.  Nested iterator
    2.  Nested sentinel
2.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
3.  VIEWS::AS_RVALUE (PIPE-ENABLED CLOSURE-FN)
    ------------------------------------------
*/

#ifndef RE_STD_RANGES_AS_RVALUE_VIEW_HPP
#define RE_STD_RANGES_AS_RVALUE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./common_range.hpp"               // common_range
#include "../type_traits/type_traits.hpp"   // type_traits
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/iter_move.hpp"        // iter_move
#include "../utility/declval.hpp"           // declval
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./enable_borrowed_range.hpp"      // enable_borrowed_range
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  AS_RVALUE_VIEW
//==============================================================================

// as_rvalue_view<View>
//   class: lazy rvalue-projection of View. Dereferencing an
// iterator yields an rvalue reference to the underlying element,
// suitable for use as a move source.
template<typename View>
class as_rvalue_view : public view_interface<as_rvalue_view<View> >
{
private:
    // underlying_reference
    //   type: the underlying view's reference type, from which the rvalue
    // reference type is worked out.
    typedef typename iterator_traits<
                          iterator_t<View>
                      >::reference                       underlying_reference;

    // rvalue_ref_t
    //   alias: the rvalue-reference projection of the underlying
    // iterator's reference type, routed through re_std::iter_move.
    // This both honours user customisations of
    // iter_move via ADL on the iterator type and gives us a single
    // point of truth for the rvalue projection (the same one used
    // by ranges-aware algorithms).
    typedef iter_rvalue_reference_t<iterator_t<View> > rvalue_ref_t;

public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: wraps iterator_t<View>. operator* applies static_cast
    // to rvalue_ref_t on the underlying dereference.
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

        // reference
        //   type: what dereferencing an iterator gives.
        typedef rvalue_ref_t reference;

        // pointer
        //   type: void: the iterator has no operator->.
        typedef void pointer;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_it()
        {}

        /**
         * @brief Constructs an iterator at a position of the underlying range.
         *
         * @param[in] _it  the position in the underlying range.
         */
        RE_STD_CONSTEXPR explicit
        iterator(
            iterator_t<View> _it
        )
            : m_it(_it)
        {}

        /**
         * @brief Returns the underlying iterator.
         *
         * @return a copy of the underlying iterator.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> base() const
        {
            return m_it;
        }

        /**
         * @brief Returns the current element as an rvalue, through
         *        re_std::iter_move, which finds a customization by
         *        argument-dependent lookup.
         *
         * @return the element, ready to be moved from.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return re_std::iter_move(m_it);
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
            --m_it;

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
            --m_it;

            return tmp;
        }

        /**
         * @brief Advances the iterator by _n elements. Like the other
         *        random-access operations, it is checked only when used.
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
            m_it += _n;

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
            m_it -= _n;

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
            return iterator(m_it + _n);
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
            return iterator(m_it - _n);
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
            return (m_it - _rhs.m_it);
        }

        /**
         * @brief Returns the element _n positions from the iterator, as an
         *        rvalue.
         *
         * @param[in] _n  the offset from the current position.
         * @return the element at that offset, ready to be moved from.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type _n
        ) const
        {
            return static_cast<reference>(m_it[_n]);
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
            return (m_it < _rhs.m_it);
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
            return (m_it <= _rhs.m_it);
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
            return (m_it > _rhs.m_it);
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
            return (m_it >= _rhs.m_it);
        }

    private:
        iterator_t<View> m_it;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: the as_rvalue_view's sentinel, which the iterator meets at the
    // end.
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
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _it  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _it,
            sentinel const& _s
        )
        {
            return (_it.base() == _s.m_end);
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
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end.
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
    //   type: true_type where the underlying end is an iterator, so that the
    // view can be walked back from its end.
    typedef integral_constant<bool,
                              common_range<View>::value> is_common;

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
    as_rvalue_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view that gives the elements of _base as rvalues.
     *
     * @param[in] _base  the view whose elements to move from.
     */
    RE_STD_CONSTEXPR
    as_rvalue_view(
        View _base
    )
        : m_base(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns the underlying view.
     *
     * @return a copy of the underlying view.
     */
    RE_STD_CONSTEXPR
    View base() const
    {
        return m_base;
    }

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first element.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(re_std::begin(m_range()));
    }

    /**
     * @brief Returns the end of the view.
     *
     * @return the position past the last element.
     */
    RE_STD_CONSTEXPR
    end_type end() const
    {
        return m_make_end(is_common());
    }

    /**
     * @brief Returns the underlying view's size, where it has one.
     *
     * @return re_std::size of the underlying view.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        return re_std::size(m_range());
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
    RE_STD_CONSTEXPR
    iterator m_make_end(
        true_type
    ) const
    {
        return iterator(re_std::end(m_range()));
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

    View m_base;
};


//==============================================================================
// 2.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<as_rvalue_view<V>>
//   trait: borrowed iff the underlying View is itself borrowed.
// The iterator carries no extra state.
template<typename View>
struct enable_borrowed_range<as_rvalue_view<View> >
    : enable_borrowed_range<View>
{};


//==============================================================================
// 3.  VIEWS::AS_RVALUE (PIPE-ENABLED CLOSURE-FN)
//==============================================================================

namespace views
{
    // as_rvalue_fn
    //   class: closure-fn for as_rvalue. Parameter-less, so the
    // instance itself is the closure (rather than a function that
    // returns one).
    struct as_rvalue_fn : range_adaptor_closure<as_rvalue_fn>
    {
        /**
         * @brief Gives the elements of _r as rvalues, as views::as_rvalue does.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap.
         * @return an as_rvalue_view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        as_rvalue_view<typename internal::all_dispatch<R>::type> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;

            return as_rvalue_view<view_type>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r))
            );
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR as_rvalue_fn as_rvalue = as_rvalue_fn();
#else
    static RE_STD_CONSTEXPR as_rvalue_fn as_rvalue = as_rvalue_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_AS_RVALUE_VIEW_HPP

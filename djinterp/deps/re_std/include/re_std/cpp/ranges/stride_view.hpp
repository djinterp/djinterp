/*******************************************************************************
* re_std [ranges]                                                stride_view.hpp
*
* stride_view header:
*   Provides the C++23 stride adaptor. stride_view<V> yields every
* Nth element of an underlying view V — V[0], V[N], V[2N], V[3N],
* ... — stopping at the first index that reaches or exceeds the
* underlying end.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator + sentinel.
*   - iterator_category derived from the underlying. Forward
*     underlyings yield a forward stride iterator. Bidirectional
*     underlyings yield a bidirectional iterator — the m_missing
*     field tracks the short-of-step overshoot on the final ++ so a
*     subsequent - lands on the last stride boundary that ++
*     yielded.
*   - random-access underlyings yield a random-access
*     stride iterator with O(1) operator+= / -= / +(n) / -(n) / [n]
*     and proper ordering. The += / -= operations compute the
*     "ideal" position as (real + missing) and recompute missing
*     after the move.
*
*   COLOCATED:
*   re_std::views::stride(r, n) — direct form.
*   re_std::views::stride(n)    — bound form for pipe syntax.
*
* HOW TO USE
* ----------
*   Include this header for re_std::stride_view and re_std::views::stride, part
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
* path:      /include/re_std/cpp/ranges/stride_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STRIDE_VIEW
    -----------
    1.  Nested iterator
    2.  Nested sentinel
2.  STRIDE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    -------------------------------------------
3.  VIEWS::STRIDE
    -------------
*/

#ifndef RE_STD_RANGES_STRIDE_VIEW_HPP
#define RE_STD_RANGES_STRIDE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./common_range.hpp"               // common_range
#include "./sized_range.hpp"                // sized_range
#include "../type_traits/type_traits.hpp"   // remove_reference, decay
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../utility/declval.hpp"           // declval
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  STRIDE_VIEW
//==============================================================================

// stride_view<View>
//   class: every Nth element of View. The N value is set at
// construction; N must be at least 1.
template<typename View>
class stride_view : public view_interface<stride_view<View> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // difference_type
    //   type: the signed distance between two of the view's iterators.
    typedef typename iterator_traits<
                          iterator_t<View>
                      >::difference_type                difference_type;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: wraps the underlying iterator. operator++ advances
    // by step, clamping at the underlying end. operator-- retreats
    // by step (compensating for any "missing" overshoot from a
    // previous clamped ++) when the underlying iterator is
    // bidirectional or stronger.
    class iterator
    {
    private:
        // bidi_clamp
        //   trait: passthrough, so RA underlyings yield an RA stride
        // iterator.
        // Retained as a single seam should a future re_std version
        // need to clamp again (e.g. for spec compliance on a
        // contiguous-only underlying).
        template<typename Cat>
        struct bidi_clamp
        {
            // type
            //   type: Cat, unchanged.
            typedef Cat type;
        };

    public:
        // iterator_category
        //   type: the underlying iterator's category where it is forward or
        // bidirectional; bidirectional where it is random-access, through
        // bidi_clamp.
        typedef typename bidi_clamp<
                              typename iterator_traits<
                                            iterator_t<View>
                                        >::iterator_category
                          >::type iterator_category;

        // value_type
        //   type: the type of an element.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::value_type                         value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type                    difference_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::reference                          reference;

        // pointer
        //   type: what operator-> gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::pointer                            pointer;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_it(),
              m_end(),
              m_step(1),
              m_missing(0)
        {}

        /**
         * @brief Constructs an iterator at _it, stepping by _step.
         *
         * @param[in] _it  the position in the underlying range.
         * @param[in] _end  the underlying view's end.
         * @param[in] _step  the step; positive.
         * @param[in] _missing  at the end, how far short of a whole step the
         *                      last one fell; 0 elsewhere.
         */
        RE_STD_CONSTEXPR
        iterator(
            iterator_t<View> _it,
            sentinel_t<View> _end,
            difference_type  _step,
            difference_type  _missing = 0
        )
            : m_it(_it),
              m_end(_end),
              m_step(_step),
              m_missing(_missing)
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
         * @brief Advances by the step, no further than the end.
         *
         * @note A step cut short at the end is kept as the shortfall, so that
         *       operator-- returns to the last element ++ gave.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            difference_type left = m_step;
            // advance one step, stopping at the end
            while ( (left > 0) &&
                    (m_it != m_end) )
            {
                ++m_it;
                --left;
            }
            // 0 normally; positive iff we hit end short
            m_missing = left;

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        iterator operator++(
            int
        )
        {
            iterator tmp = *this;
            ++(*this);

            return tmp;
        }

        /**
         * @brief Moves back by the step, less any shortfall kept at the end,
         *        and clears the shortfall.
         *
         * @note It compiles only where the underlying iterator can step back.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            difference_type retreat = m_step - m_missing;
            // step back, the shortfall left out
            while (retreat > 0)
            {
                --m_it;
                --retreat;
            }
            m_missing = 0;

            return *this;
        }

        /**
         * @brief Moves the iterator back to the previous element.
         *
         * @return the iterator as it was before the decrement.
         */
        iterator operator--(
            int
        )
        {
            iterator tmp = *this;
            --(*this);

            return tmp;
        }

        // random-access ops.
        //   Compile only when iterator_t<View> supports operator+=,
        // operator-, operator<, etc. SFINAE-lazy via template
        // instantiation — these member templates instantiate only
        // when used by the caller.

        /**
         * @brief Advances by _n steps, no further than the end, or back where
         *        _n is negative.
         *
         * @note It keeps how far short of a whole step the end is, and takes
         *       that off the way back.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        iterator& operator+=(
            difference_type _n
        )
        {
            // forward: no further than the end
            if (_n > 0)
            {
                const difference_type shift     = _n * m_step;
                const difference_type available = m_end - m_it;
                // the whole shift fits
                if (shift <= available)
                {
                    m_it += shift;
                    m_missing = 0;
                }
                else
                {
                    m_it = m_end;
                    m_missing = shift - available;
                }
            }
            // back: the first of the steps is short by what the end was
            else if (_n < 0)
            {
                m_it += _n * m_step + m_missing;
                m_missing = 0;
            }

            return *this;
        }

        /**
         * @brief Moves the iterator back by _n elements.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        iterator& operator-=(
            difference_type _n
        )
        {
            return *this += (-_n);
        }

        /**
         * @brief Returns an iterator _n elements past this one.
         *
         * @param[in] _n  the number of elements to move.
         * @return the moved iterator.
         */
        RE_STD_CONSTEXPR_CPP14
        iterator operator+(
            difference_type _n
        ) const
        {
            iterator tmp = *this;
            tmp += _n;

            return tmp;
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
        RE_STD_CONSTEXPR_CPP14
        iterator operator-(
            difference_type _n
        ) const
        {
            iterator tmp = *this;
            tmp -= _n;

            return tmp;
        }

        /**
         * @brief Measures the distance between two iterators, in steps.
         *
         * @note Each position counts with its shortfall, so that the end
         *       measures as a whole step.
         *
         * @param[in] _rhs  the iterator to measure from.
         * @return the number of steps from _rhs to this one.
         */
        RE_STD_CONSTEXPR
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return ((m_it - _rhs.m_it) + (m_missing - _rhs.m_missing)) / m_step;
        }

        /**
         * @brief Returns the element _n positions from the iterator.
         *
         * @param[in] _n  the offset from the current position.
         * @return the element at that offset.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type _n
        ) const
        {
            return *(*this + _n);
        }

        /**
         * @brief Orders two iterators by position, each counted with its
         *        shortfall.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when this iterator is before _rhs.
         */
        RE_STD_CONSTEXPR
        bool operator<(
            iterator const& _rhs
        ) const
        {
            return (m_it - _rhs.m_it) + (m_missing - _rhs.m_missing) < 0;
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
            return !(_rhs < *this);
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
            return _rhs < *this;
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
            return !(*this < _rhs);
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

    private:
        iterator_t<View> m_it;
        sentinel_t<View> m_end;
        difference_type  m_step;

        // m_missing
        //   variable: the number of positions short of a full stride
        // the last ++ fell when it hit the underlying end. Zero
        // for every non-end iterator. When non-zero, operator--
        // retreats by (step - missing) to land on the actual last
        // stride boundary rather than (last_stride_boundary - 1).
        //
        //   Example: base = [0..7], step = 3, stride boundaries at
        // positions {0, 3, 6}. After yielding 6, ++ tries to advance
        // 3 more but the underlying has only 2 left, so the iterator
        // lands at end (position 8) with m_missing = 1. A subsequent
        // - retreats 3 - 1 = 2 positions, landing back at position
        // 6 (the last valid stride boundary). Without m_missing the
        // retreat would be a full 3, landing at the wrong position.
        difference_type m_missing;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: the stride_view's sentinel, which the iterator meets at the end.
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
    //   type: true_type where the underlying end is an iterator and the
    // size is known, so that the
    // view can be walked back from its end.
    typedef integral_constant<bool,
                              ( common_range<View>::value &&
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
    stride_view()
        : m_base(),
          m_step(1)
    {}

    /**
     * @brief Constructs the view that keeps every _step-th element of _base,
     *        from the first.
     *
     * @note A step of 0 or less is undefined behaviour.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _step  the step; positive.
     */
    RE_STD_CONSTEXPR
    stride_view(
        View            _base,
        difference_type _step
    )
        : m_base(static_cast<View&&>(_base)),
          m_step(_step)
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
     * @brief Returns the step. A non-standard accessor.
     *
     * @return the step.
     */
    RE_STD_CONSTEXPR
    difference_type stride() const RE_STD_NOEXCEPT
    {
        return m_step;
    }

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first element.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(re_std::begin(m_range()),
                        re_std::end(m_range()),
                        m_step);
    }

    /**
     * @brief Returns the end of the view.
     *
     * @return the position past the last element.
     */
    end_type end() const
    {
        return m_make_end(is_common());
    }

    /**
     * @brief Returns the number of elements: the underlying view's size divided
     *        by the step, rounded up.
     *
     * @note It exists only where the underlying view is sized: its return type
     *       names re_std::size.
     *
     * @return the element count.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR_CPP14
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        typedef decltype(re_std::size(m_range())) size_type;
        size_type s    = re_std::size(m_range());
        size_type step = static_cast<size_type>(m_step);

        // ceiling division
        return (s + step - 1) / step;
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
        const difference_type past =
            static_cast<difference_type>(re_std::size(m_range())) % m_step;

        return iterator(re_std::end(m_range()),
                        re_std::end(m_range()),
                        m_step,
                        (past == 0) ? 0 : (m_step - past));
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
    difference_type m_step;
};


//==============================================================================
// 2.  STRIDE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// stride_closure
//   struct: the closure views::stride(_n) returns, holding the step for a pipe.
template<typename N>
struct stride_closure : range_adaptor_closure<stride_closure<N> >
{
    /**
     * @brief Constructs the closure with a value-initialized step.
     */
    RE_STD_CONSTEXPR
    stride_closure()
        : m_step()
    {}

    /**
     * @brief Constructs the closure holding _n.
     *
     * @param[in] _n  the step; positive.
     */
    RE_STD_CONSTEXPR explicit
    stride_closure(
        N _n
    )
        : m_step(_n)
    {}

    /**
     * @brief Keeps every N-th element of _r, from the first, N being the held
     *        step.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a stride_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    stride_view<typename internal::all_dispatch<R>::type> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename iterator_traits<
                              iterator_t<typename remove_reference<R>::type>
                          >::difference_type             diff_type;

        return stride_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<diff_type>(m_step)
        );
    }

    N m_step;
};

}  // internal


//==============================================================================
// 3.  VIEWS::STRIDE
//==============================================================================

namespace views
{
    /**
     * @brief Keeps every _n-th element of _r, from the first, as views::stride
     *        does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _n  the step; positive.
     * @return a stride_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    stride_view<typename internal::all_dispatch<R>::type>
    stride(
        R&& _r,
        typename iterator_traits<
                     iterator_t<typename remove_reference<R>::type>
                 >::difference_type                                     _n
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return stride_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            _n
        );
    }

    /**
     * @brief Binds _n for a pipe: r | views::stride(_n) keeps every _n-th
     *        element of r, from the first.
     *
     * @param[in] _n  the step; positive.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename N>
    RE_STD_CONSTEXPR_INLINE
    internal::stride_closure<typename decay<N>::type>
    stride(
        N&& _n
    )
    {
        return internal::stride_closure<typename decay<N>::type>(
            static_cast<N&&>(_n)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_STRIDE_VIEW_HPP

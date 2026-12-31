/*******************************************************************************
* re_std [ranges]                                                 slide_view.hpp
*
* slide_view header:
*   Provides the C++23 sliding-window adaptor. slide_view<V> yields
* all subranges of N consecutive elements of V — overlapping windows
* of fixed size. For V = {a, b, c, d, e} and N = 3 the result is
* {[a,b,c], [b,c,d], [c,d,e]}. Unlike chunk_view, slide_view never
* yields a short window: if size(V) < N, the result is empty.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator + sentinel.
*   - iterator_category derived from underlying. Bidi+
*     underlyings yield a bidi slide iterator with O(1) operator--.
*     The exhausted-state has special handling: a - from exhausted
*     re-enters the last valid window (whose positions are still
*     cached from when ++ set the flag).
*   - RA underlyings yield an RA slide iterator with O(1)
*     operator+=. Sliding by N shifts both window endpoints; if the
*     new m_window_end would exceed m_base_end the iterator
*     transitions to exhausted (and shifts both endpoints partially
*     to land at the limit).
*   - The window end is cached so operator* is O(1); operator++
*     advances both ends by 1 (O(1) per ++ once the iterator is
*     initialised).
*   - The iterator carries an 'exhausted' flag set when a full
*     window no longer fits. Sentinel comparison just checks this
*     flag.
*
*   COLOCATED:
*   re_std::views::slide(r, n) — direct form.
*   re_std::views::slide(n)    — bound form for pipe syntax.
*
* HOW TO USE
* ----------
*   Include this header for re_std::slide_view and re_std::views::slide, part of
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
* path:      /include/re_std/cpp/ranges/slide_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SLIDE_VIEW
    ----------
    1.  Nested iterator
    2.  Nested sentinel
2.  SLIDE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    ------------------------------------------
3.  VIEWS::SLIDE
    ------------
*/

#ifndef RE_STD_RANGES_SLIDE_VIEW_HPP
#define RE_STD_RANGES_SLIDE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./common_range.hpp"               // common_range
#include "./bidirectional_range.hpp"        // bidirectional_range
#include "../type_traits/type_traits.hpp"   // remove_reference, decay
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../utility/declval.hpp"           // declval
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./subrange.hpp"                   // subrange
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  SLIDE_VIEW
//==============================================================================

// slide_view<View>
//   class: yields all length-N windows of View. Never yields a
// short window — when size(View) < N, the slide is empty.
template<typename View>
class slide_view : public view_interface<slide_view<View> >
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
    //   class: holds (window_start, window_end, base_end, exhausted).
    // operator* returns subrange(window_start, window_end);
    // operator++ slides both ends by 1; iteration stops when the
    // previous-yielded window was the last fittable one.
    class iterator
    {
    private:
        // bidi_clamp
        //   struct: the iterator category, passed through: a random-access
        // underlying view gives a random-access slide iterator, which shifts
        // the window in constant time.
        template<typename Cat>
        struct bidi_clamp
        {
            // type
            //   type: Cat, unchanged.
            typedef Cat type;
        };

    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef typename bidi_clamp<
                              typename iterator_traits<
                                            iterator_t<View>
                                        >::iterator_category
                          >::type                       iterator_category;

        // value_type
        //   type: the type of an element.
        typedef subrange<iterator_t<View>,
                         iterator_t<View> >            value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type            difference_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef value_type reference;

        // pointer
        //   type: void: the iterator has no operator->.
        typedef void pointer;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_start(),
              m_window_end(),
              m_base_end(),
              m_exhausted(true)
        {}

        /**
         * @brief Constructs an iterator at the first window, of _n elements
         *        from _begin.
         *
         * @note If fewer than _n elements remain, no window fits and the
         *       iterator is exhausted at once.
         *
         * @param[in] _begin  the window's first position.
         * @param[in] _base_end  the underlying view's end.
         * @param[in] _n  the window size; positive.
         */
        iterator(
            iterator_t<View> _begin,
            sentinel_t<View> _base_end,
            difference_type  _n
        )
            : m_start(_begin),
              m_window_end(_begin),
              m_base_end(_base_end),
              m_exhausted(false)
        {
            difference_type advanced = 0;
            // stretch the window to its size, stopping at the end
            while ( (advanced < _n) &&
                    (m_window_end != m_base_end) )
            {
                ++m_window_end;
                ++advanced;
            }
            // the range is too short for one window
            if (advanced < _n)
            {
                m_exhausted = true;
            }
        }

        /**
         * @brief Constructs an iterator at the end: past the last window, which
         *        stops where the underlying view does.
         *
         * @note Over a view with no room for a window it is the position the
         *       first constructor gives.
         *
         * @param[in] _begin  the underlying view's first position.
         * @param[in] _base_end  the underlying view's end.
         * @param[in] _n  the window size; positive.
         */
        iterator(
            iterator_t<View> _begin,
            iterator_t<View> _base_end,
            difference_type  _n,
            true_type
        )
            : m_start(_base_end),
              m_window_end(_base_end),
              m_base_end(_base_end),
              m_exhausted(true)
        {
            difference_type back = 0;
            // back over the last window, stopping at the start
            while ( (back < _n) &&
                    (m_start != _begin) )
            {
                --m_start;
                ++back;
            }
        }

        /**
         * @brief Returns the window's first position.
         *
         * @return the underlying iterator at the start of the window.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> base() const
        {
            return m_start;
        }

        /**
         * @brief Tests whether no further window fits. The sentinel comparison
         *        reads it.
         *
         * @return true when the walk is over.
         */
        RE_STD_CONSTEXPR
        bool exhausted() const RE_STD_NOEXCEPT
        {
            return m_exhausted;
        }

        /**
         * @brief Returns the current window.
         *
         * @return a subrange of its _n elements.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return reference(m_start,
                             m_window_end);
        }

        /**
         * @brief Slides the window on by one element, or, if its end was the
         *        underlying end, marks the iterator exhausted.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            // already past the last window: nothing to move
            if (m_exhausted)
            {
                return *this;
            }

            // the window's end reached the underlying end: no next window
            if (m_window_end == m_base_end)
            {
                m_exhausted = true;
            }
            else
            {
                ++m_start;
                ++m_window_end;
            }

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
         * @brief Slides the window back by one element.
         *
         * @note From the exhausted state it only clears the flag: ++ left the
         *       positions at the last window.
         *
         * @note It compiles only where the underlying iterator can step back.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            // from past the last window: back onto it
            if (m_exhausted)
            {
                // the last valid window's (m_start, m_window_end)
                // is still cached; just clear the flag.
                m_exhausted = false;
            }
            else
            {
                --m_start;
                --m_window_end;
            }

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
        //   For RA underlyings, sliding by N is O(1): both
        // m_start and m_window_end shift by N. If the new
        // m_window_end would exceed m_base_end the iterator becomes
        // exhausted.
        //
        //   Compiles only when iterator_t<View> is random-access.

        /**
         * @brief Slides the window on by _n elements, or back where _n is
         *        negative.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        iterator& operator+=(
            difference_type _n
        )
        {
            // a zero step moves nothing
            if (_n == 0)
            {
                return *this;
            }

            // from past the last window: count that step first
            if (m_exhausted)
            {
                // currently past the last valid window. Operating on
                // exhausted iterators is well-defined only for ==/!=
                // and negative motion back to a valid window.
                if (_n < 0)
                {
                    // re-enter the last valid window then shift the
                    // remaining n+1 places.
                    m_exhausted = false;
                    _n += 1;
                }
                else
                {
                    // can't go further forward
                    return *this;
                }
            }

            // forward: no further than the last window
            if (_n > 0)
            {
                const difference_type available = m_base_end - m_window_end;
                // the whole shift fits
                if (_n <= available)
                {
                    m_start += _n;
                    m_window_end += _n;
                }
                else
                {
                    // past last valid window — exhaust.
                    m_start += available;
                    m_window_end = m_base_end;
                    m_exhausted = true;
                }
            }
            else  // _n < 0
            {
                m_start += _n;
                m_window_end += _n;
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
         * @brief Measures the distance between two windows.
         *
         * @note An exhausted iterator counts as one past the last window.
         *
         * @param[in] _rhs  the window to measure from.
         * @return the number of windows from _rhs to this one.
         */
        RE_STD_CONSTEXPR_CPP14
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            const difference_type lhs_offset = m_exhausted ? 1 : 0;
            const difference_type rhs_offset = _rhs.m_exhausted ? 1 : 0;

            return (m_start - _rhs.m_start) + lhs_offset - rhs_offset;
        }

        /**
         * @brief Returns the window _n positions from the iterator.
         *
         * @param[in] _n  the offset from the current position.
         * @return a subrange of that window's elements.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type _n
        ) const
        {
            return *(*this + _n);
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _r  the iterator to compare with.
         * @return true when this iterator is before _r.
         */
        RE_STD_CONSTEXPR
        bool operator<(
            iterator const& _r
        ) const
        {
            return ((*this) - _r) < 0;
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _r  the iterator to compare with.
         * @return true when this iterator is not after _r.
         */
        RE_STD_CONSTEXPR
        bool operator<=(
            iterator const& _r
        ) const
        {
            return ((*this) - _r) <= 0;
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _r  the iterator to compare with.
         * @return true when this iterator is after _r.
         */
        RE_STD_CONSTEXPR
        bool operator>(
            iterator const& _r
        ) const
        {
            return ((*this) - _r) > 0;
        }

        /**
         * @brief Orders two iterators by position.
         *
         * @param[in] _r  the iterator to compare with.
         * @return true when this iterator is not before _r.
         */
        RE_STD_CONSTEXPR
        bool operator>=(
            iterator const& _r
        ) const
        {
            return ((*this) - _r) >= 0;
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
            // two iterators are equal when both are exhausted, OR
            // both point at the same start and neither is exhausted.
            return ( ( (m_exhausted) &&
                       (_rhs.m_exhausted) ) ||
                     ( (!m_exhausted)       &&
                       (!_rhs.m_exhausted)  &&
                       (m_start == _rhs.m_start) ) );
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
            return !(*this == _rhs);
        }

    private:
        iterator_t<View> m_start;
        iterator_t<View> m_window_end;
        sentinel_t<View> m_base_end;
        bool             m_exhausted;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: empty tag. Iterator-vs-sentinel comparison reads the
    // iterator's exhausted flag.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        RE_STD_CONSTEXPR
        sentinel()
        {}

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _it  the iterator.
         * @return true when the iterator is at the end.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _it,
            sentinel const&
        )
        {
            return _it.exhausted();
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
    };

    // is_common
    //   type: true_type where the underlying end is an iterator that
    // steps back, so that the
    // view can be walked back from its end.
    typedef integral_constant<bool,
                              ( common_range<View>::value &&
                                bidirectional_range<View>::value )> is_common;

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
    slide_view()
        : m_base(),
          m_n(1)
    {}

    /**
     * @brief Constructs the view that gives each window of _n adjacent elements
     *        of _base.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _n  the window size; positive.
     */
    RE_STD_CONSTEXPR
    slide_view(
        View            _base,
        difference_type _n
    )
        : m_base(static_cast<View&&>(_base)),
          m_n(_n)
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
     * @brief Returns the window size. A non-standard accessor.
     *
     * @return the size.
     */
    RE_STD_CONSTEXPR
    difference_type window_size() const RE_STD_NOEXCEPT
    {
        return m_n;
    }

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first window.
     */
    iterator begin() const
    {
        return iterator(re_std::begin(m_range()),
                        re_std::end(m_range()),
                        m_n);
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
     * @brief Returns the number of windows: the underlying view's size less the
     *        window size, plus one, or 0.
     *
     * @note It exists only where the underlying view is sized: its return type
     *       names re_std::size.
     *
     * @return the window count.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR_CPP14
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        typedef decltype(re_std::size(m_range())) size_type;
        size_type s = re_std::size(m_range());
        size_type n = static_cast<size_type>(m_n);

        return (s >= n) ? (s - n + 1) : static_cast<size_type>(0);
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
        return iterator(re_std::begin(m_range()),
                        re_std::end(m_range()),
                        m_n,
                        true_type());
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
        return sentinel();
    }

    View            m_base;
    difference_type m_n;
};


//==============================================================================
// 2.  SLIDE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// slide_closure
//   struct: the closure views::slide(_n) returns, holding the window size for a
// pipe.
template<typename N>
struct slide_closure : range_adaptor_closure<slide_closure<N> >
{
    /**
     * @brief Constructs the closure with a value-initialized size.
     */
    RE_STD_CONSTEXPR
    slide_closure()
        : m_count()
    {}

    /**
     * @brief Constructs the closure holding _n.
     *
     * @param[in] _n  the window size; positive.
     */
    RE_STD_CONSTEXPR explicit
    slide_closure(
        N _n
    )
        : m_count(_n)
    {}

    /**
     * @brief Gives each window of N adjacent elements of _r, N being the held
     *        size.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a slide_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    slide_view<typename internal::all_dispatch<R>::type> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename iterator_traits<
                              iterator_t<typename remove_reference<R>::type>
                          >::difference_type             diff_type;

        return slide_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<diff_type>(m_count)
        );
    }

    N m_count;
};

}  // internal


//==============================================================================
// 3.  VIEWS::SLIDE
//==============================================================================

namespace views
{
    /**
     * @brief Gives each window of _n adjacent elements of _r, as views::slide
     *        does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _n  the window size; positive.
     * @return a slide_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    slide_view<typename internal::all_dispatch<R>::type>
    slide(
        R&& _r,
        typename iterator_traits<
                     iterator_t<typename remove_reference<R>::type>
                 >::difference_type                                     _n
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return slide_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            _n
        );
    }

    /**
     * @brief Binds _n for a pipe: r | views::slide(_n) gives each window of _n
     *        adjacent elements of r.
     *
     * @param[in] _n  the window size; positive.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename N>
    RE_STD_CONSTEXPR_INLINE
    internal::slide_closure<typename decay<N>::type>
    slide(
        N&& _n
    )
    {
        return internal::slide_closure<typename decay<N>::type>(
            static_cast<N&&>(_n)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SLIDE_VIEW_HPP

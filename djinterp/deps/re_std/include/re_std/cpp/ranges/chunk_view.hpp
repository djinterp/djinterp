/*******************************************************************************
* re_std [ranges]                                                 chunk_view.hpp
*
* chunk_view header:
*   Provides the C++23 chunk adaptor. chunk_view<V> partitions an
* underlying view V into non-overlapping subranges of N consecutive
* elements; the last subrange may be shorter if size(V) is not a
* multiple of N. Each element of the outer view is itself a
* subrange<iterator_t<V>>.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator + sentinel.
*   - iterator_category derived from underlying. Bidi+
*     underlyings yield a bidi chunk iterator; operator-- retreats
*     m_n positions and sets m_chunk_end = previous m_start.
*   - RA underlyings yield an RA chunk iterator with O(1)
*     advance: operator+= n is m_start += n*m_n (clamped). The
*     chunk_end is recomputed to span the new chunk (may be shorter
*     than m_n for the last chunk).
*   - The chunk end is cached on the iterator so operator* is O(1).
*   - Iterator yields subranges by value (subrange is movable and
*     cheap — two iterators).
*   - enable_borrowed_range NOT specialised — chunk_view's iterators
*     are valid only while the chunk_view (and its m_end sentinel)
*     is alive.
*
*   COLOCATED:
*   re_std::views::chunk(r, n) — direct form.
*   re_std::views::chunk(n)    — bound form for pipe syntax.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chunk_view and re_std::views::chunk, part of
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
* path:      /include/re_std/cpp/ranges/chunk_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CHUNK_VIEW
    ----------
    1.  Nested iterator
    2.  Nested sentinel
2.  CHUNK_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    ------------------------------------------
3.  VIEWS::CHUNK
    ------------
*/

#ifndef RE_STD_RANGES_CHUNK_VIEW_HPP
#define RE_STD_RANGES_CHUNK_VIEW_HPP 1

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
#include "./subrange.hpp"                   // subrange
#include "./subrange_kind.hpp"              // subrange_kind
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  CHUNK_VIEW
//==============================================================================

// chunk_view<View>
//   class: partitions View into N-element subranges. Chunks of N
// elements at all positions except possibly the last, which is
// short if size(V) % N != 0.
template<typename View>
class chunk_view : public view_interface<chunk_view<View> >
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
    //   class: holds (chunk_start, chunk_end, base_end, n). On
    // operator*, returns subrange(chunk_start, chunk_end) — O(1).
    // On operator++, advances chunk_start to chunk_end and computes
    // a new chunk_end by advancing n times (clamped) — O(N).
    class iterator
    {
    private:
        // bidi_clamp
        //   struct: the iterator category, passed through: a random-access
        // underlying view gives a random-access chunk iterator, which jumps a
        // whole chunk in constant time.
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
              m_chunk_end(),
              m_base_end(),
              m_n(1),
              m_missing(0),
              m_short(0)
        {}

        /**
         * @brief Constructs an iterator at the chunk that starts at _start, and
         *        finds where that chunk ends.
         *
         * @param[in] _start  the chunk's first position.
         * @param[in] _base_end  the underlying view's end.
         * @param[in] _n  the chunk size; positive.
         * @param[in] _missing  at the end, how many elements short the last
         *                      chunk is; 0 elsewhere.
         */
        iterator(
            iterator_t<View> _start,
            sentinel_t<View> _base_end,
            difference_type  _n,
            difference_type  _missing = 0
        )
            : m_start(_start),
              m_chunk_end(),
              m_base_end(_base_end),
              m_n(_n),
              m_missing(_missing),
              m_short(0)
        {
            m_compute_chunk_end();
        }

        /**
         * @brief Returns the current chunk's first position.
         *
         * @return the underlying iterator at the start of the chunk.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> base() const
        {
            return m_start;
        }

        /**
         * @brief Returns the current chunk, in constant time: its end is
         *        already kept.
         *
         * @return a subrange of the chunk's elements.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return reference(m_start,
                             m_chunk_end);
        }

        /**
         * @brief Moves to the next chunk, which starts at this one's end, and
         *        finds where it ends.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            m_start   = m_chunk_end;
            m_missing = m_short;
            m_compute_chunk_end();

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
         * @brief Moves back to the previous chunk: its end is this one's start,
         *        and it starts the chunk size before that.
         *
         * @note It compiles only where the underlying iterator can step back,
         *       and must not be called at the first chunk.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            m_chunk_end = m_start;
            // step back a whole chunk, or a short last one from the end
            for (difference_type k = m_n - m_missing; k > 0; --k)
            {
                --m_start;
            }
            m_short   = m_missing;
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
        //   For RA underlyings, advancing K chunks is O(1) via
        // m_start += K*m_n with clamping at m_base_end. The
        // chunk_end is recomputed to span the new chunk (may be
        // shorter than m_n if the last chunk is short).
        //
        //   Compiles only when iterator_t<View> supports operator+=
        // and operator- (i.e. is random-access).

        /**
         * @brief Advances by _n chunks, or back where _n is negative.
         *
         * @param[in] _n  the number of elements to move; a negative one moves
         *                the other way.
         * @return *this.
         */
        iterator& operator+=(
            difference_type _n
        )
        {
            // forward: no further than the underlying end
            if (_n > 0)
            {
                const difference_type shift     = _n * m_n;
                const difference_type available = m_base_end - m_start;
                // the whole shift fits before the end
                if (shift <= available)
                {
                    m_start += shift;
                    m_missing = 0;
                }
                else
                {
                    m_start = m_base_end;
                    m_missing = shift - available;
                }
            }
            // back: from the end, the last chunk is short by what is missing
            else if (_n < 0)
            {
                m_start += _n * m_n + m_missing;
                m_missing = 0;
            }

            // recompute chunk_end for the new start.
            m_compute_chunk_end();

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
         * @brief Measures the distance between two iterators, in chunks.
         *
         * @note The end counts as if its last chunk were whole.
         *
         * @param[in] _rhs  the iterator to measure from.
         * @return the number of chunks from _rhs to this one.
         */
        RE_STD_CONSTEXPR
        difference_type operator-(
            iterator const& _rhs
        ) const
        {
            return ( (m_start - _rhs.m_start) +
                     (m_missing - _rhs.m_missing) ) / m_n;
        }

        /**
         * @brief Returns the chunk _n positions from the iterator.
         *
         * @param[in] _n  the offset from the current position.
         * @return a subrange of that chunk's elements.
         */
        RE_STD_CONSTEXPR
        reference operator[](
            difference_type _n
        ) const
        {
            return *(*this + _n);
        }

        /**
         * @brief Orders two iterators by their chunks' first positions.
         *
         * @param[in] _r  the iterator to compare with.
         * @return true when this iterator is before _r.
         */
        RE_STD_CONSTEXPR
        bool operator<(
            iterator const& _r
        ) const
        {
            return m_start <  _r.m_start;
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
            return m_start <= _r.m_start;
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
            return m_start >  _r.m_start;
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
            return m_start >= _r.m_start;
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
            return (m_start == _rhs.m_start);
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
            return (m_start != _rhs.m_start);
        }

    private:
        /**
         * @brief Finds the chunk's end: the chunk size past its start, or the
         *        underlying end if that comes first.
         */
        void m_compute_chunk_end()
        {
            m_chunk_end = m_start;
            m_short     = m_n;
            // step to the chunk size, or to the end if it comes first
            while ( (m_short > 0) &&
                    (m_chunk_end != m_base_end) )
            {
                ++m_chunk_end;
                --m_short;
            }

            return;
        }

        iterator_t<View> m_start;
        iterator_t<View> m_chunk_end;
        sentinel_t<View> m_base_end;
        difference_type  m_n;

        // m_missing
        //   variable: at the end, how many elements short the last chunk is.
        difference_type  m_missing;

        // m_short
        //   variable: how many elements short the current chunk is.
        difference_type  m_short;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: the chunk_view's sentinel, which the iterator meets at the end.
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
    chunk_view()
        : m_base(),
          m_n(1)
    {}

    /**
     * @brief Constructs the view that splits _base into chunks of _n elements,
     *        the last perhaps shorter.
     *
     * @note A size of 0 or less is undefined behaviour.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _n  the chunk size; positive.
     */
    RE_STD_CONSTEXPR
    chunk_view(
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
     * @brief Returns the chunk size. A non-standard accessor.
     *
     * @return the size.
     */
    RE_STD_CONSTEXPR
    difference_type chunk_size() const RE_STD_NOEXCEPT
    {
        return m_n;
    }

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first chunk.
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
     * @brief Returns the number of chunks: the underlying view's size divided
     *        by the chunk size, rounded up.
     *
     * @note It exists only where the underlying view is sized: its return type
     *       names re_std::size.
     *
     * @return the chunk count.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR_CPP14
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        typedef decltype(re_std::size(m_range())) size_type;
        size_type s = re_std::size(m_range());
        size_type n = static_cast<size_type>(m_n);

        return (s + n - 1) / n;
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
            static_cast<difference_type>(re_std::size(m_range())) % m_n;

        return iterator(re_std::end(m_range()),
                        re_std::end(m_range()),
                        m_n,
                        (past == 0) ? 0 : (m_n - past));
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
    difference_type m_n;
};


//==============================================================================
// 2.  CHUNK_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// chunk_closure
//   struct: the closure views::chunk(_n) returns, holding the chunk size for a
// pipe.
template<typename N>
struct chunk_closure : range_adaptor_closure<chunk_closure<N> >
{
    /**
     * @brief Constructs the closure with a value-initialized size.
     */
    RE_STD_CONSTEXPR
    chunk_closure()
        : m_count()
    {}

    /**
     * @brief Constructs the closure holding _n.
     *
     * @param[in] _n  the chunk size; positive.
     */
    RE_STD_CONSTEXPR explicit
    chunk_closure(
        N _n
    )
        : m_count(_n)
    {}

    /**
     * @brief Splits _r into chunks of N elements, the last perhaps shorter, N
     *        being the held size.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a chunk_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    chunk_view<typename internal::all_dispatch<R>::type> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename iterator_traits<
                              iterator_t<typename remove_reference<R>::type>
                          >::difference_type             diff_type;

        return chunk_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<diff_type>(m_count)
        );
    }

    N m_count;
};

}  // internal


//==============================================================================
// 3.  VIEWS::CHUNK
//==============================================================================

namespace views
{
    /**
     * @brief Splits _r into chunks of _n elements, the last perhaps shorter, as
     *        views::chunk does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _n  the chunk size; positive.
     * @return a chunk_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    chunk_view<typename internal::all_dispatch<R>::type>
    chunk(
        R&& _r,
        typename iterator_traits<
                     iterator_t<typename remove_reference<R>::type>
                 >::difference_type                                     _n
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return chunk_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            _n
        );
    }

    /**
     * @brief Binds _n for a pipe: r | views::chunk(_n) splits r into chunks of
     *        _n elements, the last perhaps shorter.
     *
     * @param[in] _n  the chunk size; positive.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename N>
    RE_STD_CONSTEXPR_INLINE
    internal::chunk_closure<typename decay<N>::type>
    chunk(
        N&& _n
    )
    {
        return internal::chunk_closure<typename decay<N>::type>(
            static_cast<N&&>(_n)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CHUNK_VIEW_HPP

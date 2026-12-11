/*******************************************************************************
* djinterp [re_std]                                               chunk_view.hpp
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
*   - R28: iterator_category derived from underlying. Bidi+
*     underlyings yield a bidi chunk iterator; operator-- retreats
*     m_n positions and sets m_chunk_end = previous m_start.
*   - R29: RA underlyings yield an RA chunk iterator with O(1)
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
*   Include this header for re_std::chunk_view, re_std::base_view, re_std::chunk
* and re_std::view_type, part of re_std's <ranges>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no RE_STD_CFG_ knob changes it; the language level config.hpp finds
* chooses what it declares.
*
*
* path:      /inc/re_std/cpp/ranges/chunk_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef RE_STD_RANGES_CHUNK_VIEW_HPP
#define RE_STD_RANGES_CHUNK_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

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

// ===========================================================================
// I.   CHUNK_VIEW
// ===========================================================================

// chunk_view<View>
//   class: partitions View into N-element subranges. Chunks of N
// elements at all positions except possibly the last, which is
// short if size(V) % N != 0.
template<typename View>
class chunk_view : public view_interface<chunk_view<View> >
{
public:
    typedef View                                       base_view;

    typedef typename iterator_traits<
                          iterator_t<View>
                      >::difference_type                difference_type;

    // =======================================================
    // I.A   NESTED ITERATOR
    // =======================================================

    // iterator
    //   class: holds (chunk_start, chunk_end, base_end, n). On
    // operator*, returns subrange(chunk_start, chunk_end) — O(1).
    // On operator++, advances chunk_start to chunk_end and computes
    // a new chunk_end by advancing n times (clamped) — O(N).
    class iterator
    {
        // _bidi_clamp — passthrough; R28 promoted from forward-only,
        // R29 lifted the clamp to allow RA underlyings to yield an
        // RA chunk iterator (O(1) advance to chunk K via m_start +=
        // K * m_n).
        template<typename Cat>
        struct _bidi_clamp
        {
            typedef Cat type;
        };

    public:
        typedef typename _bidi_clamp<
                              typename iterator_traits<
                                            iterator_t<View>
                                        >::iterator_category
                          >::type                       iterator_category;

        typedef subrange<iterator_t<View>,
                         iterator_t<View> >            value_type;

        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type            difference_type;

        typedef value_type                              reference;
        typedef void                                    pointer;

        // default ctor
        RE_STD_CONSTEXPR
        iterator()
            : m_start(),
              m_chunk_end(),
              m_base_end(),
              m_n(1)
        {}

        // value ctor
        iterator(
            iterator_t<View>   _start,
            sentinel_t<View>   _base_end,
            difference_type     _n
        )
            : m_start(_start),
              m_chunk_end(),
              m_base_end(_base_end),
              m_n(_n)
        {
            m_compute_chunk_end();
        }

        RE_STD_CONSTEXPR iterator_t<View>
        base() const
        {
            return m_start;
        }

        // operator*
        //   function: yields the current chunk as a subrange. O(1)
        // — uses the cached chunk_end.
        RE_STD_CONSTEXPR reference
        operator*() const
        {
            return reference(m_start, m_chunk_end);
        }

        // operator++ (pre)
        //   function: starts the next chunk at the previous chunk's
        // end and computes the new chunk_end (O(N) advance).
        iterator&
        operator++()
        {
            m_start = m_chunk_end;
            m_compute_chunk_end();
            return *this;
        }

        iterator
        operator++(int)
        {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        // operator-- (pre, bidirectional path)
        //   function: retreats by n positions on the underlying
        // iterator. The current m_start becomes the previous
        // chunk's m_chunk_end; the new m_start is computed by
        // retreating m_n positions. Compiles only when the
        // underlying iterator supports operator--.
        //
        //   Note: undefined if invoked at the begin iterator of the
        // chunk_view (no "previous chunk" exists). The caller is
        // responsible for not retreating past the start.
        iterator&
        operator--()
        {
            m_chunk_end = m_start;
            for (difference_type _k = m_n; _k > 0; --_k)
            {
                --m_start;
            }
            return *this;
        }

        iterator
        operator--(int)
        {
            iterator tmp = *this;
            --(*this);
            return tmp;
        }

        // R29 — random-access ops.
        //   For RA underlyings, advancing K chunks is O(1) via
        // m_start += K*m_n with clamping at m_base_end. The
        // chunk_end is recomputed to span the new chunk (may be
        // shorter than m_n if the last chunk is short).
        //
        //   Compiles only when iterator_t<View> supports operator+=
        // and operator- (i.e. is random-access).

        iterator&
        operator+=(
            difference_type _n
        )
        {
            difference_type _shift = _n * m_n;
            if (_shift >= 0)
            {
                difference_type _available = m_base_end - m_start;
                if (_shift <= _available)
                {
                    m_start += _shift;
                }
                else
                {
                    m_start = m_base_end;
                }
            }
            else
            {
                // backward — assume the caller doesn't retreat past
                // the chunk_view's begin.
                m_start += _shift;
            }

            // recompute chunk_end for the new start.
            m_compute_chunk_end();
            return *this;
        }

        iterator&
        operator-=(
            difference_type _n
        )
        {
            return *this += (-_n);
        }

        RE_STD_CONSTEXPR_CPP14 iterator
        operator+(
            difference_type _n
        ) const
        {
            iterator tmp = *this;
            tmp += _n;
            return tmp;
        }

        friend RE_STD_CONSTEXPR iterator
        operator+(
            difference_type     _n,
            iterator            _it
        )
        {
            return _it + _n;
        }

        RE_STD_CONSTEXPR_CPP14 iterator
        operator-(
            difference_type _n
        ) const
        {
            iterator tmp = *this;
            tmp -= _n;
            return tmp;
        }

        // operator-(it, it) — chunk distance, in chunks.
        //   Ceiling division so the past-last-short-chunk position
        // (m_start == m_base_end) counts as one more than the last
        // valid chunk index.
        RE_STD_CONSTEXPR difference_type
        operator-(
            iterator const& _rhs
        ) const
        {
            return (m_start - _rhs.m_start + m_n - 1) / m_n;
        }

        RE_STD_CONSTEXPR reference
        operator[](
            difference_type _n
        ) const
        {
            return *(*this + _n);
        }

        // ordering by m_start.
        RE_STD_CONSTEXPR bool operator<(iterator const& _r)  const { return m_start <  _r.m_start; }

        RE_STD_CONSTEXPR bool operator<=(iterator const& _r) const { return m_start <= _r.m_start; }

        RE_STD_CONSTEXPR bool operator>(iterator const& _r)  const { return m_start >  _r.m_start; }

        RE_STD_CONSTEXPR bool operator>=(iterator const& _r) const { return m_start >= _r.m_start; }

        // == / !=
        RE_STD_CONSTEXPR bool
        operator==(
            iterator const& _rhs
        ) const
        {
            return (m_start == _rhs.m_start);
        }

        RE_STD_CONSTEXPR bool
        operator!=(
            iterator const& _rhs
        ) const
        {
            return (m_start != _rhs.m_start);
        }

    private:
        // compute_chunk_end
        //   function: advances m_chunk_end from m_start by up to
        // m_n positions, stopping at m_base_end.
        void
        m_compute_chunk_end()
        {
            m_chunk_end = m_start;
            for (difference_type _k = m_n;
                 _k > 0 && m_chunk_end != m_base_end;
                 --_k)
            {
                ++m_chunk_end;
            }
        }

        iterator_t<View>   m_start;
        iterator_t<View>   m_chunk_end;
        sentinel_t<View>   m_base_end;
        difference_type     m_n;
    };

    // =======================================================
    // I.B   NESTED SENTINEL
    // =======================================================

    class sentinel
    {
    public:
        RE_STD_CONSTEXPR
        sentinel()
            : m_end()
        {}

        RE_STD_CONSTEXPR explicit
        sentinel(
            sentinel_t<View>  _e
        )
            : m_end(_e)
        {}

        RE_STD_CONSTEXPR sentinel_t<View>
        base() const
        {
            return m_end;
        }

        friend RE_STD_CONSTEXPR bool
        operator==(
            iterator const&  _it,
            sentinel const&  _s
        )
        {
            return (_it.base() == _s.m_end);
        }

        friend RE_STD_CONSTEXPR bool
        operator!=(
            iterator const&  _it,
            sentinel const&  _s
        )
        {
            return !(_it == _s);
        }

        friend RE_STD_CONSTEXPR bool
        operator==(
            sentinel const&  _s,
            iterator const&  _it
        )
        {
            return (_it == _s);
        }

        friend RE_STD_CONSTEXPR bool
        operator!=(
            sentinel const&  _s,
            iterator const&  _it
        )
        {
            return !(_it == _s);
        }

    private:
        sentinel_t<View>  m_end;
    };

    // default ctor
    RE_STD_CONSTEXPR
    chunk_view()
        : m_base(),
          m_n(1)
    {}

    // value ctor
    //   function: _n must be positive. Zero or negative N is
    // undefined behaviour.
    RE_STD_CONSTEXPR
    chunk_view(
        View            _base,
        difference_type  _n
    )
        : m_base(static_cast<View&&>(_base)),
          m_n(_n)
    {}

    RE_STD_CONSTEXPR View
    base() const
    {
        return m_base;
    }

    // chunk_size
    //   function: returns the N value. Non-standard accessor.
    RE_STD_CONSTEXPR difference_type
    chunk_size() const
    RE_STD_NOEXCEPT
    {
        return m_n;
    }

    // begin / end
    iterator
    begin()
    {
        return iterator(re_std::begin(m_base), re_std::end(m_base), m_n);
    }

    RE_STD_CONSTEXPR_CPP14 sentinel
    end()
    {
        return sentinel(re_std::end(m_base));
    }

    // size
    //   function: ceil(size(base) / n). Only well-formed when the
    // underlying view is sized.
    RE_STD_CONSTEXPR_CPP14
    auto
    size() const
        -> decltype(re_std::size(re_std::declval<View const&>()))
    {
        typedef decltype(re_std::size(m_base)) size_type;
        size_type s = re_std::size(m_base);
        size_type n = static_cast<size_type>(m_n);
        return (s + n - 1) / n;
    }

private:
    View            m_base;
    difference_type  m_n;
};

// ===========================================================================
// II.  CHUNK_CLOSURE (bound form for pipe syntax)
// ===========================================================================

namespace internal
{

template<typename N>
struct chunk_closure : range_adaptor_closure<chunk_closure<N> >
{
    RE_STD_CONSTEXPR
    chunk_closure()
        : m_count()
    {}

    RE_STD_CONSTEXPR explicit
    chunk_closure(
        N _n
    )
        : m_count(_n)
    {}

    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    chunk_view<typename internal::all_dispatch<R>::type>
    operator()(
        R&&  _r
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

// ===========================================================================
// III. VIEWS::CHUNK
// ===========================================================================

namespace views
{
    // views::chunk(_r, _n)  [direct form]
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    chunk_view<typename internal::all_dispatch<R>::type>
    chunk(
        R&&                                                            _r,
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

    // views::chunk(_n)  [bound form]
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

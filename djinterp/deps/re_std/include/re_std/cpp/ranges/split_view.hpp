/*******************************************************************************
* re_std [ranges]                                                 split_view.hpp
*
* split_view header:
*   Provides the C++23 split adaptor (single-delimiter form).
* split_view<V, T> partitions an underlying view V at each
* occurrence of a delimiter element of type T, yielding subranges of
* the elements between delimiters. The delimiters themselves are
* excluded. Adjacent delimiters yield empty subranges.
*
*   SCOPE LIMITATION RELATIVE TO C++23:
*   The C++23 std::ranges::split_view accepts either a single value
* OR a sub-range pattern. Re_std ships only the single-value form —
* the pattern-range form requires a search-with-state machinery
* (essentially a multi-pass forward search inside operator++) that
* nearly doubles the code. The single-value form covers the dominant
* "split on '\n' / ',' / ' '" use cases.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator + sentinel.
*   - Forward-iterator-strength only.
*   - Yields subranges by value; not borrowed.
*
*   COLOCATED:
*   re_std::views::split(r, delim) — direct form.
*   re_std::views::split(delim)    — bound form for pipe syntax.
*
* HOW TO USE
* ----------
*   Include this header for re_std::split_view and re_std::views::split, part of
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
* path:      /include/re_std/cpp/ranges/split_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SPLIT_VIEW
    ----------
    1.  Nested iterator
    2.  Nested sentinel
2.  SPLIT_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    ------------------------------------------
3.  VIEWS::SPLIT
    ------------
*/

#ifndef RE_STD_RANGES_SPLIT_VIEW_HPP
#define RE_STD_RANGES_SPLIT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./common_range.hpp"               // common_range
#include "./bidirectional_range.hpp"        // bidirectional_range
#include "../type_traits/type_traits.hpp"   // decay, conditional, is_base_of
#include "../iterator/iterator_traits.hpp"  // iterator_traits,
                                            // bidirectional_iterator_tag
#include "./view_interface.hpp"         // view_interface
#include "./iterator_t.hpp"             // iterator_t
#include "./sentinel_t.hpp"             // sentinel_t
#include "./subrange.hpp"               // subrange, prev
#include "./all.hpp"                    // all_dispatch
#include "./range_adaptor_closure.hpp"  // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  SPLIT_VIEW
//==============================================================================

// split_view<View, Delim>
//   class: splits View on occurrences of a single delimiter value.
template<typename View,
         typename Delim>
class split_view : public view_interface<split_view<View, Delim> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // delimiter_type
    //   type: the type of the delimiter.
    typedef Delim delimiter_type;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: the split_view's iterator.
    class iterator
    {
    private:
        // bidi_clamp
        //   struct: the iterator category, clamped: a random-access or stronger
        // one comes out bidirectional, as a split iterator cannot jump.
        template<typename Cat>
        struct bidi_clamp
        {
            // type
            //   type: bidirectional_iterator_tag where Cat derives from it,
            // Cat otherwise.
            typedef typename conditional<
                is_base_of<bidirectional_iterator_tag, Cat>::value,
                bidirectional_iterator_tag,
                Cat
            >::type type;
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
            : m_chunk_start(),
              m_chunk_end(),
              m_base_begin(),
              m_at_end(true),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an iterator at the chunk that starts at _begin, and
         *        finds where that chunk ends.
         *
         * @param[in] _parent  the split_view the iterator walks; it must
         *                     outlive the iterator.
         * @param[in] _begin  the chunk's first position.
         * @param[in] _base_begin  the underlying view's first position, the
         *                         limit of walking back.
         */
        iterator(
            split_view const* _parent,
            iterator_t<View>  _begin,
            iterator_t<View>  _base_begin
        )
            : m_chunk_start(_begin),
              m_chunk_end(),
              m_base_begin(_base_begin),
              m_at_end(false),
              m_parent(_parent)
        {
            m_find_chunk_end();
            // nothing to split: no chunk, not an empty one
            m_at_end = (m_chunk_start == re_std::end(_parent->m_range()));
        }

        /**
         * @brief Constructs an iterator at the end: past the last chunk, which
         *        it finds from the underlying view's end.
         *
         * @param[in] _parent  the split_view the iterator walks; it must
         *                     outlive the iterator.
         */
        iterator(
            split_view const* _parent,
            true_type
        )
            : m_chunk_start(re_std::end(_parent->m_range())),
              m_chunk_end(m_chunk_start),
              m_base_begin(re_std::begin(_parent->m_range())),
              m_at_end(true),
              m_parent(_parent)
        {
            m_find_chunk_start();
        }

        /**
         * @brief Returns the current chunk's first position.
         *
         * @return the underlying iterator at the start of the chunk.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> base() const
        {
            return m_chunk_start;
        }

        /**
         * @brief Tests whether the iterator has passed the last chunk.
         *
         * @return true when it has.
         */
        RE_STD_CONSTEXPR
        bool at_end() const RE_STD_NOEXCEPT
        {
            return m_at_end;
        }

        /**
         * @brief Returns the current chunk.
         *
         * @return a subrange from the chunk's start to its end.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return reference(m_chunk_start,
                             m_chunk_end);
        }

        /**
         * @brief Moves to the next chunk: past the delimiter after this one, or
         *        to the end if this one was last.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            sentinel_t<View> base_end = re_std::end(m_parent->m_range());
            // no delimiter after this chunk: it is the last
            if (m_chunk_end == base_end)
            {
                m_at_end = true;
            }
            else
            {
                m_chunk_start = m_chunk_end;
                // skip the delimiter element
                ++m_chunk_start;
                m_find_chunk_end();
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
         * @brief Moves back to the previous chunk.
         *
         * @note From the end, it clears the end flag: the cached chunk is
         *       already the last one. Otherwise the previous chunk ends at the
         *       delimiter before this one, and starts after the delimiter
         *       before that, or at the first position.
         *
         * @note It compiles only where the underlying iterator can step back,
         *       and must not be called at the first chunk.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            // from past the last chunk: back onto it
            if (m_at_end)
            {
                m_at_end = false;

                return *this;
            }

            // the previous chunk's end is one position before our
            // chunk_start (at the delimiter).
            iterator_t<View> new_chunk_end = m_chunk_start;
            --new_chunk_end;

            // walk back from the delimiter to find the previous
            // chunk's start: either at base_begin, or just past
            // a second delimiter.
            m_chunk_start = new_chunk_end;
            m_chunk_end   = new_chunk_end;
            m_find_chunk_start();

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
            return ( ( (m_at_end) &&
                       (_rhs.m_at_end) ) ||
                     ( (!m_at_end)       &&
                       (!_rhs.m_at_end)  &&
                       (m_chunk_start == _rhs.m_chunk_start) ) );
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
        /**
         * @brief Walks the chunk's start back to the delimiter before it, or to
         *        the underlying view's first position.
         */
        void m_find_chunk_start()
        {
            while (m_chunk_start != m_base_begin)
            {
                iterator_t<View> prev = m_chunk_start;
                --prev;
                // the delimiter before the chunk
                if (*prev == m_parent->m_delim)
                {
                    break;
                }
                m_chunk_start = prev;
            }

            return;
        }

        /**
         * @brief Scans from the chunk's start to the next delimiter, or to the
         *        underlying end, and keeps where the chunk ends.
         */
        void m_find_chunk_end()
        {
            sentinel_t<View> base_end = re_std::end(m_parent->m_range());
            m_chunk_end = m_chunk_start;
            // scan to the next delimiter or the underlying end
            while ( (m_chunk_end != base_end) &&
                    (!(*m_chunk_end == m_parent->m_delim)) )
            {
                ++m_chunk_end;
            }

            return;
        }

        iterator_t<View> m_chunk_start;
        iterator_t<View> m_chunk_end;
        // the first position, where operator-- stops
        iterator_t<View>  m_base_begin;
        bool              m_at_end;
        split_view const* m_parent;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: the split_view's sentinel, which the iterator meets at the end.
    class sentinel
    {
    public:
        /**
         * @brief Constructs the sentinel, which holds nothing.
         */
        RE_STD_CONSTEXPR
        sentinel()
        {}

        /**
         * @brief Tests whether the iterator has passed the last chunk.
         *
         * @param[in] _it  the iterator.
         * @return true when it has.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _it,
            sentinel const&
        )
        {
            return _it.at_end();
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
    split_view()
        : m_base(),
          m_delim()
    {}

    /**
     * @brief Constructs the view that splits _base at each element equal to
     *        _delim.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _delim  the delimiter.
     */
    RE_STD_CONSTEXPR
    split_view(
        View  _base,
        Delim _delim
    )
        : m_base(static_cast<View&&>(_base)),
          m_delim(static_cast<Delim&&>(_delim))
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
     * @brief Returns the stored delimiter.
     *
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    Delim const& delim() const RE_STD_NOEXCEPT
    {
        return m_delim;
    }

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first chunk.
     */
    iterator begin() const
    {
        return iterator(this,
                        re_std::begin(m_range()),
                        re_std::begin(m_range()));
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
        return iterator(this,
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

    View  m_base;
    Delim m_delim;
};


//==============================================================================
// 2.  SPLIT_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// split_closure
//   struct: the closure views::split(_delim) returns, holding the delimiter for
// a pipe.
template<typename Delim>
struct split_closure : range_adaptor_closure<split_closure<Delim> >
{
    /**
     * @brief Constructs the closure with a value-initialized delimiter.
     */
    RE_STD_CONSTEXPR
    split_closure()
        : m_delim()
    {}

    /**
     * @brief Constructs the closure holding _d.
     *
     * @param[in] _d  the delimiter.
     */
    RE_STD_CONSTEXPR explicit
    split_closure(
        Delim _d
    )
        : m_delim(static_cast<Delim&&>(_d))
    {}

    /**
     * @brief Splits _r at each element equal to the held delimiter.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a split_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    split_view<typename internal::all_dispatch<R>::type, Delim> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return split_view<view_type, Delim>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_delim
        );
    }

    Delim m_delim;
};

}  // internal


//==============================================================================
// 3.  VIEWS::SPLIT
//==============================================================================

namespace views
{
    /**
     * @brief Splits _r at each element equal to _delim, as views::split does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _delim  the delimiter.
     * @return a split_view over _r.
     */
    template<typename R,
             typename Delim>
    RE_STD_CONSTEXPR_INLINE
    split_view<typename internal::all_dispatch<R>::type,
               typename decay<Delim>::type>
    split(
        R&&     _r,
        Delim&& _delim
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Delim>::type delim_type;

        return split_view<view_type, delim_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Delim&&>(_delim)
        );
    }

    /**
     * @brief Binds _delim for a pipe: r | views::split(_delim) splits r at each
     *        element equal to _delim.
     *
     * @param[in] _delim  the delimiter.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename Delim>
    RE_STD_CONSTEXPR_INLINE
    internal::split_closure<typename decay<Delim>::type>
    split(
        Delim&& _delim
    )
    {
        return internal::split_closure<typename decay<Delim>::type>(
            static_cast<Delim&&>(_delim)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SPLIT_VIEW_HPP

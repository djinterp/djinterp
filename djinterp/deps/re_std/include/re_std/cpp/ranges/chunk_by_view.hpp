/*******************************************************************************
* re_std [ranges]                                              chunk_by_view.hpp
*
* chunk_by_view header:
*   Provides the C++23 predicate-driven chunking adaptor.
* chunk_by_view<V, Pred> partitions an underlying view V into
* subranges of consecutive elements such that within each subrange
* Pred(prev, cur) holds for every adjacent pair. A chunk boundary
* falls between consecutive elements (prev, cur) for which
* Pred(prev, cur) returns false. The last chunk may be of any size
* including 1.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator + sentinel.
*   - Forward-iterator-strength only. The chunk end is cached on ++
*     so operator* is O(1); chunk-end finding pays O(chunk-length)
*     per ++.
*   - Iterator carries a back-pointer to the parent to access the
*     predicate during chunk-end finding; not borrowed.
*   - Yields subranges by value (subrange is cheap — two iterators).
*
*   COLOCATED:
*   re_std::views::chunk_by(r, pred) — direct form.
*   re_std::views::chunk_by(pred)    — bound form for pipe syntax.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chunk_by_view and re_std::views::chunk_by,
* part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/chunk_by_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CHUNK_BY_VIEW
    -------------
    1.  Nested iterator
    2.  Nested sentinel
2.  CHUNK_BY_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    ---------------------------------------------
3.  VIEWS::CHUNK_BY
    ---------------
*/

#ifndef RE_STD_RANGES_CHUNK_BY_VIEW_HPP
#define RE_STD_RANGES_CHUNK_BY_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./common_range.hpp"               // common_range
#include "../type_traits/type_traits.hpp"   // decay, conditional, is_base_of
#include "../iterator/iterator_traits.hpp"  // iterator_traits,
                                            // bidirectional_iterator_tag
#include "./view_interface.hpp"         // view_interface
#include "./iterator_t.hpp"             // iterator_t
#include "./sentinel_t.hpp"             // sentinel_t
#include "./subrange.hpp"               // subrange, prev
#include "./movable_box.hpp"            // movable_box
#include "./all.hpp"                    // all_dispatch
#include "./range_adaptor_closure.hpp"  // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  CHUNK_BY_VIEW
//==============================================================================

// chunk_by_view<View, Pred>
//   class: groups adjacent elements of View whose pairwise
// predicate holds.
template<typename View,
         typename Pred>
class chunk_by_view : public view_interface<chunk_by_view<View, Pred> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // predicate_type
    //   type: the type of the predicate.
    typedef Pred predicate_type;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: holds (chunk_start, chunk_end, parent). Each chunk
    // is the maximal prefix from chunk_start where every adjacent
    // pair satisfies the predicate.
    class iterator
    {
    private:
        // bidi_clamp
        //   struct: the iterator category, clamped: a random-access or stronger
        // one comes out bidirectional, as a chunk_by iterator cannot jump.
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
            : m_start(),
              m_chunk_end(),
              m_base_begin(),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an iterator at the chunk that starts at _start, and
         *        finds where that chunk ends.
         *
         * @param[in] _parent  the chunk_by_view the iterator walks; it must
         *                     outlive the iterator.
         * @param[in] _start  the chunk's first position.
         * @param[in] _base_begin  the underlying view's first position, the
         *                         limit of walking back.
         */
        iterator(
            chunk_by_view const* _parent,
            iterator_t<View>     _start,
            iterator_t<View>     _base_begin
        )
            : m_start(_start),
              m_chunk_end(),
              m_base_begin(_base_begin),
              m_parent(_parent)
        {
            m_find_chunk_end();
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
         * @brief Returns the current chunk.
         *
         * @return a subrange from the chunk's start to its end.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return reference(m_start,
                             m_chunk_end);
        }

        /**
         * @brief Moves to the next chunk, and finds where it ends.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            m_start = m_chunk_end;
            m_find_chunk_end();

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
         * @brief Moves back to the previous chunk: walks back from this one's
         *        start while the predicate holds for each adjacent pair, to the
         *        first pair it rejects or to the first position.
         *
         * @note It compiles only where the underlying iterator can step back,
         *       and must not be called at the first chunk.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            // the previous chunk's end is exactly the current
            // m_start (since chunk boundaries are between adjacent
            // pairs where the predicate is false).
            iterator_t<View> new_chunk_end = m_start;

            // step back into the previous chunk's last element.
            --m_start;

            // walk back through the previous chunk: as long as
            // pred(*prev, *m_start) holds, prev is in the same chunk.
            while (m_start != m_base_begin)
            {
                iterator_t<View> prev = m_start;
                --prev;
                // a pair the predicate rejects: the previous chunk starts here
                if (!(*(m_parent->m_pred))(*prev,
                                           *m_start))
                {
                    // boundary between prev and m_start — m_start
                    // is the chunk start.
                    break;
                }

                m_start = prev;
            }

            m_chunk_end = new_chunk_end;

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
         * @brief Scans from the chunk's start for the first adjacent pair the
         *        predicate rejects, and keeps the second of the pair as the
         *        chunk's end, or the underlying end if there is none.
         */
        void m_find_chunk_end()
        {
            sentinel_t<View> base_end = re_std::end(m_parent->m_range());
            // at the underlying end there is no chunk to scan
            if (m_start == base_end)
            {
                m_chunk_end = m_start;

                return;
            }

            iterator_t<View> prev = m_start;
            iterator_t<View> cur  = m_start;
            ++cur;
            // walk on while adjacent pairs stay in one chunk
            while (cur != base_end)
            {
                // the first pair the predicate rejects ends the chunk
                if (!(*(m_parent->m_pred))(*prev,
                                           *cur))
                {
                    m_chunk_end = cur;

                    return;
                }

                prev = cur;
                ++cur;
            }
            // reached base_end
            m_chunk_end = cur;

            return;
        }

        iterator_t<View> m_start;
        iterator_t<View> m_chunk_end;
        // the first position, where operator-- stops
        iterator_t<View>     m_base_begin;
        chunk_by_view const* m_parent;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: the chunk_by_view's sentinel, which the iterator meets at the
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
    chunk_by_view()
        : m_base(),
          m_pred()
    {}

    /**
     * @brief Constructs the view that splits _base between each two adjacent
     *        elements _pred rejects.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _pred  the predicate two adjacent elements of one chunk
     *                   satisfy.
     */
    RE_STD_CONSTEXPR
    chunk_by_view(
        View _base,
        Pred _pred
    )
        : m_base(static_cast<View&&>(_base)),
          m_pred(static_cast<Pred&&>(_pred))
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
     * @brief Returns the stored predicate.
     *
     * @return a const reference to the predicate.
     */
    RE_STD_CONSTEXPR
    Pred const& pred() const RE_STD_NOEXCEPT
    {
        return *m_pred;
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
                        re_std::end(m_range()),
                        re_std::begin(m_range()));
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

    View                        m_base;
    internal::movable_box<Pred> m_pred;
};


//==============================================================================
// 2.  CHUNK_BY_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// chunk_by_closure
//   struct: the closure views::chunk_by(_pred) returns, holding the predicate
// for a pipe.
template<typename Pred>
struct chunk_by_closure : range_adaptor_closure<chunk_by_closure<Pred> >
{
    /**
     * @brief Constructs the closure with a value-initialized predicate.
     */
    RE_STD_CONSTEXPR
    chunk_by_closure()
        : m_pred()
    {}

    /**
     * @brief Constructs the closure holding _p.
     *
     * @param[in] _p  the predicate two adjacent elements of one chunk satisfy.
     */
    RE_STD_CONSTEXPR explicit
    chunk_by_closure(
        Pred _p
    )
        : m_pred(static_cast<Pred&&>(_p))
    {}

    /**
     * @brief Splits _r between each two adjacent elements the held predicate
     *        rejects.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a chunk_by_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    chunk_by_view<typename internal::all_dispatch<R>::type, Pred> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return chunk_by_view<view_type, Pred>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_pred
        );
    }

    Pred m_pred;
};

}  // internal


//==============================================================================
// 3.  VIEWS::CHUNK_BY
//==============================================================================

namespace views
{
    /**
     * @brief Splits _r between each two adjacent elements _pred rejects, as
     *        views::chunk_by does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _pred  the predicate two adjacent elements of one chunk
     *                   satisfy.
     * @return a chunk_by_view over _r.
     */
    template<typename R,
             typename Pred>
    RE_STD_CONSTEXPR_INLINE
    chunk_by_view<typename internal::all_dispatch<R>::type,
                  typename decay<Pred>::type>
    chunk_by(
        R&&    _r,
        Pred&& _pred
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Pred>::type pred_type;

        return chunk_by_view<view_type, pred_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Pred&&>(_pred)
        );
    }

    /**
     * @brief Binds _pred for a pipe: r | views::chunk_by(_pred) splits r
     *        between each two adjacent elements _pred rejects.
     *
     * @param[in] _pred  the predicate two adjacent elements of one chunk
     *                   satisfy.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename Pred>
    RE_STD_CONSTEXPR_INLINE
    internal::chunk_by_closure<typename decay<Pred>::type>
    chunk_by(
        Pred&& _pred
    )
    {
        return internal::chunk_by_closure<typename decay<Pred>::type>(
            static_cast<Pred&&>(_pred)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CHUNK_BY_VIEW_HPP

/*******************************************************************************
* re_std [ranges]                                                  join_view.hpp
*
* join_view header:
*   Provides the C++20 range-of-ranges flattening adaptor. join_view<V>
* presents the elements of every inner range of V concatenated in
* order. For V = vector<vector<int>>{{1,2},{3},{4,5}} the joined
* view yields 1, 2, 3, 4, 5.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator.
*   - The iterator carries (outer_iter, inner_iter) plus a back-pointer
*     to the parent join_view. For prvalue inner ranges, the
*     view holds a mutable non_propagating_cache used
*     to materialise the current inner range so iterators into it
*     remain valid for the duration of inner iteration.
*
*   SCOPE LIMITATIONS RELATIVE TO C++20:
*   - Both lvalue-reference and prvalue inner ranges are
*     supported. Tag-dispatched m_current_inner switches between direct-
*     access (reference) and cache-materialisation (prvalue) paths.
*   - Iterator category is clamped at most to forward_iterator_tag.
*     C++20 allows bidirectional under specific conditions (both
*     outer and inner bidirectional, common_range on both, plus
*     non-empty handling) but the implementation effort dwarfs the
*     forward case and is deferred to a later phase.
*   - Concurrent iteration: the prvalue-cache lives on the view
*     (mutable). Multiple concurrent iterators over a prvalue-inner
*     join_view will clobber each other's view of the cache —
*     consistent with the C++20 spec, which treats join_view as
*     non-multi-pass for prvalue inners regardless of underlying.
*
*   COLOCATED:
*   re_std::views::join(r).
*
* HOW TO USE
* ----------
*   Include this header for re_std::join_view, re_std::views::join_fn and
* re_std::views::join, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/join_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  JOIN_VIEW
    ---------
    1.  Nested iterator
    2.  Nested sentinel
2.  VIEWS::JOIN
    -----------
*/

#ifndef RE_STD_RANGES_JOIN_VIEW_HPP
#define RE_STD_RANGES_JOIN_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./common_range.hpp"              // common_range
#include "../type_traits/type_traits.hpp"  // remove_reference, conditional,
                                            // is_lvalue_reference,
                                            // is_rvalue_reference, is_base_of
#include "../iterator/iterator_traits.hpp"  // iterator_traits,
                                            // bidirectional_iterator_tag
#include "./view_interface.hpp"         // view_interface
#include "./iterator_t.hpp"             // iterator_t
#include "./sentinel_t.hpp"             // sentinel_t
#include "./range_reference_t.hpp"      // range_reference_t
#include "./non_propagating_cache.hpp"  // non_propagating_cache
#include "./all.hpp"                    // all_dispatch
#include "./range_adaptor_closure.hpp"  // range_adaptor_closure

namespace re_std
{


//==============================================================================
// 1.  JOIN_VIEW
//==============================================================================

// join_view<View>
//   class: flattens a range-of-ranges View by one level. View's
// reference type must be an lvalue reference (see banner).
template<typename View>
class join_view : public view_interface<join_view<View> >
{
private:
    // inner_range
    //   type: the inner range type: what the outer iterator gives, references
    // removed.
    typedef typename remove_reference<
                          range_reference_t<View>
                      >::type inner_range;

    // outer_reference
    //   type: what dereferencing the outer iterator gives: an inner range.
    typedef typename iterator_traits<
                          iterator_t<View>
                      >::reference                         outer_reference;

    // is_ref_inner_t
    //   tag: true_type when the outer reference is a reference (so
    // the inner range can be reached directly via *m_outer); false_type
    // for prvalue inners (which need to be materialised into the
    // mutable m_inner_cache below).
    typedef typename conditional<
                          ( (is_lvalue_reference<outer_reference>::value) ||
                            (is_rvalue_reference<outer_reference>::value) ),
                          true_type,
                          false_type
                      >::type is_ref_inner_t;

public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // 1.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: pairs an outer iterator with the current inner
    // iterator. operator++ advances the inner; when the inner
    // exhausts the outer advances and the search for the next
    // non-empty inner runs.
    class iterator
    {
    private:
        // bidi_clamp
        //   struct: the iterator category, clamped: a random-access or stronger
        // one comes out bidirectional. The inner range's category limits it
        // further, in iterator_category.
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
                          >::type iterator_category;

        // value_type
        //   type: the type of an element.
        typedef typename iterator_traits<
                              iterator_t<inner_range>
                          >::value_type                         value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<inner_range>
                          >::difference_type                    difference_type;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef typename iterator_traits<
                              iterator_t<inner_range>
                          >::reference                          reference;

        // pointer
        //   type: what operator-> gives.
        typedef typename iterator_traits<
                              iterator_t<inner_range>
                          >::pointer                            pointer;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_outer(),
              m_inner(),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an iterator at the first element of _parent's first
         *        non-empty inner range.
         *
         * @note It skips the empty inner ranges itself, by m_satisfy(), before
         *       begin() hands it out.
         *
         * @param[in] _parent  the join_view the iterator walks; it must outlive
         *                     the iterator.
         */
        iterator(
            join_view const* _parent
        )
            : m_outer(re_std::begin(_parent->m_range())),
              m_inner(),
              m_parent(_parent)
        {
            m_satisfy();
        }

        /**
         * @brief Constructs an iterator at the end of the outer range.
         *
         * @param[in] _parent  the view the iterator walks; it must outlive the
         *                     iterator.
         */
        iterator(
            join_view const* _parent,
            true_type
        )
            : m_outer(re_std::end(_parent->m_range())),
              m_inner(),
              m_parent(_parent)
        {}

        /**
         * @brief Returns the element of the current inner range.
         *
         * @return the current element.
         */
        RE_STD_CONSTEXPR
        reference operator*() const
        {
            return *m_inner;
        }

        /**
         * @brief Advances in the inner range, and at its end moves to the next
         *        non-empty inner range.
         *
         * @note It reads the inner range through m_current_inner(), so a cached
         *       inner range is not rebuilt in the middle of it, which would
         *       invalidate the inner iterator.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            inner_range& inner = m_current_inner(is_ref_inner_t());
            ++m_inner;
            // the inner range is spent: move to the next non-empty one
            if (m_inner == re_std::end(inner))
            {
                ++m_outer;
                m_satisfy();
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
         * @brief Moves back to the previous element.
         *
         * @note From the end, or from an inner range's first element, it backs
         *       up to the last element of the previous non-empty inner range;
         *       otherwise one inner element back.
         *
         * @note It compiles only where the outer and inner iterators can step
         *       back and the outer range is a common_range, and must not be
         *       called at the first element.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            sentinel_t<View> outer_end = re_std::end(m_parent->m_range());

            // case (a): past-end. Back up.
            if (m_outer == outer_end)
            {
                m_back_up_to_non_empty();

                return *this;
            }

            // case (b): at begin of current inner.
            inner_range& inner = m_current_inner(is_ref_inner_t());
            // at an inner range's start: back to the previous non-empty one
            if (m_inner == re_std::begin(inner))
            {
                m_back_up_to_non_empty();

                return *this;
            }

            // case (c): general retreat within current inner.
            --m_inner;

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
         * @brief Returns the position in the outer range. A diagnostic
         *        accessor.
         *
         * @return the outer iterator.
         */
        RE_STD_CONSTEXPR
        iterator_t<View> outer_base() const
        {
            return m_outer;
        }

        /**
         * @brief Returns the position in the current inner range. A diagnostic
         *        accessor.
         *
         * @return the inner iterator.
         */
        RE_STD_CONSTEXPR
        iterator_t<inner_range> inner_base() const
        {
            return m_inner;
        }

        /**
         * @brief Compares two iterators: equal when their outer positions are,
         *        and, short of the outer end, their inner positions too.
         *
         * @param[in] _rhs  the iterator to compare with.
         * @return true when both refer to the same element, or both are at the
         *         end.
         */
        RE_STD_CONSTEXPR
        bool operator==(
            iterator const& _rhs
        ) const
        {
            return ( (m_outer == _rhs.m_outer) &&
                     ( (m_parent == RE_STD_NULLPTR)                   ||
                       (m_outer == re_std::end(m_parent->m_range()))  ||
                       (m_inner == _rhs.m_inner) ) );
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
         * @brief Steps the outer iterator back to the nearest inner range that
         *        is not empty, and sets the inner iterator to its last element.
         *
         * @note A cached inner range is rebuilt at each step. The outer
         *       iterator must not be at the first position; from the end it
         *       takes the end, and this function makes the first step back.
         */
        void m_back_up_to_non_empty()
        {
            // step back through outers, skipping empty inners.
            while (true)
            {
                --m_outer;
                m_materialize_inner(is_ref_inner_t());
                inner_range& inner = m_current_inner(is_ref_inner_t());
                iterator_t<inner_range> inner_begin = re_std::begin(inner);
                iterator_t<inner_range> inner_end   = re_std::end(inner);
                // a non-empty inner range: stand at its last element
                if (inner_begin != inner_end)
                {
                    // non-empty — position at last element.
                    m_inner = inner_end;
                    --m_inner;

                    return;
                }

                // else: empty inner — continue backing up. The
                // caller is responsible for not letting us run off
                // the front of the outer range.
            }

            return;
        }

        /**
         * @brief Does nothing: the inner ranges are references, alive in the
         *        outer range.
         */
        void m_materialize_inner(
            true_type
        ) const
        {
            // no-op

            return;
        }

        /**
         * @brief Caches the inner range the outer iterator gives, a temporary,
         *        in the view.
         *
         * @note Called only when the outer iterator moves; otherwise the inner
         *       iterator into the cache would be invalidated.
         */
        void m_materialize_inner(
            false_type
        ) const
        {
            m_parent->m_inner_cache.emplace_deref(*m_outer);

            return;
        }

        /**
         * @brief Returns the current inner range, a reference the outer
         *        iterator gives.
         *
         * @return *m_outer.
         */
        inner_range& m_current_inner(
            true_type
        ) const
        {
            return *m_outer;
        }

        /**
         * @brief Returns the current inner range from the cache, which
         *        m_materialize_inner() has filled.
         *
         * @return the cached inner range.
         */
        inner_range& m_current_inner(
            false_type
        ) const
        {
            return *(m_parent->m_inner_cache);
        }

        /**
         * @brief Moves the outer iterator past empty inner ranges, and sets the
         *        inner iterator to the first element of the first non-empty
         *        one.
         *
         * @note If none is left, the outer iterator ends at the outer end and
         *       the inner one is not used. A cached inner range is rebuilt at
         *       each outer step.
         */
        void m_satisfy()
        {
            sentinel_t<View> outer_end = re_std::end(m_parent->m_range());
            // walk the outer range to the first non-empty inner range
            while (m_outer != outer_end)
            {
                m_materialize_inner(is_ref_inner_t());
                inner_range& inner = m_current_inner(is_ref_inner_t());
                m_inner = re_std::begin(inner);
                // this inner range has an element: stop here
                if (m_inner != re_std::end(inner))
                {
                    return;
                }

                ++m_outer;
            }

            return;
        }

        iterator_t<View>        m_outer;
        iterator_t<inner_range> m_inner;
        join_view const*        m_parent;
    };

    // 1.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: wraps the outer end. Iterator-vs-sentinel comparison
    // checks only the outer position; the inner iterator is
    // irrelevant at the end.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        RE_STD_CONSTEXPR
        sentinel()
            : m_outer_end()
        {}

        /**
         * @brief Constructs a sentinel at the underlying range's end.
         *
         * @param[in] _e  the outer range's sentinel.
         */
        RE_STD_CONSTEXPR explicit
        sentinel(
            sentinel_t<View> _e
        )
            : m_outer_end(_e)
        {}

        /**
         * @brief Returns the underlying sentinel.
         *
         * @return a copy of the underlying sentinel.
         */
        RE_STD_CONSTEXPR
        sentinel_t<View> base() const
        {
            return m_outer_end;
        }

        /**
         * @brief Tests whether the iterator has reached the end of the outer
         *        range.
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
            return (_it.outer_base() == _s.m_outer_end);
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
         * @brief Tests whether the iterator has reached the end of the outer
         *        range.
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
        sentinel_t<View> m_outer_end;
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
    join_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view that joins the inner ranges of _base.
     *
     * @param[in] _base  the view of ranges to join.
     */
    RE_STD_CONSTEXPR
    join_view(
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
     * @brief Returns an iterator to the first element of the first non-empty
     *        inner range.
     *
     * @return that iterator, or the end.
     */
    iterator begin() const
    {
        return iterator(this);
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
        return sentinel(re_std::end(m_range()));
    }

    View m_base;

    // m_inner_cache
    //   variable: mutable cache for prvalue inner ranges. Unused (left
    // empty) for the reference-inner case. Mutable so that const
    // iterators (via const join_view* back-pointer) can populate it.
    mutable internal::non_propagating_cache<inner_range> m_inner_cache;
};


//==============================================================================
// 2.  VIEWS::JOIN
//==============================================================================

namespace views
{
    // join_fn
    //   class: closure-fn for join. Pipe-able via the
    // range_adaptor_closure base.
    struct join_fn : range_adaptor_closure<join_fn>
    {
        /**
         * @brief Joins the inner ranges of _r, as views::join does.
         *
         * @param[in] _r  the range of ranges: a view, or a range views::all can
         *                wrap.
         * @return a join_view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        join_view<typename internal::all_dispatch<R>::type> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;

            return join_view<view_type>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r))
            );
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR join_fn join = join_fn();
#else
    static RE_STD_CONSTEXPR join_fn join = join_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_JOIN_VIEW_HPP

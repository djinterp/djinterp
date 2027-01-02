/*******************************************************************************
* re_std [ranges]                                                filter_view.hpp
*
* filter_view header:
*   Provides the C++20 lazy-filtering adaptor. filter_view<V, Pred>
* presents the elements of an underlying view V for which Pred
* returns true, lazily — Pred is invoked during iteration, not at
* view construction.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom iterator class.
*   - Pred is stored by value (move-construction required), same
*     simplification as transform_view's function storage.
*   - The iterator holds a back-pointer to its parent filter_view
*     so dereferencing can re-invoke Pred during traversal. As a
*     consequence filter_view::iterator does not satisfy
*     borrowed_range — outliving the parent dangles.
*   - begin() is lazily cached: the first call scans forward from
*     re_std::begin(base) until Pred returns true, and subsequent
*     calls return the cached iterator. The cache is mutable so
*     begin() can be const-callable.
*   - Iterator category is clamped to at-most bidirectional. C++20
*     allows random_access_iterator_tag on the underlying iterator
*     but filter_view's iterator can NEVER be random-access because
*     +n and -n cannot skip through unknown-count failed predicate
*     evaluations in O(1).
*
*   COLOCATED:
*   re_std::views::filter(r, pred).
*
* HOW TO USE
* ----------
*   Include this header for re_std::filter_view and re_std::views::filter, part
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
* path:      /include/re_std/cpp/ranges/filter_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: ITERATOR-CATEGORY CLAMP
    ---------------------------------
2.  FILTER_VIEW
    -----------
    1.  Nested iterator
    2.  Nested sentinel
3.  FILTER_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    -------------------------------------------
4.  VIEWS::FILTER
    -------------
*/

#ifndef RE_STD_RANGES_FILTER_VIEW_HPP
#define RE_STD_RANGES_FILTER_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./non_propagating_cache.hpp"      // non_propagating_cache
#include "./common_range.hpp"               // common_range
#include "../type_traits/type_traits.hpp"   // conditional, is_base_of, decay
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./movable_box.hpp"                // movable_box
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: ITERATOR-CATEGORY CLAMP
//==============================================================================

namespace internal
{

// filter_iter_cat
//   trait: clamps the underlying iterator_category to at-most
// bidirectional. filter_view's iterator can be bidirectional when
// the underlying iterator is — operator-- scans backward past
// failing elements until one passes — but it can never be
// random-access regardless of the underlying.
template<typename UnderlyingCat>
struct filter_iter_cat
{
    // type
    //   type: the category the underlying one gives a filter iterator: input,
    // forward and output unchanged; bidirectional and stronger, bidirectional.
    typedef typename conditional<
                         is_base_of<bidirectional_iterator_tag,
                                    UnderlyingCat>::value,
                         bidirectional_iterator_tag,
                         UnderlyingCat
                     >::type type;
};

}  // internal


//==============================================================================
// 2.  FILTER_VIEW
//==============================================================================

// filter_view<View, Pred>
//   class: lazy filter of View by predicate Pred. Only elements
// satisfying Pred(*it) appear in the resulting view.
template<typename View,
         typename Pred>
class filter_view : public view_interface<filter_view<View, Pred> >
{
public:
    // base_view
    //   type: the type of the view filtered.
    typedef View base_view;

    // predicate_type
    //   type: the type of the predicate.
    typedef Pred predicate_type;

    // 2.1  Nested iterator
    //--------------------------------------------------------------------------
    // iterator
    //   class: wraps iterator_t<View> + parent back-pointer.
    // operator++ scans forward past failing elements; operator--
    // scans backward past failing elements (bidi only).
    class iterator
    {
    public:
        // iterator_category
        //   type: the iterator's category tag.
        typedef typename internal::filter_iter_cat<
                    typename iterator_traits<
                                  iterator_t<View>
                              >::iterator_category
                >::type                            iterator_category;

        // value_type
        //   type: the type of an element.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::value_type            value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::difference_type       difference_type;

        // pointer
        //   type: what operator-> gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::pointer               pointer;

        // reference
        //   type: what dereferencing an iterator gives.
        typedef typename iterator_traits<
                              iterator_t<View>
                          >::reference             reference;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        RE_STD_CONSTEXPR
        iterator()
            : m_it(),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs an iterator at _it in _parent's underlying view.
         *
         * @param[in] _parent  the filter_view the iterator walks; it must
         *                     outlive the iterator.
         * @param[in] _it  the position in the underlying view: an element the
         *                 predicate accepts, or the end.
         */
        RE_STD_CONSTEXPR
        iterator(
            filter_view const* _parent,
            iterator_t<View>   _it
        )
            : m_it(_it),
              m_parent(_parent)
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
         * @brief Advances past the current element, then on to the next one the
         *        predicate accepts, or to the underlying end.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            sentinel_t<View> e = re_std::end(m_parent->m_range());
            ++m_it;
            // skip the elements the predicate rejects
            while ( (m_it != e) &&
                    (!(*(m_parent->m_pred))(*m_it)) )
            {
                ++m_it;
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
         * @brief Moves back to the previous element the predicate accepts.
         *
         * @note The underlying view's first element is a hard limit: calling it
         *       where no earlier element is accepted is undefined behaviour, as
         *       in C++20.
         *
         * @return *this.
         */
        iterator& operator--()
        {
            // step back until the predicate accepts
            do
            {
                --m_it;
            } while (!(*(m_parent->m_pred))(*m_it));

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
        iterator_t<View>   m_it;
        filter_view const* m_parent;
    };

    // 2.2  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: the end of a filter_view: the underlying view's sentinel,
    // compared with an iterator's position.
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
    filter_view()
        : m_base(),
          m_pred(),
          m_cache()
    {}

    /**
     * @brief Constructs the view over _base, keeping the elements _pred
     *        accepts.
     *
     * @param[in] _base  the view to filter.
     * @param[in] _pred  the predicate an element must satisfy to appear.
     */
    RE_STD_CONSTEXPR
    filter_view(
        View _base,
        Pred _pred
    )
        : m_base(static_cast<View&&>(_base)),
          m_pred(static_cast<Pred&&>(_pred)),
          m_cache()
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
     * @brief Returns the stored predicate. A non-standard accessor, for
     *        diagnostic and introspective code.
     *
     * @return a const reference to the predicate.
     */
    RE_STD_CONSTEXPR
    Pred const& pred() const RE_STD_NOEXCEPT
    {
        return *m_pred;
    }

    /**
     * @brief Returns the cached "first accepted element" iterator, populating
     *        the cache on the first call.
     *
     * @return an iterator to the first element the predicate accepts, or the
     *         end.
     */
    iterator begin() const
    {
        m_find_first();

        return iterator(this,
                        *m_cache);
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
        return iterator(this,
                        re_std::end(m_range()));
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

    /**
     * @brief Scans the underlying view for its first element the predicate
     *        accepts, and caches the position.
     */
    void m_find_first() const
    {
        // the position is already cached
        if (m_cache.has_value())
        {
            return;
        }

        iterator_t<View> it = re_std::begin(m_range());
        sentinel_t<View> e  = re_std::end(m_range());
        // skip the elements the predicate rejects
        while ( (it != e) &&
                (!(*m_pred)(*it)) )
        {
            ++it;
        }
        m_cache.emplace_deref(it);

        return;
    }

    View                        m_base;
    internal::movable_box<Pred> m_pred;

    // m_cache
    //   variable: the position begin() found. Mutable, so that begin() const
    // can fill it; it does not travel with a copy of the view, whose base may
    // hold its elements in itself.
    mutable internal::non_propagating_cache<iterator_t<View> > m_cache;
};


//==============================================================================
// 3.  FILTER_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// filter_closure
//   class: the bound form of views::filter. Holds a predicate
// and, when invoked, constructs a filter_view directly.
template<typename Pred>
struct filter_closure : range_adaptor_closure<filter_closure<Pred> >
{
    /**
     * @brief Constructs the closure with a value-initialized predicate.
     */
    RE_STD_CONSTEXPR
    filter_closure()
        : m_pred()
    {}

    /**
     * @brief Constructs the closure holding _p.
     *
     * @param[in] _p  the predicate to filter by.
     */
    RE_STD_CONSTEXPR explicit
    filter_closure(
        Pred _p
    )
        : m_pred(static_cast<Pred&&>(_p))
    {}

    /**
     * @brief Filters _r by the held predicate.
     *
     * @param[in] _r  the range to filter: a view, or a range views::all can
     *                wrap.
     * @return a filter_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    filter_view<typename internal::all_dispatch<R>::type, Pred> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return filter_view<view_type, Pred>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_pred
        );
    }

    Pred m_pred;
};

}  // internal


//==============================================================================
// 4.  VIEWS::FILTER
//==============================================================================

namespace views
{
    /**
     * @brief Filters _r by _pred, lazily: the predicate runs as the view is
     *        walked.
     *
     * @param[in] _r  the range to filter: a view, or a range views::all can
     *                wrap.
     * @param[in] _pred  the predicate an element must satisfy to appear.
     * @return a filter_view over _r.
     */
    template<typename R,
             typename Pred>
    RE_STD_CONSTEXPR_INLINE
    filter_view<typename internal::all_dispatch<R>::type,
                typename decay<Pred>::type>
    filter(
        R&&    _r,
        Pred&& _pred
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Pred>::type pred_type;

        return filter_view<view_type, pred_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Pred&&>(_pred)
        );
    }

    /**
     * @brief Binds _pred for a pipe: r | views::filter(_pred) filters r.
     *
     * @param[in] _pred  the predicate an element must satisfy to appear.
     * @return a closure that filters the range it is applied to.
     */
    template<typename Pred>
    RE_STD_CONSTEXPR_INLINE
    internal::filter_closure<typename decay<Pred>::type>
    filter(
        Pred&& _pred
    )
    {
        return internal::filter_closure<typename decay<Pred>::type>(
            static_cast<Pred&&>(_pred)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_FILTER_VIEW_HPP

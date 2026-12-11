/*******************************************************************************
* djinterp [re_std]                                                take_view.hpp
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
*   Include this header for re_std::take_view, re_std::base_view, re_std::take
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
* path:      /inc/re_std/cpp/ranges/take_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.11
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
    RE_STD_CONSTEXPR_CPP14
    iterator begin()
    {
        return iterator(re_std::begin(m_base),
                        m_count);
    }

    /**
     * @brief Returns a sentinel holding the underlying view's end.
     *
     * @return the sentinel.
     */
    RE_STD_CONSTEXPR_CPP14
    sentinel end()
    {
        return sentinel(re_std::end(m_base));
    }

private:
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

/*******************************************************************************
* re_std [ranges]                                                  drop_view.hpp
*
* drop_view header:
*   Provides the C++20 suffix adaptor. drop_view<V> skips the first N
* elements of an underlying view V and presents the remainder. The
* skip is computed lazily on the first call to begin() and cached for
* subsequent calls (the C++20 spec mandates this caching to keep
* begin() amortised-O(1) on forward and stronger ranges).
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface.
*   - The first-call cache is conditional: for random-access ranges,
*     begin() does begin+n in O(1) and no caching is needed. For
*     forward / bidirectional / input ranges, begin() advances the
*     underlying iterator N times on its first call, stores the
*     result in a mutable cache, and returns the cached value on
*     subsequent calls. The cache uses a small optional-style
*     wrapper rather than std::optional (not yet shipped in re_std).
*   - For input-only ranges, drop_view is single-pass: the cached
*     iterator can be used at most once for iteration. This matches
*     the C++20 contract.
*
*   COLOCATED:
*   re_std::views::drop(r, n).
*
* HOW TO USE
* ----------
*   Include this header for re_std::drop_view and re_std::views::drop, part of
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
* path:      /include/re_std/cpp/ranges/drop_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DROP_VIEW
    ---------
2.  DROP_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    -----------------------------------------
3.  VIEWS::DROP
    -----------
*/

#ifndef RE_STD_RANGES_DROP_VIEW_HPP
#define RE_STD_RANGES_DROP_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./non_propagating_cache.hpp"      // non_propagating_cache
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/advance.hpp"          // advance
#include "../utility/declval.hpp"           // declval
#include "./view_interface.hpp"             // view_interface
#include "./iterator_t.hpp"                 // iterator_t
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./all.hpp"                        // all_dispatch
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  DROP_VIEW
//==============================================================================

// drop_view<View>
//   class: presents View with the first N elements skipped. begin()
// advances the underlying iterator N times (or to the end, whichever
// comes first) and caches the result.
template<typename View>
class drop_view : public view_interface<drop_view<View> >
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

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    drop_view()
        : m_base(),
          m_count(0),
          m_cache()
    {}

    /**
     * @brief Constructs the view of _base without its first _n elements.
     *
     * @param[in] _base  the view to drop from.
     * @param[in] _n  the number of elements to drop; not negative.
     */
    RE_STD_CONSTEXPR
    drop_view(
        View            _base,
        difference_type _n
    )
        : m_base(static_cast<View&&>(_base)),
          m_count(_n),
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
     * @brief Returns the underlying view's begin advanced by the count, or its
     *        end if that comes first.
     *
     * @note The first call computes the position and caches it; later calls
     *       return the cached one.
     *
     * @return an iterator to the first element not dropped.
     */
    iterator_t<View> begin() const
    {
        // the first call works out the position; later ones reuse it
        if (!m_cache.has_value())
        {
            iterator_t<View> it = re_std::begin(m_range());
            sentinel_t<View> e  = re_std::end(m_range());
            difference_type   n  = m_count;
            // drop up to the count, stopping at the end
            while ( (n > 0) &&
                    (it != e) )
            {
                ++it;
                --n;
            }
            m_cache.emplace_deref(it);
        }

        return *m_cache;
    }

    /**
     * @brief Returns the underlying view's end.
     *
     * @return the underlying end.
     */
    sentinel_t<View> end() const
    {
        return re_std::end(m_range());
    }

    /**
     * @brief Returns the underlying view's size less the count, or 0 if that is
     *        negative.
     *
     * @note It exists only where the underlying view is sized: its return type
     *       names re_std::size.
     *
     * @return the number of elements left.
     */
    template<typename Base = View>
    RE_STD_CONSTEXPR_CPP14
    auto size() const -> decltype(re_std::size(re_std::declval<Base&>()))
    {
        typedef decltype(re_std::size(m_range())) size_type;
        size_type s = re_std::size(m_range());
        size_type n = static_cast<size_type>(m_count);

        return (s > n) ? (s - n) : static_cast<size_type>(0);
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

    View            m_base;
    difference_type m_count;

    // m_cache
    //   variable: the position begin() found. Mutable, so that begin() const
    // can fill it; it does not travel with a copy of the view, whose base may
    // hold its elements in itself.
    mutable internal::non_propagating_cache<iterator_t<View> > m_cache;
};


//==============================================================================
// 2.  DROP_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// drop_closure
//   class: the bound form of views::drop. Holds a count and, when
// invoked, constructs a drop_view directly.
template<typename N>
struct drop_closure : range_adaptor_closure<drop_closure<N> >
{
    /**
     * @brief Constructs the closure with a value-initialized count.
     */
    RE_STD_CONSTEXPR
    drop_closure()
        : m_count()
    {}

    /**
     * @brief Constructs the closure holding _n.
     *
     * @param[in] _n  the number of elements to drop.
     */
    RE_STD_CONSTEXPR explicit
    drop_closure(
        N _n
    )
        : m_count(_n)
    {}

    /**
     * @brief Drops the held count of elements from the front of _r.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a drop_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    drop_view<typename internal::all_dispatch<R>::type> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename iterator_traits<
                              iterator_t<typename remove_reference<R>::type>
                          >::difference_type             diff_type;

        return drop_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<diff_type>(m_count)
        );
    }

    N m_count;
};

}  // internal


//==============================================================================
// 3.  VIEWS::DROP
//==============================================================================

namespace views
{
    /**
     * @brief Drops the first _n elements of _r, as views::drop does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _n  the number of elements to drop; not negative.
     * @return a drop_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    drop_view<typename internal::all_dispatch<R>::type>
    drop(
        R&& _r,
        typename iterator_traits<
                     iterator_t<typename remove_reference<R>::type>
                 >::difference_type                                     _n
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return drop_view<view_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            _n
        );
    }

    /**
     * @brief Binds _n for a pipe: r | views::drop(_n) drops the first _n
     *        elements of r.
     *
     * @param[in] _n  the number of elements to drop.
     * @return a closure that drops from the range it is applied to.
     */
    template<typename N>
    RE_STD_CONSTEXPR_INLINE
    internal::drop_closure<typename decay<N>::type>
    drop(
        N&& _n
    )
    {
        return internal::drop_closure<typename decay<N>::type>(
            static_cast<N&&>(_n)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_DROP_VIEW_HPP

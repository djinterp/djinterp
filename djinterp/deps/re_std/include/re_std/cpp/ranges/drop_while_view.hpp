/*******************************************************************************
* re_std [ranges]                                            drop_while_view.hpp
*
* drop_while_view header:
*   Provides the C++20 predicate-suffix adaptor. drop_while_view<V, Pred>
* skips the prefix of V for which Pred returns true and presents the
* remainder. begin() returns iterator_t<V> directly (lazy-cached at
* the first element where Pred fails); end() returns sentinel_t<V>.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface.
*   - Same lazy-cache pattern as drop_view, with a predicate stopping
*     condition instead of a count. mutable cache + init-flag pair
*     since re_std::optional is not yet shipped.
*   - Note that drop_while_view, unlike take_while_view, IS naturally
*     a common-range candidate when V is itself common — begin and
*     end both return iterator/sentinel types directly from V.
*
*   COLOCATED:
*   re_std::views::drop_while(r, pred).
*
* HOW TO USE
* ----------
*   Include this header for re_std::drop_while_view and
* re_std::views::drop_while, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/drop_while_view.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DROP_WHILE_VIEW
    ---------------
2.  DROP_WHILE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    -----------------------------------------------
3.  VIEWS::DROP_WHILE
    -----------------
*/

#ifndef RE_STD_RANGES_DROP_WHILE_VIEW_HPP
#define RE_STD_RANGES_DROP_WHILE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./non_propagating_cache.hpp"     // non_propagating_cache
#include "../type_traits/type_traits.hpp"  // decay
#include "../utility/declval.hpp"          // declval
#include "./view_interface.hpp"            // view_interface
#include "./iterator_t.hpp"                // iterator_t
#include "./sentinel_t.hpp"                // sentinel_t
#include "./movable_box.hpp"               // movable_box
#include "./all.hpp"                       // all_dispatch
#include "./range_adaptor_closure.hpp"     // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  DROP_WHILE_VIEW
//==============================================================================

// drop_while_view<View, Pred>
//   class: skips elements at the front of View as long as Pred
// returns true; the first false-result element is the new begin().
template<typename View,
         typename Pred>
class drop_while_view : public view_interface<drop_while_view<View, Pred> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // predicate_type
    //   type: the type of the predicate.
    typedef Pred predicate_type;

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    drop_while_view()
        : m_base(),
          m_pred(),
          m_cache()
    {}

    /**
     * @brief Constructs the view of _base from its first element _pred rejects.
     *
     * @param[in] _base  the view to drop from.
     * @param[in] _pred  the predicate the dropped leading elements satisfy.
     */
    RE_STD_CONSTEXPR
    drop_while_view(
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
     * @brief Returns an iterator to the first element the predicate rejects.
     *
     * @note The first call scans for it and caches it; later calls return the
     *       cached iterator.
     *
     * @return that iterator, or the end if the predicate accepts every element.
     */
    iterator_t<View> begin() const
    {
        m_find_first_false();

        return *m_cache;
    }

    /**
     * @brief Returns the underlying view's end.
     *
     * @return the underlying end.
     */
    RE_STD_CONSTEXPR
    sentinel_t<View> end() const
    {
        return re_std::end(m_range());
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
     * @brief Scans the underlying view for its first element the predicate
     *        rejects, and caches the position.
     */
    void m_find_first_false() const
    {
        // the position is already cached
        if (m_cache.has_value())
        {
            return;
        }

        iterator_t<View> it = re_std::begin(m_range());
        sentinel_t<View> e  = re_std::end(m_range());
        // skip the leading elements the predicate accepts
        while ( (it != e) &&
                ((*m_pred)(*it)) )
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
// 2.  DROP_WHILE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// drop_while_closure
//   struct: the closure views::drop_while(_pred) returns, holding the predicate
// for a pipe.
template<typename Pred>
struct drop_while_closure : range_adaptor_closure<drop_while_closure<Pred> >
{
    /**
     * @brief Constructs the closure with a value-initialized predicate.
     */
    RE_STD_CONSTEXPR
    drop_while_closure()
        : m_pred()
    {}

    /**
     * @brief Constructs the closure holding _p.
     *
     * @param[in] _p  the predicate to drop by.
     */
    RE_STD_CONSTEXPR explicit
    drop_while_closure(
        Pred _p
    )
        : m_pred(static_cast<Pred&&>(_p))
    {}

    /**
     * @brief Drops the leading elements of _r the held predicate accepts.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a drop_while_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    drop_while_view<typename internal::all_dispatch<R>::type, Pred> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return drop_while_view<view_type, Pred>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_pred
        );
    }

    Pred m_pred;
};

}  // internal


//==============================================================================
// 3.  VIEWS::DROP_WHILE
//==============================================================================

namespace views
{
    /**
     * @brief Drops the leading elements of _r that _pred accepts, as
     *        views::drop_while does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _pred  the predicate the dropped elements satisfy.
     * @return a drop_while_view over _r.
     */
    template<typename R,
             typename Pred>
    RE_STD_CONSTEXPR_INLINE
    drop_while_view<typename internal::all_dispatch<R>::type,
                    typename decay<Pred>::type>
    drop_while(
        R&&    _r,
        Pred&& _pred
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Pred>::type pred_type;

        return drop_while_view<view_type, pred_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Pred&&>(_pred)
        );
    }

    /**
     * @brief Binds _pred for a pipe: r | views::drop_while(_pred) drops the
     *        leading elements of r it accepts.
     *
     * @param[in] _pred  the predicate the dropped elements satisfy.
     * @return a closure that drops from the range it is applied to.
     */
    template<typename Pred>
    RE_STD_CONSTEXPR_INLINE
    internal::drop_while_closure<typename decay<Pred>::type>
    drop_while(
        Pred&& _pred
    )
    {
        return internal::drop_while_closure<typename decay<Pred>::type>(
            static_cast<Pred&&>(_pred)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_DROP_WHILE_VIEW_HPP

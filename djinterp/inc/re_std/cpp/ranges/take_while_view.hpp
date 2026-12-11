/*******************************************************************************
* djinterp [re_std]                                          take_while_view.hpp
*
* take_while_view header:
*   Provides the C++20 predicate-prefix adaptor. take_while_view<V, Pred>
* presents the elements of V from the start up to (but not including)
* the first element for which Pred returns false.
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + custom sentinel (no custom
*     iterator).
*   - The iterator type is iterator_t<V> directly; the predicate is
*     checked inside the iterator-vs-sentinel comparison. Sentinel
*     holds a back-pointer to the parent take_while_view to invoke
*     the predicate during comparison.
*   - As a consequence take_while_view is NOT a common_range — its
*     end() returns the custom sentinel, not iterator_t<V>. Use
*     common_view to coerce for algorithms requiring iterator-pair
*     interfaces (common_view itself is deferred in re_std; for now
*     materialise via subrange or copy into a container).
*
*   COLOCATED:
*   re_std::views::take_while(r, pred).
*
* HOW TO USE
* ----------
*   Include this header for re_std::take_while_view, re_std::base_view,
* re_std::predicate_type and re_std::take_while, part of re_std's <ranges>; it
* needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/take_while_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TAKE_WHILE_VIEW
    ---------------
    1.  Nested sentinel
2.  TAKE_WHILE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
    -----------------------------------------------
3.  VIEWS::TAKE_WHILE
    -----------------
*/

#ifndef RE_STD_RANGES_TAKE_WHILE_VIEW_HPP
#define RE_STD_RANGES_TAKE_WHILE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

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
// 1.  TAKE_WHILE_VIEW
//==============================================================================

// take_while_view<View, Pred>
//   class: stops at the first element of View where Pred returns
// false. Begin = re_std::begin(base); end = custom sentinel.
template<typename View,
         typename Pred>
class take_while_view : public view_interface<take_while_view<View, Pred> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // predicate_type
    //   type: the type of the predicate.
    typedef Pred predicate_type;

    // 1.1  Nested sentinel
    //--------------------------------------------------------------------------
    // sentinel
    //   class: holds the underlying end sentinel and a back-pointer
    // to the parent take_while_view. Compares equal to iterator_t<View>
    // when either (a) the iterator has reached the underlying end,
    // or (b) the predicate returns false on *iter.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        RE_STD_CONSTEXPR
        sentinel()
            : m_end(),
              m_parent(RE_STD_NULLPTR)
        {}

        /**
         * @brief Constructs a sentinel at the underlying end, reading _p's
         *        predicate.
         *
         * @param[in] _e  the underlying view's sentinel.
         * @param[in] _p  the take_while_view whose predicate it reads.
         */
        RE_STD_CONSTEXPR
        sentinel(
            sentinel_t<View>       _e,
            take_while_view const* _p
        )
            : m_end(_e),
              m_parent(_p)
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
         * @brief Tests whether the iterator is at the end: at the underlying
         *        end, or at an element the predicate rejects.
         *
         * @note The underlying end is tested first, so the predicate never
         *       reads the end.
         *
         * @param[in] _it  the underlying iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at the end of the view.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            iterator_t<View> const& _it,
            sentinel const&         _s
        )
        {
            return ( (_it == _s.m_end) ||
                     (!((*(_s.m_parent->m_pred))(*_it))) );
        }

        /**
         * @brief Tests whether the iterator is short of the end.
         *
         * @param[in] _it  the underlying iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at an element the predicate
         *         accepts.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            iterator_t<View> const& _it,
            sentinel const&         _s
        )
        {
            return !(_it == _s);
        }

        /**
         * @brief Tests whether the iterator is at the end: at the underlying
         *        end, or at an element the predicate rejects.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the underlying iterator.
         * @return true when the iterator is at the end of the view.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            sentinel const&         _s,
            iterator_t<View> const& _it
        )
        {
            return (_it == _s);
        }

        /**
         * @brief Tests whether the iterator is short of the end.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _it  the underlying iterator.
         * @return true when the iterator is at an element the predicate
         *         accepts.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            sentinel const&         _s,
            iterator_t<View> const& _it
        )
        {
            return !(_it == _s);
        }

    private:
        sentinel_t<View>       m_end;
        take_while_view const* m_parent;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    take_while_view()
        : m_base(),
          m_pred()
    {}

    /**
     * @brief Constructs the view that keeps the leading elements of _base that
     *        _pred accepts.
     *
     * @param[in] _base  the view to adapt.
     * @param[in] _pred  the predicate the kept elements satisfy.
     */
    RE_STD_CONSTEXPR
    take_while_view(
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
     * @brief Returns the underlying view's begin, unwrapped.
     *
     * @return the underlying iterator to the first element.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View> begin()
    {
        return re_std::begin(m_base);
    }

    /**
     * @brief Returns the underlying view's begin, unwrapped.
     *
     * @return the underlying iterator to the first element.
     */
    RE_STD_CONSTEXPR
    auto begin() const
        -> decltype(re_std::begin(re_std::declval<View const&>()))
    {
        return re_std::begin(m_base);
    }

    /**
     * @brief Returns a sentinel holding the underlying end and this view, for
     *        the predicate.
     *
     * @return the sentinel.
     */
    RE_STD_CONSTEXPR_CPP14
    sentinel end()
    {
        return sentinel(re_std::end(m_base),
                        this);
    }

    /**
     * @brief Returns a sentinel holding the underlying end and this view, for
     *        the predicate.
     *
     * @return the sentinel.
     */
    RE_STD_CONSTEXPR
    sentinel end() const
    {
        return sentinel(re_std::end(m_base),
                        this);
    }

private:
    View                        m_base;
    internal::movable_box<Pred> m_pred;
};


//==============================================================================
// 2.  TAKE_WHILE_CLOSURE (BOUND FORM FOR PIPE SYNTAX)
//==============================================================================

namespace internal
{

// take_while_closure
//   struct: the closure views::take_while(_pred) returns, holding the predicate
// for a pipe.
template<typename Pred>
struct take_while_closure : range_adaptor_closure<take_while_closure<Pred> >
{
    /**
     * @brief Constructs the closure with a value-initialized predicate.
     */
    RE_STD_CONSTEXPR
    take_while_closure()
        : m_pred()
    {}

    /**
     * @brief Constructs the closure holding _p.
     *
     * @param[in] _p  the predicate the kept elements satisfy.
     */
    RE_STD_CONSTEXPR explicit
    take_while_closure(
        Pred _p
    )
        : m_pred(static_cast<Pred&&>(_p))
    {}

    /**
     * @brief Keeps the leading elements of _r that the held predicate accepts.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @return a take_while_view over _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    take_while_view<typename internal::all_dispatch<R>::type, Pred> operator()(
        R&& _r
    ) const
    {
        typedef typename internal::all_dispatch<R>::type view_type;

        return take_while_view<view_type, Pred>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            m_pred
        );
    }

    Pred m_pred;
};

}  // internal


//==============================================================================
// 3.  VIEWS::TAKE_WHILE
//==============================================================================

namespace views
{
    /**
     * @brief Keeps the leading elements of _r that _pred accepts, as
     *        views::take_while does.
     *
     * @param[in] _r  the range: a view, or a range views::all can wrap.
     * @param[in] _pred  the predicate the kept elements satisfy.
     * @return a take_while_view over _r.
     */
    template<typename R,
             typename Pred>
    RE_STD_CONSTEXPR_INLINE
    take_while_view<typename internal::all_dispatch<R>::type,
                    typename decay<Pred>::type>
    take_while(
        R&&    _r,
        Pred&& _pred
    )
    {
        typedef typename internal::all_dispatch<R>::type view_type;
        typedef typename decay<Pred>::type pred_type;

        return take_while_view<view_type, pred_type>(
            internal::all_dispatch<R>::call(static_cast<R&&>(_r)),
            static_cast<Pred&&>(_pred)
        );
    }

    /**
     * @brief Binds _pred for a pipe: r | views::take_while(_pred) keeps the
     *        leading elements of r that _pred accepts.
     *
     * @param[in] _pred  the predicate the kept elements satisfy.
     * @return a closure that does so to the range it is applied to.
     */
    template<typename Pred>
    RE_STD_CONSTEXPR_INLINE
    internal::take_while_closure<typename decay<Pred>::type>
    take_while(
        Pred&& _pred
    )
    {
        return internal::take_while_closure<typename decay<Pred>::type>(
            static_cast<Pred&&>(_pred)
        );
    }
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_TAKE_WHILE_VIEW_HPP

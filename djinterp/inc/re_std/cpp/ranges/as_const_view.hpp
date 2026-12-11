/*******************************************************************************
* djinterp [re_std]                                            as_const_view.hpp
*
* as_const_view header:
*   Provides the C++23 const-projection adaptor. as_const_view<V>
* presents an underlying view V with each element exposed as a
* const reference.
*
*   This R22 rewrite delegates to re_std::basic_const_iterator
* (shipped as part of the R22 internal-utilities batch); the R19
* original used a hand-rolled iterator with direct static_cast and
* duplicated the full iterator surface. The new implementation is
* a thin wrapper — begin returns basic_const_iterator<iterator_t<V>>;
* end returns the underlying sentinel directly (the
* basic_const_iterator template has cross-type == / != with
* arbitrary sentinel types, so this works for both common and
* non-common ranges without partial specialisation).
*
*   PORTABILITY:
*   - C++11+; CRTP + view_interface + delegation to
*     re_std::basic_const_iterator.
*   - enable_borrowed_range inherits from the underlying view.
*
*   COLOCATED:
*   re_std::views::as_const(r).
*
* HOW TO USE
* ----------
*   Include this header for re_std::as_const_view, re_std::base_view,
* re_std::enable_borrowed_range and re_std::as_const_fn, part of re_std's
* <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/as_const_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AS_CONST_VIEW
    -------------
2.  ENABLE_BORROWED_RANGE OPT-IN
    ----------------------------
3.  VIEWS::AS_CONST (PIPE-ENABLED CLOSURE-FN)
    -----------------------------------------
*/

#ifndef RE_STD_RANGES_AS_CONST_VIEW_HPP
#define RE_STD_RANGES_AS_CONST_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../iterator/basic_const_iterator.hpp"  // basic_const_iterator
#include "../utility/declval.hpp"                // declval
#include "./view_interface.hpp"                  // view_interface
#include "./iterator_t.hpp"                      // iterator_t
#include "./sentinel_t.hpp"                      // sentinel_t
#include "./enable_borrowed_range.hpp"           // enable_borrowed_range
#include "./all.hpp"                             // all_dispatch
#include "./range_adaptor_closure.hpp"           // range_adaptor_closure


namespace re_std
{


//==============================================================================
// 1.  AS_CONST_VIEW
//==============================================================================

// as_const_view<View>
//   class: lazy const-projection of View. begin yields a
// basic_const_iterator wrapping the underlying iterator; end yields
// the underlying sentinel unchanged (it cross-compares correctly).
template<typename View>
class as_const_view : public view_interface<as_const_view<View> >
{
public:
    // base_view
    //   type: the type of the view adapted.
    typedef View base_view;

    // iterator
    //   type: a basic_const_iterator over the underlying view's iterator.
    typedef basic_const_iterator<iterator_t<View> > iterator;

    // sentinel
    //   type: the underlying view's sentinel, which basic_const_iterator
    // compares with.
    typedef sentinel_t<View> sentinel;

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    RE_STD_CONSTEXPR
    as_const_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view over _base.
     *
     * @param[in] _base  the view whose elements to make read-only.
     */
    RE_STD_CONSTEXPR
    as_const_view(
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
     * @brief Returns a basic_const_iterator over the underlying view's first
     *        element.
     *
     * @note end() gives the underlying sentinel itself: basic_const_iterator
     *       compares with it, whether or not the underlying view is a
     *       common_range.
     *
     * @return a const iterator to the first element.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator begin()
    {
        return iterator(re_std::begin(m_base));
    }

    /**
     * @brief Returns a basic_const_iterator over the underlying view's first
     *        element.
     *
     * @return a const iterator to the first element.
     */
    RE_STD_CONSTEXPR
    iterator begin() const
    {
        return iterator(re_std::begin(m_base));
    }

    /**
     * @brief Returns the underlying view's sentinel.
     *
     * @return the underlying end.
     */
    RE_STD_CONSTEXPR_CPP14
    sentinel end()
    {
        return re_std::end(m_base);
    }

    /**
     * @brief Returns the underlying view's sentinel.
     *
     * @return the underlying end.
     */
    RE_STD_CONSTEXPR
    sentinel end() const
    {
        return re_std::end(m_base);
    }

    /**
     * @brief Returns the underlying view's size, where it has one.
     *
     * @return re_std::size of the underlying view.
     */
    RE_STD_CONSTEXPR_CPP14
    auto size() -> decltype(re_std::size(re_std::declval<View&>()))
    {
        return re_std::size(m_base);
    }

    /**
     * @brief Returns the underlying view's size, where it has one.
     *
     * @return re_std::size of the underlying view.
     */
    RE_STD_CONSTEXPR
    auto size() const -> decltype(re_std::size(re_std::declval<View const&>()))
    {
        return re_std::size(m_base);
    }

private:
    View m_base;
};


//==============================================================================
// 2.  ENABLE_BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<as_const_view<View> >
//   struct: an as_const_view is a borrowed range where its view is.
template<typename View>
struct enable_borrowed_range<as_const_view<View> >
    : enable_borrowed_range<View>
{};


//==============================================================================
// 3.  VIEWS::AS_CONST (PIPE-ENABLED CLOSURE-FN)
//==============================================================================

namespace views
{
    // as_const_fn
    //   struct: the function object behind views::as_const.
    struct as_const_fn : range_adaptor_closure<as_const_fn>
    {
        /**
         * @brief Makes the elements of _r read-only, as views::as_const does.
         *
         * @param[in] _r  the range: a view, or a range views::all can wrap.
         * @return an as_const_view over _r.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        as_const_view<typename internal::all_dispatch<R>::type> operator()(
            R&& _r
        ) const
        {
            typedef typename internal::all_dispatch<R>::type view_type;
            return as_const_view<view_type>(
                internal::all_dispatch<R>::call(static_cast<R&&>(_r))
            );
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline RE_STD_CONSTEXPR as_const_fn as_const = as_const_fn();
#else
    static RE_STD_CONSTEXPR as_const_fn as_const = as_const_fn();
#endif
}  // namespace views

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_AS_CONST_VIEW_HPP

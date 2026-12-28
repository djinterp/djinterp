/*******************************************************************************
* djinterp [re_std]                                          take_while_view.hpp
*
* take_while_view, and views::take_while:
*   The elements of a range up to the first of which a predicate says no.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::take_while_view and
* re_std::views::take_while, part of re_std's <ranges>; it needs C++11 or
* later.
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
* path:      /inc/re_std/cpp/ranges/take_while_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_TAKE_WHILE_VIEW_HPP
#define RE_STD_RANGES_TAKE_WHILE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"         // invoke
#include "../iterator/iterator_checks.hpp"  // is_sentinel_for and its kin
#include "../memory/addressof.hpp"          // addressof
#include "../optional/in_place.hpp"         // in_place, in_place_t
#include "../type_traits/type_traits.hpp"   // conditional, enable_if, is_...
#include "../utility/forward.hpp"           // forward
#include "../utility/move.hpp"              // move
#include "./all.hpp"                        // views::all
#include "./filter_view.hpp"                // is_tested
#include "./iterator_t.hpp"                 // iterator_t
#include "./movable_box.hpp"                // movable_box
#include "./range_checks.hpp"               // is_range and its kin
#include "./ranges_access.hpp"              // ranges::begin, end, size
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./take_view.hpp"                  // is_end_of_other
#include "./view_interface.hpp"             // view_interface


namespace re_std
{

namespace ranges
{

// take_while_view
//   class: the elements of a View up to the first of which a Predicate says no.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_tested<View, const Predicate>::value))
#endif
class take_while_view
    : public view_interface<take_while_view<View, Predicate> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_tested<View, const Predicate>::value,
        "re_std::ranges::take_while_view: its predicate says yes or no of the "
        "view's elements, as a const one");

    template<bool IsConst>
    class sentinel;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename Other = Predicate,
             typename enable_if<
                 ( (is_default_constructible<Held>::value) &&
                   (is_default_constructible<Other>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    take_while_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_base(),
          m_predicate()
    {}

    /**
     * @brief Makes one of a view and a predicate.
     *
     * @param[in] _base       the view.
     * @param[in] _predicate  what says yes or no of each of its elements.
     */
    RE_STD_CONSTEXPR explicit
    take_while_view(
        View      _base,
        Predicate _predicate
    )
        : m_base(re_std::move(_base)),
          m_predicate(re_std::move(_predicate))
    {}

    /**
     * @brief Gives the view that it is made of.
     *
     * @return a copy of it.
     */
    template<typename Kept = View,
             typename enable_if<is_copy_constructible<Kept>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    Kept
    base() const&
    {
        return m_base;
    }

    /**
     * @brief Gives the view that it is made of, moved.
     *
     * @return the view.
     */
    RE_STD_CONSTEXPR_CPP14
    View
    base() &&
    {
        return re_std::move(m_base);
    }

    /**
     * @brief Gives the predicate.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Predicate&
    pred() const
    {
        return *m_predicate;
    }

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return the view's.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<View>::value) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Base>
    begin()
    {
        return ranges::begin(m_base);
    }

    /**
     * @brief Gives an iterator to the first element, of a const one.
     *
     * @return the view's.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_tested<Base, const Predicate>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator_t<Base>
    begin() const
    {
        return ranges::begin(m_base);
    }

    /**
     * @brief Gives the end.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<View>::value) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel<is_const<Base>::value>
    end()
    {
        return sentinel<false>(ranges::end(m_base),
                            re_std::addressof(*m_predicate));
    }

    /**
     * @brief Gives the end, of a const one.
     *
     * @return a sentinel.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_tested<Base, const Predicate>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel<is_const<Base>::value>
    end() const
    {
        return sentinel<true>(ranges::end(m_base),
                            re_std::addressof(*m_predicate));
    }

private:
    View                                     m_base;
    RE_STD_NO_UNIQUE_ADDRESS re_std::internal::movable_box<
        Predicate> m_predicate;
};

// take_while_view::sentinel
//   class: the end: at the first element of which the predicate says no.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_tested<View, const Predicate>::value))
#endif
template<bool IsConst>
class take_while_view<View, Predicate>::sentinel
{
    // Base
    //   type: the view that the other one is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, View> Base;

    template<bool>
    friend class sentinel;

    friend take_while_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = sentinel_t<Base>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_end(),
          m_predicate(nullptr)
    {}

    /**
     * @brief Makes one of a const view of one of the view.
     *
     * @param[in] _other  the other one.
     */
    template<bool WasConst,
             typename enable_if<
                 ( (IsConst)    &&
                   (!WasConst)  &&
                   (is_convertible<sentinel_t<View>,
                                   sentinel_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel(
        sentinel<WasConst> _other
    )
        : m_end(re_std::move(_other.m_end)),
          m_predicate(_other.m_predicate)
    {}

    /**
     * @brief Gives the view's end.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR
    sentinel_t<Base>
    base() const
    {
        return m_end;
    }

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if it is at the end of the view, or at an element of which
     *         the predicate says no.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator_t<Base>& _a,
        const sentinel&         _b
    )
    {
        return ( (static_cast<bool>(_a == _b.m_end)) ||
                 (!static_cast<bool>(re_std::invoke(*_b.m_predicate, *_a))) );
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if it is at the end of the view, or at an element of which
     *         the predicate says no.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel&         _a,
        const iterator_t<Base>& _b
    )
    {
        return (_b == _a);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator_t<Base>& _a,
        const sentinel&         _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const sentinel&         _a,
        const iterator_t<Base>& _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @param[in] _b  the end.
     * @return true if it is at the end of the view, or at an element of which
     *         the predicate says no.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator_t<
        re_std::internal::maybe_const<OtherConst, View> >& _a,
        const sentinel&                                        _b
    )
    {
        return ( (static_cast<bool>(_a == _b.m_end)) ||
                 (!static_cast<bool>(re_std::invoke(*_b.m_predicate, *_a))) );
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @return true if it is at the end of the view, or at an element of which
     *         the predicate says no.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel&                                        _a,
        const iterator_t<
        re_std::internal::maybe_const<OtherConst, View> >& _b
    )
    {
        return (_b == _a);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @param[in] _b  the end.
     * @return the opposite.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator_t<
        re_std::internal::maybe_const<OtherConst, View> >& _a,
        const sentinel&                                        _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator, of a const view where this end is of one
     *                that is not, or the other way round.
     * @return the opposite.
     */
    template<bool OtherConst = !IsConst,
             typename enable_if<
                 re_std::internal::is_end_of_other<
                     sentinel_t<Base>,
                     re_std::internal::maybe_const<OtherConst, View> >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const sentinel&                                        _a,
        const iterator_t<
        re_std::internal::maybe_const<OtherConst, View> >& _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of the view's end and the predicate.
     *
     * @param[in] _end        the end.
     * @param[in] _predicate  the predicate, in the view.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        sentinel_t<Base> _end,
        const Predicate* _predicate
    )
        : m_end(re_std::move(_end)),
          m_predicate(_predicate)
    {}

    sentinel_t<Base> m_end;
    const Predicate* m_predicate;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range,
         typename Predicate>
take_while_view(
    Range&&,
    Predicate
) -> take_while_view<views::all_t<Range>, Predicate>;

#endif

}  // ranges

using ranges::take_while_view;

namespace internal
{

    // take_while_fn
    //   struct: views::take_while.
    struct take_while_fn
    {
        /**
         * @brief Makes a view of a range.
         *
         * @param[in] _range      the range, forwarded.
         * @param[in] _predicate  what says yes or no of each element.
         * @return the view.
         */
        template<typename Range,
                 typename Given,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_tested<ranges::views::all_t<Range>,
                                  const typename decay<Given>::type>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::take_while_view<
            ranges::views::all_t<Range>,
            typename decay<Given>::type>
        operator()(
            Range&& _range,
            Given&& _predicate
        ) const
        {
            return ranges::take_while_view<
                ranges::views::all_t<Range>,
                typename decay<Given>::type>(
                ranges::views::all(re_std::forward<Range>(_range)),
                re_std::forward<Given>(_predicate));
        }

        /**
         * @brief Keeps what the view is to be made of, for a range that comes
         *        after a |.
         *
         * @param[in] _predicate  what says yes or no of each element.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<take_while_fn, Given>
        operator()(
            Given&& _predicate
        ) const
        {
            return adaptor_bound_to<take_while_fn, Given>(
                in_place,
                re_std::forward<Given>(_predicate));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // take_while
    //   object: makes a view of the elements up to the first of which a
    // predicate says no.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::take_while_fn take_while{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_TAKE_WHILE_VIEW_HPP

/*******************************************************************************
* djinterp [re_std]                                           as_rvalue_view.hpp
*
* as_rvalue_view, and views::as_rvalue:
*   A range whose elements are given to be moved from: what a container is
* filled with that takes them over (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::as_rvalue_view and
* re_std::views::as_rvalue, part of re_std's <ranges>; it needs C++11 or later:
*
*     re_std::vector<re_std::string> all(
*         re_std::from_range, words | re_std::views::as_rvalue);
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
* path:      /inc/re_std/cpp/ranges/as_rvalue_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_AS_RVALUE_VIEW_HPP
#define RE_STD_RANGES_AS_RVALUE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/move_iterator.hpp"   // move_iterator
#include "../iterator/move_sentinel.hpp"   // move_sentinel
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/move.hpp"             // move
#include "./all.hpp"                       // views::all
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range
#include "./iterator_t.hpp"                // iterator_t
#include "./range_adaptor_closure.hpp"     // range_adaptor_closure
#include "./range_checks.hpp"              // is_range and its kin
#include "./range_reference_t.hpp"         // range_reference_t
#include "./range_rvalue_reference_t.hpp"  // range_rvalue_reference_t
#include "./range_size_t.hpp"              // range_size_t
#include "./ranges_access.hpp"             // ranges::begin, end, size
#include "./sentinel_t.hpp"                // sentinel_t
#include "./view_interface.hpp"            // view_interface


namespace re_std
{

namespace internal
{

    // moving_iterator
    //   trait: the move_iterator of an iterator: itself, where it is one.
    template<typename Iter>
    struct moving_iterator
        : type_identity<move_iterator<Iter> >
    {};

    // moving_iterator<move_iterator<Iter>>
    //   trait: itself.
    template<typename Iter>
    struct moving_iterator<move_iterator<Iter> >
        : type_identity<move_iterator<Iter> >
    {};

    // moving_sentinel
    //   trait: the move_sentinel of an end: itself, where it is one.
    template<typename Sent>
    struct moving_sentinel
        : type_identity<move_sentinel<Sent> >
    {};

    // moving_sentinel<move_sentinel<Sent>>
    //   trait: itself.
    template<typename Sent>
    struct moving_sentinel<move_sentinel<Sent> >
        : type_identity<move_sentinel<Sent> >
    {};

}  // internal

namespace ranges
{

// as_rvalue_view
//   class: a View whose elements are given to be moved from.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class as_rvalue_view
    : public view_interface<as_rvalue_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_input_range<View>::value,
        "re_std::ranges::as_rvalue_view: the view is one that is read");

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    as_rvalue_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    as_rvalue_view(
        View _base
    )
        : m_base(re_std::move(_base))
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
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_simple_view<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::moving_iterator<
        iterator_t<Base> >::type
    begin()
    {
        typedef typename re_std::internal::moving_iterator<
            iterator_t<Base> >::type made;

        return made(ranges::begin(m_base));
    }

    /**
     * @brief Gives an iterator to the first element, of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::moving_iterator<
        iterator_t<Base> >::type
    begin() const
    {
        typedef typename re_std::internal::moving_iterator<
            iterator_t<Base> >::type made;

        return made(ranges::begin(m_base));
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::moving_iterator<
        iterator_t<Base> >::type
    end()
    {
        typedef typename re_std::internal::moving_iterator<
            iterator_t<Base> >::type made;

        return made(ranges::end(m_base));
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<Base>::value) &&
                   (!re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::moving_sentinel<
        sentinel_t<Base> >::type
    end()
    {
        typedef typename re_std::internal::moving_sentinel<
            sentinel_t<Base> >::type made;

        return made(ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the view has
     *        one.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_range<Base>::value) &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::moving_iterator<
        iterator_t<Base> >::type
    end() const
    {
        typedef typename re_std::internal::moving_iterator<
            iterator_t<Base> >::type made;

        return made(ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one, where the view has no iterator for
     *        it.
     *
     * @return a sentinel.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_range<Base>::value) &&
                   (!re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::moving_sentinel<
        sentinel_t<Base> >::type
    end() const
    {
        typedef typename re_std::internal::moving_sentinel<
            sentinel_t<Base> >::type made;

        return made(ranges::end(m_base));
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_size_t<Base>
    size()
    {
        return ranges::size(m_base);
    }

    /**
     * @brief Says how many elements there are, of a const one.
     *
     * @return how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    range_size_t<Base>
    size() const
    {
        return ranges::size(m_base);
    }

    /**
     * @brief Says about how many elements there are.
     *
     * @return about how many.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::range_hint_t<Base>
    reserve_hint()
    {
        return ranges::reserve_hint(m_base);
    }

    /**
     * @brief Says about how many elements there are, of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::range_hint_t<Base>
    reserve_hint() const
    {
        return ranges::reserve_hint(m_base);
    }

private:
    View m_base;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
as_rvalue_view(
    Range&&
) -> as_rvalue_view<views::all_t<Range>>;

#endif

}  // ranges

using ranges::as_rvalue_view;

// enable_borrowed_range<as_rvalue_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::as_rvalue_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // as_rvalue_made
    //   trait: what views::as_rvalue makes of a Range: a view of it, where its
    // elements are given to be moved from already; an as_rvalue_view, where
    // not.
    template<typename Range,
             bool     IsSo = is_same<
                 ranges::range_rvalue_reference_t<Range>,
                 ranges::range_reference_t<Range> >::value>
    struct as_rvalue_made
        : type_identity<ranges::as_rvalue_view<ranges::views::all_t<Range> > >
    {};

    // as_rvalue_made<Range, true>
    //   trait: a view of it.
    template<typename Range>
    struct as_rvalue_made<Range, true>
        : type_identity<ranges::views::all_t<Range> >
    {};

    // as_rvalue_fn
    //   struct: views::as_rvalue.
    struct as_rvalue_fn
        : ranges::range_adaptor_closure<as_rvalue_fn>
    {
        /**
         * @brief Makes a view of a range whose elements are given to be moved
         *        from.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_input_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        typename as_rvalue_made<Range>::type
        operator()(
            Range&& _range
        ) const
        {
            return typename as_rvalue_made<Range>::type(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // as_rvalue
    //   object: makes a view whose elements are given to be moved from.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::as_rvalue_fn as_rvalue{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_AS_RVALUE_VIEW_HPP

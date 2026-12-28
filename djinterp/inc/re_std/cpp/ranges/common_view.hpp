/*******************************************************************************
* djinterp [re_std]                                              common_view.hpp
*
* common_view, and views::common:
*   A range whose end is no iterator as one whose begin and end are of one type,
* as C++17's algorithms and a container's constructor take them.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::common_view and
* re_std::views::common, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/common_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_COMMON_VIEW_HPP
#define RE_STD_RANGES_COMMON_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"   // is_copyable
#include "../iterator/common_iterator.hpp"  // common_iterator
#include "../type_traits/type_traits.hpp"   // conditional, enable_if, is_...
#include "../utility/forward.hpp"           // forward
#include "../utility/move.hpp"              // move
#include "./all.hpp"                        // views::all
#include "./enable_borrowed_range.hpp"      // enable_borrowed_range
#include "./iterator_t.hpp"                 // iterator_t
#include "./range_adaptor_closure.hpp"      // range_adaptor_closure
#include "./range_checks.hpp"               // is_range and its kin
#include "./range_difference_t.hpp"         // range_difference_t
#include "./range_size_t.hpp"               // range_size_t
#include "./ranges_access.hpp"              // ranges::begin, end, size
#include "./sentinel_t.hpp"                 // sentinel_t
#include "./view_interface.hpp"             // view_interface


namespace re_std
{

namespace internal
{

    // is_ended_by_count
    //   trait: whether a range that has no iterator for its end gives one by
    // its size.
    template<typename Range>
    struct is_ended_by_count
        : conjunction<is_random_access_range<Range>, is_sized_range<Range> >
    {};

    // common_iterator_of
    //   trait: the iterator of a common_view: the range's own, or one that may
    // be its end as well.
    template<typename Range,
             bool     ByCount = is_ended_by_count<Range>::value>
    struct common_iterator_of
        : type_identity<common_iterator<ranges::iterator_t<Range>,
                                        ranges::sentinel_t<Range> > >
    {};

    // common_iterator_of<Range, true>
    //   trait: the range's own.
    template<typename Range>
    struct common_iterator_of<Range, true>
        : type_identity<ranges::iterator_t<Range> >
    {};

}  // internal

namespace ranges
{

// common_view
//   class: a View whose begin and end are of one type, as C++17's algorithms
// ask.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)           &&
              (!re_std::internal::is_common_range<View>::value)  &&
              (re_std::internal::is_copyable<
                   iterator_t<View> >::value))
#endif
class common_view
    : public view_interface<common_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(!re_std::internal::is_common_range<View>::value,
        "re_std::ranges::common_view: the view has an iterator for its end "
        "already; views::common gives that");

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    common_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    common_view(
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
                 ( (!re_std::internal::is_simple_view<View>::value) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::common_iterator_of<Base>::type
    begin()
    {
        return typename re_std::internal::common_iterator_of<Base>::type(
            ranges::begin(m_base));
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
    typename re_std::internal::common_iterator_of<Base>::type
    begin() const
    {
        return typename re_std::internal::common_iterator_of<Base>::type(
            ranges::begin(m_base));
    }

    /**
     * @brief Gives an iterator for the end.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<View>::value) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename re_std::internal::common_iterator_of<Base>::type
    end()
    {
        return end_of(m_base, re_std::internal::is_ended_by_count<Base>());
    }

    /**
     * @brief Gives an iterator for the end, of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    typename re_std::internal::common_iterator_of<Base>::type
    end() const
    {
        return end_of(m_base, re_std::internal::is_ended_by_count<Base>());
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
    /**
     * @brief Goes to the end by the size.
     *
     * @param[in] _base  the view.
     * @return the iterator.
     */
    template<typename Base>
    static RE_STD_CONSTEXPR
    iterator_t<Base>
    end_of(
        Base& _base,
        true_type
    )
    {
        return (ranges::begin(_base) +
                static_cast<range_difference_t<Base> >(ranges::size(_base)));
    }

    /**
     * @brief Has the view's end in an iterator.
     *
     * @param[in] _base  the view.
     * @return the iterator.
     */
    template<typename Base>
    static RE_STD_CONSTEXPR
    common_iterator<iterator_t<Base>, sentinel_t<Base> >
    end_of(
        Base& _base,
        false_type
    )
    {
        return common_iterator<iterator_t<Base>, sentinel_t<Base> >(
            ranges::end(_base));
    }

    View m_base;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
common_view(
    Range&&
) -> common_view<views::all_t<Range>>;

#endif

}  // ranges

using ranges::common_view;

// enable_borrowed_range<common_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::common_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // common_made
    //   trait: what views::common makes of a Range: a view of it, where it has
    // an iterator for its end; a common_view, where not.
    template<typename Range,
             bool     IsCommon = is_common_range<Range>::value>
    struct common_made
        : type_identity<ranges::views::all_t<Range> >
    {};

    template<typename Range>
    struct common_made<Range, false>
        : enable_if<is_copyable<ranges::iterator_t<Range> >::value,
                    ranges::common_view<ranges::views::all_t<Range> > >
    {};

    // common_fn
    //   struct: views::common.
    struct common_fn
        : ranges::range_adaptor_closure<common_fn>
    {
        /**
         * @brief Makes a view of a range whose begin and end are of one type.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<is_viewable_range<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        typename common_made<Range>::type
        operator()(
            Range&& _range
        ) const
        {
            return typename common_made<Range>::type(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // common
    //   object: makes a view whose begin and end are of one type.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::common_fn common{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_COMMON_VIEW_HPP

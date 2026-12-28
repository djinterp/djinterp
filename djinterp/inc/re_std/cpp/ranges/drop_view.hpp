/*******************************************************************************
* djinterp [re_std]                                                drop_view.hpp
*
* drop_view, and views::drop:
*   What is left of a range after its first elements: nothing, where it has no
* more. Where that takes steps the first is looked for once, and kept.
*   views::drop of what can itself be made shorter gives that, as views::take
* does.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::drop_view and re_std::views::drop,
* part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/drop_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_DROP_VIEW_HPP
#define RE_STD_RANGES_DROP_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/range_operations.hpp"  // ranges::advance, next
#include "../optional/in_place.hpp"          // in_place, in_place_t
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/forward.hpp"            // forward
#include "../utility/move.hpp"               // move
#include "./all.hpp"                         // views::all
#include "./enable_borrowed_range.hpp"       // enable_borrowed_range
#include "./iterator_t.hpp"                  // iterator_t
#include "./non_propagating_cache.hpp"       // non_propagating_cache
#include "./range_checks.hpp"                // is_range and its kin
#include "./range_difference_t.hpp"          // range_difference_t
#include "./range_shortened.hpp"             // drop_made
#include "./range_size_t.hpp"                // range_size_t
#include "./ranges_access.hpp"               // ranges::begin, end, size
#include "./sentinel_t.hpp"                  // sentinel_t
#include "./view_interface.hpp"              // view_interface


namespace re_std
{

namespace internal
{

    // is_dropped_at_once
    //   trait: whether the first elements of a Range are left out in one step.
    template<typename Range>
    struct is_dropped_at_once
        : conjunction<is_random_access_range<Range>,
                      is_sized_range<Range> >
    {};

}  // internal

namespace ranges
{

// drop_view
//   class: what is left of a View after its first elements.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value))
#endif
class drop_view
    : public view_interface<drop_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    drop_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base(),
          m_count(0),
          m_begin()
    {}

    /**
     * @brief Makes one of a view and a number.
     *
     * @param[in] _base   the view.
     * @param[in] _count  how many elements are left out.
     */
    RE_STD_CONSTEXPR explicit
    drop_view(
        View                     _base,
        range_difference_t<View> _count
    )
        : m_base(re_std::move(_base)),
          m_count(_count),
          m_begin()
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
     * @brief Gives an iterator to the first element that is not left out;
     *        looked for once, where it takes steps and the view can be gone
     *        through again.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!( (re_std::internal::is_simple_view<View>::value) &&
                      (re_std::internal::is_dropped_at_once<
                          const View>::value) )) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Base>
    begin()
    {
        return begin_by(begins_later());
    }

    /**
     * @brief Gives an iterator to the first element that is not left out, of a
     *        const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_dropped_at_once<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator_t<Base>
    begin() const
    {
        return (ranges::begin(m_base) +
                ( (static_cast<
                    range_difference_t<View> >(ranges::size(m_base)) <
                   m_count)
                  ? static_cast<range_difference_t<View> >(ranges::size(m_base))
                  : m_count ));
    }

    /**
     * @brief Gives the end.
     *
     * @return the view's.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (!re_std::internal::is_simple_view<View>::value) &&
                   (re_std::internal::is_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel_t<Base>
    end()
    {
        return ranges::end(m_base);
    }

    /**
     * @brief Gives the end, of a const one.
     *
     * @return the view's.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel_t<Base>
    end() const
    {
        return ranges::end(m_base);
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
        return rest_of(ranges::size(m_base));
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
        return rest_of(ranges::size(m_base));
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
        return rest_of(ranges::reserve_hint(m_base));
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
        return rest_of(ranges::reserve_hint(m_base));
    }

private:
    // begins_later
    //   type: whether the begin is looked for once, and kept.
    typedef integral_constant<
        bool,
        ( (re_std::internal::is_forward_range<View>::value) &&
          (!re_std::internal::is_dropped_at_once<View>::value) )> begins_later;

    // begin_cache
    //   type: room for it.
    typedef typename conditional<
        begins_later::value,
        re_std::internal::non_propagating_cache<iterator_t<View> >,
        re_std::internal::no_cache>::type begin_cache;

    /**
     * @brief Looks for the begin, and keeps it.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP20
    iterator_t<View>
    begin_by(
        true_type
    )
    {
        if (!m_begin.has_value())
        {
            m_begin.emplace(ranges::next(ranges::begin(m_base),
                                         m_count,
                                         ranges::end(m_base)));
        }

        return *m_begin;
    }

    /**
     * @brief Goes to the begin.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    begin_by(
        false_type
    )
    {
        return begin_of(re_std::internal::is_dropped_at_once<View>());
    }

    /**
     * @brief Goes there in one step.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    begin_of(
        true_type
    )
    {
        const range_difference_t<View> all =
            static_cast<range_difference_t<View> >(ranges::size(m_base));

        return (ranges::begin(m_base) + ( (all < m_count) ? all : m_count ));
    }

    /**
     * @brief Goes there element by element.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    begin_of(
        false_type
    )
    {
        return ranges::next(ranges::begin(m_base),
                            m_count,
                            ranges::end(m_base));
    }

    /**
     * @brief Gives the number of elements that are left.
     *
     * @param[in] _size  how many the view has.
     * @return how many are left.
     */
    template<typename Size>
    RE_STD_CONSTEXPR
    Size
    rest_of(
        Size _size
    ) const
    {
        return ( (_size < static_cast<Size>(m_count))
                 ? static_cast<Size>(0)
                 : static_cast<Size>(_size - static_cast<Size>(m_count)) );
    }

    View                     m_base;
    range_difference_t<View> m_count;
    begin_cache              m_begin;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
drop_view(
    Range&&,
    range_difference_t<Range>
) -> drop_view<views::all_t<Range> >;

#endif

}  // ranges

using ranges::drop_view;

// enable_borrowed_range<drop_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::drop_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // drop_fn
    //   struct: views::drop.
    struct drop_fn
    {
        /**
         * @brief Makes a view of what is left of a range after its first
         *        elements.
         *
         * @param[in] _range  the range, forwarded.
         * @param[in] _count  how many elements to leave out.
         * @return the view: the range itself, shortened, where that can be, as
         *         for take.
         */
        template<typename Range,
                 typename Given,
                 typename enable_if<
                     conjunction<
                         is_viewable_range<Range>,
                         is_convertible<Given,
                                        range_count_of<Range> > >::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        typename drop_made<Range>::type
        operator()(
            Range&& _range,
            Given&& _count
        ) const
        {
            return drop_made<Range>::rest(
                re_std::forward<Range>(_range),
                static_cast<ranges::range_difference_t<Range> >(
                    re_std::forward<Given>(_count)));
        }

        /**
         * @brief Keeps the number, for a range that comes after a |.
         *
         * @param[in] _count  how many elements to leave out.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<drop_fn, Given>
        operator()(
            Given&& _count
        ) const
        {
            return adaptor_bound_to<drop_fn, Given>(
                in_place,
                re_std::forward<Given>(_count));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // drop
    //   object: makes a view of what is left after the first elements of a
    // range.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::drop_fn drop{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_DROP_VIEW_HPP

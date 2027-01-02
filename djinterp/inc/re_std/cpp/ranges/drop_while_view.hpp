/*******************************************************************************
* djinterp [re_std]                                          drop_while_view.hpp
*
* drop_while_view, and views::drop_while:
*   What is left of a range from the first element of which a predicate says no,
* which is looked for once where the range can be gone through again.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::drop_while_view and
* re_std::views::drop_while, part of re_std's <ranges>; it needs C++11 or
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
* path:      /inc/re_std/cpp/ranges/drop_while_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.12
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_DROP_WHILE_VIEW_HPP
#define RE_STD_RANGES_DROP_WHILE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/invoke.hpp"        // invoke
#include "../optional/in_place.hpp"        // in_place, in_place_t
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/as_const.hpp"         // as_const
#include "../utility/forward.hpp"          // forward
#include "../utility/move.hpp"             // move
#include "./all.hpp"                       // views::all
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range
#include "./filter_view.hpp"               // is_tested
#include "./iterator_t.hpp"                // iterator_t
#include "./movable_box.hpp"               // movable_box
#include "./non_propagating_cache.hpp"     // non_propagating_cache
#include "./range_checks.hpp"              // is_range and its kin
#include "./ranges_access.hpp"             // ranges::begin, end, size
#include "./sentinel_t.hpp"                // sentinel_t
#include "./view_interface.hpp"            // view_interface


namespace re_std
{

namespace ranges
{

// drop_while_view
//   class: what is left of a View from the first element of which a Predicate
// says no.
template<typename View,
         typename Predicate>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_tested<View, const Predicate>::value))
#endif
class drop_while_view
    : public view_interface<drop_while_view<View, Predicate> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_tested<View, const Predicate>::value,
        "re_std::ranges::drop_while_view: its predicate says yes or no of the "
        "view's elements, as a const one");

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
    drop_while_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_base(),
          m_predicate(),
          m_begin()
    {}

    /**
     * @brief Makes one of a view and a predicate.
     *
     * @param[in] _base       the view.
     * @param[in] _predicate  what says yes or no of each of its elements.
     */
    RE_STD_CONSTEXPR explicit
    drop_while_view(
        View      _base,
        Predicate _predicate
    )
        : m_base(re_std::move(_base)),
          m_predicate(re_std::move(_predicate)),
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
     * @brief Gives an iterator to the first element of which the predicate says
     *        no; looked for once, where the view can be gone through again.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    begin()
    {
        return begin_by(re_std::internal::is_forward_range<View>());
    }

    /**
     * @brief Gives the end.
     *
     * @return the view's.
     */
    RE_STD_CONSTEXPR_CPP14
    sentinel_t<View>
    end()
    {
        return ranges::end(m_base);
    }

private:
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
            m_begin.emplace(begin_by(false_type()));
        }

        return *m_begin;
    }

    /**
     * @brief Looks for the begin.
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
        iterator_t<View>       at   = ranges::begin(m_base);
        const sentinel_t<View> last = ranges::end(m_base);

        while ( (at != last) &&
                (static_cast<
                    bool>(re_std::invoke(re_std::as_const(*m_predicate),
                                                  *at))) )
        {
            ++at;
        }

        return at;
    }

    // begin_cache
    //   type: room for the begin, where it is looked for once.
    typedef typename conditional<
        re_std::internal::is_forward_range<View>::value,
        re_std::internal::non_propagating_cache<iterator_t<View> >,
        re_std::internal::no_cache>::type begin_cache;

    View                                     m_base;
    RE_STD_NO_UNIQUE_ADDRESS re_std::internal::movable_box<
        Predicate> m_predicate;
    begin_cache                              m_begin;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range,
         typename Predicate>
drop_while_view(
    Range&&,
    Predicate
) -> drop_while_view<views::all_t<Range>, Predicate>;

#endif

}  // ranges

using ranges::drop_while_view;

// enable_borrowed_range<drop_while_view<View, Predicate> >
//   trait: as the view's own that it is made of.
template<typename View,
         typename Predicate>
struct enable_borrowed_range<ranges::drop_while_view<View, Predicate> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // drop_while_fn
    //   struct: views::drop_while.
    struct drop_while_fn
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
        ranges::drop_while_view<
            ranges::views::all_t<Range>,
            typename decay<Given>::type>
        operator()(
            Range&& _range,
            Given&& _predicate
        ) const
        {
            return ranges::drop_while_view<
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
        adaptor_bound_to<drop_while_fn, Given>
        operator()(
            Given&& _predicate
        ) const
        {
            return adaptor_bound_to<drop_while_fn, Given>(
                in_place,
                re_std::forward<Given>(_predicate));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // drop_while
    //   object: makes a view of what is left from the first element of which a
    // predicate says no.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::drop_while_fn drop_while{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_DROP_WHILE_VIEW_HPP

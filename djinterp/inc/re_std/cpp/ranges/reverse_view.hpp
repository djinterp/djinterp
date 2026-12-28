/*******************************************************************************
* djinterp [re_std]                                             reverse_view.hpp
*
* reverse_view, and views::reverse:
*   A range from its last element to its first. What was made so once is what it
* was, made so again.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::reverse_view and
* re_std::views::reverse, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/reverse_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_REVERSE_VIEW_HPP
#define RE_STD_RANGES_REVERSE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/range_operations.hpp"  // ranges::advance, next
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
#include "../type_traits/type_traits.hpp"    // conditional, enable_if, is_...
#include "../utility/forward.hpp"            // forward
#include "../utility/move.hpp"               // move
#include "./all.hpp"                         // views::all
#include "./enable_borrowed_range.hpp"       // enable_borrowed_range
#include "./iterator_t.hpp"                  // iterator_t
#include "./non_propagating_cache.hpp"       // non_propagating_cache
#include "./range_adaptor_closure.hpp"       // range_adaptor_closure
#include "./range_checks.hpp"                // is_range and its kin
#include "./range_size_t.hpp"                // range_size_t
#include "./ranges_access.hpp"               // ranges::begin, end, size
#include "./sentinel_t.hpp"                  // sentinel_t
#include "./subrange.hpp"                    // subrange
#include "./view_interface.hpp"              // view_interface


namespace re_std
{

namespace ranges
{

// reverse_view
//   class: a View, from its last element to its first.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_bidirectional_range<View>::value))
#endif
class reverse_view
    : public view_interface<reverse_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_bidirectional_range<View>::value,
        "re_std::ranges::reverse_view: the view is one that is gone through "
        "backwards");

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    reverse_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base(),
          m_end()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    reverse_view(
        View _base
    )
        : m_base(re_std::move(_base)),
          m_end()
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
     * @brief Gives an iterator to the last element; the end is looked for once,
     *        where the view has no iterator for it.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator<iterator_t<View> >
    begin()
    {
        return reverse_iterator<iterator_t<View> >(end_by(way()));
    }

    /**
     * @brief Gives an iterator to the last element of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    reverse_iterator<iterator_t<Base> >
    begin() const
    {
        return reverse_iterator<iterator_t<Base> >(ranges::end(m_base));
    }

    /**
     * @brief Gives where the first element is past.
     *
     * @return an iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator<iterator_t<View> >
    end()
    {
        return reverse_iterator<iterator_t<View> >(ranges::begin(m_base));
    }

    /**
     * @brief Gives where the first element is past, of a const one.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    reverse_iterator<iterator_t<Base> >
    end() const
    {
        return reverse_iterator<iterator_t<Base> >(ranges::begin(m_base));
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
    // way
    //   type: how the end is found: 0 the view has an iterator for it, 1 in one
    // step, 2 in as many as there are elements, and then it is kept.
    typedef integral_constant<
        int,
        ( re_std::internal::is_common_range<View>::value
          ? 0
          : ( ( (re_std::internal::is_random_access_range<View>::value) &&
                (re_std::internal::ends_at_once<View>::value) )
              ? 1
              : 2 ) )> way;

    /**
     * @brief Gives the end that the view has.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    end_by(
        integral_constant<int, 0>
    )
    {
        return ranges::end(m_base);
    }

    /**
     * @brief Goes to the end.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<View>
    end_by(
        integral_constant<int, 1>
    )
    {
        return ranges::next(ranges::begin(m_base), ranges::end(m_base));
    }

    /**
     * @brief Goes to the end once, and keeps it.
     *
     * @return the iterator.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP20
    iterator_t<View>
    end_by(
        integral_constant<int, 2>
    )
    {
        if (!m_end.has_value())
        {
            m_end.emplace(ranges::next(ranges::begin(m_base),
                                       ranges::end(m_base)));
        }

        return *m_end;
    }

    // end_cache
    //   type: room for the end, where it is looked for once.
    typedef typename conditional<
        (way::value == 2),
        re_std::internal::non_propagating_cache<iterator_t<View> >,
        re_std::internal::no_cache>::type end_cache;

    View      m_base;
    end_cache m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
reverse_view(
    Range&&
) -> reverse_view<views::all_t<Range>>;

#endif

}  // ranges

using ranges::reverse_view;

// enable_borrowed_range<reverse_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::reverse_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // reverse_made
    //   trait: what views::reverse makes of a Range: a reverse_view; of one
    // that Kept says is one already, the view that it was made of.
    template<typename Range,
             typename Kept>
    struct reverse_made
    {
        // type
        //   type: the view's.
        typedef ranges::reverse_view<ranges::views::all_t<Range> > type;

        /**
         * @brief Makes it.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        static RE_STD_CONSTEXPR
        type
        of(
            Range&& _range
        )
        {
            return type(ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

    // reverse_made<Range, reverse_view<View>>
    //   trait: twice is not at all.
    template<typename Range,
             typename View>
    struct reverse_made<Range, ranges::reverse_view<View> >
    {
        // type
        //   type: the view's.
        typedef View type;

        /**
         * @brief Gives the view that it was made of.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        static RE_STD_CONSTEXPR
        type
        of(
            Range&& _range
        )
        {
            return re_std::forward<Range>(_range).base();
        }
    };

    // reverse_made<Range, subrange<reverse_iterator<Iter>, ..., Kind>>
    //   trait: the same of a subrange of two iterators that go backwards.
    template<typename              Range,
             typename              Iter,
             ranges::subrange_kind Kind>
    struct reverse_made<Range,
                        ranges::subrange<reverse_iterator<Iter>,
                                         reverse_iterator<Iter>,
                                         Kind> >
    {
        // type
        //   type: the view's.
        typedef ranges::subrange<Iter, Iter, Kind> type;

        /**
         * @brief Gives the subrange of the two that they go by.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        static RE_STD_CONSTEXPR
        type
        of(
            Range&& _range
        )
        {
            return by(_range,
                      integral_constant<bool,
                          (Kind == ranges::subrange_kind::sized)>());
        }

    private:
        /**
         * @brief The same, with the size.
         *
         * @param[in] _range  the range.
         * @return the view.
         */
        template<typename = void>
        static RE_STD_CONSTEXPR
        type
        by(
            Range& _range,
            true_type
        )
        {
            return type(_range.end().base(),
                        _range.begin().base(),
                        _range.size());
        }

        /**
         * @brief The same, without one.
         *
         * @param[in] _range  the range.
         * @return the view.
         */
        template<typename = void>
        static RE_STD_CONSTEXPR
        type
        by(
            Range& _range,
            false_type
        )
        {
            return type(_range.end().base(), _range.begin().base());
        }
    };

    // reverse_fn
    //   struct: views::reverse.
    struct reverse_fn
        : ranges::range_adaptor_closure<reverse_fn>
    {
        /**
         * @brief Makes a view of a range, from its last element to its first.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view; what it was made of, where it is one that goes
         *         backwards.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_bidirectional_range<Range>::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        typename reverse_made<
            Range,
            typename remove_cvref<Range>::type>::type
        operator()(
            Range&& _range
        ) const
        {
            return reverse_made<Range, typename remove_cvref<Range>::type>::of(
                re_std::forward<Range>(_range));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // reverse
    //   object: makes a view of a range from its last element to its first.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::reverse_fn reverse{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_REVERSE_VIEW_HPP

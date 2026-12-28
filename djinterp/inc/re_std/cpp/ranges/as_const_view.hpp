/*******************************************************************************
* djinterp [re_std]                                            as_const_view.hpp
*
* as_const_view, and views::as_const:
*   A range whose elements are given as const, whatever it was made of; what
* says so itself already is left as it is (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::as_const_view and
* re_std::views::as_const, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/as_const_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_AS_CONST_VIEW_HPP
#define RE_STD_RANGES_AS_CONST_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../span/span.hpp"                // span
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "../utility/forward.hpp"          // forward
#include "../utility/move.hpp"             // move
#include "./all.hpp"                       // views::all
#include "./empty_view.hpp"                // empty_view
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range
#include "./iterator_t.hpp"                // iterator_t
#include "./range_adaptor_closure.hpp"     // range_adaptor_closure
#include "./range_checks.hpp"              // is_range and its kin
#include "./ranges_access.hpp"             // ranges::begin, end, size
#include "./ranges_const_access.hpp"       // ranges::cbegin, cend
#include "./ref_view.hpp"                  // ref_view
#include "./view_interface.hpp"            // view_interface


namespace re_std
{

namespace ranges
{

// as_const_view
//   class: a View whose elements are given as const.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_input_range<View>::value))
#endif
class as_const_view
    : public view_interface<as_const_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_input_range<View>::value,
        "re_std::ranges::as_const_view: the view is one that is read");

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    as_const_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base()
    {}

    /**
     * @brief Makes one of a view.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    as_const_view(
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
    decltype(ranges::cbegin(re_std::declval<Base&>()))
    begin()
    {
        return ranges::cbegin(m_base);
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
    decltype(ranges::cbegin(re_std::declval<Base&>()))
    begin() const
    {
        return ranges::cbegin(m_base);
    }

    /**
     * @brief Gives the end.
     *
     * @return the iterator, or what the view has for its end.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_simple_view<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    decltype(ranges::cend(re_std::declval<Base&>()))
    end()
    {
        return ranges::cend(m_base);
    }

    /**
     * @brief Gives the end, of a const one.
     *
     * @return the iterator, or what the view has for its end.
     */
    template<typename Base = const View,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    decltype(ranges::cend(re_std::declval<Base&>()))
    end() const
    {
        return ranges::cend(m_base);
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
as_const_view(
    Range&&
) -> as_const_view<views::all_t<Range>>;

#endif

}  // ranges

using ranges::as_const_view;

// enable_borrowed_range<as_const_view<View> >
//   trait: as the view's own that it is made of.
template<typename View>
struct enable_borrowed_range<ranges::as_const_view<View> >
    : internal::is_borrowing<View>
{};

namespace internal
{

    // as_const_view_of
    //   trait: what views::as_const makes of a view, a Kept, that has elements
    // which are not const: an as_const_view.
    template<typename Range,
             typename Kept>
    struct as_const_view_of
    {
        static constexpr bool is_there = false;
    };

    // as_const_view_of<Range, empty_view<Type>>
    //   trait: a view of no const elements.
    template<typename Range,
             typename Type>
    struct as_const_view_of<Range, ranges::empty_view<Type> >
    {
        static constexpr bool is_there = true;

        // type
        //   type: the view's.
        typedef ranges::empty_view<const Type> type;

        /**
         * @brief Makes it.
         *
         * @return the view.
         */
        static RE_STD_CONSTEXPR
        type
        of(
            Range&&
        )
        {
            return type();
        }
    };

    // as_const_view_of<Range, span<Type, Extent>>
    //   trait: a span of const elements.
    template<typename    Range,
             typename    Type,
             std::size_t Extent>
    struct as_const_view_of<Range, span<Type, Extent> >
    {
        static constexpr bool is_there = true;

        // type
        //   type: the view's.
        typedef span<const Type, Extent> type;

        /**
         * @brief Makes it.
         *
         * @param[in] _range  the span.
         * @return the view.
         */
        static RE_STD_CONSTEXPR
        type
        of(
            Range&& _range
        )
        {
            return type(_range.data(), _range.size());
        }
    };

    // as_const_view_of<Range, ref_view<Of>>
    //   trait: a view of the same range as a const one, where the elements of
    // that are const.
    template<typename Range,
             typename Of>
    struct as_const_view_of<Range, ranges::ref_view<Of> >
    {
        static constexpr bool is_there = is_constant_range<const Of>::value;

        // type
        //   type: the view's.
        typedef ranges::ref_view<const Of> type;

        /**
         * @brief Makes it.
         *
         * @param[in] _range  the view.
         * @return the view.
         */
        static RE_STD_CONSTEXPR
        type
        of(
            Range&& _range
        )
        {
            return type(static_cast<const Of&>(_range.base()));
        }
    };

    // as_const_way
    //   trait: what views::as_const makes of a Range: 0 a view of it, for its
    // elements are const; 1 another view of the same, for what it is; 2 a view
    // of it as a const one; 3 an as_const_view.
    template<typename Range,
             typename Kept = typename remove_cvref<Range>::type>
    struct as_const_way
        : integral_constant<
              int,
              ( is_constant_range<ranges::views::all_t<Range> >::value
                ? 0
                : ( as_const_view_of<Range, Kept>::is_there
                    ? 1
                    : ( ( (is_lvalue_reference<Range>::value)     &&
                          (is_constant_range<const Kept>::value)  &&
                          (!is_view<Kept>::value) )
                        ? 2
                        : 3 ) ) )>
    {};

    // as_const_made
    //   trait: makes it: a view of the Range.
    template<typename Range,
             int      Way = as_const_way<Range>::value>
    struct as_const_made
    {
        // type
        //   type: the view's.
        typedef ranges::views::all_t<Range> type;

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
            return ranges::views::all(re_std::forward<Range>(_range));
        }
    };

    // as_const_made<Range, 1>
    //   trait: another view of the same.
    template<typename Range>
    struct as_const_made<Range, 1>
        : as_const_view_of<Range, typename remove_cvref<Range>::type>
    {};

    // as_const_made<Range, 2>
    //   trait: a view of the range as a const one.
    template<typename Range>
    struct as_const_made<Range, 2>
    {
        // type
        //   type: the view's.
        typedef ranges::ref_view<
            const typename remove_cvref<Range>::type> type;

        /**
         * @brief Makes it.
         *
         * @param[in] _range  the range.
         * @return the view.
         */
        static RE_STD_CONSTEXPR
        type
        of(
            Range&& _range
        )
        {
            return type(static_cast<
                const typename remove_cvref<Range>::type&>(_range));
        }
    };

    // as_const_made<Range, 3>
    //   trait: an as_const_view.
    template<typename Range>
    struct as_const_made<Range, 3>
    {
        // type
        //   type: the view's.
        typedef ranges::as_const_view<ranges::views::all_t<Range> > type;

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

    // as_const_fn
    //   struct: views::as_const.
    struct as_const_fn
        : ranges::range_adaptor_closure<as_const_fn>
    {
        /**
         * @brief Makes a view of a range whose elements are given as const.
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
        typename as_const_made<Range>::type
        operator()(
            Range&& _range
        ) const
        {
            return as_const_made<Range>::of(re_std::forward<Range>(_range));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // as_const
    //   object: makes a view whose elements are given as const.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::as_const_fn as_const{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_AS_CONST_VIEW_HPP

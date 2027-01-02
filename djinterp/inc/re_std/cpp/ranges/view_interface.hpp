/*******************************************************************************
* djinterp [re_std]                                           view_interface.hpp
*
* view_interface:
*   What a view has besides its begin and its end, made of the two: empty, size,
* front, back, data, [], cbegin and cend, and a test for whether it has an
* element; each where the view's iterators allow it. A class derives from
* view_interface of itself, and is a view by that.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::view_interface, part of re_std's
* <ranges>; it needs C++11 or later:
*
*     class my_view : public re_std::ranges::view_interface<my_view> { ... };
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
* path:      /inc/re_std/cpp/ranges/view_interface.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_VIEW_INTERFACE_HPP
#define RE_STD_RANGES_VIEW_INTERFACE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iterator_checks.hpp"   // is_sized_sentinel_for
#include "../iterator/range_operations.hpp"  // ranges::prev
#include "../memory/to_address.hpp"          // to_address
#include "../type_traits/type_traits.hpp"    // enable_if, is_...
#include "../utility/declval.hpp"            // declval
#include "./enable_view.hpp"                 // is_view_enabled
#include "./range_checks.hpp"                // is_range and its kin
#include "./range_difference_t.hpp"          // range_difference_t
#include "./range_reference_t.hpp"           // range_reference_t
#include "./ranges_access.hpp"               // ranges::begin, end, size
#include "./ranges_const_access.hpp"         // ranges::cbegin, cend


namespace re_std
{

namespace internal
{

    // is_in_one_piece
    //   trait: whether a range's iterators say that its elements are in one
    // piece: not here.
    template<typename Range,
             bool     IsRange = is_range<Range>::value>
    struct is_in_one_piece
        : false_type
    {};

    // is_in_one_piece<Range, true>
    //   trait: asks them.
    template<typename Range>
    struct is_in_one_piece<Range, true>
        : is_contiguous_iterator<ranges::iterator_t<Range> >
    {};

    // ends_at_once
    //   trait: whether the distance from a range's begin to its end is there at
    // once: not here.
    template<typename Range,
             bool     IsRange = is_range<Range>::value>
    struct ends_at_once
        : false_type
    {};

    // ends_at_once<Range, true>
    //   trait: asks the two.
    template<typename Range>
    struct ends_at_once<Range, true>
        : is_sized_sentinel_for<ranges::sentinel_t<Range>,
                                ranges::iterator_t<Range> >
    {};

}  // internal

namespace ranges
{

// view_interface
//   class: what a view Derived has when it has a begin and an end.
template<typename Derived>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((is_class<Derived>::value) &&
              (is_same<Derived, remove_cv_t<Derived> >::value))
#endif
class view_interface
{
    static_assert(is_class<Derived>::value,
        "re_std::ranges::view_interface<Derived>: Derived is the class that "
        "derives from it, neither const nor volatile");

public:
    /**
     * @brief Says whether a view has no element.
     *
     * @return true if it has none.
     */
    template<typename Self = Derived,
             typename enable_if<
                 ( (re_std::internal::is_sized_range<Self>::value) ||
                   (re_std::internal::is_forward_range<Self>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    bool
    empty()
    {
        return is_empty(static_cast<Self&>(*this),
                        re_std::internal::is_sized_range<Self>());
    }

    /**
     * @brief Says whether a const view has no element.
     *
     * @return true if it has none.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 ( (re_std::internal::is_sized_range<Self>::value) ||
                   (re_std::internal::is_forward_range<Self>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    bool
    empty() const
    {
        return is_empty(static_cast<Self&>(*this),
                        re_std::internal::is_sized_range<Self>());
    }

    /**
     * @brief Gives an iterator to the first element of a view, that does not
     *        let it be changed.
     *
     * @return the iterator.
     */
    template<typename Self = Derived,
             typename enable_if<
                 re_std::internal::is_input_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    decltype(ranges::cbegin(re_std::declval<Self&>()))
    cbegin()
    {
        return ranges::cbegin(static_cast<Self&>(*this));
    }

    /**
     * @brief Gives an iterator to the first element of a const view, that does
     *        not let it be changed.
     *
     * @return the iterator.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 re_std::internal::is_input_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    decltype(ranges::cbegin(re_std::declval<Self&>()))
    cbegin() const
    {
        return ranges::cbegin(static_cast<Self&>(*this));
    }

    /**
     * @brief Gives the end of a view for such an iterator.
     *
     * @return an iterator, or a sentinel for one.
     */
    template<typename Self = Derived,
             typename enable_if<
                 re_std::internal::is_input_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    decltype(ranges::cend(re_std::declval<Self&>()))
    cend()
    {
        return ranges::cend(static_cast<Self&>(*this));
    }

    /**
     * @brief Gives the end of a const view for such an iterator.
     *
     * @return an iterator, or a sentinel for one.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 re_std::internal::is_input_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    decltype(ranges::cend(re_std::declval<Self&>()))
    cend() const
    {
        return ranges::cend(static_cast<Self&>(*this));
    }

    /**
     * @brief Says whether a view has an element.
     *
     * @return true if it has one.
     */
    template<typename Self = Derived,
             typename = decltype(ranges::empty(
                 re_std::declval<Self&>()))>
    RE_STD_CONSTEXPR_CPP14 explicit
    operator bool()
    {
        return !ranges::empty(static_cast<Self&>(*this));
    }

    /**
     * @brief Says whether a const view has an element.
     *
     * @return true if it has one.
     */
    template<typename Self = const Derived,
             typename = decltype(ranges::empty(
                 re_std::declval<Self&>()))>
    RE_STD_CONSTEXPR explicit
    operator bool() const
    {
        return !ranges::empty(static_cast<Self&>(*this));
    }

    /**
     * @brief Gives a pointer to the elements of a view that has them in one
     *        piece.
     *
     * @return the pointer.
     */
    template<typename Self = Derived,
             typename enable_if<
                 re_std::internal::is_in_one_piece<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    decltype(re_std::to_address(ranges::begin(
        re_std::declval<Self&>())))
    data()
    {
        return re_std::to_address(ranges::begin(static_cast<Self&>(*this)));
    }

    /**
     * @brief Gives a pointer to the elements of a const view that has them in
     *        one piece.
     *
     * @return the pointer.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 re_std::internal::is_in_one_piece<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    decltype(re_std::to_address(ranges::begin(
        re_std::declval<Self&>())))
    data() const
    {
        return re_std::to_address(ranges::begin(static_cast<Self&>(*this)));
    }

    /**
     * @brief Says how many elements a view has: from its begin to its end.
     *
     * @return how many.
     */
    template<typename Self = Derived,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Self>::value) &&
                   (re_std::internal::ends_at_once<Self>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    typename make_unsigned<range_difference_t<Self> >::type
    size()
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Self> >::type>(
                ranges::end(static_cast<Self&>(*this)) -
                ranges::begin(static_cast<Self&>(*this)));
    }

    /**
     * @brief Says how many elements a const view has: from its begin to its
     *        end.
     *
     * @return how many.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Self>::value) &&
                   (re_std::internal::ends_at_once<Self>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    typename make_unsigned<range_difference_t<Self> >::type
    size() const
    {
        return static_cast<
            typename make_unsigned<range_difference_t<Self> >::type>(
                ranges::end(static_cast<Self&>(*this)) -
                ranges::begin(static_cast<Self&>(*this)));
    }

    /**
     * @brief Gives the first element of a view.
     *
     * @return what its iterators give.
     */
    template<typename Self = Derived,
             typename enable_if<
                 re_std::internal::is_forward_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_reference_t<Self>
    front()
    {
        return *ranges::begin(static_cast<Self&>(*this));
    }

    /**
     * @brief Gives the first element of a const view.
     *
     * @return what its iterators give.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 re_std::internal::is_forward_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    range_reference_t<Self>
    front() const
    {
        return *ranges::begin(static_cast<Self&>(*this));
    }

    /**
     * @brief Gives the last element of a view.
     *
     * @return what its iterators give.
     */
    template<typename Self = Derived,
             typename enable_if<
                 ( (re_std::internal::is_bidirectional_range<Self>::value) &&
                   (re_std::internal::is_common_range<Self>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_reference_t<Self>
    back()
    {
        return *ranges::prev(ranges::end(static_cast<Self&>(*this)));
    }

    /**
     * @brief Gives the last element of a const view.
     *
     * @return what its iterators give.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 ( (re_std::internal::is_bidirectional_range<Self>::value) &&
                   (re_std::internal::is_common_range<Self>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    range_reference_t<Self>
    back() const
    {
        return *ranges::prev(ranges::end(static_cast<Self&>(*this)));
    }

    /**
     * @brief Gives an element of a view by its number.
     *
     * @param[in] _index  the number.
     * @return what its iterators give.
     */
    template<typename Self = Derived,
             typename enable_if<
                 re_std::internal::is_random_access_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    range_reference_t<Self>
    operator[](
        range_difference_t<Self> _index
    )
    {
        return ranges::begin(static_cast<Self&>(*this))[_index];
    }

    /**
     * @brief Gives an element of a const view by its number.
     *
     * @param[in] _index  the number.
     * @return what its iterators give.
     */
    template<typename Self = const Derived,
             typename enable_if<
                 re_std::internal::is_random_access_range<Self>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    range_reference_t<Self>
    operator[](
        range_difference_t<Self> _index
    ) const
    {
        return ranges::begin(static_cast<Self&>(*this))[_index];
    }

private:
    /**
     * @brief Asks the size.
     *
     * @param[in] _self  the view.
     * @return true if it is 0.
     */
    template<typename Self>
    static RE_STD_CONSTEXPR
    bool
    is_empty(
        Self& _self,
        true_type
    )
    {
        return (ranges::size(_self) == 0);
    }

    /**
     * @brief Asks whether the begin is the end.
     *
     * @param[in] _self  the view.
     * @return true if it is.
     */
    template<typename Self>
    static RE_STD_CONSTEXPR
    bool
    is_empty(
        Self& _self,
        false_type
    )
    {
        return static_cast<bool>(ranges::begin(_self) == ranges::end(_self));
    }
};

}  // ranges

using ranges::view_interface;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_VIEW_INTERFACE_HPP

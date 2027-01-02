/*******************************************************************************
* djinterp [re_std]                                      ranges_const_access.hpp
*
* ranges::cbegin, cend, crbegin, crend and cdata:
*   ranges::begin and its kin, for elements that are looked at and not changed:
* of the range as a const one, where it is one then, by an iterator that gives
* nothing to change, whatever the range gives; as C++23 has them, at every
* level.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::cbegin and the others, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/ranges_const_access.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CONST_ACCESS_HPP
#define RE_STD_RANGES_CONST_ACCESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/basic_const_iterator.hpp"  // const_iterator
#include "../type_traits/type_traits.hpp"        // enable_if, is_...
#include "../utility/declval.hpp"                // declval
#include "./range_checks.hpp"                    // is_range and its kin
#include "./ranges_access.hpp"                   // ranges::begin, end, size


namespace re_std
{

namespace internal
{

    // const_access_range
    //   type: a const Range; the Range itself where only that is one that is
    // read, as one is that is changed by it.
    template<typename Range>
    using const_access_range = maybe_const<
        ( (is_input_range<const Range>::value) ||
          (!is_input_range<Range>::value) ),
        Range>;

    // const_access_begin, const_access_end
    //   type: the iterator, and the end, of what a range is looked at as.
    template<typename Range>
    using const_access_begin = decltype(ranges::begin(
        re_std::declval<const_access_range<Range>&>()));

    template<typename Range>
    using const_access_end = decltype(ranges::end(
        re_std::declval<const_access_range<Range>&>()));

    // const_access_rbegin, const_access_rend
    //   type: the same of one that is gone through backwards.
    template<typename Range>
    using const_access_rbegin = decltype(ranges::rbegin(
        re_std::declval<const_access_range<Range>&>()));

    template<typename Range>
    using const_access_rend = decltype(ranges::rend(
        re_std::declval<const_access_range<Range>&>()));

    // const_access_data
    //   type: a pointer to the elements that does not let them be changed.
    template<typename Range>
    using const_access_data = const typename remove_pointer<
        decltype(ranges::data(
            re_std::declval<const_access_range<Range>&>()))>::type*;

    // access_cbegin
    //   struct: ranges::cbegin.
    struct access_cbegin
    {
        /**
         * @brief Gives an iterator to the first element of a range, that does
         *        not let it be changed.
         *
         * @param[in] _range  the range.
         * @return the iterator.
         */
        template<typename Range,
                 typename Bare = typename remove_reference<Range>::type,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        const_iterator<const_access_begin<Bare> >
        operator()(
            Range&& _range
        ) const noexcept(
            noexcept(ranges::begin(
                static_cast<const_access_range<Bare>&>(_range))))
        {
            return const_iterator<const_access_begin<Bare> >(
                ranges::begin(
                    static_cast<const_access_range<Bare>&>(_range)));
        }
    };

    // access_cend
    //   struct: ranges::cend.
    struct access_cend
    {
        /**
         * @brief Gives the end of a range for such an iterator.
         *
         * @param[in] _range  the range.
         * @return an iterator, or a sentinel for one.
         */
        template<typename Range,
                 typename Bare = typename remove_reference<Range>::type,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        const_sentinel<const_access_end<Bare> >
        operator()(
            Range&& _range
        ) const noexcept(
            noexcept(ranges::end(
                static_cast<const_access_range<Bare>&>(_range))))
        {
            return const_sentinel<const_access_end<Bare> >(
                ranges::end(
                    static_cast<const_access_range<Bare>&>(_range)));
        }
    };

    // access_crbegin
    //   struct: ranges::crbegin.
    struct access_crbegin
    {
        /**
         * @brief Gives such an iterator to the last element, that goes
         *        backwards.
         *
         * @param[in] _range  the range.
         * @return the iterator.
         */
        template<typename Range,
                 typename Bare = typename remove_reference<Range>::type,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        const_iterator<const_access_rbegin<Bare> >
        operator()(
            Range&& _range
        ) const noexcept(
            noexcept(ranges::rbegin(
                static_cast<const_access_range<Bare>&>(_range))))
        {
            return const_iterator<const_access_rbegin<Bare> >(
                ranges::rbegin(
                    static_cast<const_access_range<Bare>&>(_range)));
        }
    };

    // access_crend
    //   struct: ranges::crend.
    struct access_crend
    {
        /**
         * @brief Gives the end of a range that is gone through so.
         *
         * @param[in] _range  the range.
         * @return an iterator, or a sentinel for one.
         */
        template<typename Range,
                 typename Bare = typename remove_reference<Range>::type,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        const_sentinel<const_access_rend<Bare> >
        operator()(
            Range&& _range
        ) const noexcept(
            noexcept(ranges::rend(
                static_cast<const_access_range<Bare>&>(_range))))
        {
            return const_sentinel<const_access_rend<Bare> >(
                ranges::rend(
                    static_cast<const_access_range<Bare>&>(_range)));
        }
    };

    // access_cdata
    //   struct: ranges::cdata.
    struct access_cdata
    {
        /**
         * @brief Gives a pointer to the elements of a range, that does not let
         *        them be changed.
         *
         * @param[in] _range  the range.
         * @return the pointer.
         */
        template<typename Range,
                 typename Bare = typename remove_reference<Range>::type,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        const_access_data<Bare>
        operator()(
            Range&& _range
        ) const noexcept(
            noexcept(ranges::data(
                static_cast<const_access_range<Bare>&>(_range))))
        {
            return ranges::data(static_cast<const_access_range<Bare>&>(_range));
        }
    };

}  // internal

namespace ranges
{

inline namespace cpo
{

    // cbegin
    //   object: the first element of a range, not to be changed.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_cbegin cbegin{};

    // cend
    //   object: the end of a range, for cbegin.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_cend cend{};

    // crbegin
    //   object: the last element of a range, not to be changed, to go backwards
    // from.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_crbegin crbegin{};

    // crend
    //   object: the end of a range, for crbegin.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_crend crend{};

    // cdata
    //   object: a pointer to the elements of a range, not to be changed.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_cdata cdata{};

}  // cpo

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CONST_ACCESS_HPP

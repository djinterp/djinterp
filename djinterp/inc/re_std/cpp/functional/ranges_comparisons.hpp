/*******************************************************************************
* djinterp [re_std]                                       ranges_comparisons.hpp
*
* ranges::equal_to, ranges::less and their kin, for the algorithms of ranges:
*   ranges::equal_to, not_equal_to, less, greater, less_equal and greater_equal
* compare any two values that can be compared by all of the operators, not by
* the one that is needed alone, and only by == and <. Each is what an algorithm
* of namespace ranges compares by unless it is told otherwise.
*
*   Two pointers are ordered by their addresses, those of different objects too.
*
*   std's are C++20's; these are there from C++11, where a common reference of
* the two types is not asked for.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::less and the others, part of
* re_std's <functional>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/functional/ranges_comparisons.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_RANGES_COMPARISONS_HPP
#define RE_STD_FUNCTIONAL_RANGES_COMPARISONS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../cstdint/cstdint.hpp"          // uintptr_t
#include "../type_traits/type_traits.hpp"  // enable_if, is_...,
                                                     // void_t
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "../utility/declval.hpp"                    // declval

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "../concepts/equality_comparable_with.hpp"  // the concept
    #include "../concepts/totally_ordered_with.hpp"      // the concept
#else
    #include "../concepts/concept_traits.hpp"  // compares_equal, ...
#endif


namespace re_std
{

namespace internal
{

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_ranges_equal
    //   trait: equality_comparable_with.
    template<typename T,
             typename U>
    struct is_ranges_equal
        : integral_constant<bool, equality_comparable_with<T, U> >
    {};

    // is_ranges_ordered
    //   trait: totally_ordered_with.
    template<typename T,
             typename U>
    struct is_ranges_ordered
        : integral_constant<bool, totally_ordered_with<T, U> >
    {};

#else

    // orders_with
    //   trait: whether a const TypeA and a const TypeB can be compared by <, >,
    // <= and >=, both ways round.
    template<typename TypeA,
             typename TypeB,
             typename = void>
    struct orders_with
        : false_type
    {};

    // orders_with<TypeA, TypeB, void_t<...>>
    //   trait: true.
    template<typename TypeA,
             typename TypeB>
    struct orders_with<
        TypeA,
        TypeB,
        void_t<decltype(re_std::declval<const_lvalue<TypeA> >() <
                        re_std::declval<const_lvalue<TypeB> >()),
               decltype(re_std::declval<const_lvalue<TypeA> >() >
                        re_std::declval<const_lvalue<TypeB> >()),
               decltype(re_std::declval<const_lvalue<TypeA> >() <=
                        re_std::declval<const_lvalue<TypeB> >()),
               decltype(re_std::declval<const_lvalue<TypeA> >() >=
                        re_std::declval<const_lvalue<TypeB> >()),
               decltype(re_std::declval<const_lvalue<TypeB> >() <
                        re_std::declval<const_lvalue<TypeA> >()),
               decltype(re_std::declval<const_lvalue<TypeB> >() >
                        re_std::declval<const_lvalue<TypeA> >()),
               decltype(re_std::declval<const_lvalue<TypeB> >() <=
                        re_std::declval<const_lvalue<TypeA> >()),
               decltype(re_std::declval<const_lvalue<TypeB> >() >=
                        re_std::declval<const_lvalue<TypeA> >())> >
        : true_type
    {};

    // is_ranges_equal
    //   trait: whether each type can be compared with itself and with the other
    // by == and !=.
    template<typename T,
             typename U>
    struct is_ranges_equal
        : conjunction<compares_equal<T, T>,
                      compares_equal<U, U>,
                      compares_equal<T, U> >
    {};

    // is_ranges_ordered
    //   trait: whether the same goes for all six comparisons.
    template<typename T,
             typename U>
    struct is_ranges_ordered
        : conjunction<is_ranges_equal<T, U>,
                      orders_with<T, T>,
                      orders_with<U, U>,
                      orders_with<T, U> >
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // are_two_pointers
    //   trait: whether two operands are pointers to objects, which the built-in
    // < orders only within one array.
    template<typename T,
             typename U>
    struct are_two_pointers
        : integral_constant<
              bool,
              ( (is_pointer<typename remove_cvref<T>::type>::value)  &&
                (is_pointer<typename remove_cvref<U>::type>::value)  &&
                (is_convertible<T, const volatile void*>::value)     &&
                (is_convertible<U, const volatile void*>::value) )>
    {};

    /**
     * @brief Compares two values by ==.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return _t == _u.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR
    bool
    ranges_equal(
        T&& _t,
        U&& _u
    ) noexcept(noexcept(bool(static_cast<T&&>(_t) == static_cast<U&&>(_u))))
    {
        return static_cast<T&&>(_t) == static_cast<U&&>(_u);
    }

    /**
     * @brief Compares two values by <.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return _t < _u.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR
    typename enable_if<!are_two_pointers<T, U>::value, bool>::type
    ranges_less(
        T&& _t,
        U&& _u
    ) noexcept(noexcept(bool(static_cast<T&&>(_t) < static_cast<U&&>(_u))))
    {
        return static_cast<T&&>(_t) < static_cast<U&&>(_u);
    }

    /**
     * @brief Compares two pointers by their addresses, so that those of
     *        different objects are in one order too.
     *
     * @param[in] _t  the left pointer.
     * @param[in] _u  the right pointer.
     * @return whether _t comes before _u.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<are_two_pointers<T, U>::value, bool>::type
    ranges_less(
        T&& _t,
        U&& _u
    ) noexcept
    {
        if (re_std::is_constant_evaluated())
        {
            return (_t < _u);
        }

        return ( reinterpret_cast<uintptr_t>(
                     static_cast<const volatile void*>(_t)) <
                 reinterpret_cast<uintptr_t>(
                     static_cast<const volatile void*>(_u)) );
    }

}  // internal

namespace ranges
{

    // equal_to
    //   struct: tells whether two values are equal.
    struct equal_to
    {
        /**
         * @brief Compares two values.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return true if they are equal.
         */
        template<typename T,
                 typename U>
        RE_STD_CONSTEXPR
        typename enable_if<
            re_std::internal::is_ranges_equal<T, U>::value,
            bool>::type
        operator()(
            T&& _t,
            U&& _u
        ) const noexcept(noexcept(bool(re_std::declval<T>() ==
                                       re_std::declval<U>())))
        {
            return re_std::internal::ranges_equal(static_cast<T&&>(_t),
                                                  static_cast<U&&>(_u));
        }

        // is_transparent
        //   type: marks the object for containers to look keys of other types
        // up by.
        typedef void is_transparent;
    };

    // not_equal_to
    //   struct: tells whether two values are not equal.
    struct not_equal_to
    {
        /**
         * @brief Compares two values.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return true if they are not.
         */
        template<typename T,
                 typename U>
        RE_STD_CONSTEXPR
        typename enable_if<
            re_std::internal::is_ranges_equal<T, U>::value,
            bool>::type
        operator()(
            T&& _t,
            U&& _u
        ) const noexcept(noexcept(bool(re_std::declval<T>() ==
                                       re_std::declval<U>())))
        {
            return !re_std::internal::ranges_equal(static_cast<T&&>(_t),
                                                   static_cast<U&&>(_u));
        }

        // is_transparent
        //   type: marks the object for containers to look keys of other types
        // up by.
        typedef void is_transparent;
    };

    // less
    //   struct: tells whether one value is less than another.
    struct less
    {
        /**
         * @brief Compares two values.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return true if _t is less than _u.
         */
        template<typename T,
                 typename U>
        RE_STD_CONSTEXPR
        typename enable_if<
            re_std::internal::is_ranges_ordered<T, U>::value,
            bool>::type
        operator()(
            T&& _t,
            U&& _u
        ) const noexcept(noexcept(bool(re_std::declval<T>() <
                                       re_std::declval<U>())))
        {
            return re_std::internal::ranges_less(static_cast<T&&>(_t),
                                                 static_cast<U&&>(_u));
        }

        // is_transparent
        //   type: marks the object for containers to look keys of other types
        // up by.
        typedef void is_transparent;
    };

    // greater
    //   struct: tells whether one value is greater than another.
    struct greater
    {
        /**
         * @brief Compares two values.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return true if _t is greater than _u.
         */
        template<typename T,
                 typename U>
        RE_STD_CONSTEXPR
        typename enable_if<
            re_std::internal::is_ranges_ordered<T, U>::value,
            bool>::type
        operator()(
            T&& _t,
            U&& _u
        ) const noexcept(noexcept(bool(re_std::declval<U>() <
                                       re_std::declval<T>())))
        {
            return re_std::internal::ranges_less(static_cast<U&&>(_u),
                                                 static_cast<T&&>(_t));
        }

        // is_transparent
        //   type: marks the object for containers to look keys of other types
        // up by.
        typedef void is_transparent;
    };

    // less_equal
    //   struct: tells whether one value is not greater than another.
    struct less_equal
    {
        /**
         * @brief Compares two values.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return true if _t is not greater than _u.
         */
        template<typename T,
                 typename U>
        RE_STD_CONSTEXPR
        typename enable_if<
            re_std::internal::is_ranges_ordered<T, U>::value,
            bool>::type
        operator()(
            T&& _t,
            U&& _u
        ) const noexcept(noexcept(bool(re_std::declval<U>() <
                                       re_std::declval<T>())))
        {
            return !re_std::internal::ranges_less(static_cast<U&&>(_u),
                                                  static_cast<T&&>(_t));
        }

        // is_transparent
        //   type: marks the object for containers to look keys of other types
        // up by.
        typedef void is_transparent;
    };

    // greater_equal
    //   struct: tells whether one value is not less than another.
    struct greater_equal
    {
        /**
         * @brief Compares two values.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return true if _t is not less than _u.
         */
        template<typename T,
                 typename U>
        RE_STD_CONSTEXPR
        typename enable_if<
            re_std::internal::is_ranges_ordered<T, U>::value,
            bool>::type
        operator()(
            T&& _t,
            U&& _u
        ) const noexcept(noexcept(bool(re_std::declval<T>() <
                                       re_std::declval<U>())))
        {
            return !re_std::internal::ranges_less(static_cast<T&&>(_t),
                                                  static_cast<U&&>(_u));
        }

        // is_transparent
        //   type: marks the object for containers to look keys of other types
        // up by.
        typedef void is_transparent;
    };

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_RANGES_COMPARISONS_HPP

/*******************************************************************************
* djinterp [re_std]                                          variant_compare.hpp
*
* The six comparisons of variants:
*   By which alternative they hold, in the order of the types, and a variant
* without a value before any other; and of two that hold the same, by the
* alternative's own operator of the same name. An operator is there where every
* alternative has it.
*
* HOW TO USE
* ----------
*   Include this header for the comparisons of re_std::variant, part of re_std's
* <variant>; it needs C++11 or later. <=> is in variant_three_way.hpp.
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
* path:      /inc/re_std/cpp/variant/variant_compare.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_COMPARE_HPP
#define RE_STD_VARIANT_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "../utility/as_bool.hpp"          // as_bool
#include "../utility/declval.hpp"          // declval
#include "./variant.hpp"                   // variant
#include "./variant_dispatch.hpp"          // variant_switch
#include "./variant_visitation.hpp"        // variant_access


namespace re_std
{

namespace internal
{

    // variant_equals
    //   trait: whether == takes two const Types, and gives what converts to
    // bool: not here.
    template<typename Type,
             typename = void>
    struct variant_equals
        : false_type
    {};

    // variant_equals<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct variant_equals<
        Type,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() ==
                     re_std::declval<const Type&>()),
            bool>::value>::type>
        : true_type
    {};

    // variant_step_equals
    //   struct: the step that compares two alternatives of one number by ==.
    struct variant_step_equals
    {
        /**
         * @brief Compares alternative Index of two variants.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right one.
         * @return what == says.
         */
        template<std::size_t Index,
                 typename    Variant>
        static RE_STD_CONSTEXPR_CPP14
        bool
        at(
            const Variant& _a,
            const Variant& _b
        )
        {
            return internal::as_bool(variant_access::at<Index>(_a) ==
                                    variant_access::at<Index>(_b));
        }
    };

    // variant_differs
    //   trait: whether != takes two const Types, and gives what converts to
    // bool: not here.
    template<typename Type,
             typename = void>
    struct variant_differs
        : false_type
    {};

    // variant_differs<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct variant_differs<
        Type,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() !=
                     re_std::declval<const Type&>()),
            bool>::value>::type>
        : true_type
    {};

    // variant_step_differs
    //   struct: the step that compares two alternatives of one number by !=.
    struct variant_step_differs
    {
        /**
         * @brief Compares alternative Index of two variants.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right one.
         * @return what != says.
         */
        template<std::size_t Index,
                 typename    Variant>
        static RE_STD_CONSTEXPR_CPP14
        bool
        at(
            const Variant& _a,
            const Variant& _b
        )
        {
            return internal::as_bool(variant_access::at<Index>(_a) !=
                                    variant_access::at<Index>(_b));
        }
    };

    // variant_is_less
    //   trait: whether < takes two const Types, and gives what converts to
    // bool: not here.
    template<typename Type,
             typename = void>
    struct variant_is_less
        : false_type
    {};

    // variant_is_less<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct variant_is_less<
        Type,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() <
                     re_std::declval<const Type&>()),
            bool>::value>::type>
        : true_type
    {};

    // variant_step_is_less
    //   struct: the step that compares two alternatives of one number by <.
    struct variant_step_is_less
    {
        /**
         * @brief Compares alternative Index of two variants.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right one.
         * @return what < says.
         */
        template<std::size_t Index,
                 typename    Variant>
        static RE_STD_CONSTEXPR_CPP14
        bool
        at(
            const Variant& _a,
            const Variant& _b
        )
        {
            return internal::as_bool(variant_access::at<Index>(_a) <
                                    variant_access::at<Index>(_b));
        }
    };

    // variant_is_greater
    //   trait: whether > takes two const Types, and gives what converts to
    // bool: not here.
    template<typename Type,
             typename = void>
    struct variant_is_greater
        : false_type
    {};

    // variant_is_greater<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct variant_is_greater<
        Type,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() >
                     re_std::declval<const Type&>()),
            bool>::value>::type>
        : true_type
    {};

    // variant_step_is_greater
    //   struct: the step that compares two alternatives of one number by >.
    struct variant_step_is_greater
    {
        /**
         * @brief Compares alternative Index of two variants.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right one.
         * @return what > says.
         */
        template<std::size_t Index,
                 typename    Variant>
        static RE_STD_CONSTEXPR_CPP14
        bool
        at(
            const Variant& _a,
            const Variant& _b
        )
        {
            return internal::as_bool(variant_access::at<Index>(_a) >
                                    variant_access::at<Index>(_b));
        }
    };

    // variant_is_less_or_equal
    //   trait: whether <= takes two const Types, and gives what converts to
    // bool: not here.
    template<typename Type,
             typename = void>
    struct variant_is_less_or_equal
        : false_type
    {};

    // variant_is_less_or_equal<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct variant_is_less_or_equal<
        Type,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() <=
                     re_std::declval<const Type&>()),
            bool>::value>::type>
        : true_type
    {};

    // variant_step_is_less_or_equal
    //   struct: the step that compares two alternatives of one number by <=.
    struct variant_step_is_less_or_equal
    {
        /**
         * @brief Compares alternative Index of two variants.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right one.
         * @return what <= says.
         */
        template<std::size_t Index,
                 typename    Variant>
        static RE_STD_CONSTEXPR_CPP14
        bool
        at(
            const Variant& _a,
            const Variant& _b
        )
        {
            return internal::as_bool(variant_access::at<Index>(_a) <=
                                    variant_access::at<Index>(_b));
        }
    };

    // variant_is_greater_or_equal
    //   trait: whether >= takes two const Types, and gives what converts to
    // bool: not here.
    template<typename Type,
             typename = void>
    struct variant_is_greater_or_equal
        : false_type
    {};

    // variant_is_greater_or_equal<Type, enable_if<...>>
    //   trait: true.
    template<typename Type>
    struct variant_is_greater_or_equal<
        Type,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() >=
                     re_std::declval<const Type&>()),
            bool>::value>::type>
        : true_type
    {};

    // variant_step_is_greater_or_equal
    //   struct: the step that compares two alternatives of one number by >=.
    struct variant_step_is_greater_or_equal
    {
        /**
         * @brief Compares alternative Index of two variants.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right one.
         * @return what >= says.
         */
        template<std::size_t Index,
                 typename    Variant>
        static RE_STD_CONSTEXPR_CPP14
        bool
        at(
            const Variant& _a,
            const Variant& _b
        )
        {
            return internal::as_bool(variant_access::at<Index>(_a) >=
                                    variant_access::at<Index>(_b));
        }
    };

}  // internal

/**
 * @brief Compares two variants by ==: by which alternative they hold, one
 *        without a value before any other, and then by the alternative's ==.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right one.
 * @return what that says.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    internal::variant_all<internal::variant_equals, Types...>::value,
    bool>::type
operator==(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    if (_a.index() != _b.index())
    {
        return false;
    }

    if (_a.valueless_by_exception())
    {
        return true;
    }

    return internal::variant_switch<
        bool,
        internal::variant_step_equals,
        0,
        sizeof...(Types)>::call(_a.index(),
                                _a,
                                _b);
}

/**
 * @brief Compares two variants by !=: by which alternative they hold, one
 *        without a value before any other, and then by the alternative's !=.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right one.
 * @return what that says.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    internal::variant_all<internal::variant_differs, Types...>::value,
    bool>::type
operator!=(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    if (_a.index() != _b.index())
    {
        return true;
    }

    if (_a.valueless_by_exception())
    {
        return false;
    }

    return internal::variant_switch<
        bool,
        internal::variant_step_differs,
        0,
        sizeof...(Types)>::call(_a.index(),
                                _a,
                                _b);
}

/**
 * @brief Compares two variants by <: by which alternative they hold, one
 *        without a value before any other, and then by the alternative's <.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right one.
 * @return what that says.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    internal::variant_all<internal::variant_is_less, Types...>::value,
    bool>::type
operator<(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    if (_b.valueless_by_exception())
    {
        return false;
    }

    if (_a.valueless_by_exception())
    {
        return true;
    }

    if (_a.index() != _b.index())
    {
        return (_a.index() < _b.index());
    }

    return internal::variant_switch<
        bool,
        internal::variant_step_is_less,
        0,
        sizeof...(Types)>::call(_a.index(),
                                _a,
                                _b);
}

/**
 * @brief Compares two variants by >: by which alternative they hold, one
 *        without a value before any other, and then by the alternative's >.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right one.
 * @return what that says.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    internal::variant_all<internal::variant_is_greater, Types...>::value,
    bool>::type
operator>(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    if (_a.valueless_by_exception())
    {
        return false;
    }

    if (_b.valueless_by_exception())
    {
        return true;
    }

    if (_a.index() != _b.index())
    {
        return (_a.index() > _b.index());
    }

    return internal::variant_switch<
        bool,
        internal::variant_step_is_greater,
        0,
        sizeof...(Types)>::call(_a.index(),
                                _a,
                                _b);
}

/**
 * @brief Compares two variants by <=: by which alternative they hold, one
 *        without a value before any other, and then by the alternative's <=.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right one.
 * @return what that says.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    internal::variant_all<internal::variant_is_less_or_equal, Types...>::value,
    bool>::type
operator<=(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    if (_a.valueless_by_exception())
    {
        return true;
    }

    if (_b.valueless_by_exception())
    {
        return false;
    }

    if (_a.index() != _b.index())
    {
        return (_a.index() < _b.index());
    }

    return internal::variant_switch<
        bool,
        internal::variant_step_is_less_or_equal,
        0,
        sizeof...(Types)>::call(_a.index(),
                                _a,
                                _b);
}

/**
 * @brief Compares two variants by >=: by which alternative they hold, one
 *        without a value before any other, and then by the alternative's >=.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right one.
 * @return what that says.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP14
typename enable_if<
    internal::variant_all<internal::variant_is_greater_or_equal,
                          Types...>::value,
    bool>::type
operator>=(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    if (_b.valueless_by_exception())
    {
        return true;
    }

    if (_a.valueless_by_exception())
    {
        return false;
    }

    if (_a.index() != _b.index())
    {
        return (_a.index() > _b.index());
    }

    return internal::variant_switch<
        bool,
        internal::variant_step_is_greater_or_equal,
        0,
        sizeof...(Types)>::call(_a.index(),
                                _a,
                                _b);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_COMPARE_HPP

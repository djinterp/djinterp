/*******************************************************************************
* djinterp [re_std]                                         expected_compare.hpp
*
* == and != for expected:
*   Two expecteds are equal where both hold a value and the values are, or both
* an error and the errors are; an expected equals a value that it holds, or an
* unexpected whose error it holds. Each is there where the members that it
* compares have a == whose answer is a bool, as C++26 asks (P3379).
*
* HOW TO USE
* ----------
*   Include this header for re_std::expected's comparisons, part of re_std's
* <expected>. != is written out below C++20 alone: from there the compiler makes
* it of ==.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/expected/expected_compare.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT CAN BE COMPARED
    --------------------
2.  EQUAL
    -----
3.  NOT EQUAL
    ---------
*/

#ifndef RE_STD_EXPECTED_COMPARE_HPP
#define RE_STD_EXPECTED_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "../type_traits/enable_if.hpp"  // enable_if
#include "../type_traits/remove_cv.hpp"  // remove_cv
#include "../utility/as_bool.hpp"        // as_bool
#include "./expected.hpp"                // expected
#include "./unexpected.hpp"              // unexpected

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../type_traits/type_traits.hpp"  // conjunction, is_convertible
    #include "../utility/declval.hpp"          // declval
#endif


namespace re_std
{


//==============================================================================
// 1.  WHAT CAN BE COMPARED
//==============================================================================

namespace internal
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // equals_as_bool
    //   trait: whether a const Left and a const Right have a == that says what
    // converts to bool: not here.
    template<typename Left,
             typename Right,
             typename = void>
    struct equals_as_bool
        : false_type
    {};

    // equals_as_bool<Left, Right, void_t<...>>
    //   trait: whether it does.
    template<typename Left,
             typename Right>
    struct equals_as_bool<
        Left,
        Right,
        void_t<decltype(re_std::declval<const Left&>() ==
                        re_std::declval<const Right&>())> >
        : is_convertible<decltype(re_std::declval<const Left&>() ==
                                  re_std::declval<const Right&>()),
                         bool>
    {};

    // expecteds_equal
    //   trait: whether two expecteds are compared.
    template<typename Type1,
             typename Error1,
             typename Type2,
             typename Error2>
    struct expecteds_equal
        : conjunction<equals_as_bool<Type1, Type2>,
                      equals_as_bool<Error1, Error2> >
    {};

    // expecteds_equal<void, Error1, void, Error2>
    //   trait: the same of two that hold no value.
    template<typename Error1,
             typename Error2>
    struct expecteds_equal<void, Error1, void, Error2>
        : equals_as_bool<Error1, Error2>
    {};

    // expecteds_equal<void, Error1, Type2, Error2>
    //   trait: one that holds none is not compared with one that does.
    template<typename Error1,
             typename Type2,
             typename Error2>
    struct expecteds_equal<void, Error1, Type2, Error2>
        : false_type
    {};

    // expecteds_equal<Type1, Error1, void, Error2>
    //   trait: the same, the other way round.
    template<typename Type1,
             typename Error1,
             typename Error2>
    struct expecteds_equal<Type1, Error1, void, Error2>
        : false_type
    {};

    // expected_equals
    //   trait: whether an expected of a Type is compared with an Other as its
    // value: not with another expected, nor with an unexpected.
    template<typename Type,
             typename Other>
    struct expected_equals
        : conjunction<negation<is_void<Type> >,
                      negation<is_expected<Other> >,
                      negation<is_unexpected<Other> >,
                      equals_as_bool<Type, Other> >
    {};

#else

    // equals_as_bool
    //   trait: whether two are compared; C++98 cannot ask, and says that all
    // are.
    template<typename Left,
             typename Right>
    struct equals_as_bool
    {
        static const bool value = true;
    };

    // expecteds_equal
    //   trait: whether two expecteds are compared.
    template<typename Type1,
             typename Error1,
             typename Type2,
             typename Error2>
    struct expecteds_equal
    {
        static const bool value = true;
    };

    // expected_equals
    //   trait: whether an expected of a Type is compared with an Other as its
    // value: here with any.
    template<typename Type,
             typename Other>
    struct expected_equals
    {
        static const bool value = true;
    };

    // expected_equals<Type, expected<Other, Error>>
    //   trait: not with another expected.
    template<typename Type,
             typename Other,
             typename Error>
    struct expected_equals<Type, expected<Other, Error> >
    {
        static const bool value = false;
    };

    // expected_equals<Type, unexpected<Error>>
    //   trait: nor with an unexpected.
    template<typename Type,
             typename Error>
    struct expected_equals<Type, unexpected<Error> >
    {
        static const bool value = false;
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // expected_values
    //   struct: compares the values of two expecteds.
    template<typename Type>
    struct expected_values
    {
        /**
         * @brief Compares them.
         *
         * @param[in] _a  the left expected.
         * @param[in] _b  the right one.
         * @return whether they are equal.
         */
        template<typename Left,
                 typename Right>
        static RE_STD_CONSTEXPR
        bool
        equal(
            const Left&  _a,
            const Right& _b
        )
        {
            return internal::as_bool(*_a == *_b);
        }
    };

    // expected_values<void>
    //   struct: there are none: nothing equals nothing.
    template<>
    struct expected_values<void>
    {
        /**
         * @brief Says that they are equal.
         *
         * @return true.
         */
        template<typename Left,
                 typename Right>
        static RE_STD_CONSTEXPR
        bool
        equal(
            const Left&,
            const Right&
        )
        {
            return true;
        }
    };

}  // internal


//==============================================================================
// 2.  EQUAL
//==============================================================================

/**
 * @brief Compares two expecteds: equal where both hold a value and the values
 *        are, or both an error and the errors are.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return true if they are equal.
 */
template<typename Type1,
         typename Error1,
         typename Type2,
         typename Error2>
RE_STD_CONSTEXPR
typename enable_if<
    internal::expecteds_equal<typename remove_cv<Type1>::type,
                              Error1,
                              typename remove_cv<Type2>::type,
                              Error2>::value,
    bool>::type
operator==(
    const expected<Type1, Error1>& _a,
    const expected<Type2, Error2>& _b
)
{
    return ( (_a.has_value() == _b.has_value()) &&
             ( (_a.has_value())
               ? internal::expected_values<
                     typename remove_cv<Type1>::type>::equal(_a, _b)
               : internal::as_bool(_a.error() == _b.error()) ) );
}

/**
 * @brief Compares an expected with a value.
 *
 * @param[in] _a  the expected.
 * @param[in] _b  the value.
 * @return true if it holds one that equals _b.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::expected_equals<Type, Other>::value,
    bool>::type
operator==(
    const expected<Type, Error>& _a,
    const Other&                 _b
)
{
    return ( (_a.has_value()) &&
             (internal::as_bool(*_a == _b)) );
}

/**
 * @brief Compares an expected with an error, by its name.
 *
 * @param[in] _a  the expected.
 * @param[in] _b  the unexpected.
 * @return true if it holds one that equals _b's.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::equals_as_bool<Error, Other>::value,
    bool>::type
operator==(
    const expected<Type, Error>& _a,
    const unexpected<Other>&     _b
)
{
    return ( (!_a.has_value()) &&
             (internal::as_bool(_a.error() == _b.error())) );
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Compares a value with an expected.
 *
 * @param[in] _a  the value.
 * @param[in] _b  the expected.
 * @return true if it holds one that equals _a.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::expected_equals<Type, Other>::value,
    bool>::type
operator==(
    const Other&                 _a,
    const expected<Type, Error>& _b
)
{
    return (_b == _a);
}

/**
 * @brief Compares an error, by its name, with an expected.
 *
 * @param[in] _a  the unexpected.
 * @param[in] _b  the expected.
 * @return true if it holds one that equals _a's.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::equals_as_bool<Error, Other>::value,
    bool>::type
operator==(
    const unexpected<Other>&     _a,
    const expected<Type, Error>& _b
)
{
    return (_b == _a);
}

//==============================================================================
// 3.  NOT EQUAL
//==============================================================================

/**
 * @brief Compares two expecteds.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return true if they are not equal.
 */
template<typename Type1,
         typename Error1,
         typename Type2,
         typename Error2>
RE_STD_CONSTEXPR
typename enable_if<
    internal::expecteds_equal<typename remove_cv<Type1>::type,
                              Error1,
                              typename remove_cv<Type2>::type,
                              Error2>::value,
    bool>::type
operator!=(
    const expected<Type1, Error1>& _a,
    const expected<Type2, Error2>& _b
)
{
    return !(_a == _b);
}

/**
 * @brief Compares an expected with a value.
 *
 * @param[in] _a  the expected.
 * @param[in] _b  the value.
 * @return true if it holds none that equals _b.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::expected_equals<Type, Other>::value,
    bool>::type
operator!=(
    const expected<Type, Error>& _a,
    const Other&                 _b
)
{
    return !(_a == _b);
}

/**
 * @brief Compares a value with an expected.
 *
 * @param[in] _a  the value.
 * @param[in] _b  the expected.
 * @return true if it holds none that equals _a.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::expected_equals<Type, Other>::value,
    bool>::type
operator!=(
    const Other&                 _a,
    const expected<Type, Error>& _b
)
{
    return !(_b == _a);
}

/**
 * @brief Compares an expected with an error, by its name.
 *
 * @param[in] _a  the expected.
 * @param[in] _b  the unexpected.
 * @return true if it holds none that equals _b's.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::equals_as_bool<Error, Other>::value,
    bool>::type
operator!=(
    const expected<Type, Error>& _a,
    const unexpected<Other>&     _b
)
{
    return !(_a == _b);
}

/**
 * @brief Compares an error, by its name, with an expected.
 *
 * @param[in] _a  the unexpected.
 * @param[in] _b  the expected.
 * @return true if it holds none that equals _a's.
 */
template<typename Type,
         typename Error,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::equals_as_bool<Error, Other>::value,
    bool>::type
operator!=(
    const unexpected<Other>&     _a,
    const expected<Type, Error>& _b
)
{
    return !(_b == _a);
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_EXPECTED_COMPARE_HPP

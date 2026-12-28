/*******************************************************************************
* djinterp [re_std]                                               unexpected.hpp
*
* unexpected<E>:
*   An error, by a name of its own: what an expected<T, E> is made of, or
* assigned, where it is to hold an error and not a value, whatever types the two
* are of.
*   Below C++11 it is a class of its own, at the end of this header, which takes
* its error and gives it back by copy.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unexpected, part of re_std's <expected>:
*
*     re_std::expected<int, std::string>
*     parse(const char* _text)
*     {
*         ...
*         return re_std::unexpected<std::string>("no number");
*     }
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
* path:      /inc/re_std/cpp/expected/unexpected.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNEXPECTED
    ----------
2.  DEDUCTION GUIDE
    ---------------
3.  UNEXPECTED BELOW C++11
    ----------------------
*/

#ifndef RE_STD_EXPECTED_UNEXPECTED_HPP
#define RE_STD_EXPECTED_UNEXPECTED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
// re_std
#include "../optional/in_place.hpp"        // in_place_t
#include "../type_traits/type_traits.hpp"  // conjunction, is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/move.hpp"             // move
#include "../utility/swap.hpp"             // internal::swap_values


namespace re_std
{


//==============================================================================
// 1.  UNEXPECTED
//==============================================================================

template<typename Error>
class unexpected;

namespace internal
{

    // is_unexpected
    //   trait: whether a type is an unexpected: not here.
    template<typename Type>
    struct is_unexpected
        : false_type
    {};

    // is_unexpected<unexpected<Error>>
    //   trait: true.
    template<typename Error>
    struct is_unexpected<unexpected<Error> >
        : true_type
    {};

    // is_kept_in_unexpected
    //   trait: whether an unexpected, and so an expected, may hold an Error.
    template<typename Error>
    struct is_kept_in_unexpected
        : integral_constant<bool,
              ( (is_object<Error>::value)                             &&
                (!is_array<Error>::value)                             &&
                (is_same<Error,
                         typename remove_cv<Error>::type>::value)     &&
                (!is_unexpected<Error>::value) )>
    {};

    // unexpected_takes
    //   trait: whether an unexpected<Error> is made of a Given as its error:
    // not of another such, nor of in_place.
    template<typename Error,
             typename Given>
    struct unexpected_takes
        : conjunction<
              negation<is_same<typename remove_cvref<Given>::type,
                               unexpected<Error> > >,
              negation<is_same<typename remove_cvref<Given>::type,
                               in_place_t> >,
              is_constructible<Error, Given> >
    {};

}  // internal

// unexpected
//   class: an Error.
template<typename Error>
class unexpected
{
    static_assert(internal::is_kept_in_unexpected<Error>::value,
        "re_std::unexpected holds an object that is neither const nor "
        "volatile: no reference, no array, no void, and no other unexpected");

public:
    // error_type
    //   type: Error. std's has no such name.
    typedef Error error_type;

    // ---- construction ------------------------------------------------

    unexpected(
        const unexpected&
    ) = default;

    unexpected(
        unexpected&&
    ) = default;

    /**
     * @brief Makes one of an error.
     *
     * @param[in] _error  what the error is made of, forwarded.
     */
    template<typename Given = Error,
             typename enable_if<
                 internal::unexpected_takes<Error, Given>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    unexpected(
        Given&& _error
    ) noexcept(is_nothrow_constructible<Error, Given>::value)
        : m_error(re_std::forward<Given>(_error))
    {}

    /**
     * @brief Makes one of an error made of _args.
     *
     * @param[in] _args  what the error is made of, forwarded.
     */
    template<typename... Args,
             typename enable_if<is_constructible<Error, Args...>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR explicit
    unexpected(
        in_place_t,
        Args&&... _args
    ) noexcept(is_nothrow_constructible<Error, Args...>::value)
        : m_error(re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes one of an error made of a list and _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     */
    template<typename    Item,
             typename... Args,
             typename enable_if<
                 is_constructible<Error,
                                  std::initializer_list<Item>&,
                                  Args...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    unexpected(
        in_place_t,
        std::initializer_list<Item> _list,
        Args&&...                   _args
    ) noexcept(is_nothrow_constructible<Error,
                                        std::initializer_list<Item>&,
                                        Args...>::value)
        : m_error(_list, re_std::forward<Args>(_args)...)
    {}

    // ---- assignment --------------------------------------------------

    unexpected&
    operator=(
        const unexpected&
    ) = default;

    unexpected&
    operator=(
        unexpected&&
    ) = default;

    // ---- the error ---------------------------------------------------

    /**
     * @brief Gives the error.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Error&
    error() & RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Gives the error of a const one.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Error&
    error() const& RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Gives the error, to be moved from.
     *
     * @return an rvalue reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Error&&
    error() && RE_STD_NOEXCEPT
    {
        return re_std::move(m_error);
    }

    /**
     * @brief Gives the error of a const one, as an rvalue.
     *
     * @return an rvalue reference to it.
     */
    RE_STD_CONSTEXPR
    const Error&&
    error() const&& RE_STD_NOEXCEPT
    {
        return re_std::move(m_error);
    }

    /**
     * @brief Exchanges the errors of two.
     *
     * @param[in,out] _other  the other one.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    swap(
        unexpected& _other
    ) noexcept(internal::swap_exists<Error>::nothrow)
    {
        static_assert(is_swappable<Error>::value,
            "re_std::unexpected: what is swapped must be swappable");

        internal::swap_values(m_error,
                              _other.m_error);

        return;
    }

private:
    Error m_error;
};


//==============================================================================
// 2.  DEDUCTION GUIDE
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Error>
unexpected(
    Error
) -> unexpected<Error>;

#endif

}  // re_std

#else  // C++98

// re_std
#include "../utility/swap.hpp"  // internal::swap_values


namespace re_std
{


//==============================================================================
// 3.  UNEXPECTED BELOW C++11
//==============================================================================

// unexpected<E>
//   class: wraps an error value of type E, so expected<T, E> can tell error
// construction from value construction. The C++98 tier: the error is taken
// and handed back by copy, as C++98 can only copy; the in_place forms
// (variadic) and the deduction guide (C++17) have no C++98 spelling.
template<typename E>
class unexpected
{
public:
    // error_type
    //   type: E, the error type.
    typedef E error_type;

    /**
     * @brief Makes an unexpected holding an E made from _err; explicit, as
     *        std's is (C++98/03).
     *
     * @param[in] _err  the error.
     */
    template<typename Err>
    explicit
    unexpected(
        const Err& _err
    )
        : m_error(_err)
    {}

    /**
     * @brief Copies an unexpected; preferred to the template above for one
     *        (C++98/03).
     *
     * @param[in] _other  the unexpected to copy.
     */
    unexpected(
        const unexpected& _other
    )
        : m_error(_other.m_error)
    {}

    /**
     * @brief Returns the error held (C++98/03).
     *
     * @return a reference to it.
     */
    E& error() RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Returns the error held, through a const unexpected (C++98/03).
     *
     * @return a const reference to it.
     */
    const E& error() const RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Exchanges the errors of two unexpecteds, by the swap
     *        argument-dependent lookup finds, re_std::swap the fallback
     *        (C++98/03).
     *
     * @param[in,out] _other  the unexpected to exchange with.
     */
    void swap(
        unexpected& _other
    )
    {
        internal::swap_values(m_error,
                              _other.m_error);

        return;
    }

private:
    E m_error;
};


}  // re_std


#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_UNEXPECTED_HPP

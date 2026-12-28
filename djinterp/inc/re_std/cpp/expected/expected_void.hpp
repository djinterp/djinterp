/*******************************************************************************
* djinterp [re_std]                                            expected_void.hpp
*
* expected<void, E>, nothing or an error:
*   What a function gives that can fail and has nothing to give where it does
* not. From C++20 on `void` can be const or volatile, as std allows.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <expected>, or expected.hpp, which has
* this one at its end.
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
* path:      /inc/re_std/cpp/expected/expected_void.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXPECTED_VOID_HPP
#define RE_STD_EXPECTED_VOID_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // size_t
#include <initializer_list>  // initializer_list
// re_std
#include "../functional/invoke.hpp"        // invoke
#include "../optional/in_place.hpp"        // in_place_t
#include "../type_traits/type_traits.hpp"  // conjunction, is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/in_place_index.hpp"   // in_place_index_t
#include "../utility/move.hpp"             // move
#include "./bad_expected_access.hpp"       // bad_expected_access
#include "./expected.hpp"                  // expected
#include "./expected_base.hpp"             // expected_base
#include "./unexpect.hpp"                  // unexpect, unexpect_t
#include "./unexpected.hpp"                // unexpected


namespace re_std
{

// expected<void, Error>
//   class: nothing, or an Error.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
template<typename Type,
         typename Error>
    requires (is_void<Type>::value)
class expected<Type, Error>
#else
template<typename Error>
class expected<void, Error>
#endif
    : private internal::expected_base<internal::expected_nothing, Error>
{
    // base
    //   type: what holds the error, and copies and assigns it: 0 is nothing, 1
    // the error.
    typedef internal::expected_base<internal::expected_nothing, Error> base;

    static_assert(internal::is_kept_in_unexpected<Error>::value,
        "re_std::expected: its error is an object that is neither const nor "
        "volatile: no reference, no array, no void, and no unexpected");

public:
    // value_type
    //   type: void.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    typedef Type value_type;
#else
    typedef void value_type;
#endif

    // error_type
    //   type: Error.
    typedef Error error_type;

    // unexpected_type
    //   type: the error by its name.
    typedef unexpected<Error> unexpected_type;

    // rebind
    //   type: an expected of a value, or of void, and the same error.
    template<typename Other>
    using rebind = expected<Other, Error>;

    // ---- construction ------------------------------------------------

    /**
     * @brief Makes one that holds nothing.
     */
    RE_STD_CONSTEXPR
    expected() RE_STD_NOEXCEPT
        : base(in_place_index_t<0>())
    {}

    // the constructors that copy and move, and the assignments, are the base's:
    // written here they would be trivial for no Error

    /**
     * @brief Makes one of what _other holds.
     *
     * @param[in] _other  the other expected.
     */
    template<typename OtherType,
             typename OtherError,
             typename enable_if<
                 conjunction<
                     internal::expected_void_looks_in<
                         Error,
                         OtherType,
                         expected<OtherType, OtherError>,
                         const OtherError&>,
                     is_convertible<const OtherError&, Error> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    expected(
        const expected<OtherType, OtherError>& _other
    ) noexcept(is_nothrow_constructible<Error, const OtherError&>::value)
        : base(in_place_index_t<0>())
    {
        if (!_other.has_value())
        {
            this->destroy();
            this->template construct<1>(_other.error());
        }
    }

    /**
     * @brief Makes one of what _other holds; asked by name.
     *
     * @param[in] _other  the other expected.
     */
    template<typename OtherType,
             typename OtherError,
             typename enable_if<
                 conjunction<
                     internal::expected_void_looks_in<
                         Error,
                         OtherType,
                         expected<OtherType, OtherError>,
                         const OtherError&>,
                     negation<is_convertible<const OtherError&,
                                             Error> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        const expected<OtherType, OtherError>& _other
    ) noexcept(is_nothrow_constructible<Error, const OtherError&>::value)
        : base(in_place_index_t<0>())
    {
        if (!_other.has_value())
        {
            this->destroy();
            this->template construct<1>(_other.error());
        }
    }

    /**
     * @brief Makes one of what _other holds, by moving it.
     *
     * @param[in] _other  the other expected.
     */
    template<typename OtherType,
             typename OtherError,
             typename enable_if<
                 conjunction<
                     internal::expected_void_looks_in<
                         Error,
                         OtherType,
                         expected<OtherType, OtherError>,
                         OtherError>,
                     is_convertible<OtherError, Error> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    expected(
        expected<OtherType, OtherError>&& _other
    ) noexcept(is_nothrow_constructible<Error, OtherError>::value)
        : base(in_place_index_t<0>())
    {
        if (!_other.has_value())
        {
            this->destroy();
            this->template construct<1>(re_std::move(_other).error());
        }
    }

    /**
     * @brief Makes one of what _other holds, by moving it; asked by name.
     *
     * @param[in] _other  the other expected.
     */
    template<typename OtherType,
             typename OtherError,
             typename enable_if<
                 conjunction<
                     internal::expected_void_looks_in<
                         Error,
                         OtherType,
                         expected<OtherType, OtherError>,
                         OtherError>,
                     negation<is_convertible<OtherError, Error> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        expected<OtherType, OtherError>&& _other
    ) noexcept(is_nothrow_constructible<Error, OtherError>::value)
        : base(in_place_index_t<0>())
    {
        if (!_other.has_value())
        {
            this->destroy();
            this->template construct<1>(re_std::move(_other).error());
        }
    }

    /**
     * @brief Makes one that holds an error, made of a copy of the one in
     *        _unexpected.
     *
     * @param[in] _unexpected  the error, by its name.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     is_constructible<Error, const Other&>,
                     is_convertible<const Other&, Error> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    expected(
        const unexpected<Other>& _unexpected
    ) noexcept(is_nothrow_constructible<Error, const Other&>::value)
        : base(in_place_index_t<1>(), _unexpected.error())
    {}

    /**
     * @brief Makes one that holds an error, made of a copy of the one in
     *        _unexpected; asked by name.
     *
     * @param[in] _unexpected  the error, by its name.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     is_constructible<Error, const Other&>,
                     negation<is_convertible<const Other&, Error> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    expected(
        const unexpected<Other>& _unexpected
    ) noexcept(is_nothrow_constructible<Error, const Other&>::value)
        : base(in_place_index_t<1>(), _unexpected.error())
    {}

    /**
     * @brief Makes one that holds an error, made of the one in _unexpected,
     *        moved.
     *
     * @param[in] _unexpected  the error, by its name.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     is_constructible<Error, Other>,
                     is_convertible<Other, Error> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    expected(
        unexpected<Other>&& _unexpected
    ) noexcept(is_nothrow_constructible<Error, Other>::value)
        : base(in_place_index_t<1>(), re_std::move(_unexpected).error())
    {}

    /**
     * @brief Makes one that holds an error, made of the one in _unexpected,
     *        moved; asked by name.
     *
     * @param[in] _unexpected  the error, by its name.
     */
    template<typename Other,
             typename enable_if<
                 conjunction<
                     is_constructible<Error, Other>,
                     negation<is_convertible<Other, Error> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    expected(
        unexpected<Other>&& _unexpected
    ) noexcept(is_nothrow_constructible<Error, Other>::value)
        : base(in_place_index_t<1>(), re_std::move(_unexpected).error())
    {}

    /**
     * @brief Makes one that holds nothing.
     */
    RE_STD_CONSTEXPR explicit
    expected(
        in_place_t
    ) RE_STD_NOEXCEPT
        : base(in_place_index_t<0>())
    {}

    /**
     * @brief Makes one that holds an error, made of _args.
     *
     * @param[in] _args  what it is made of, forwarded.
     */
    template<typename... Args,
             typename enable_if<is_constructible<Error, Args...>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR explicit
    expected(
        unexpect_t,
        Args&&... _args
    ) noexcept(is_nothrow_constructible<Error, Args...>::value)
        : base(in_place_index_t<1>(), re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes one that holds an error, made of a list and _args.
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
    expected(
        unexpect_t,
        std::initializer_list<Item> _list,
        Args&&...                   _args
    ) noexcept(is_nothrow_constructible<Error,
                                        std::initializer_list<Item>&,
                                        Args...>::value)
        : base(in_place_index_t<1>(), _list, re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes one that holds member Index, which is what a call gives, not
     *        moved from C++17 on. For re_std alone: the tag says so.
     *
     * @param[in] _place     which one: 0 the value, 1 the error.
     * @param[in] _function  what is called, forwarded.
     * @param[in] _args      what it is called with, forwarded.
     */
    template<std::size_t Index,
             typename    Function,
             typename... Args>
    RE_STD_CONSTEXPR explicit
    expected(
        internal::made_by_call,
        in_place_index_t<Index> _place,
        Function&&              _function,
        Args&&...               _args
    )
        : base(_place,
               internal::made_by_call(),
               re_std::forward<Function>(_function),
               re_std::forward<Args>(_args)...)
    {}

    // ---- assignment --------------------------------------------------

    /**
     * @brief Assigns a copy of the error in _unexpected, or has it in the
     *        place of the value.
     *
     * @param[in] _unexpected  the error, by its name.
     * @return *this.
     */
    template<typename Other,
             typename enable_if<
                 internal::expected_is_assigned_error<
                     internal::expected_nothing,
                     Error,
                     const Other&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    expected&
    operator=(
        const unexpected<Other>& _unexpected
    )
    {
        if (this->m_index == 0)
        {
            this->template put<1, 0>(_unexpected.error());
        }
        else
        {
            internal::variant_element<1>::of(this->m_union) =
                _unexpected.error();
        }

        return *this;
    }

    /**
     * @brief Assigns the error in _unexpected, moved, or has it in the
     *        place of the value.
     *
     * @param[in] _unexpected  the error, by its name.
     * @return *this.
     */
    template<typename Other,
             typename enable_if<
                 internal::expected_is_assigned_error<
                     internal::expected_nothing,
                     Error,
                     Other>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    expected&
    operator=(
        unexpected<Other>&& _unexpected
    )
    {
        if (this->m_index == 0)
        {
            this->template put<1, 0>(re_std::move(_unexpected).error());
        }
        else
        {
            internal::variant_element<1>::of(this->m_union) =
                re_std::move(_unexpected).error();
        }

        return *this;
    }

    /**
     * @brief Ends the error, if there is one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    emplace() RE_STD_NOEXCEPT
    {
        if (this->m_index != 0)
        {
            this->destroy();
            this->template construct<0>();
        }

        return;
    }

    /**
     * @brief Exchanges what two hold; there where the error can be moved and
     *        swapped.
     *
     * @param[in,out] _other  the other one.
     */
    template<typename Failure = Error,
             typename enable_if<
                 internal::expected_swaps<internal::expected_nothing,
                                          Failure>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        expected& _other
    ) noexcept(internal::expected_swaps<internal::expected_nothing,
                                        Failure>::nothrow)
    {
        this->swap_with(_other);

        return;
    }

    // ---- the value ---------------------------------------------------

    /**
     * @brief Gives nothing.
     *
     * @pre  There is no error.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    operator*() const RE_STD_NOEXCEPT
    {
        return;
    }

    /**
     * @brief Says whether there is no error.
     *
     * @return true if there is none.
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return (this->m_index == 0);
    }

    /**
     * @brief Says whether there is no error.
     *
     * @return true if there is none.
     */
    RE_STD_CONSTEXPR
    bool
    has_value() const RE_STD_NOEXCEPT
    {
        return (this->m_index == 0);
    }

    /**
     * @brief Throws bad_expected_access<Error> where there is an error.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    value() const&
    {
        static_assert(
            is_copy_constructible<Error>::value,
            "re_std::expected: value() throws a copy of the error");

        if (this->m_index != 0)
        {
            internal::throw_bad_expected_access<Error>(
                internal::variant_element<1>::of(this->m_union));
        }

        return;
    }

    /**
     * @brief Throws bad_expected_access<Error> where there is an error, which
     *        is moved from.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    value() &&
    {
        static_assert(
            ( (is_copy_constructible<Error>::value) &&
              (is_move_constructible<Error>::value) ),
            "re_std::expected: value() throws a copy of the error");

        if (this->m_index != 0)
        {
            internal::throw_bad_expected_access<Error>(
                re_std::move(internal::variant_element<1>::of(this->m_union)));
        }

        return;
    }

    // ---- the error ---------------------------------------------------

    /**
     * @brief Gives the error.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Error&
    error() & RE_STD_NOEXCEPT
    {
        return internal::variant_element<1>::of(this->m_union);
    }

    /**
     * @brief Gives the error of a const one.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Error&
    error() const& RE_STD_NOEXCEPT
    {
        return internal::variant_element<1>::of(this->m_union);
    }

    /**
     * @brief Gives the error, to be moved from.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Error&&
    error() && RE_STD_NOEXCEPT
    {
        return re_std::move(internal::variant_element<1>::of(this->m_union));
    }

    /**
     * @brief Gives the error of a const one, as an rvalue.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Error&&
    error() const&& RE_STD_NOEXCEPT
    {
        return re_std::move(internal::variant_element<1>::of(this->m_union));
    }

    /**
     * @brief Gives the error, copied, or _other where there is none.
     *
     * @param[in] _other  what is given then, forwarded.
     * @return an Error.
     */
    template<typename Given = Error>
    RE_STD_CONSTEXPR
    Error
    error_or(
        Given&& _other
    ) const&
    {
        static_assert(
            ( (is_copy_constructible<Error>::value) &&
              (is_convertible<Given, Error>::value) ),
            "re_std::expected: error_or makes an error of either");

        return ( (this->m_index == 0)
                 ? static_cast<Error>(re_std::forward<Given>(_other))
                 : static_cast<Error>(
                       internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Gives the error, to be moved from, or _other where there is none.
     *
     * @param[in] _other  what is given then, forwarded.
     * @return an Error.
     */
    template<typename Given = Error>
    RE_STD_CONSTEXPR_CPP14
    Error
    error_or(
        Given&& _other
    ) &&
    {
        static_assert(
            ( (is_move_constructible<Error>::value) &&
              (is_convertible<Given, Error>::value) ),
            "re_std::expected: error_or makes an error of either");

        return ( (this->m_index == 0)
                 ? static_cast<Error>(re_std::forward<Given>(_other))
                 : static_cast<Error>(re_std::move(
                       internal::variant_element<1>::of(this->m_union))) );
    }

    // ---- a function called with what there is ------------------------

    /**
     * @brief Calls _function with the value of none, where there is no error.
     *
     * @param[in] _function  what gives an expected of the same error.
     * @return what it gives, or an expected of that type with the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<is_constructible<Failure, Failure&>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function>::type>::type
#endif
    and_then(
        Function&& _function
    ) &
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function)))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value of none, where there is no error.
     *
     * @param[in] _function  what gives an expected of the same error.
     * @return what it gives, or an expected of that type with the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<
                 is_constructible<Failure, const Failure&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function>::type>::type
#endif
    and_then(
        Function&& _function
    ) const&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function)))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value of none, where there is no error.
     *
     * @param[in] _function  what gives an expected of the same error.
     * @return what it gives, or an expected of that type with the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<is_constructible<Failure, Failure>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function>::type>::type
#endif
    and_then(
        Function&& _function
    ) &&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function)))
                 : result(unexpect,
                          re_std::move(
                               internal::variant_element<1>::of(
                                   this->m_union))) );
    }

    /**
     * @brief Calls _function with the value of none, where there is no error.
     *
     * @param[in] _function  what gives an expected of the same error.
     * @return what it gives, or an expected of that type with the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<is_constructible<Failure, const Failure>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function>::type>::type
#endif
    and_then(
        Function&& _function
    ) const&&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function)))
                 : result(unexpect,
                          re_std::move(
                               internal::variant_element<1>::of(
                                   this->m_union))) );
    }

    /**
     * @brief Calls _function with the error.
     *
     * @param[in] _function  what gives an expected of the same value.
     * @return what it gives, or an expected of that type with the value.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function, Error&>::type>::type
#endif
    or_else(
        Function&& _function
    ) &
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, Error&>::type>::type result;

        static_assert(internal::expected_has_value<result, value_type>::value,
            "re_std::expected: or_else's function must give an expected of "
            "the same value");

        return ( (this->m_index == 0)
                 ? result()
                 : static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       internal::variant_element<1>::of(this->m_union))) );
    }

    /**
     * @brief Calls _function with the error of a const one.
     *
     * @param[in] _function  what gives an expected of the same value.
     * @return what it gives, or an expected of that type with the value.
     */
    template<typename Function>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function, const Error&>::type>::type
#endif
    or_else(
        Function&& _function
    ) const&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, const Error&>::type>::type result;

        static_assert(internal::expected_has_value<result, value_type>::value,
            "re_std::expected: or_else's function must give an expected of "
            "the same value");

        return ( (this->m_index == 0)
                 ? result()
                 : static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       internal::variant_element<1>::of(this->m_union))) );
    }

    /**
     * @brief Calls _function with the error, to be moved from.
     *
     * @param[in] _function  what gives an expected of the same value.
     * @return what it gives, or an expected of that type with the value.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function, Error>::type>::type
#endif
    or_else(
        Function&& _function
    ) &&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, Error>::type>::type result;

        static_assert(internal::expected_has_value<result, value_type>::value,
            "re_std::expected: or_else's function must give an expected of "
            "the same value");

        return ( (this->m_index == 0)
                 ? result()
                 : static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       re_std::move(
                           internal::variant_element<1>::of(this->m_union)))) );
    }

    /**
     * @brief Calls _function with the error of a const one, as an rvalue.
     *
     * @param[in] _function  what gives an expected of the same value.
     * @return what it gives, or an expected of that type with the value.
     */
    template<typename Function>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    typename remove_cvref<
        typename invoke_result<Function, const Error>::type>::type
#endif
    or_else(
        Function&& _function
    ) const&&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, const Error>::type>::type result;

        static_assert(internal::expected_has_value<result, value_type>::value,
            "re_std::expected: or_else's function must give an expected of "
            "the same value");

        return ( (this->m_index == 0)
                 ? result()
                 : static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       re_std::move(
                           internal::variant_element<1>::of(this->m_union)))) );
    }

    /**
     * @brief Calls _function with the value of none, where there is no error,
     *        and holds what it gives.
     *
     * @param[in] _function  what gives another value, or nothing.
     * @return an expected of that, or of the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<is_constructible<Failure, Failure&>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        typename remove_cv<
            typename invoke_result<Function>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) &
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value of none, where there is no error,
     *        and holds what it gives.
     *
     * @param[in] _function  what gives another value, or nothing.
     * @return an expected of that, or of the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<
                 is_constructible<Failure, const Failure&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        typename remove_cv<
            typename invoke_result<Function>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) const&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value of none, where there is no error,
     *        and holds what it gives.
     *
     * @param[in] _function  what gives another value, or nothing.
     * @return an expected of that, or of the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<is_constructible<Failure, Failure>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        typename remove_cv<
            typename invoke_result<Function>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) &&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function))
                 : result(unexpect,
                          re_std::move(
                               internal::variant_element<1>::of(
                                   this->m_union))) );
    }

    /**
     * @brief Calls _function with the value of none, where there is no error,
     *        and holds what it gives.
     *
     * @param[in] _function  what gives another value, or nothing.
     * @return an expected of that, or of the error.
     */
    template<typename Function,
             typename Failure = Error,
             typename enable_if<is_constructible<Failure, const Failure>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        typename remove_cv<
            typename invoke_result<Function>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) const&&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function))
                 : result(unexpect,
                          re_std::move(
                               internal::variant_element<1>::of(
                                   this->m_union))) );
    }

    /**
     * @brief Calls _function with the error, and holds what it gives.
     *
     * @param[in] _function  what gives another error.
     * @return an expected of the value, or of that.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        value_type,
        typename remove_cv<
            typename invoke_result<Function, Error&>::type>::type>
#endif
    transform_error(
        Function&& _function
    ) &
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, Error&>::type>::type given;
        typedef expected<value_type, given> result;

        static_assert(internal::is_kept_in_unexpected<given>::value,
            "re_std::expected: transform_error's function must give what an "
            "expected can hold as its error");

        return ( (this->m_index == 0)
                 ? result()
                 : result(internal::made_by_call(),
                          in_place_index_t<1>(),
                          re_std::forward<Function>(_function),
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the error of a const one, and holds what it
     *        gives.
     *
     * @param[in] _function  what gives another error.
     * @return an expected of the value, or of that.
     */
    template<typename Function>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        value_type,
        typename remove_cv<
            typename invoke_result<Function, const Error&>::type>::type>
#endif
    transform_error(
        Function&& _function
    ) const&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, const Error&>::type>::type given;
        typedef expected<value_type, given> result;

        static_assert(internal::is_kept_in_unexpected<given>::value,
            "re_std::expected: transform_error's function must give what an "
            "expected can hold as its error");

        return ( (this->m_index == 0)
                 ? result()
                 : result(internal::made_by_call(),
                          in_place_index_t<1>(),
                          re_std::forward<Function>(_function),
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the error, to be moved from, and holds what
     *        it gives.
     *
     * @param[in] _function  what gives another error.
     * @return an expected of the value, or of that.
     */
    template<typename Function>
    RE_STD_CONSTEXPR_CPP14
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        value_type,
        typename remove_cv<
            typename invoke_result<Function, Error>::type>::type>
#endif
    transform_error(
        Function&& _function
    ) &&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, Error>::type>::type given;
        typedef expected<value_type, given> result;

        static_assert(internal::is_kept_in_unexpected<given>::value,
            "re_std::expected: transform_error's function must give what an "
            "expected can hold as its error");

        return ( (this->m_index == 0)
                 ? result()
                 : result(internal::made_by_call(),
                          in_place_index_t<1>(),
                          re_std::forward<Function>(_function),
                          re_std::move(
                              internal::variant_element<1>::of(
                                  this->m_union))) );
    }

    /**
     * @brief Calls _function with the error of a const one, as an rvalue, and
     *        holds what it gives.
     *
     * @param[in] _function  what gives another error.
     * @return an expected of the value, or of that.
     */
    template<typename Function>
    RE_STD_CONSTEXPR
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    auto
#else
    expected<
        value_type,
        typename remove_cv<
            typename invoke_result<Function, const Error>::type>::type>
#endif
    transform_error(
        Function&& _function
    ) const&&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, const Error>::type>::type given;
        typedef expected<value_type, given> result;

        static_assert(internal::is_kept_in_unexpected<given>::value,
            "re_std::expected: transform_error's function must give what an "
            "expected can hold as its error");

        return ( (this->m_index == 0)
                 ? result()
                 : result(internal::made_by_call(),
                          in_place_index_t<1>(),
                          re_std::forward<Function>(_function),
                          re_std::move(
                              internal::variant_element<1>::of(
                                  this->m_union))) );
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_VOID_HPP

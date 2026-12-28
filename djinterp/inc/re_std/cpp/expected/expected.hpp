/*******************************************************************************
* djinterp [re_std]                                                 expected.hpp
*
* expected<T, E>, a value or the error that is there in its place:
*   What a function gives that can fail: a T, or, by unexpected<E> or unexpect,
* an E that says why there is none. expected<void, E> holds nothing where there
* is no error: expected_void.hpp.
*
*   std's IS C++23'S; THIS ONE IS THERE FROM C++98, where it is a class of its
* own that copies, expected_cpp98.hpp; from C++11 it is std's with all of its
* members.
*
*   AS std's IS MADE.
*     - Copying, moving, assigning and ending are trivial where they are so for
*       both types, and are not there where one of them has none of them.
*     - It is never without either: an assignment that has to change which of
*       the two there is keeps the old one where making the new one throws, and
*       is not there where neither can be moved without throwing.
*     - emplace is there only for what is made without throwing.
*     - value() throws bad_expected_access<E>, with the error in it.
*
*   IN A CONSTANT EXPRESSION.
*     C++11  what makes one of nothing, of a value, of an unexpected and in
*            place, and every look at one; copies where both types' are trivial.
*     C++20  all of it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::expected, part of re_std's <expected>. Its
* comparisons and its swap have headers of their own; expected_umbrella has all
* of them.
*
*     re_std::expected<int, std::string> read();
*
*     int
*     size()
*     {
*         return read().transform(twice).value_or(0);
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
* path:      /inc/re_std/cpp/expected/expected.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXPECTED_HPP
#define RE_STD_EXPECTED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // size_t
#include <initializer_list>  // initializer_list
// re_std
#include "../functional/invoke.hpp"        // invoke
#include "../memory/addressof.hpp"         // addressof
#include "../optional/in_place.hpp"        // in_place, in_place_t
#include "../type_traits/type_traits.hpp"  // conjunction, is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/in_place_index.hpp"   // in_place_index_t
#include "../utility/move.hpp"             // move
#include "./bad_expected_access.hpp"       // bad_expected_access
#include "./expected_base.hpp"             // expected_base
#include "./unexpect.hpp"                  // unexpect, unexpect_t
#include "./unexpected.hpp"                // unexpected


namespace re_std
{

// expected
//   class: a Type, or an Error.
template<typename Type,
         typename Error>
class expected
    : private internal::expected_base<Type, Error>
{
    // base
    //   type: what holds the two, and copies and assigns them: 0 is the value,
    // 1 the error.
    typedef internal::expected_base<Type, Error> base;

    static_assert(internal::is_kept_in_expected<Type>::value,
        "re_std::expected holds an object, or void: no reference, no array, "
        "neither in_place_t nor unexpect_t, and no unexpected");

    static_assert(internal::is_kept_in_unexpected<Error>::value,
        "re_std::expected: its error is an object that is neither const nor "
        "volatile: no reference, no array, no void, and no unexpected");

public:
    // value_type
    //   type: Type.
    typedef Type value_type;

    // error_type
    //   type: Error.
    typedef Error error_type;

    // unexpected_type
    //   type: the error by its name.
    typedef unexpected<Error> unexpected_type;

    // rebind
    //   type: an expected of another value and the same error.
    template<typename Other>
    using rebind = expected<Other, Error>;

    // ---- construction ------------------------------------------------

    /**
     * @brief Makes one that holds a value, made of nothing; there where that
     *        is.
     */
    template<typename Value = Type,
             typename enable_if<is_default_constructible<Value>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    expected() noexcept(is_nothrow_default_constructible<Value>::value)
        : base(in_place_index_t<0>())
    {}

    // the constructors that copy and move, and the assignments, are the base's:
    // written here they would be trivial for no types

    /**
     * @brief Makes one of what _other holds.
     *
     * @param[in] _other  the other expected.
     */
    template<typename OtherType,
             typename OtherError,
             typename enable_if<
                 conjunction<
                     internal::expected_looks_in<
                         Type,
                         Error,
                         expected<OtherType, OtherError>,
                         const OtherType&,
                         const OtherError&>,
                     is_convertible<const OtherType&, Type>,
                     is_convertible<const OtherError&, Error> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    expected(
        const expected<OtherType, OtherError>& _other
    ) noexcept(( (is_nothrow_constructible<Type, const OtherType&>::value) &&
                 (is_nothrow_constructible<Error, const OtherError&>::value) ))
        : base()
    {
        if (_other.has_value())
        {
            this->template construct<0>(*_other);
        }
        else
        {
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
                     internal::expected_looks_in<
                         Type,
                         Error,
                         expected<OtherType, OtherError>,
                         const OtherType&,
                         const OtherError&>,
                     negation<conjunction<
                         is_convertible<const OtherType&, Type>,
                         is_convertible<const OtherError&, Error> > > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        const expected<OtherType, OtherError>& _other
    ) noexcept(( (is_nothrow_constructible<Type, const OtherType&>::value) &&
                 (is_nothrow_constructible<Error, const OtherError&>::value) ))
        : base()
    {
        if (_other.has_value())
        {
            this->template construct<0>(*_other);
        }
        else
        {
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
                     internal::expected_looks_in<
                         Type,
                         Error,
                         expected<OtherType, OtherError>,
                         OtherType,
                         OtherError>,
                     is_convertible<OtherType, Type>,
                     is_convertible<OtherError, Error> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    expected(
        expected<OtherType, OtherError>&& _other
    ) noexcept(( (is_nothrow_constructible<Type, OtherType>::value) &&
                 (is_nothrow_constructible<Error, OtherError>::value) ))
        : base()
    {
        if (_other.has_value())
        {
            this->template construct<0>(*re_std::move(_other));
        }
        else
        {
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
                     internal::expected_looks_in<
                         Type,
                         Error,
                         expected<OtherType, OtherError>,
                         OtherType,
                         OtherError>,
                     negation<conjunction<
                         is_convertible<OtherType, Type>,
                         is_convertible<OtherError, Error> > > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        expected<OtherType, OtherError>&& _other
    ) noexcept(( (is_nothrow_constructible<Type, OtherType>::value) &&
                 (is_nothrow_constructible<Error, OtherError>::value) ))
        : base()
    {
        if (_other.has_value())
        {
            this->template construct<0>(*re_std::move(_other));
        }
        else
        {
            this->template construct<1>(re_std::move(_other).error());
        }
    }

    /**
     * @brief Makes one that holds a value, made of _value.
     *
     * @param[in] _value  what it is made of, forwarded.
     */
    template<typename Given = typename remove_cv<Type>::type,
             typename enable_if<
                 conjunction<
                     internal::expected_takes<Type, Error, Given>,
                     is_convertible<Given, Type> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    expected(
        Given&& _value
    ) noexcept(is_nothrow_constructible<Type, Given>::value)
        : base(in_place_index_t<0>(), re_std::forward<Given>(_value))
    {}

    /**
     * @brief Makes one that holds a value, made of _value; asked by name.
     *
     * @param[in] _value  what it is made of, forwarded.
     */
    template<typename Given = typename remove_cv<Type>::type,
             typename enable_if<
                 conjunction<
                     internal::expected_takes<Type, Error, Given>,
                     negation<is_convertible<Given, Type> > >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    expected(
        Given&& _value
    ) noexcept(is_nothrow_constructible<Type, Given>::value)
        : base(in_place_index_t<0>(), re_std::forward<Given>(_value))
    {}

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
     * @brief Makes one that holds a value, made of _args.
     *
     * @param[in] _args  what it is made of, forwarded.
     */
    template<typename... Args,
             typename enable_if<is_constructible<Type, Args...>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR explicit
    expected(
        in_place_t,
        Args&&... _args
    ) noexcept(is_nothrow_constructible<Type, Args...>::value)
        : base(in_place_index_t<0>(), re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes one that holds a value, made of a list and _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     */
    template<typename    Item,
             typename... Args,
             typename enable_if<
                 is_constructible<Type,
                                  std::initializer_list<Item>&,
                                  Args...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    expected(
        in_place_t,
        std::initializer_list<Item> _list,
        Args&&...                   _args
    ) noexcept(is_nothrow_constructible<Type,
                                        std::initializer_list<Item>&,
                                        Args...>::value)
        : base(in_place_index_t<0>(), _list, re_std::forward<Args>(_args)...)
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
     * @brief Assigns _value to the value, or has it in the place of the error.
     *
     * @param[in] _value  the value, forwarded.
     * @return *this.
     */
    template<typename Given = typename remove_cv<Type>::type,
             typename enable_if<
                 internal::expected_is_assigned<Type, Error, Given>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    expected&
    operator=(
        Given&& _value
    )
    {
        if (this->m_index == 0)
        {
            internal::variant_element<0>::of(this->m_union) =
                re_std::forward<Given>(_value);
        }
        else
        {
            this->template put<0, 1>(re_std::forward<Given>(_value));
        }

        return *this;
    }

    /**
     * @brief Assigns a copy of the error in _unexpected, or has it in the
     *        place of the value.
     *
     * @param[in] _unexpected  the error, by its name.
     * @return *this.
     */
    template<typename Other,
             typename enable_if<
                 internal::expected_is_assigned_error<Type,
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
                 internal::expected_is_assigned_error<Type,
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
     * @brief Ends what there is, and has a value in its place, made of _args;
     *        there where making it does not throw, as there is no way back.
     *
     * @param[in] _args  what it is made of, forwarded.
     * @return the new value.
     */
    template<typename... Args,
             typename enable_if<
                 is_nothrow_constructible<Type, Args...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    Type&
    emplace(
        Args&&... _args
    ) RE_STD_NOEXCEPT
    {
        this->destroy();
        this->template construct<0>(re_std::forward<Args>(_args)...);

        return internal::variant_element<0>::of(this->m_union);
    }

    /**
     * @brief The same, of a list and _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     * @return the new value.
     */
    template<typename    Item,
             typename... Args,
             typename enable_if<
                 is_nothrow_constructible<Type,
                                          std::initializer_list<Item>&,
                                          Args...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    Type&
    emplace(
        std::initializer_list<Item> _list,
        Args&&...                   _args
    ) RE_STD_NOEXCEPT
    {
        this->destroy();
        this->template construct<0>(_list, re_std::forward<Args>(_args)...);

        return internal::variant_element<0>::of(this->m_union);
    }

    /**
     * @brief Exchanges what two hold; there where both types can be moved and
     *        swapped, and one of them moved without throwing.
     *
     * @param[in,out] _other  the other one.
     */
    template<typename Value = Type,
             typename enable_if<
                 internal::expected_swaps<Value, Error>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        expected& _other
    ) noexcept(internal::expected_swaps<Value, Error>::nothrow)
    {
        this->swap_with(_other);

        return;
    }

    // ---- the value ---------------------------------------------------

    /**
     * @brief Gives a pointer to the value.
     *
     * @pre  There is one.
     * @return the pointer.
     */
    RE_STD_CONSTEXPR_CPP14
    Type*
    operator->() RE_STD_NOEXCEPT
    {
        return re_std::addressof(
            internal::variant_element<0>::of(this->m_union));
    }

    /**
     * @brief Gives a pointer to the value of a const one.
     *
     * @pre  There is one.
     * @return the pointer.
     */
    RE_STD_CONSTEXPR
    const Type*
    operator->() const RE_STD_NOEXCEPT
    {
        return re_std::addressof(
            internal::variant_element<0>::of(this->m_union));
    }

    /**
     * @brief Gives the value.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&
    operator*() & RE_STD_NOEXCEPT
    {
        return internal::variant_element<0>::of(this->m_union);
    }

    /**
     * @brief Gives the value of a const one.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&
    operator*() const& RE_STD_NOEXCEPT
    {
        return internal::variant_element<0>::of(this->m_union);
    }

    /**
     * @brief Gives the value, to be moved from.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&&
    operator*() && RE_STD_NOEXCEPT
    {
        return re_std::move(
            internal::variant_element<0>::of(this->m_union));
    }

    /**
     * @brief Gives the value of a const one, as an rvalue.
     *
     * @pre  There is one.
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&&
    operator*() const&& RE_STD_NOEXCEPT
    {
        return re_std::move(
            internal::variant_element<0>::of(this->m_union));
    }

    /**
     * @brief Says whether there is a value.
     *
     * @return true if there is, false where there is an error.
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return (this->m_index == 0);
    }

    /**
     * @brief Says whether there is a value.
     *
     * @return true if there is, false where there is an error.
     */
    RE_STD_CONSTEXPR
    bool
    has_value() const RE_STD_NOEXCEPT
    {
        return (this->m_index == 0);
    }

    /**
     * @brief Gives the value; throws bad_expected_access<Error> where
     *        there is an error.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&
    value() &
    {
        static_assert(
            is_copy_constructible<Error>::value,
            "re_std::expected: value() throws a copy of the error");

        return ( (this->m_index == 0)
                 ? internal::variant_element<0>::of(this->m_union)
                 : ( internal::throw_bad_expected_access<Error>(
                         static_cast<const Error&>(
                             internal::variant_element<1>::of(this->m_union))),
                     internal::variant_element<0>::of(this->m_union) ) );
    }

    /**
     * @brief Gives the value of a const one; throws bad_expected_access<Error>
     *        where there is an error.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&
    value() const&
    {
        static_assert(
            is_copy_constructible<Error>::value,
            "re_std::expected: value() throws a copy of the error");

        return ( (this->m_index == 0)
                 ? internal::variant_element<0>::of(this->m_union)
                 : ( internal::throw_bad_expected_access<Error>(
                         static_cast<const Error&>(
                             internal::variant_element<1>::of(this->m_union))),
                     internal::variant_element<0>::of(this->m_union) ) );
    }

    /**
     * @brief Gives the value, to be moved from; throws
     *        bad_expected_access<Error> where there is an error.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&&
    value() &&
    {
        static_assert(
            ( (is_copy_constructible<Error>::value) &&
              (is_constructible<
                   Error,
                   Error>::value) ),
            "re_std::expected: value() throws a copy of the error");

        return ( (this->m_index == 0)
                 ? re_std::move(
                       internal::variant_element<0>::of(this->m_union))
                 : ( internal::throw_bad_expected_access<Error>(
                         re_std::move(
                             internal::variant_element<1>::of(this->m_union))),
                     re_std::move(
                       internal::variant_element<0>::of(this->m_union)) ) );
    }

    /**
     * @brief Gives the value of a const one, as an rvalue; throws
     *        bad_expected_access<Error> where there is an error.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Type&&
    value() const&&
    {
        static_assert(
            ( (is_copy_constructible<Error>::value) &&
              (is_constructible<
                   Error,
                   const Error>::value) ),
            "re_std::expected: value() throws a copy of the error");

        return ( (this->m_index == 0)
                 ? re_std::move(
                       internal::variant_element<0>::of(this->m_union))
                 : ( internal::throw_bad_expected_access<Error>(
                         re_std::move(
                             internal::variant_element<1>::of(this->m_union))),
                     re_std::move(
                       internal::variant_element<0>::of(this->m_union)) ) );
    }

    /**
     * @brief Gives the value, copied, or _other where there is none.
     *
     * @param[in] _other  what is given then, forwarded.
     * @return a Type.
     */
    template<typename Given = typename remove_cv<Type>::type>
    RE_STD_CONSTEXPR
    typename remove_cv<Type>::type
    value_or(
        Given&& _other
    ) const&
    {
        static_assert(
            ( (is_copy_constructible<Type>::value) &&
              (is_convertible<Given, Type>::value) ),
            "re_std::expected: value_or makes a value of either");

        return ( (this->m_index == 0)
                 ? static_cast<typename remove_cv<Type>::type>(
                       internal::variant_element<0>::of(this->m_union))
                 : static_cast<typename remove_cv<Type>::type>(
                       re_std::forward<Given>(_other)) );
    }

    /**
     * @brief Gives the value, to be moved from, or _other where there is none.
     *
     * @param[in] _other  what is given then, forwarded.
     * @return a Type.
     */
    template<typename Given = typename remove_cv<Type>::type>
    RE_STD_CONSTEXPR_CPP14
    typename remove_cv<Type>::type
    value_or(
        Given&& _other
    ) &&
    {
        static_assert(
            ( (is_move_constructible<Type>::value) &&
              (is_convertible<Given, Type>::value) ),
            "re_std::expected: value_or makes a value of either");

        return ( (this->m_index == 0)
                 ? static_cast<typename remove_cv<Type>::type>(
                       re_std::move(
                       internal::variant_element<0>::of(this->m_union)))
                 : static_cast<typename remove_cv<Type>::type>(
                       re_std::forward<Given>(_other)) );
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
     * @brief Calls _function with the value.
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
        typename invoke_result<Function, Type&>::type>::type
#endif
    and_then(
        Function&& _function
    ) &
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, Type&>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       internal::variant_element<0>::of(this->m_union)))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value of a const one.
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
        typename invoke_result<Function, const Type&>::type>::type
#endif
    and_then(
        Function&& _function
    ) const&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, const Type&>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       internal::variant_element<0>::of(this->m_union)))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value, to be moved from.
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
        typename invoke_result<Function, Type>::type>::type
#endif
    and_then(
        Function&& _function
    ) &&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, Type>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       re_std::move(
                           internal::variant_element<0>::of(this->m_union))))
                 : result(unexpect,
                          re_std::move(
                               internal::variant_element<1>::of(
                                   this->m_union))) );
    }

    /**
     * @brief Calls _function with the value of a const one, as an rvalue.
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
        typename invoke_result<Function, const Type>::type>::type
#endif
    and_then(
        Function&& _function
    ) const&&
    {
        // result
        //   type: the expected that the function gives.
        typedef typename remove_cvref<
            typename invoke_result<Function, const Type>::type>::type result;

        static_assert(internal::expected_has_error<result, Error>::value,
            "re_std::expected: and_then's function must give an expected of "
            "the same error");

        return ( (this->m_index == 0)
                 ? static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       re_std::move(
                           internal::variant_element<0>::of(this->m_union))))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, Value&>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          internal::variant_element<0>::of(this->m_union))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, const Value&>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          internal::variant_element<0>::of(this->m_union))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, Value>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          re_std::move(
                              internal::variant_element<0>::of(this->m_union)))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, const Value>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          re_std::move(
                              internal::variant_element<0>::of(this->m_union)))
                 : static_cast<result>(re_std::invoke(
                       re_std::forward<Function>(_function),
                       re_std::move(
                           internal::variant_element<1>::of(this->m_union)))) );
    }

    /**
     * @brief Calls _function with the value, and holds what it gives.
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
            typename invoke_result<Function, Type&>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) &
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, Type&>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function),
                       internal::variant_element<0>::of(this->m_union))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value of a const one, and holds what it
     *        gives.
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
            typename invoke_result<Function, const Type&>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) const&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, const Type&>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function),
                       internal::variant_element<0>::of(this->m_union))
                 : result(unexpect,
                          internal::variant_element<1>::of(this->m_union)) );
    }

    /**
     * @brief Calls _function with the value, to be moved from, and holds what
     *        it gives.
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
            typename invoke_result<Function, Type>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) &&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, Type>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function),
                       re_std::move(
                           internal::variant_element<0>::of(this->m_union)))
                 : result(unexpect,
                          re_std::move(
                               internal::variant_element<1>::of(
                                   this->m_union))) );
    }

    /**
     * @brief Calls _function with the value of a const one, as an rvalue, and
     *        holds what it gives.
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
            typename invoke_result<Function, const Type>::type>::type,
        Error>
#endif
    transform(
        Function&& _function
    ) const&&
    {
        // given, result
        //   type: what the function gives, and the expected of it.
        typedef typename remove_cv<
            typename invoke_result<Function, const Type>::type>::type given;
        typedef expected<given, Error> result;

        return ( (this->m_index == 0)
                 ? internal::expected_transforms<given, Error>::of(
                       re_std::forward<Function>(_function),
                       re_std::move(
                           internal::variant_element<0>::of(this->m_union)))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, Value&>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          internal::variant_element<0>::of(this->m_union))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, const Value&>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          internal::variant_element<0>::of(this->m_union))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, Value>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          re_std::move(
                              internal::variant_element<0>::of(this->m_union)))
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
    template<typename Function,
             typename Value = Type,
             typename enable_if<is_constructible<Value, const Value>::value,
                                int>::type = 0>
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
                 ? result(in_place,
                          re_std::move(
                              internal::variant_element<0>::of(this->m_union)))
                 : result(internal::made_by_call(),
                          in_place_index_t<1>(),
                          re_std::forward<Function>(_function),
                          re_std::move(
                              internal::variant_element<1>::of(
                                  this->m_union))) );
    }
};

}  // re_std

// re_std
#include "./expected_void.hpp"  // expected<void, E>

#else

// re_std
#include "./expected_cpp98.hpp"  // expected, below C++11

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_HPP

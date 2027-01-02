/*******************************************************************************
* re_std [optional]                                                 optional.hpp
*
* optional class header:
*   optional<T> - a value that may or may not be there, with no allocation and
* no sentinel value stolen from T's range.
*
*   STD IS C++17; re_std IS C++11. and_then, transform and or_else, which std
* has from C++23, are here from C++11 as well.
*   A six-year back-port, and constexpr six years early with it: because
* storage is a union rather than a byte buffer, construction and observation
* are constant expressions from C++11.
*
*   TRIVIALITY IS INHERITED, NOT DISCARDED.
*   This class declares NO copy constructor, move constructor, copy assignment
* or move assignment.  All four are implicitly defaulted so their triviality
* falls through from internal::optional_base - see optional_base.hpp for why
* that needs two layers of base class.  The observable result:
*
*     is_trivially_destructible<optional<int>>  ->  true
*     is_trivially_copyable<optional<int>>      ->  true
*     constexpr optional<int> b = a;            ->  compiles
*
*   Do not add a user-provided copy or move member to this class.  Doing so
* silently costs every T all three of the above.
*
*   CONSTEXPR TIERS.
*     C++11  default / nullopt / in_place / value construction; has_value,
*            operator bool, operator->, operator*, value(), value_or() on
*            const lvalues; copy of a trivially-copyable T.
*     C++14  the non-const observers, which need relaxed constexpr.
*     never  emplace(), reset() on an engaged optional, and swap(): these end
*            or begin a lifetime through placement new, which is not a constant
*            expression.  std reaches them at C++20 via construct_at; doing the
*            same here is a tracked follow-up rather than a silent difference.
*
*   THE value() / operator* DISTINCTION IS NOT COSMETIC.
*   value() throws bad_optional_access when disengaged; operator* and
* operator-> are UNDEFINED when disengaged and do not check.  That is std's
* design and re_std keeps it: operator* is the one used in loops where the
* engagement has already been tested, and a hidden branch there would be paid
* on every iteration.
*
* HOW TO USE
* ----------
*   Include this header for re_std::optional and re_std::allows_value_ctor, part
* of re_std's <optional>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/optional/optional.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_HPP
#define RE_STD_OPTIONAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
// re_std
#include "../type_traits/type_traits.hpp"  // remove_cv, is_constructible
#include "../utility/utility.hpp"          // in_place_t, declval
#include "../functional/invoke.hpp"        // invoke
#include "./optional_base.hpp"             // optional_base
#include "./nullopt.hpp"                   // nullopt_t
#include "./bad_optional_access.hpp"       // bad_optional_access


namespace re_std
{

template<typename Type>
class optional;

namespace internal
{

// is_optional
//   trait: whether Type is an optional, cv apart.
template<typename Type>
struct is_optional
    : false_type
{};

// is_optional<optional<Type>>
//   struct: it is.
template<typename Type>
struct is_optional<optional<Type> >
    : true_type
{};

// converts_from_optional
//   trait: whether Type can be made from an optional<Other> itself, in which
// case an optional<Type> takes it as a value and does not look inside.
template<typename Type,
         typename Other>
struct converts_from_optional
    : integral_constant<bool,
          ( is_constructible<Type, optional<Other>&>::value         ||
            is_constructible<Type, const optional<Other>&>::value   ||
            is_constructible<Type, optional<Other>&&>::value        ||
            is_constructible<Type, const optional<Other>&&>::value  ||
            is_convertible<optional<Other>&, Type>::value           ||
            is_convertible<const optional<Other>&, Type>::value     ||
            is_convertible<optional<Other>&&, Type>::value          ||
            is_convertible<const optional<Other>&&, Type>::value )>
{};

// assigns_from_optional
//   trait: whether Type can be made or assigned from an optional<Other> itself.
template<typename Type,
         typename Other>
struct assigns_from_optional
    : integral_constant<bool,
          ( converts_from_optional<Type, Other>::value           ||
            is_assignable<Type&, optional<Other>&>::value        ||
            is_assignable<Type&, const optional<Other>&>::value  ||
            is_assignable<Type&, optional<Other>&&>::value       ||
            is_assignable<Type&, const optional<Other>&&>::value )>
{};

}  // internal

// optional
//   class: holds either a value of Type or nothing.
template<typename Type>
class optional : private internal::optional_base<Type>
{
    // base_type
    //   type: optional_base<Type>, which holds the storage.
    typedef internal::optional_base<Type> base_type;

    // allows_value_ctor
    //   trait: guards the perfect-forwarding value constructor: without it,
    // that template would beat the copy constructor for a non-const optional
    // lvalue, and optional<T> b(a) would try to build a T from an optional<T>.
    template<typename Other>
    struct allows_value_ctor
    {
        // bare_type
        //   type: Other without its reference and cv-qualifiers.
        typedef typename remove_cv<
            typename remove_reference<Other>::type>::type bare_type;
        static const bool value =
            ( (!is_same<bare_type, optional>::value)          &&
              (!is_same<bare_type, in_place_t>::value)        &&
              (!is_same<bare_type, nullopt_t>::value)         &&
              ( (!is_same<typename remove_cv<Type>::type, bool>::value) ||
                (!internal::is_optional<bare_type>::value) )  &&
              (is_constructible<Type, Other&&>::value) );
    };

    // allows_value_assign
    //   trait: guards the assignment of a value. A scalar of its own type goes
    // through the constructor, so that `o = {}` empties the optional.
    template<typename Other>
    struct allows_value_assign
    {
        // value
        //   constant: whether assignment may take Other.
        static const bool value =
            ( (allows_value_ctor<Other>::value)                         &&
              ( (!is_scalar<Type>::value) ||
                (!is_same<Type, typename decay<Other>::type>::value) )  &&
              (is_assignable<Type&, Other>::value) );
    };

    // allows_optional_ctor
    //   trait: guards the constructor that looks inside another optional: Given
    // is how its value comes, Other&& or const Other&.
    template<typename Other,
             typename Given>
    struct allows_optional_ctor
    {
        // value
        //   constant: whether the constructor may take an optional<Other>.
        static const bool value =
            ( (!is_same<Type, Other>::value)          &&
              (is_constructible<Type, Given>::value)  &&
              ( (is_same<typename remove_cv<Type>::type, bool>::value) ||
                (!internal::converts_from_optional<Type,
                                                   Other>::value) ) );
    };

    // allows_optional_assign
    //   trait: guards the assignment that looks inside another optional.
    template<typename Other,
             typename Given>
    struct allows_optional_assign
    {
        // value
        //   constant: whether assignment may take an optional<Other>.
        static const bool value =
            ( (!is_same<Type, Other>::value)          &&
              (is_constructible<Type, Given>::value)  &&
              (is_assignable<Type&, Given>::value)    &&
              (!internal::assigns_from_optional<Type, Other>::value) );
    };

public:
    // value_type
    //   type: Type, the type held.
    typedef Type value_type;

    // ---- construction ------------------------------------------------

    /**
     * @brief Makes a disengaged optional.
     */
    RE_STD_CONSTEXPR
    optional() RE_STD_NOEXCEPT
    {}

    /**
     * @brief Makes a disengaged optional from nullopt.
     */
    RE_STD_CONSTEXPR
    optional(
        nullopt_t
    ) RE_STD_NOEXCEPT
    {}

    //   copy / move constructors and assignments are DELIBERATELY not
    // declared; see the header note.

    /**
     * @brief Makes an engaged optional whose value is built in place from
     *        _args.
     *
     * @param[in] _args  the constructor's arguments, forwarded.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR explicit
    optional(
        in_place_t,
        Args&&... _args
    )
        : base_type(in_place, static_cast<Args&&>(_args)...)
    {}

    /**
     * @brief Constructs an engaged optional whose value is made in place from a
     *        list and the rest of _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  the arguments after it, forwarded.
     */
    template<typename    Item,
             typename... Args,
             typename enable_if<
                 is_constructible<Type,
                                  std::initializer_list<Item>&,
                                  Args&&...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        in_place_t,
        std::initializer_list<Item> _list,
        Args&&...                   _args
    )
        : base_type(in_place, _list, static_cast<Args&&>(_args)...)
    {}

    /**
     * @brief Makes an engaged optional whose value is built from _value.
     *
     * @note    Not for an optional or a cv-qualified one: the guard keeps the
     *          copy and move constructors in charge.
     *
     * @param[in] _value  the value, forwarded.
     */
    template<typename Other = Type,
             typename enable_if<
                 ( (allows_value_ctor<Other>::value) &&
                   (is_convertible<Other&&, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        Other&& _value
    )
        : base_type(in_place, static_cast<Other&&>(_value))
    {}

    /**
     * @brief Constructs an engaged optional from a value that Type takes only
     *        by name: explicit, as Type's own constructor is.
     *
     * @param[in] _value  the value, forwarded.
     */
    template<typename Other = Type,
             typename enable_if<
                 ( (allows_value_ctor<Other>::value) &&
                   (!is_convertible<Other&&, Type>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    optional(
        Other&& _value
    )
        : base_type(in_place, static_cast<Other&&>(_value))
    {}

    /**
     * @brief Constructs from an optional of another type: from its value, or
     *        empty when it is.
     *
     * @note Where Type could be made from the other optional itself, that is a
     *       value and is taken as one. This and the three after it are not
     *       constant expressions, since they begin a lifetime in place.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 ( (allows_optional_ctor<Other, const Other&>::value) &&
                   (is_convertible<const Other&, Type>::value) ),
                 int>::type = 0>
    optional(
        const optional<Other>& _other
    )
    {
        if (_other.has_value())
        {
            this->construct(*_other);
        }
    }

    /**
     * @brief Constructs from an optional whose value Type takes only by name.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 ( (allows_optional_ctor<Other, const Other&>::value) &&
                   (!is_convertible<const Other&, Type>::value) ),
                 int>::type = 0>
    explicit
    optional(
        const optional<Other>& _other
    )
    {
        if (_other.has_value())
        {
            this->construct(*_other);
        }
    }

    /**
     * @brief Constructs from an optional of another type, moving its value.
     *
     * @param[in] _other  the other optional; it stays engaged, its value moved
     *                    from.
     */
    template<typename Other,
             typename enable_if<
                 ( (allows_optional_ctor<Other, Other&&>::value) &&
                   (is_convertible<Other&&, Type>::value) ),
                 int>::type = 0>
    optional(
        optional<Other>&& _other
    )
    {
        if (_other.has_value())
        {
            this->construct(static_cast<Other&&>(*_other));
        }
    }

    /**
     * @brief Constructs from an optional whose value Type takes only by name,
     *        moving it.
     *
     * @param[in] _other  the other optional.
     */
    template<typename Other,
             typename enable_if<
                 ( (allows_optional_ctor<Other, Other&&>::value) &&
                   (!is_convertible<Other&&, Type>::value) ),
                 int>::type = 0>
    explicit
    optional(
        optional<Other>&& _other
    )
    {
        if (_other.has_value())
        {
            this->construct(static_cast<Other&&>(*_other));
        }
    }

    // ---- assignment --------------------------------------------------

    /**
     * @brief Disengages the optional, destroying any value.
     *
     * @return *this.
     */
    optional& operator=(
        nullopt_t
    ) RE_STD_NOEXCEPT
    {
        this->destroy();

        return *this;
    }

    /**
     * @brief Assigns _value to the value held, or builds the value from it when
     *        disengaged.
     *
     * @param[in] _value  the value, forwarded.
     * @return *this.
     */
    template<typename Other = Type,
             typename enable_if<allows_value_assign<Other>::value,
                                int>::type = 0>
    optional& operator=(
        Other&& _value
    )
    {
        if (this->m_engaged)
        {
            this->m_value = static_cast<Other&&>(_value);
        }
        else
        {
            this->construct(static_cast<Other&&>(_value));
        }

        return *this;
    }

    /**
     * @brief Assigns from an optional of another type: its value, or empty when
     *        it is.
     *
     * @param[in] _other  the other optional.
     * @return *this.
     */
    template<typename Other,
             typename enable_if<
                 allows_optional_assign<Other, const Other&>::value,
                 int>::type = 0>
    optional& operator=(
        const optional<Other>& _other
    )
    {
        // nothing there: nothing here
        if (!_other.has_value())
        {
            this->destroy();
        }
        else if (this->m_engaged)
        {
            this->m_value = *_other;
        }
        else
        {
            this->construct(*_other);
        }

        return *this;
    }

    /**
     * @brief Assigns from an optional of another type, moving its value.
     *
     * @param[in] _other  the other optional.
     * @return *this.
     */
    template<typename Other,
             typename enable_if<allows_optional_assign<Other, Other&&>::value,
                                int>::type = 0>
    optional& operator=(
        optional<Other>&& _other
    )
    {
        // nothing there: nothing here
        if (!_other.has_value())
        {
            this->destroy();
        }
        else if (this->m_engaged)
        {
            this->m_value = static_cast<Other&&>(*_other);
        }
        else
        {
            this->construct(static_cast<Other&&>(*_other));
        }

        return *this;
    }

    // ---- observers ---------------------------------------------------

    /**
     * @brief Tests whether the optional holds a value.
     *
     * @return true when engaged.
     */
    RE_STD_CONSTEXPR
    bool has_value() const RE_STD_NOEXCEPT
    {
        return this->m_engaged;
    }

    /**
     * @brief Tests whether the optional holds a value.
     *
     * @return true when engaged.
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return this->m_engaged;
    }

    /**
     * @brief Returns a pointer to the value, unchecked.
     *
     * @pre The optional is engaged: undefined otherwise; see the header note.
     * @return a pointer to the value.
     */
    RE_STD_CONSTEXPR
    const Type* operator->() const
    {
        return re_std::addressof(this->m_value);
    }

    /**
     * @brief Returns a const pointer to the value, unchecked.
     *
     * @pre The optional is engaged.
     * @return a const pointer to the value.
     */
    RE_STD_CONSTEXPR_CPP14
    Type* operator->()
    {
        return re_std::addressof(this->m_value);
    }

    /**
     * @brief Returns the value, unchecked.
     *
     * @pre The optional is engaged.
     * @return a reference to the value.
     */
    RE_STD_CONSTEXPR
    const Type& operator*() const&
    {
        return this->m_value;
    }

    /**
     * @brief Returns the value, unchecked.
     *
     * @pre The optional is engaged.
     * @return a const reference to the value.
     */
    RE_STD_CONSTEXPR_CPP14
    Type& operator*() &
    {
        return this->m_value;
    }

    /**
     * @brief Returns the value of an rvalue optional, unchecked, for the caller
     *        to move from.
     *
     * @pre The optional is engaged.
     * @return an rvalue reference to the value.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&& operator*() &&
    {
        return static_cast<Type&&>(this->m_value);
    }

    /**
     * @brief Returns the value of a const rvalue optional, unchecked.
     *
     * @pre The optional is engaged.
     * @return a const rvalue reference to the value.
     */
    RE_STD_CONSTEXPR
    const Type&& operator*() const&&
    {
        return static_cast<const Type&&>(this->m_value);
    }

    /**
     * @brief Returns the value, checking that there is one.
     *
     * @return a const reference to the value; throws bad_optional_access when
     *         disengaged.
     */
    RE_STD_CONSTEXPR
    const Type& value() const&
    {
        return this->m_engaged
                   ? this->m_value
                   : (internal::throw_bad_optional_access(), this->m_value);
    }

    /**
     * @brief Returns the value, checking that there is one.
     *
     * @return a reference to the value; throws bad_optional_access when
     *         disengaged.
     */
    RE_STD_CONSTEXPR_CPP14
    Type& value() &
    {
        if (!this->m_engaged)
        {
            internal::throw_bad_optional_access();
        }

        return this->m_value;
    }

    /**
     * @brief Returns the value of an rvalue optional, checking that there is
     *        one.
     *
     * @return an rvalue reference to the value; throws bad_optional_access when
     *         disengaged.
     */
    RE_STD_CONSTEXPR_CPP14
    Type&& value() &&
    {
        if (!this->m_engaged)
        {
            internal::throw_bad_optional_access();
        }

        return static_cast<Type&&>(this->m_value);
    }

    /**
     * @brief Returns a copy of the value, or _fallback converted to Type when
     *        disengaged.
     *
     * @param[in] _fallback  what to give when disengaged, forwarded.
     * @return the value, or Type(_fallback).
     */
    template<typename Other>
    RE_STD_CONSTEXPR
    Type value_or(
        Other&& _fallback
    ) const&
    {
        return this->m_engaged
                   ? this->m_value
                   : static_cast<Type>(static_cast<Other&&>(_fallback));
    }

    /**
     * @brief Returns the value of an rvalue optional moved out, or _fallback
     *        converted to Type when disengaged.
     *
     * @param[in] _fallback  what to give when disengaged, forwarded.
     * @return the value moved, or Type(_fallback).
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP14
    Type value_or(
        Other&& _fallback
    ) &&
    {
        return this->m_engaged
                   ? static_cast<Type&&>(this->m_value)
                   : static_cast<Type>(static_cast<Other&&>(_fallback));
    }

    // ---- monadic operations --------------------------------------------

    /**
     * @brief Calls _f on the value and returns what it returns, an optional; an
     *        empty optional of that type when there is no value.
     *
     * @param[in] _f  the function, forwarded.
     * @return what _f returned, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR_CPP14
    auto and_then(
        Func&& _f
    ) &
        -> typename remove_cv<typename remove_reference<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<Type&>()))>::type>::type
    {
        typedef typename remove_cv<typename remove_reference<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<Type&>()))>::type>::type result_type;

        return this->m_engaged
                   ? re_std::invoke(static_cast<Func&&>(_f), this->m_value)
                   : result_type();
    }

    /**
     * @brief and_then for a const optional.
     *
     * @param[in] _f  the function, forwarded.
     * @return what _f returned, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR
    auto and_then(
        Func&& _f
    ) const&
        -> typename remove_cv<typename remove_reference<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<const Type&>()))>::type>::type
    {
        typedef typename remove_cv<typename remove_reference<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<const Type&>()))>::type>::type result_type;

        return this->m_engaged
                   ? re_std::invoke(static_cast<Func&&>(_f), this->m_value)
                   : result_type();
    }

    /**
     * @brief and_then for an rvalue, whose value goes to _f moved.
     *
     * @param[in] _f  the function, forwarded.
     * @return what _f returned, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR_CPP14
    auto and_then(
        Func&& _f
    ) &&
        -> typename remove_cv<typename remove_reference<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<Type&&>()))>::type>::type
    {
        typedef typename remove_cv<typename remove_reference<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<Type&&>()))>::type>::type result_type;

        return this->m_engaged
                   ? re_std::invoke(static_cast<Func&&>(_f),
                                    static_cast<Type&&>(this->m_value))
                   : result_type();
    }

    /**
     * @brief and_then for a const rvalue.
     *
     * @param[in] _f  the function, forwarded.
     * @return what _f returned, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR
    auto and_then(
        Func&& _f
    ) const&&
        -> typename remove_cv<typename remove_reference<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<const Type&&>()))>::type>::type
    {
        typedef typename remove_cv<typename remove_reference<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<const Type&&>()))>::type>::type result_type;

        return this->m_engaged
                   ? re_std::invoke(
                         static_cast<Func&&>(_f),
                         static_cast<const Type&&>(this->m_value))
                   : result_type();
    }

    /**
     * @brief Calls _f on the value and returns an optional of what it returns;
     *        an empty one when there is no value.
     *
     * @param[in] _f  the function, forwarded.
     * @return an optional of the result, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR_CPP14
    auto transform(
        Func&& _f
    ) &
        -> optional<typename remove_cv<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<Type&>()))>::type>
    {
        typedef optional<typename remove_cv<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<Type&>()))>::type> result_type;

        return this->m_engaged
                   ? result_type(in_place,
                                 re_std::invoke(static_cast<Func&&>(_f),
                                                this->m_value))
                   : result_type();
    }

    /**
     * @brief transform for a const optional.
     *
     * @param[in] _f  the function, forwarded.
     * @return an optional of the result, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR
    auto transform(
        Func&& _f
    ) const&
        -> optional<typename remove_cv<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<const Type&>()))>::type>
    {
        typedef optional<typename remove_cv<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<const Type&>()))>::type> result_type;

        return this->m_engaged
                   ? result_type(in_place,
                                 re_std::invoke(static_cast<Func&&>(_f),
                                                this->m_value))
                   : result_type();
    }

    /**
     * @brief transform for an rvalue, whose value goes to _f moved.
     *
     * @param[in] _f  the function, forwarded.
     * @return an optional of the result, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR_CPP14
    auto transform(
        Func&& _f
    ) &&
        -> optional<typename remove_cv<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<Type&&>()))>::type>
    {
        typedef optional<typename remove_cv<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<Type&&>()))>::type> result_type;

        return this->m_engaged
                   ? result_type(in_place,
                                 re_std::invoke(
                                     static_cast<Func&&>(_f),
                                     static_cast<Type&&>(this->m_value)))
                   : result_type();
    }

    /**
     * @brief transform for a const rvalue.
     *
     * @param[in] _f  the function, forwarded.
     * @return an optional of the result, or an empty one.
     */
    template<typename Func>
    RE_STD_CONSTEXPR
    auto transform(
        Func&& _f
    ) const&&
        -> optional<typename remove_cv<
               decltype(re_std::invoke(
                   re_std::declval<Func>(),
                   re_std::declval<const Type&&>()))>::type>
    {
        typedef optional<typename remove_cv<
            decltype(re_std::invoke(
                re_std::declval<Func>(),
                re_std::declval<const Type&&>()))>::type> result_type;

        return this->m_engaged
                   ? result_type(in_place,
                                 re_std::invoke(
                                     static_cast<Func&&>(_f),
                                     static_cast<const Type&&>(this->m_value)))
                   : result_type();
    }

    /**
     * @brief Returns this optional when it has a value, and otherwise what _f
     *        returns.
     *
     * @param[in] _f  the function, called with nothing.
     * @return this optional, or what _f returned.
     */
    template<typename Func>
    RE_STD_CONSTEXPR
    optional or_else(
        Func&& _f
    ) const&
    {
        return this->m_engaged
                   ? *this
                   : static_cast<optional>(static_cast<Func&&>(_f)());
    }

    /**
     * @brief or_else for an rvalue, which is moved from.
     *
     * @param[in] _f  the function, called with nothing.
     * @return this optional, or what _f returned.
     */
    template<typename Func>
    RE_STD_CONSTEXPR_CPP14
    optional or_else(
        Func&& _f
    ) &&
    {
        return this->m_engaged
                   ? static_cast<optional&&>(*this)
                   : static_cast<optional>(static_cast<Func&&>(_f)());
    }

    // ---- modifiers ---------------------------------------------------

    /**
     * @brief Disengages the optional, destroying any value.
     */
    void reset() RE_STD_NOEXCEPT
    {
        this->destroy();

        return;
    }

    /**
     * @brief Destroys any value, then builds a new one in place from _args.
     *
     * @param[in] _args  the constructor's arguments, forwarded.
     * @post   The optional is engaged.
     * @return a reference to the new value.
     */
    template<typename... Args>
    Type& emplace(
        Args&&... _args
    )
    {
        //   destroy first: emplace is specified to replace whatever is there,
        // and constructing over a live object would leak it.
        this->destroy();
        this->construct(static_cast<Args&&>(_args)...);

        return this->m_value;
    }

    /**
     * @brief Destroys any value and builds a new one in place from a list and
     *        the rest of _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  the arguments after it, forwarded.
     * @return a reference to the new value.
     */
    template<typename    Item,
             typename... Args>
    typename enable_if<
        is_constructible<Type, std::initializer_list<Item>&, Args&&...>::value,
        Type&>::type
    emplace(
        std::initializer_list<Item> _list,
        Args&&...                   _args
    )
    {
        this->destroy();
        this->construct(_list, static_cast<Args&&>(_args)...);

        return this->m_value;
    }

    /**
     * @brief Exchanges the states of this optional and _other: values swapped,
     *        or the one value moved across.
     *
     * @param[in,out] _other  the optional to exchange with.
     */
    void swap(
        optional& _other
    ) RE_STD_NOEXCEPT_IF(   is_nothrow_move_constructible<Type>::value
                    && is_nothrow_swappable<Type>::value)
    {
        if (this->m_engaged && _other.m_engaged)
        {
            internal::swap_values(this->m_value,
                                  _other.m_value);
        }
        else if (this->m_engaged)
        {
            _other.construct(static_cast<Type&&>(this->m_value));
            this->destroy();
        }
        else if (_other.m_engaged)
        {
            this->construct(static_cast<Type&&>(_other.m_value));
            _other.destroy();
        }

        return;
    }
};

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_HPP

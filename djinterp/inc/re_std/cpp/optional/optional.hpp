/*******************************************************************************
* djinterp [re_std]                                                 optional.hpp
*
* optional class header:
*   optional<T> - a value that may or may not be there, with no allocation and
* no sentinel value stolen from T's range.
*
*   STD IS C++17; re_std IS C++11.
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
* path:      /inc/re_std/cpp/optional/optional.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_HPP
#define RE_STD_OPTIONAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // remove_cv, remove_reference,
                                           // is_same, is_constructible
#include "../utility/utility.hpp"     // operator, is_nothrow_move_constructible
#include "./optional_base.hpp"        // optional_base
#include "./nullopt.hpp"              // nullopt_t
#include "./bad_optional_access.hpp"  // bad_optional_access


namespace re_std
{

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
               !is_same<bare_type, optional>::value
            && !is_same<bare_type, in_place_t>::value
            && !is_same<bare_type, nullopt_t>::value
            &&  is_constructible<Type, Other&&>::value;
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
     * @brief Makes an engaged optional whose value is built from _value.
     *
     * @note    Not for an optional or a cv-qualified one: the guard keeps the
     *          copy and move constructors in charge.
     *
     * @param[in] _value  the value, forwarded.
     */
    template<typename Other = Type,
             typename enable_if<allows_value_ctor<Other>::value, int>::type = 0>
    RE_STD_CONSTEXPR
    optional(
        Other&& _value
    )
        : base_type(in_place, static_cast<Other&&>(_value))
    {}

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
             typename enable_if<allows_value_ctor<Other>::value, int>::type = 0>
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

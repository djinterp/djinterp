/*******************************************************************************
* djinterp [re_std]                                                  variant.hpp
*
* variant<Types...>, one value of one of several types:
*   In the variant itself, without an allocation, and it knows which it is.
*
*   std's IS C++17'S; THIS ONE IS THERE FROM C++11, with what later standards
* added: the value's alternative by P0608 (C++20), and visit as a member
* (C++26).
*
*   AS std's IS MADE.
*     - Copying, moving, assigning and ending are trivial where they are so for
*       every alternative, and are not there where one has none of them:
*       variant_storage.hpp.
*     - The number of the alternative takes one byte up to 254 of them.
*     - An assignment that has to change the alternative makes the new one
*       first where that may throw and moving it does not: so that the old one
*       stays if it throws. Where moving may throw as well the variant can be
*       left without a value, valueless_by_exception().
*
*   IN A CONSTANT EXPRESSION.
*     C++11  what makes one of nothing, of a value and in place, and every look
*            at one; copies where the alternatives' are trivial.
*     C++14  visits.
*     C++20  all of it: an alternative's life is begun by construct_at there.
*
* HOW TO USE
* ----------
*   Include this header for re_std::variant, part of re_std's <variant>; it
* needs C++11 or later. get, get_if, visit and holds_alternative have headers of
* their own; variant_umbrella has all of them.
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
* path:      /inc/re_std/cpp/variant/variant.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IT IS MADE OF
    ------------------
2.  VARIANT
    -------
*/

#ifndef RE_STD_VARIANT_HPP
#define RE_STD_VARIANT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // size_t
#include <initializer_list>  // initializer_list
// re_std
#include "../type_traits/type_traits.hpp"  // conjunction, is_...
#include "../utility/declval.hpp"          // declval
#include "../utility/forward.hpp"          // forward
#include "../utility/in_place_index.hpp"   // in_place_index_t
#include "../utility/in_place_type.hpp"    // in_place_type_t
#include "../utility/move.hpp"             // move
#include "../utility/swap.hpp"             // internal::swap_at
#include "./variant_match.hpp"             // variant_match, variant_index_of
#include "./variant_npos.hpp"              // variant_npos
#include "./variant_storage.hpp"           // variant_base
#include "./variant_visitation.hpp"        // visit_variants


namespace re_std
{


//==============================================================================
// 1.  WHAT IT IS MADE OF
//==============================================================================

namespace internal
{

    // is_in_place
    //   trait: whether a type is one of the two tags of a place: not here.
    template<typename Type>
    struct is_in_place
        : false_type
    {};

    // is_in_place<in_place_type_t<Type>>
    //   trait: true.
    template<typename Type>
    struct is_in_place<in_place_type_t<Type> >
        : true_type
    {};

    // is_in_place<in_place_index_t<Index>>
    //   trait: true.
    template<std::size_t Index>
    struct is_in_place<in_place_index_t<Index> >
        : true_type
    {};

    // variant_takes_at
    //   trait: whether alternative Index is made of a Given; not where there is
    // none of that number.
    template<std::size_t Index,
             bool        IsThere,
             typename    Given,
             typename... Types>
    struct variant_takes_at
        : false_type
    {};

    // variant_takes_at<Index, true, Given, Types...>
    //   trait: that.
    template<std::size_t Index,
             typename    Given,
             typename... Types>
    struct variant_takes_at<Index, true, Given, Types...>
        : is_constructible<typename type_at<Index, Types...>::type, Given>
    {};

    // variant_takes_value
    //   trait: the same of the alternative that a Given makes.
    template<typename    Given,
             typename... Types>
    struct variant_takes_value
        : variant_takes_at<
              variant_match<Given, Types...>::value,
              (variant_match<Given, Types...>::value < sizeof...(Types)),
              Given,
              Types...>
    {};

    // variant_takes
    //   trait: whether a variant is made of a Given as a value: not of a
    // variant of the same types, nor of a tag. Asked in turn, and no further
    // than to the first that says no.
    template<typename    Given,
             typename... Types>
    struct variant_takes
        : conjunction<
              negation<is_same<typename remove_cvref<Given>::type,
                               variant<Types...> > >,
              negation<is_in_place<typename remove_cvref<Given>::type> >,
              variant_takes_value<Given, Types...> >
    {};

    // variant_matched
    //   trait: the type of the alternative that a Given makes.
    template<typename    Given,
             typename... Types>
    struct variant_matched
        : type_at<variant_match<Given, Types...>::value, Types...>
    {};

    // variant_is_assigned_at
    //   trait: whether alternative Index is assigned a Given.
    template<typename    Given,
             typename... Types>
    struct variant_is_assigned_value
        : is_assignable<typename variant_matched<Given, Types...>::type&, Given>
    {};

    // variant_is_assigned
    //   trait: whether a variant is assigned a Given as a value.
    template<typename    Given,
             typename... Types>
    struct variant_is_assigned
        : conjunction<variant_takes<Given, Types...>,
                      variant_is_assigned_value<Given, Types...> >
    {};

    // variant_makes_at
    //   trait: whether alternative Index is there, and made of Args.
    template<bool        IsThere,
             std::size_t Index,
             typename    Pack,
             typename... Args>
    struct variant_makes_at
        : false_type
    {};

    // variant_makes_at<true, Index, variant_types<Types...>, Args...>
    //   trait: that.
    template<std::size_t Index,
             typename... Types,
             typename... Args>
    struct variant_makes_at<true, Index, variant_types<Types...>, Args...>
        : is_constructible<typename type_at<Index, Types...>::type, Args...>
    {};

    // is_kept_in_variant
    //   trait: whether a variant may hold a Type.
    template<typename Type>
    struct is_kept_in_variant
        : integral_constant<bool,
              ( (is_object<Type>::value) &&
                (!is_array<Type>::value) )>
    {};

    // variant_swaps
    //   struct: the step that swaps two alternatives of one number.
    struct variant_swaps
    {
        /**
         * @brief Swaps alternative Index.
         *
         * @param[in,out] _a  the one storage.
         * @param[in,out] _b  the other.
         */
        template<std::size_t Index,
                 typename    Storage>
        static RE_STD_CONSTEXPR_CPP20
        void
        at(
            Storage& _a,
            Storage& _b
        )
        {
            internal::swap_at(
                re_std::addressof(variant_element<Index>::of(_a.m_union)),
                re_std::addressof(variant_element<Index>::of(_b.m_union)));

            return;
        }
    };

}  // internal


//==============================================================================
// 2.  VARIANT
//==============================================================================

// variant
//   class: a value of one of Types.
template<typename... Types>
class variant
    : private internal::variant_base<Types...>
{
    // base
    //   type: what holds the value, and copies and assigns it.
    typedef internal::variant_base<Types...> base;

    // types
    //   type: the alternatives in one type.
    typedef internal::variant_types<Types...> types;

    static_assert((sizeof...(Types) > 0),
        "re_std::variant must have at least one alternative");

    static_assert(
        internal::variant_all<internal::is_kept_in_variant, Types...>::value,
        "re_std::variant holds objects: no reference, no array and no void");

    friend struct internal::variant_access;

public:
    // ---- construction ------------------------------------------------

    /**
     * @brief Makes a variant that holds the first alternative, made of nothing;
     *        there where that is.
     */
    template<typename First = typename internal::type_at<0, Types...>::type,
             typename enable_if<is_default_constructible<First>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    variant() noexcept(is_nothrow_default_constructible<First>::value)
        : base(in_place_index_t<0>())
    {}

    // the constructors that copy and move, and the assignments, are the base's:
    // written here they would be trivial for no alternatives

    /**
     * @brief Makes a variant that holds the alternative that _value makes.
     *
     * @param[in] _value  the value, forwarded.
     */
    template<typename Given,
             typename enable_if<internal::variant_takes<Given, Types...>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    variant(
        Given&& _value
    ) noexcept(is_nothrow_constructible<
                   typename internal::variant_matched<Given, Types...>::type,
                   Given>::value)
        : base(in_place_index_t<
                   internal::variant_match<Given, Types...>::value>(),
               re_std::forward<Given>(_value))
    {}

    /**
     * @brief Makes a variant that holds a Type, made of _args.
     *
     * @param[in] _args  what it is made of, forwarded.
     */
    template<typename    Type,
             typename... Args,
             typename enable_if<
                 conjunction<
                     internal::variant_has_once<Type, Types...>,
                     is_constructible<Type, Args...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    variant(
        in_place_type_t<Type>,
        Args&&... _args
    ) noexcept(is_nothrow_constructible<Type, Args...>::value)
        : base(in_place_index_t<
                   internal::variant_index_of<Type, Types...>::value>(),
               re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes a variant that holds a Type, made of a list and _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     */
    template<typename    Type,
             typename    Item,
             typename... Args,
             typename enable_if<
                 conjunction<
                     internal::variant_has_once<Type, Types...>,
                     is_constructible<Type,
                                      std::initializer_list<Item>&,
                                      Args...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    variant(
        in_place_type_t<Type>,
        std::initializer_list<Item> _list,
        Args&&...                   _args
    ) noexcept(is_nothrow_constructible<Type,
                                        std::initializer_list<Item>&,
                                        Args...>::value)
        : base(in_place_index_t<
                   internal::variant_index_of<Type, Types...>::value>(),
               _list,
               re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes a variant that holds alternative Index, made of _args.
     *
     * @param[in] _args  what it is made of, forwarded.
     */
    template<std::size_t Index,
             typename... Args,
             typename enable_if<
                 internal::variant_makes_at<(Index < sizeof...(Types)),
                                            Index,
                                            types,
                                            Args...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    variant(
        in_place_index_t<Index> _place,
        Args&&...               _args
    ) noexcept(is_nothrow_constructible<
                   typename internal::type_at<Index, Types...>::type,
                   Args...>::value)
        : base(_place, re_std::forward<Args>(_args)...)
    {}

    /**
     * @brief Makes a variant that holds alternative Index, made of a list and
     *        _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     */
    template<std::size_t Index,
             typename    Item,
             typename... Args,
             typename enable_if<
                 internal::variant_makes_at<(Index < sizeof...(Types)),
                                            Index,
                                            types,
                                            std::initializer_list<Item>&,
                                            Args...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    variant(
        in_place_index_t<Index>     _place,
        std::initializer_list<Item> _list,
        Args&&...                   _args
    ) noexcept(is_nothrow_constructible<
                   typename internal::type_at<Index, Types...>::type,
                   std::initializer_list<Item>&,
                   Args...>::value)
        : base(_place, _list, re_std::forward<Args>(_args)...)
    {}

    // ---- assignment --------------------------------------------------

    /**
     * @brief Assigns _value to the alternative that it makes, or has that one
     *        in the place of another.
     *
     * @param[in] _value  the value, forwarded.
     * @return *this.
     */
    template<typename Given,
             typename enable_if<
                 internal::variant_is_assigned<Given, Types...>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    variant&
    operator=(
        Given&& _value
    ) noexcept(
        ( (is_nothrow_assignable<
               typename internal::variant_matched<Given, Types...>::type&,
               Given>::value) &&
          (is_nothrow_constructible<
               typename internal::variant_matched<Given, Types...>::type,
               Given>::value) ))
    {
        // element, place
        //   type: the alternative that the value makes, and its number.
        typedef typename internal::variant_matched<Given, Types...>::type
            element;
        typedef internal::variant_match<Given, Types...> place;

        if (this->m_index == place::value)
        {
            internal::variant_element<place::value>::of(this->m_union) =
                re_std::forward<Given>(_value);
        }
        else
        {
            this->template replace<place::value>(
                integral_constant<
                    bool,
                    ( (is_nothrow_constructible<element, Given>::value) ||
                      (!is_nothrow_move_constructible<element>::value) )>(),
                re_std::forward<Given>(_value));
        }

        return *this;
    }

    /**
     * @brief Ends the value, and has alternative Index in its place, made of
     *        _args.
     *
     * @note    Where that throws the variant is left without a value.
     *
     * @param[in] _args  what it is made of, forwarded.
     * @return the new value.
     */
    template<std::size_t Index,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    typename enable_if<
        internal::variant_makes_at<(Index < sizeof...(Types)),
                                   Index,
                                   types,
                                   Args...>::value,
        internal::type_at<Index, Types...> >::type::type&
    emplace(
        Args&&... _args
    )
    {
        this->destroy();
        this->template construct<Index>(re_std::forward<Args>(_args)...);

        return internal::variant_element<Index>::of(this->m_union);
    }

    /**
     * @brief Ends the value, and has alternative Index in its place, made of a
     *        list and _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     * @return the new value.
     */
    template<std::size_t Index,
             typename    Item,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    typename enable_if<
        internal::variant_makes_at<(Index < sizeof...(Types)),
                                   Index,
                                   types,
                                   std::initializer_list<Item>&,
                                   Args...>::value,
        internal::type_at<Index, Types...> >::type::type&
    emplace(
        std::initializer_list<Item> _list,
        Args&&...                   _args
    )
    {
        this->destroy();
        this->template construct<Index>(_list,
                                        re_std::forward<Args>(_args)...);

        return internal::variant_element<Index>::of(this->m_union);
    }

    /**
     * @brief Ends the value, and has a Type in its place, made of _args.
     *
     * @param[in] _args  what it is made of, forwarded.
     * @return the new value.
     */
    template<typename    Type,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    typename enable_if<
        conjunction<
            internal::variant_has_once<Type, Types...>,
            is_constructible<Type, Args...> >::value,
        Type&>::type
    emplace(
        Args&&... _args
    )
    {
        return emplace<internal::variant_index_of<Type, Types...>::value>(
            re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Ends the value, and has a Type in its place, made of a list and
     *        _args.
     *
     * @param[in] _list  the list.
     * @param[in] _args  what follows it, forwarded.
     * @return the new value.
     */
    template<typename    Type,
             typename    Item,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    typename enable_if<
        conjunction<
            internal::variant_has_once<Type, Types...>,
            is_constructible<Type,
                             std::initializer_list<Item>&,
                             Args...> >::value,
        Type&>::type
    emplace(
        std::initializer_list<Item> _list,
        Args&&...                   _args
    )
    {
        return emplace<internal::variant_index_of<Type, Types...>::value>(
            _list,
            re_std::forward<Args>(_args)...);
    }

    /**
     * @brief Exchanges the two variants' values.
     *
     * @param[in,out] _other  the other variant.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        variant& _other
    ) noexcept(
        ( (internal::variant_all<is_nothrow_move_constructible,
                                 Types...>::value) &&
          (internal::variant_all<is_nothrow_swappable, Types...>::value) ))
    {
        static_assert(
            internal::variant_all<is_move_constructible, Types...>::value,
            "re_std::variant: what is swapped must be movable");

        // storage
        //   type: the class of the base that has the value.
        typedef internal::variant_storage<Types...> storage;

        storage& here  = *this;
        storage& there = _other;

        if (here.m_index == there.m_index)
        {
            if (!valueless_by_exception())
            {
                internal::variant_switch<
                    void,
                    internal::variant_swaps,
                    0,
                    sizeof...(Types)>::call(here.m_index,
                                            here,
                                            there);
            }

            return;
        }

        storage kept;

        kept.move_from(re_std::move(there));
        there.destroy();
        there.move_from(re_std::move(here));
        here.destroy();
        here.move_from(re_std::move(kept));

        return;
    }

    // ---- observers ---------------------------------------------------

    /**
     * @brief Says which alternative there is.
     *
     * @return its number; variant_npos where there is no value.
     */
    RE_STD_CONSTEXPR
    std::size_t
    index() const RE_STD_NOEXCEPT
    {
        return ( (this->m_index == base::number::none)
                 ? variant_npos
                 : static_cast<std::size_t>(this->m_index) );
    }

    /**
     * @brief Says whether the variant was left without a value.
     *
     * @return true if it was.
     */
    RE_STD_CONSTEXPR
    bool
    valueless_by_exception() const RE_STD_NOEXCEPT
    {
        return (this->m_index == base::number::none);
    }

    // ---- visits ------------------------------------------------------

    /**
     * @brief Calls _visitor with the value.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives.
     */
    template<typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    typename internal::visited_result<Visitor, variant&>::type
    visit(
        Visitor&& _visitor
    ) &
    {
        return internal::visit_variants<
            typename internal::visited_result<Visitor, variant&>::type,
            false>(re_std::forward<Visitor>(_visitor),
                   *this);
    }

    /**
     * @brief Calls _visitor with the value, for a Result.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives, as a Result.
     */
    template<typename Result,
             typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    Result
    visit(
        Visitor&& _visitor
    ) &
    {
        return internal::visit_variants<Result, true>(
            re_std::forward<Visitor>(_visitor),
            *this);
    }

    /**
     * @brief Calls _visitor with the value, of a const variant.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives.
     */
    template<typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    typename internal::visited_result<Visitor, const variant&>::type
    visit(
        Visitor&& _visitor
    ) const&
    {
        return internal::visit_variants<
            typename internal::visited_result<Visitor, const variant&>::type,
            false>(re_std::forward<Visitor>(_visitor),
                   *this);
    }

    /**
     * @brief Calls _visitor with the value, of a const variant, for a Result.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives, as a Result.
     */
    template<typename Result,
             typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    Result
    visit(
        Visitor&& _visitor
    ) const&
    {
        return internal::visit_variants<Result, true>(
            re_std::forward<Visitor>(_visitor),
            *this);
    }

    /**
     * @brief Calls _visitor with the value, to be moved from.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives.
     */
    template<typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    typename internal::visited_result<Visitor, variant>::type
    visit(
        Visitor&& _visitor
    ) &&
    {
        return internal::visit_variants<
            typename internal::visited_result<Visitor, variant>::type,
            false>(re_std::forward<Visitor>(_visitor),
                   re_std::move(*this));
    }

    /**
     * @brief Calls _visitor with the value, to be moved from, for a Result.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives, as a Result.
     */
    template<typename Result,
             typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    Result
    visit(
        Visitor&& _visitor
    ) &&
    {
        return internal::visit_variants<Result, true>(
            re_std::forward<Visitor>(_visitor),
            re_std::move(*this));
    }

    /**
     * @brief Calls _visitor with the value, of a const variant, as an rvalue.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives.
     */
    template<typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    typename internal::visited_result<Visitor, const variant>::type
    visit(
        Visitor&& _visitor
    ) const&&
    {
        return internal::visit_variants<
            typename internal::visited_result<Visitor, const variant>::type,
            false>(re_std::forward<Visitor>(_visitor),
                   re_std::move(*this));
    }

    /**
     * @brief Calls _visitor with the value, of a const variant, as an rvalue,
     *        for a Result.
     *
     * @param[in] _visitor  the visitor, forwarded.
     * @return what it gives, as a Result.
     */
    template<typename Result,
             typename Visitor>
    RE_STD_CONSTEXPR_CPP14
    Result
    visit(
        Visitor&& _visitor
    ) const&&
    {
        return internal::visit_variants<Result, true>(
            re_std::forward<Visitor>(_visitor),
            re_std::move(*this));
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_HPP

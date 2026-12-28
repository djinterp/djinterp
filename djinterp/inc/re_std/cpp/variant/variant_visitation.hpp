/*******************************************************************************
* djinterp [re_std]                                       variant_visitation.hpp
*
* The workings of visit:
*   The variants are asked one after the other which alternative they hold, by
* variant_switch, and where all have said, the visitor is called with the
* alternatives, each an lvalue or an rvalue, const or not, as its variant was
* given. What a call gives with the first alternative of each is what visit
* gives; every other call has to give the same, but where the result is named.
*   A class that derives from a variant is visited as the variant.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <variant> instead.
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
* path:      /inc/re_std/cpp/variant/variant_visitation.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTO A VARIANT
    --------------
2.  THE CALL
    --------
3.  ONE VARIANT AFTER THE OTHER
    ---------------------------
*/

#ifndef RE_STD_VARIANT_VISITATION_HPP
#define RE_STD_VARIANT_VISITATION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/invoke.hpp"         // invoke
#include "../functional/invoke_r.hpp"       // invoke_r
#include "../type_traits/type_traits.hpp"   // invoke_result, is_same
#include "../utility/declval.hpp"           // declval
#include "../utility/forward.hpp"           // forward
#include "../utility/integer_sequence.hpp"  // index_sequence
#include "./bad_variant_access.hpp"         // throw_bad_variant_access
#include "./variant_alternative.hpp"        // type_at
#include "./variant_dispatch.hpp"           // variant_switch
#include "./variant_storage.hpp"            // variant_storage


namespace re_std
{

// forward declarations
template<typename... Types>
class variant;  // variant.hpp's

namespace internal
{


//==============================================================================
// 1.  INTO A VARIANT
//==============================================================================

    // variant_access
    //   struct: what looks into a variant without asking what it holds.
    struct variant_access
    {
        /**
         * @brief Gives alternative Index of a variant.
         *
         * @param[in] _variant  the variant.
         * @pre   It holds that; not checked.
         * @return a reference to it.
         */
        template<std::size_t Index,
                 typename... Types>
        static RE_STD_CONSTEXPR
        typename type_at<Index, Types...>::type&
        at(
            variant<Types...>& _variant
        ) RE_STD_NOEXCEPT
        {
            return variant_element<Index>::of(
                static_cast<variant_storage<Types...>&>(_variant).m_union);
        }

        /**
         * @brief Gives alternative Index of a const variant.
         *
         * @param[in] _variant  the variant.
         * @pre   It holds that; not checked.
         * @return a reference to it.
         */
        template<std::size_t Index,
                 typename... Types>
        static RE_STD_CONSTEXPR
        const typename type_at<Index, Types...>::type&
        at(
            const variant<Types...>& _variant
        ) RE_STD_NOEXCEPT
        {
            return variant_element<Index>::of(
                static_cast<const variant_storage<Types...>&>(
                    _variant).m_union);
        }

        /**
         * @brief Gives alternative Index of a variant that is an rvalue.
         *
         * @param[in] _variant  the variant.
         * @pre   It holds that; not checked.
         * @return a reference to it.
         */
        template<std::size_t Index,
                 typename... Types>
        static RE_STD_CONSTEXPR
        typename type_at<Index, Types...>::type&&
        at(
            variant<Types...>&& _variant
        ) RE_STD_NOEXCEPT
        {
            return static_cast<typename type_at<Index, Types...>::type&&>(
                variant_element<Index>::of(
                    static_cast<variant_storage<Types...>&>(
                        _variant).m_union));
        }

        /**
         * @brief Gives alternative Index of a const variant that is an rvalue.
         *
         * @param[in] _variant  the variant.
         * @pre   It holds that; not checked.
         * @return a reference to it.
         */
        template<std::size_t Index,
                 typename... Types>
        static RE_STD_CONSTEXPR
        const typename type_at<Index, Types...>::type&&
        at(
            const variant<Types...>&& _variant
        ) RE_STD_NOEXCEPT
        {
            return static_cast<const typename type_at<Index, Types...>::type&&>(
                variant_element<Index>::of(
                    static_cast<const variant_storage<Types...>&>(
                        _variant).m_union));
        }

        /**
         * @brief Gives a variant's number, npos of its own kind for none.
         *
         * @param[in] _variant  the variant.
         * @return the number.
         */
        template<typename... Types>
        static RE_STD_CONSTEXPR
        typename variant_storage<Types...>::number::type
        index(
            const variant<Types...>& _variant
        ) RE_STD_NOEXCEPT
        {
            return static_cast<const variant_storage<Types...>&>(
                _variant).m_index;
        }

        /**
         * @brief Gives a variant's storage.
         *
         * @param[in] _variant  the variant.
         * @return a reference to it.
         */
        template<typename... Types>
        static RE_STD_CONSTEXPR_CPP14
        variant_storage<Types...>&
        storage(
            variant<Types...>& _variant
        ) RE_STD_NOEXCEPT
        {
            return _variant;
        }
    };

    // as_variant
    //   function: a variant, or the variant that a class derives from, as it is
    // given: one for each way.
    template<typename... Types>
    RE_STD_CONSTEXPR
    variant<Types...>&
    as_variant(
        variant<Types...>& _variant
    ) RE_STD_NOEXCEPT
    {
        return _variant;
    }

    template<typename... Types>
    RE_STD_CONSTEXPR
    const variant<Types...>&
    as_variant(
        const variant<Types...>& _variant
    ) RE_STD_NOEXCEPT
    {
        return _variant;
    }

    template<typename... Types>
    RE_STD_CONSTEXPR
    variant<Types...>&&
    as_variant(
        variant<Types...>&& _variant
    ) RE_STD_NOEXCEPT
    {
        return static_cast<variant<Types...>&&>(_variant);
    }

    template<typename... Types>
    RE_STD_CONSTEXPR
    const variant<Types...>&&
    as_variant(
        const variant<Types...>&& _variant
    ) RE_STD_NOEXCEPT
    {
        return static_cast<const variant<Types...>&&>(_variant);
    }

    // variant_count
    //   trait: how many alternatives a variant has.
    template<typename Variant>
    struct variant_count;

    // variant_count<variant<Types...>>
    //   trait: that many.
    template<typename... Types>
    struct variant_count<variant<Types...> >
        : integral_constant<std::size_t, sizeof...(Types)>
    {};


//==============================================================================
// 2.  THE CALL
//==============================================================================

    // variant_call
    //   struct: the call of a visitor whose result is named.
    template<typename Result,
             bool     IsNamed>
    struct variant_call
    {
        /**
         * @brief Calls _visitor with the alternatives.
         *
         * @param[in] _visitor       the visitor, forwarded.
         * @param[in] _alternatives  the alternatives, forwarded.
         * @return what it gives, as a Result.
         */
        template<typename    Visitor,
                 typename... Alternatives>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            Visitor&&         _visitor,
            Alternatives&&... _alternatives
        )
        {
            return re_std::invoke_r<Result>(
                re_std::forward<Visitor>(_visitor),
                re_std::forward<Alternatives>(_alternatives)...);
        }
    };

    // variant_call<Result, false>
    //   struct: the call of one whose result is the first alternatives' own.
    template<typename Result>
    struct variant_call<Result, false>
    {
        /**
         * @brief Calls _visitor with the alternatives.
         *
         * @param[in] _visitor       the visitor, forwarded.
         * @param[in] _alternatives  the alternatives, forwarded.
         * @return what it gives.
         */
        template<typename    Visitor,
                 typename... Alternatives>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            Visitor&&         _visitor,
            Alternatives&&... _alternatives
        )
        {
            static_assert(
                is_same<Result,
                        typename invoke_result<Visitor,
                                               Alternatives...>::type>::value,
                "re_std::visit: the visitor has to give the same type for "
                "every alternative; visit<Result> converts");

            return re_std::invoke(
                re_std::forward<Visitor>(_visitor),
                re_std::forward<Alternatives>(_alternatives)...);
        }
    };


//==============================================================================
// 3.  ONE VARIANT AFTER THE OTHER
//==============================================================================

    /**
     * @brief Gives the number of the first variant.
     *
     * @param[in] _first  the variant.
     * @return the number.
     */
    template<typename    First,
             typename... Rest>
    RE_STD_CONSTEXPR
    std::size_t
    variant_index_at(
        integral_constant<std::size_t, 0>,
        const First& _first,
        const Rest&...
    ) RE_STD_NOEXCEPT
    {
        return variant_access::index(_first);
    }

    /**
     * @brief Gives the number of a later variant.
     *
     * @param[in] _rest  the variants after the first.
     * @return the number.
     */
    template<std::size_t Place,
             typename    First,
             typename... Rest>
    RE_STD_CONSTEXPR
    std::size_t
    variant_index_at(
        integral_constant<std::size_t, Place>,
        const First&,
        const Rest&... _rest
    ) RE_STD_NOEXCEPT
    {
        return internal::variant_index_at(
            integral_constant<std::size_t, Place - 1>(),
            _rest...);
    }

    // variant_visits
    //   struct: the visit where the numbers of the first variants are known,
    // Indices, and Left others are to be asked.
    template<typename    Result,
             bool        IsNamed,
             typename    Indices,
             std::size_t Left>
    struct variant_visits;

    // variant_visits<Result, IsNamed, index_sequence<Indices...>, Left>
    //   struct: asks the next one.
    template<typename       Result,
             bool           IsNamed,
             std::size_t... Indices,
             std::size_t    Left>
    struct variant_visits<Result, IsNamed, index_sequence<Indices...>, Left>
    {
        /**
         * @brief Goes on, where the next one holds alternative Index.
         *
         * @param[in] _visitor   the visitor, forwarded.
         * @param[in] _variants  all the variants, forwarded.
         * @return what the visitor gives.
         */
        template<std::size_t Index,
                 typename    Visitor,
                 typename... Variants>
        static RE_STD_CONSTEXPR_CPP14
        Result
        at(
            Visitor&&     _visitor,
            Variants&&... _variants
        )
        {
            return variant_visits<
                Result,
                IsNamed,
                index_sequence<Indices..., Index>,
                Left - 1>::call(re_std::forward<Visitor>(_visitor),
                                re_std::forward<Variants>(_variants)...);
        }

        /**
         * @brief Asks the next one what it holds.
         *
         * @param[in] _visitor   the visitor, forwarded.
         * @param[in] _variants  all the variants, forwarded.
         * @return what the visitor gives.
         */
        template<typename    Visitor,
                 typename... Variants>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            Visitor&&     _visitor,
            Variants&&... _variants
        )
        {
            // place, next
            //   type: the next one's place among the variants, and its type.
            typedef integral_constant<std::size_t, sizeof...(Indices)> place;
            typedef typename remove_cvref<
                typename type_at<sizeof...(Indices), Variants...>::type>::type
                next;

            return variant_switch<
                Result,
                variant_visits,
                0,
                variant_count<next>::value>::call(
                    internal::variant_index_at(place(), _variants...),
                    re_std::forward<Visitor>(_visitor),
                    re_std::forward<Variants>(_variants)...);
        }
    };

    // variant_visits<Result, IsNamed, index_sequence<Indices...>, 0>
    //   struct: all have been asked: calls the visitor.
    template<typename       Result,
             bool           IsNamed,
             std::size_t... Indices>
    struct variant_visits<Result, IsNamed, index_sequence<Indices...>, 0>
    {
        /**
         * @brief Calls the visitor with the alternatives.
         *
         * @param[in] _visitor   the visitor, forwarded.
         * @param[in] _variants  all the variants, forwarded.
         * @return what the visitor gives.
         */
        template<typename    Visitor,
                 typename... Variants>
        static RE_STD_CONSTEXPR_CPP14
        Result
        call(
            Visitor&&     _visitor,
            Variants&&... _variants
        )
        {
            return variant_call<Result, IsNamed>::call(
                re_std::forward<Visitor>(_visitor),
                variant_access::at<Indices>(
                    re_std::forward<Variants>(_variants))...);
        }
    };

    /**
     * @brief Says that no variant is without a value.
     *
     * @return false.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    is_any_valueless() RE_STD_NOEXCEPT
    {
        return false;
    }

    /**
     * @brief Says whether one of some variants is without a value.
     *
     * @param[in] _first  the first of them.
     * @param[in] _rest   the others.
     * @return true if one is.
     */
    template<typename... Types,
             typename... Rest>
    RE_STD_CONSTEXPR
    bool
    is_any_valueless(
        const variant<Types...>& _first,
        const Rest&...           _rest
    ) RE_STD_NOEXCEPT
    {
        return ( (variant_access::index(_first) ==
                  variant_storage<Types...>::number::none) ||
                 (internal::is_any_valueless(_rest...)) );
    }

    /**
     * @brief Visits variants; throws bad_variant_access where one is without a
     *        value.
     *
     * @param[in] _visitor   the visitor, forwarded.
     * @param[in] _variants  the variants, forwarded.
     * @return what the visitor gives.
     */
    template<typename    Result,
             bool        IsNamed,
             typename    Visitor,
             typename... Variants>
    RE_STD_CONSTEXPR_CPP14
    Result
    visit_variants(
        Visitor&&     _visitor,
        Variants&&... _variants
    )
    {
        if (internal::is_any_valueless(_variants...))
        {
            internal::throw_bad_variant_access();
        }

        return variant_visits<
            Result,
            IsNamed,
            index_sequence<>,
            sizeof...(Variants)>::call(
                re_std::forward<Visitor>(_visitor),
                re_std::forward<Variants>(_variants)...);
    }

    // visited_result_if
    //   trait: what a Visitor gives of the first alternatives: nothing where
    // one of Variants is no variant.
    template<typename    Enable,
             typename    Visitor,
             typename... Variants>
    struct visited_result_if
    {};

    // visited_result_if<void_t<...>, Visitor, Variants...>
    //   trait: what it gives, where all are.
    template<typename    Visitor,
             typename... Variants>
    struct visited_result_if<
        void_t<decltype(internal::as_variant(re_std::declval<Variants>()))...>,
        Visitor,
        Variants...>
        : invoke_result<
              Visitor,
              decltype(variant_access::at<0>(
                  internal::as_variant(re_std::declval<Variants>())))...>
    {};

    // visited_result
    //   trait: what a Visitor gives of the first alternative of each of
    // Variants, references to variants or to what derives from one.
    template<typename    Visitor,
             typename... Variants>
    struct visited_result
        : visited_result_if<void, Visitor, Variants...>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_VISITATION_HPP

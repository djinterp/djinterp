/*******************************************************************************
* djinterp [re_std]                                              ranges_swap.hpp
*
* ranges::swap, which swaps two values the best way there is:
*   The first of these that serves is taken:
*
*     1. a swap that argument-dependent lookup finds for the two operands, one
*        of a class, a union or an enumeration;
*     2. for two arrays of one extent, element by element;
*     3. by three moves, for two lvalues of one type that can be moved and
*        assigned to.
*
*   Otherwise the call is no candidate, which is how swappable<T> can say no.
*
*   It is in namespace ranges, and std specifies it in <concepts>, whose
* swappable is stated by it; so it is here.
*
*   WHY AN OBJECT AND NOT A FUNCTION.
*   `using re_std::swap; swap(a, b);` is the old two-step dance, and every
* caller has to remember the first step. The object is found by its name alone,
* and its call looks for the operands' own swap itself.
*
*   THE POISON PILL.
*   The deleted swap below is neither dead code nor a mistake: with it in sight,
* the unqualified call finds what argument-dependent lookup finds alone, and
* takes no re_std::swap or std::swap found by ordinary lookup. A swap of the
* operands' own namespace, or a friend of their class, is better than the pill.
* std::swap itself is such a one for a class of std's.
*
*   std's is C++20's; this one is there from C++11, and a constant expression
* from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::swap, part of re_std's <concepts>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/concepts/ranges_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_RANGES_SWAP_HPP
#define RE_STD_CONCEPTS_RANGES_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../cstddef/size_t.hpp"           // size_t
#include "../type_traits/type_traits.hpp"  // enable_if, integral_constant,
                                           // is_..., remove_reference, void_t
#include "../utility/declval.hpp"  // declval

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "./assignable_from.hpp"     // assignable_from
    #include "./move_constructible.hpp"  // move_constructible
#endif


namespace re_std
{

namespace ranges
{

namespace internal
{

namespace swap_cpo
{

    /**
     * @brief The poison pill: deleted, and visible to the unqualified call
     *        below, so that only a swap found by argument-dependent lookup can
     *        win.
     */
    template<typename Type>
    void
    swap(
        Type&,
        Type&
    ) = delete;

    // has_a_namespace
    //   trait: whether argument-dependent lookup looks anywhere for a type: it
    // does for a class, a union and an enumeration.
    template<typename Type,
             typename Bare = typename remove_reference<Type>::type>
    struct has_a_namespace
        : integral_constant<bool,
                            ( (is_class<Bare>::value)  ||
                              (is_union<Bare>::value)  ||
                              (is_enum<Bare>::value) )>
    {};

    // is_swap_found
    //   trait: whether that finds a swap for two operands: false here.
    template<typename TypeA,
             typename TypeB,
             typename = void>
    struct is_swap_found
        : false_type
    {};

    // is_swap_found<TypeA, TypeB, void_t<...>>
    //   trait: true.
    template<typename TypeA,
             typename TypeB>
    struct is_swap_found<TypeA,
                         TypeB,
                         void_t<decltype(swap(re_std::declval<TypeA>(),
                                              re_std::declval<TypeB>()))> >
        : true_type
    {};

    // has_own_swap
    //   trait: the same, and false for two pointers or numbers, for which
    // nothing is looked up.
    template<typename TypeA,
             typename TypeB,
             bool     Looks = ( (has_a_namespace<TypeA>::value) ||
                                (has_a_namespace<TypeB>::value) )>
    struct has_own_swap
        : false_type
    {};

    // has_own_swap<TypeA, TypeB, true>
    //   trait: that.
    template<typename TypeA,
             typename TypeB>
    struct has_own_swap<TypeA, TypeB, true>
        : is_swap_found<TypeA, TypeB>
    {};

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // is_moved_and_assigned
    //   trait: move_constructible and assignable_from its own kind.
    template<typename Type>
    struct is_moved_and_assigned
        : integral_constant<bool,
                            (    move_constructible<Type>
                              && assignable_from<Type&, Type> )>
    {};

#else

    // is_moved_and_assigned
    //   trait: whether a value can be made of another that is given up, and
    // take its value.
    template<typename Type>
    struct is_moved_and_assigned
        : integral_constant<bool,
                            ( (is_nothrow_destructible<Type>::value)  &&
                              (is_move_constructible<Type>::value)    &&
                              (is_move_assignable<Type>::value) )>
    {};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // fn
    //   struct: the type of ranges::swap.
    struct fn
    {
        /**
         * @brief Swaps _a and _b through the swap that argument-dependent
         *        lookup finds for them.
         *
         * @param[in,out] _a  the first operand.
         * @param[in,out] _b  the second operand.
         */
        template<typename TypeA,
                 typename TypeB>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<has_own_swap<TypeA, TypeB>::value>::type
        operator()(
            TypeA&& _a,
            TypeB&& _b
        ) const noexcept(noexcept(swap(static_cast<TypeA&&>(_a),
                                       static_cast<TypeB&&>(_b))))
        {
            swap(static_cast<TypeA&&>(_a),
                 static_cast<TypeB&&>(_b));

            return;
        }

        /**
         * @brief Swaps two arrays of one extent element by element.
         *
         * @note    Each element comes back to this object, so arrays of arrays
         *          work. fn is incomplete here, so the constraint and the
         *          noexcept operand name it through a reference only.
         *
         * @param[in,out] _a  the first array.
         * @param[in,out] _b  the second array.
         */
        template<typename TypeA,
                 typename TypeB,
                 size_t   Size,
                 typename Self = fn,
                 typename = typename enable_if<
                     !has_own_swap<TypeA (&)[Size],
                                   TypeB (&)[Size]>::value>::type,
                 typename = decltype(re_std::declval<const Self&>()(
                                         re_std::declval<TypeA&>(),
                                         re_std::declval<TypeB&>()))>
        RE_STD_CONSTEXPR_CPP14
        void operator()(
            TypeA (&_a)[Size],
            TypeB (&_b)[Size]
        ) const noexcept(noexcept(re_std::declval<const Self&>()(*_a, *_b)))
        {
            // swap each pair of elements through this object
            for (size_t i = 0; i < Size; ++i)
            {
                (*this)(_a[i], _b[i]);
            }

            return;
        }

        /**
         * @brief Swaps _a and _b by three moves, where no swap is found for
         *        them by argument-dependent lookup.
         *
         * @param[in,out] _a  the first operand.
         * @param[in,out] _b  the second operand.
         */
        template<typename Type>
        RE_STD_CONSTEXPR_CPP14
        typename enable_if<( (!has_own_swap<Type&, Type&>::value) &&
                             (is_moved_and_assigned<Type>::value) )>::type
        operator()(
            Type& _a,
            Type& _b
        ) const noexcept(( (is_nothrow_move_constructible<Type>::value) &&
                           (is_nothrow_move_assignable<Type>::value) ))
        {
            Type tmp = static_cast<Type&&>(_a);

            _a = static_cast<Type&&>(_b);
            _b = static_cast<Type&&>(tmp);

            return;
        }
    };

}  // swap_cpo

}  // internal

    // swap
    //   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    inline constexpr internal::swap_cpo::fn swap = internal::swap_cpo::fn();
#else
    static constexpr internal::swap_cpo::fn swap = internal::swap_cpo::fn();
#endif

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CONCEPTS_RANGES_SWAP_HPP

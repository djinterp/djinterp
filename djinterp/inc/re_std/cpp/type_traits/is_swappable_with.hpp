/*******************************************************************************
* djinterp [re_std]                                        is_swappable_with.hpp
*
* is_swappable_with trait:
*   true_type if swap(declval<T>(), declval<U>()) and the reverse call are
* both well-formed expressions in unevaluated context, false_type otherwise.
*
*   LOOKUP:
*   The unqualified swap() call participates in argument-dependent lookup, and
* re_std::swap is brought into the detection namespace via using-declaration so
* that user types relying on the generic re_std swap fallback are correctly
* reported as swappable. This mirrors the "using std::swap; swap(t, u);" rule
* from [swappable.requirements] in the C++ standard.
*
*   PORTABILITY:
*   Available on C++11 and later. C++98/03 omits the trait entirely because
* the underlying SFINAE probe requires decltype, declval, and rvalue
* references. Returning false_type unconditionally on C++98/03 would be
* incorrect (built-in types are swappable), so omission is the only sound
* fallback.
*
*   DEPENDENCIES:
*   re_std::swap from /inc/re_std/cpp/utility/swap.hpp and re_std::declval
* from /inc/re_std/cpp/utility/declval.hpp must be declared before this
* header is included. If the utility headers are not yet present in the
* tree, this file will fail to compile at the using-declaration on the line
* `using re_std::swap;`.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_swappable_with and
* re_std::is_swappable_with_v, part of re_std's <type_traits>; it needs C++11 or
* later.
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
* path:      /inc/re_std/cpp/type_traits/is_swappable_with.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.29
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_IS_SWAPPABLE_WITH_HPP
#define RE_STD_TYPE_TRAITS_IS_SWAPPABLE_WITH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"  // integral_constant
#include "./true_type.hpp"          // true_type
#include "./false_type.hpp"         // false_type
#include "./void_t.hpp"             // void_t
#include "../utility/declval.hpp"   // declval
#include "../utility/swap.hpp"      // swap


namespace re_std
{

    namespace internal
    {

        // swappable_lookup
        //   namespace: where an unqualified swap is found by argument-dependent
        //              lookup alone: the swap declared here hides re_std's
        //              from it, which is asked for by its full name instead.
        //              So what is found is what internal::swap_at calls.
        namespace swappable_lookup
        {

            // swap_hidden
            //   struct: a type no caller has.
            struct swap_hidden
            {};

            void
            swap(
                swap_hidden,
                swap_hidden
            );

            // is_swappable_by_adl
            //   trait: whether swap(t, u) is well-formed by argument-dependent
            //          lookup, and noexcept.
            template<typename T,
                     typename U,
                     typename = void>
            struct is_swappable_by_adl
                : false_type
            {
                static constexpr bool nothrow = false;
            };

            template<typename T,
                     typename U>
            struct is_swappable_by_adl<
                T,
                U,
                re_std::void_t<
                    decltype( swap( re_std::declval<T>(),
                                    re_std::declval<U>() ) )
                    > >
                : true_type
            {
                static constexpr bool nothrow =
                    noexcept( swap( re_std::declval<T>(),
                                    re_std::declval<U>() ) );
            };

            // with_re_std
            //   namespace: where re_std's swap is found too, as by the
            //              standard's using-declaration: a swap that is
            //              deleted is then preferred to it, and refuses.
            namespace with_re_std
            {

                using re_std::swap;

                // is_swappable_by_re_std
                //   trait: whether swap(t, u) is well-formed, and noexcept.
                template<typename T,
                         typename U,
                         typename = void>
                struct is_swappable_by_re_std
                    : false_type
                {
                    static constexpr bool nothrow = false;
                };

                template<typename T,
                         typename U>
                struct is_swappable_by_re_std<
                    T,
                    U,
                    re_std::void_t<
                        decltype( swap( re_std::declval<T>(),
                                        re_std::declval<U>() ) )
                        > >
                    : true_type
                {
                    static constexpr bool nothrow =
                        noexcept( swap( re_std::declval<T>(),
                                        re_std::declval<U>() ) );
                };

            }  // with_re_std

            using with_re_std::is_swappable_by_re_std;

            // is_swappable_one_way
            //   trait: whether swap(t, u) is well-formed by either, and
            //          noexcept by the one that would be called.
            template<typename T,
                     typename U>
            struct is_swappable_one_way
            {
                static constexpr bool value =
                    ( is_swappable_by_adl<T, U>::value ||
                      is_swappable_by_re_std<T, U>::value );

                static constexpr bool nothrow =
                    is_swappable_by_adl<T, U>::value ?
                    is_swappable_by_adl<T, U>::nothrow :
                    is_swappable_by_re_std<T, U>::nothrow;
            };

        }  // namespace swappable_lookup

    }  // internal

    // is_swappable_with
    //   trait: true_type if swap(declval<T>(), declval<U>()) and the
    //          reverse call are both well-formed; false_type otherwise.
    //
    //   note: T and U are passed as-is (no reference-stripping or
    //         cv-stripping). To test "swappability of objects of type T",
    //         see is_swappable<T>, which forwards add_lvalue_reference<T>::type
    //         on both sides.
    template<typename T,
             typename U>
    struct is_swappable_with
        : integral_constant<
              bool,
              ( internal::swappable_lookup::is_swappable_one_way<T, U>::value &&
                internal::swappable_lookup::is_swappable_one_way<U, T>::value )>
    {};

    // is_swappable_with_v (C++14+)
    #if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        template<typename T,
                 typename U>
        RE_STD_CONSTEXPR bool is_swappable_with_v =
            is_swappable_with<T, U>::value;
    #endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_SWAPPABLE_WITH_HPP

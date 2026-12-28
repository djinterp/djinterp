/*******************************************************************************
* djinterp [re_std]                                              enable_view.hpp
*
* enable_view:
*   Whether a range is a view: true for what derives from view_base, or from
* view_interface of one type, and where a program says so. std's is a variable
* template in ranges::, which starts at C++14; the class template
* re_std::enable_view is there from C++11, and the one asks the other.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::enable_view, part of re_std's
* <ranges>.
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
* path:      /inc/re_std/cpp/ranges/enable_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ENABLE_VIEW_HPP
#define RE_STD_RANGES_ENABLE_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // integral_constant, is_class
#include "./known_views.hpp"               // is_known_view
#include "./std_range_opt_ins.hpp"         // std_says_view
#include "./view_base.hpp"                 // view_base


namespace re_std
{

namespace ranges
{

    template<typename Derived>
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires ((is_class<Derived>::value) &&
                  (is_same<Derived, remove_cv_t<Derived> >::value))
    #endif
    class view_interface;  // in view_interface.hpp

}  // ranges

namespace internal
{

    // is_view_derived
    //   trait: whether a type derives from view_base, or from a view_interface
    // of one type and no other.
    template<typename Type>
    struct is_view_derived
    {
    private:
        // the call that says so; declared, never defined
        template<typename Derived>
        static Derived* of_interface(const ranges::view_interface<Derived>*);

        template<typename Asked,
                 typename = decltype(of_interface(
                     static_cast<const Asked*>(nullptr)))>
        static true_type one(int);

        template<typename>
        static false_type one(...);

    public:
        // value
        //   constant: whether it does.
        static constexpr bool value =
            ( ( (is_base_of<ranges::view_base, Type>::value) &&
                (is_convertible<const volatile Type*,
                                const volatile ranges::view_base*>::value) ) ||
              (decltype(one<Type>(0))::value) );
    };

    // is_view_derived_if
    //   trait: the same, false for what is no class.
    template<typename Type,
             bool     IsClass = is_class<Type>::value>
    struct is_view_derived_if
        : false_type
    {};

    // is_view_derived_if<view_interface<Derived>, true>
    //   trait: false: it derives from none itself.
    template<typename Derived>
    struct is_view_derived_if<ranges::view_interface<Derived>, true>
        : false_type
    {};

    // is_view_derived_if<Type, true>
    //   trait: asks.
    template<typename Type>
    struct is_view_derived_if<Type, true>
        : integral_constant<bool, is_view_derived<Type>::value>
    {};

}  // internal

// enable_view
//   trait: whether a range is a view: where it derives from view_base or from
// view_interface, where it is re_std's span, string_view or optional, and where
// std was told so, from C++20 on. Specialised by a program for a type of its
// own at C++11, and at any level.
template<typename Type>
struct enable_view
    : disjunction<
          internal::is_view_derived_if<typename remove_cv<Type>::type>,
          internal::is_known_view<Type>,
          internal::std_says_view<Type> >
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// enable_view_v
//   constant: the same.
template<typename Type>
RE_STD_CONSTEXPR bool enable_view_v = enable_view<Type>::value;

namespace ranges
{

    // enable_view
    //   constant: the same, as std has it, and as a program specialises it from
    // C++14 on.
    template<typename Type>
    RE_STD_CONSTEXPR bool enable_view = re_std::enable_view<Type>::value;

}  // ranges

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

namespace internal
{

    // is_view_enabled
    //   trait: whether either says so.
    template<typename Type>
    struct is_view_enabled
#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        : integral_constant<bool, ranges::enable_view<Type> >
#else
        : integral_constant<bool, enable_view<Type>::value>
#endif
    {};

}  // internal

}  // re_std

#if RE_STD_STD_HAS_RANGE_OPT_INS

// a view of re_std's is one to std as well
template<typename Type>
    requires ((re_std::internal::is_view_derived_if<
                   std::remove_cv_t<Type> >::value) ||
              (re_std::internal::is_known_view<Type>::value))
constexpr bool std::ranges::enable_view<Type> = true;

#endif  // RE_STD_STD_HAS_RANGE_OPT_INS

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ENABLE_VIEW_HPP

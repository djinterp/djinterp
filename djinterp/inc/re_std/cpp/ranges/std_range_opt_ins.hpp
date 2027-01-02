/*******************************************************************************
* djinterp [re_std]                                        std_range_opt_ins.hpp
*
* What std was told of a range:
*   Whether it is a view, whether its iterators outlive it, and whether its size
* is to be asked: from C++20 on, std's own three variables, so that a
* string_view, a span, and a program's type that std was told of are to re_std
* what they are to std. <iterator> has the three, in every library that is known
* here.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <ranges> instead.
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
* path:      /inc/re_std/cpp/ranges/std_range_opt_ins.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_STD_RANGE_OPT_INS_HPP
#define RE_STD_RANGES_STD_RANGE_OPT_INS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <iterator>  // std::ranges::enable_view and its kin
#endif


// RE_STD_STD_HAS_RANGE_OPT_INS
//   macro: whether <iterator> has declared them.
#ifndef RE_STD_STD_HAS_RANGE_OPT_INS
    #if ( RE_STD_LANG_IS_CPP20_OR_HIGHER &&                                    \
          ( defined(_LIBCPP_VERSION)     ||                                    \
            defined(_MSVC_STL_VERSION) ) )
        #define RE_STD_STD_HAS_RANGE_OPT_INS  1
    #elif ( RE_STD_LANG_IS_CPP20_OR_HIGHER &&                                  \
            defined(_GLIBCXX_RELEASE) )
        #if (_GLIBCXX_RELEASE >= 11)
            #define RE_STD_STD_HAS_RANGE_OPT_INS  1
        #endif
    #endif
    #ifndef RE_STD_STD_HAS_RANGE_OPT_INS
        #define RE_STD_STD_HAS_RANGE_OPT_INS  0
    #endif
#endif

namespace re_std
{

namespace internal
{

    // std_says_view
    //   trait: whether std was told that a range is a view, as its own
    // string_view and span are: not here, nor where std has no such thing.
    template<typename Type,
             bool     IsClass = is_class<Type>::value>
    struct std_says_view
        : false_type
    {};

#if RE_STD_STD_HAS_RANGE_OPT_INS

    // std_says_view<Type, true>
    //   trait: asks.
    template<typename Type>
    struct std_says_view<Type, true>
        : integral_constant<bool, std::ranges::enable_view<Type> >
    {};

#endif  // RE_STD_STD_HAS_RANGE_OPT_INS

    // std_says_borrowed
    //   trait: the same of its iterators being good without it.
    template<typename Type>
    struct std_says_borrowed
#if RE_STD_STD_HAS_RANGE_OPT_INS
        : integral_constant<bool, std::ranges::enable_borrowed_range<Type> >
#else
        : false_type
#endif
    {};

    // std_disables_size
    //   trait: the same of its size not being one to ask.
    template<typename Type>
    struct std_disables_size
#if RE_STD_STD_HAS_RANGE_OPT_INS
        : integral_constant<bool, std::ranges::disable_sized_range<Type> >
#else
        : false_type
#endif
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_STD_RANGE_OPT_INS_HPP

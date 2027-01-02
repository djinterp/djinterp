/*******************************************************************************
* re_std [string]                                            string_internal.hpp
*
* What a member of basic_string takes:
*   the traits by which it tells what converts to a view from what is a
* null-terminated string, alike at every level. Below C++11, where
* is_convertible cannot, they go by the size of what an overload returns.
*
*   THE ALLOCATOR AND THE ROOM are container_memory.hpp's, which every container
* of re_std's has.
*
* HOW TO USE
* ----------
*   A header of re_std's <string> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/string/string_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_STRING_INTERNAL_HPP
#define RE_STD_STRING_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../memory/container_memory.hpp"        // container_memory, _head
#include "../string_view/basic_string_view.hpp"  // basic_string_view
#include "../type_traits/enable_if.hpp"          // enable_if

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../type_traits/is_convertible.hpp"  // is_convertible
#endif


namespace re_std
{

namespace internal
{

    // string_takes_view
    //   trait: whether a member that takes "anything that converts to a view"
    // takes Type: it converts to one, and is not a null-terminated string,
    // which has members of its own.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename Type,
             typename CharT,
             typename Traits>
    struct string_takes_view
    {
        // value
        //   constant: whether it does.
        static const bool value =
            ( (is_convertible<const Type&,
                              basic_string_view<CharT, Traits> >::value) &&
              (!is_convertible<const Type&, const CharT*>::value) );
    };
#else
    template<typename Type,
             typename CharT,
             typename Traits>
    struct string_takes_view
    {
    private:
        // yes, no
        //   types: two sizes to tell apart.
        typedef char yes;
        struct no { char room[2]; };

        // chosen where the argument converts, and where it does not
        static yes view_test(basic_string_view<CharT, Traits>);
        static no  view_test(...);
        static yes text_test(const CharT*);
        static no  text_test(...);

        static const Type& make();

    public:
        // value
        //   constant: whether it does.
        static const bool value =
            ( (sizeof(view_test(make())) == sizeof(yes)) &&
              (sizeof(text_test(make())) != sizeof(yes)) );
    };
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // string_if_view
    //   trait: Result where a member takes Type as a view, and nothing
    // elsewhere.
    template<typename Type,
             typename CharT,
             typename Traits,
             typename Result = int>
    struct string_if_view
        : enable_if<string_takes_view<Type, CharT, Traits>::value, Result>
    {
    };

}  // internal

}  // re_std


#endif  // RE_STD_STRING_INTERNAL_HPP

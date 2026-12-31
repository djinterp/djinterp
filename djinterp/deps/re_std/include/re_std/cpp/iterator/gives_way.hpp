/*******************************************************************************
* re_std [iterator]                                                gives_way.hpp
*
* What makes a function of re_std's give way to std's of the same name:
*   internal::gives_way<Type, More...> is the result of a function that ends in
* a pack, More, which is always empty. That is enough for std's, which has no
* pack, to be the better match wherever a call finds the two.
*
*   A CALL WITHOUT A NAMESPACE OFTEN FINDS BOTH: `using std::begin; begin(x)`,
* as generic code has it, for an x of re_std's; and begin(v) for a std::vector
* of what is re_std's. If one is as good a match as the other, the call is an
* error. With re_std::begin(x) there is nothing to choose, and where std's
* function is not to be seen the call takes re_std's as before.
*
* HOW TO USE
* ----------
*   For a function template that std has too, and that is called without its
* namespace, as begin and the rest of its family are:
*
*     template<typename    C,
*              typename... More>
*     auto
*     begin(
*         C& _c,
*         More...
*     ) -> typename internal::gives_way<decltype(_c.begin()), More...>::type;
*
*   utility/swap.hpp does the same without a pack, which C++98 does not have.
* Nothing in this header is for a program.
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
* path:      /include/re_std/cpp/iterator/gives_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_ITERATOR_GIVES_WAY_HPP
#define RE_STD_ITERATOR_GIVES_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace internal
{

    // gives_way
    //   trait: a function's result, Type, if there is nothing in the pack; and
    // no function if there is, so that none is called with more arguments than
    // it has names for.
    template<typename    Type,
             typename... More>
    struct gives_way
    {};

    // gives_way<Type>
    //   trait: Type.
    template<typename Type>
    struct gives_way<Type>
    {
        // type
        //   type: Type.
        typedef Type type;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_GIVES_WAY_HPP

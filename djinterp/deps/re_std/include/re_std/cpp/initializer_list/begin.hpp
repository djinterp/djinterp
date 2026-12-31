/*******************************************************************************
* re_std [initializer_list]                                            begin.hpp
*
* non-member begin for initializer_list:
*   returns a pointer to the first element of an initializer_list. std
*   qualifies the non-member begin constexpr only from C++14; re_std
*   qualifies it constexpr from C++11, because
*   initializer_list::begin() is itself constexpr in C++11 — a
*   one-tier constexpr back-port. noexcept on every tier.
*
*   It gives way to std's wherever a call finds both; ../iterator/gives_way.hpp
* says how.
*
* HOW TO USE
* ----------
*   Include this header for re_std::begin, part of re_std's <initializer_list>;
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
* path:      /include/re_std/cpp/initializer_list/begin.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_INITIALIZER_LIST_BEGIN_HPP
#define RE_STD_INITIALIZER_LIST_BEGIN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/gives_way.hpp"  // gives_way
#include "initializer_list.hpp"       // initializer_list


namespace re_std
{

    /**
     * @brief Returns a pointer to the first element of an initializer_list.
     *
     * @param[in] _il  the list.
     * @return the pointer _il.begin() gives.
     */
    template<typename    Type,
             typename... More>
    RE_STD_CONSTEXPR
    typename internal::gives_way<const Type*, More...>::type
    begin(
        initializer_list<Type> _il,
        More...
    ) RE_STD_NOEXCEPT
    {
        return _il.begin();
    }

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_INITIALIZER_LIST_BEGIN_HPP

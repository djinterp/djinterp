/*******************************************************************************
* djinterp [re_std]                                              raw_default.hpp
*
* raw_default:
*   What new Type does, in memory that is there. It leaves a number as it is.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <memory> instead.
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
* path:      /inc/re_std/cpp/memory/raw_default.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_RAW_DEFAULT_HPP
#define RE_STD_MEMORY_RAW_DEFAULT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <new>  // placement new
// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#include "./construct_at.hpp"              // construct_at


namespace re_std
{

namespace internal
{

    /**
     * @brief Makes an object, without a value where its type has no
     *        constructor.
     *
     * @param[in] _place  where.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    void
    raw_default(
        Type* _place
    )
    {
#if ( RE_STD_LANG_IS_CPP20_OR_HIGHER &&                                        \
      !( defined(__cpp_constexpr) && (__cpp_constexpr >= 202406L) ) )
        // before C++26 a constant expression cannot make an object without a
        // value
        if (re_std::is_constant_evaluated())
        {
            re_std::construct_at(
                const_cast<typename remove_cv<Type>::type*>(_place));

            return;
        }
#endif
        ::new (
            const_cast<void*>(static_cast<const volatile void*>(_place))) Type;

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_RAW_DEFAULT_HPP

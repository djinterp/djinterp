/*******************************************************************************
* djinterp [re_std]                                                    moved.hpp
*
* moved:
*   What code that is written once for C++98 and for C++11 moves elements
* with. It is re_std::move where there is one.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <utility> instead.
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
* path:      /inc/re_std/cpp/utility/moved.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_UTILITY_MOVED_HPP
#define RE_STD_UTILITY_MOVED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// re_std
#include "../type_traits/remove_reference.hpp"  // remove_reference


namespace re_std
{

namespace internal
{

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    /**
     * @brief Gives a value to be moved from; before C++11, the value itself,
     *        which is copied then.
     *
     * @param[in] _value  the value.
     * @return it.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_INLINE
    typename remove_reference<Type>::type&&
    moved(
        Type&& _value
    ) RE_STD_NOEXCEPT
    {
        return static_cast<typename remove_reference<Type>::type&&>(_value);
    }
#else
    /**
     * @brief Gives a value.
     *
     * @param[in] _value  the value.
     * @return it.
     */
    template<typename Type>
    const Type&
    moved(
        const Type& _value
    )
    {
        return _value;
    }
#endif

}  // internal

}  // re_std


#endif  // RE_STD_UTILITY_MOVED_HPP

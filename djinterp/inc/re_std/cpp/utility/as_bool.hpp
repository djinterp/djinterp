/*******************************************************************************
* djinterp [re_std]                                                  as_bool.hpp
*
* as_bool:
*   What a comparison says, as a bool: by the conversion that is not asked for
* by name, as std's holders have it, and not by a cast, for which a type may
* have another one, or have forbidden it.
*
* HOW TO USE
* ----------
*   Internal to re_std: include the header of the holder that is compared
* instead.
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
* path:      /inc/re_std/cpp/utility/as_bool.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_UTILITY_AS_BOOL_HPP
#define RE_STD_UTILITY_AS_BOOL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

namespace internal
{

    /**
     * @brief Gives what a comparison says.
     *
     * @param[in] _answer  what it says, converted by the call.
     * @return the same.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    as_bool(
        bool _answer
    ) RE_STD_NOEXCEPT
    {
        return _answer;
    }

}  // internal

}  // re_std


#endif  // RE_STD_UTILITY_AS_BOOL_HPP

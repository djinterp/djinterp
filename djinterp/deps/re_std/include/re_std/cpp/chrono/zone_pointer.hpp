/*******************************************************************************
* re_std [chrono]                                               zone_pointer.hpp
*
* A pointer that several threads may set:
*   The database of time zones is read when it is first asked for, and a zone
* when its first time is. Two threads may ask at once. Each then reads, one of
* them sets the pointer, and the other one takes that and drops its own.
*
*   What does so is ../memory/atomic_pointer.hpp's. On a compiler that has
* neither GCC's builtins nor Microsoft's the pointer is a plain one there, and a
* program has to ask for its zones in one thread first.
*
* HOW TO USE
* ----------
*   A header of re_std's <chrono> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/chrono/zone_pointer.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_CHRONO_ZONE_POINTER_HPP
#define RE_STD_CHRONO_ZONE_POINTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../memory/atomic_pointer.hpp"  // pointer_load, pointer_replace


namespace re_std
{

namespace chrono
{

namespace internal
{

    /**
     * @brief Reads a pointer that another thread may be setting.
     *
     * @param[in] _pointer  the pointer.
     * @return What it points to, whole as it was when the pointer was set.
     */
    template<typename Type>
    Type*
    zone_load(
        Type* const& _pointer
    ) RE_STD_NOEXCEPT
    {
        return re_std::internal::pointer_load(_pointer);
    }

    /**
     * @brief Sets a pointer, unless another thread has set it.
     *
     * @param[in,out] _pointer  the pointer.
     * @param[in]     _old      what it points to.
     * @param[in]     _new      what it is to point to.
     * @return false when it points to something else by now, and stays so.
     */
    template<typename Type>
    bool
    zone_replace(
        Type*& _pointer,
        Type*  _old,
        Type*  _new
    ) RE_STD_NOEXCEPT
    {
        return re_std::internal::pointer_replace(_pointer,
                                                 _old,
                                                 _new);
    }

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONE_POINTER_HPP

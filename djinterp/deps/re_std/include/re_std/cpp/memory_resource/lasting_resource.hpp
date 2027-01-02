/*******************************************************************************
* re_std [memory_resource]                                  lasting_resource.hpp
*
* an object that is there as long as the program is:
*   new_delete_resource and null_memory_resource give a pointer to an object
* that everything may use at any time, the destructor of an object with static
* storage too. So it is made where it is first asked for, in room that is there
* from the start, and never destroyed.
*
* HOW TO USE
* ----------
*   Internal: the headers of the two functions include it.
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
* path:      /include/re_std/cpp/memory_resource/lasting_resource.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_LASTING_RESOURCE_HPP
#define RE_STD_MEMORY_RESOURCE_LASTING_RESOURCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <new>  // placement new


namespace re_std
{

namespace internal
{

    // lasting_resource
    //   struct: a Resource, which has no member, made once and never destroyed.
    template<typename Resource>
    struct lasting_resource
    {
        // room
        //   union: the room for it. A class that has virtual functions and
        // nothing else is aligned as a pointer is.
        union room
        {
            // m_pointer, m_bytes
            //   member: never read.
            void* m_pointer;
            char  m_bytes[sizeof(Resource)];
        };

        /**
         * @brief Finds it.
         *
         * @return a pointer to it.
         */
        static
        Resource*
        get() RE_STD_NOEXCEPT
        {
            static room            space;
            static Resource* const only =
                ::new (static_cast<void*>(&space)) Resource();

            return only;
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_LASTING_RESOURCE_HPP

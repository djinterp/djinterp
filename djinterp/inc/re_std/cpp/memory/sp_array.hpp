/*******************************************************************************
* djinterp [re_std]                                                 sp_array.hpp
*
* sp_array:
*   What the forms of make_shared and allocate_shared for arrays have in
* common, make_shared_for_overwrite's among them.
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
* path:      /inc/re_std/cpp/memory/sp_array.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_SP_ARRAY_HPP
#define RE_STD_MEMORY_SP_ARRAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "./addressof.hpp"                 // addressof
#include "./shared_ptr.hpp"                // shared_ptr
#include "./sp_control_block.hpp"          // the blocks that count


namespace re_std
{

namespace internal
{

    // sp_array
    //   struct: how a shared_ptr to an array is made: its objects are the
    // innermost elements, where the array is one of arrays.
    template<typename Type,
             typename Alloc,
             typename Maker>
    struct sp_array
    {
        typedef typename remove_extent<Type>::type              element_type;
        typedef typename remove_all_extents<Type>::type         object_type;
        typedef sp_cb_objects<object_type, Alloc, Maker>        block;
        typedef typename remove_cv<object_type>::type           bare_type;

        // each
        //   constant: how many objects an element is made of.
        static constexpr std::size_t each =
            sizeof(element_type) / sizeof(object_type);

        /**
         * @brief Makes one of so many elements.
         *
         * @param[in] _alloc  the allocator.
         * @param[in] _count  how many.
         * @param[in] _how    how each object is made.
         * @return its first owner.
         */
        template<typename How>
        static
        shared_ptr<Type>
        make(
            const Alloc& _alloc,
            std::size_t  _count,
            const How&   _how
        )
        {
            // more than there can be, where the product is no number any more
            const std::size_t objects =
                (_count > (static_cast<std::size_t>(-1) / each))
                ? static_cast<std::size_t>(-1)
                : (_count * each);

            sp_control_block_base* control = nullptr;
            bare_type* const       first   =
                block::make_all(control, _alloc, objects, _how);

            return sp_access::made<Type>(
                reinterpret_cast<element_type*>(
                    const_cast<object_type*>(first)),
                control);
        }

        /**
         * @brief Says how the objects are like those of an element.
         *
         * @param[in] _value  the element.
         * @return how.
         */
        static
        sp_each_like<object_type>
        like(
            const element_type& _value
        )
        {
            const sp_each_like<object_type> out = {
                reinterpret_cast<const object_type*>(re_std::addressof(_value)),
                each };

            return out;
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SP_ARRAY_HPP

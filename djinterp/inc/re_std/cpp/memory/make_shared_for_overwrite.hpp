/*******************************************************************************
* djinterp [re_std]                                make_shared_for_overwrite.hpp
*
* default-init variant of make_shared:
*   make_shared_for_overwrite<T>()      non-array, default-init
*   make_shared_for_overwrite<T[]>(_n)  unbounded array, default-init
*
* default-init means `::new (p) T;` (no parens). For trivial types
* this leaves storage in an indeterminate state — the caller is
* expected to overwrite every byte before reading. For class types
* with a user-provided default ctor, default-init runs that ctor
* (same as value-init).
*
* this is the make_shared analogue of make_unique_for_overwrite.
* added in std C++20; re_std back-ports unconditionally to C++11+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::cb_t, part of re_std's <memory>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/memory/make_shared_for_overwrite.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_MAKE_SHARED_FOR_OVERWRITE_HPP
#define RE_STD_MEMORY_MAKE_SHARED_FOR_OVERWRITE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // size_t
    #include <new>      // placement new

    #include "./shared_ptr.hpp"                         // shared_ptr, cb_t
    #include "./sp_control_block.hpp"                   // sp_cb_inplace,
                                                        // sp_for_overwrite_t,
                                                        // sp_cb_inplace_array
    #include "./make_shared.hpp"                        // for array_extent
    #include "../type_traits/enable_if.hpp"             // enable_if
    #include "../type_traits/is_array.hpp"              // is_array
    #include "../type_traits/is_bounded_array.hpp"      // is_bounded_array
    #include "../type_traits/is_unbounded_array.hpp"    // is_unbounded_array
    #include "../type_traits/remove_extent.hpp"         // remove_extent


namespace re_std
{

/**
 * @brief Makes a shared_ptr<T> owning a default-initialized T: a scalar is left
 *        uninitialized.
 *
 * @return the shared_ptr.
 */
template<typename T>
typename enable_if
<
    !is_array<T>::value,
    shared_ptr<T>
>::type
make_shared_for_overwrite()
{
    typedef internal::sp_cb_inplace<T> cb_t;
    cb_t* cb = new cb_t(internal::sp_for_overwrite_t());

    return shared_ptr<T>::_sp_internal_from_cb(cb->get(),
                                               cb);
}

/**
 * @brief Makes a shared_ptr<T[]> owning _n default-initialized elements.
 *
 * @param[in] _n  how many elements.
 * @return the shared_ptr.
 */
template<typename T>
typename enable_if
<
    is_unbounded_array<T>::value,
    shared_ptr<T>
>::type
make_shared_for_overwrite(
    std::size_t _n
)
{
    typedef typename remove_extent<T>::type             element_type;
    typedef internal::sp_cb_inplace_array<element_type> cb_t;

    const std::size_t bytes = cb_t::total_bytes(_n);
    void* const       mem   = ::operator new(bytes);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (mem) cb_t(_n);
            arr = cb->data();
            for (; i < _n; ++i)
            {
                // default-init: no parens.
                ::new (static_cast<void*>(arr + i)) element_type;
            }
        }
        catch (...)
        {
            while (i > 0)
            {
                --i;
                arr[i].~element_type();
            }
            if (cb)
            {
                cb->~cb_t();
            }

            ::operator delete(mem);
            throw;
        }
    #else
        cb = ::new (mem) cb_t(_n);
        arr = cb->data();
        for (; i < _n; ++i)
        {
            ::new (static_cast<void*>(arr + i)) element_type;
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(arr,
                                               cb);
}

/**
 * @brief Makes a shared_ptr<T[N]> owning N default-initialized elements.
 *
 * @return the shared_ptr.
 */
template<typename T>
typename enable_if
<
    is_bounded_array<T>::value,
    shared_ptr<T>
>::type
make_shared_for_overwrite()
{
    typedef typename remove_extent<T>::type             element_type;
    typedef internal::sp_cb_inplace_array<element_type> cb_t;

    const std::size_t n     = internal::array_extent<T>::value;
    const std::size_t bytes = cb_t::total_bytes(n);
    void* const       mem   = ::operator new(bytes);

    cb_t*         cb  = 0;
    element_type* arr = 0;
    std::size_t   i   = 0;

    #if RE_STD_HAS_EXCEPTIONS
        try
        {
            cb = ::new (mem) cb_t(n);
            arr = cb->data();
            for (; i < n; ++i)
            {
                // default-init
                ::new (static_cast<void*>(arr + i)) element_type;
            }
        }
        catch (...)
        {
            while (i > 0)
            {
                --i;
                arr[i].~element_type();
            }
            if (cb)
            {
                cb->~cb_t();
            }

            ::operator delete(mem);
            throw;
        }
    #else
        cb = ::new (mem) cb_t(n);
        arr = cb->data();
        for (; i < n; ++i)
        {
            ::new (static_cast<void*>(arr + i)) element_type;
        }
    #endif

    return shared_ptr<T>::_sp_internal_from_cb(arr,
                                               cb);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_MAKE_SHARED_FOR_OVERWRITE_HPP

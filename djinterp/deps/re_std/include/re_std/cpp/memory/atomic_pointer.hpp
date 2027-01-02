/*******************************************************************************
* re_std [memory]                                             atomic_pointer.hpp
*
* a pointer that several threads may set:
*   The database of time zones is read when it is first asked for, a zone when
* its first time is, and pmr's default resource may be set at any time. re_std
* has no <atomic>, and these few operations are what it needs of one.
*
*   ON A COMPILER WITH NEITHER GCC'S BUILTINS NOR MICROSOFT'S the pointer is a
* plain one, and a program has to set it, or ask for its zones, in one thread
* first.
*
* HOW TO USE
* ----------
*   Internal: <chrono> and <memory_resource> include it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The compiler that config.hpp finds
* chooses what the operations are made of.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/memory/atomic_pointer.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_ATOMIC_POINTER_HPP
#define RE_STD_MEMORY_ATOMIC_POINTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( defined(_MSC_VER) && !defined(__clang__) )
    // _InterlockedCompareExchangePointer, _InterlockedExchangePointer
    //   function: the compiler's own; intrin.h, which declares them, brings
    // thousands more.
    extern "C"
    void*
    __cdecl
    _InterlockedCompareExchangePointer(
        void* volatile*,
        void*,
        void*
    );

    extern "C"
    void*
    __cdecl
    _InterlockedExchangePointer(
        void* volatile*,
        void*
    );

    #pragma intrinsic(_InterlockedCompareExchangePointer)
    #pragma intrinsic(_InterlockedExchangePointer)
#endif

namespace re_std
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
    pointer_load(
        Type* const& _pointer
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(__GNUC__) || defined(__clang__) )
            return __atomic_load_n(&_pointer,
                                   __ATOMIC_ACQUIRE);
        #elif defined(_MSC_VER)
            Type** const pointer = const_cast<Type**>(&_pointer);

            return static_cast<Type*>(::_InterlockedCompareExchangePointer(
                reinterpret_cast<void* volatile*>(pointer),
                0,
                0));
        #else
            return _pointer;
        #endif
    }

    /**
     * @brief Sets a pointer, whatever it points to.
     *
     * @param[in,out] _pointer  the pointer.
     * @param[in]     _new      what it is to point to.
     * @return What it pointed to.
     */
    template<typename Type>
    Type*
    pointer_exchange(
        Type*& _pointer,
        Type*  _new
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(__GNUC__) || defined(__clang__) )
            return __atomic_exchange_n(&_pointer,
                                       _new,
                                       __ATOMIC_ACQ_REL);
        #elif defined(_MSC_VER)
            return static_cast<Type*>(::_InterlockedExchangePointer(
                reinterpret_cast<void* volatile*>(&_pointer),
                _new));
        #else
            Type* const old = _pointer;

            _pointer = _new;

            return old;
        #endif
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
    pointer_replace(
        Type*& _pointer,
        Type*  _old,
        Type*  _new
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(__GNUC__) || defined(__clang__) )
            return __atomic_compare_exchange_n(&_pointer,
                                               &_old,
                                               _new,
                                               false,
                                               __ATOMIC_ACQ_REL,
                                               __ATOMIC_ACQUIRE);
        #elif defined(_MSC_VER)
            return ::_InterlockedCompareExchangePointer(
                       reinterpret_cast<void* volatile*>(&_pointer),
                       _new,
                       _old) == _old;
        #else
            if (_pointer != _old)
            {
                return false;
            }

            _pointer = _new;

            return true;
        #endif
    }

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_ATOMIC_POINTER_HPP

/*******************************************************************************
* djinterp [re_std]                                        shared_ptr_atomic.hpp
*
* atomic_load, atomic_store and their kin, for shared_ptr:
*   What several threads do with one shared_ptr that all of them have. Threads
* that have each a shared_ptr of their own need none of it. Each function
* takes a lock, one of sixteen, by where the shared_ptr is; what it owned
* before ends after that is let go.
*
*   std has them from C++11, deprecates them in C++20 in favour of
* atomic<shared_ptr<T>>, and has them no more in C++26. re_std has them at every
* level, and not that class yet, nor the forms that take a memory_order: both
* await <atomic>.
*
* HOW TO USE
* ----------
*   shared_ptr<config> now = atomic_load(&current);
* atomic_store(&current, make_shared<config>(...)).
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
* path:      /inc/re_std/cpp/memory/shared_ptr_atomic.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_SHARED_PTR_ATOMIC_HPP
#define RE_STD_MEMORY_SHARED_PTR_ATOMIC_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../memory_resource/resource_lock.hpp"  // resource_lock
#include "../utility/move.hpp"                   // move
#include "./shared_ptr.hpp"                      // shared_ptr


namespace re_std
{

namespace internal
{

    /**
     * @brief Gives the lock for a shared_ptr, one of a few that all of them
     *        share.
     *
     * @param[in] _place  where the shared_ptr is.
     * @return it.
     */
    inline
    resource_lock&
    shared_ptr_lock(
        const void* _place
    )
    {
        static resource_lock locks[16];

        // what lies side by side has another lock
        const std::size_t place = reinterpret_cast<std::size_t>(_place);

        return locks[(place / sizeof(shared_ptr<void>)) % 16u];
    }

}  // internal

/**
 * @brief Says whether the functions below do without a lock: they do not.
 *
 * @return false.
 */
template<typename Type>
bool
atomic_is_lock_free(
    const shared_ptr<Type>*
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Shares what one owns that several threads have.
 *
 * @param[in] _place  the shared_ptr that several threads have.
 * @return one that owns the same.
 */
template<typename Type>
shared_ptr<Type>
atomic_load(
    const shared_ptr<Type>* _place
) RE_STD_NOEXCEPT
{
    const internal::resource_locked lock(internal::shared_ptr_lock(_place));

    return *_place;
}

/**
 * @brief Has it own something else.
 *
 * @param[in,out] _place  the shared_ptr that several threads have.
 * @param[in]     _new    what it is to own.
 */
template<typename Type>
void
atomic_store(
    shared_ptr<Type>* _place,
    shared_ptr<Type>  _new
) RE_STD_NOEXCEPT
{
    {
        const internal::resource_locked lock(
            internal::shared_ptr_lock(_place));

        _place->swap(_new);
    }

    // what it owned ends here, if it does, and not under the lock
    return;
}

/**
 * @brief Has it own something else, and gives what it owned.
 *
 * @param[in,out] _place  the shared_ptr that several threads have.
 * @param[in]     _new    what it is to own.
 * @return what it owned.
 */
template<typename Type>
shared_ptr<Type>
atomic_exchange(
    shared_ptr<Type>* _place,
    shared_ptr<Type>  _new
) RE_STD_NOEXCEPT
{
    {
        const internal::resource_locked lock(
            internal::shared_ptr_lock(_place));

        _place->swap(_new);
    }

    return _new;
}

/**
 * @brief Has it own something else, if it owns what is expected, and points
 *        there.
 *
 * @param[in,out] _place     the shared_ptr that several threads have.
 * @param[in,out] _expected  what it is thought to own; what it does own, where
 *                           that is not so.
 * @param[in]     _new       what it is to own.
 * @return true if it did.
 */
template<typename Type>
bool
atomic_compare_exchange_strong(
    shared_ptr<Type>* _place,
    shared_ptr<Type>* _expected,
    shared_ptr<Type>  _new
) RE_STD_NOEXCEPT
{
    shared_ptr<Type> found;
    {
        const internal::resource_locked lock(
            internal::shared_ptr_lock(_place));

        if ( (_place->get() == _expected->get()) &&
             (_place->owner_equal(*_expected)) )
        {
            _place->swap(_new);

            return true;
        }
        found = *_place;
    }
    _expected->swap(found);

    return false;
}

/**
 * @brief The same: it does not fail without a reason, as std allows it to.
 *
 * @param[in,out] _place     the shared_ptr that several threads have.
 * @param[in,out] _expected  what it is thought to own; what it does own, where
 *                           that is not so.
 * @param[in]     _new       what it is to own.
 * @return true if it did.
 */
template<typename Type>
bool
atomic_compare_exchange_weak(
    shared_ptr<Type>* _place,
    shared_ptr<Type>* _expected,
    shared_ptr<Type>  _new
) RE_STD_NOEXCEPT
{
    return re_std::atomic_compare_exchange_strong(
        _place,
        _expected,
        re_std::move(_new));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SHARED_PTR_ATOMIC_HPP

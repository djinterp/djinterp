/*******************************************************************************
* re_std [memory_resource]                                     resource_lock.hpp
*
* a lock:
*   What synchronized_pool_resource lets one thread in with at a time. re_std
* has no <mutex>, and this is the system's own: a slim lock on Windows, a mutex
* of POSIX elsewhere. On a system that has neither, a thread that waits turns
* round until it may go on, and on a compiler that cannot do that either there
* is no lock, and no thread but one.
*
* HOW TO USE
* ----------
*   Internal: ./synchronized_pool_resource.hpp includes it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_RESOURCE_LOCK_KIND says what the lock is, if it is defined before
* this header is included: 1 a slim lock of Windows, 2 a mutex of POSIX, 3 a
* flag that a thread turns round before, 0 none, for a program that has one
* thread. Where it is not defined the system chooses.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/memory_resource/resource_lock.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_MEMORY_RESOURCE_LOCK_HPP
#define RE_STD_MEMORY_RESOURCE_LOCK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


// RE_STD_RESOURCE_LOCK_KIND
//   constant: what the lock is: 1 of Windows, 2 of POSIX, 3 a flag of its own,
// 0 none.
#ifndef RE_STD_RESOURCE_LOCK_KIND
    #if defined(_WIN32)
        #define RE_STD_RESOURCE_LOCK_KIND 1
    #elif ( defined(__unix__)  || defined(__unix) || defined(__APPLE__) ||     \
            defined(__HAIKU__) || defined(__QNX__) )
        #define RE_STD_RESOURCE_LOCK_KIND 2
    #elif ( defined(__GNUC__) || defined(__clang__) )
        #define RE_STD_RESOURCE_LOCK_KIND 3
    #else
        #define RE_STD_RESOURCE_LOCK_KIND 0
    #endif
#endif  // RE_STD_RESOURCE_LOCK_KIND

#if (RE_STD_RESOURCE_LOCK_KIND == 1)
    // AcquireSRWLockExclusive, ReleaseSRWLockExclusive
    //   function: the system's, as windows.h declares them. That header is not
    // included for them: it brings a thousand macros into every program.
    struct _RTL_SRWLOCK;

    extern "C"
    {
        __declspec(dllimport) void __stdcall
        AcquireSRWLockExclusive(struct _RTL_SRWLOCK*);
        __declspec(dllimport) void __stdcall
        ReleaseSRWLockExclusive(struct _RTL_SRWLOCK*);
    }
#elif (RE_STD_RESOURCE_LOCK_KIND == 2)
    // std
    #include <pthread.h>  // pthread_mutex_lock, pthread_mutex_unlock
#endif

namespace re_std
{

namespace internal
{

    // resource_lock
    //   class: the lock, which one thread has at a time.
    class resource_lock
    {
    public:
        /**
         * @brief Makes a lock that no thread has.
         */
        resource_lock() RE_STD_NOEXCEPT
        #if (RE_STD_RESOURCE_LOCK_KIND != 2)
            : m_state(0)
        #endif
        {
            #if (RE_STD_RESOURCE_LOCK_KIND == 2)
                ::pthread_mutex_init(&m_state,
                                     0);
            #endif
        }

        /**
         * @brief Destroys a lock that no thread has.
         */
        ~resource_lock()
        {
            #if (RE_STD_RESOURCE_LOCK_KIND == 2)
                ::pthread_mutex_destroy(&m_state);
            #endif
        }

        /**
         * @brief Waits until no other thread has it, and takes it.
         */
        void
        take() RE_STD_NOEXCEPT
        {
            #if (RE_STD_RESOURCE_LOCK_KIND == 1)
                ::AcquireSRWLockExclusive(
                    reinterpret_cast<struct _RTL_SRWLOCK*>(&m_state));
            #elif (RE_STD_RESOURCE_LOCK_KIND == 2)
                ::pthread_mutex_lock(&m_state);
            #elif (RE_STD_RESOURCE_LOCK_KIND == 3)
                while (__atomic_exchange_n(&m_state,
                                           1,
                                           __ATOMIC_ACQUIRE) != 0)
                {
                    // another thread has it
                }
            #endif

            return;
        }

        /**
         * @brief Lets it go.
         */
        void
        give() RE_STD_NOEXCEPT
        {
            #if (RE_STD_RESOURCE_LOCK_KIND == 1)
                ::ReleaseSRWLockExclusive(
                    reinterpret_cast<struct _RTL_SRWLOCK*>(&m_state));
            #elif (RE_STD_RESOURCE_LOCK_KIND == 2)
                ::pthread_mutex_unlock(&m_state);
            #elif (RE_STD_RESOURCE_LOCK_KIND == 3)
                __atomic_store_n(&m_state,
                                 0,
                                 __ATOMIC_RELEASE);
            #endif

            return;
        }

    private:
        // a lock is where it is
        RE_STD_DELETED_FN(resource_lock(const resource_lock&))
        RE_STD_DELETED_FN(resource_lock& operator=(const resource_lock&))

        // m_state
        //   member: which thread has it, as the system notes that.
        #if (RE_STD_RESOURCE_LOCK_KIND == 1)
            void* m_state;
        #elif (RE_STD_RESOURCE_LOCK_KIND == 2)
            pthread_mutex_t m_state;
        #else
            int m_state;
        #endif
    };

    // resource_locked
    //   class: has a lock as long as it is there.
    class resource_locked
    {
    public:
        /**
         * @brief Takes the lock.
         *
         * @param[in,out] _lock  the lock.
         */
        explicit
        resource_locked(
            resource_lock& _lock
        ) RE_STD_NOEXCEPT
            : m_lock(_lock)
        {
            m_lock.take();
        }

        /**
         * @brief Lets it go.
         */
        ~resource_locked()
        {
            m_lock.give();
        }

    private:
        // there is one that lets it go
        RE_STD_DELETED_FN(resource_locked(const resource_locked&))
        RE_STD_DELETED_FN(resource_locked& operator=(const resource_locked&))

        // m_lock
        //   member: the lock.
        resource_lock& m_lock;
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_RESOURCE_LOCK_HPP

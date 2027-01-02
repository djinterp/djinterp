/*******************************************************************************
* djinterp [sync]                                                    condvar.hpp
*
* Portable condition variable, call-once, and concurrency query utilities for
* the thread-safe module:
*
*   DPortableCondvar      a policy-aware condition variable wrapper
*   DPortableOnce         a call_once wrapper over std::call_once
*   hardware_concurrency  a portable query for the CPU cores available
*   d_thread_yield        a portable thread yield hint
*
*   The header is empty below C++11. From C++20 DPortableCondvar also waits
* on a std::stop_token, for std::jthread, where the C++ library has one:
* LLVM's has had it, unasked, since its 20.
*
* HOW TO USE
* ----------
*   Include it, or threadsafe.hpp. DPortableCondvar waits on a lock, with or
* without a predicate; DPortableOnce runs a function once; and
* hardware_concurrency reports the cores available.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/sync/condvar.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THREAD YIELD
    ------------
2.  HARDWARE CONCURRENCY
    --------------------
3.  PORTABLE ONCE
    -------------
4.  PORTABLE CONDITION VARIABLE
    ---------------------------
    1.  Notification
    2.  Waiting
    3.  Timed waiting
    4.  Stopping
    5.  Direct access
*/

#ifndef DJINTERP_SYNC_CONDVAR_HPP
#define DJINTERP_SYNC_CONDVAR_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../djinterp.hpp"    // framework root
#include "./lock_policy.hpp"  // DNoOpMutex
#include "./sync_common.hpp"  // D_NONMOVABLE
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <chrono>              // std::chrono
    #include <condition_variable>  // std::condition_variable_any
    #include <mutex>               // std::mutex, std::once_flag, std::call_once
    #include <thread>              // std::this_thread, std::thread
    #include <utility>             // std::forward
#endif

#if D_ENV_CPP_FEATURE_STL_JTHREAD
    // std
    #include <stop_token>  // std::stop_token
#endif

// the platform's headers, for the pre-C++11 paths
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #ifndef WIN32_LEAN_AND_MEAN
        // WIN32_LEAN_AND_MEAN
        //   macro: keeps <windows.h> to its core, where the build has not
        // said otherwise.
        #define WIN32_LEAN_AND_MEAN
    #endif  // WIN32_LEAN_AND_MEAN
    // windows
    #include <windows.h>  // SwitchToThread, GetSystemInfo
#elif defined(_POSIX_VERSION)  ||                                             \
      defined(__unix__)        ||                                             \
      defined(__APPLE__)
    // posix
    #include <unistd.h>  // sysconf
    #include <sched.h>   // sched_yield
#endif

NS_DJINTERP


//==============================================================================
// 1.  THREAD YIELD
//==============================================================================

/**
 * @brief Gives up the rest of the calling thread's time slice: a hint, for spin
 *        loops and backoff when spinning is no longer productive.
 */
inline
void
d_thread_yield()
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    std::this_thread::yield();
#elif D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    SwitchToThread();
#elif defined(_POSIX_VERSION)
    sched_yield();
#else
    // no-op
#endif

    return;
}


//==============================================================================
// 2.  HARDWARE CONCURRENCY
//==============================================================================

/**
 * @brief The number of hardware threads available.
 *
 * @return the count, or 0 when it cannot be determined (the standard allows
 *         this).
 */
inline
unsigned
hardware_concurrency()
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::thread::hardware_concurrency();
#elif D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    SYSTEM_INFO si;  // filled by GetSystemInfo

    GetSystemInfo(&si);

    return static_cast<unsigned>(si.dwNumberOfProcessors);
#elif defined(_SC_NPROCESSORS_ONLN)
    long n = sysconf(_SC_NPROCESSORS_ONLN);

    return (n > 0) ? static_cast<unsigned>(n) : 0;
#else
    return 0;
#endif
}


//==============================================================================
// 3.  PORTABLE ONCE
//==============================================================================

// a wrapper around std::call_once / std::once_flag for
// thread-safe one-shot initialization.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DPortableOnce
//   class: ensures a callable is executed exactly once,
// even under concurrent invocation from multiple threads.
class DPortableOnce
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DPortableOnce)

    DPortableOnce() = default;

    /**
     * @brief Calls a function exactly once, however many threads call this
     *        concurrently.
     *
     * @tparam Fn    the function's type.
     * @tparam Args  the argument types.
     * @param[in,out] _fn    the function; forwarded.
     * @param[in]     _args  its arguments; forwarded.
     */
    template<typename Fn,
             typename... Args>
    void call(
        Fn&&      _fn,
        Args&&... _args
    )
    {
        std::call_once(
            m_flag,
            std::forward<Fn>(_fn),
            std::forward<Args>(_args)...);

        return;
    }

private:
    std::once_flag m_flag;
};

#endif  // C++11


//==============================================================================
// 4.  PORTABLE CONDITION VARIABLE
//==============================================================================

// a policy-aware condition variable. When the policy uses
// std::mutex or compatible, this wraps
// std::condition_variable. For shared_mutex policies
// or non-standard mutexes, it uses
// std::condition_variable_any.
//
// On DNullLockPolicy, the condvar is a no-op (no threads
// to notify).

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    // condvar_selector
    //   trait: the condition variable for a policy's mutex type:
    // std::condition_variable_any, which is safe for any mutex.
    template<typename MutexType,
             typename = void>
    struct condvar_selector
    {
        using type = std::condition_variable_any;
    };

    // condvar_selector
    //   trait (specialization): std::mutex gets the more efficient
    // std::condition_variable.
    template<>
    struct condvar_selector<std::mutex>
    {
        using type = std::condition_variable;
    };

    // DNoOpCondvar
    //   struct: the condition variable of a policy with no mutex: with one
    // thread there is no one to notify and nothing to wait for.
    struct DNoOpCondvar
    {
        /**
         * @brief Does nothing: there is no other thread to wake.
         */
        void notify_one() noexcept
        {
            return;
        }

        /**
         * @brief Does nothing: there is no other thread to wake.
         */
        void notify_all() noexcept
        {
            return;
        }

        /**
         * @brief Returns at once: no other thread could signal.
         *
         * @tparam Lock  the lock's type.
         * @param[in] _lock  the lock; unused.
         */
        template<typename Lock>
        void wait(
            Lock& _lock
        )
        {
            (void)_lock;

            return;
        }

        /**
         * @brief Returns at once: no other thread could make the predicate
         *        true.
         *
         * @warning A predicate that is false here would never become true, so
         *          waiting on it is a programming error.
         *
         * @tparam Lock       the lock's type.
         * @tparam Predicate  the predicate's type.
         * @param[in] _lock       the lock; unused.
         * @param[in] _predicate  the predicate; not asked.
         */
        template<typename Lock,
                 typename Predicate>
        void wait(
            Lock&     _lock,
            Predicate _predicate
        )
        {
            (void)_lock;
            (void)_predicate;

            return;
        }

        /**
         * @brief Returns at once, as though signalled.
         *
         * @tparam Lock    the lock's type.
         * @tparam Rep     the duration's representation.
         * @tparam Period  the duration's period.
         * @param[in] _lock      the lock; unused.
         * @param[in] _duration  the time to wait; unused.
         * @return std::cv_status::no_timeout.
         */
        template<typename Lock,
                 typename Rep,
                 typename Period>
        std::cv_status wait_for(
            Lock&                                     _lock,
            const std::chrono::duration<Rep, Period>& _duration
        )
        {
            (void)_lock;
            (void)_duration;

            return std::cv_status::no_timeout;
        }

        /**
         * @brief Returns the predicate's answer at once.
         *
         * @tparam Lock       the lock's type.
         * @tparam Rep        the duration's representation.
         * @tparam Period     the duration's period.
         * @tparam Predicate  the predicate's type.
         * @param[in] _lock       the lock; unused.
         * @param[in] _duration   the time to wait; unused.
         * @param[in] _predicate  the predicate; asked once.
         * @return what the predicate says.
         */
        template<typename Lock,
                 typename Rep,
                 typename Period,
                 typename Predicate>
        bool wait_for(
            Lock&                                     _lock,
            const std::chrono::duration<Rep, Period>& _duration,
            Predicate                                 _predicate
        )
        {
            (void)_lock;
            (void)_duration;

            return _predicate();
        }
    };

    // condvar_selector
    //   trait (specialization): DNoOpMutex gets the no-op condition
    // variable.
    template<>
    struct condvar_selector<DNoOpMutex>
    {
        using type = DNoOpCondvar;
    };

NS_END  // internal

// DPortableCondvar
//   class: policy-aware condition variable. Selects the
// most efficient condvar implementation for the policy's
// mutex type.
template<typename Policy>
class DPortableCondvar
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DPortableCondvar)

    using condvar_type =
        typename internal::condvar_selector<
            typename Policy::mutex_type>::type;

    DPortableCondvar() = default;

    // 4.1    Notification
    //--------------------------------------------------------------------------
    /**
     * @brief Wakes one thread waiting on the condition variable, if any is; it
     *        cannot fail.
     */
    void notify_one() noexcept
    {
        m_cv.notify_one();

        return;
    }

    /**
     * @brief Wakes every thread waiting on the condition variable; it cannot
     *        fail.
     */
    void notify_all() noexcept
    {
        m_cv.notify_all();

        return;
    }

    // 4.2    Waiting
    //--------------------------------------------------------------------------
    /**
     * @brief Waits on the condition variable, giving the lock up meanwhile.
     *
     * @note A wait may end without a signal: test the condition again, in a
     *       loop.
     *
     * @tparam Lock  the lock's type.
     * @param[in,out] _lock  the lock; held on entry and on return.
     */
    template<typename Lock>
    void wait(
        Lock& _lock
    )
    {
        m_cv.wait(_lock);

        return;
    }

    /**
     * @brief Waits until a predicate holds, giving the lock up meanwhile.
     *
     * @tparam Lock       the lock's type.
     * @tparam Predicate  the predicate's type.
     * @param[in,out] _lock       the lock; held on entry and on return.
     * @param[in]     _predicate  the predicate; asked with the lock held.
     */
    template<typename Lock,
             typename Predicate>
    void wait(
        Lock&     _lock,
        Predicate _predicate
    )
    {
        m_cv.wait(_lock,
                  _predicate);

        return;
    }

    // 4.3    Timed waiting
    //--------------------------------------------------------------------------
    /**
     * @brief Waits on the condition variable for a duration at most.
     *
     * @tparam Lock    the lock's type.
     * @tparam Rep     the duration's representation.
     * @tparam Period  the duration's period.
     * @param[in,out] _lock      the lock; held on entry and on return.
     * @param[in]     _duration  the longest wait.
     * @return std::cv_status::timeout when the duration passed first.
     */
    template<typename Lock,
             typename Rep,
             typename Period>
    std::cv_status wait_for(
        Lock&                                     _lock,
        const std::chrono::duration<Rep, Period>& _duration
    )
    {
        return m_cv.wait_for(_lock,
                             _duration);
    }

    /**
     * @brief Waits until a predicate holds, for a duration at most.
     *
     * @tparam Lock       the lock's type.
     * @tparam Rep        the duration's representation.
     * @tparam Period     the duration's period.
     * @tparam Predicate  the predicate's type.
     * @param[in,out] _lock       the lock; held on entry and on return.
     * @param[in]     _duration   the longest wait.
     * @param[in]     _predicate  the predicate; asked with the lock held.
     * @return what the predicate says at the end.
     */
    template<typename Lock,
             typename Rep,
             typename Period,
             typename Predicate>
    bool wait_for(
        Lock&                                     _lock,
        const std::chrono::duration<Rep, Period>& _duration,
        Predicate                                 _predicate
    )
    {
        return m_cv.wait_for(
            _lock,
            _duration,
            _predicate);
    }

    /**
     * @brief Waits on the condition variable until a time at most.
     *
     * @tparam Lock      the lock's type.
     * @tparam Clock     the time point's clock.
     * @tparam Duration  the time point's duration.
     * @param[in,out] _lock      the lock; held on entry and on return.
     * @param[in]     _abs_time  the time to give up at.
     * @return std::cv_status::timeout when the time passed first.
     */
    template<typename Lock,
             typename Clock,
             typename Duration>
    std::cv_status wait_until(
        Lock&                                           _lock,
        const std::chrono::time_point<Clock, Duration>& _abs_time
    )
    {
        return m_cv.wait_until(_lock,
                               _abs_time);
    }

// 4.4    Stopping
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_STL_JTHREAD

    /**
     * @brief Waits until a predicate holds or a stop is requested.
     *
     * @tparam Lock       the lock's type.
     * @tparam Predicate  the predicate's type.
     * @param[in,out] _lock       the lock; held on entry and on return.
     * @param[in]     _stoken     the stop token to watch.
     * @param[in]     _predicate  the predicate; asked with the lock held.
     * @return what the predicate says at the end.
     */
    template<typename Lock,
             typename Predicate>
    bool wait(
        Lock&           _lock,
        std::stop_token _stoken,
        Predicate       _predicate
    )
    {
        m_cv.wait(_lock,
                  _stoken,
                  _predicate);

        return _predicate();
    }

#endif  // D_ENV_CPP_FEATURE_STL_JTHREAD

    // 4.5    Direct access
    //--------------------------------------------------------------------------
    /**
     * @brief The condition variable underneath.
     *
     * @return it, by reference.
     */
    condvar_type& native() noexcept
    {
        return m_cv;
    }

    /**
     * @brief The condition variable underneath, read-only.
     *
     * @return it, by reference.
     */
    const condvar_type& native() const noexcept
    {
        return m_cv;
    }

private:
    condvar_type m_cv;
};

#endif  // C++11

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_SYNC_CONDVAR_HPP

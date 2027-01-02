/*******************************************************************************
* djinterp [sync]                                                sync_common.hpp
*
* Shared foundations for the thread-safe sync module.
*   Container-agnostic utilities that several sync submodules were each
* hand-rolling: ownership base classes, an adaptive spin backoff, and a
* scope-exit guard. Extracting them here removes the duplication and gives
* the whole module one spelling of each idiom:
*
*   DNoncopyable       a base that deletes copy and keeps move
*   DNonmovable        a base that deletes copy AND move (pinned in place)
*   D_NONCOPYABLE(T)   the in-class macro form of DNoncopyable
*   D_NONMOVABLE(T)    the in-class macro form of DNonmovable
*   cpu_relax()        a single CPU pause hint for spin loops
*   DBackoff           an adaptive exponential spin, escalating to a yield
*   DScopeGuard<Fn>    runs a callable on scope exit unless dismissed
*   make_scope_guard   deduces DScopeGuard<Fn> from a callable (pre-C++17)
*
*   The synchronization-guarantee enum lives twice - as DThreadSafetyLevel in
* lock_policy.hpp (C++) and as dj_thread_safety_levels in
* threadsafe_common.h (C). Unifying those onto one definition is a separate
* change that touches both of those files, so it is deliberately NOT
* redefined here: a third copy would only make the drift worse.
*   The header is empty below C++11, since it needs deleted members and
* <thread>.
*
* HOW TO USE
* ----------
*   Include it, or threadsafe.hpp. Derive from DNoncopyable or DNonmovable, spin
* with DBackoff, and run cleanup at a scope's end with DScopeGuard.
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
* path:      /inc/djinterp/cpp/sync/sync_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OWNERSHIP BASES
    ---------------
2.  SPIN BACKOFF
    ------------
3.  SCOPE GUARD
    -----------
*/

#ifndef DJINTERP_SYNC_COMMON_HPP
#define DJINTERP_SYNC_COMMON_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <thread>   // std::this_thread
#include <utility>  // std::move
#if defined(_MSC_VER)
    // msvc
    #include <intrin.h>  // _mm_pause
#endif
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  OWNERSHIP BASES
//==============================================================================

// two tiny bases that state, once, what a type's copy/move story is - so the
// sync types stop hand-writing four deleted/defaulted members apiece. Both
// have protected special members, so they are usable only as a base.

// DNoncopyable
//   base: deletes the copy operations while leaving move intact. A type
// that owns a unique resource but may still be relocated (moved into a
// container, returned from a factory) inherits this privately to say so.
class DNoncopyable
{
protected:
    DNoncopyable() noexcept = default;
    ~DNoncopyable() = default;

    DNoncopyable(
        DNoncopyable&& _other
    ) noexcept = default;
    DNoncopyable& operator=(
        DNoncopyable&& _other
    ) noexcept = default;

    DNoncopyable(
        const DNoncopyable& _other
    ) = delete;
    DNoncopyable& operator=(
        const DNoncopyable& _other
    ) = delete;
};

// DNonmovable
//   base: deletes copy AND move - the type is pinned at its address for its
// whole lifetime. The right choice for anything others hold a pointer or
// reference INTO (mutexes, epoch slots, registries): relocating it would
// leave those aliases dangling.
class DNonmovable
{
protected:
    DNonmovable() noexcept = default;
    ~DNonmovable() = default;

    DNonmovable(
        const DNonmovable& _other
    ) = delete;
    DNonmovable& operator=(
        const DNonmovable& _other
    ) = delete;
    DNonmovable(
        DNonmovable&& _other
    ) = delete;
    DNonmovable& operator=(
        DNonmovable&& _other
    ) = delete;
};

// D_NONCOPYABLE
//   macro: DNoncopyable's intent placed directly in a class body, for a type
// that already has a base or would rather not inherit. Use inside the class:
//     class DWidget { D_NONCOPYABLE(DWidget) public: ... };
//   It deletes copy but keeps move, by defaulting the move members
// explicitly (a bare deleted copy ctor would otherwise SUPPRESS the implicit
// move and leave the type immovable).
#define D_NONCOPYABLE(_Type)                    \
    _Type(const _Type&)            = delete;    \
    _Type& operator=(const _Type&) = delete;    \
    _Type(_Type&&)                 = default;   \
    _Type& operator=(_Type&&)      = default;

// D_NONMOVABLE
//   macro: DNonmovable's intent placed directly in a class body: it deletes
// copy and move.
#define D_NONMOVABLE(_Type)                     \
    _Type(const _Type&)            = delete;    \
    _Type& operator=(const _Type&) = delete;    \
    _Type(_Type&&)                 = delete;    \
    _Type& operator=(_Type&&)      = delete;


//==============================================================================
// 2.  SPIN BACKOFF
//==============================================================================

// the module has spin loops in several places (the C spinlock, the hazard
// scan, RCU) and none of them backed off - they either burned the core or
// (the C spinlock) spun raw. These two pieces give them one shared, gentle
// wait: a hardware pause hint, and an adaptive escalation to a yield.

/**
 * @brief Gives the CPU one hardware "pause" or "yield" hint: it is
 *        spin-waiting.
 *
 * It can then save power and dodge the memory-order pipeline flush a tight read
 * loop otherwise causes. Not a scheduling yield: just one relax of the spin.
 */
inline
void
cpu_relax() noexcept
{
#if defined(__GNUC__) && (defined(__i386__) || defined(__x86_64__))
    __builtin_ia32_pause();
#elif defined(__GNUC__) && (defined(__aarch64__) || defined(__arm__))
    __asm__ __volatile__("yield" ::: "memory");
#elif defined(_MSC_VER)
    _mm_pause();
#else
    // no hardware hint on this target; backoff still escalates to a yield
#endif

    return;
}

// DBackoff
//   class: adaptive spin-wait. Early pause() calls relax the CPU an
// exponentially growing number of times; past a cap they hand the core to
// the scheduler with std::this_thread::yield(). A spin loop keeps one
// backoff, calls pause() each failed turn, and reset()s on progress.
//   This bridges the two layers the module already has - the atomic pause
// (datomic) and the thread yield (dmutex / condvar) - which no spin site
// had combined.
class DBackoff
{
public:
    /**
     * @brief Constructs a backoff at its shortest spin.
     */
    DBackoff() noexcept
        : m_step(0)
    {}

    /**
     * @brief Spins with cpu_relax() while the step is small, then yields.
     */
    void pause() noexcept
    {
        if (m_step < k_spin_cap)
        {
            const unsigned spins = 1u << m_step;

            for (unsigned i = 0; i < spins; ++i)
            {
                cpu_relax();
            }

            ++m_step;
        }
        else
        {
            std::this_thread::yield();
        }

        return;
    }

    /**
     * @brief Returns to the shortest spin: call it after making progress.
     */
    void reset() noexcept
    {
        m_step = 0;

        return;
    }

private:
    unsigned m_step;

    static const unsigned k_spin_cap = 6;
};


//==============================================================================
// 3.  SCOPE GUARD
//==============================================================================

// the general form of "release in the destructor" that the lock / hazard /
// epoch guards each special-case. Use it for ad hoc cleanup - unregister a
// slot, restore a flag - without writing a bespoke guard class.

// DScopeGuard
//   class: runs a stored callable when it leaves scope, unless dismiss() was
// called first. Non-copyable; movable so it can be returned from a factory
// (the moved-from guard is disarmed).
template<typename Fn>
class DScopeGuard
{
public:
    /**
     * @brief Arms a guard with a callable.
     *
     * @param[in] _fn  the callable, run at scope exit unless dismissed; moved
     *                 in.
     */
    explicit
    DScopeGuard(
        Fn _fn
    )
        : m_fn(std::move(_fn)),
          m_armed(true)
    {}

    /**
     * @brief Takes over another guard's action, disarming it.
     *
     * @param[in,out] _other  the guard to move from; disarmed afterwards.
     */
    DScopeGuard(
        DScopeGuard&& _other
    )
        : m_fn(std::move(_other.m_fn)),
          m_armed(_other.m_armed)
    {
        _other.m_armed = false;
    }

    DScopeGuard(
        const DScopeGuard& _other
    ) = delete;
    DScopeGuard& operator=(
        const DScopeGuard& _other
    ) = delete;
    DScopeGuard& operator=(
        DScopeGuard&& _other
    ) = delete;

    /**
     * @brief Runs the action, unless it was dismissed.
     */
    ~DScopeGuard()
    {
        if (m_armed)
        {
            m_fn();
        }
    }

    /**
     * @brief Cancels the pending action: the callable will NOT run.
     */
    void dismiss() noexcept
    {
        m_armed = false;

        return;
    }

private:
    Fn   m_fn;
    bool m_armed;
};

/**
 * @brief Makes a DScopeGuard, deducing its type from a callable.
 *
 * @tparam Fn  the callable's type.
 * @param[in] _fn  the callable; moved in.
 * @return the armed guard.
 *
 * It stands in for class template argument deduction on pre-C++17 compilers:
 * `auto guard = make_scope_guard([&]{ cleanup(); });`.
 */
template<typename Fn>
DScopeGuard<Fn>
make_scope_guard(
    Fn _fn
)
{
    return DScopeGuard<Fn>(std::move(_fn));
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_SYNC_COMMON_HPP

/*******************************************************************************
* re_std [ranges]                                      non_propagating_cache.hpp
*
* non_propagating_cache header:
*   Provides the C++20 exposition-only "non-propagating-cache"
* utility. A non_propagating_cache<T> holds an optionally-present
* T. Crucially, copy / move construction and assignment do NOT
* propagate the cached value — the destination always starts (or
* becomes) empty, and move operations additionally clear the source.
*
*   PURPOSE:
*   View adaptors that cache lazily-computed values (e.g. the first
* satisfying iterator for a filter_view; the active inner range for
* a join_view over prvalue inners) must NOT carry that cache
* across copies or moves of the view. The cache references the
* original view's storage and would be a dangling pointer after
* a copy/move. The non-propagating semantics enforce this safely.
*
*   APPLICATIONS IN RE_STD:
*   - Future join_view enhancement: remove the static_assert that
*     rejects prvalue inner ranges (R8). Wrap the active inner in a
*     non_propagating_cache<remove_reference<inner_t>>.
*   - Future filter_view / drop_view enhancement: replace the
*     mutable-bool + storage cache with non_propagating_cache for
*     cleaner copy semantics.
*
*   PORTABILITY:
*   - C++11+; depends on re_std::optional (shipped).
*   - The semantics are exactly as the C++20 exposition spec:
*       copy ctor       — resets destination to empty
*       move ctor       — resets destination to empty, clears source
*       copy assign     — resets destination to empty
*       move assign     — resets destination to empty, clears source
*
* HOW TO USE
* ----------
*   Include this header for re_std::non_propagating_cache, part of re_std's
* <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/non_propagating_cache.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NON_PROPAGATING_CACHE
    ---------------------
*/

#ifndef RE_STD_RANGES_NON_PROPAGATING_CACHE_HPP
#define RE_STD_RANGES_NON_PROPAGATING_CACHE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../optional/optional.hpp"        // optional
#include "../type_traits/type_traits.hpp"  // type_traits


namespace re_std
{
namespace internal
{


//==============================================================================
// 1.  NON_PROPAGATING_CACHE
//==============================================================================

// non_propagating_cache<T>
//   class: holds an optional T whose presence does NOT survive
// copies, moves, or assignments of the cache. The cached value is
// computed locally to a given instance and stays with it.
template<typename T>
class non_propagating_cache
{
public:
    /**
     * @brief Constructs an empty cache.
     */
    RE_STD_CONSTEXPR
    non_propagating_cache()
        : m_value()
    {}

    /**
     * @brief Constructs an empty cache: a copy never carries the source's
     *        value.
     */
    RE_STD_CONSTEXPR
    non_propagating_cache(
        non_propagating_cache const&
    ) RE_STD_NOEXCEPT
        : m_value()
    {}

    /**
     * @brief Constructs an empty cache and empties _other: a move never carries
     *        the value either.
     *
     * @param[in,out] _other  the cache moved from; left empty.
     */
    non_propagating_cache(
        non_propagating_cache&& _other
    ) RE_STD_NOEXCEPT
        : m_value()
    {
        _other.m_value.reset();
    }

    /**
     * @brief Empties this cache, whatever _other holds, self-assignment
     *        included.
     *
     * @param[in] _other  the cache assigned from; unchanged.
     * @return *this.
     */
    non_propagating_cache& operator=(
        non_propagating_cache const& _other
    ) RE_STD_NOEXCEPT
    {
        // self-assignment keeps nothing either way
        if (this != &_other)
        {
            m_value.reset();
        }

        return *this;
    }

    /**
     * @brief Empties this cache and _other.
     *
     * @param[in,out] _other  the cache moved from; left empty.
     * @return *this.
     */
    non_propagating_cache& operator=(
        non_propagating_cache&& _other
    ) RE_STD_NOEXCEPT
    {
        m_value.reset();
        // self-assignment keeps nothing either way
        if (this != &_other)
        {
            _other.m_value.reset();
        }

        return *this;
    }

    /**
     * @brief Tests whether the cache holds a value.
     *
     * @return true when it does.
     */
    RE_STD_CONSTEXPR
    bool has_value() const RE_STD_NOEXCEPT
    {
        return m_value.has_value();
    }

    /**
     * @brief Returns the cached value, which must be there.
     *
     * @return a reference to it.
     */
    T& operator*() RE_STD_NOEXCEPT
    {
        return *m_value;
    }

    /**
     * @brief Returns the cached value, which must be there.
     *
     * @return a const reference to it.
     */
    T const& operator*() const RE_STD_NOEXCEPT
    {
        return *m_value;
    }

    // -------- mutators --------

    /**
     * @brief Constructs the cached value from _a1, replacing any it held. The
     *        name is the C++20 one.
     *
     * @param[in] _a1  the constructor argument, forwarded.
     * @return a reference to the new value.
     */
    template<typename A1>
    T& emplace_deref(
        A1&& _a1
    )
    {
        m_value.emplace(static_cast<A1&&>(_a1));

        return *m_value;
    }

    /**
     * @brief Constructs the cached value from _a1 and _a2, replacing any it
     *        held.
     *
     * @param[in] _a1  the first constructor argument, forwarded.
     * @param[in] _a2  the second constructor argument, forwarded.
     * @return a reference to the new value.
     */
    template<typename A1,
             typename A2>
    T& emplace_deref(
        A1&& _a1,
        A2&& _a2
    )
    {
        m_value.emplace(static_cast<A1&&>(_a1),
                        static_cast<A2&&>(_a2));

        return *m_value;
    }

    /**
     * @brief Value-initializes the cached value, replacing any it held.
     *
     * @return a reference to the new value.
     */
    T& emplace_deref()
    {
        m_value.emplace();

        return *m_value;
    }

    /**
     * @brief Empties the cache.
     */
    void reset() RE_STD_NOEXCEPT
    {
        m_value.reset();

        return;
    }

private:
    optional<T> m_value;
};

}  // internal
}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_NON_PROPAGATING_CACHE_HPP

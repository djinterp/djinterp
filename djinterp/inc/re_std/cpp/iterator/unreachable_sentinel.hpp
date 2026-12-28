/*******************************************************************************
* djinterp [re_std]                                     unreachable_sentinel.hpp
*
* unreachable_sentinel_t and unreachable_sentinel, the end of what has none:
*   A sentinel that no iterator is ever equal to. An algorithm that is given it
* leaves out the test for the end, which a program may do where it knows that
* the algorithm stops before; and it is the end of an endless range.
*
*   std has it in <iterator>, and so has re_std;
* ranges/unreachable_sentinel_t.hpp, where it was first, brings it along.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unreachable_sentinel_t and
* re_std::unreachable_sentinel, part of re_std's <iterator>; it needs C++11 or
* later:
*
*     // there is a 0 in it
*     re_std::ranges::find(p, re_std::unreachable_sentinel, 0)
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
* path:      /inc/re_std/cpp/iterator/unreachable_sentinel.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_UNREACHABLE_SENTINEL_HPP
#define RE_STD_ITERATOR_UNREACHABLE_SENTINEL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/enable_if.hpp"  // enable_if
#include "./iterator_checks.hpp"         // is_weakly_incrementable


namespace re_std
{

// unreachable_sentinel_t
//   struct: a sentinel that compares unequal to any iterator.
struct unreachable_sentinel_t
{
    /**
     * @brief Compares an iterator with the unreachable
     *        sentinel: never equal.
     *
     * @return false.
     */
    template<typename Iter,
             typename = typename enable_if<
                 internal::is_weakly_incrementable<Iter>::value>::type>
    friend RE_STD_CONSTEXPR
    bool operator==(
        const Iter&,
        unreachable_sentinel_t
    ) noexcept
    {
        return false;
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Compares an iterator on the right with the unreachable
     *        sentinel: never equal.
     *
     * @return false.
     */
    template<typename Iter,
             typename = typename enable_if<
                 internal::is_weakly_incrementable<Iter>::value>::type>
    friend RE_STD_CONSTEXPR
    bool operator==(
        unreachable_sentinel_t,
        const Iter&
    ) noexcept
    {
        return false;
    }

    /**
     * @brief Compares an iterator with the unreachable
     *        sentinel: always unequal.
     *
     * @return true.
     */
    template<typename Iter,
             typename = typename enable_if<
                 internal::is_weakly_incrementable<Iter>::value>::type>
    friend RE_STD_CONSTEXPR
    bool operator!=(
        const Iter&,
        unreachable_sentinel_t
    ) noexcept
    {
        return true;
    }

    /**
     * @brief Compares an iterator on the right with the unreachable
     *        sentinel: always unequal.
     *
     * @return true.
     */
    template<typename Iter,
             typename = typename enable_if<
                 internal::is_weakly_incrementable<Iter>::value>::type>
    friend RE_STD_CONSTEXPR
    bool operator!=(
        unreachable_sentinel_t,
        const Iter&
    ) noexcept
    {
        return true;
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER
};

// unreachable_sentinel
//   constant: the unreachable_sentinel_t instance.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline constexpr unreachable_sentinel_t unreachable_sentinel =
    unreachable_sentinel_t();
#else
static constexpr unreachable_sentinel_t unreachable_sentinel =
    unreachable_sentinel_t();
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_UNREACHABLE_SENTINEL_HPP

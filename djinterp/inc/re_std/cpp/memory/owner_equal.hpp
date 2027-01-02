/*******************************************************************************
* djinterp [re_std]                                              owner_equal.hpp
*
* owner_equal, owner_hash:
*   What an unordered container needs to have weak_ptrs, or shared_ptrs by
* what they own, for keys: the two that go with owner_less. std has them from
* C++26 (P1901).
*
* HOW TO USE
* ----------
*   std::unordered_set<weak_ptr<node>, owner_hash, owner_equal>.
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
* path:      /inc/re_std/cpp/memory/owner_equal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_OWNER_EQUAL_HPP
#define RE_STD_MEMORY_OWNER_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "./shared_ptr.hpp"  // shared_ptr
#include "./weak_ptr.hpp"    // weak_ptr


namespace re_std
{

// owner_equal
//   struct: whether two have to do with the same object, by what they own.
struct owner_equal
{
    // is_transparent
    //   type: says to an unordered container that it takes other types.
    typedef void is_transparent;

    /**
     * @brief Says whether two own, or look at, the same.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    template<typename TypeA,
             typename TypeB>
    bool
    operator()(
        const shared_ptr<TypeA>& _a,
        const shared_ptr<TypeB>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_equal(_b);
    }

    /**
     * @brief Says whether two own, or look at, the same.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    template<typename TypeA,
             typename TypeB>
    bool
    operator()(
        const shared_ptr<TypeA>& _a,
        const weak_ptr<TypeB>&   _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_equal(_b);
    }

    /**
     * @brief Says whether two own, or look at, the same.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    template<typename TypeA,
             typename TypeB>
    bool
    operator()(
        const weak_ptr<TypeA>&   _a,
        const shared_ptr<TypeB>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_equal(_b);
    }

    /**
     * @brief Says whether two own, or look at, the same.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    template<typename TypeA,
             typename TypeB>
    bool
    operator()(
        const weak_ptr<TypeA>& _a,
        const weak_ptr<TypeB>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_equal(_b);
    }
};

// owner_hash
//   struct: the hash that goes with it.
struct owner_hash
{
    // is_transparent
    //   type: says to an unordered container that it takes other types.
    typedef void is_transparent;

    /**
     * @brief Hashes what one owns.
     *
     * @param[in] _pointer  the pointer.
     * @return the hash, the same for all that have to do with it.
     */
    template<typename Type>
    std::size_t
    operator()(
        const shared_ptr<Type>& _pointer
    ) const RE_STD_NOEXCEPT
    {
        return _pointer.owner_hash();
    }

    /**
     * @brief Hashes what one looks at.
     *
     * @param[in] _pointer  the pointer.
     * @return the hash, the same for all that have to do with it.
     */
    template<typename Type>
    std::size_t
    operator()(
        const weak_ptr<Type>& _pointer
    ) const RE_STD_NOEXCEPT
    {
        return _pointer.owner_hash();
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_OWNER_EQUAL_HPP

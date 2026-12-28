/*******************************************************************************
* djinterp [re_std]                                               owner_less.hpp
*
* owner_less:
*   Orders shared_ptr and weak_ptr by what they own, and not by where they
* point: two that own one object are equal, though one points at a member of
* it; and a weak_ptr keeps its place in a set when its object is gone.
*
* HOW TO USE
* ----------
*   set<weak_ptr<node>, owner_less<weak_ptr<node> > >; or owner_less<>, which
* takes both kinds.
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
* path:      /inc/re_std/cpp/memory/owner_less.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.03
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_OWNER_LESS_HPP
#define RE_STD_MEMORY_OWNER_LESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./shared_ptr.hpp"  // shared_ptr
#include "./weak_ptr.hpp"    // weak_ptr


namespace re_std
{

// owner_less
//   struct: the order of shared_ptr and weak_ptr by what they own.
template<typename Type = void>
struct owner_less;

// owner_less<shared_ptr<Type>>
//   struct: that of the type of pointer, which takes one of the other kind too.
template<typename Type>
struct owner_less<shared_ptr<Type> >
{
#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
    // first_argument_type, second_argument_type, result_type
    //   types: of the arguments, and of the answer (deprecated in C++17,
    // removed in C++20 for std).
    typedef shared_ptr<Type> first_argument_type;
    typedef shared_ptr<Type> second_argument_type;
    typedef bool     result_type;
#endif

    /**
     * @brief Says whether one comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    bool
    operator()(
        const shared_ptr<Type>& _a,
        const shared_ptr<Type>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Says whether one comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    bool
    operator()(
        const shared_ptr<Type>& _a,
        const weak_ptr<Type>&   _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Says whether one comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    bool
    operator()(
        const weak_ptr<Type>&   _a,
        const shared_ptr<Type>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }
};

// owner_less<weak_ptr<Type>>
//   struct: that of the type of pointer, which takes one of the other kind too.
template<typename Type>
struct owner_less<weak_ptr<Type> >
{
#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
    // first_argument_type, second_argument_type, result_type
    //   types: of the arguments, and of the answer (deprecated in C++17,
    // removed in C++20 for std).
    typedef weak_ptr<Type> first_argument_type;
    typedef weak_ptr<Type> second_argument_type;
    typedef bool     result_type;
#endif

    /**
     * @brief Says whether one comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    bool
    operator()(
        const weak_ptr<Type>& _a,
        const weak_ptr<Type>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Says whether one comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    bool
    operator()(
        const shared_ptr<Type>& _a,
        const weak_ptr<Type>&   _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }

    /**
     * @brief Says whether one comes before another.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if so.
     */
    bool
    operator()(
        const weak_ptr<Type>&   _a,
        const shared_ptr<Type>& _b
    ) const RE_STD_NOEXCEPT
    {
        return _a.owner_before(_b);
    }
};

// owner_less<void>
//   struct: the same of any two.
template<>
struct owner_less<void>
{
    // is_transparent
    //   type: says to an associative container that it takes other types.
    typedef void is_transparent;

    /**
     * @brief Says whether one comes before another.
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
        return _a.owner_before(_b);
    }

    /**
     * @brief Says whether one comes before another.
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
        return _a.owner_before(_b);
    }

    /**
     * @brief Says whether one comes before another.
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
        return _a.owner_before(_b);
    }

    /**
     * @brief Says whether one comes before another.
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
        return _a.owner_before(_b);
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_OWNER_LESS_HPP

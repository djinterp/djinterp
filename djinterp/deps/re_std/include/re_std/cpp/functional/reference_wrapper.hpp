/*******************************************************************************
* re_std [functional]                                      reference_wrapper.hpp
*
* reference_wrapper class header:
* class: copyable, assignable wrapper around a reference.
*   Stores a pointer internally and exposes the wrapped reference via an
* implicit conversion and the `get()` accessor. Modelling a value type
* lets reference_wrapper be stored in containers and forwarded by value
* without losing reference semantics.
*
*   The `operator()` overload makes a reference_wrapper to a callable
* itself callable; it forwards to `re_std::invoke`. Because of that, this
* header has a one-way include cycle with `invoke.hpp`: invoke.hpp uses
* `is_reference_wrapper` to detect the rw-arg dispatch case, and
* reference_wrapper.hpp includes invoke.hpp at the bottom of the file
* so the operator()'s dependent-name lookup resolves.
*
*   Min standard: C++11 (the deleted rvalue ctor needs rvalue refs).
*
* HOW TO USE
* ----------
*   Include this header for re_std::reference_wrapper, part of re_std's
* <functional>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/functional/reference_wrapper.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.07
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_REFERENCE_WRAPPER_HPP
#define RE_STD_FUNCTIONAL_REFERENCE_WRAPPER_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // type_traits

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

#include "../utility/forward.hpp"      // forward
#include "./is_reference_wrapper.hpp"  // is_reference_wrapper
                                       // is_reference_wrapper (+ the fwd decl)
#include "./invoke.hpp"                // re_std::invoke - operator() needs it
                                       // DECLARED, not merely defined later


namespace re_std
{

// reference_wrapper
//   class: value-typed wrapper around a reference. Constructible from
// an lvalue; deleted from an rvalue. Implicitly converts back to the
// underlying reference and is itself callable when the wrapped object
// is callable.
template<typename Type>
class reference_wrapper
{
public:
    // type
    //   type: the type referred to.
    typedef Type type;

    /**
     * @brief Makes a wrapper referring to _v.
     *
     * @param[in,out] _v  the object.
     */
    RE_STD_CONSTEXPR
    reference_wrapper(
        Type& _v
    ) noexcept
        : m_ptr(&_v)
    {}

    /**
     * @brief Declared deleted: a pointer to a temporary about to die is never
     *        useful.
     */
    reference_wrapper(
        Type&&
    ) = delete;

    /**
     * @brief Copies the wrapper: it then refers to the same object.
     *
     * @param[in] _o  the wrapper to copy.
     */
    RE_STD_CONSTEXPR
    reference_wrapper(
        const reference_wrapper& _o
    ) noexcept
        : m_ptr(_o.m_ptr)
    {}

    /**
     * @brief Makes the wrapper refer to _o's object.
     *
     * @param[in] _o  the wrapper to copy.
     * @return *this.
     */
    reference_wrapper& operator=(
        const reference_wrapper& _o
    ) noexcept
    {
        m_ptr = _o.m_ptr;

        return *this;
    }

    /**
     * @brief Converts to the reference held.
     *
     * @return the object.
     */
    RE_STD_CONSTEXPR
    operator Type&() const noexcept
    {
        return *m_ptr;
    }

    /**
     * @brief Returns the reference held.
     *
     * @return the object.
     */
    RE_STD_CONSTEXPR
    Type& get() const noexcept
    {
        return *m_ptr;
    }

/**
 * @brief Calls the object referred to with _args, through invoke.
 *
 * @param[in] _args  the call's arguments, forwarded.
 * @return what invoke returns.
 */
#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES
    template<typename... Args>
    RE_STD_CONSTEXPR
    auto operator()(
        Args&&... _args
    ) const -> decltype(re_std::invoke(get(), re_std::forward<Args>(_args)...))
    {
        return re_std::invoke(get(),
                              re_std::forward<Args>(_args)...);
    }
#endif

private:
    Type* m_ptr;
};

// is_reference_wrapper now lives in is_reference_wrapper.hpp (included
// above) so that invoke.hpp can use it without this class definition.

/**
 * @brief Deduces reference_wrapper<Type> from an lvalue (C++17).
 */
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
template<typename Type>
reference_wrapper(
    Type&
) -> reference_wrapper<Type>;
#endif

}  // re_std
#endif // RE_STD_LANG_HAS_RVALUE_REFERENCES

#endif  // floor, for now


#endif  // RE_STD_FUNCTIONAL_REFERENCE_WRAPPER_HPP

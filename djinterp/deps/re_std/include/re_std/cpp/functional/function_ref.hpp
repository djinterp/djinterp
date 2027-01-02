/*******************************************************************************
* re_std [functional]                                           function_ref.hpp
*
* function_ref class header:
*   function_ref - a NON-OWNING reference to a callable.
*
*   THE POINT IS THAT IT DOES NOT OWN.
*   move_only_function and copyable_function store their target; function_ref
* stores a pointer to one that lives elsewhere.  That makes it two words,
* trivially copyable, and free to construct - the right type for a PARAMETER
* that accepts any callable without templating the function on it and without
* allocating.  It is the wrong type for a member, a return value, or anything
* outliving the call: the referenced callable's lifetime is the caller's
* problem, exactly as with a raw reference.
*
*   THE DANGLING TRAP IS REAL AND WORTH STATING.
*   `function_ref<int(int)> f = [](int x){ return x; };` binds to a temporary
* lambda that dies at the end of the full-expression, leaving f dangling.  That
* is inherent to a non-owning reference type and is why std restricts the
* constructor rather than making it convenient.  Bind to a named callable.
*
*   NO REF-QUALIFIER FORMS.  P0792 specifies only `R(Args...) cv noexcept(b)`,
* giving four specialisations rather than the twelve the owning wrappers need.
* A reference has no value category of its own to propagate.
*
*   TRIVIALLY COPYABLE BY CONSTRUCTION - two raw pointers, no user-provided
* special members - so it passes in registers and copies for free.
*
*   STD IS C++26; re_std IS C++11 (noexcept forms C++17) - a fifteen-year
* back-port.  Nothing here needs more than variadic templates.
*
* HOW TO USE
* ----------
*   Include this header for re_std::function_ref, part of re_std's <functional>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/functional/function_ref.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_FUNCTION_REF_HPP
#define RE_STD_FUNCTIONAL_FUNCTION_REF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // enable_if, is_same, decay
#include "../utility/utility.hpp"          // operator
#include "../memory/addressof.hpp"         // addressof
#include "./invoke.hpp"                    // invoke


namespace re_std
{

// function_ref
//   class: primary template, deliberately undefined.
template<typename Signature>
class function_ref;

// function_ref<Result(Args...)>
//   class: non-owning reference to a callable invoked as a non-const lvalue.
template<typename Result,
         typename... Args>
class function_ref<Result(Args...)>
{
    // thunk_type
    //   type: a pointer to the function that calls the referenced callable with
    // the arguments.
    typedef Result (*thunk_type)(void*, Args&&...);

    void*      m_target;
    thunk_type m_thunk;

    /**
     * @brief Calls the target behind _target, cast back to its type, through
     *        invoke.
     *
     * @param[in] _target  the target, erased.
     * @param[in] _args    the arguments, forwarded.
     * @return what it returns, as Result.
     */
    template<typename Func>
    static
    Result m_call(
        void*     _target,
        Args&&... _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            *static_cast<Func*>(_target), static_cast<Args&&>(_args)...));
    }

public:
    /**
     * @brief Refers to _func, which it does not own:
     *        function_ref<Result(Args...)>.
     *
     * @warning _func must outlive the function_ref.
     *
     * @param[in,out] _func  the callable.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, function_ref>::value,
                 int>::type = 0>
    function_ref(
        Func& _func
    ) RE_STD_NOEXCEPT
        : m_target(static_cast<void*>(re_std::addressof(_func))),
          m_thunk(&m_call<Func>)
    {}

    /**
     * @brief Calls the callable referred to.
     *
     * @param[in] _args  the arguments.
     * @return what it returns, as Result.
     */
    Result operator()(
        Args... _args
    ) const
    {
        return m_thunk(m_target,
                       static_cast<Args&&>(_args)...);
    }
};

// function_ref<Result(Args...) const>
//   class: invokes the referenced callable as const.
template<typename Result,
         typename... Args>
class function_ref<Result(Args...) const>
{
    // thunk_type
    //   type: a pointer to the function that calls the referenced callable with
    // the arguments.
    typedef Result (*thunk_type)(const void*, Args&&...);

    const void* m_target;
    thunk_type  m_thunk;

    /**
     * @brief Calls the target behind _target, cast back to its type, through
     *        invoke.
     *
     * @param[in] _target  the target, erased.
     * @param[in] _args    the arguments, forwarded.
     * @return what it returns, as Result.
     */
    template<typename Func>
    static
    Result m_call(
        const void* _target,
        Args&&...   _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            *static_cast<const Func*>(_target),
            static_cast<Args&&>(_args)...));
    }

public:
    /**
     * @brief Refers to _func, which it does not own:
     *        function_ref<Result(Args...) const>.
     *
     * @warning _func must outlive the function_ref.
     *
     * @param[in] _func  the callable.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, function_ref>::value,
                 int>::type = 0>
    function_ref(
        const Func& _func
    ) RE_STD_NOEXCEPT
        : m_target(static_cast<const void*>(re_std::addressof(_func))),
          m_thunk(&m_call<Func>)
    {}

    /**
     * @brief Calls the callable referred to.
     *
     * @param[in] _args  the arguments.
     * @return what it returns, as Result.
     */
    Result operator()(
        Args... _args
    ) const
    {
        return m_thunk(m_target,
                       static_cast<Args&&>(_args)...);
    }
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

//   `R(Args...) noexcept` is a distinct TYPE only from C++17.

// function_ref<Result(Args...) noexcept>
//   class: non-owning reference to a callable invoked as a non-const lvalue,
// whose call is noexcept.
template<typename Result,
         typename... Args>
class function_ref<Result(Args...) noexcept>
{
    // thunk_type
    //   type: a pointer to the function that calls the referenced callable with
    // the arguments.
    typedef Result (*thunk_type)(void*, Args&&...);
    void*      m_target;
    thunk_type m_thunk;

    /**
     * @brief Calls the target behind _target, cast back to its type, through
     *        invoke.
     *
     * @param[in] _target  the target, erased.
     * @param[in] _args    the arguments, forwarded.
     * @return what it returns, as Result.
     */
    template<typename Func>
    static
    Result m_call(
        void*     _target,
        Args&&... _args
    ) RE_STD_NOEXCEPT
    {
        return static_cast<Result>(re_std::invoke(
            *static_cast<Func*>(_target), static_cast<Args&&>(_args)...));
    }

public:
    /**
     * @brief Refers to _func, which it does not own:
     *        function_ref<Result(Args...) noexcept>.
     *
     * @warning _func must outlive the function_ref.
     *
     * @param[in,out] _func  the callable.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, function_ref>::value,
                 int>::type = 0>
    function_ref(
        Func& _func
    ) RE_STD_NOEXCEPT
        : m_target(static_cast<void*>(re_std::addressof(_func))),
          m_thunk(&m_call<Func>)
    {}

    /**
     * @brief Calls the callable referred to.
     *
     * @param[in] _args  the arguments.
     * @return what it returns, as Result.
     */
    Result operator()(
        Args... _args
    ) const RE_STD_NOEXCEPT
    {
        return m_thunk(m_target,
                       static_cast<Args&&>(_args)...);
    }
};

// function_ref<Result(Args...) const noexcept>
//   class: non-owning reference to a callable invoked as const, whose call is
// noexcept.
template<typename Result,
         typename... Args>
class function_ref<Result(Args...) const noexcept>
{
    // thunk_type
    //   type: a pointer to the function that calls the referenced callable with
    // the arguments.
    typedef Result (*thunk_type)(const void*, Args&&...);
    const void* m_target;
    thunk_type  m_thunk;

    /**
     * @brief Calls the target behind _target, cast back to its type, through
     *        invoke.
     *
     * @param[in] _target  the target, erased.
     * @param[in] _args    the arguments, forwarded.
     * @return what it returns, as Result.
     */
    template<typename Func>
    static
    Result m_call(
        const void* _target,
        Args&&...   _args
    ) RE_STD_NOEXCEPT
    {
        return static_cast<Result>(re_std::invoke(
            *static_cast<const Func*>(_target),
            static_cast<Args&&>(_args)...));
    }

public:
    /**
     * @brief Refers to _func, which it does not own:
     *        function_ref<Result(Args...) const noexcept>.
     *
     * @warning _func must outlive the function_ref.
     *
     * @param[in] _func  the callable.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, function_ref>::value,
                 int>::type = 0>
    function_ref(
        const Func& _func
    ) RE_STD_NOEXCEPT
        : m_target(static_cast<const void*>(re_std::addressof(_func))),
          m_thunk(&m_call<Func>)
    {}

    /**
     * @brief Calls the callable referred to.
     *
     * @param[in] _args  the arguments.
     * @return what it returns, as Result.
     */
    Result operator()(
        Args... _args
    ) const RE_STD_NOEXCEPT
    {
        return m_thunk(m_target,
                       static_cast<Args&&>(_args)...);
    }
};

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_FUNCTION_REF_HPP

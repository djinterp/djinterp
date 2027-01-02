/*******************************************************************************
* re_std [functional]                                               function.hpp
*
* function class header:
* class: type-erased owning callable wrapper - re_std's portable
*   alternative to `std::function` (C++11).
*   `function<R(Args...)>` stores any CopyConstructible callable that is
* invocable as `R(Args...)` (the result being convertible to `R`, or
* `R` being `void`), erasing its concrete type behind a small virtual
* dispatch table. Calling an empty wrapper throws `bad_function_call`.
* Target dispatch is delegated wholesale to `re_std::invoke`, so
* pointer-to-member-function, pointer-to-member-data, `reference_wrapper`,
* function pointers, lambdas, and arbitrary function objects are all
* handled uniformly and for free.
*
*   Storage strategy: the target is held in a heap-allocated holder
* reached through an abstract base (`internal::fn_base`). This mirrors
* the ops-table type erasure used by `any`'s heap path. A small-buffer
* optimisation (in-place storage for small/trivial targets, as libstdc++
* and libc++ do) is a deliberate follow-on - see the note below - not
* a correctness requirement; the heap path is always correct.
*
*   Type identity for `target<T>()` is RTTI-free: it uses the
* address-of-a-static-template-member scheme (`internal::fn_type_id_of`),
* exactly as `any` derives `any_type_id`, so `target<T>()` works even
* when `<typeinfo>` is unreachable. The std-parity `target_type()`
* observer (which must return `const std::type_info&`) is additionally
* gated on `RE_STD_HAS_RTTI`.
*
*   Min standard: C++98, in two tiers. With variadic templates and rvalue
* references (C++11) `function` is the class above, spelling `R(Args...)`
* and forwarding through `invoke`. Below them it is the Boost.Function-
* style fixed-arity form, a specialisation for each arity from 0 to 6
* over a shared owner, calling its target with the call syntax (no
* pointer to member there) and passing arguments as the signature
* declares them; moves, nullptr and operator bool, which C++98 cannot
* spell, are absent. Both tiers have `empty()`, the named test decision
* 3.2 puts at every level (Boost.Function's, not std's). `function` is
* never constexpr (heap allocation and, where present, RTTI), matching
* std.
*
*   Deviations from `std::function`: the (deprecated in C++11, removed in
* C++17) allocator-taking constructors and `assign(f, alloc)` are not
* provided. `operator==`/`operator!=` against `nullptr_t` are provided
* for parity even though std deprecated them in C++20.
*
* HOW TO USE
* ----------
*   Include this header for re_std::function, re_std::Fd and re_std::swap, part
* of re_std's <functional>; it needs C++98 or later.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/functional/function.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.25
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_FUNCTION_HPP
#define RE_STD_FUNCTIONAL_FUNCTION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if (RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&  \
     RE_STD_LANG_HAS_RVALUE_REFERENCES)

#include "../type_traits/type_traits.hpp"  // true_type, false_type,
                                           // integral_constant, is_same
#include "../utility/forward.hpp"          // forward
#include "./invoke.hpp"                    // invoke
#include "./bad_function_call.hpp"         // bad_function_call

// std
#include <cstddef>   // std::nullptr_t

#if !RE_STD_HAS_EXCEPTIONS
    // std
    #include <cstdlib>  // std::abort, an empty call's only outcome
#endif

#if RE_STD_HAS_RTTI
    // std
    #include <typeinfo>  // type_info, typeid
#endif


namespace re_std
{

// function
//   class: primary template, intentionally undefined. Only a genuine
// function type `R(Args...)` names a valid specialisation, so
// `function<int>` is ill-formed - matching std.
template<typename Signature>
class function;

namespace internal
{

    /**
     * @brief Names a value of type T, as declval does, for the wrapper's tests.
     *
     * @note    Declared, never defined: it appears only in unevaluated
     *          operands.
     *
     * @return an rvalue reference to T, by type only.
     */
    template<typename Type>
    Type&&
    fn_declval();

    // fn_type_id / fn_type_id_of
    //   alias: typedef + function: RTTI-free per-type identity. The address of a
    // distinct static member is unique per `Type`, giving a stable,
    // constexpr-address token usable for `target<T>()` comparisons with
    // zero dependence on `<typeinfo>`. Mirrors `any_type_id`.
    typedef const void* fn_type_id;

    // fn_type_tag
    //   struct: holds one static char per Type, whose address is that type's
    // identity.
    template<typename Type>
    struct fn_type_tag
    {
        static const char s_id;
    };

    template<typename Type>
    const char fn_type_tag<Type>::s_id = 0;

    /**
     * @brief Returns Type's identity without RTTI: the address of a static
     *        member, one per type.
     *
     * @return the identity.
     */
    template<typename Type>
    fn_type_id
    fn_type_id_of()
    {
        return &fn_type_tag<Type>::s_id;
    }

    // fn_conv
    //   struct: trait helper: SFINAE probe for "a prvalue of `From` is
    // convertible to `To`". `accept(To)` participates only when the
    // conversion is well-formed.
    template<typename To>
    struct fn_conv
    {
        /**
         * @brief Takes a To: called with a From, it tests the implicit
         *        conversion.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         */
        static
        void accept(
            To
        );

        /**
         * @brief Chosen when From converts to To implicitly.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return yes, by type only.
         */
        template<typename From>
        static
        true_type probe(
            decltype(accept(fn_declval<From>()))*
        );

        /**
         * @brief Chosen otherwise: the ellipsis loses to any match.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return no, by type only.
         */
        template<typename From>
        static
        false_type probe(
            ...
        );
    };

    // fn_convertible
    //   trait: `true` if `From` is convertible to `To`. `To == void`
    // is always satisfiable (any result is discardable).
    template<typename To,
             typename From>
    struct fn_convertible
        : integral_constant<bool,
              is_same<decltype(fn_conv<To>::template probe<From>(0)),
                      true_type>::value>
    {};

    // fn_convertible<void, From>
    //   trait: any result converts to void.
    template<typename From>
    struct fn_convertible<void, From>
        : true_type
    {};

    // fn_callable
    //   trait: `true` if `invoke(f, args...)` is well-formed for an
    // lvalue `Fn` and the given `Args`. The result is cast to `void`
    // inside the probe so that reference-returning callables (whose
    // result type cannot be pointer-formed) are still detected.
    template<typename Fn,
             typename... Args>
    struct fn_callable
    {
        /**
         * @brief Chosen when invoke(F&, Args...) is well-formed.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return yes, by type only.
         */
        template<typename F>
        static
        true_type probe(
            int,
            decltype((void)re_std::invoke(fn_declval<F&>(),
                                         fn_declval<Args>()...))* = 0
        );

        /**
         * @brief Chosen otherwise: the ellipsis loses to any match.
         *
         * @note    Declared, never defined: it appears only in unevaluated
         *          operands.
         *
         * @return no, by type only.
         */
        template<typename F>
        static
        false_type probe(
            ...
        );

        static const bool value =
            is_same<decltype(probe<Fn>(0)), true_type>::value;
    };

    // fn_invocable_r_impl
    //   trait: two-step so the result-type `decltype` is only formed when
    // the call is actually well-formed (guarding against a hard error in
    // the non-callable case).
    template<bool Callable,
             typename Ret,
             typename Fn,
             typename... Args>
    struct fn_invocable_r_impl
    {
        static const bool value = false;
    };

    // fn_invocable_r_impl<true, Ret, Fn, Args...>
    //   trait: for an Fn invocable with Args..., whether its result converts to
    // Ret.
    template<typename Ret,
             typename Fn,
             typename... Args>
    struct fn_invocable_r_impl<true, Ret, Fn, Args...>
    {
        static const bool value = fn_convertible<
            Ret,
            decltype(re_std::invoke(fn_declval<Fn&>(),
                                   fn_declval<Args>()...))
        >::value;
    };

    // fn_invocable_r
    //   trait: `true` if an lvalue `Fn` is invocable per `Ret(Args...)`
    // with the result convertible to `Ret` (or `Ret` == void). This is
    // the local stand-in for `is_invocable_r` (which is a follow-on to
    // this milestone in re_std::type_traits).
    template<typename Ret,
             typename Fn,
             typename... Args>
    struct fn_invocable_r
        : integral_constant<bool,
              fn_invocable_r_impl<
                  fn_callable<Fn, Args...>::value,
                  Ret, Fn, Args...>::value>
    {};

    /**
     * @brief Tests whether a callable that compares with 0, a function pointer
     *        or a pointer to member, is null: wrapping one leaves the wrapper
     *        empty, as std says.
     *
     * @param[in] _f  the callable.
     * @return true when it is null.
     */
    template<typename Fn,
             typename = typename enable_if<
                 !is_function<typename remove_reference<Fn>::type>::value
             >::type>
    bool
    fn_is_null(
        const Fn& _f,
        int,
        decltype((void)(fn_declval<const Fn&>() == 0), 0)* = 0
    )
    {
        return _f == 0;
    }

    /**
     * @brief Tests a callable that does not compare with 0: never null.
     *
     * @return false.
     */
    template<typename Fn>
    bool
    fn_is_null(
        const Fn&,
        ...
    )
    {
        return false;
    }

    // fn_call_impl
    //   trait: performs the actual invoke, discarding the result when
    // `Ret` is `void` (C++11 has no `if constexpr` to branch inline).
    template<typename Ret>
    struct fn_call_impl
    {
        /**
         * @brief Calls the target through invoke, converting the result to Ret.
         *
         * @param[in,out] _f  the target.
         * @param[in]     _a  the arguments, forwarded.
         * @return the result, as Ret.
         */
        template<typename Fd,
                 typename... A>
        static
        Ret call(
            Fd&    _f,
            A&&... _a
        )
        {
            return re_std::invoke(_f,
                                  re_std::forward<A>(_a)...);
        }
    };

    // fn_call_impl<void>
    //   trait: invokes the target and discards its result, for a void return.
    template<>
    struct fn_call_impl<void>
    {
        /**
         * @brief Calls the target through invoke and discards the result: Ret
         *        is void.
         *
         * @param[in,out] _f  the target.
         * @param[in]     _a  the arguments, forwarded.
         */
        template<typename Fd,
                 typename... A>
        static
        void call(
            Fd&    _f,
            A&&... _a
        )
        {
            re_std::invoke(_f,
                           re_std::forward<A>(_a)...);

            return;
        }
    };

    // fn_base
    //   struct: abstract type-erasure interface for a stored target.
    template<typename Ret,
             typename... Args>
    struct fn_base
    {
        /**
         * @brief Destroys the holder; virtual, as the wrapper deletes it
         *        through the base.
         */
        virtual
        ~fn_base()
        {}

        /**
         * @brief Calls the target with the arguments; each holder overrides it.
         *
         * @return the result, as Ret.
         */
        virtual
        Ret do_call(
            Args...
        ) = 0;

        /**
         * @brief Copies the holder and its target onto the heap.
         *
         * @return the copy.
         */
        virtual
        fn_base* clone() const = 0;

        /**
         * @brief Returns the target type's identity, without RTTI.
         *
         * @return the identity.
         */
        virtual
        fn_type_id type_id() const = 0;

        /**
         * @brief Returns the target's address.
         *
         * @return it, as void*.
         */
        virtual
        void* target_ptr() = 0;

#if RE_STD_HAS_RTTI
        /**
         * @brief Returns the target's type_info, where there is RTTI.
         *
         * @return typeid of the target.
         */
        virtual
        const std::type_info& type_info() const = 0;
#endif
    };

    // fn_holder
    //   struct: concrete holder storing the decayed target by value.
    template<typename Fd,
             typename Ret,
             typename... Args>
    struct fn_holder
        : fn_base<Ret, Args...>
    {
        Fd m_f;

        /**
         * @brief Makes the holder, storing a decayed copy of the callable.
         *
         * @param[in] _g  the callable, forwarded.
         */
        template<typename G>
        explicit
        fn_holder(
            G&& _g
        )
            : m_f(re_std::forward<G>(_g))
        {}

        /**
         * @brief Calls the target with the arguments.
         *
         * @param[in] _a  the arguments.
         * @return the result, as Ret.
         */
        Ret do_call(
            Args... _a
        )
        {
            return fn_call_impl<Ret>::call(m_f,
                                           re_std::forward<Args>(_a)...);
        }

        /**
         * @brief Copies the holder and its target onto the heap.
         *
         * @return the copy.
         */
        fn_base<Ret, Args...>* clone() const
        {
            return new fn_holder(m_f);
        }

        /**
         * @brief Returns Fd's identity.
         *
         * @return fn_type_id_of<Fd>().
         */
        fn_type_id type_id() const
        {
            return fn_type_id_of<Fd>();
        }

        /**
         * @brief Returns the target's address.
         *
         * @return it, as void*.
         */
        void* target_ptr()
        {
            return static_cast<void*>(&m_f);
        }

#if RE_STD_HAS_RTTI
        /**
         * @brief Returns Fd's type_info.
         *
         * @return typeid(Fd).
         */
        const std::type_info& type_info() const
        {
            return typeid(Fd);
        }
#endif
    };

}  // internal

// function<Ret(Args...)>
//   class: the type-erased callable wrapper. See the file header for the
// storage model, type-identity scheme, and deviations from std.
template<typename Ret,
         typename... Args>
class function<Ret(Args...)>
{
public:

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
    // typedef: legacy member; present through C++17, removed in C++20
    // (matches std::function).
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;
#endif

    // ---- construction (empty) -------------------------------------------

    /**
     * @brief Makes an empty wrapper.
     */
    function() noexcept
        : m_ptr(0)
    {}

    /**
     * @brief Makes an empty wrapper from nullptr.
     */
    function(
        std::nullptr_t
    ) noexcept
        : m_ptr(0)
    {}

    // ---- construction (copy / move) -------------------------------------

    /**
     * @brief Copies the wrapper and its target, which must be
     *        copy-constructible, as std asks.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : m_ptr(_other.m_ptr ? _other.m_ptr->clone() : 0)
    {}

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    function(
        function&& _other
    ) noexcept
        : m_ptr(_other.m_ptr)
    {
        _other.m_ptr = 0;
    }

    // ---- construction (from a callable) ---------------------------------

    /**
     * @brief Wraps any callable invocable as Ret(Args...); a null function
     *        pointer or pointer to member leaves it empty.
     *
     * @note    Not for a function itself, so the copy and move constructors
     *          win.
     *
     * @param[in] _f  the callable, forwarded.
     */
    template<typename Fn,
             typename = typename enable_if<
                 ( !is_same<typename decay<Fn>::type, function>::value &&
                   internal::fn_invocable_r<
                       Ret, typename decay<Fn>::type, Args...>::value )
             >::type>
    function(
        Fn&& _f
    )
        : m_ptr(0)
    {
        typedef typename decay<Fn>::type Fd;
        if (!internal::fn_is_null(_f, 0))
        {
            m_ptr = new internal::fn_holder<Fd, Ret, Args...>(
                re_std::forward<Fn>(_f));
        }
    }

    // ---- assignment -----------------------------------------------------

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Move-assigns, by swapping with a temporary moved from _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @return *this.
     */
    function& operator=(
        function&& _other
    ) noexcept
    {
        function(static_cast<function&&>(_other)).swap(*this);

        return *this;
    }

    /**
     * @brief Empties the wrapper.
     *
     * @return *this.
     */
    function& operator=(
        std::nullptr_t
    ) noexcept
    {
        delete m_ptr;
        m_ptr = 0;

        return *this;
    }

    /**
     * @brief Wraps a new callable, under the callable constructor's rules.
     *
     * @param[in] _f  the callable, forwarded.
     * @return *this.
     */
    template<typename Fn>
    typename enable_if<
        ( !is_same<typename decay<Fn>::type, function>::value &&
          internal::fn_invocable_r<
              Ret, typename decay<Fn>::type, Args...>::value ),
        function&
    >::type operator=(
        Fn&& _f
    )
    {
        function(re_std::forward<Fn>(_f)).swap(*this);

        return *this;
    }

    // ---- destruction ----------------------------------------------------

    /**
     * @brief Destroys the target, if any.
     */
    ~function()
    {
        delete m_ptr;
    }

    // ---- modifiers ------------------------------------------------------

    /**
     * @brief Exchanges the targets of this wrapper and _other, in constant
     *        time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    ) noexcept
    {
        internal::fn_base<Ret, Args...>* const tmp = m_ptr;
        m_ptr        = _other.m_ptr;
        _other.m_ptr = tmp;

        return;
    }

    // ---- observers ------------------------------------------------------

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const noexcept
    {
        return m_ptr != 0;
    }

    /**
     * @brief Tests whether the wrapper holds no target.
     *
     * @note    Not std's: a named test at every standard, as the C++98 form
     *          has, where an explicit operator bool cannot be spelled
     *          (Boost.Function's empty()).
     *
     * @return true when it is empty.
     */
    bool empty() const noexcept
    {
        return m_ptr == 0;
    }

    /**
     * @brief Calls the target with the arguments.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @param[in] _a  the arguments.
     * @return the result, as Ret.
     */
    Ret operator()(
        Args... _a
    ) const
    {
        // an empty wrapper: throw, as std's does, or with exceptions off
        // abort, as std's does then - there is no target and no value
        if (!m_ptr)
        {
        #if RE_STD_HAS_EXCEPTIONS
            throw bad_function_call();
        #else
            std::abort();
        #endif
        }

        return m_ptr->do_call(re_std::forward<Args>(_a)...);
    }

#if RE_STD_HAS_RTTI
    /**
     * @brief Returns the target's type_info; only with RTTI.
     *
     * @return typeid of the target, or typeid(void) when empty.
     */
    const std::type_info& target_type() const noexcept
    {
        return m_ptr ? m_ptr->type_info() : typeid(void);
    }
#endif

    /**
     * @brief Returns the target if it is exactly a Tp, without RTTI: by the
     *        type's identity.
     *
     * @return a pointer to it, or null.
     */
    template<typename Tp>
    Tp* target() noexcept
    {
        if (m_ptr && m_ptr->type_id() == internal::fn_type_id_of<Tp>())
        {
            return static_cast<Tp*>(m_ptr->target_ptr());
        }

        return 0;
    }

    /**
     * @brief Returns the target of a const wrapper if it is exactly a Tp.
     *
     * @return a const pointer to it, or null.
     */
    template<typename Tp>
    const Tp* target() const noexcept
    {
        if (m_ptr && m_ptr->type_id() == internal::fn_type_id_of<Tp>())
        {
            return static_cast<const Tp*>(m_ptr->target_ptr());
        }

        return 0;
    }

private:

    internal::fn_base<Ret, Args...>* m_ptr;
};

// ---- non-member swap ----------------------------------------------------

/**
 * @brief Exchanges two wrappers, by the member swap; found by
 *        argument-dependent lookup.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret,
         typename... Args>
void
swap(
    function<Ret(Args...)>& _a,
    function<Ret(Args...)>& _b
) noexcept
{
    _a.swap(_b);

    return;
}

// ---- null comparisons (deprecated in std since C++20, kept for parity) -

/**
 * @brief Tests whether a wrapper is empty: _f == nullptr.
 *
 * @param[in] _f  the wrapper.
 * @return !_f.
 */
template<typename Ret,
         typename... Args>
bool
operator==(
    const function<Ret(Args...)>& _f,
    std::nullptr_t
) noexcept
{
    return !_f;
}

/**
 * @brief Tests whether a wrapper is empty: nullptr == _f.
 *
 * @param[in] _f  the wrapper.
 * @return !_f.
 */
template<typename Ret,
         typename... Args>
bool
operator==(
    std::nullptr_t,
    const function<Ret(Args...)>& _f
) noexcept
{
    return !_f;
}

/**
 * @brief Tests whether a wrapper holds a target: _f != nullptr.
 *
 * @param[in] _f  the wrapper.
 * @return true when it does.
 */
template<typename Ret,
         typename... Args>
bool
operator!=(
    const function<Ret(Args...)>& _f,
    std::nullptr_t
) noexcept
{
    return static_cast<bool>(_f);
}

/**
 * @brief Tests whether a wrapper holds a target: nullptr != _f.
 *
 * @param[in] _f  the wrapper.
 * @return true when it does.
 */
template<typename Ret,
         typename... Args>
bool
operator!=(
    std::nullptr_t,
    const function<Ret(Args...)>& _f
) noexcept
{
    return static_cast<bool>(_f);
}

}  // re_std

#else  // C++98

// std
#include <cstdlib>   // std::abort, where exceptions are off
#if RE_STD_HAS_RTTI
    // std
    #include <typeinfo>  // std::type_info, for target_type
#endif
// re_std
#include "./bad_function_call.hpp"  // bad_function_call

namespace re_std
{

///////////////////////////////////////////////////////////////////////////////
///                THE C++98 TIER                                           ///
///////////////////////////////////////////////////////////////////////////////
// Below C++11, function is the fixed-arity form Boost.Function used before
// variadic templates: a partial specialisation for each arity from none to
// 6 arguments. Each owns its target through internal::fn98_owner, which
// every arity shares, and calls it through an invoker its constructor
// instantiates for the target's type. The surface is the C++11 tier's,
// less what C++98 cannot spell - moves, construction from and comparison
// with nullptr, and operator bool, which only `explicit` makes safe; empty()
// is the test at every level - so code written to it means the same at
// every level. A target is called with the call syntax, f(args...): a
// function, a function pointer or a function object. A pointer to member,
// which the C++11 tier reaches through invoke, is not taken below C++11.
// Arguments pass as the signature declares them, and a void signature
// discards the target's result.

namespace internal
{

    // fn_type_id / fn_type_id_of
    //   alias: typedef + function: RTTI-free per-type identity, as in the
    // C++11 tier: the address of a distinct static member is unique per
    // `Type`, and target<T>() compares it.
    typedef const void* fn_type_id;

    // fn_type_tag
    //   struct: holds one static char per Type, whose address is that type's
    // identity.
    template<typename Type>
    struct fn_type_tag
    {
        static const char s_id;
    };

    template<typename Type>
    const char fn_type_tag<Type>::s_id = 0;

    /**
     * @brief Returns Type's identity without RTTI (C++98/03): the address of a
     *        static member, one per type.
     *
     * @return the identity.
     */
    template<typename Type>
    fn_type_id
    fn_type_id_of()
    {
        return &fn_type_tag<Type>::s_id;
    }

    // fn98_holder
    //   class: an owned target of any type, behind the operations every
    // arity shares; the call itself is the invoker's.
    class fn98_holder
    {
    public:
        /**
         * @brief Destroys the holder; virtual, as the owner deletes it through
         *        the base.
         */
        virtual
        ~fn98_holder()
        {}

        /**
         * @brief Copies the holder and its target onto the heap.
         *
         * @return the copy.
         */
        virtual
        fn98_holder* clone() const = 0;

        /**
         * @brief Returns the target type's identity.
         *
         * @return the identity.
         */
        virtual
        fn_type_id type_id() const = 0;

        /**
         * @brief Returns the target's address.
         *
         * @return it, as void*.
         */
        virtual
        void* target_ptr() = 0;
#if RE_STD_HAS_RTTI
        /**
         * @brief Returns the target's type_info, where there is RTTI.
         *
         * @return typeid of the target.
         */
        virtual
        const std::type_info& type_info() const = 0;
#endif
    };

    // fn98_target
    //   class: the holder of a target of type Fn.
    template<typename Fn>
    class fn98_target : public fn98_holder
    {
    public:
        /**
         * @brief Makes the holder, storing a copy of _fn.
         *
         * @param[in] _fn  the callable.
         */
        explicit
        fn98_target(
            const Fn& _fn
        )
            : m_fn(_fn)
        {}

        /**
         * @brief Copies the holder and its target onto the heap.
         *
         * @return the copy.
         */
        fn98_holder* clone() const
        {
            return new fn98_target(m_fn);
        }

        /**
         * @brief Returns Fn's identity.
         *
         * @return fn_type_id_of<Fn>().
         */
        fn_type_id type_id() const
        {
            return fn_type_id_of<Fn>();
        }

        /**
         * @brief Returns the target's address.
         *
         * @return it, as void*.
         */
        void* target_ptr()
        {
            return &m_fn;
        }

#if RE_STD_HAS_RTTI
        /**
         * @brief Returns Fn's type_info.
         *
         * @return typeid(Fn).
         */
        const std::type_info& type_info() const
        {
            return typeid(Fn);
        }
#endif

        Fn m_fn;
    };

    // fn98_owner
    //   class: what every arity's function shares: the owned target, its
    // copy, and the observers that need no signature.
    class fn98_owner
    {
    public:
        /**
         * @brief Tests whether the wrapper holds no target.
         *
         * @return true when it is empty.
         */
        bool empty() const
        {
            return (m_held == 0);
        }

#if RE_STD_HAS_RTTI
        /**
         * @brief Returns the target's type_info; only with RTTI.
         *
         * @return typeid of the target, or typeid(void) when empty.
         */
        const std::type_info& target_type() const
        {
            return (m_held) ? m_held->type_info()
                            : typeid(void);
        }
#endif

        /**
         * @brief Returns the target if it is exactly a Tp, without RTTI.
         *
         * @return a pointer to it, or null.
         */
        template<typename Tp>
        Tp* target()
        {
            return ( (m_held) &&
                     (m_held->type_id() == fn_type_id_of<Tp>()) )
                       ? static_cast<Tp*>(m_held->target_ptr())
                       : 0;
        }

        /**
         * @brief Returns the target of a const wrapper if it is exactly a Tp.
         *
         * @return a const pointer to it, or null.
         */
        template<typename Tp>
        const Tp* target() const
        {
            return ( (m_held) &&
                     (m_held->type_id() == fn_type_id_of<Tp>()) )
                       ? static_cast<const Tp*>(m_held->target_ptr())
                       : 0;
        }

    protected:
        /**
         * @brief Makes an owner holding nothing.
         */
        fn98_owner()
            : m_held(0)
        {}

        /**
         * @brief Makes an owner of _held.
         *
         * @param[in] _held  the holder, on the heap, or null.
         */
        explicit
        fn98_owner(
            fn98_holder* _held
        )
            : m_held(_held)
        {}

        /**
         * @brief Copies an owner: its holder cloned.
         *
         * @param[in] _other  the owner to copy.
         */
        fn98_owner(
            const fn98_owner& _other
        )
            : m_held((_other.m_held) ? _other.m_held->clone() : 0)
        {}

        /**
         * @brief Deletes the holder.
         */
        ~fn98_owner()
        {
            delete m_held;
        }

        /**
         * @brief Exchanges the holders of two owners.
         *
         * @param[in,out] _other  the owner to exchange with.
         */
        void swap_held(
            fn98_owner& _other
        )
        {
            fn98_holder* const held = m_held;

            m_held        = _other.m_held;
            _other.m_held = held;

            return;
        }

        /**
         * @brief Does what a call on an empty wrapper does: throws
         *        bad_function_call, as std does, or aborts with exceptions off.
         */
        static
        void m_empty_call()
        {
#if RE_STD_HAS_EXCEPTIONS
            throw bad_function_call();
#else
            std::abort();
#endif

            return;
        }

        fn98_holder* m_held;

    private:
        /**
         * @brief Declared and not defined: each arity's function assigns, by
         *        copy and swap.
         *
         * @return never returns; not defined.
         */
        fn98_owner& operator=(
            const fn98_owner&
        );
    };

    // fn98_invoke
    //   struct: the invokers of a target of type Fn, one an arity: each
    // casts the holder back to its target and calls it, returning the
    // result as Ret. The void specialisation discards the result, which
    // C++98 forbids a void function to return.
    template<typename Fn,
             typename Ret>
    struct fn98_invoke
    {
        /**
         * @brief Calls the target in _held with no arguments.
         *
         * @param[in] _held  the holder, as its base.
         * @pre    _held holds an fn98_target<Fn>.
         * @return the result, as Ret.
         */
        static
        Ret call0(
            fn98_holder* _held
        )
        {
            return static_cast<fn98_target<Fn>*>(_held)->m_fn();
        }

        /**
         * @brief Calls the target in _held with its 1 argument.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @pre    _held holds an fn98_target<Fn>.
         * @return the result, as Ret.
         */
        template<typename A1>
        static
        Ret call1(
            fn98_holder* _held,
            A1           _a1
        )
        {
            return static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1);
        }

        /**
         * @brief Calls the target in _held with its 2 arguments.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @pre    _held holds an fn98_target<Fn>.
         * @return the result, as Ret.
         */
        template<typename A1,
                 typename A2>
        static
        Ret call2(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2
        )
        {
            return static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                              _a2);
        }

        /**
         * @brief Calls the target in _held with its 3 arguments.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @pre    _held holds an fn98_target<Fn>.
         * @return the result, as Ret.
         */
        template<typename A1,
                 typename A2,
                 typename A3>
        static
        Ret call3(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3
        )
        {
            return static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                              _a2,
                                                              _a3);
        }

        /**
         * @brief Calls the target in _held with its 4 arguments.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @param[in] _a4    argument 4.
         * @pre    _held holds an fn98_target<Fn>.
         * @return the result, as Ret.
         */
        template<typename A1,
                 typename A2,
                 typename A3,
                 typename A4>
        static
        Ret call4(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3,
            A4           _a4
        )
        {
            return static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                              _a2,
                                                              _a3,
                                                              _a4);
        }

        /**
         * @brief Calls the target in _held with its 5 arguments.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @param[in] _a4    argument 4.
         * @param[in] _a5    argument 5.
         * @pre    _held holds an fn98_target<Fn>.
         * @return the result, as Ret.
         */
        template<typename A1,
                 typename A2,
                 typename A3,
                 typename A4,
                 typename A5>
        static
        Ret call5(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3,
            A4           _a4,
            A5           _a5
        )
        {
            return static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                              _a2,
                                                              _a3,
                                                              _a4,
                                                              _a5);
        }

        /**
         * @brief Calls the target in _held with its 6 arguments.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @param[in] _a4    argument 4.
         * @param[in] _a5    argument 5.
         * @param[in] _a6    argument 6.
         * @pre    _held holds an fn98_target<Fn>.
         * @return the result, as Ret.
         */
        template<typename A1,
                 typename A2,
                 typename A3,
                 typename A4,
                 typename A5,
                 typename A6>
        static
        Ret call6(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3,
            A4           _a4,
            A5           _a5,
            A6           _a6
        )
        {
            return static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                              _a2,
                                                              _a3,
                                                              _a4,
                                                              _a5,
                                                              _a6);
        }
    };

    // fn98_invoke<Fn, void>
    //   trait: the C++98 invokers for a void return: each calls the target and
    // discards its result.
    template<typename Fn>
    struct fn98_invoke<Fn, void>
    {
        /**
         * @brief Calls the target in _held with no arguments and discards the
         *        result: Ret is void.
         *
         * @param[in] _held  the holder, as its base.
         * @pre    _held holds an fn98_target<Fn>.
         */
        static
        void call0(
            fn98_holder* _held
        )
        {
            static_cast<fn98_target<Fn>*>(_held)->m_fn();

            return;
        }

        /**
         * @brief Calls the target in _held with its 1 argument and discards the
         *        result: Ret is void.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @pre    _held holds an fn98_target<Fn>.
         */
        template<typename A1>
        static
        void call1(
            fn98_holder* _held,
            A1           _a1
        )
        {
            static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1);

            return;
        }

        /**
         * @brief Calls the target in _held with its 2 arguments and discards
         *        the result: Ret is void.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @pre    _held holds an fn98_target<Fn>.
         */
        template<typename A1,
                 typename A2>
        static
        void call2(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2
        )
        {
            static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                       _a2);

            return;
        }

        /**
         * @brief Calls the target in _held with its 3 arguments and discards
         *        the result: Ret is void.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @pre    _held holds an fn98_target<Fn>.
         */
        template<typename A1,
                 typename A2,
                 typename A3>
        static
        void call3(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3
        )
        {
            static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                       _a2,
                                                       _a3);

            return;
        }

        /**
         * @brief Calls the target in _held with its 4 arguments and discards
         *        the result: Ret is void.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @param[in] _a4    argument 4.
         * @pre    _held holds an fn98_target<Fn>.
         */
        template<typename A1,
                 typename A2,
                 typename A3,
                 typename A4>
        static
        void call4(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3,
            A4           _a4
        )
        {
            static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                       _a2,
                                                       _a3,
                                                       _a4);

            return;
        }

        /**
         * @brief Calls the target in _held with its 5 arguments and discards
         *        the result: Ret is void.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @param[in] _a4    argument 4.
         * @param[in] _a5    argument 5.
         * @pre    _held holds an fn98_target<Fn>.
         */
        template<typename A1,
                 typename A2,
                 typename A3,
                 typename A4,
                 typename A5>
        static
        void call5(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3,
            A4           _a4,
            A5           _a5
        )
        {
            static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                       _a2,
                                                       _a3,
                                                       _a4,
                                                       _a5);

            return;
        }

        /**
         * @brief Calls the target in _held with its 6 arguments and discards
         *        the result: Ret is void.
         *
         * @param[in] _held  the holder, as its base.
         * @param[in] _a1    argument 1.
         * @param[in] _a2    argument 2.
         * @param[in] _a3    argument 3.
         * @param[in] _a4    argument 4.
         * @param[in] _a5    argument 5.
         * @param[in] _a6    argument 6.
         * @pre    _held holds an fn98_target<Fn>.
         */
        template<typename A1,
                 typename A2,
                 typename A3,
                 typename A4,
                 typename A5,
                 typename A6>
        static
        void call6(
            fn98_holder* _held,
            A1           _a1,
            A2           _a2,
            A3           _a3,
            A4           _a4,
            A5           _a5,
            A6           _a6
        )
        {
            static_cast<fn98_target<Fn>*>(_held)->m_fn(_a1,
                                                       _a2,
                                                       _a3,
                                                       _a4,
                                                       _a5,
                                                       _a6);

            return;
        }
    };

}  // internal

// function
//   class: primary template, intentionally undefined. Below C++11 only a
// function type of up to 6 parameters, R(A1, ...), names a wrapper.
template<typename Signature>
class function;

// function<Ret()>
//   class: an owning wrapper for any copyable target callable with 0
// arguments (C++98).
template<typename Ret>
class function<Ret()> : private internal::fn98_owner
{
public:
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;

    using internal::fn98_owner::empty;
    using internal::fn98_owner::target;
#if RE_STD_HAS_RTTI
    using internal::fn98_owner::target_type;
#endif

    /**
     * @brief Makes an empty function<Ret()> (C++98/03).
     */
    function()
        : internal::fn98_owner(),
          m_invoke(0)
    {}

    /**
     * @brief Copies the wrapper: its target cloned.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : internal::fn98_owner(_other),
          m_invoke(_other.m_invoke)
    {}

    /**
     * @brief Wraps a copy of _fn, which must be callable as Ret().
     *
     * @param[in] _fn  the callable.
     */
    template<typename Fn>
    function(
        Fn _fn
    )
        : internal::fn98_owner(new internal::fn98_target<Fn>(_fn)),
          m_invoke(&internal::fn98_invoke<Fn, Ret>::call0)
    {}

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Wraps a copy of _fn instead.
     *
     * @param[in] _fn  the callable.
     * @return *this.
     */
    template<typename Fn>
    function& operator=(
        Fn _fn
    )
    {
        function(_fn).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges the targets and their invokers, in constant time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    )
    {
        const invoker_type invoke = m_invoke;

        swap_held(_other);
        m_invoke        = _other.m_invoke;
        _other.m_invoke = invoke;

        return;
    }

    /**
     * @brief Calls the target.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @return the result, as Ret.
     */
    Ret operator()() const
    {
        // an empty wrapper has nothing to call
        if (!m_held)
        {
            m_empty_call();
        }

        return m_invoke(m_held);
    }

private:
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Ret (*invoker_type)(internal::fn98_holder*);

    invoker_type m_invoke;
};

/**
 * @brief Exchanges two function<Ret()>, by the member swap.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret>
void
swap(
    function<Ret()>& _a,
    function<Ret()>& _b
)
{
    _a.swap(_b);

    return;
}

// function<Ret(A1)>
//   class: an owning wrapper for any copyable target callable with 1
// argument (C++98).
template<typename Ret,
         typename A1>
class function<Ret(A1)> : private internal::fn98_owner
{
public:
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;

    using internal::fn98_owner::empty;
    using internal::fn98_owner::target;
#if RE_STD_HAS_RTTI
    using internal::fn98_owner::target_type;
#endif

    /**
     * @brief Makes an empty function<Ret(A1)> (C++98/03).
     */
    function()
        : internal::fn98_owner(),
          m_invoke(0)
    {}

    /**
     * @brief Copies the wrapper: its target cloned.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : internal::fn98_owner(_other),
          m_invoke(_other.m_invoke)
    {}

    /**
     * @brief Wraps a copy of _fn, which must be callable as Ret(A1).
     *
     * @param[in] _fn  the callable.
     */
    template<typename Fn>
    function(
        Fn _fn
    )
        : internal::fn98_owner(new internal::fn98_target<Fn>(_fn)),
          m_invoke(&internal::fn98_invoke<Fn, Ret>::template call1<A1>)
    {}

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Wraps a copy of _fn instead.
     *
     * @param[in] _fn  the callable.
     * @return *this.
     */
    template<typename Fn>
    function& operator=(
        Fn _fn
    )
    {
        function(_fn).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges the targets and their invokers, in constant time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    )
    {
        const invoker_type invoke = m_invoke;

        swap_held(_other);
        m_invoke        = _other.m_invoke;
        _other.m_invoke = invoke;

        return;
    }

    /**
     * @brief Calls the target with the arguments.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @param[in] _a1  argument 1.
     * @return the result, as Ret.
     */
    Ret operator()(
        A1 _a1
    ) const
    {
        // an empty wrapper has nothing to call
        if (!m_held)
        {
            m_empty_call();
        }

        return m_invoke(m_held,
                        _a1);
    }

private:
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Ret (*invoker_type)(internal::fn98_holder*, A1);

    invoker_type m_invoke;
};

/**
 * @brief Exchanges two function<Ret(A1)>, by the member swap.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret,
         typename A1>
void
swap(
    function<Ret(A1)>& _a,
    function<Ret(A1)>& _b
)
{
    _a.swap(_b);

    return;
}

// function<Ret(A1, A2)>
//   class: an owning wrapper for any copyable target callable with 2
// arguments (C++98).
template<typename Ret,
         typename A1,
         typename A2>
class function<Ret(A1, A2)> : private internal::fn98_owner
{
public:
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;

    using internal::fn98_owner::empty;
    using internal::fn98_owner::target;
#if RE_STD_HAS_RTTI
    using internal::fn98_owner::target_type;
#endif

    /**
     * @brief Makes an empty function<Ret(A1, A2)> (C++98/03).
     */
    function()
        : internal::fn98_owner(),
          m_invoke(0)
    {}

    /**
     * @brief Copies the wrapper: its target cloned.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : internal::fn98_owner(_other),
          m_invoke(_other.m_invoke)
    {}

    /**
     * @brief Wraps a copy of _fn, which must be callable as Ret(A1, A2).
     *
     * @param[in] _fn  the callable.
     */
    template<typename Fn>
    function(
        Fn _fn
    )
        : internal::fn98_owner(new internal::fn98_target<Fn>(_fn)),
          m_invoke(&internal::fn98_invoke<Fn, Ret>::template call2<A1, A2>)
    {}

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Wraps a copy of _fn instead.
     *
     * @param[in] _fn  the callable.
     * @return *this.
     */
    template<typename Fn>
    function& operator=(
        Fn _fn
    )
    {
        function(_fn).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges the targets and their invokers, in constant time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    )
    {
        const invoker_type invoke = m_invoke;

        swap_held(_other);
        m_invoke        = _other.m_invoke;
        _other.m_invoke = invoke;

        return;
    }

    /**
     * @brief Calls the target with the arguments.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @param[in] _a1  argument 1.
     * @param[in] _a2  argument 2.
     * @return the result, as Ret.
     */
    Ret operator()(
        A1 _a1,
        A2 _a2
    ) const
    {
        // an empty wrapper has nothing to call
        if (!m_held)
        {
            m_empty_call();
        }

        return m_invoke(m_held,
                        _a1,
                        _a2);
    }

private:
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Ret (*invoker_type)(internal::fn98_holder*, A1, A2);

    invoker_type m_invoke;
};

/**
 * @brief Exchanges two function<Ret(A1, A2)>, by the member swap.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret,
         typename A1,
         typename A2>
void
swap(
    function<Ret(A1, A2)>& _a,
    function<Ret(A1, A2)>& _b
)
{
    _a.swap(_b);

    return;
}

// function<Ret(A1, A2, A3)>
//   class: an owning wrapper for any copyable target callable with 3
// arguments (C++98).
template<typename Ret,
         typename A1,
         typename A2,
         typename A3>
class function<Ret(A1, A2, A3)> : private internal::fn98_owner
{
public:
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;

    using internal::fn98_owner::empty;
    using internal::fn98_owner::target;
#if RE_STD_HAS_RTTI
    using internal::fn98_owner::target_type;
#endif

    /**
     * @brief Makes an empty function<Ret(A1, A2, A3)> (C++98/03).
     */
    function()
        : internal::fn98_owner(),
          m_invoke(0)
    {}

    /**
     * @brief Copies the wrapper: its target cloned.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : internal::fn98_owner(_other),
          m_invoke(_other.m_invoke)
    {}

    /**
     * @brief Wraps a copy of _fn, which must be callable as Ret(A1, A2, A3).
     *
     * @param[in] _fn  the callable.
     */
    template<typename Fn>
    function(
        Fn _fn
    )
        : internal::fn98_owner(new internal::fn98_target<Fn>(_fn)),
          m_invoke(&internal::fn98_invoke<Fn, Ret>::template call3<A1, A2, A3>)
    {}

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Wraps a copy of _fn instead.
     *
     * @param[in] _fn  the callable.
     * @return *this.
     */
    template<typename Fn>
    function& operator=(
        Fn _fn
    )
    {
        function(_fn).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges the targets and their invokers, in constant time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    )
    {
        const invoker_type invoke = m_invoke;

        swap_held(_other);
        m_invoke        = _other.m_invoke;
        _other.m_invoke = invoke;

        return;
    }

    /**
     * @brief Calls the target with the arguments.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @param[in] _a1  argument 1.
     * @param[in] _a2  argument 2.
     * @param[in] _a3  argument 3.
     * @return the result, as Ret.
     */
    Ret operator()(
        A1 _a1,
        A2 _a2,
        A3 _a3
    ) const
    {
        // an empty wrapper has nothing to call
        if (!m_held)
        {
            m_empty_call();
        }

        return m_invoke(m_held,
                        _a1,
                        _a2,
                        _a3);
    }

private:
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Ret (*invoker_type)(internal::fn98_holder*, A1, A2, A3);

    invoker_type m_invoke;
};

/**
 * @brief Exchanges two function<Ret(A1, A2, A3)>, by the member swap.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret,
         typename A1,
         typename A2,
         typename A3>
void
swap(
    function<Ret(A1, A2, A3)>& _a,
    function<Ret(A1, A2, A3)>& _b
)
{
    _a.swap(_b);

    return;
}

// function<Ret(A1, A2, A3, A4)>
//   class: an owning wrapper for any copyable target callable with 4
// arguments (C++98).
template<typename Ret,
         typename A1,
         typename A2,
         typename A3,
         typename A4>
class function<Ret(A1, A2, A3, A4)> : private internal::fn98_owner
{
public:
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;

    using internal::fn98_owner::empty;
    using internal::fn98_owner::target;
#if RE_STD_HAS_RTTI
    using internal::fn98_owner::target_type;
#endif

    /**
     * @brief Makes an empty function<Ret(A1, A2, A3, A4)> (C++98/03).
     */
    function()
        : internal::fn98_owner(),
          m_invoke(0)
    {}

    /**
     * @brief Copies the wrapper: its target cloned.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : internal::fn98_owner(_other),
          m_invoke(_other.m_invoke)
    {}

    /**
     * @brief Wraps a copy of _fn, which must be callable as Ret(A1, A2, A3,
     *        A4).
     *
     * @param[in] _fn  the callable.
     */
    template<typename Fn>
    function(
        Fn _fn
    )
        : internal::fn98_owner(new internal::fn98_target<Fn>(_fn)),
          m_invoke(&internal::fn98_invoke<Fn, Ret>::template call4<A1,
                                                                   A2,
                                                                   A3,
                                                                   A4>)
    {}

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Wraps a copy of _fn instead.
     *
     * @param[in] _fn  the callable.
     * @return *this.
     */
    template<typename Fn>
    function& operator=(
        Fn _fn
    )
    {
        function(_fn).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges the targets and their invokers, in constant time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    )
    {
        const invoker_type invoke = m_invoke;

        swap_held(_other);
        m_invoke        = _other.m_invoke;
        _other.m_invoke = invoke;

        return;
    }

    /**
     * @brief Calls the target with the arguments.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @param[in] _a1  argument 1.
     * @param[in] _a2  argument 2.
     * @param[in] _a3  argument 3.
     * @param[in] _a4  argument 4.
     * @return the result, as Ret.
     */
    Ret operator()(
        A1 _a1,
        A2 _a2,
        A3 _a3,
        A4 _a4
    ) const
    {
        // an empty wrapper has nothing to call
        if (!m_held)
        {
            m_empty_call();
        }

        return m_invoke(m_held,
                        _a1,
                        _a2,
                        _a3,
                        _a4);
    }

private:
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Ret (*invoker_type)(internal::fn98_holder*, A1, A2, A3, A4);

    invoker_type m_invoke;
};

/**
 * @brief Exchanges two function<Ret(A1, A2, A3, A4)>, by the member swap.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret,
         typename A1,
         typename A2,
         typename A3,
         typename A4>
void
swap(
    function<Ret(A1, A2, A3, A4)>& _a,
    function<Ret(A1, A2, A3, A4)>& _b
)
{
    _a.swap(_b);

    return;
}

// function<Ret(A1, A2, A3, A4, A5)>
//   class: an owning wrapper for any copyable target callable with 5
// arguments (C++98).
template<typename Ret,
         typename A1,
         typename A2,
         typename A3,
         typename A4,
         typename A5>
class function<Ret(A1, A2, A3, A4, A5)> : private internal::fn98_owner
{
public:
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;

    using internal::fn98_owner::empty;
    using internal::fn98_owner::target;
#if RE_STD_HAS_RTTI
    using internal::fn98_owner::target_type;
#endif

    /**
     * @brief Makes an empty function<Ret(A1, A2, A3, A4, A5)> (C++98/03).
     */
    function()
        : internal::fn98_owner(),
          m_invoke(0)
    {}

    /**
     * @brief Copies the wrapper: its target cloned.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : internal::fn98_owner(_other),
          m_invoke(_other.m_invoke)
    {}

    /**
     * @brief Wraps a copy of _fn, which must be callable as Ret(A1, A2, A3, A4,
     *        A5).
     *
     * @param[in] _fn  the callable.
     */
    template<typename Fn>
    function(
        Fn _fn
    )
        : internal::fn98_owner(new internal::fn98_target<Fn>(_fn)),
          m_invoke(&internal::fn98_invoke<Fn, Ret>::template call5<A1,
                                                                   A2,
                                                                   A3,
                                                                   A4,
                                                                   A5>)
    {}

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Wraps a copy of _fn instead.
     *
     * @param[in] _fn  the callable.
     * @return *this.
     */
    template<typename Fn>
    function& operator=(
        Fn _fn
    )
    {
        function(_fn).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges the targets and their invokers, in constant time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    )
    {
        const invoker_type invoke = m_invoke;

        swap_held(_other);
        m_invoke        = _other.m_invoke;
        _other.m_invoke = invoke;

        return;
    }

    /**
     * @brief Calls the target with the arguments.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @param[in] _a1  argument 1.
     * @param[in] _a2  argument 2.
     * @param[in] _a3  argument 3.
     * @param[in] _a4  argument 4.
     * @param[in] _a5  argument 5.
     * @return the result, as Ret.
     */
    Ret operator()(
        A1 _a1,
        A2 _a2,
        A3 _a3,
        A4 _a4,
        A5 _a5
    ) const
    {
        // an empty wrapper has nothing to call
        if (!m_held)
        {
            m_empty_call();
        }

        return m_invoke(m_held,
                        _a1,
                        _a2,
                        _a3,
                        _a4,
                        _a5);
    }

private:
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Ret (*invoker_type)(internal::fn98_holder*, A1, A2, A3, A4, A5);

    invoker_type m_invoke;
};

/**
 * @brief Exchanges two function<Ret(A1, A2, A3, A4, A5)>, by the member swap.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret,
         typename A1,
         typename A2,
         typename A3,
         typename A4,
         typename A5>
void
swap(
    function<Ret(A1, A2, A3, A4, A5)>& _a,
    function<Ret(A1, A2, A3, A4, A5)>& _b
)
{
    _a.swap(_b);

    return;
}

// function<Ret(A1, A2, A3, A4, A5, A6)>
//   class: an owning wrapper for any copyable target callable with 6
// arguments (C++98).
template<typename Ret,
         typename A1,
         typename A2,
         typename A3,
         typename A4,
         typename A5,
         typename A6>
class function<Ret(A1, A2, A3, A4, A5, A6)> : private internal::fn98_owner
{
public:
    // result_type
    //   type: the return type of the signature.
    typedef Ret result_type;

    using internal::fn98_owner::empty;
    using internal::fn98_owner::target;
#if RE_STD_HAS_RTTI
    using internal::fn98_owner::target_type;
#endif

    /**
     * @brief Makes an empty function<Ret(A1, A2, A3, A4, A5, A6)> (C++98/03).
     */
    function()
        : internal::fn98_owner(),
          m_invoke(0)
    {}

    /**
     * @brief Copies the wrapper: its target cloned.
     *
     * @param[in] _other  the wrapper to copy.
     */
    function(
        const function& _other
    )
        : internal::fn98_owner(_other),
          m_invoke(_other.m_invoke)
    {}

    /**
     * @brief Wraps a copy of _fn, which must be callable as Ret(A1, A2, A3, A4,
     *        A5, A6).
     *
     * @param[in] _fn  the callable.
     */
    template<typename Fn>
    function(
        Fn _fn
    )
        : internal::fn98_owner(new internal::fn98_target<Fn>(_fn)),
          m_invoke(&internal::fn98_invoke<Fn, Ret>::template call6<A1,
                                                                   A2,
                                                                   A3,
                                                                   A4,
                                                                   A5,
                                                                   A6>)
    {}

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the wrapper to copy.
     * @return *this.
     */
    function& operator=(
        const function& _other
    )
    {
        function(_other).swap(*this);

        return *this;
    }

    /**
     * @brief Wraps a copy of _fn instead.
     *
     * @param[in] _fn  the callable.
     * @return *this.
     */
    template<typename Fn>
    function& operator=(
        Fn _fn
    )
    {
        function(_fn).swap(*this);

        return *this;
    }

    /**
     * @brief Exchanges the targets and their invokers, in constant time.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        function& _other
    )
    {
        const invoker_type invoke = m_invoke;

        swap_held(_other);
        m_invoke        = _other.m_invoke;
        _other.m_invoke = invoke;

        return;
    }

    /**
     * @brief Calls the target with the arguments.
     *
     * @warning Throws bad_function_call when empty, as std does; with
     *          exceptions off it aborts.
     *
     * @param[in] _a1  argument 1.
     * @param[in] _a2  argument 2.
     * @param[in] _a3  argument 3.
     * @param[in] _a4  argument 4.
     * @param[in] _a5  argument 5.
     * @param[in] _a6  argument 6.
     * @return the result, as Ret.
     */
    Ret operator()(
        A1 _a1,
        A2 _a2,
        A3 _a3,
        A4 _a4,
        A5 _a5,
        A6 _a6
    ) const
    {
        // an empty wrapper has nothing to call
        if (!m_held)
        {
            m_empty_call();
        }

        return m_invoke(m_held,
                        _a1,
                        _a2,
                        _a3,
                        _a4,
                        _a5,
                        _a6);
    }

private:
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Ret (*invoker_type)(internal::fn98_holder*, A1, A2, A3, A4, A5, A6);

    invoker_type m_invoke;
};

/**
 * @brief Exchanges two function<Ret(A1, A2, A3, A4, A5, A6)>, by the member
 *        swap.
 *
 * @param[in,out] _a  the first.
 * @param[in,out] _b  the second.
 */
template<typename Ret,
         typename A1,
         typename A2,
         typename A3,
         typename A4,
         typename A5,
         typename A6>
void
swap(
    function<Ret(A1, A2, A3, A4, A5, A6)>& _a,
    function<Ret(A1, A2, A3, A4, A5, A6)>& _b
)
{
    _a.swap(_b);

    return;
}

}  // re_std

#endif // variadic templates + rvalue references


#endif  // RE_STD_FUNCTIONAL_FUNCTION_HPP

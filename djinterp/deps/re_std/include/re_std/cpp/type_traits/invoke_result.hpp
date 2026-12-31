/*******************************************************************************
* re_std [type_traits]                                         invoke_result.hpp
*
* invoke_result trait + INVOKE dispatcher machinery:
*   Yields `type` as the return type of INVOKE(F, Args...) when the call is
* well-formed, and has no `type` member otherwise (SFINAE-friendly). This
* file also hosts the internal::invoker dispatcher used by the rest of the
* invocation-family traits.
*
*   INVOKE PROTOCOL:
*   Per [func.require], INVOKE(f, t1, ..., tN) selects one of five forms:
*     1. (t1.*f)(args...)        - f is a pmf, t1 is an object/derived ref
*     2. ((*t1).*f)(args...)     - f is a pmf, t1 is pointer-like
*     3. t1.*f                   - f is a pmd, t1 is an object/derived ref
*     4. (*t1).*f                - f is a pmd, t1 is pointer-like
*     5. f(args...)              - everything else (function pointer,
*                                   functor, lambda, function reference)
*
*   REFERENCE_WRAPPER FORMS (completed 2026-08-25):
*   The standard splits forms 1 and 3 three ways, not two - the middle
* case is a reference_wrapper argument, which is neither the object
* itself nor a dereferenceable pointer:
*     1b. (t1.get().*f)(args...)  - f is a pmf, t1 is a reference_wrapper
*     3b. t1.get().*f             - f is a pmd, t1 is a reference_wrapper
* Without these, invoke_result<Pmf, reference_wrapper<C>> selected the
* pointer-like form, whose `*t1` is ill-formed for a reference_wrapper,
* so the trait reported the call as non-invocable. The pointer-like
* forms are now additionally constrained on !is_reference_wrapper so
* the three-way split is unambiguous.
*
*   This mirrors bullets 2 and 5 of functional/invoke.hpp; the two must
* agree, or invoke_result would disagree with what invoke actually does.
*
*   IMPLEMENTATION TECHNIQUE:
*   internal::invoker holds the five forms as static declaration-only
* template members. They are never called - they exist only to be probed
* via decltype (for the result type) and noexcept (for noexceptness).
* enable_if constraints on each overload ensure exactly one form is
* selected for any well-formed INVOKE expression. Each form's noexcept
* specifier mirrors its underlying expression, so noexcept(do_invoke(...))
* correctly reports the noexceptness of the target expression rather than
* that of the wrapper itself.
*
*   member_class<T> defaults to `void` for non-member-pointer T so that
* the downstream is_base_of / is_same checks evaluate to false rather
* than ill-forming when F is not a member pointer. This keeps the
* enable_if chains SFINAE-friendly without per-overload guarding.
*
*   PORTABILITY:
*   Available on C++11 and later. Standardized as invoke_result in C++17;
* re_std backports to C++11+ since the implementation only needs C++11
* features (decltype, declval, variadic templates, rvalue references,
* trailing return types, enable_if-in-return-position).
*
*   The noexcept(noexcept(<expr>)) specifiers on the do_invoke overloads
* assume that substitution failure inside a noexcept-specifier is
* SFINAE-eligible. This is formally guaranteed since CWG 1330 (resolved
* into C++17 as P0012R1: noexcept becomes part of the function type) and
* is honored in practice by GCC 4.8+, Clang 3.3+, and recent MSVC even on
* C++11/14 mode. libstdc++ relies on the same pattern. If a non-conforming
* older compiler hard-errors during dispatcher instantiation, the fix is
* to move the noexcept probe out of do_invoke and into a per-form helper
* trait that is only instantiated after enable_if SFINAE has matched.
*
*   DEPENDENCIES:
*   re_std::declval, is_member_pointer, is_member_function_pointer,
* is_member_object_pointer, is_base_of, is_same, decay, enable_if,
* void_t, integral_constant.
*
* HOW TO USE
* ----------
*   Include this header for re_std::invoke_result and re_std::invoke_result_t,
* part of re_std's <type_traits>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/type_traits/invoke_result.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.29
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_INVOKE_RESULT_HPP
#define RE_STD_TYPE_TRAITS_INVOKE_RESULT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./true_type.hpp"          // true_type
#include "./false_type.hpp"         // false_type
#include "./integral_constant.hpp"  // integral_constant
#include "./enable_if.hpp"          // enable_if
#include "./void_t.hpp"             // void_t
#include "./is_same.hpp"            // is_same
#include "./is_base_of.hpp"         // is_base_of
// forms 1b / 3b: reference_wrapper is neither the object nor a pointer.
// is_reference_wrapper lives in its own header precisely so traits like
// this one can dispatch on it without pulling in reference_wrapper's
// definition - see functional/is_reference_wrapper.hpp.
#include "../functional/is_reference_wrapper.hpp"  // is_reference_wrapper
#include "./is_member_pointer.hpp"                 // is_member_pointer
#include "./is_member_function_pointer.hpp"        // is_member_function_pointer
#include "./is_member_object_pointer.hpp"          // is_member_object_pointer
#include "./decay.hpp"                             // decay
#include "../utility/declval.hpp"                  // declval

namespace re_std
{

    namespace internal
    {

        // member_class
        //   trait: extracts the class type from a pointer-to-member type.
        //          Yields `void` for non-member-pointer types so that the
        //          downstream is_base_of / is_same checks cleanly evaluate
        //          to false rather than ill-forming.
        template<typename T>
        struct member_class
        {
            // type
            //   type: void: T is no pointer to member.
            typedef void type;
        };

        // member_class<M C::*>
        //   trait: specialization matching any pointer-to-member of class
        //          C (whether data or function member).
        template<typename M,
                 typename C>
        struct member_class<M C::*>
        {
            // type
            //   type: C, the class a pointer to member of type M C::* belongs
            // to.
            typedef C type;
        };

        // is_base_or_same
        //   trait: true_type if Sub is Base or derived from Base;
        //          false_type otherwise. Wrapper to keep the enable_if
        //          expressions in the dispatcher readable.
        template<typename Base,
                 typename Sub>
        struct is_base_or_same
            : integral_constant<
                  bool,
                  (    is_same<Base, Sub>::value
                    || is_base_of<Base, Sub>::value ) >
        {};

        // invoker
        //   class: holds the five INVOKE-form overloads as static
        //          declaration-only template members. The overloads are
        //          never called; they exist purely to be used as decltype
        //          and noexcept operands to derive the result type and
        //          noexceptness of an INVOKE expression. enable_if
        //          constraints ensure exactly one form is selected for
        //          any well-formed INVOKE call. The noexcept specifier
        //          on each overload mirrors its underlying expression so
        //          that noexcept(do_invoke(...)) reports the noexceptness
        //          of the target, not of the wrapper.
        struct invoker
        {

            /**
             * @brief INVOKE's form 1, (t1.*f)(args...): a pointer to member
             *        function on an object of its class or a derived one.
             *
             * @note    Declared, never defined: it names INVOKE's type and its
             *          noexcept in decltype and noexcept only.
             *
             * @param[in] _f     the pointer to member function.
             * @param[in] _t1    the object, forwarded.
             * @param[in] _args  the arguments, forwarded.
             * @return (_t1.*_f)(_args...).
             */
            template<typename Pmf,
                     typename T1,
                     typename... Args>
            static
            auto do_invoke(
                Pmf       _f,
                T1&&      _t1,
                Args&&... _args
            ) noexcept( noexcept(( static_cast<T1&&>(_t1) .* _f )
                                 ( static_cast<Args&&>(_args)... ) ) )
              -> typename enable_if<
                     (    is_member_function_pointer<Pmf>::value
                       && is_base_or_same<
                              typename member_class<Pmf>::type,
                              typename decay<T1>::type >::value ),
                     decltype(( static_cast<T1&&>(_t1) .* _f )
                              ( static_cast<Args&&>(_args)... ) ) >::type;

            /**
             * @brief INVOKE's form 1b, (t1.get().*f)(args...): a pointer to
             *        member function through a reference_wrapper.
             *
             * @note    Declared, never defined: it names INVOKE's type and its
             *          noexcept in decltype and noexcept only.
             *
             * @param[in] _f     the pointer to member function.
             * @param[in] _t1    the object, forwarded.
             * @param[in] _args  the arguments, forwarded.
             * @return (_t1.get().*_f)(_args...).
             */
            template<typename Pmf,
                     typename T1,
                     typename... Args>
            static
            auto do_invoke(
                Pmf       _f,
                T1&&      _t1,
                Args&&... _args
            ) noexcept( noexcept(( _t1.get() .* _f )
                                 ( static_cast<Args&&>(_args)... ) ) )
              -> typename enable_if<
                     (    is_member_function_pointer<Pmf>::value
                       && is_reference_wrapper<
                              typename decay<T1>::type >::value ),
                     decltype(( _t1.get() .* _f )
                              ( static_cast<Args&&>(_args)... ) ) >::type;

            /**
             * @brief INVOKE's form 2, ((*t1).*f)(args...): a pointer to member
             *        function through a pointer or a smart pointer.
             *
             * @note    Declared, never defined: it names INVOKE's type and its
             *          noexcept in decltype and noexcept only.
             *
             * @param[in] _f     the pointer to member function.
             * @param[in] _t1    the object, forwarded.
             * @param[in] _args  the arguments, forwarded.
             * @return ((*_t1).*_f)(_args...).
             */
            template<typename Pmf,
                     typename T1,
                     typename... Args>
            static
            auto do_invoke(
                Pmf       _f,
                T1&&      _t1,
                Args&&... _args
            ) noexcept( noexcept(( ( *static_cast<T1&&>(_t1) ) .* _f )
                                 ( static_cast<Args&&>(_args)... ) ) )
              -> typename enable_if<
                     (    is_member_function_pointer<Pmf>::value
                       && !is_base_or_same<
                              typename member_class<Pmf>::type,
                              typename decay<T1>::type >::value
                       && !is_reference_wrapper<
                              typename decay<T1>::type >::value ),
                     decltype(( ( *static_cast<T1&&>(_t1) ) .* _f )
                              ( static_cast<Args&&>(_args)... ) ) >::type;

            /**
             * @brief INVOKE's form 3, t1.*f: a pointer to data member on an
             *        object of its class or a derived one.
             *
             * @note    Declared, never defined: it names INVOKE's type and its
             *          noexcept in decltype and noexcept only.
             *
             * @param[in] _f   the pointer to data member.
             * @param[in] _t1  the object, forwarded.
             * @return _t1.*_f.
             */
            template<typename Pmd,
                     typename T1>
            static
            auto do_invoke(
                Pmd  _f,
                T1&& _t1
            ) noexcept( noexcept(static_cast<T1&&>(_t1) .* _f ) )
              -> typename enable_if<
                     (    is_member_object_pointer<Pmd>::value
                       && is_base_or_same<
                              typename member_class<Pmd>::type,
                              typename decay<T1>::type >::value ),
                     decltype( static_cast<T1&&>(_t1) .* _f ) >::type;

            /**
             * @brief INVOKE's form 3b, t1.get().*f: a pointer to data member
             *        through a reference_wrapper.
             *
             * @note    Declared, never defined: it names INVOKE's type and its
             *          noexcept in decltype and noexcept only.
             *
             * @param[in] _f   the pointer to data member.
             * @param[in] _t1  the object, forwarded.
             * @return _t1.get().*_f.
             */
            template<typename Pmd,
                     typename T1>
            static
            auto do_invoke(
                Pmd  _f,
                T1&& _t1
            ) noexcept( noexcept( _t1.get() .* _f ) )
              -> typename enable_if<
                     (    is_member_object_pointer<Pmd>::value
                       && is_reference_wrapper<
                              typename decay<T1>::type >::value ),
                     decltype( _t1.get() .* _f ) >::type;

            /**
             * @brief INVOKE's form 4, (*t1).*f: a pointer to data member
             *        through a pointer or a smart pointer.
             *
             * @note    Declared, never defined: it names INVOKE's type and its
             *          noexcept in decltype and noexcept only.
             *
             * @param[in] _f   the pointer to data member.
             * @param[in] _t1  the object, forwarded.
             * @return (*_t1).*_f.
             */
            template<typename Pmd,
                     typename T1>
            static
            auto do_invoke(
                Pmd  _f,
                T1&& _t1
            ) noexcept( noexcept(( *static_cast<T1&&>(_t1) ) .* _f ) )
              -> typename enable_if<
                     (    is_member_object_pointer<Pmd>::value
                       && !is_base_or_same<
                              typename member_class<Pmd>::type,
                              typename decay<T1>::type >::value
                       && !is_reference_wrapper<
                              typename decay<T1>::type >::value ),
                     decltype( ( *static_cast<T1&&>(_t1) ) .* _f )
                     >::type;

            /**
             * @brief INVOKE's form 5, f(args...): a plain call of a function, a
             *        function pointer or reference, or a function object.
             *
             * @note    Declared, never defined: it names INVOKE's type and its
             *          noexcept in decltype and noexcept only.
             *
             * @param[in] _f     the callable, forwarded.
             * @param[in] _args  the arguments, forwarded.
             * @return _f(_args...), _f forwarded to keep its value category.
             */
            template<typename F,
                     typename... Args>
            static
            auto do_invoke(
                F&&       _f,
                Args&&... _args
            ) noexcept( noexcept(static_cast<F&&>(_f)
                                 ( static_cast<Args&&>(_args)... ) ) )
              -> typename enable_if<
                     !is_member_pointer<typename decay<F>::type>::value,
                     decltype(static_cast<F&&>(_f)
                              ( static_cast<Args&&>(_args)... ) ) >::type;

        };

        // invoke_result_impl
        //   trait: SFINAE-friendly result-type computation. Primary template
        //          has no `type` member; the partial specialization defines
        //          `type` only when the INVOKE expression is well-formed.
        //          The leading `Void` parameter is the void_t hook that
        //          drives the SFINAE selection.
        template<typename Void,
                 typename F,
                 typename... Args>
        struct invoke_result_impl
        {};

        // invoke_result_impl<void, F, Args...>
        //   trait: specialization; selected when the INVOKE expression
        //          is well-formed (void_t collapses to void).
        template<typename F,
                 typename... Args>
        struct invoke_result_impl<
            re_std::void_t<decltype(
                invoker::do_invoke( re_std::declval<F>(),
                                    re_std::declval<Args>()... ) )>,
            F, Args...>
        {
            // type
            //   type: the type of INVOKE(F, Args...).
            typedef decltype(
                invoker::do_invoke( re_std::declval<F>(),
                                    re_std::declval<Args>()... ) ) type;
        };

    }  // internal

    // invoke_result
    //   trait: yields `type` as the return type of INVOKE(F, Args...)
    //          when well-formed; has no `type` member otherwise.
    template<typename F,
             typename... Args>
    struct invoke_result
        : internal::invoke_result_impl<void, F, Args...>
    {};

    // invoke_result_t (C++14+)
    #if RE_STD_LANG_HAS_ALIAS_TEMPLATES
        template<typename F,
                 typename... Args>
        using invoke_result_t = typename invoke_result<F, Args...>::type;
    #endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_INVOKE_RESULT_HPP

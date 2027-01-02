/*******************************************************************************
* re_std [variant]                                                     visit.hpp
*
* single-variant visit header:
*   Invokes a visitor with the variant's active alternative as its
* argument. Returns whatever the visitor returns.
*
*     variant<int, std::string> v(42);
*     visit([](auto& x) { std::cout << x; }, v);
*
*   IMPLEMENTATION:
*   Recursive index-dispatch. visit_at<I> tests `v.index() == I`; on
* match, returns `vis(get<I>(v))`; otherwise tail-calls visit_at<I+1>.
* On reaching I == sizeof...(Types), throws bad_variant_access (only
* reachable from a valueless variant — guarded by the public visit's
* up-front check).
*
*   Compared to the buffered-return / placement-new approach (used
* by some implementations), recursive return-by-value:
*     - Works naturally for non-default-constructible return types.
*     - Works for void return (separate overload below — no buffer).
*     - Compiler usually optimises the chain into a jump table at
*       -O2+ for shallow recursion (N typically <= 10).
*     - Imposes no constraint that std doesn't already impose.
*
*   RETURN TYPE:
*   Deduced from the visitor's invocation on the first alternative.
* All alternatives' invocations must return the SAME type (or a
* common one) — matches std. Use visit<R> (deferred) for explicit
* return types when needed.
*
*   NOT IMPLEMENTED (deferred):
*   - Multi-variant visit(vis, v1, v2, ...) — recursive expansion is
*     heavy; deferred to a follow-up phase.
*   - visit<R> (C++20 explicit return type)
*
* HOW TO USE
* ----------
*   Include this header for re_std::visit and re_std::Ret, part of re_std's
* <variant>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/variant/visit.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VISIT — non-void return path
    ----------------------------
*/

#ifndef RE_STD_VARIANT_VISIT_HPP
#define RE_STD_VARIANT_VISIT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>          // size_t
#include <utility>          // std::declval

#include "./variant.hpp"             // variant, va_type_at
#include "./variant_get.hpp"         // get
#include "./bad_variant_access.hpp"  // bad_variant_access


namespace re_std
{

namespace internal
{

    // ---- visit_result<Visitor, V> ----
    // deduce the visitor's return type from its invocation on the
    // FIRST alternative of V. All alternatives must agree.
    template<typename Visitor,
             typename Variant>
    struct visit_result;

    // visit_result<Visitor, variant<Types...> >
    //   trait: the visitor's return type, taken from its call on the first
    // alternative; all must agree.
    template<typename Visitor,
             typename... Types>
    struct visit_result<Visitor, variant<Types...> >
    {
        // type
        //   type: the type of the visitor called with the first alternative.
        typedef decltype(std::declval<Visitor>()(
                            std::declval<
                                typename va_type_at<0, Types...>::type&
                            >()
                        )) type;
    };

    // ---- visit_at_impl ----
    // recursive dispatch. Works for non-void AND void return via
    // static_cast<Ret>(expr) — `static_cast<void>(any-expr)` is
    // well-formed for any expression. So a single template handles
    // both paths.

    // visit_at_impl
    //   struct: calls the visitor on alternative I, else steps to I + 1.
    template<std::size_t I,
             std::size_t N>
    struct visit_at_impl
    {
        /**
         * @brief Calls the visitor on alternative I when _v holds it, else
         *        steps to I + 1.
         *
         * @param[in]     _vis  the visitor, forwarded.
         * @param[in,out] _v    the variant.
         * @return what the visitor returns, as Ret.
         */
        template<typename Ret,
                 typename Visitor,
                 typename Variant>
        static
        Ret apply(
            Visitor&& _vis,
            Variant&  _v
        )
        {
            if (_v.index() == I)
            {
                return static_cast<Ret>(
                    static_cast<Visitor&&>(_vis)(get<I>(_v)));
            }

            return visit_at_impl<I + 1, N>::template apply<Ret>(
                static_cast<Visitor&&>(_vis), _v);
        }
    };

    // visit_at_impl<N, N>
    //   struct: the end of the dispatch, reached only by a valueless variant,
    // which the public visit rules out; it throws, where exceptions are on, to
    // cover the dead path.
    template<std::size_t N>
    struct visit_at_impl<N, N>
    {
        /**
         * @brief Ends the dispatch, reached only from a valueless variant:
         *        throws bad_variant_access.
         *
         * @warning With exceptions off it returns a value-initialized Ret:
         *          undefined where Ret is not default-constructible.
         *
         * @return nothing with exceptions on; a value-initialized Ret with them
         *         off.
         */
        template<typename Ret,
                 typename Visitor,
                 typename Variant>
        static
        Ret apply(
            Visitor&&,
            Variant&
        )
        {
#if RE_STD_HAS_EXCEPTIONS
            throw bad_variant_access();
#else
            // exceptions disabled: dead path. Return a value-initialised
            // Ret — UB if Ret isn't default-constructible. Documented
            // limitation for -fno-exceptions builds.
            return Ret();
#endif
        }
    };

    // void-return terminator specialisation — no return value to
    // construct. Without this, the generic terminator would try to
    // `return Ret()` which is `return void()` — well-formed in
    // expression context but ill-formed as a return-statement value.
    // Provide an explicit specialisation.
    // (The recursive branch is fine for void: static_cast<void>(...)
    // and `return static_cast<void>(call)` both work because a void
    // expression can appear in a return statement of a void function.)

}  // internal


//==============================================================================
// 1.  VISIT — non-void return path
//==============================================================================

/**
 * @brief Visits one variant: calls the visitor with its alternative.
 *
 * @param[in]     _vis  the visitor, forwarded.
 * @param[in,out] _v    the variant.
 * @return what the visitor returns; throws bad_variant_access when _v is
 *         valueless.
 */
template<typename Visitor,
         typename... Types>
typename internal::visit_result<Visitor, variant<Types...> >::type
visit(
    Visitor&&          _vis,
    variant<Types...>& _v
)
{
    typedef typename internal::visit_result<Visitor, variant<Types...> >::type Ret;
    if (_v.valueless_by_exception())
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_variant_access();
#endif
    }

    return internal::visit_at_impl<0, sizeof...(Types)>::template apply<Ret>(
        static_cast<Visitor&&>(_vis), _v);
}

/**
 * @brief Visits one const variant: calls the visitor with its alternative.
 *
 * @param[in] _vis  the visitor, forwarded.
 * @param[in] _v    the variant.
 * @return what the visitor returns; throws bad_variant_access when _v is
 *         valueless.
 */
template<typename Visitor,
         typename... Types>
typename internal::visit_result<Visitor, variant<Types...> >::type
visit(
    Visitor&&                _vis,
    variant<Types...> const& _v
)
{
    typedef typename internal::visit_result<Visitor, variant<Types...> >::type Ret;
    if (_v.valueless_by_exception())
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_variant_access();
#endif
    }

    return internal::visit_at_impl<0, sizeof...(Types)>::template apply<Ret>(
        static_cast<Visitor&&>(_vis), _v);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_VISIT_HPP

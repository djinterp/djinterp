/*******************************************************************************
* re_std [ranges]                                      range_adaptor_closure.hpp
*
* range_adaptor_closure header:
*   Provides the C++23 range-adaptor-closure CRTP base and the
* operator| overloads that drive pipe-style adaptor composition:
*       r | C1 | C2 | C3  ==  C3(C2(C1(r)))
*
*   PORTABILITY:
*   - C++11+; closure-detection is SFINAE-based, no concept syntax.
*   - The CRTP base is empty; closures publicly derive from
*     range_adaptor_closure<DerivedClosure> to be detected.
*
*   THREE PARTS:
*   1. range_adaptor_closure<D> — empty CRTP marker.
*   2. is_range_adaptor_closure<T> — SFINAE trait that returns true
*      when T (after decay) publicly inherits from
*      range_adaptor_closure<that-decay>.
*   3. operator| overloads, two of them:
*      (a) (non-closure | closure) -> closure(non-closure).  When
*          the LHS is a range and the RHS is a closure, applies the
*          closure to the range.
*      (b) (closure | closure)     -> pipe_composition.  Composes
*          two closures into a new closure that, when invoked,
*          applies the first then the second.
*   4. pipe_composition<C1, C2> — itself a closure (derives from
*      range_adaptor_closure), so compositions chain.
*
* HOW TO USE
* ----------
*   Include this header for re_std::range_adaptor_closure,
* re_std::is_range_adaptor_closure, re_std::is_range_adaptor_closure_v and
* re_std::pipe_composition, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/range_adaptor_closure.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RANGE_ADAPTOR_CLOSURE  (CRTP MARKER BASE)
    -----------------------------------------
2.  IS_RANGE_ADAPTOR_CLOSURE  (SFINAE DETECTION TRAIT)
    --------------------------------------------------
3.  PIPE_COMPOSITION  (ITSELF A CLOSURE)
    ------------------------------------
4.  OPERATOR|  (THE TWO PIPE OVERLOADS)
    -----------------------------------
*/

#ifndef RE_STD_RANGES_RANGE_ADAPTOR_CLOSURE_HPP
#define RE_STD_RANGES_RANGE_ADAPTOR_CLOSURE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // true_type, false_type, decay
#include "../utility/declval.hpp"          // declval


namespace re_std
{


//==============================================================================
// 1.  RANGE_ADAPTOR_CLOSURE  (CRTP MARKER BASE)
//==============================================================================

// range_adaptor_closure<Derived>
//   class: empty CRTP base. Closures derive from this to be
// recognised by the pipe-detection trait below.
// note: the C++23 standard adds a single helper member
// 'operator()' to this base that lets `closure(range)` work uniformly;
// re_std's closures implement operator() directly on the derived
// class, so the base is purely a marker.
template<typename Derived>
struct range_adaptor_closure
{
};


//==============================================================================
// 2.  IS_RANGE_ADAPTOR_CLOSURE  (SFINAE DETECTION TRAIT)
//==============================================================================

namespace internal
{

// is_rac_helper
//   trait: SFINAE detection — test() is overloaded so that a
// pointer to a publicly-derived range_adaptor_closure<U> base is
// preferred; otherwise the catch-all overload kicks in. Result
// captured as a static bool.
template<typename T>
class is_rac_helper
{
public:
    /**
     * @brief Declared only, for decltype: chosen when T derives from
     *        range_adaptor_closure<U> for some U.
     *
     * @return true_type, by its type alone; the function is never called.
     */
    template<typename U>
    static RE_STD_CONSTEXPR
    true_type test(
        range_adaptor_closure<U> const*
    );

    /**
     * @brief Declared only, for decltype: chosen for any other T.
     *
     * @return false_type, by its type alone; the function is never called.
     */
    static RE_STD_CONSTEXPR
    false_type test(...);

    static const bool value =
        decltype(test(static_cast<typename decay<T>::type*>(RE_STD_NULLPTR)
                  ))::value;
};

}  // internal

// is_range_adaptor_closure
//   trait: true when T (after decay) publicly inherits from
// range_adaptor_closure<decay_t<T>>.
template<typename T>
struct is_range_adaptor_closure
    : integral_constant<bool, internal::is_rac_helper<T>::value>
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// is_range_adaptor_closure_v
//   variable: convenience constexpr accessor.
template<typename T>
RE_STD_CONSTEXPR bool is_range_adaptor_closure_v =
    is_range_adaptor_closure<T>::value;

#endif  // variable templates


//==============================================================================
// 3.  PIPE_COMPOSITION  (ITSELF A CLOSURE)
//==============================================================================

// pipe_composition<C1, C2>
//   class: holds two closures and applies them in sequence —
// operator()(R) -> C2(C1(R)). Deriving from
// range_adaptor_closure allows compositions to chain naturally:
// (r | a | b | c) parses as ((r | a) | b) | c, building a final
// view by binding from the left.
template<typename C1,
         typename C2>
struct pipe_composition : range_adaptor_closure<pipe_composition<C1, C2> >
{
    /**
     * @brief Constructs a composition of two value-initialized closures.
     */
    RE_STD_CONSTEXPR
    pipe_composition()
        : m_first(),
          m_second()
    {}

    /**
     * @brief Constructs the composition of _c1, then _c2.
     *
     * @param[in] _c1  the closure applied first.
     * @param[in] _c2  the closure applied to its result.
     */
    RE_STD_CONSTEXPR
    pipe_composition(
        C1 _c1,
        C2 _c2
    )
        : m_first(static_cast<C1&&>(_c1)),
          m_second(static_cast<C2&&>(_c2))
    {}

    /**
     * @brief Applies the first closure to _r, then the second to the result.
     *
     * @note The return type is the chain's own, so a range neither closure
     *       accepts removes this overload rather than failing inside it.
     *
     * @param[in] _r  the range to adapt.
     * @return the second closure's view of the first's view of _r.
     */
    template<typename R>
    RE_STD_CONSTEXPR
    auto operator()(
        R&& _r
    ) const
        -> decltype(re_std::declval<C2 const&>()(
                        re_std::declval<C1 const&>()(static_cast<R&&>(_r))))
    {
        return m_second(m_first(static_cast<R&&>(_r)));
    }

    C1 m_first;
    C2 m_second;
};


//==============================================================================
// 4.  OPERATOR|  (THE TWO PIPE OVERLOADS)
//==============================================================================

/**
 * @brief Applies the closure _rhs to the range _lhs: r | c is c(r).
 *
 * @note Taken only when _lhs is not itself a closure, so it never competes with
 *       the composing overload.
 *
 * @param[in] _lhs  the range.
 * @param[in] _rhs  the closure.
 * @return _rhs(_lhs).
 */
template<typename LHS,
         typename RHS>
RE_STD_CONSTEXPR
typename enable_if<
    ( (is_range_adaptor_closure<RHS>::value) &&
      (!is_range_adaptor_closure<LHS>::value) ),
    decltype(declval<RHS>()(declval<LHS>()))
>::type
operator|(
    LHS&& _lhs,
    RHS&& _rhs
)
{
    return static_cast<RHS&&>(_rhs)(static_cast<LHS&&>(_lhs));
}

/**
 * @brief Composes two closures: _lhs | _rhs applies _lhs, then _rhs.
 *
 * @param[in] _lhs  the closure applied first.
 * @param[in] _rhs  the closure applied to its result.
 * @return a pipe_composition of the two, itself a closure.
 */
template<typename LHS,
         typename RHS>
RE_STD_CONSTEXPR
typename enable_if<
    ( (is_range_adaptor_closure<LHS>::value) &&
      (is_range_adaptor_closure<RHS>::value) ),
    pipe_composition<typename decay<LHS>::type,
                     typename decay<RHS>::type>
>::type
operator|(
    LHS&& _lhs,
    RHS&& _rhs
)
{
    return pipe_composition<typename decay<LHS>::type,
                            typename decay<RHS>::type>(
        static_cast<LHS&&>(_lhs),
        static_cast<RHS&&>(_rhs)
    );
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_ADAPTOR_CLOSURE_HPP

/*******************************************************************************
* djinterp [functional]                                           comparator.hpp
*
* Comparators as values: built from keys, reversed and chained.
*   A comparator is a binary callable returning true when its first argument is
* "less than" its second, matching std::sort / std::set / std::map conventions.
* This module elevates comparators to first-class values: built from key
* functions, reversed, chained as tie-breakers, and lifted across types.
*   Dual-standard: the C++11+ implementation (perfect forwarding, D_CONSTEXPR,
* decltype) is the primary path. A C++98 fallback is provided under #else:
* const-ref construction, no constexpr, fixed result_type typedefs in place of
* decltype, and explicit adapter types as the rhs of operator|. Both paths
* expose identical symbols in djinterp. See the `cpp98 roadmap` workbook.
*
* HOW TO USE
* ----------
*   Include it and build a comparator with by_key, by_member or by_function,
* reverse it with reversed, add tie-breakers with then or operator|, and pass it
* where std::sort or std::map takes one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level, C++98 by a
* fallback with fewer features; its concepts need C++20.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/functional/comparator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRIMITIVE COMPARATORS
    ---------------------
2.  COMBINATOR HELPERS
    ------------------
3.  FACTORIES
    ---------
4.  PIPELINE OPERATORS
    ------------------
5.  DERIVED PREDICATES
    ------------------
6.  STRUCTURAL TRAITS & CONCEPTS
    ----------------------------
7.  PRIMITIVE COMPARATOR HELPERS (C++98)
    ------------------------------------
8.  COMBINATOR HELPERS (C++98)
    --------------------------
9.  PIPELINE ADAPTERS (C++98)
    -------------------------
10. FACTORIES (C++98)
    -----------------
11. PIPELINE OPERATORS (C++98)
    --------------------------
12. DERIVED PREDICATES (C++98)
    --------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_COMPARATOR_HPP
#define DJINTERP_FUNCTIONAL_COMPARATOR_HPP 1

// std
#include <utility>  // std::forward, std::declval
// djinterp
#include "../djinterp.hpp"  // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
#include <type_traits>               // std::decay, std::false_type
#include "./function_traits.hpp"     // function_traits
#include "./functional_common.hpp"   // is_unary_predicate, is_binary_predicate
#include "../meta/type_utility.hpp"  // clean (cv- and reference-stripping)
#include "../meta/member_types.hpp"  // has_result_type, has_result_type_v
#endif

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
///////////////////////////////////////////////////////////////////////////////
//   C++11+ PRIMARY IMPLEMENTATION                                            //
///////////////////////////////////////////////////////////////////////////////

NS_DJINTERP

//   DUAL DOMAIN.  Comparators lift uniformly.  The combinators (reversed,
// then / then_by tie-break chains, by_key / by_member / by_function, lifted)
// are D_CONSTEXPR and compose at compile time, and because a comparator is just
// a constexpr binary callable, applying one folds during constant evaluation:
// over ordinary values for compile-time ordering decisions, and over carrier
// leaves (val_t / type_t) when paired with a key extractor that reads the
// carrier (e.g. by_key([](auto c){ return c.value; })).  The same comparator
// then serves at run time as a std::sort / std::set / std::map predicate, so
// one description drives both a constant-evaluated ordering and a runtime one.


//==============================================================================
// 1.  PRIMITIVE COMPARATORS
//==============================================================================

NS_INTERNAL

    // DNaturalHelper
    //   helper: comparator that uses operator< on the supplied
    // type. The default comparator; equivalent to std::less<T>.
    template<typename T>
    struct DNaturalHelper
    {
        D_CONSTEXPR
        bool operator()(
            const T& _a,
            const T& _b
        ) const
        {
            return (_a < _b);
        }
    };

    // by_key_helper
    //   helper: extracts a key from each argument via KeyFn and
    // compares the extracted keys with operator<. Captures the
    // key function by value so it can be invoked twice per call.
    template<typename KeyFn>
    class by_key_helper
    {
    public:
        // Constrained so this forwarding constructor does not hijack
        // copy/move construction: without the enable_if, composing two
        // by_key comparators (e.g. then(c1, c2), which copies a
        // by_key_helper) would route the copy through here and try to
        // treat the other helper as a key-function. (fixed 2026-05-30)
        template<typename KFnFwd,
                 typename std::enable_if<
                     !std::is_same<
                         typename std::decay<KFnFwd>::type,
                         by_key_helper>::value,
                     int>::type = 0>
        explicit D_CONSTEXPR
        by_key_helper(
            KFnFwd&& _key_fn
        )
            : m_key_fn(std::forward<KFnFwd>(_key_fn))
        {}

        template<typename A,
                 typename B>
        D_CONSTEXPR
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return (m_key_fn(_a) < m_key_fn(_b));
        }

    private:
        KeyFn m_key_fn;
    };

    // by_function_helper
    //   helper: thin wrapper around an arbitrary binary callable
    // returning bool. Provided so all comparator factories yield
    // the same helper-style structure; useful when a user already
    // has a comparator-shaped lambda and wants to chain it.
    template<typename Fn>
    class by_function_helper
    {
    public:
        template<typename FFwd>
        explicit D_CONSTEXPR
        by_function_helper(
            FFwd&& _fn
        )
            : m_fn(std::forward<FFwd>(_fn))
        {}

        template<typename A,
                 typename B>
        D_CONSTEXPR
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return m_fn(_a,
                        _b);
        }

    private:
        Fn m_fn;
    };

    // member_accessor
    //   helper: callable that reads a data-member of Class via
    // a stored pointer-to-member. Used by comparators::by_member
    // to build a by_key_helper without a stateful lambda (which
    // is awkward to spell in C++11 return-type contexts).
    template<typename Class,
             typename Member>
    class member_accessor
    {
    public:
        explicit D_CONSTEXPR
        member_accessor(
            Member Class::* _ptr
        )
            : m_ptr(_ptr)
        {}

        D_CONSTEXPR
        const Member& operator()(
            const Class& _obj
        ) const
        {
            return _obj.*m_ptr;
        }

    private:
        Member Class::* m_ptr;
    };

NS_END  // internal


//==============================================================================
// 2.  COMBINATOR HELPERS
//==============================================================================

NS_INTERNAL

    // reversed_helper
    //   helper: comparator that returns the inverse ordering of
    // Inner. Implemented by swapping the argument order rather
    // than negating the result; this preserves strict-weak-
    // ordering semantics even when Inner is partial (treats
    // a == b as not (a < b) and not (b < a)).
    template<typename Inner>
    class reversed_helper
    {
    public:
        template<typename IFwd>
        explicit D_CONSTEXPR
        reversed_helper(
            IFwd&& _inner
        )
            : m_inner(std::forward<IFwd>(_inner))
        {}

        template<typename A,
                 typename B>
        D_CONSTEXPR
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return m_inner(_b,
                           _a);
        }

    private:
        Inner m_inner;
    };

    // then_helper
    //   helper: tie-breaker chain. Compares with Primary; if the
    // arguments are equivalent under Primary (i.e. neither
    // primary(a, b) nor primary(b, a) is true), defers to
    // Secondary. This is the standard lexicographic combination
    // and chains naturally: c1 | then(c2 | then(c3)).
    template<typename Primary,
             typename Secondary>
    class then_helper
    {
    public:
        template<typename PFwd,
                 typename SFwd>
        D_CONSTEXPR
        then_helper(
            PFwd&& _primary,
            SFwd&& _secondary
        )
            : m_primary(std::forward<PFwd>(_primary)),
              m_secondary(std::forward<SFwd>(_secondary))
        {}

        template<typename A,
                 typename B>
        D_CONSTEXPR_CPP14
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            if (m_primary(_a,
                          _b))
            {
                return true;
            }

            if (m_primary(_b,
                          _a))
            {
                return false;
            }

            return m_secondary(_a,
                               _b);
        }

    private:
        Primary    m_primary;
        Secondary m_secondary;
    };

    // lifted_helper
    //   helper: composes a comparator with a key function so the
    // resulting comparator operates on a different type. The
    // key function is applied to each argument; the inner
    // comparator is invoked on the extracted keys.
    template<typename Comparator,
             typename KeyFn>
    class lifted_helper
    {
    public:
        template<typename CFwd,
                 typename KFwd>
        D_CONSTEXPR
        lifted_helper(
            CFwd&& _comparator,
            KFwd&& _key_fn
        )
            : m_comparator(std::forward<CFwd>(_comparator)),
              m_key_fn(std::forward<KFwd>(_key_fn))
        {}

        template<typename A,
                 typename B>
        D_CONSTEXPR
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return m_comparator(m_key_fn(_a),
                                m_key_fn(_b));
        }

    private:
        Comparator m_comparator;
        KeyFn       m_key_fn;
    };

    // then_adapter
    //   helper: rhs of operator|. Stores a secondary comparator;
    // when piped against a primary, builds a then_helper. This is
    // the standard adapter pattern reused from view.hpp /
    // monad.hpp.
    template<typename Secondary>
    class then_adapter
    {
    public:
        template<typename SFwd>
        explicit D_CONSTEXPR
        then_adapter(
            SFwd&& _secondary
        )
            : m_secondary(std::forward<SFwd>(_secondary))
        {}

        template<typename Primary>
        D_CONSTEXPR
        then_helper<typename std::decay<Primary>::type, Secondary> apply(
            Primary&& _primary
        ) const
        {
            return then_helper<
                typename std::decay<Primary>::type, Secondary>(
                       std::forward<Primary>(_primary),
                       m_secondary);
        }

    private:
        Secondary m_secondary;
    };

    // reversed_adapter
    //   helper: rhs of operator| that wraps the lhs in a
    // reversed_helper. Lets users write `cmp | reversed()` as a
    // pipeline alternative to `reversed(cmp)`.
    struct reversed_adapter
    {
        template<typename Inner>
        D_CONSTEXPR
        reversed_helper<typename std::decay<Inner>::type> apply(
            Inner&& _inner
        ) const
        {
            return reversed_helper<
                typename std::decay<Inner>::type>(std::forward<Inner>(_inner));
        }
    };

NS_END  // internal


//==============================================================================
// 3.  FACTORIES
//==============================================================================

// natural
//   function: builds a comparator that uses operator< on
// the supplied type. The default ordering; equivalent to
// std::less<T>{} but expressed in the framework's style.
template<typename T>
D_NODISCARD D_CONSTEXPR
internal::DNaturalHelper<T>
natural()
{
    return internal::DNaturalHelper<T>{};
}

// by_key
//   function: builds a comparator that extracts a key from
// each argument via _key_fn and compares the keys with
// operator<. _key_fn may be a free function, lambda, or
// member function pointer.
//
//   For pointer-to-data-member targets, prefer by_member,
// which has better readability at call sites.
template<typename KeyFn>
D_NODISCARD D_CONSTEXPR
internal::by_key_helper<typename std::decay<KeyFn>::type>
by_key(
    KeyFn&& _key_fn
)
{
    return internal::by_key_helper<
        typename std::decay<KeyFn>::type>(std::forward<KeyFn>(_key_fn));
}

// by_member
//   function: builds a comparator that compares two objects
// by a data-member pointer. Equivalent to by_key with a
// closure that reads the member, but reads more naturally
// at call sites and avoids the C++11 lambda-in-return-type
// limitation (lambdas in unevaluated contexts are C++20).
//
//   Example: by_member(&Person::age)
template<typename Class,
         typename Member>
D_NODISCARD D_CONSTEXPR
internal::by_key_helper<internal::member_accessor<Class, Member>>
by_member(
    Member Class::* _member_ptr
)
{
    return internal::by_key_helper<internal::member_accessor<Class, Member>>(
               internal::member_accessor<Class, Member>(_member_ptr));
}

// by_function
//   function: builds a comparator from an arbitrary binary
// callable returning bool. Useful as an adapter so that a
// raw lambda comparator can be chained with the combinators
// in this module (then, reversed, etc.).
template<typename Fn>
D_NODISCARD D_CONSTEXPR
internal::by_function_helper<typename std::decay<Fn>::type>
by_function(
    Fn&& _fn
)
{
    return internal::by_function_helper<typename std::decay<Fn>::type>(
               std::forward<Fn>(_fn));
}

// reversed
//   function: wraps a comparator to produce the inverse
// ordering. May also be invoked as a pipeline RHS:
// `cmp | reversed()` (no arguments) yields an adapter that
// wraps its lhs.
template<typename Comparator>
D_NODISCARD D_CONSTEXPR
internal::reversed_helper<typename std::decay<Comparator>::type>
reversed(
    Comparator&& _comparator
)
{
    return internal::reversed_helper<
        typename std::decay<Comparator>::type>(
               std::forward<Comparator>(_comparator));
}

// reversed (no-arg, adapter form)
//   function: builds a pipeline adapter so `cmp | reversed()`
// wraps cmp in a reversed_helper. Overload resolution picks
// this form when no comparator is supplied.
inline
internal::reversed_adapter
reversed()
{
    return internal::reversed_adapter{};
}

// then
//   function: builds a tie-breaker chain. then(c1, c2)
// returns a comparator that compares with c1; when c1
// reports equivalence, falls back to c2. Pipeline form:
// c1 | then(c2).
template<typename Primary,
         typename Secondary>
D_NODISCARD D_CONSTEXPR internal::then_helper<typename std::decay<
    Primary>::type,
                        typename std::decay<Secondary>::type>
then(
    Primary&&   _primary,
    Secondary&& _secondary
)
{
    return internal::then_helper<
        typename std::decay<Primary>::type,
        typename std::decay<Secondary>::type>(
               std::forward<Primary>(_primary),
               std::forward<Secondary>(_secondary));
}

// then (single-arg, adapter form)
//   function: builds a pipeline adapter so `c1 | then(c2)`
// produces a then_helper. The adapter holds the secondary;
// operator| invokes its apply method with the primary on
// the left-hand side.
template<typename Secondary>
D_NODISCARD D_CONSTEXPR
internal::then_adapter<typename std::decay<Secondary>::type>
then(
    Secondary&& _secondary
)
{
    return internal::then_adapter<
        typename std::decay<Secondary>::type>(
               std::forward<Secondary>(_secondary));
}

// lifted
//   function: composes a comparator with a key function,
// producing a comparator that operates on a different type.
// Equivalent to by_key with the comparison delegated to
// _comparator rather than operator<.
//
//   Example:
//     auto people_cmp = lifted(natural<int>(),
//                              [](const Person& p) { return p.age; });
template<typename Comparator,
         typename KeyFn>
D_NODISCARD D_CONSTEXPR internal::lifted_helper<typename std::decay<
    Comparator>::type,
                        typename std::decay<KeyFn>::type>
lifted(
    Comparator&& _comparator,
    KeyFn&&      _key_fn
)
{
    return internal::lifted_helper<
        typename std::decay<Comparator>::type,
        typename std::decay<KeyFn>::type>(std::forward<Comparator>(_comparator),
                                          std::forward<KeyFn>(_key_fn));
}


//==============================================================================
// 4.  PIPELINE OPERATORS
//==============================================================================

NS_INTERNAL

    // is_comparator_adapter
    //   helper: SFINAE detector for comparator adapters (objects
    // with an apply(comparator) method). Used to constrain the
    // pipeline operator|.
    template<typename Type,
             typename Probe>
    struct is_comparator_adapter_helper
    {
    private:
        template<typename T,
                 typename P>
        static
        auto m_test(
            int _n
        ) -> decltype(
            std::declval<const T&>().apply(std::declval<P>()),
            std::true_type{});

        template<typename,
                 typename>
        static
        std::false_type m_test(
            ...
        );

    public:
        using type = decltype(m_test<Type, Probe>(0));
    };

NS_END  // internal

// NOTE: the previous generic `operator|(comparator, adapter)` here was
// constrained only on "adapter has apply(comparator)", which also matched
// unrelated apply-able RHS types (view / producer terminals), making
// `view | to_vector()` ambiguous whenever comparator.hpp and view.hpp were
// included together. It is replaced below by two tightly-typed overloads
// that fire only for this module's own adapters. (fixed 2026-05-30)

// operator| (comparator | then_adapter)
//   forwards a comparator into a then_adapter to build a tie-breaker
// chain. The concrete then_adapter RHS prevents this from firing on
// unrelated operands.
template<typename Primary,
         typename Secondary>
D_CONSTEXPR
internal::then_helper<typename std::decay<Primary>::type, Secondary>
operator|(
    Primary&&                                _primary,
    const internal::then_adapter<Secondary>& _adapter
)
{
    return _adapter.apply(std::forward<Primary>(_primary));
}

// operator| (comparator | reversed_adapter)
//   wraps the comparator in a reversed_helper.
template<typename Primary>
D_CONSTEXPR
internal::reversed_helper<typename std::decay<Primary>::type>
operator|(
    Primary&&                         _primary,
    const internal::reversed_adapter& _adapter
)
{
    return _adapter.apply(std::forward<Primary>(_primary));
}


//==============================================================================
// 5.  DERIVED PREDICATES
//==============================================================================

NS_INTERNAL

    // equal_under_helper
    //   helper: derives an equality predicate from a comparator
    // using the fact that, under strict-weak-ordering, a == b iff
    // !(a < b) && !(b < a).
    template<typename Comparator>
    class equal_under_helper
    {
    public:
        template<typename CFwd>
        explicit D_CONSTEXPR
        equal_under_helper(
            CFwd&& _comparator
        )
            : m_comparator(std::forward<CFwd>(_comparator))
        {}

        template<typename A,
                 typename B>
        D_CONSTEXPR
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return ( (!m_comparator(_a,
                                    _b)) &&
                     (!m_comparator(_b,
                                    _a)) );
        }

    private:
        Comparator m_comparator;
    };

    // less_than_helper / greater_than_helper
    //   helpers: one-sided binders that bind one argument of a
    // comparator, yielding a unary predicate. less_than(cmp, x)
    // gives "v < x", greater_than(cmp, x) gives "x < v" (i.e.
    // "v > x" under cmp).
    template<typename Comparator,
             typename Bound>
    class less_than_helper
    {
    public:
        template<typename CFwd,
                 typename BFwd>
        D_CONSTEXPR
        less_than_helper(
            CFwd&& _comparator,
            BFwd&& _bound
        )
            : m_comparator(std::forward<CFwd>(_comparator)),
              m_bound(std::forward<BFwd>(_bound))
        {}

        template<typename V>
        D_CONSTEXPR
        bool operator()(
            const V& _v
        ) const
        {
            return m_comparator(_v,
                                m_bound);
        }

    private:
        Comparator m_comparator;
        Bound       m_bound;
    };

    template<typename Comparator,
             typename Bound>
    class greater_than_helper
    {
    public:
        template<typename CFwd,
                 typename BFwd>
        D_CONSTEXPR
        greater_than_helper(
            CFwd&& _comparator,
            BFwd&& _bound
        )
            : m_comparator(std::forward<CFwd>(_comparator)),
              m_bound(std::forward<BFwd>(_bound))
        {}

        template<typename V>
        D_CONSTEXPR
        bool operator()(
            const V& _v
        ) const
        {
            return m_comparator(m_bound,
                                _v);
        }

    private:
        Comparator m_comparator;
        Bound       m_bound;
    };

NS_END  // internal

// equal_under
//   function: derives an equality predicate from a
// comparator. Returns a callable (a, b) -> bool that is
// true iff a and b are equivalent under _comparator (i.e.
// neither is less than the other).
//
//   Example: equal_under(by_key(&Person::dept))(p1, p2)
template<typename Comparator>
D_NODISCARD D_CONSTEXPR
internal::equal_under_helper<typename std::decay<Comparator>::type>
equal_under(
    Comparator&& _comparator
)
{
    return internal::equal_under_helper<
        typename std::decay<Comparator>::type>(
               std::forward<Comparator>(_comparator));
}

// less_than
//   function: builds a unary predicate by binding the second
// argument of a comparator. less_than(cmp, x)(v) is true iff cmp(v, x).
template<typename Comparator,
         typename Bound>
D_NODISCARD D_CONSTEXPR internal::less_than_helper<typename std::decay<
    Comparator>::type,
                            typename std::decay<Bound>::type>
less_than(
    Comparator&& _comparator,
    Bound&&      _bound
)
{
    return internal::less_than_helper<
        typename std::decay<Comparator>::type,
        typename std::decay<Bound>::type>(std::forward<Comparator>(_comparator),
                                          std::forward<Bound>(_bound));
}

// greater_than
//   function: builds a unary predicate by binding the first
// argument of a comparator. greater_than(cmp, x)(v) is true
// iff cmp(x, v) (i.e. v is greater than x under cmp).
template<typename Comparator,
         typename Bound>
D_NODISCARD D_CONSTEXPR internal::greater_than_helper<typename std::decay<
    Comparator>::type,
                                typename std::decay<Bound>::type>
greater_than(
    Comparator&& _comparator,
    Bound&&      _bound
)
{
    return internal::greater_than_helper<
        typename std::decay<Comparator>::type,
        typename std::decay<Bound>::type>(std::forward<Comparator>(_comparator),
                                          std::forward<Bound>(_bound));
}


//==============================================================================
// 6.  STRUCTURAL TRAITS & CONCEPTS
//==============================================================================
//   Compile-time structural detection for the shapes this module produces
// and consumes. A comparator is a binary callable (a, b) -> bool; the derived
// predicates (less_than / greater_than) are unary callables v -> bool, and
// equal_under is a binary predicate. These traits answer "is this type
// callable in the comparator/predicate shape over the given operand types?"
// without requiring the callable to advertise any nested typedefs, so they
// recognise raw lambdas and std functors as readily as this module's own
// helpers.
//
//   The comparator's own detection is expression-based and self-contained
// (each detector is a bespoke int/ellipsis overload pair, the same idiom
// already used by is_comparator_adapter_helper in section 4). The general
// predicate shapes are not this module's: is_unary_predicate and
// is_binary_predicate are functional_common.hpp's, the functional module's
// one predicate vocabulary.

NS_INTERNAL

    // DBinaryCallDetector
    //   helper: detects whether Fn is callable as a const lvalue with two
    // const lvalue operands of type A and B and a result usable as a bool.
    template<typename Fn,
             typename A,
             typename B>
    struct DBinaryCallDetector
    {
    private:
        template<typename F>
        static
        auto m_test(
            int _n
        ) -> decltype(
            static_cast<bool>(
                std::declval<const F&>()(std::declval<const A&>(),
                                          std::declval<const B&>())),
            std::true_type{});

        template<typename>
        static
        std::false_type m_test(
            ...
        );

    public:
        typedef decltype(m_test<Fn>(0)) type;
        static D_CONSTEXPR bool value = type::value;
    };

    // DResultTypeDetector
    //   helper: detects a nested result_type typedef. Present on the C++98
    // helpers and on the derived-predicate helpers; absent on the C++11
    // comparator helpers (which are transparently callable instead). Exposed
    // through has_result_type as a structural hint, not a requirement.
    template<typename Type>
    struct DResultTypeDetector
    {
    private:
        template<typename T>
        static
        std::true_type m_test(
            typename T::result_type* _result
        );

        template<typename>
        static
        std::false_type m_test(
            ...
        );

    public:
        typedef decltype(m_test<Type>(0)) type;
        static D_CONSTEXPR bool value = type::value;
    };

NS_END  // internal

// is_binary_predicate, is_unary_predicate
//   The general predicate shapes are the functional module's, defined once
// in functional_common.hpp (included above): equal_under results and every
// comparator are is_binary_predicate<Fn, const T&, const T&>, and less_than /
// greater_than produce is_unary_predicate<Fn, const T&>. This header used to
// define both, probing const lvalues, which no translation unit could include
// beside curry.hpp's or functional_common.hpp's.

// is_comparator
//   trait: true when Cmp is a comparator over T, i.e. callable as
// Cmp(const T&, const T&) with a bool-usable result. This is the central
// contract of the module: every factory (natural, by_key, by_member,
// by_function, lifted) and every combinator (reversed, then) yields a type
// that models is_comparator over its operand type.
template<typename Cmp,
         typename T>
struct is_comparator
{
    static D_CONSTEXPR bool value =
        internal::DBinaryCallDetector<typename clean<Cmp>::type,
                                       T, T>::value;
};

// ---- convenience aliases ----
// Variable templates are a C++14 feature; gate the *_v shorthands so the
// header stays clean under -std=c++11 -pedantic. Pre-C++14 callers use the
// ::value form.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// is_comparator_v
//   constant: shorthand for is_comparator<Cmp, T>::value.
template<typename Cmp,
         typename T>
static D_CONSTEXPR bool is_comparator_v = is_comparator<Cmp, T>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// ---- concepts (C++20) ----
#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// is_binary_predicate_c
//   concept: satisfied when a const Fn is callable on a const A and a const B
// (both lvalues) with a result usable as a bool, explicitly or not - the
// comparator-side shape, named with the _c used in concepts.hpp. Looser than
// functional_common.hpp's Predicate<Fn, const A&, const B&>, which wants the
// result implicitly convertible.
template<typename Fn,
         typename A,
         typename B>
concept is_binary_predicate_c =
    requires(const Fn& _fn,
             const A&  _a,
             const B&  _b)
{
    static_cast<bool>(_fn(_a,
                          _b));
};

// is_unary_predicate_c
//   concept: satisfied when a const Fn is callable on a const V lvalue with a
// result usable as a bool, explicitly or not; the one-operand form of
// is_binary_predicate_c.
template<typename Fn,
         typename V>
concept is_unary_predicate_c =
    requires(const Fn& _fn,
             const V&  _v)
{
    static_cast<bool>(_fn(_v));
};

// is_comparator_c
//   concept: satisfied when Cmp is a comparator over T. Concept parallel
// of is_comparator and the natural way to constrain comparator-taking
// templates in C++20 call sites.
template<typename Cmp,
         typename T>
concept is_comparator_c = is_binary_predicate_c<Cmp, T, T>;

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

NS_END  // djinterp

#else  // !D_ENV_LANG_IS_CPP11_OR_HIGHER
///////////////////////////////////////////////////////////////////////////////
//   C++98 FALLBACK IMPLEMENTATION                                            //
///////////////////////////////////////////////////////////////////////////////

NS_DJINTERP


//==============================================================================
// 7.  PRIMITIVE COMPARATOR HELPERS (C++98)
//==============================================================================

NS_INTERNAL

    // DNaturalHelper
    //   helper: comparator that uses operator< on T. The
    // default; equivalent to std::less<T>.
    template<typename T>
    struct DNaturalHelper
    {
        typedef bool result_type;
        typedef T    first_argument_type;
        typedef T    second_argument_type;

        bool operator()(
            const T& _a,
            const T& _b
        ) const
        {
            return (_a < _b);
        }
    };

    // by_key_helper
    //   helper: extracts a key via KeyFn and compares the
    // extracted keys with operator<. The key function is invoked
    // twice per comparison.
    template<typename KeyFn>
    class by_key_helper
    {
    public:
        typedef bool result_type;

        explicit
        by_key_helper(
            const KeyFn& _key_fn
        )
            : m_key_fn(_key_fn)
        {}

        template<typename A,
                 typename B>
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return (m_key_fn(_a) < m_key_fn(_b));
        }

    private:
        KeyFn m_key_fn;
    };

    // by_function_helper
    //   helper: thin wrapper around an arbitrary binary callable
    // returning bool. Allows raw lambda-shaped functors to chain
    // with the combinators below.
    template<typename Fn>
    class by_function_helper
    {
    public:
        typedef bool result_type;

        explicit
        by_function_helper(
            const Fn& _fn
        )
            : m_fn(_fn)
        {}

        template<typename A,
                 typename B>
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return m_fn(_a,
                        _b);
        }

    private:
        Fn m_fn;
    };

    // member_accessor
    //   helper: callable that reads a data-member of Class via
    // a stored pointer-to-member. Built by comparators::by_member
    // and fed into by_key_helper.
    template<typename Class,
             typename Member>
    class member_accessor
    {
    public:
        typedef Member result_type;
        typedef Class   argument_type;

        explicit
        member_accessor(
            Member Class::* _ptr
        )
            : m_ptr(_ptr)
        {}

        const Member& operator()(
            const Class& _obj
        ) const
        {
            return _obj.*m_ptr;
        }

    private:
        Member Class::* m_ptr;
    };

NS_END  // internal


//==============================================================================
// 8.  COMBINATOR HELPERS (C++98)
//==============================================================================

NS_INTERNAL

    // reversed_helper
    //   helper: comparator that returns the inverse ordering of
    // Inner by swapping argument order. Preserves strict weak
    // ordering even when Inner is partial.
    template<typename Inner>
    class reversed_helper
    {
    public:
        typedef bool result_type;

        explicit
        reversed_helper(
            const Inner& _inner
        )
            : m_inner(_inner)
        {}

        template<typename A,
                 typename B>
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return m_inner(_b,
                           _a);
        }

    private:
        Inner m_inner;
    };

    // then_helper
    //   helper: tie-breaker chain. Compares with Primary; on
    // equivalence (neither primary(a,b) nor primary(b,a)) defers
    // to Secondary. Chains naturally: c1 | then(c2 | then(c3)).
    template<typename Primary,
             typename Secondary>
    class then_helper
    {
    public:
        typedef bool result_type;

        then_helper(
            const Primary&   _primary,
            const Secondary& _secondary
        )
            : m_primary(_primary),
              m_secondary(_secondary)
        {}

        template<typename A,
                 typename B>
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            if (m_primary(_a,
                          _b))
            {
                return true;
            }

            if (m_primary(_b,
                          _a))
            {
                return false;
            }

            return m_secondary(_a,
                               _b);
        }

    private:
        Primary    m_primary;
        Secondary m_secondary;
    };

    // lifted_helper
    //   helper: composes a comparator with a key function so the
    // result operates on a different type. KeyFn is applied to
    // each argument; Comparator runs on the extracted keys.
    template<typename Comparator,
             typename KeyFn>
    class lifted_helper
    {
    public:
        typedef bool result_type;

        lifted_helper(
            const Comparator& _comparator,
            const KeyFn&      _key_fn
        )
            : m_comparator(_comparator),
              m_key_fn(_key_fn)
        {}

        template<typename A,
                 typename B>
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return m_comparator(m_key_fn(_a),
                                m_key_fn(_b));
        }

    private:
        Comparator m_comparator;
        KeyFn       m_key_fn;
    };

NS_END  // internal


//==============================================================================
// 9.  PIPELINE ADAPTERS (C++98)
//==============================================================================

NS_INTERNAL

    // then_adapter
    //   helper: RHS of operator|. Holds a secondary comparator;
    // when piped against a primary, yields a then_helper.
    template<typename Secondary>
    class then_adapter
    {
    public:
        explicit
        then_adapter(
            const Secondary& _secondary
        )
            : m_secondary(_secondary)
        {}

        template<typename Primary>
        then_helper<Primary, Secondary> apply(
            const Primary& _primary
        ) const
        {
            return then_helper<Primary, Secondary>(_primary,
                                                   m_secondary);
        }

    private:
        Secondary m_secondary;
    };

    // reversed_adapter
    //   helper: RHS of operator| that wraps the LHS in a
    // reversed_helper. Lets callers write `cmp | reversed()` in
    // addition to `reversed(cmp)`.
    struct reversed_adapter
    {
        template<typename Inner>
        reversed_helper<Inner> apply(
            const Inner& _inner
        ) const
        {
            return reversed_helper<Inner>(_inner);
        }
    };

NS_END  // internal


//==============================================================================
// 10. FACTORIES (C++98)
//==============================================================================

// natural
template<typename T>
internal::DNaturalHelper<T>
natural()
{
    return internal::DNaturalHelper<T>();
}

// by_key
template<typename KeyFn>
internal::by_key_helper<KeyFn>
by_key(
    const KeyFn& _key_fn
)
{
    return internal::by_key_helper<KeyFn>(_key_fn);
}

// by_member
//   function: builds a comparator that compares two objects
// by a pointer-to-data-member. Reads more naturally at the
// call site than spelling the equivalent by_key with a
// hand-written accessor functor.
template<typename Class,
         typename Member>
internal::by_key_helper<internal::member_accessor<Class, Member> >
by_member(
    Member Class::* _member_ptr
)
{
    return internal::by_key_helper<
        internal::member_accessor<Class, Member> >(
               internal::member_accessor<Class, Member>(_member_ptr));
}

// by_function
//   function: builds a comparator from an arbitrary binary
// callable returning bool.
template<typename Fn>
internal::by_function_helper<Fn>
by_function(
    const Fn& _fn
)
{
    return internal::by_function_helper<Fn>(_fn);
}

// reversed
//   function: wraps a comparator to produce the inverse
// ordering.
template<typename Comparator>
internal::reversed_helper<Comparator>
reversed(
    const Comparator& _comparator
)
{
    return internal::reversed_helper<Comparator>(_comparator);
}

// reversed (no-arg, adapter form)
//   function: pipeline adapter; `cmp | reversed()` wraps cmp.
inline
internal::reversed_adapter
reversed()
{
    return internal::reversed_adapter();
}

// then
//   function: builds a tie-breaker chain.
template<typename Primary,
         typename Secondary>
internal::then_helper<Primary, Secondary>
then(
    const Primary&   _primary,
    const Secondary& _secondary
)
{
    return internal::then_helper<Primary, Secondary>(_primary,
                                                     _secondary);
}

// then (single-arg, adapter form)
//   function: pipeline adapter; `c1 | then(c2)` yields a
// then_helper(c1, c2).
template<typename Secondary>
internal::then_adapter<Secondary>
then(
    const Secondary& _secondary
)
{
    return internal::then_adapter<Secondary>(_secondary);
}

// lifted
//   function: composes a comparator with a key function.
template<typename Comparator,
         typename KeyFn>
internal::lifted_helper<Comparator, KeyFn>
lifted(
    const Comparator& _comparator,
    const KeyFn&      _key_fn
)
{
    return internal::lifted_helper<Comparator, KeyFn>(_comparator,
                                                      _key_fn);
}


//==============================================================================
// 11. PIPELINE OPERATORS (C++98)
//==============================================================================

// operator| (comparator | then_adapter)
//   function: forwards a comparator into a then_adapter to build
// a tie-breaker chain. Tight RHS typing prevents accidental
// firing on unrelated operands.
template<typename Primary,
         typename Secondary>
internal::then_helper<Primary, Secondary>
operator|(
    const Primary&                           _primary,
    const internal::then_adapter<Secondary>& _adapter
)
{
    return _adapter.apply(_primary);
}

// operator| (comparator | reversed_adapter)
template<typename Primary>
internal::reversed_helper<Primary>
operator|(
    const Primary&                    _primary,
    const internal::reversed_adapter& _adapter
)
{
    return _adapter.apply(_primary);
}


//==============================================================================
// 12. DERIVED PREDICATES (C++98)
//==============================================================================

NS_INTERNAL

    // equal_under_helper
    //   helper: derives an equality predicate from a comparator
    // via strict-weak-ordering: a == b iff !cmp(a,b) && !cmp(b,a).
    template<typename Comparator>
    class equal_under_helper
    {
    public:
        typedef bool result_type;

        explicit
        equal_under_helper(
            const Comparator& _comparator
        )
            : m_comparator(_comparator)
        {}

        template<typename A,
                 typename B>
        bool operator()(
            const A& _a,
            const B& _b
        ) const
        {
            return ( (!m_comparator(_a,
                                    _b)) &&
                     (!m_comparator(_b,
                                    _a)) );
        }

    private:
        Comparator m_comparator;
    };

    // less_than_helper
    //   helper: one-sided binder. less_than(cmp, x)(v) is cmp(v, x).
    template<typename Comparator,
             typename Bound>
    class less_than_helper
    {
    public:
        typedef bool result_type;

        less_than_helper(
            const Comparator& _comparator,
            const Bound&      _bound
        )
            : m_comparator(_comparator),
              m_bound(_bound)
        {}

        template<typename V>
        bool operator()(
            const V& _v
        ) const
        {
            return m_comparator(_v,
                                m_bound);
        }

    private:
        Comparator m_comparator;
        Bound       m_bound;
    };

    // greater_than_helper
    //   helper: one-sided binder. greater_than(cmp, x)(v) is cmp(x, v).
    template<typename Comparator,
             typename Bound>
    class greater_than_helper
    {
    public:
        typedef bool result_type;

        greater_than_helper(
            const Comparator& _comparator,
            const Bound&      _bound
        )
            : m_comparator(_comparator),
              m_bound(_bound)
        {}

        template<typename V>
        bool operator()(
            const V& _v
        ) const
        {
            return m_comparator(m_bound,
                                _v);
        }

    private:
        Comparator m_comparator;
        Bound       m_bound;
    };

NS_END  // internal

// equal_under
template<typename Comparator>
internal::equal_under_helper<Comparator>
equal_under(
    const Comparator& _comparator
)
{
    return internal::equal_under_helper<Comparator>(_comparator);
}

// less_than
template<typename Comparator,
         typename Bound>
internal::less_than_helper<Comparator, Bound>
less_than(
    const Comparator& _comparator,
    const Bound&      _bound
)
{
    return internal::less_than_helper<Comparator, Bound>(_comparator,
                                                         _bound);
}

// greater_than
template<typename Comparator,
         typename Bound>
internal::greater_than_helper<Comparator, Bound>
greater_than(
    const Comparator& _comparator,
    const Bound&      _bound
)
{
    return internal::greater_than_helper<Comparator, Bound>(_comparator,
                                                            _bound);
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_FUNCTIONAL_COMPARATOR_HPP

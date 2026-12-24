/*******************************************************************************
* djinterp [functional]                                               monoid.hpp
*
* Monoids: a semigroup with an identity, and folds through one.
*   A monoid is a semigroup (an associative combine, semigroup.hpp) that also
* has an identity element - a value mempty such that combine(mempty, x) ==
* combine(x, mempty) == x. From the pair (combine, mempty) a whole collection of
* values can be reduced to one: mconcat folds a Foldable of monoid values, and
* fold_monoid maps each element of any Foldable into a monoid and folds. This is
* where Foldable and the algebra of combining meet.
*   Because C++ has no native type classes, a monoid is recognized by
* specializing monoid_traits<T> with a single static empty (the combine comes
* from its semigroup_traits). mempty<T>() returns the identity (T explicit,
* since it cannot be deduced); mconcat / fold_monoid then collapse a Foldable.
*   The standard instances live here, each defining a type's full algebra - its
* semigroup combine and its monoid identity - in one place:
*     - std::string     : concatenation,   identity "".
*     - std::vector<T>  : concatenation,   identity {}.
*     - DSum<T>          : addition,        identity 0.
*     - DProduct<T>      : multiplication,  identity 1.
*     - all             : logical and,     identity true.
*     - any             : logical or,      identity false.
*     - DMin<T>          : minimum,         identity +inf (max).
*     - DMax<T>          : maximum,         identity -inf (lowest).
*   The newtypes live in namespace monoids so they do not collide with the
* accumulator factories (sum / min / max / mean) that already exist flat in
* djinterp; a scalar is a monoid in more than one way, so the wrapper names the
* intended one. Each wraps a public `value`.
*
* HOW TO USE
* ----------
*   Include it and name the identity with mempty<T>(), fold a Foldable of monoid
* values with mconcat, or map and fold with fold_monoid; the monoids:: newtypes
* pick the monoid a scalar means.
*     using namespace djinterp;
*     auto total = mconcat(std::vector<DSum<int> >{
*                      DSum<int>(1), DSum<int>(2),
*                      DSum<int>(3) }).m_value;                    // 6
*
*     // fold any Foldable through a monoid:
*     DMaybe<int> m = just(5);
*     int s = fold_monoid(m, [](int x){ return DSum<int>(x); }).m_value;  // 5
*
*     std::string j = mconcat(std::vector<std::string>{ "a", "b", "c" });
*                                                         // "abc"
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty. Its concepts
* need C++20.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/functional/monoid.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.11
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MONOID NEWTYPES  (namespace monoids)
    ------------------------------------
2.  MONOID PROTOCOL
    ---------------
3.  INSTANCES  (semigroup + monoid)
    -------------------------------
4.  GENERIC MONOID OPERATIONS
    -------------------------
*/

#ifndef DJINTERP_FUNCTIONAL_MONOID_HPP
#define DJINTERP_FUNCTIONAL_MONOID_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <limits>       // std::numeric_limits
#include <string>       // std::string
#include <type_traits>  // std::true_type, std::decay, std::false_type
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"  // framework root
#include "./semigroup.hpp"  // mappend
#include "./foldable.hpp"   // Foldable, foldable_value_type_t, fold_left


NS_DJINTERP


//==============================================================================
// 1.  MONOID NEWTYPES  (namespace monoids)
//==============================================================================
//   A scalar carries more than one monoid (int combines under + and under *;
// bool under && and under ||), so the operation cannot be read off the type
// alone. These newtypes name the intended one. Each wraps a public `value`;
// the namespace keeps them clear of the flat accumulator factories.

// DSum
//   struct: the additive monoid over Type - combine is +, identity 0.
template<typename Type>
struct DSum
{
    Type m_value;

    D_CONSTEXPR
    DSum()
        : m_value(Type())
    {}

    D_CONSTEXPR explicit
    DSum(
        Type _value
    )
        : m_value(_value)
    {}
};

// DProduct
//   struct: the multiplicative monoid over Type - combine is *, identity 1.
template<typename Type>
struct DProduct
{
    Type m_value;

    D_CONSTEXPR
    DProduct()
        : m_value(Type(1))
    {}

    D_CONSTEXPR explicit
    DProduct(
        Type _value
    )
        : m_value(_value)
    {}
};

// DAll
//   struct: the conjunctive monoid over bool - combine is &&, identity true.
struct DAll
{
    bool m_value;

    D_CONSTEXPR
    DAll()
        : m_value(true)
    {}

    D_CONSTEXPR explicit
    DAll(
        bool _value
    )
        : m_value(_value)
    {}
};

// DAny
//   struct: the disjunctive monoid over bool - combine is ||, identity false.
struct DAny
{
    bool m_value;

    D_CONSTEXPR
    DAny()
        : m_value(false)
    {}

    D_CONSTEXPR explicit
    DAny(
        bool _value
    )
        : m_value(_value)
    {}
};

// DMin
//   struct: the minimum monoid over Type - combine keeps the smaller,
// identity is the largest representable Type. Intended for numeric
// Type (the identity is std::numeric_limits<Type>::max()).
template<typename Type>
struct DMin
{
    Type m_value;

    D_CONSTEXPR explicit
    DMin(
        Type _value
    )
        : m_value(_value)
    {}
};

// DMax
//   struct: the maximum monoid over Type - combine keeps the larger,
// identity is the smallest representable Type. Intended for numeric
// Type (the identity is std::numeric_limits<Type>::lowest()).
template<typename Type>
struct DMax
{
    Type m_value;

    D_CONSTEXPR explicit
    DMax(
        Type _value
    )
        : m_value(_value)
    {}
};


//==============================================================================
// 2.  MONOID PROTOCOL
//==============================================================================

// monoid_traits
//   trait: primary template, undefined by default. Each concrete monoid
// specializes monoid_traits<T> to expose:
//
//     - empty()        : static T empty() - the identity element
//     - is_specialized = true_type (marker)
//
//   A monoid is also a semigroup: its combine comes from semigroup_traits<T>
// (every instance below specializes both). The second parameter is a SFINAE
// hook, mirroring semigroup_traits. The primary is left undefined so a use on
// a non-monoid produces a clean resolution error.
// forward declarations
template<typename Monoid,
         typename Enable = void>
struct monoid_traits;

NS_INTERNAL

    // is_monoid_helper
    //   helper: SFINAE detector for whether monoid_traits<T> is specialized.
    // Looks for the is_specialized marker that every specialization provides.
    template<typename Type>
    struct is_monoid_helper
    {
    private:
        template<typename T>
        static
        auto m_test(
            int
        )
            -> decltype(
                typename monoid_traits<T>::is_specialized{},
                std::true_type{});

        template<typename>
        static
        std::false_type m_test(
            ...
        );

    public:
        using type = decltype(m_test<Type>(0));
    };

NS_END  // internal

// is_monoid
//   trait: true if Type has a specialization of monoid_traits (after cv-ref
// stripping). A monoid is necessarily a semigroup, so is_semigroup is also
// true for any such type.
template<typename Type>
struct is_monoid
    : internal::is_monoid_helper<typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
// is_monoid_v
//   value: convenience alias for is_monoid<Type>::value.
template<typename Type>
static constexpr bool is_monoid_v = is_monoid<Type>::value;
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Monoid
    //   concept: satisfied when Type is a specialized monoid. The PascalCase
    // typeclass face, alongside Semigroup / Functor / Applicative / Foldable.
    template<typename Type>
    concept Monoid = is_monoid<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 3.  INSTANCES  (semigroup + monoid)
//==============================================================================
//   Each type's full algebra in one place: a semigroup_traits (combine) and a
// monoid_traits (identity). All are written in the explicit two-argument
// `<T, void>` specialization form against the SFINAE-hooked primaries.

// - std::string : concatenation --------------------------------------------

// semigroup_traits<std::string>
//   instance: string concatenation is associative.
template<>
struct semigroup_traits<std::string, void>
{
    using is_specialized = std::true_type;

    static
    std::string combine(
        const std::string& _a,
        const std::string& _b
    )
    {
        return _a + _b;
    }
};

// monoid_traits<std::string>
//   instance: the empty string is the identity for concatenation.
template<>
struct monoid_traits<std::string, void>
{
    using is_specialized = std::true_type;

    static
    std::string empty()
    {
        return std::string();
    }
};

// - std::vector<T> : concatenation -----------------------------------------

// semigroup_traits<std::vector<Type>>
//   instance: vector concatenation is associative.
template<typename Type>
struct semigroup_traits<std::vector<Type>, void>
{
    using is_specialized = std::true_type;

    static
    std::vector<Type> combine(
        const std::vector<Type>& _a,
        const std::vector<Type>& _b
    )
    {
        std::vector<Type> _result;

        _result.reserve(_a.size() + _b.size());
        _result.insert(_result.end(), _a.begin(), _a.end());
        _result.insert(_result.end(), _b.begin(), _b.end());

        return _result;
    }
};

// monoid_traits<std::vector<Type>>
//   instance: the empty vector is the identity for concatenation.
template<typename Type>
struct monoid_traits<std::vector<Type>, void>
{
    using is_specialized = std::true_type;

    static
    std::vector<Type> empty()
    {
        return std::vector<Type>();
    }
};

// - DSum<T> : addition ---------------------------------------------

template<typename Type>
struct semigroup_traits<DSum<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DSum<Type> combine(
        const DSum<Type>& _a,
        const DSum<Type>& _b
    )
    {
        return DSum<Type>(_a.m_value + _b.m_value);
    }
};

template<typename Type>
struct monoid_traits<DSum<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DSum<Type> empty()
    {
        return DSum<Type>();
    }
};

// - DProduct<T> : multiplication -----------------------------------

template<typename Type>
struct semigroup_traits<DProduct<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DProduct<Type> combine(
        const DProduct<Type>& _a,
        const DProduct<Type>& _b
    )
    {
        return DProduct<Type>(_a.m_value * _b.m_value);
    }
};

template<typename Type>
struct monoid_traits<DProduct<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DProduct<Type> empty()
    {
        return DProduct<Type>();
    }
};

// - all : logical AND ---------------------------------------------

template<>
struct semigroup_traits<DAll, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DAll combine(
        const DAll& _a,
        const DAll& _b
    )
    {
        return DAll(_a.m_value && _b.m_value);
    }
};

template<>
struct monoid_traits<DAll, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DAll empty()
    {
        return DAll();
    }
};

// - any : logical OR ----------------------------------------------

template<>
struct semigroup_traits<DAny, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DAny combine(
        const DAny& _a,
        const DAny& _b
    )
    {
        return DAny(_a.m_value || _b.m_value);
    }
};

template<>
struct monoid_traits<DAny, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DAny empty()
    {
        return DAny();
    }
};

// - DMin<T> : minimum ----------------------------------------------

template<typename Type>
struct semigroup_traits<DMin<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DMin<Type> combine(
        const DMin<Type>& _a,
        const DMin<Type>& _b
    )
    {
        return (_b.m_value < _a.m_value) ? _b : _a;
    }
};

template<typename Type>
struct monoid_traits<DMin<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DMin<Type> empty()
    {
        return DMin<Type>((std::numeric_limits<Type>::max)());
    }
};

// - DMax<T> : maximum ----------------------------------------------

template<typename Type>
struct semigroup_traits<DMax<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DMax<Type> combine(
        const DMax<Type>& _a,
        const DMax<Type>& _b
    )
    {
        return (_a.m_value < _b.m_value) ? _b : _a;
    }
};

template<typename Type>
struct monoid_traits<DMax<Type>, void>
{
    using is_specialized = std::true_type;

    static D_CONSTEXPR
    DMax<Type> empty()
    {
        return DMax<Type>((std::numeric_limits<Type>::lowest)());
    }
};


//==============================================================================
// 4.  GENERIC MONOID OPERATIONS
//==============================================================================
//   mempty delegates to monoid_traits<T>::empty. mconcat and fold_monoid fold
// a Foldable (foldable.hpp) through the monoid, threading mempty as the seed
// and mappend (semigroup.hpp) as the reducer. They are D_CONSTEXPR and fold at
// compile time wherever the underlying combine / fold_left do (C++20 over a
// carrier-holding maybe / result), and run at runtime otherwise.

// mempty
//   function: the identity element of a monoid. The monoid type Monoid must
// be supplied explicitly because it cannot be deduced (the dual of how
// monad_unit / pure take their type explicitly).
//
//   Example: mempty<DSum<int>>().m_value -> 0
template<typename Monoid>
D_NODISCARD D_CONSTEXPR
Monoid
mempty()
{
    return monoid_traits<Monoid>::empty();
}

NS_INTERNAL

    // DMonoidMappendHelper
    //   helper: the reducer behind mconcat / fold_monoid - combines the
    // running accumulator with the next monoid value via mappend, threading
    // the accumulator by value. A named functor keeps it usable on every
    // floor and lets the trailing return types name it.
    template<typename Monoid>
    struct DMonoidMappendHelper
    {
        D_CONSTEXPR
        Monoid operator()(
            Monoid        _acc,
            const Monoid& _value
        ) const
        {
            return ::djinterp::mappend(_acc, _value);
        }
    };

NS_END  // internal

// mconcat
//   function: combines every element of a Foldable whose elements are
// themselves a monoid, into a single value - folding from mempty with
// mappend. The empty foldable yields mempty.
//
//   Example: mconcat(vector<DSum<int>>{1,2,3}).m_value -> 6
template<typename Foldable>
D_NODISCARD D_CONSTEXPR
foldable_value_type_t<Foldable>
mconcat(
    const Foldable& _fa
)
{
    using monoid_t = foldable_value_type_t<Foldable>;

    return ::djinterp::fold_left(
        _fa,
        ::djinterp::mempty<monoid_t>(),
        internal::DMonoidMappendHelper<monoid_t>());
}

// fold_monoid
//   function: maps each element of a Foldable into a monoid via _function,
// then combines them (mconcat after a map). The monoid is deduced from the
// result of _function, so - unlike fold_map - no identity or combine need be
// supplied: they come from the monoid protocol.
//
//   Example: fold_monoid(just(5), [](int x){ return DSum<int>(x); })
//            -> DSum<int> with value 5
template<typename Foldable,
         typename Function>
D_NODISCARD D_CONSTEXPR
typename std::decay<decltype(std::declval<Function&>()(
    std::declval<const foldable_value_type_t<Foldable>&>()))>::type
fold_monoid
(
    const Foldable& _fa,
    Function         _function
)
{
    using value_t  = foldable_value_type_t<Foldable>;
    using monoid_t = typename std::decay<decltype(
        std::declval<Function&>()(std::declval<const value_t&>()))>::type;

    return ::djinterp::fold_left(
        _fa,
        ::djinterp::mempty<monoid_t>(),
        [_function](monoid_t _acc, const value_t& _element) -> monoid_t
        {
            return ::djinterp::mappend(_acc, _function(_element));
        });
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_MONOID_HPP

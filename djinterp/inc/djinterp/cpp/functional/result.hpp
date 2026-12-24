/*******************************************************************************
* djinterp [functional]                                               result.hpp
*
* DResult<T, E>: a value or an error, inside the monad protocol.
*   Represents the outcome of a fallible computation: either a value of type
* Type (success / ok) or an error of type Error (err). Equivalent in purpose to
* Rust's Result, Haskell's Either, std::expected (C++23). The error type is
* explicit, unlike DMaybe<T>, so the caller knows what kind of failure to
* handle.
*   DResult<T, E> participates in the djinterp monad protocol on its success
* type Type: bind, map, and the operator| combinators all propagate the err case
* unchanged. To transform or inspect the error side, use map_err, or_else, or
* pattern-match via match().
*   Storage uses a union (via aligned_storage) with a discriminator. Type and
* Error need not be related; either may be void-like (use a unit type such as
* struct{}). Both must be at least move-constructible.
*
* HOW TO USE
* ----------
*   Include it, make values with ok(x) and err(e), inspect them with is_ok,
* value_or, expect or match, and chain them with map, map_err, and_then and the
* operator| combinators.
*     DResult<int, std::string> parse(std::string s)
*     {
*         try { return ok<int, std::string>(std::stoi(s)); }
*         catch (...) { return err<int, std::string>("not a number"); }
*     }
*
*     auto r = parse("42")
*            | bind_with([](int n) { return safe_div(100, n); })
*            | map_with([](int n) { return n + 1; });
*
*     if (r.is_ok())  { use(r.value()); }
*     else            { log(r.error()); }
*
*     int v = parse("oops").value_or(0);                 // 0
*
*     auto out = r.match(
*         [](int v)              { return std::to_string(v); },
*         [](const std::string& e) { return std::string("ERR: ") + e; });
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
* path:      /inc/djinterp/cpp/functional/result.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESULT PRIMITIVE
    ----------------
2.  RESULT SFINAE STRUCTURAL TRAITS & CONCEPTS
    ------------------------------------------
3.  FACTORIES
    ---------
4.  COMBINATOR FACTORIES
    --------------------
5.  MONAD TRAITS SPECIALIZATION
    ---------------------------
6.  FREE-FUNCTION HELPERS
    ---------------------
*/

#ifndef DJINTERP_FUNCTIONAL_RESULT_HPP
#define DJINTERP_FUNCTIONAL_RESULT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"            // D_ENV_LANG_*
#include "../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstdlib>      // std::abort
#include <memory>       // std::addressof, std::construct_at, std::destroy_at
#include <new>          // placement new
#include <stdexcept>    // std::runtime_error
#include <string>       // std::string
#include <type_traits>  // std::decay, std::true_type, std::enable_if
#include <utility>      // std::declval, std::move, std::forward
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"    // framework root
#include "./monad.hpp"        // monad_traits
#include "./maybe.hpp"        // DMaybe
#include "./foldable.hpp"     // fold_left, foldable_traits
#include "./traversable.hpp"  // traversable_traits, traverse
#include "./bifunctor.hpp"    // bifunctor_traits, bimap


NS_DJINTERP


//==============================================================================
// 1.  RESULT PRIMITIVE
//==============================================================================

NS_INTERNAL

    // DOkTag / DErrTag
    //   helpers: disambiguators for result's tagged constructors.
    // Used so that ok<T, E>(x) and err<T, E>(x) can be value-
    // constructed even when Type and Error are the same type.
    struct DOkTag
    {
        struct DConstructTag {};
        D_CONSTEXPR explicit
        DOkTag(
            DConstructTag
        )
        {}
    };

    struct DErrTag
    {
        struct DConstructTag {};
        D_CONSTEXPR explicit
        DErrTag(
            DConstructTag
        )
        {}
    };

NS_END  // internal

// DResult
//   class: holds either a value of type Type (ok) or an error of
// type Error (err). The active branch is tracked by a boolean
// discriminator; storage for the inactive branch is unused.
//
//   result is value-typed and supports copy, move, assignment,
// equality (when both Type and Error support ==), and pattern-matching
// access via match(). The default constructor is intentionally
// deleted: every result must be explicitly an ok or an err.
template<typename Type,
         typename Error>
class DResult
{
public:
    using value_type = Type;
    using error_type = Error;

    // constructor (deleted default)
    //   no implicit "empty" state; constructors below are the
    // only way to instantiate.
    DResult() = delete;

    // constructor (ok, copy)
    D_CONSTEXPR_CPP14
    DResult(
        internal::DOkTag,
        const Type& _value
    )
        : m_is_ok(true)
    {
        m_construct_value(_value);
    }

    // constructor (ok, move)
    D_CONSTEXPR_CPP14
    DResult(
        internal::DOkTag,
        Type&& _value
    )
        : m_is_ok(true)
    {
        m_construct_value(std::move(_value));
    }

    // constructor (err, copy)
    D_CONSTEXPR_CPP14
    DResult(
        internal::DErrTag,
        const Error& _error
    )
        : m_is_ok(false)
    {
        m_construct_error(_error);
    }

    // constructor (err, move)
    D_CONSTEXPR_CPP14
    DResult(
        internal::DErrTag,
        Error&& _error
    )
        : m_is_ok(false)
    {
        m_construct_error(std::move(_error));
    }

    // constructor (copy)
    D_CONSTEXPR_CPP14
    DResult(
        const DResult& _other
    )
        : m_is_ok(_other.m_is_ok)
    {
        if (m_is_ok)
        {
            m_construct_value(*_other.m_value_pointer());
        }
        else
        {
            m_construct_error(*_other.m_error_pointer());
        }
    }

    // constructor (move)
    D_CONSTEXPR_CPP14
    DResult(
        DResult&& _other
    ) noexcept(std::is_nothrow_move_constructible<Type>::value &&
               std::is_nothrow_move_constructible<Error>::value)
        : m_is_ok(_other.m_is_ok)
    {
        if (m_is_ok)
        {
            m_construct_value(std::move(*_other.m_value_pointer()));
        }
        else
        {
            m_construct_error(std::move(*_other.m_error_pointer()));
        }
    }

    // destructor
    D_CONSTEXPR_CPP20
    ~DResult()
    {
        m_destroy_active();
    }

    // assignment (copy)
    D_CONSTEXPR_CPP14
    DResult& operator=(
        const DResult& _other
    )
    {
        if (this == &_other)
        {
            return *this;
        }

        if (m_is_ok == _other.m_is_ok)
        {
            // same branch: assign in place
            if (m_is_ok)
            {
                *m_value_pointer() = *_other.m_value_pointer();
            }
            else
            {
                *m_error_pointer() = *_other.m_error_pointer();
            }
        }
        else
        {
            // different branch: destroy then reconstruct
            m_destroy_active();

            m_is_ok = _other.m_is_ok;

            if (m_is_ok)
            {
                m_construct_value(*_other.m_value_pointer());
            }
            else
            {
                m_construct_error(*_other.m_error_pointer());
            }
        }

        return *this;
    }

    // assignment (move)
    D_CONSTEXPR_CPP14
    DResult& operator=(
        DResult&& _other
    ) noexcept(std::is_nothrow_move_assignable<Type>::value     &&
               std::is_nothrow_move_assignable<Error>::value    &&
               std::is_nothrow_move_constructible<Type>::value  &&
               std::is_nothrow_move_constructible<Error>::value)
    {
        if (this == &_other)
        {
            return *this;
        }

        if (m_is_ok == _other.m_is_ok)
        {
            if (m_is_ok)
            {
                *m_value_pointer() = std::move(*_other.m_value_pointer());
            }
            else
            {
                *m_error_pointer() = std::move(*_other.m_error_pointer());
            }
        }
        else
        {
            m_destroy_active();

            m_is_ok = _other.m_is_ok;

            if (m_is_ok)
            {
                m_construct_value(std::move(*_other.m_value_pointer()));
            }
            else
            {
                m_construct_error(std::move(*_other.m_error_pointer()));
            }
        }

        return *this;
    }

    // is_ok
    //   method: whether this result holds a value.
    D_NODISCARD D_CONSTEXPR
    bool is_ok() const noexcept
    {
        return m_is_ok;
    }

    // is_err
    //   method: whether this result holds an error.
    D_CONSTEXPR
    bool is_err() const noexcept
    {
        return !m_is_ok;
    }

    // value (const)
    //   method: returns the contained value. Behavior is
    // undefined when is_err(); use value_or or unwrap for safe access.
    D_NODISCARD D_CONSTEXPR const
    Type& value() const&
    {
        return *m_value_pointer();
    }

    // value (mutable)
    D_NODISCARD D_CONSTEXPR_CPP14
    Type& value() &
    {
        return *m_value_pointer();
    }

    // value (rvalue)
    D_NODISCARD D_CONSTEXPR_CPP14
    Type&& value() &&
    {
        return std::move(*m_value_pointer());
    }

    // error (const)
    //   method: returns the contained error. Behavior is
    // undefined when is_ok().
    D_NODISCARD D_CONSTEXPR
    const Error& error() const&
    {
        return *m_error_pointer();
    }

    // error (mutable)
    D_NODISCARD D_CONSTEXPR_CPP14
    Error& error() &
    {
        return *m_error_pointer();
    }

    // value_or
    //   method: returns the contained value if ok, otherwise
    // _default. _default is evaluated unconditionally; for
    // expensive defaults use or_else with a lambda.
    template<typename U>
    D_NODISCARD D_CONSTEXPR_CPP14
    Type value_or(
        U&& _default
    ) const&
    {
        if (m_is_ok)
        {
            return *m_value_pointer();
        }

        return static_cast<Type>(std::forward<U>(_default));
    }

    // unwrap
    //   method: returns the contained value, or throws
    // std::runtime_error with the given message if err.
    D_NODISCARD
    const Type& unwrap(
        const std::string& _message
    ) const&
    {
        if (!m_is_ok)
        {
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
            throw std::runtime_error(_message);
#else
            static_cast<void>(_message);
            std::abort();
#endif  // D_ENV_CPP98_HAS_EXCEPTION
        }

        return *m_value_pointer();
    }

    // map
    //   method: if ok, applies _function to the value and wraps
    // the result; if err, propagates the error unchanged into the
    // new result type.
    template<typename Function>
    D_NODISCARD D_CONSTEXPR_CPP14
    auto map(
        Function _function
    ) const
    -> DResult<
        typename std::decay<
            decltype( _function(std::declval<const Type&>()))>::type,
        Error>
    {
        using mapped_t = typename std::decay<decltype(
            _function(std::declval<const Type&>()))>::type;
        using out_t    = DResult<mapped_t, Error>;

        if (m_is_ok)
        {
            return out_t(internal::DOkTag(
                internal::DOkTag::DConstructTag{}),
                _function(*m_value_pointer()));
        }

        return out_t(internal::DErrTag(
            internal::DErrTag::DConstructTag{}),
            *m_error_pointer());
    }

    // map_err
    //   method: transforms the error side via _function; the ok
    // case is propagated unchanged. Useful for converting between
    // error type hierarchies.
    template<typename Function>
    D_NODISCARD D_CONSTEXPR_CPP14
    auto map_err(
        Function _function
    ) const
    -> DResult<
        Type,
        typename std::decay<
            decltype( _function(std::declval<const Error&>()))>::type>
    {
        using mapped_e = typename std::decay<decltype(
            _function(std::declval<const Error&>()))>::type;
        using out_t    = DResult<Type, mapped_e>;

        if (m_is_ok)
        {
            return out_t(internal::DOkTag(
                internal::DOkTag::DConstructTag{}),
                *m_value_pointer());
        }

        return out_t(internal::DErrTag(
            internal::DErrTag::DConstructTag{}),
            _function(*m_error_pointer()));
    }

    // and_then
    //   method: monadic bind on the ok side. _function must
    // return a result whose error type matches this one; on err,
    // _function is not invoked and the error propagates.
    template<typename Function>
    D_NODISCARD D_CONSTEXPR_CPP14
    auto and_then(
        Function _function
    ) const
    -> typename std::decay<
        decltype( _function(std::declval<const Type&>()))>::type
    {
        using out_t = typename std::decay<decltype(
            _function(std::declval<const Type&>()))>::type;

        if (m_is_ok)
        {
            return _function(*m_value_pointer());
        }

        return out_t(internal::DErrTag(
            internal::DErrTag::DConstructTag{}),
            *m_error_pointer());
    }

    // or_else
    //   method: if ok, returns *this unchanged; if err, invokes
    // _function on the error to produce a recovery result. The
    // recovery function may return a result of the same shape
    // (offering an alternative ok value, or a different err).
    template<typename Function>
    D_NODISCARD D_CONSTEXPR_CPP14
    auto or_else(
        Function _function
    ) const
    -> typename std::decay<
        decltype( _function(std::declval<const Error&>()))>::type
    {
        using out_t = typename std::decay<decltype(
            _function(std::declval<const Error&>()))>::type;

        if (m_is_ok)
        {
            return out_t(internal::DOkTag(
                internal::DOkTag::DConstructTag{}),
                *m_value_pointer());
        }

        return _function(*m_error_pointer());
    }

    // match
    //   method: pattern-match dispatch. _on_ok is invoked with the
    // value if ok; _on_err is invoked with the error if err. Both
    // callables must return the same type.
    template<typename OnOk,
             typename OnErr>
    D_NODISCARD D_CONSTEXPR_CPP14
    auto match(
        OnOk  _on_ok,
        OnErr _on_err
    ) const
    -> typename std::decay<decltype( _on_ok(std::declval<const Type&>()))>::type
    {
        if (m_is_ok)
        {
            return _on_ok(*m_value_pointer());
        }

        return _on_err(*m_error_pointer());
    }

    // operator bool
    //   converts to true iff is_ok(). Explicit to avoid silent
    // coercions in arithmetic contexts.
    explicit D_CONSTEXPR
    operator bool() const noexcept
    {
        return m_is_ok;
    }

    // ok (conversion to maybe)
    //   method: returns just(value) if ok, nothing if err. Lossy:
    // drops the error information.
    D_NODISCARD
    DMaybe<Type> ok() const
    {
        if (m_is_ok)
        {
            return DMaybe<Type>(*m_value_pointer());
        }

        return DMaybe<Type>{};
    }

    // err (conversion to maybe)
    //   method: returns just(error) if err, nothing if ok.
    D_NODISCARD
    DMaybe<Error> err() const
    {
        if (!m_is_ok)
        {
            return DMaybe<Error>(*m_error_pointer());
        }

        return DMaybe<Error>{};
    }

private:
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    // ---- C++20 tagged-union storage ----
    //   Direct union of Type and Error with explicit lifetime management via
    // std::construct_at / std::destroy_at (both constexpr in C++20). No
    // aligned_storage, placement-new, or void* casts - so DResult<T,E>
    // is usable in a constant expression.
    union storage_t
    {
        struct empty_t {} m_empty;
        Type              m_value;
        Error             m_error;

        D_CONSTEXPR
        storage_t() noexcept
            : m_empty()
        {}

        D_CONSTEXPR
        ~storage_t()
        {}
    };

    storage_t m_union;

    // construct_value / construct_error
    //   construct the active branch in place. Caller is responsible for
    // setting m_is_ok consistently.
    template<typename... Args>
    D_CONSTEXPR_CPP14
    void m_construct_value(
        Args&&... _args
    )
    {
        std::construct_at(std::addressof(m_union.m_value),
                          std::forward<Args>(_args)...);

        return;
    }

    template<typename... Args>
    D_CONSTEXPR_CPP14
    void m_construct_error(
        Args&&... _args
    )
    {
        std::construct_at(std::addressof(m_union.m_error),
                          std::forward<Args>(_args)...);

        return;
    }

    // destroy_active
    //   destroys whichever branch is currently live.
    D_CONSTEXPR_CPP14
    void m_destroy_active() noexcept
    {
        if (m_is_ok)
        {
            std::destroy_at(std::addressof(m_union.m_value));
        }
        else
        {
            std::destroy_at(std::addressof(m_union.m_error));
        }

        return;
    }

    // typed pointers to the active union members
    D_CONSTEXPR
    const Type* m_value_pointer() const noexcept
    {
        return std::addressof(m_union.m_value);
    }

    D_CONSTEXPR_CPP14
    Type* m_value_pointer() noexcept
    {
        return std::addressof(m_union.m_value);
    }

    D_CONSTEXPR
    const Error* m_error_pointer() const noexcept
    {
        return std::addressof(m_union.m_error);
    }

    D_CONSTEXPR_CPP14
    Error* m_error_pointer() noexcept
    {
        return std::addressof(m_union.m_error);
    }
#else
    // ---- pre-C++20 aligned_storage storage ----
    //   Two aligned buffers in a union; placement-new + explicit
    // destructor. Identical behavior/ABI to the original; not usable in
    // a constant expression before C++20.

    // construct_value / construct_error
    template<typename... Args>
    void m_construct_value(
        Args&&... _args
    )
    {
        new (static_cast<void*>(&m_value_storage))
            Type(std::forward<Args>(_args)...);

        return;
    }

    template<typename... Args>
    void m_construct_error(
        Args&&... _args
    )
    {
        new (static_cast<void*>(&m_error_storage))
            Error(std::forward<Args>(_args)...);

        return;
    }

    // destroy_active
    void m_destroy_active() noexcept
    {
        if (m_is_ok)
        {
            m_value_pointer()->~Type();
        }
        else
        {
            m_error_pointer()->~Error();
        }

        return;
    }

    // typed pointers into the aligned storage
    const Type* m_value_pointer() const noexcept
    {
        return static_cast<const Type*>(
            static_cast<const void*>(&m_value_storage));
    }

    Type* m_value_pointer() noexcept
    {
        return static_cast<Type*>(
            static_cast<void*>(&m_value_storage));
    }

    const Error* m_error_pointer() const noexcept
    {
        return static_cast<const Error*>(
            static_cast<const void*>(&m_error_storage));
    }

    Error* m_error_pointer() noexcept
    {
        return static_cast<Error*>(
            static_cast<void*>(&m_error_storage));
    }

    // Storage: two separate aligned buffers (one for each branch).
    // Only the buffer corresponding to m_is_ok is active.
    union
    {
        typename std::aligned_storage<sizeof(Type),
                                      alignof(Type)>::type m_value_storage;
        typename std::aligned_storage<sizeof(Error),
                                      alignof(Error)>::type m_error_storage;
    };
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

    bool m_is_ok;
};

///////////////////////////////////////////////////////////////////////////////
//                            EQUALITY OPERATORS                             //
///////////////////////////////////////////////////////////////////////////////

// operator== (result vs result)
//   true if both are ok with equal values, or both are err with equal errors.
template<typename Type,
         typename Error>
D_NODISCARD
bool
operator==(
    const DResult<Type, Error>& _a,
    const DResult<Type, Error>& _b
)
{
    if (_a.is_ok() != _b.is_ok())
    {
        return false;
    }

    if (_a.is_ok())
    {
        return (_a.value() == _b.value());
    }

    return (_a.error() == _b.error());
}

template<typename Type,
         typename Error>
D_NODISCARD
bool
operator!=(
    const DResult<Type, Error>& _a,
    const DResult<Type, Error>& _b
)
{
    return !(_a == _b);
}


//==============================================================================
// 2.  RESULT SFINAE STRUCTURAL TRAITS & CONCEPTS
//==============================================================================
//   Self-contained detection vocabulary for DResult<T, E>: is a type a result,
// what are its value / error types, and is a callable a valid value-side or
// error-side handler for it.  These complement the generic monad traits in
// monad.hpp (is_monad, monad_value_type, is_mappable, ...) with result-
// specific, error-type-aware introspection that generic code can constrain on
// without naming concrete T / E.  Each predicate reduces to a `static
// constexpr bool value`; the extractors yield a `::type`.  The C++20 concepts
// close the section.

NS_INTERNAL

    // is_result_helper
    //   helper: primary is std::false_type; the DResult<Type, Error> partial
    // specialization lifts it to std::true_type. Kept internal so the
    // public is_result can decay its argument before matching.
    template<typename Type>
    struct is_result_helper
        : std::false_type
    {};

    template<typename Type,
             typename Error>
    struct is_result_helper<DResult<Type, Error>>
        : std::true_type
    {};

    // DResultDecomposeHelper
    //   helper: primary exposes no members (soft failure for non-result
    // types); the DResult<Type, Error> specialization exposes the value and
    // error types. Used by the SFINAE-friendly extractors below.
    template<typename Type>
    struct DResultDecomposeHelper
    {};

    template<typename Type,
             typename Error>
    struct DResultDecomposeHelper<DResult<Type, Error>>
    {
        using value_type = Type;
        using error_type = Error;
    };

    // is_callable_with_helper
    //   helper: SFINAE-detects whether Fn can be invoked with a single
    // const Arg&. Return type is unconstrained - result's value / error
    // handlers (map, map_err, match arms) accept any return type.
    template<typename Fn,
             typename Arg>
    struct is_callable_with_helper
    {
    private:
        template<typename F,
                 typename A>
        static
        auto m_test(
            int
        )
            -> decltype(
                static_cast<void>(
                    std::declval<const F&>()(
                        std::declval<const A&>())),
                std::true_type{});

        template<typename,
                 typename>
        static
        std::false_type m_test(
            ...
        );

    public:
        using type = decltype(m_test<Fn, Arg>(0));
    };

NS_END  // internal

// is_result
//   trait: true if Type is a DResult<U, F> specialization, after
// stripping cv-qualifiers and references. False for every other type.
template<typename Type>
struct is_result
    : internal::is_result_helper<typename std::decay<Type>::type>::type
{};

// result_value_type
//   trait: the success type Type of a DResult<Type, Error>. SFINAE-friendly:
// has a `::type` only when Result is (a cv/ref-qualified) result.
template<typename Result>
struct result_value_type
{
    using type = typename internal::DResultDecomposeHelper<
        typename std::decay<Result>::type>::value_type;
};

// result_value_type_t
//   alias: shorthand for result_value_type<Result>::type.
template<typename Result>
using result_value_type_t = typename result_value_type<Result>::type;

// result_error_type
//   trait: the error type Error of a DResult<Type, Error>. SFINAE-friendly.
template<typename Result>
struct result_error_type
{
    using type = typename internal::DResultDecomposeHelper<
        typename std::decay<Result>::type>::error_type;
};

// result_error_type_t
//   alias: shorthand for result_error_type<Result>::type.
template<typename Result>
using result_error_type_t = typename result_error_type<Result>::type;

// is_result_value_mapper
//   trait: true if Fn is callable as Fn(const Type&) - the value-side
// handler shape accepted by DResult::map, DResult::and_then, and the ok
// arm of DResult::match. The return type is unconstrained.
template<typename Fn,
         typename Type>
struct is_result_value_mapper
    : internal::is_callable_with_helper<Fn, Type>::type
{};

// is_result_error_mapper
//   trait: true if Fn is callable as Fn(const Error&) - the error-side
// handler shape accepted by DResult::map_err, DResult::or_else, and the
// err arm of DResult::match. The return type is unconstrained.
template<typename Fn,
         typename Error>
struct is_result_error_mapper
    : internal::is_callable_with_helper<Fn, Error>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_result_v
    //   variable: shorthand for is_result<Type>::value. Available only
    // when variable templates are supported (C++14+).
    template<typename Type>
    static constexpr bool is_result_v = is_result<Type>::value;

    // is_result_value_mapper_v
    //   variable: shorthand for is_result_value_mapper<Fn, Type>::value.
    template<typename Fn,
             typename Type>
    static constexpr bool is_result_value_mapper_v =
        is_result_value_mapper<Fn, Type>::value;

    // is_result_error_mapper_v
    //   variable: shorthand for is_result_error_mapper<Fn, Error>::value.
    template<typename Fn,
             typename Error>
    static constexpr bool is_result_error_mapper_v =
        is_result_error_mapper<Fn, Error>::value;
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    // result_type
    //   concept: satisfied by any DResult<U, F> specialization (cv-ref
    // stripped). The C++20 parallel of is_result.
    template<typename Type>
    concept result_type = is_result<Type>::value;

    // result_value_mapper_for
    //   concept: satisfied when Fn is a valid value-side handler for a
    // result whose success type is Type. The C++20 parallel of
    // is_result_value_mapper.
    template<typename Fn,
             typename Type>
    concept result_value_mapper_for = is_result_value_mapper<Fn, Type>::value;

    // result_error_mapper_for
    //   concept: satisfied when Fn is a valid error-side handler for a
    // result whose error type is Error. The C++20 parallel of
    // is_result_error_mapper.
    template<typename Fn,
             typename Error>
    concept result_error_mapper_for = is_result_error_mapper<Fn, Error>::value;
#endif


//==============================================================================
// 3.  FACTORIES
//==============================================================================
//   DUAL DOMAIN.  Like maybe, result lifts uniformly: ok / err and the
// map / map_err / and_then / or_else combinators carry carrier leaves (val_t /
// type_t) as readily as ordinary values, and propagate the err case unchanged.
// Under C++20 - where result's union storage and destructor are constexpr - a
// carrier-holding result is a constant expression, so map / bind fold at
// compile time (and monad_bind / monad_map over result do too; see monad.hpp).
// On the C++17 floor result has a non-trivial destructor and is therefore NOT a
// literal type, so result is a runtime construct there.

// ok
//   function: builds an ok result holding _value. Both Type and Error
// must be specified explicitly because there is no error to deduce from.
template<typename Type,
         typename Error,
         typename Value>
D_NODISCARD D_CONSTEXPR
DResult<Type, Error>
ok(
    Value&& _value
)
{
    return DResult<Type, Error>(
        internal::DOkTag(internal::DOkTag::DConstructTag{}),
        std::forward<Value>(_value));
}

// err
//   function: builds an err result holding _error. Both Type and
// Error must be specified explicitly.
template<typename Type,
         typename Error,
         typename Value>
D_NODISCARD D_CONSTEXPR
DResult<Type, Error>
err(
    Value&& _error
)
{
    return DResult<Type, Error>(
        internal::DErrTag(internal::DErrTag::DConstructTag{}),
        std::forward<Value>(_error));
}


//==============================================================================
// 4.  COMBINATOR FACTORIES
//==============================================================================

NS_INTERNAL

    // DOrValueCombinator
    //   helper: when piped against a result, extracts the value
    // or returns the stored default. (Renamed from or_else to
    // avoid colliding with the method on the class, since the
    // method takes a recovery function rather than a default value.)
    template<typename Default>
    class DOrValueCombinator
    {
    public:
        template<typename DFwd>
        D_CONSTEXPR explicit
        DOrValueCombinator(
            DFwd&& _default
        )
            : m_default(std::forward<DFwd>(_default))
        {}

        template<typename Type,
                 typename Error>
        D_CONSTEXPR
        Type apply(
            const DResult<Type, Error>& _r
        ) const
        {
            return _r.value_or(m_default);
        }

    private:
        Default m_default;
    };

    // DMapErrCombinator
    //   helper: stores an error-transform function; when piped,
    // forwards to DResult::map_err.
    template<typename Function>
    class DMapErrCombinator
    {
    public:
        template<typename FFwd>
        D_CONSTEXPR explicit
        DMapErrCombinator(
            FFwd&& _function
        )
            : m_function(std::forward<FFwd>(_function))
        {}

        template<typename Type,
                 typename Error>
        D_CONSTEXPR
        auto apply(
            const DResult<Type, Error>& _r
        ) const -> decltype(_r.map_err(std::declval<const Function&>()))
        {
            return _r.map_err(m_function);
        }

    private:
        Function m_function;
    };

    // DUnwrapCombinator
    //   helper: stores an error message; on pipe, returns the
    // value or throws std::runtime_error.
    class DUnwrapCombinator
    {
    public:
        explicit
        DUnwrapCombinator(
            std::string _message
        )
            : m_message(std::move(_message))
        {}

        template<typename Type,
                 typename Error>
        Type apply(
            const DResult<Type, Error>& _r
        ) const
        {
            return _r.unwrap(m_message);
        }

    private:
        std::string m_message;
    };

NS_END  // internal

// or_value_with
//   function: combinator that, when piped against a result,
// returns the contained value if ok, otherwise _default.
//   Usage:  r | or_value_with(0)
template<typename Default>
D_NODISCARD D_CONSTEXPR
internal::DOrValueCombinator<typename std::decay<Default>::type>
or_value_with(
    Default&& _default
)
{
    return internal::DOrValueCombinator<
        typename std::decay<Default>::type>(
            std::forward<Default>(_default));
}

// map_err_with
//   function: combinator that, when piped against a result,
// transforms the error side via _function. Ok values pass
// through unchanged.
//   Usage:  r | map_err_with([](int code) { return error_msg(code); })
template<typename Function>
D_NODISCARD D_CONSTEXPR
internal::DMapErrCombinator<typename std::decay<Function>::type>
map_err_with(
    Function&& _function
)
{
    return internal::DMapErrCombinator<
        typename std::decay<Function>::type>(
            std::forward<Function>(_function));
}

// unwrap_with
//   function: combinator that, when piped against a result,
// returns the value or throws std::runtime_error(_message).
inline
internal::DUnwrapCombinator
unwrap_with(
    std::string _message
)
{
    return internal::DUnwrapCombinator(std::move(_message));
}

// operator| (result | combinator)
//   pipeline operator for result combinators. SFINAE-constrained
// to those defined in this module.
template<typename Type,
         typename Error,
         typename Combinator,
         typename =
             decltype(std::declval<const Combinator&>().apply(
                          std::declval<const DResult<Type, Error>&>()))>
D_CONSTEXPR auto
operator|(
    const DResult<Type, Error>& _r,
    Combinator&&                _combinator
)
-> decltype(_combinator.apply(_r))
{
    return _combinator.apply(_r);
}


//==============================================================================
// 5.  MONAD TRAITS SPECIALIZATION
//==============================================================================

// monad_traits<DResult<Type, Error>>
//   specialization: makes result participate in the generic
// monad protocol over the success type Type. The error type Error is
// preserved across map/bind (errors propagate unchanged).
template<typename Type,
         typename Error>
struct monad_traits<DResult<Type, Error>>
{
    using is_specialized = std::true_type;
    using value_type     = Type;
    using error_type     = Error;

    template<typename U>
    using rebind = DResult<U, Error>;

    // unit
    //   lifts a value into result as an ok. The error type is
    // preserved by rebind; no error can be produced by unit alone.
    static D_CONSTEXPR
    DResult<Type, Error> unit(
        Type _value
    )
    {
        return DResult<Type, Error>(
            internal::DOkTag(internal::DOkTag::DConstructTag{}),
            std::move(_value));
    }

    // bind
    //   monadic bind on the success side. Threads the value
    // through _function (which must return a result with the
    // same Error); err propagates unchanged.
    //   D_CONSTEXPR so the generic monad_bind / monad_map fold at
    // compile time over a carrier-holding result under C++20 (runtime
    // on the C++17 floor, where result is not a literal type).
    template<typename Function>
    static D_CONSTEXPR
    auto bind(
        const DResult<Type, Error>& _r,
        Function                   _function
    )
    -> typename std::decay<
        decltype( _function(std::declval<const Type&>()))>::type
    {
        return _r.and_then(_function);
    }
};

// foldable_traits<DResult<Type, Error>>
//   specialization: makes result participate in the generic foldable
// protocol over its success type Type. An ok folds its one value; an err is
// treated as empty (the error is not an element), so fold_left is the
// identity on err - consistent with map / bind, which propagate err
// untouched. Keyed on is_result so the single instance covers every
// DResult<T, E>.
template<typename Result>
struct foldable_traits<
    Result,
    typename std::enable_if<is_result<Result>::value>::type>
{
    using is_specialized = std::true_type;
    using value_type     = typename Result::value_type;

    // fold_left
    //   threads _init through the success value when ok; identity on err.
    //   D_CONSTEXPR so the generic folds fold at compile time over a
    // carrier-holding result under C++20 (runtime on the C++17 floor, where
    // result is not a literal type).
    template<typename Acc,
             typename Function>
    static D_CONSTEXPR_CPP14
    Acc fold_left(
        const Result& _r,
        Acc           _init,
        Function      _function
    )
    {
        if (_r.is_ok())
        {
            return _function(std::move(_init), _r.value());
        }

        return _init;
    }
};

NS_INTERNAL

    // DTraversableOkHelper
    //   helper: wraps a bare value into an ok, used by result's traverse to
    // turn F<B> into F<DResult<B,Error>> via functor_map. A named functor so it
    // can appear in trailing return types on every floor.
    template<typename Value,
             typename Error>
    struct DTraversableOkHelper
    {
        D_CONSTEXPR
        DResult<Value, Error> operator()(
            const Value& _value
        ) const
        {
            return ::djinterp::ok<Value, Error>(_value);
        }
    };

NS_END  // internal

// traversable_traits<DResult<Type, Error>>
//   specialization: result is Traversable over its success side. Traversing an
// ok runs the effect on its value and re-wraps the result in an ok inside the
// effect (F<B> -> F<DResult<B,Error>>); traversing an err injects that same err
// into the effect with pure - the effect F being recovered from the type of
// f's result, so the err branch is well-typed even though f is never called.
// Keyed on is_result.
template<typename Result>
struct traversable_traits<
    Result,
    typename std::enable_if<is_result<Result>::value>::type>
{
    using is_specialized = std::true_type;
    using value_type     = typename Result::value_type;
    using error_type     = typename Result::error_type;

    // traverse
    //   F<DResult<B,Error>> from a DResult<A,Error> and f : A -> F<B>.
    template<typename Function>
    static D_CONSTEXPR_CPP14
    auto traverse(
        const Result& _r,
        Function      _function
    )
    -> decltype(
        ::djinterp::functor_map(
            _function(std::declval<const value_type&>()),
            internal::DTraversableOkHelper<
                applicative_value_type_t<
                    decltype( _function(std::declval<const value_type&>()))>,
                error_type>()))
    {
        using effect_t =
            decltype(_function(std::declval<const value_type&>()));      // F<B>
        using inner_t  = applicative_value_type_t<effect_t>;     // B
        using wrap_t   = internal::DTraversableOkHelper<inner_t, error_type>;
        // F<DResult<B,Error>>
        using result_t = decltype(::djinterp::functor_map(
            std::declval<effect_t>(), std::declval<wrap_t>()));

        if (_r.is_ok())
        {
            return ::djinterp::functor_map(_function(_r.value()), wrap_t());
        }

        return ::djinterp::pure<result_t>(
            ::djinterp::err<inner_t, error_type>(_r.error()));
    }
};

// bifunctor_traits<DResult<Type, Error>>
//   specialization: result is a Bifunctor over (success, error). bimap maps
// the success side with f and the error side with g - exactly map followed by
// map_err - so the one-sided map_first / map_second recover result's own map
// and map_err. Keyed on is_result.
template<typename Result>
struct bifunctor_traits<
    Result,
    typename std::enable_if<is_result<Result>::value>::type>
{
    using is_specialized = std::true_type;
    using first_type     = typename Result::value_type;
    using second_type    = typename Result::error_type;

    // bimap
    //   DResult<f(T), g(E)> from DResult<T, E>.
    template<typename First,
             typename Second>
    static D_CONSTEXPR
    auto bimap(
        const Result& _r,
        First         _f,
        Second        _g
    )
    -> decltype(
        std::declval<const Result&>().map(std::declval<First&>()) .map_err(
            std::declval<Second&>()))
    {
        return _r.map(_f).map_err(_g);
    }
};


//==============================================================================
// 6.  FREE-FUNCTION HELPERS
//==============================================================================

// collect (container of result)
//   function: turns a container of DResult<T, E> into
// DResult<vector<T>, E>. Returns ok(vector) if every element is
// ok, otherwise the first err encountered (short-circuit).
//   SFINAE-constrained (via is_result on the element type) so this
// overload is viable only for containers of result. Without the
// constraint it would collide with the equally-unconstrained
// collect in maybe.hpp - a DResult<T, E> element exposes a nested
// value_type, which is all maybe's collect requires, so both
// overloads would otherwise be ambiguous for a container of result.
template<typename Container,
         typename std::enable_if<
             is_result<typename Container::value_type>::value,
             int>::type = 0>
D_NODISCARD auto
collect(
    const Container& _container
)
-> DResult<std::vector<typename Container::value_type::value_type>,
          typename Container::value_type::error_type>
{
    using element_t = typename Container::value_type;
    using inner_t   = typename element_t::value_type;
    using error_t   = typename element_t::error_type;
    using out_t     = DResult<std::vector<inner_t>, error_t>;

    std::vector<inner_t> result_vec;

    for (const auto& element : _container)
    {
        if (element.is_err())
        {
            return out_t(internal::DErrTag(
                internal::DErrTag::DConstructTag{}),
                element.error());
        }

        result_vec.push_back(element.value());
    }

    return out_t(internal::DOkTag(
        internal::DOkTag::DConstructTag{}),
        std::move(result_vec));
}

// combine (binary)
//   function: combines two results via a binary function. Returns
// ok(f(a, b)) if both are ok. Otherwise returns the first err.
// Useful for "two-input" operations where either input may fail.
template<typename A,
         typename B,
         typename Error,
         typename Function>
D_NODISCARD
auto
combine(
    const DResult<A, Error>& _ra,
    const DResult<B, Error>& _rb,
    Function                 _function
)
-> DResult<
    typename std::decay<
        decltype(
            _function(std::declval<const A&>(),
                      std::declval<const B&>()))>::type,
    Error>
{
    using out_value_t = typename std::decay<decltype(
        _function(std::declval<const A&>(),
                  std::declval<const B&>()))>::type;
    using out_t = DResult<out_value_t, Error>;

    if (_ra.is_err())
    {
        return out_t(internal::DErrTag(
            internal::DErrTag::DConstructTag{}),
            _ra.error());
    }

    if (_rb.is_err())
    {
        return out_t(internal::DErrTag(
            internal::DErrTag::DConstructTag{}),
            _rb.error());
    }

    return out_t(internal::DOkTag(
        internal::DOkTag::DConstructTag{}),
        _function(_ra.value(), _rb.value()));
}

// to_maybe
//   function: converts a result into a maybe by discarding the
// error. Lossy; use only when the caller does not care about
// the failure reason.
template<typename Type,
         typename Error>
D_NODISCARD
DMaybe<Type>
to_maybe(
    const DResult<Type, Error>& _r
)
{
    return _r.ok();
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_FUNCTIONAL_RESULT_HPP

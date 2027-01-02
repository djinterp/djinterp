/*******************************************************************************
* djinterp [parse]                                                 selective.hpp
*
* Selective protocol: select, branch, ifS — between Applicative and Monad.
*   A Selective applicative sits between Applicative and Monad in the
* power hierarchy.  Applicative composes effects in lock-step; Monad
* lets later effects depend on earlier values; Selective allows
* *static* branching — choosing between two effects based on the
* shape (Left vs Right) of an earlier result, while keeping both
* branches statically visible.  The single obligation is
*
*     select :: f (either L R) -> f (L -> R) -> f R
*
* — given an effectful Either and an effectful handler that knows
* how to turn an L into an R, run the discriminant first; if it is
* Right r, keep r; if it is Left l, run the handler and apply it.
* Crucially the handler remains a static F-action regardless of
* which arm is taken: both arms remain in the program structure
* even when only one is executed, which is what makes Selective the
* maximal-inspection branching layer.
*
*   `branch` and `ifS` are derived once from `select`; the protocol
* trait specialises like the other algebra protocols (functor,
* applicative, monad, alternative, traversable) — `selective_traits
* <F, Enable = void>` with the SFINAE hook so a monad bridge picks
* up every Monad as a Selective without per-type code.
*
*   NOTE on the free construction.  The formal `free_selective<F,
* A>` (= the free Selective from any Functor F) requires hiding an
* existential X behind the Select constructor, which in C++ needs
* a virtual-node-dispatch pattern that fully type-erases X while
* still supporting downstream map / ap operations.  That elaboration
* is intentionally deferred: this header carries the protocol and
* generic operations only, and downstream code wanting a free
* construction over F can instead express the same selective
* programs via this header's `selective_select` on any Monad
* (e.g. `DParser<R, E>`).  When `free_selective<F, A>` lands as a
* follow-up, no call site that uses the protocol surface here will
* change.
*
* CONTENTS
*   I.    either<L, R>                       discriminated union
*   II.   selective_traits<F, Enable>       protocol
*   III.  is_selective + Selective concept
*   IV.   selective_traits<M>  monad bridge  every monad is selective
*   V.    selective_select                   protocol entry point
*   VI.   selective_branch / selective_if_s / selective_when_s
*                                            derived combinators
*
* HOW TO USE
* ----------
*   Use select, branch or ifS to choose between two effects on the shape of an
* earlier result, both branches staying visible.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/selective.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  either<L, R>
    ------------
2.  selective_traits  (primary)
    ---------------------------
3.  is_selective + Selective concept
    --------------------------------
4.  selective_traits<M>  monad bridge
    ---------------------------------
5.  selective_select
    ----------------
6.  selective_branch / selective_if_s / selective_when_s
    ----------------------------------------------------
*/

#ifndef DJINTERP_PARSE_SELECTIVE_HPP
#define DJINTERP_PARSE_SELECTIVE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::enable_if, std::decay, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../../cpp/djinterp.hpp"                // framework root
#include "../../../cpp/functional/functor.hpp"      // rebind
#include "../../../cpp/functional/applicative.hpp"  // rebind, pure
#include "../../../cpp/functional/monad.hpp"        // is_monad,
                                                    // monad_value_type


NS_DJINTERP


//==============================================================================
// 1.  either<L, R>
//==============================================================================

// DEither
//   class: a discriminated union with a distinguished Left and a
// Right arm.  The Selective protocol's discriminant — select
// chooses behaviour based on whether the value is Left or Right.
//
//   Value-semantic, copyable, default-constructs to a Left of a
// default L.  Comparison is by tag-then-arm.
template<typename L,
         typename R>
class DEither
{
public:
    using left_type  = L;
    using right_type = R;

    DEither()
        : m_is_left(true),
          m_left   (),
          m_right  ()
    {}

    D_NODISCARD static
    DEither left(
        const L& _l
    )
    {
        DEither e;
        e.m_is_left = true;
        e.m_left    = _l;

        return e;
    }

    D_NODISCARD static
    DEither right(
        const R& _r
    )
    {
        DEither e;
        e.m_is_left = false;
        e.m_right   = _r;

        return e;
    }

    D_NODISCARD
    bool is_left() const D_NOEXCEPT
    {
        return m_is_left;
    }

    D_NODISCARD
    bool is_right() const D_NOEXCEPT
    {
        return !m_is_left;
    }

    D_NODISCARD
    const L& left_value() const
    {
        return m_left;
    }

    D_NODISCARD
    const R& right_value() const
    {
        return m_right;
    }

private:
    bool m_is_left;
    L    m_left;
    R    m_right;
};

template<typename L,
         typename R>
inline
bool operator==(
    const DEither<L, R>& _a,
    const DEither<L, R>& _b
)
{
    if (_a.is_left() != _b.is_left())
    {
        return false;
    }

    if (_a.is_left())
    {
        return (_a.left_value() == _b.left_value());
    }

    return (_a.right_value() == _b.right_value());
}

template<typename L,
         typename R>
inline
bool operator!=(
    const DEither<L, R>& _a,
    const DEither<L, R>& _b
)
{
    return (!(_a == _b));
}


//==============================================================================
// 2.  selective_traits  (primary)
//==============================================================================

// selective_traits
//   trait: protocol for the Selective applicative.  A conforming
// specialisation provides
//
//     using is_specialized = std::true_type;
//     using value_type     = ...                       inner A
//     template<typename U> using rebind = F<U>;
//
//     // select : F<either<L, R>> -> F<L -> R> -> F<R>
//     template<typename DiscEffect, typename FunctionEffect>
//     static F<R> select(
//         const DiscEffect&     disc,
//         const FunctionEffect& handler
//     );
//
//   select is called with its two effects alone, so it reads L and R from the
// discriminant's value type, DEither<L, R>: a parameter spelled as a rebind of
// F would leave nothing to deduce them from.
//   The second template parameter is a SFINAE hook so a monad-to-
// selective bridge can supply the protocol for every Monad without
// per-type specialisation.  The primary is left undefined so use
// on a non-selective produces a clean resolution error.
template<typename Selective,
         typename Enable = void>
struct selective_traits;


//==============================================================================
// 3.  is_selective + Selective concept
//==============================================================================

NS_INTERNAL

    // is_selective_helper
    //   helper: SFINAE detector for whether selective_traits<T> is
    // specialised.  Looks for the is_specialized marker every
    // specialisation provides.
    template<typename Type>
    struct is_selective_helper
    {
    private:
        template<typename T>
        static auto test(int)
            -> decltype(
                typename selective_traits<T>::is_specialized{},
                std::true_type{});

        template<typename>
        static
        std::false_type test(
            ...
        );

    public:
        using type = decltype(test<Type>(0));
    };

NS_END  // internal

// is_selective
//   trait: true iff Type has a specialised selective_traits.
template<typename Type>
struct is_selective
    : internal::is_selective_helper<
          typename std::decay<Type>::type>::type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static constexpr bool is_selective_v =
        is_selective<Type>::value;
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Selective
    //   concept: satisfied when Type is a specialised selective.
    template<typename Type>
    concept Selective = is_selective<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 4.  selective_traits<M>  monad bridge
//==============================================================================

// selective_traits<Monad>
//   specialisation: every monad is a selective.  select is bind
// followed by case-analysis: on Right return pure(r), on Left bind
// the handler and apply it.  Provided here so maybe, result,
// parser, and any future monad participate as selectives with no
// per-type code.  Concrete carriers wishing a non-monadic selective
// instance supply a non-overlapping specialisation.
template<typename Monad>
struct selective_traits<
    Monad,
    typename std::enable_if<is_monad<Monad>::value>::type>
{
    using is_specialized = std::true_type;
    using value_type     = typename monad_value_type<Monad>::type;

    template<typename U>
    using rebind = typename monad_rebind<Monad, U>::type;

    // select
    //   function: select by monadic bind. The handler is run where the
    // discriminant is Left, and there alone. L and R are the discriminant's
    // own, and the handler's value is anything that takes an L and gives what
    // an R is made from.
    template<typename DiscEffect,
             typename FunctionEffect>
    static
    typename monad_rebind<
        DiscEffect,
        typename monad_value_type<DiscEffect>::type::right_type>::type
    select(
        const DiscEffect&     _disc,
        const FunctionEffect& _handler
    )
    {
        using either_t   = typename monad_value_type<DiscEffect>::type;
        using left_t     = typename either_t::left_type;
        using right_t    = typename either_t::right_type;
        using function_t = typename monad_value_type<FunctionEffect>::type;
        using r_effect   = typename monad_rebind<DiscEffect, right_t>::type;

        return ::djinterp::monad_bind(
            _disc,
            [_handler](const either_t& _either) -> r_effect
            {
                // a Right is the answer, and the handler is not run
                if (_either.is_right())
                {
                    return ::djinterp::pure<r_effect>(_either.right_value());
                }

                const left_t left = _either.left_value();

                return ::djinterp::monad_bind(
                    _handler,
                    [left](const function_t& _function) -> r_effect
                    {
                        return ::djinterp::pure<r_effect>(
                            static_cast<right_t>(_function(left)));
                    });
            });
    }
};


//==============================================================================
// 5.  selective_select
//==============================================================================

// selective_select
//   function: the protocol entry point.  Delegates to
// selective_traits<F>::select after verifying participation.
template<typename DiscEffect,
         typename FunctionEffect>
D_NODISCARD
auto selective_select(
    const DiscEffect&     _disc,
    const FunctionEffect& _handler
) -> decltype(selective_traits<DiscEffect>::select(_disc,
                                                    _handler))
{
    D_STATIC_ASSERT(is_selective<DiscEffect>::value,
                    "selective_select: DiscEffect must be a "
                    "registered selective");

    return selective_traits<DiscEffect>::select(_disc,
                                                _handler);
}


//==============================================================================
// 6.  selective_branch / selective_if_s / selective_when_s
//==============================================================================

// selective_branch
//   function: dual face of select — given a discriminant F<either<
// L, R>> and two handler effects F<L → C> and F<R → C>, run the
// appropriate handler depending on the arm.  Implemented by two
// nested selects: the first reshapes the Either so the second can
// route the surviving arm through the Right handler.
template<typename DiscEffect,
         typename LeftEffect,
         typename RightEffect>
D_NODISCARD
auto selective_branch(
    const DiscEffect&  _disc,
    const LeftEffect&  _fl,
    const RightEffect& _fr
) -> typename monad_rebind<
       DiscEffect,
       typename std::decay<
           decltype(std::declval<
                        const typename monad_value_type<LeftEffect>::type&>()(
               std::declval<
                   const typename monad_value_type<
                       DiscEffect>::type::left_type&>()))>::type>::type
{
    using disc_value = typename monad_value_type<DiscEffect>::type;
    using left_t     = typename disc_value::left_type;
    using right_t    = typename disc_value::right_type;
    using function_t = typename monad_value_type<LeftEffect>::type;
    using out_t      = typename std::decay<
        decltype(std::declval<const function_t&>()(
            std::declval<const left_t&>()))>::type;
    using either_t   = DEither<right_t, out_t>;
    using mid_effect = typename monad_rebind<DiscEffect, either_t>::type;

    // first, the Left arm: its handler's answer is a Right, and a Right of the
    // discriminant's goes on as a Left, for the select below
    const mid_effect mid = ::djinterp::monad_bind(
        _disc,
        [_fl](const disc_value& _either) -> mid_effect
        {
            // the Right arm's value waits for its handler
            if (_either.is_right())
            {
                return ::djinterp::pure<mid_effect>(
                    either_t::left(_either.right_value()));
            }

            const left_t left = _either.left_value();

            return ::djinterp::monad_bind(
                _fl,
                [left](const function_t& _function) -> mid_effect
                {
                    return ::djinterp::pure<mid_effect>(
                        either_t::right(_function(left)));
                });
        });

    // then the Right arm, by its own handler
    return selective_select(mid,
                            _fr);
}

// selective_if_s
//   function: ifS — a Boolean-discriminated branch.  Given F<bool>,
// F<A>, F<A>, return whichever branch the bool selects.  Unlike
// the pure-applicative `if`, only the chosen branch is run.
template<typename CondEffect,
         typename ThenEffect,
         typename ElseEffect>
D_NODISCARD
auto selective_if_s(
    const CondEffect& _cond,
    const ThenEffect& _then,
    const ElseEffect& _else
) -> ThenEffect
{
    D_STATIC_ASSERT(is_selective<CondEffect>::value,
                    "selective_if_s: CondEffect must be selective");

    return ::djinterp::monad_bind(
        _cond,
        [_then, _else](bool _b) -> ThenEffect
        {
            // one effect or the other, never both
            if (_b)
            {
                return _then;
            }

            return _else;
        });
}

// selective_when_s
//   function: whenS — run the effect only when the condition is
// true; otherwise leave it.  Returns a bool indicating whether the
// effect was run.
template<typename CondEffect,
         typename Effect>
D_NODISCARD
auto selective_when_s(
    const CondEffect& _cond,
    const Effect&     _eff
) -> typename monad_rebind<CondEffect, bool>::type
{
    using r_effect = typename monad_rebind<CondEffect, bool>::type;

    return ::djinterp::monad_bind(
        _cond,
        [_eff](bool _b) -> r_effect
        {
            // the effect runs, and its value is let go
            if (_b)
            {
                return ::djinterp::monad_bind(
                    _eff,
                    [](const typename Effect::value_type& /*_v*/)
                        -> r_effect
                    {
                        return ::djinterp::pure<r_effect>(true);
                    });
            }

            return ::djinterp::pure<r_effect>(false);
        });
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_SELECTIVE_HPP

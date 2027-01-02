/*******************************************************************************
* djinterp [parse]                                               digit_prism.hpp
*
* Worked example: the prism as cata / ana over a live polynomial functor.
*   The smallest non-trivial μF that exercises the whole apparatus:
*
*       D            = std::vector<char>            (a list of digits)
*       F(A)         = 1 + (char × A)               the list base functor
*       D ≅ μF       with 1 = nil,  cons = char × A
*
*   compose = cata[φ] : μF → Σ*      φ : F(Σ*) → Σ*   (this file's algebra)
*   parse   =  ana(partial) : Σ* ⇀ μF                 many(digit())
*   unfold  =  ana[ψ]  : Σ* → μF      ψ : Σ* → F(Σ*)   (the *total* dual)
*
*   Two things this example is meant to prove, in running code:
*
*   1. The base functor F is built entirely from the poly_* vocabulary
*      (polynomial.hpp) -
*
*          list_base<A> =
*              poly_sum< poly_unit<A>,
*                        poly_product< poly_const<char, A>,
*                                      poly_var<A> > >
*
*      - so F is a genuine, registered Functor, and `compose` is a
*      real catamorphism (functional/recursion.hpp's cata) rather
*      than a hand-rolled recursive hook.  The recursive position is
*      the poly_var<A>; cata threads the fold through exactly there.
*
*   2. Because the fold is cata over recursive_traits<D>, the *very
*      same* structure map serves every interpretation.  `compose`
*      hands cata a print algebra; an evaluator hands it an
*      arithmetic algebra; a pretty-printer a layout algebra - with
*      no change to the recursion.  Swapping the algebra is the only
*      edit.  (An eval algebra is given in section V to discharge
*      exactly this claim.)
*
*   The carrier stays a plain std::vector<char> - recursive_traits /
* corecursive_traits expose it as an F-layer via head/tail, so no
* rewrite into an explicit fixed point is needed.  That is the point
* of the structure-map approach: native carriers participate as-is.
*
*   USAGE
*       using namespace djinterp::parse;
*       using namespace djinterp::parse::example;
*
*       auto p = make_digit_prism();
*       // ana : "123" -> ['1','2','3']
*       digit_list t = unfold_digits("123");
*       // cata : ['1','2','3'] -> "123"
*       std::string s = p.compose(t);
*       // back == t
*       parse_result<digit_list> back = p.parse(s);
*       // cata (another algebra) -> 123
*       long n = eval_digits(t);
*
* HOW TO USE
* ----------
*   Read it as a worked example: make_digit_prism() gives the prism,
* unfold_digits and compose go between text and the digit list, and parse comes
* back.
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
* path:      /inc/djinterp/modules/parse/cpp/digit_prism.hpp
* link(s):   ch-parsing.tex, ch-recursion.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  the carrier and its base functor
    --------------------------------
2.  the structure maps  (recursive_traits / corecursive_traits)
    -----------------------------------------------------------
3.  the print algebra + the prism
    -----------------------------
4.  the dual:  ana[ψ] - build the list by unfolding a string
    --------------------------------------------------------
5.  swap the algebra, keep the recursion:  an evaluator
    ---------------------------------------------------
*/

#ifndef DJINTERP_PARSE_DIGIT_PRISM_HPP
#define DJINTERP_PARSE_DIGIT_PRISM_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"               // framework root
#include "../../../cpp/functional/recursion.hpp"   // recursive_traits,
                                                   // corecursive_traits
#include "parse.hpp"                               // NS_PARSE
#include "parser/parser.hpp"                       // DParser
#include "primitives.hpp"                          // digit
#include "parser/combinators.hpp"                  // many
#include "../../../cpp/functional/polynomial.hpp"  // poly_var, poly_unit
#include "prism.hpp"                               // compose_traits, DPrism


//==============================================================================
// 1.  the carrier and its base functor
//==============================================================================

NS_DJINTERP
NS_PARSE

namespace example
{

// DDigitList
//   alias: the carrier D - a sequence of ASCII decimal digits.
using DDigitList = std::vector<char>;

// DListBase
//   alias: the base functor F(A) = 1 + (char × A), spelled in the
// poly_* vocabulary.  The left arm is nil (poly_unit); the right
// arm is cons: a head char (poly_const, X phantom) times a tail
// (poly_var, the recursive position).  Because every constituent
// is a registered Functor, list_base<A> is one too - which is what
// lets cata fold it.
template<typename A>
using DListBase =
    DPolySum< DPolyUnit<A>,
              DPolyProduct< DPolyConst<char, A>,
                            DPolyVar<A> > >;

}  // namespace example

NS_END  // parse
NS_END  // djinterp


//==============================================================================
// 2.  the structure maps  (recursive_traits / corecursive_traits)
//==============================================================================
//   These live at djinterp:: scope, beside the recursion-scheme
// primaries.  They say "digit_list IS a mu(list_base)" by exposing
// one layer in each direction - project peels head/tail, embed
// prepends.  With them in place, cata and ana work over digit_list
// with no further glue.

NS_DJINTERP

// recursive_traits<digit_list>
//   specialisation: the fold-side structure map.  project reads one
// layer of F from the vector - nil when empty, else cons(front,
// rest) - with the tail carried in the poly_var recursive slot.
template<>
struct recursive_traits< ::djinterp::parse::example::DDigitList, void>
{
    using is_specialized = std::true_type;

    template<typename A>
    using base = ::djinterp::parse::example::DListBase<A>;

    static
    ::djinterp::parse::example::DListBase<
        ::djinterp::parse::example::DDigitList>
    project(
        const ::djinterp::parse::example::DDigitList& _v
    )
    {
        namespace ex = ::djinterp::parse::example;
        namespace ps = ::djinterp::parse;

        using carrier = ex::DDigitList;
        using nil_t   = ::djinterp::DPolyUnit<carrier>;
        using head_t  = ::djinterp::DPolyConst<char, carrier>;
        using tail_t  = ::djinterp::DPolyVar<carrier>;
        using cons_t  = ::djinterp::DPolyProduct<head_t, tail_t>;
        using layer_t = ex::DListBase<carrier>;

        if (_v.empty())
        {
            return layer_t::inj_left(nil_t());
        }

        carrier rest(_v.begin() + 1, _v.end());

        return layer_t::inj_right(
            cons_t(head_t(_v.front()), tail_t(rest)));
    }
};

// corecursive_traits<digit_list>
//   specialisation: the build-side structure map.  embed assembles
// one vector from an F-layer whose children are already vectors -
// nil yields the empty vector, cons prepends the head to the tail.
template<>
struct corecursive_traits< ::djinterp::parse::example::DDigitList, void>
{
    using is_specialized = std::true_type;

    template<typename A>
    using base = ::djinterp::parse::example::DListBase<A>;

    static
    ::djinterp::parse::example::DDigitList embed(
        const ::djinterp::parse::example::DListBase<
            ::djinterp::parse::example::DDigitList>& _layer
    )
    {
        namespace ex = ::djinterp::parse::example;

        using carrier = ex::DDigitList;

        if (_layer.m_is_left)
        {
            return carrier();
        }

        char           head = _layer.m_right.m_first.m_content;
        const carrier& rest = _layer.m_right.m_second.m_content;

        carrier out;
        out.reserve(rest.size() + 1);
        out.push_back(head);
        out.insert(out.end(), rest.begin(), rest.end());

        return out;
    }
};

NS_END  // djinterp


//==============================================================================
// 3.  the print algebra + the prism
//==============================================================================

NS_DJINTERP
NS_PARSE

// compose_traits<digit_list, char>
//   specialisation: the print algebra φ : F(Σ*) → Σ*.  It sees ONE
// layer whose recursive child has already been rendered to a string
// by the surrounding cata: nil -> "", cons(head, tail_string) ->
// head ++ tail_string.  No recursion here - that is cata's job.
template<>
struct compose_traits<example::DDigitList, char>
{
    using is_specialized = std::true_type;

    static
    std::string algebra(
        const recursive_traits<example::DDigitList>::template base<
            std::string>& _layer
    )
    {
        if (_layer.m_is_left)
        {
            return std::string();
        }

        char               head = _layer.m_right.m_first.m_content;
        const std::string& tail = _layer.m_right.m_second.m_content;

        std::string out;
        out.reserve(tail.size() + 1);
        out.push_back(head);
        out.append(tail);

        return out;
    }
};

namespace example
{

// make_digit_parser
//   factory: the parse leg - many(digit()) collecting a digit_list.
D_NODISCARD inline
DParser<DDigitList, char> make_digit_parser()
{
    return DParser<DDigitList, char>(many(digit()));
}

// make_digit_prism
//   factory: bundles the parse leg with the compose leg.  The
// compose leg is cata[φ] over recursive_traits<digit_list> with
// φ = compose_traits<digit_list>::algebra - supplied automatically
// by make_prism_via_traits.
D_NODISCARD inline
DPrism<DDigitList, char> make_digit_prism()
{
    return make_prism_via_traits<DDigitList, char>(
        make_digit_parser());
}


//==============================================================================
// 4.  the dual:  ana[ψ] - build the list by unfolding a string
//==============================================================================

// digit_coalgebra
//   function: the F-coalgebra ψ : Σ* → F(Σ*).  One unfold step:
// empty string -> nil, else cons(first char, rest string).  The
// tail seed rides in the poly_var slot, mirroring project exactly.
D_NODISCARD inline
DListBase<std::string> digit_coalgebra(
    const std::string& _s
)
{
    using nil_t   = DPolyUnit<std::string>;
    using head_t  = DPolyConst<char, std::string>;
    using tail_t  = DPolyVar<std::string>;
    using cons_t  = DPolyProduct<head_t, tail_t>;
    using layer_t = DListBase<std::string>;

    if (_s.empty())
    {
        return layer_t::inj_left(nil_t());
    }

    return layer_t::inj_right(
        cons_t(head_t(_s[0]), tail_t(_s.substr(1))));
}

// unfold_digits
//   function: ana[ψ] : Σ* → μF.  The total dual of parse - it
// unfolds a string into a digit_list via corecursive_traits<
// digit_list>::embed.  (parse is the *partial* ana, defined only on
// the digit language; this total one accepts any string char-for-
// char.)  A round trip unfold_digits then compose is the identity
// on strings, witnessing the ana/cata duality directly.
D_NODISCARD inline
DDigitList unfold_digits(
    const std::string& _s
)
{
    return ::djinterp::ana<DDigitList, std::string>(
        digit_coalgebra, _s);
}


//==============================================================================
// 5.  swap the algebra, keep the recursion:  an evaluator
//==============================================================================
//   Nothing above is compose-specific except `algebra`.  To show
// that, here is a *different* fold over the *same* recursive_traits<
// digit_list> - it reads the digit list as a base-10 numeral.
// There is no new recursion: eval_digits is cata again, with an
// arithmetic algebra in place of the print algebra.  This is the
// "compose and evaluate are one catamorphism" claim, discharged.

NS_INTERNAL

    // DEvalAcc
    //   the value carried up the fold: the numeric value of the
    // suffix seen so far, plus the place multiplier for the next
    // (more significant) digit, i.e. 10^(length of that suffix).
    struct DEvalAcc
    {
        long m_value;
        long m_scale;

        DEvalAcc()
            : m_value(0),
              m_scale(1)
        {}

        DEvalAcc(
            long _v,
            long _s
        )
            : m_value(_v),
              m_scale(_s)
        {}
    };

    // digit_value_algebra
    //   the F-algebra for base-10 evaluation.  nil -> (0, 1);
    // cons(d, (v, m)) -> ( d*m + v , m*10 ) - the fold arrives
    // tail-first, so the head is the most significant digit and its
    // place value is the tail's accumulated scale.
    inline
    DEvalAcc digit_value_algebra(
        const recursive_traits<example::DDigitList>::template base<
            DEvalAcc>& _layer
    )
    {
        if (_layer.m_is_left)
        {
            return DEvalAcc(0, 1);
        }

        char            head = _layer.m_right.m_first.m_content;
        const DEvalAcc& tail = _layer.m_right.m_second.m_content;

        long digit = static_cast<long>(head - '0');

        return DEvalAcc(
            (digit * tail.m_scale) + tail.m_value,
            tail.m_scale * 10);
    }

NS_END  // internal

// eval_digits
//   function: cata over the SAME structure map, arithmetic algebra.
// Reads the digit list as a base-10 integer.  ['1','2','3'] -> 123.
D_NODISCARD inline
long eval_digits(
    const DDigitList& _v
)
{
    internal::DEvalAcc r =
        ::djinterp::cata<internal::DEvalAcc, DDigitList>(
            internal::digit_value_algebra, _v);

    return r.m_value;
}

}  // namespace example

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_DIGIT_PRISM_HPP

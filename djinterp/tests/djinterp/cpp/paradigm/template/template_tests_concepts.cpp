/*******************************************************************************
* djinterp [paradigm]                                template_tests_concepts.cpp
*
*   Section 5: the C++20 concept parallels, following the module's trait-triple
* convention - where an is_X trait exists, a concept lives alongside it.
*
*   A concept is only worth having if it is SOUND: if it admits a type, that
* type must actually work where the concept gates it.  That is the whole burden
* of this section, and it is why
* tests_concept_transformation_for_rejects_non_const_callable is here rather
* than being treated as a duplicate of the trait test.  The algebra stores F by
* value and invokes it from const member functions, so a functor whose
* operator() is non-const cannot be held.  With the shipped detector - which
* probed _Fn as an rvalue - `transformation_for` ADMITTED such a functor, and
* the contradiction surfaced as a hard error deep inside DTransformerHelper /
* DTemplateSystem.  A constraint that accepts what the constrained code then
* rejects is precisely the failure mode concepts exist to prevent.
*
*   The whole section is gated on D_ENV_CPP_FEATURE_LANG_CONCEPTS.  On a dialect
* without concepts the predicates stand down and report success, so the module
* spec is identical across dialects and the runner needs no conditional wiring.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/template/template_tests_concepts.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <type_traits>  // std::true_type, std::false_type
#include <utility>      // std::declval
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "template_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

namespace
{
    // build_system
    //   fixture: a template CONSTRAINED by the concept under test.  Its only
    // job is to be SFINAE-friendly at the call site, so the suite can ask
    // "would this call compile?" without the answer being a hard error.  If the
    // concept is sound, this is callable for exactly the types the algebra can
    // hold.
    template<typename _Fn>
        requires transformation_for<_Fn, carrier>
    auto
    build_system(
        _Fn _fn
    )
    {
        return make_template_system<carrier>(_fn);
    }

    // buildable
    //   trait: true iff build_system(_Fn{}) is a valid call - i.e. iff the
    // constraint admits _Fn.  Detected, not asserted, so a rejection is an
    // answer rather than a compile error.
    template<typename _Fn,
             typename = void>
    struct buildable : std::false_type
    {};

    template<typename _Fn>
    struct buildable<_Fn,
                     std::void_t<decltype(build_system(std::declval<_Fn>()))>>
        : std::true_type
    {};
}

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

/*
tests_concept_transformation_for
  Verifies the concept admits a transformation.
  Tests the following:
  - a correctly-shaped F satisfies transformation_for over the carrier
  - so does one whose sink is not the carrier, and a lambda of the same shape
  - a unary callable and an uncallable do not
*/
bool
tests_concept_transformation_for()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    auto lambda = [](const carrier& _bound_template, const carrier& _source)
    {
        return _bound_template + _source;
    };

    D_STATIC_ASSERT((transformation_for<concat, carrier>),
                    "concat is a transformation");
    D_STATIC_ASSERT((transformation_for<total_len, carrier>),
                    "sigma need not be tau");
    D_STATIC_ASSERT((transformation_for<decltype(lambda), carrier>),
                    "a lambda qualifies");

    D_STATIC_ASSERT((!transformation_for<DUnaryOnly, carrier>),
                    "a unary callable does not");
    D_STATIC_ASSERT((!transformation_for<not_callable, carrier>),
                    "nor does an uncallable");

    return ( (transformation_for<concat, carrier>) &&
             (!transformation_for<DUnaryOnly, carrier>) );
#else
    // no concepts on this dialect; the parallel traits are covered in section
    // 1.
    return true;
#endif
}

/*
tests_concept_transformation_for_rejects_non_const_callable
  Verifies the concept is SOUND: it must not admit a functor the algebra cannot
  hold.  DTransformerHelper and DTemplateSystem store F by value and invoke it
  from const member functions, so a non-const-callable functor is unusable - and
  a concept that admitted it would push the failure from the constraint (where
  it belongs, as a clean "constraints not satisfied") into the guts of the
  algebra. Tests the following:
  - DMutableBinary does NOT satisfy transformation_for
  - a template constrained on the concept is therefore NOT callable with it
  - the same constrained template IS callable with a const-callable F, so the
    constraint is discriminating rather than merely restrictive
*/
bool
tests_concept_transformation_for_rejects_non_const_callable()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    D_STATIC_ASSERT((!transformation_for<DMutableBinary, carrier>),
                    "the algebra invokes F from a const member; the concept "
                    "must not admit a non-const-callable functor");
    D_STATIC_ASSERT((transformation_for<concat, carrier>),
                    "while the const-callable counterpart is admitted");

    // the constraint really gates the call, and it gates it the right way round
    D_STATIC_ASSERT(!buildable<DMutableBinary>::value,
                    "a constrained template rejects it AT THE CONSTRAINT");
    D_STATIC_ASSERT(buildable<concat>::value,
                    "and accepts a transformation the algebra can hold");

    return ( (!transformation_for<DMutableBinary, carrier>)  &&
             (transformation_for<concat, carrier>)           &&
             (!buildable<DMutableBinary>::value)             &&
             (buildable<concat>::value) );
#else
    return true;
#endif
}

/*
tests_concept_source_transformer_for
  Verifies the concept admits a source-transformer F_t.
  Tests the following:
  - a unary callable over the carrier satisfies source_transformer_for
  - the F_t that instantiate returns satisfies it - the module's own product
  - a binary transformation does not
*/
bool
tests_concept_source_transformer_for()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    auto transformer = instantiate(concat(),
                                   carrier("greet"));

    D_STATIC_ASSERT((source_transformer_for<DUnaryOnly, carrier>),
                    "a unary callable is an F_t");
    D_STATIC_ASSERT((source_transformer_for<measure, carrier>),
                    "sigma need not be tau");
    D_STATIC_ASSERT((source_transformer_for<decltype(transformer), carrier>),
                    "and instantiate's own product qualifies");

    D_STATIC_ASSERT((!source_transformer_for<concat, carrier>),
                    "a binary F is not an F_t");
    D_STATIC_ASSERT((!source_transformer_for<not_callable, carrier>),
                    "nor is an uncallable");

    return ( (source_transformer_for<decltype(transformer), carrier>) &&
             (!source_transformer_for<concat, carrier>) );
#else
    return true;
#endif
}

/*
tests_concept_source_transformer_for_rejects_non_const_callable
  Verifies the source-transformer concept is sound for the same reason: the
  kleisli helpers store their parsers by value and invoke them from const member
  functions, and the canonical F_t (DTransformerHelper) is itself
  const-callable. Tests the following:
  - DMutableUnary does NOT satisfy source_transformer_for
  - the const-callable counterpart does
*/
bool
tests_concept_source_transformer_for_rejects_non_const_callable()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    D_STATIC_ASSERT((!source_transformer_for<DMutableUnary, carrier>),
                    "an F_t is stored and invoked from a const member");
    D_STATIC_ASSERT((source_transformer_for<DUnaryOnly, carrier>),
                    "the const-callable counterpart is admitted");

    return ( (!source_transformer_for<DMutableUnary, carrier>) &&
             (source_transformer_for<DUnaryOnly, carrier>) );
#else
    return true;
#endif
}

/*
tests_concept_parse_outcome_c
  Verifies the concept admits the parser sink.
  Tests the following:
  - every DParseOutcome specialization satisfies parse_outcome_c
  - unrelated types do not
  - the sink a real parser produces satisfies it
*/
bool
tests_concept_parse_outcome_c()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    using produced = source_transformer_sink_t<DDigitP, carrier>;

    D_STATIC_ASSERT(parse_outcome_c<DIntOutcome>,
                    "a parse_outcome satisfies the concept");
    D_STATIC_ASSERT(parse_outcome_c<DCharOutcome>,
                    "for any specialization");
    D_STATIC_ASSERT(parse_outcome_c<produced>,
                    "including the sink a real parser produces");

    D_STATIC_ASSERT(!parse_outcome_c<int>,
                    "an unrelated type does not");
    D_STATIC_ASSERT(!parse_outcome_c<carrier>,
                    "nor does the carrier");

    return ( (parse_outcome_c<DIntOutcome>) &&
             (!parse_outcome_c<int>) );
#else
    return true;
#endif
}

/*
tests_concepts_agree_with_their_traits
  Verifies the trait-triple convention holds: each concept is exactly its trait,
  with no drift between the two spellings.
  Tests the following:
  - transformation_for agrees with is_transformation, positive and negative
  - source_transformer_for agrees with is_source_transformer
  - parse_outcome_c agrees with is_parse_outcome
*/
bool
tests_concepts_agree_with_their_traits()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    D_STATIC_ASSERT((transformation_for<concat, carrier> ==
                     is_transformation<concat, carrier>::value),
                    "transformation_for == is_transformation (positive)");
    D_STATIC_ASSERT((transformation_for<DMutableBinary, carrier> ==
                     is_transformation<DMutableBinary, carrier>::value),
                    "transformation_for == is_transformation (negative)");

    D_STATIC_ASSERT((source_transformer_for<DUnaryOnly, carrier> ==
                     is_source_transformer<DUnaryOnly, carrier>::value),
                    "source_transformer_for == is_source_transformer "
                    "(positive)");
    D_STATIC_ASSERT((source_transformer_for<DMutableUnary, carrier> ==
                     is_source_transformer<DMutableUnary, carrier>::value),
                    "source_transformer_for == is_source_transformer "
                    "(negative)");

    D_STATIC_ASSERT(parse_outcome_c<DIntOutcome> ==
                    is_parse_outcome<DIntOutcome>::value,
                    "parse_outcome_c == is_parse_outcome (positive)");
    D_STATIC_ASSERT(parse_outcome_c<int> == is_parse_outcome<int>::value,
                    "parse_outcome_c == is_parse_outcome (negative)");

    return true;
#else
    return true;
#endif
}

/*
tests_concept_constrains_a_template
  Verifies the concept does the job it exists for: gating a template so that
  only the types the algebra can actually hold reach it, and so that the ones it
  cannot are turned away AT THE CONSTRAINT rather than deep inside.
  Tests the following:
  - a constrained template accepts a transformation and produces a working
    system
  - it rejects a unary callable, an uncallable, and a non-const-callable functor
  - the rejections are detectable (SFINAE-friendly), i.e. they are constraint
    failures rather than hard errors
*/
bool
tests_concept_constrains_a_template()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    D_STATIC_ASSERT(buildable<concat>::value,
                    "a transformation passes the constraint");
    D_STATIC_ASSERT(buildable<total_len>::value,
                    "including one whose sink is not the carrier");

    D_STATIC_ASSERT(!buildable<DUnaryOnly>::value,
                    "a unary callable is turned away");
    D_STATIC_ASSERT(!buildable<not_callable>::value,
                    "so is an uncallable");
    D_STATIC_ASSERT(!buildable<DMutableBinary>::value,
                    "and so is a non-const-callable functor");

    // and what passes really does work
    auto sys = build_system(concat());

    return (sys.apply(carrier("greet"),
                      carrier("world")) == "greet:world");
#else
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp

/*******************************************************************************
* djinterp [option]                                optionator_tests_pipeline.cpp
*
*   Sections V + VI - assembly and execution.  optionator<...> is the empty
* entry point carrying the normalized environment as options_t; piping a source
* stage into it seeds an DOptionChain (producer + identity seed transform), and
* further pipes drive the five operator| overloads: appending a transform
* (through() - identity-replace on the first, compose on the rest), and the
* three terminals (into a supplied consumer, collect to a vector, or a
* configures<>-built configured sink).  These tests assemble real pipelines and
* RUN them, checking emitted values, transform ordering (compose is order-
* sensitive), the is_done short-circuit, re-runnability, the chain typedefs /
* accessors, and that each stage reads the specific carried environment.
* C++17-gated (optionator self-suppresses below it).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/optionator_tests_pipeline.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "./optionator_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

::djinterp::test::DBlockSpec optionator_pipeline_block()
{
    ::djinterp::test::DBlockSpec block;
    block.name       = "V+VI.  assembly + operator| execution";
    block.descriptor = "optionator / option_chain / operator| end to end";

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    namespace osi = ::djinterp::internal;

    using ivec = std::vector<int>;

    // ---- optionator::options_t (V) ---------------------------------------

    block.tests.push_back({
        "optionator_options_t_single",
        "optionator normalizes a lone option_set to itself",
        []() -> bool
        {
            constexpr bool ok = same_v<
                ::djinterp::DOptionator<env>::options_t, env >;
            static_assert(ok, "options_t of a single set");
            return ok;
        } });

    block.tests.push_back({
        "optionator_options_t_pack",
        "optionator composes a multi-surface pack",
        []() -> bool
        {
            using a = ::djinterp::DOptionSet< ::djinterp::DOption<cfg::count,
                                                                  DEnvVal<1>> >;
            using b = ::djinterp::DOptionSet< ::djinterp::DOption<cfg::factor,
                                                                  DEnvVal<2>> >;
            constexpr bool ok = same_v<
                ::djinterp::DOptionator<a, b>::options_t,
                ::djinterp::compose_options_t<a, b> >;
            static_assert(ok, "options_t of a pack");
            return ok;
        } });

    // ---- seeding: operator|(optionator, DPendingStage) [overload 1] ------

    block.tests.push_back({
        "seed_yields_option_chain",
        "piping a source into an optionator seeds an option_chain",
        []() -> bool
        {
            auto ch = ::djinterp::DOptionator<env>{} | stage<DSrcTag>();
            return ::djinterp::is_option_chain_v<decltype(ch)>;
        } });

    block.tests.push_back({
        "seed_chain_typedefs",
        "the seeded chain exposes options_t / producer_t / identity xform_t",
        []() -> bool
        {
            auto ch = ::djinterp::DOptionator<env>{} | stage<DSrcTag>();
            using chain = decltype(ch);
            constexpr bool ok =
                same_v< typename chain::options_t,  env >            &&
                same_v< typename chain::producer_t, DTestProducer >  &&
                same_v< typename chain::xform_t,    osi::DIdentityXform >;
            static_assert(ok, "seeded chain typedefs");
            (void)ch;
            return ok;
        } });

    block.tests.push_back({
        "chain_accessors",
        "source() / transducer() expose the held producer and transform",
        []() -> bool
        {
            auto ch = ::djinterp::DOptionator<env>{} | stage<DSrcTag>();
            // source read count=5 from env; transform is the identity seed
            return ( ch.source().m_n == 5 &&
                     ::djinterp::is_transducer<
                         std::decay_t<decltype(ch.transducer())>>::value );
        } });

    // ---- collect: operator|(chain, collect_terminal) [overload 5] --------

    block.tests.push_back({
        "collect_no_transform",
        "a source then collect drains the source verbatim",
        []() -> bool
        {
            ivec v = ::djinterp::DOptionator<env>{}
                   | stage<DSrcTag>()
                   | collect<int>();
            return (v == ivec{1, 2, 3, 4, 5});
        } });

    // ---- one transform: through() identity branch + overload 2 -----------

    block.tests.push_back({
        "one_transform_scale",
        "a single transform maps every value (identity-replace branch)",
        []() -> bool
        {
            ivec v = ::djinterp::DOptionator<env>{}
                   | stage<DSrcTag>()      // 1..5
                   | stage<DScaleTag>()    // * factor(10)
                   | collect<int>();
            return (v == ivec{10, 20, 30, 40, 50});
        } });

    // ---- two transforms: through() compose branch + ORDER ----------------

    block.tests.push_back({
        "two_transforms_order_sensitive",
        "composition is order-sensitive (over-then-scale != scale-then-over)",
        []() -> bool
        {
            // over(>3) BEFORE scale: keep 4,5 then *10 -> 40,50
            ivec a = ::djinterp::DOptionator<env>{}
                   | stage<DSrcTag>()
                   | stage<DOverTag>()
                   | stage<DScaleTag>()
                   | collect<int>();

            // scale BEFORE over(>3): *10 -> 10..50, all exceed 3 -> unchanged
            ivec b = ::djinterp::DOptionator<env>{}
                   | stage<DSrcTag>()
                   | stage<DScaleTag>()
                   | stage<DOverTag>()
                   | collect<int>();

            return (a == ivec{40, 50})              &&
                   (b == ivec{10, 20, 30, 40, 50})  &&
                   (a != b);
        } });

    // ---- into: operator|(chain, DIntoTerminal) [overload 3] --------------

    block.tests.push_back({
        "into_supplied_consumer",
        "into(sink) drives the pipeline through a caller-supplied consumer",
        []() -> bool
        {
            ivec out;
            ::djinterp::DOptionator<env>{}
                | stage<DSrcTag>()
                | stage<DScaleTag>()
                | ::djinterp::into([&out](const int& x) { out.push_back(x); });
            return (out == ivec{10, 20, 30, 40, 50});
        } });

    // ---- configured terminal: operator|(chain, DPendingTerminal) [ov. 4] -

    block.tests.push_back({
        "configured_terminal_sink",
        "a terminal<>() builds its consumer from the environment and drains",
        []() -> bool
        {
            ivec out;
            ::djinterp::DOptionator<env>{}
                | stage<DSrcTag>()               // 1..5
                | stage<DOverTag>()              // keep > 3 -> 4,5
                | terminal<DSinkTag>(&out);      // configured sink
            return (out == ivec{4, 5});
        } });

    // ---- drive short-circuit: take marks the state done ------------------

    block.tests.push_back({
        "short_circuit_take",
        "a bounding transform stops the drive before the source is exhausted",
        []() -> bool
        {
            // src emits 1..5 but take(2) marks done -> only 1,2 reach collect
            ivec v = ::djinterp::DOptionator<env>{}
                   | stage<DSrcTag>()
                   | stage<DTakeTag>(2)
                   | collect<int>();
            return (v == ivec{1, 2});
        } });

    // ---- re-runnability ---------------------------------------------------

    block.tests.push_back({
        "chain_is_rerunnable",
        "the same built chain can be collected repeatedly with equal results",
        []() -> bool
        {
            auto pipe = ::djinterp::DOptionator<env>{}
                      | stage<DSrcTag>()
                      | stage<DScaleTag>();
            ivec a = pipe.collect<int>();
            ivec b = pipe.collect<int>();
            return (a == b) && (a == ivec{10, 20, 30, 40, 50});
        } });

    // ---- environment is the specific carried set -------------------------

    block.tests.push_back({
        "reads_the_specific_environment",
        "stages read config from THIS optionator's environment",
        []() -> bool
        {
            // a different environment (count=3, factor=100) drives a different
            // run
            using env2 = ::djinterp::DOptionSet<
                ::djinterp::DOption<cfg::count,  DEnvVal<3>>,
                ::djinterp::DOption<cfg::factor, DEnvVal<100>> >;

            ivec v = ::djinterp::DOptionator<env2>{}
                   | stage<DSrcTag>()      // count=3 -> 1,2,3
                   | stage<DScaleTag>()    // factor=100 -> 100,200,300
                   | collect<int>();
            return (v == ivec{100, 200, 300});
        } });

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    return block;
}

NS_END  // testing
NS_END  // djinterp

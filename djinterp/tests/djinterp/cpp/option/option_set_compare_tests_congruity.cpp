/*******************************************************************************
* djinterp [option]                       option_set_compare_tests_congruity.cpp
*
*   Section III of the option_set_compare.hpp suite: the two congruity traits.
*
*     option_set_key_congruent / _v   - same key SET (order-insensitive).
*     option_set_type_congruent / _v  - STRONGER: key-congruent AND the option
*                                       at each shared key is the exact same
*                                       type (args pack included).
*
*   Both are flat-view aware, so a set written with a multi-expander is
* congruent to the equivalent set of direct options.  The headline relationship
* is that type-congruent strictly refines key-congruent: two sets can share a
* key set yet differ in the option type at some key (a unary option vs the same
* key with an args pack), which is key-congruent but NOT type-congruent - pinned
* directly by the last test.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/option_set_compare_tests_congruity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "option_set_compare_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// congruity_key
//   option_set_key_congruent is order-insensitive set equality of keys: a
// reordering is congruent, a differing key is not, the flat view of an expander
// matches the equivalent direct set, and two empty sets are congruent.
bool congruity_key()
{
    constexpr bool ok =
        option_set_key_congruent_v<DOptionSet<DOption<cmp_key::a>,
                                              DOption<cmp_key::b>>,
                                   DOptionSet<DOption<cmp_key::b>,
                                              DOption<cmp_key::a>>>   &&
        !option_set_key_congruent_v<DOptionSet<DOption<cmp_key::a>,
                                               DOption<cmp_key::b>>,
                                    DOptionSet<DOption<cmp_key::a>,
                                               DOption<cmp_key::c>>>  &&
        option_set_key_congruent_v<DOptionSet<DCmpExpanderAb>,
                                   DOptionSet<DOption<cmp_key::a>,
                                              DOption<cmp_key::b>>>   &&
        option_set_key_congruent_v<DOptionSet<>, DOptionSet<>>;

    static_assert(ok,
                  "option_set_key_congruent: same key set (reorder / expander congruent; empty congruent)");
    return ok;
}

// congruity_type
//   option_set_type_congruent additionally requires identical option types at
// each key: a reordering with identical options is congruent, a differing
// option type at a key is not, identical args-carrying options are congruent,
// and a differing key set fails outright (there is nothing to match).
bool congruity_type()
{
    constexpr bool ok =
        option_set_type_congruent_v<DOptionSet<DOption<cmp_key::a>,
                                               DOption<cmp_key::b>>,
                                    DOptionSet<DOption<cmp_key::b>,
                                               DOption<cmp_key::a>>>       &&
        !option_set_type_congruent_v<DOptionSet<DOption<cmp_key::a>,
                                                DOption<cmp_key::b>>,
                                     DOptionSet<DOption<cmp_key::a, int>,
                                                DOption<cmp_key::b>>>      &&
        option_set_type_congruent_v<DOptionSet<DOption<cmp_key::a, int>>,
                                    DOptionSet<DOption<cmp_key::a, int>>>  &&
        !option_set_type_congruent_v<DOptionSet<DOption<cmp_key::a>>,
                                     DOptionSet<DOption<cmp_key::b>>>;

    static_assert(ok,
                  "option_set_type_congruent: identical option type at each key");
    return ok;
}

// congruity_type_stronger_than_key
//   the defining relationship: a pair that shares a key set but differs in the
// option type at that key is key-congruent yet NOT type-congruent.
bool congruity_type_stronger_than_key()
{
    using unary = DOptionSet<DOption<cmp_key::a>>;
    using typed = DOptionSet<DOption<cmp_key::a, int>>;

    constexpr bool ok =
        option_set_key_congruent_v<unary, typed> &&
        !option_set_type_congruent_v<unary, typed>;

    static_assert(ok,
                  "type-congruent strictly refines key-congruent (same key, different option type)");
    return ok;
}

// congruity_type_expander
//   option_set_type_congruent reads the options an entry expands to, whichever
// of the two sets holds it: an expander and a marker that adds nothing are
// congruent to the direct options, and are not where an option's type, or a
// key, differs.
bool congruity_type_expander()
{
    using direct   = DOptionSet<DOption<cmp_key::b>,
                                DOption<cmp_key::c, int>,
                                DOption<cmp_key::a>>;
    using expanded = DOptionSet<DCmpMarker,
                                DCmpExpanderAb,
                                DOption<cmp_key::c, int>>;
    using typed    = DOptionSet<DOption<cmp_key::a, int>,
                                DOption<cmp_key::b>,
                                DOption<cmp_key::c, int>>;

    constexpr bool ok =
        option_set_type_congruent_v<expanded, direct>   &&
        option_set_type_congruent_v<direct, expanded>   &&
        option_set_type_congruent_v<expanded, expanded> &&
        !option_set_type_congruent_v<expanded, typed>   &&
        !option_set_type_congruent_v<typed, expanded>   &&
        !option_set_type_congruent_v<expanded,
                                     DOptionSet<DCmpExpanderAb>>;

    static_assert(ok,
                  "type-congruent: an expander's options compared, on either side");
    return ok;
}

// ---------------------------------------------------------------------------
// block provider
// ---------------------------------------------------------------------------
::djinterp::test::DBlockSpec option_set_compare_congruity_block()
{
    ::djinterp::test::DBlockSpec b;
    b.name       = "III. congruity";
    b.descriptor =
        "option_set_key_congruent and the stronger option_set_type_congruent";
    b.tests = {
        { "congruity_key",
          "key congruity: same key set, order-insensitive, flat-view aware",
          &congruity_key },
        { "congruity_type",
          "type congruity: identical option type at each key",
          &congruity_type },
        { "congruity_type_stronger_than_key",
          "type-congruent strictly refines key-congruent",
          &congruity_type_stronger_than_key },
        { "congruity_type_expander",
          "an expander's options are compared, on either side",
          &congruity_type_expander },
    };
    return b;
}

NS_END  // testing
NS_END  // djinterp

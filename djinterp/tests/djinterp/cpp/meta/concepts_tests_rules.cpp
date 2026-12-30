/*******************************************************************************
* djinterp [meta]                                       concepts_tests_rules.cpp
*
*   Tests for concepts.hpp section 3.5: class-definition rule concepts.
* Covers: follows_rule_of_zero_c, follows_rule_of_three_c,
* follows_rule_of_five_c.
*
*   Important semantic difference from the type_traits side:
*   The concepts in section 3.5 are defined as conjunctions of
* `std::is_*_constructible` / `std::is_*_assignable` /
* `std::is_destructible` checks, which are *existence* predicates -
* they ask "is this operation a valid expression?", not "did the user
* author it?".  So:
*   - rule_of_zero_c: every special member is *trivially* implemented
*     (compiler-generated, no user prose).
*   - rule_of_three_c: copy ctor, copy assign, dtor all exist (any
*     accessibility / triviality).  rule_of_five_class also satisfies
*     this because the five-member shape is a superset.
*   - rule_of_five_c: all five exist.
*
*   The follows_rule_of_three_c concept is intentionally lenient about
* whether move operations are provided - that's what distinguishes
* three from five.  But because *the existence checks for copy
* members trivially imply existence checks for move members in many
* compiler-generated cases* (move falls back to copy when no move
* exists), a rule-of-three class will often also satisfy rule-of-five
* unless moves are explicitly deleted.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_rules.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


namespace
{

    // DFiveDeleted
    //   helper: all five special members explicitly deleted.  Should
    // satisfy none of the rule-of-N concepts.
    class DFiveDeleted
    {
    public:
        DFiveDeleted() = delete;

        DFiveDeleted(
            const DFiveDeleted& _other
        ) = delete;

        DFiveDeleted(
            DFiveDeleted&& _other
        ) = delete;

        DFiveDeleted& operator=(
            const DFiveDeleted& _other
        ) = delete;

        DFiveDeleted& operator=(
            DFiveDeleted&& _other
        ) = delete;

        ~DFiveDeleted() = delete;
    };

    // DCopyDeleted
    //   helper: copy operations explicitly deleted, others defaulted.
    // Negative case for rule_of_three_c / rule_of_five_c.
    class DCopyDeleted
    {
    public:
        DCopyDeleted() = default;

        DCopyDeleted(
            const DCopyDeleted& _other
        ) = delete;

        DCopyDeleted(
            DCopyDeleted&& _other
        ) = default;

        DCopyDeleted& operator=(
            const DCopyDeleted& _other
        ) = delete;

        DCopyDeleted& operator=(
            DCopyDeleted&& _other
        ) = default;

        ~DCopyDeleted() = default;
    };

}  // unnamed namespace

NS_DJINTERP
NS_TESTING

/*
concepts_tests_rules
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_rules()
{
    bool verdict = true;

    using fixtures::rule_of_zero_class;
    using fixtures::rule_of_three_class;
    using fixtures::rule_of_five_class;
    using fixtures::nontrivial_class;
    using fixtures::trivial_class;
    using fixtures::polymorphic_class;

    // -------------------------------------------------------------------
    // follows_rule_of_zero_c
    // -------------------------------------------------------------------
    //   Defined as: every special member is *trivially* implemented.
    // The canonical positive case is a class with no user-provided
    // special members.

    D_CHECK_IS    (follows_rule_of_zero_c<rule_of_zero_class>);
    D_CHECK_IS    (follows_rule_of_zero_c<trivial_class>);
    D_CHECK_IS    (follows_rule_of_zero_c<int>);           // primitives qualify

    //   user-provided non-trivial special members defeat rule-of-zero
    D_CHECK_IS_NOT(follows_rule_of_zero_c<nontrivial_class>);
    D_CHECK_IS_NOT(follows_rule_of_zero_c<rule_of_three_class>);
    D_CHECK_IS_NOT(follows_rule_of_zero_c<rule_of_five_class>);

    //   polymorphic types: the implicit virtual dtor is NOT trivial,
    // so rule-of-zero fails
    D_CHECK_IS_NOT(follows_rule_of_zero_c<polymorphic_class>);

    //   five-deleted: no special members exist - the trivially_*
    // predicates fold to false because the operations themselves
    // don't exist
    D_CHECK_IS_NOT(follows_rule_of_zero_c<DFiveDeleted>);

    // -------------------------------------------------------------------
    // follows_rule_of_three_c
    // -------------------------------------------------------------------
    //   Defined as: copy ctor + copy assign + dtor exist.

    D_CHECK_IS    (follows_rule_of_three_c<rule_of_three_class>);
    D_CHECK_IS    (follows_rule_of_three_c<rule_of_five_class>);
    // copies are implicit
    D_CHECK_IS    (follows_rule_of_three_c<rule_of_zero_class>);
    D_CHECK_IS    (follows_rule_of_three_c<trivial_class>);
    D_CHECK_IS    (follows_rule_of_three_c<nontrivial_class>);
    D_CHECK_IS    (follows_rule_of_three_c<int>);

    //   copy deleted: rule_of_three breaks
    D_CHECK_IS_NOT(follows_rule_of_three_c<DCopyDeleted>);
    D_CHECK_IS_NOT(follows_rule_of_three_c<DFiveDeleted>);

    // -------------------------------------------------------------------
    // follows_rule_of_five_c
    // -------------------------------------------------------------------
    //   Defined as: copy ctor + move ctor + copy assign + move assign +
    // dtor all exist.

    D_CHECK_IS    (follows_rule_of_five_c<rule_of_five_class>);
    D_CHECK_IS    (follows_rule_of_five_c<rule_of_zero_class>);
    D_CHECK_IS    (follows_rule_of_five_c<trivial_class>);
    D_CHECK_IS    (follows_rule_of_five_c<int>);

    //   note on rule_of_three_class: it has user-provided copy ctor,
    // copy assign, and dtor, which SUPPRESS the implicit move ctor /
    // move assign.  In that suppression scenario, the language falls
    // back: an rvalue is bound through the copy ctor.  So
    // `std::is_move_constructible<rule_of_three_class>` is true (via
    // copy fallback) and follows_rule_of_five_c is satisfied here too.
    D_CHECK_IS    (follows_rule_of_five_c<rule_of_three_class>);

    //   copy deleted - moves still work, but copy ctor / copy assign
    // don't, so rule_of_five fails
    D_CHECK_IS_NOT(follows_rule_of_five_c<DCopyDeleted>);
    D_CHECK_IS_NOT(follows_rule_of_five_c<DFiveDeleted>);

    // -------------------------------------------------------------------
    // Inclusion invariants
    // -------------------------------------------------------------------
    //   rule_of_zero => rule_of_five (a trivially-defined class still
    // has all five operations)
    D_CHECK_IS( (!follows_rule_of_zero_c<rule_of_zero_class>) ||
                (follows_rule_of_five_c<rule_of_zero_class>) );
    D_CHECK_IS( (!follows_rule_of_zero_c<trivial_class>) ||
                (follows_rule_of_five_c<trivial_class>) );

    //   rule_of_five => rule_of_three (three is a subset of five)
    D_CHECK_IS( (!follows_rule_of_five_c<rule_of_five_class>) ||
                (follows_rule_of_three_c<rule_of_five_class>) );
    D_CHECK_IS( (!follows_rule_of_five_c<rule_of_zero_class>) ||
                (follows_rule_of_three_c<rule_of_zero_class>) );

    return verdict;
}

NS_END  // testing
NS_END  // djinterp

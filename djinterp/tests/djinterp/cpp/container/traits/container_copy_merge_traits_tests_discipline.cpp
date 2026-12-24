/*******************************************************************************
* djinterp [container]          container_copy_merge_traits_tests_discipline.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_copy_merge_traits_tests_discipline.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp
#include "container_copy_merge_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// ===========================================================================
// III. Discipline signals  (the local overlay reading)
// ===========================================================================
//   The header reads each operand's discipline from three structural probes
// rather than importing the overlay axis, to stay off that include graph.  The
// probes are tested in a fixed ORDER - keyed, then equivalence, then the
// sequence fallback - and the order is load-bearing: it decides what happens
// to a type that satisfies the keyed probe without being associative at all.
// tests_discipline_pair_sequence_misread is about exactly that.

/*
tests_discipline_signal_probes
  Verifies the three discipline probes in isolation, before any of them is
  combined into a verdict.
  Tests the following:
  - the equivalence probe detects a nested key_type, and access control
    participates - a private key_type is invisible
  - the keyed probe detects a pair-shaped value_type by its first_type and
    second_type members, and does NOT require a key_type
  - the unique probe detects a single-element insert whose result carries a
    `.second`; an insert of a different arity does not match, the probe calling
    with exactly one argument
  - the unique probe names the `.second` member without constraining its TYPE,
    so a result whose `.second` is not a bool still counts - a structural
    probe, not a semantic one
  - each probe is false where its mark is absent
*/
bool tests_discipline_signal_probes()
{
    bool ok = true;

    // the equivalence mark
    D_CM_CHECK(internal::merge_equivalence_helper<DCmSetLike>::value  == true);
    D_CM_CHECK(internal::merge_equivalence_helper<DCmMapLike>::value  == true);
    D_CM_CHECK(
        internal::merge_equivalence_helper<DCmSeq>::value == false);
    D_CM_CHECK(internal::merge_equivalence_helper<DCmPrivateKey>::value
                   == false);

    // the keyed mark, which does not require an equivalence mark
    D_CM_CHECK(internal::merge_keyed_value_helper<DCmMapLike>::value  == true);
    D_CM_CHECK(internal::merge_keyed_value_helper<DCmPairSequence>::value
                   == true);
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<
                        DCmPairSequence>::value == true )
               && ( internal::merge_equivalence_helper<
                        DCmPairSequence>::value == false ));
    D_CM_CHECK(internal::merge_keyed_value_helper<DCmSeq>::value      == false);
    D_CM_CHECK(internal::merge_keyed_value_helper<DCmSetLike>::value == false);

    // ... and BOTH pair members are named, so a half-pair does not match
    D_CM_CHECK(internal::merge_keyed_value_helper<
                   DCmHalfPairValue>::value == false);
    D_CM_CHECK(merge_discipline_of<DCmHalfPairValue>::value
                   == DMergeDiscipline::sequence);

    // the unique mark
    D_CM_CHECK(internal::has_unique_insert_helper<DCmSetLike>::value
                   == true);
    D_CM_CHECK(internal::has_unique_insert_helper<DCmMultisetLike>::value
                   == false);
    D_CM_CHECK(internal::has_unique_insert_helper<DCmSeq>::value == false);

    // arity matters - the probe calls with exactly one argument
    D_CM_CHECK(internal::has_unique_insert_helper<
                   DCmInsertWrongArity>::value == false);

    // ... but the type of `.second` does not
    D_CM_CHECK(internal::has_unique_insert_helper<
                   DCmInsertSecondNotBool>::value == true);

    // it is `.second` specifically, not merely some member: a result carrying
    // a `.first` and no `.second` does not match
    D_CM_CHECK(internal::has_unique_insert_helper<
                   DCmInsertFirstOnly>::value == false);
    D_CM_CHECK(merge_discipline_of<DCmInsertFirstOnly>::value
                   == DMergeDiscipline::multiset);

    return ok;
}

/*
tests_discipline_boundedness_probes
  Verifies the five boundedness probes the overflow proviso is built from.

  These mirror the boundedness axis rather than importing it, so they are worth
  checking here even though the proviso that uses them lives in section V.

  Tests the following:
  - each of the four positive signals is detected on a carrier that has it
    alone, so none is standing in for another
  - std::array is detected through the tuple_size route specifically
  - reserve() is detected as the anti-signal, and a growable container carries
    BOTH capacity() and reserve() - which is what the proviso's conjunction
    exists to separate
  - all five are false on an unbounded carrier
*/
bool tests_discipline_boundedness_probes()
{
    bool ok = true;

    // each signal alone
    D_CM_CHECK(   ( internal::has_extent_helper<DCmExtent>::value == true )
               && ( internal::has_tuple_size_helper<DCmExtent>::value
                        == false )
               && ( internal::has_static_bounds_helper<DCmExtent>::value
                        == false )
               && ( internal::has_capacity_helper<DCmExtent>::value
                        == false ));

    D_CM_CHECK(   ( internal::has_static_bounds_helper<
                        DCmStaticBounds>::value == true )
               && ( internal::has_extent_helper<DCmStaticBounds>::value
                        == false ));

    // both interval constants are named, so a half-open domain is not bounded
    D_CM_CHECK(internal::has_static_bounds_helper<
                   DCmLowerBoundOnly>::value == false);

    D_CM_CHECK(   ( internal::has_capacity_helper<DCmCapacityOnly>::value
                        == true )
               && ( internal::has_reserve_helper<DCmCapacityOnly>::value
                        == false ));

    // the tuple_size route, on the standard carrier
    D_CM_CHECK(   ( internal::has_tuple_size_helper<DCmArray>::value == true )
               && ( internal::has_extent_helper<DCmArray>::value == false ));
    D_CM_CHECK(internal::has_tuple_size_helper<DCmVector>::value == false);

    // the anti-signal, and the pair it must be separated from
    D_CM_CHECK(   ( internal::has_capacity_helper<DCmCapacityReserve>::value
                        == true )
               && ( internal::has_reserve_helper<DCmCapacityReserve>::value
                        == true ));
    D_CM_CHECK(   ( internal::has_capacity_helper<DCmVector>::value == true )
               && ( internal::has_reserve_helper<DCmVector>::value == true ));

    // all false on an unbounded carrier
    D_CM_CHECK(   ( internal::has_extent_helper<DCmUnbounded>::value
                        == false )
               && ( internal::has_tuple_size_helper<DCmUnbounded>::value
                        == false )
               && ( internal::has_static_bounds_helper<DCmUnbounded>::value
                        == false )
               && ( internal::has_capacity_helper<DCmUnbounded>::value
                        == false )
               && ( internal::has_reserve_helper<DCmUnbounded>::value
                        == false ));

    return ok;
}

/*
tests_merge_discipline_enum
  Verifies the discipline enum's shape.
  Tests the following:
  - the six enumerators are pairwise distinct
  - the walker visits each exactly once, so the loops elsewhere in this suite
    cover the whole enum rather than a subset
  - unknown is the first enumerator, so it is the value a default-initialised
    DMergeDiscipline takes - the safe default for a classification
*/
bool tests_merge_discipline_enum()
{
    bool ok = true;

    // pairwise distinct
    for (int i = 0; i < cm_discipline_count; ++i)
    {
        for (int j = i + 1; j < cm_discipline_count; ++j)
        {
            D_CM_CHECK(cm_discipline_at(i) != cm_discipline_at(j));
        }
    }

    // the walker visits each exactly once
    D_CM_CHECK(cm_discipline_at(0) == DMergeDiscipline::unknown);
    D_CM_CHECK(cm_discipline_at(1) == DMergeDiscipline::sequence);
    D_CM_CHECK(cm_discipline_at(2) == DMergeDiscipline::set);
    D_CM_CHECK(cm_discipline_at(3) == DMergeDiscipline::multiset);
    D_CM_CHECK(cm_discipline_at(4) == DMergeDiscipline::map);
    D_CM_CHECK(cm_discipline_at(5) == DMergeDiscipline::multimap);

    // unknown is the zero value, so a default-initialised one is safe
    D_CM_STATIC_CHECK(static_cast<int>(DMergeDiscipline::unknown) == 0);
    D_CM_CHECK(DMergeDiscipline() == DMergeDiscipline::unknown);

    return ok;
}

/*
tests_merge_discipline_name
  Verifies the discipline spellings.
  Tests the following:
  - each of the six enumerators names itself
  - the six spellings are pairwise distinct, so no two disciplines are
    confusable in a diagnostic
  - the function is usable in a constant expression
*/
bool tests_merge_discipline_name()
{
    bool ok = true;

    D_CM_CHECK(cm_disc_is(DMergeDiscipline::unknown,  "unknown"));
    D_CM_CHECK(cm_disc_is(DMergeDiscipline::sequence, "sequence"));
    D_CM_CHECK(cm_disc_is(DMergeDiscipline::set,      "set"));
    D_CM_CHECK(cm_disc_is(DMergeDiscipline::multiset, "multiset"));
    D_CM_CHECK(cm_disc_is(DMergeDiscipline::map,      "map"));
    D_CM_CHECK(cm_disc_is(DMergeDiscipline::multimap, "multimap"));

    // pairwise distinct spellings
    for (int i = 0; i < cm_discipline_count; ++i)
    {
        for (int j = i + 1; j < cm_discipline_count; ++j)
        {
            D_CM_CHECK(std::strcmp(
                           merge_discipline_name(cm_discipline_at(i)),
                           merge_discipline_name(cm_discipline_at(j))) != 0);
        }
    }

    // constexpr
    D_CM_STATIC_CHECK(merge_discipline_name(DMergeDiscipline::set)[0] == 's');

    return ok;
}

/*
tests_discipline_family_predicates
  Verifies the three family predicates that group the six disciplines.
  Tests the following:
  - each predicate holds exactly on its own family
  - the three families are mutually exclusive
  - they do NOT cover the enum: unknown belongs to none, which is what makes a
    non-container fall through to incompatible rather than joining a family
  - every discipline is in at most one family, walked over the whole enum
*/
bool tests_discipline_family_predicates()
{
    bool ok = true;

    // each on its own family
    D_CM_CHECK(discipline_is_sequence(DMergeDiscipline::sequence) == true);
    D_CM_CHECK(discipline_is_bag(DMergeDiscipline::set)           == true);
    D_CM_CHECK(discipline_is_bag(DMergeDiscipline::multiset)      == true);
    D_CM_CHECK(discipline_is_keyed(DMergeDiscipline::map)         == true);
    D_CM_CHECK(discipline_is_keyed(DMergeDiscipline::multimap)    == true);

    // and nowhere else
    D_CM_CHECK(discipline_is_sequence(DMergeDiscipline::set)      == false);
    D_CM_CHECK(discipline_is_bag(DMergeDiscipline::sequence)      == false);
    D_CM_CHECK(discipline_is_bag(DMergeDiscipline::map)           == false);
    D_CM_CHECK(discipline_is_keyed(DMergeDiscipline::multiset)    == false);

    // unknown belongs to no family
    D_CM_CHECK(   ( discipline_is_sequence(DMergeDiscipline::unknown)
                        == false )
               && ( discipline_is_bag(DMergeDiscipline::unknown) == false )
               && ( discipline_is_keyed(DMergeDiscipline::unknown)
                        == false ));

    // at most one family each, over the whole enum
    for (int i = 0; i < cm_discipline_count; ++i)
    {
        const DMergeDiscipline d = cm_discipline_at(i);
        const int              n = static_cast<int>(discipline_is_sequence(d))
                                 + static_cast<int>(discipline_is_bag(d))
                                 + static_cast<int>(discipline_is_keyed(d));

        D_CM_CHECK(n <= 1);

        // exactly one, except for unknown
        if (d != DMergeDiscipline::unknown)
        {
            D_CM_CHECK(n == 1);
        }
        else
        {
            D_CM_CHECK(n == 0);
        }
    }

    // constexpr
    D_CM_STATIC_CHECK(discipline_is_bag(DMergeDiscipline::set));

    return ok;
}

/*
tests_merge_discipline_of
  Verifies the per-operand verdict on the synthetic carriers, where each signal
  can be varied on its own.
  Tests the following:
  - a carrier for each of the six disciplines
  - the container guard short-circuits ahead of every signal, so a type
    carrying every associative mark but no begin()/end() is unknown
  - the uniqueness split, on both the bag and the keyed branch
  - a probe defeated by access control changes the verdict, so the reading is
    exactly as far-reaching as the probes are
*/
bool tests_merge_discipline_of()
{
    bool ok = true;

    // one carrier per discipline
    D_CM_CHECK(merge_discipline_of<DCmSeq>::value
                   == DMergeDiscipline::sequence);
    D_CM_CHECK(merge_discipline_of<DCmSetLike>::value
                   == DMergeDiscipline::set);
    D_CM_CHECK(merge_discipline_of<DCmMultisetLike>::value
                   == DMergeDiscipline::multiset);
    D_CM_CHECK(merge_discipline_of<DCmMapLike>::value
                   == DMergeDiscipline::map);
    D_CM_CHECK(merge_discipline_of<DCmMultimapLike>::value
                   == DMergeDiscipline::multimap);
    D_CM_CHECK(merge_discipline_of<DCmNotContainer>::value
                   == DMergeDiscipline::unknown);

    // the container guard runs first
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<
                        DCmKeyNoIter>::value == true )
               && ( internal::merge_equivalence_helper<
                        DCmKeyNoIter>::value == true )
               && ( internal::has_unique_insert_helper<
                        DCmKeyNoIter>::value == true )
               && ( merge_discipline_of<DCmKeyNoIter>::value
                        == DMergeDiscipline::unknown ));

    // the uniqueness split, on the bag branch
    D_CM_CHECK(   ( merge_discipline_of<DCmSetLike>::value
                        == DMergeDiscipline::set )
               && ( merge_discipline_of<DCmMultisetLike>::value
                        == DMergeDiscipline::multiset )
               && ( internal::has_unique_insert_helper<DCmSetLike>::value
                        != internal::has_unique_insert_helper<
                               DCmMultisetLike>::value ));

    // ... and on the keyed branch
    D_CM_CHECK(   ( merge_discipline_of<DCmMapLike>::value
                        == DMergeDiscipline::map )
               && ( merge_discipline_of<DCmMultimapLike>::value
                        == DMergeDiscipline::multimap ));

    // a probe defeated by access control changes the verdict
    D_CM_CHECK(merge_discipline_of<DCmPrivateKey>::value
                   == DMergeDiscipline::sequence);

    // ... and an insert of the wrong arity moves a set to a multiset
    D_CM_CHECK(merge_discipline_of<DCmInsertWrongArity>::value
                   == DMergeDiscipline::multiset);

    return ok;
}

/*
tests_merge_discipline_of_std_types
  Verifies that the LOCAL signals agree with the standard containers, which is
  the header's stated justification for detecting them here rather than
  importing the overlay axis.
  Tests the following:
  - every ordered and unordered standard container reads the discipline its
    name implies
  - the sequence containers all read sequence, whatever their internal shape
  - std::string reads sequence, being a container of characters
  - a std::pair is unknown, having no traversal
  - the unordered containers agree with their ordered counterparts, so the
    reading does not depend on the ordering the axis is named for
*/
bool tests_merge_discipline_of_std_types()
{
    bool ok = true;

    // sequences
    D_CM_CHECK(merge_discipline_of<DCmVector>::value
                   == DMergeDiscipline::sequence);
    D_CM_CHECK(merge_discipline_of<DCmArray>::value
                   == DMergeDiscipline::sequence);
    D_CM_CHECK(merge_discipline_of<DCmDeque>::value
                   == DMergeDiscipline::sequence);
    D_CM_CHECK(merge_discipline_of<DCmList>::value
                   == DMergeDiscipline::sequence);
    D_CM_CHECK(merge_discipline_of<DCmString>::value
                   == DMergeDiscipline::sequence);

    // associatives
    D_CM_CHECK(merge_discipline_of<DCmSet>::value == DMergeDiscipline::set);
    D_CM_CHECK(merge_discipline_of<DCmMultiset>::value
                   == DMergeDiscipline::multiset);
    D_CM_CHECK(merge_discipline_of<DCmMap>::value == DMergeDiscipline::map);
    D_CM_CHECK(merge_discipline_of<DCmMultimap>::value
                   == DMergeDiscipline::multimap);

    // the unordered counterparts agree
    D_CM_CHECK(merge_discipline_of<DCmUset>::value
                   == merge_discipline_of<DCmSet>::value);
    D_CM_CHECK(merge_discipline_of<DCmUmap>::value
                   == merge_discipline_of<DCmMap>::value);

    // not a container
    D_CM_CHECK(merge_discipline_of<DCmPair>::value
                   == DMergeDiscipline::unknown);
    D_CM_CHECK(merge_discipline_of<int>::value == DMergeDiscipline::unknown);
    D_CM_CHECK(merge_discipline_of<void>::value == DMergeDiscipline::unknown);

    return ok;
}

/*
tests_discipline_pair_sequence_misread
  Records a MISCLASSIFICATION: a plain sequence whose elements happen to be
  pairs is read as a keyed discipline.

  The verdict tests the keyed mark - a pair-shaped value_type - BEFORE the
  equivalence mark, and returns from the keyed branch without ever consulting
  key_type.  So a std::vector<std::pair<K, V>>, which carries no key_type and
  has no associative behaviour whatever, reads as a multimap; give it a
  single-element insert returning a `.second` and it reads as a map.

  The consequence is not confined to the discipline reading.  Downstream:

    - merge_kind_of<vector<pair>, map> reports keyed_merge, so the header
      claims a plain vector can be merged into a std::map BY KEY;
    - merge_has_key_conflict on that pair reports true, describing a conflict
      in an operand that has no keys;
    - merge_kind_of<vector<pair>, vector<int>> reports incompatible, refusing a
      concatenation of two sequences purely because one holds pairs.

  Every associative container in the standard library carries key_type
  alongside its pair value_type, so conjoining the equivalence mark into the
  keyed test would separate these cases without disturbing any of the verdicts
  in tests_merge_discipline_of_std_types.

  Tests the following:
  - the synthetic pair-valued sequence reads multimap, and its unique-insert
    variant reads map
  - the standard-library witness, std::vector<std::pair<int, int>>, reads the
    same way
  - the carriers have the keyed mark WITHOUT the equivalence mark, which is
    what distinguishes them from every genuine associative container
  - every real associative container has both marks, so the proposed
    conjunction would leave them alone
  - the three downstream consequences, stated directly
*/
bool tests_discipline_pair_sequence_misread()
{
    bool ok = true;

    // the misread itself
    D_CM_CHECK(merge_discipline_of<DCmPairSequence>::value
                   == DMergeDiscipline::multimap);
    D_CM_CHECK(merge_discipline_of<DCmPairSequenceUnique>::value
                   == DMergeDiscipline::map);
    D_CM_CHECK(merge_discipline_of<DCmPairVector>::value
                   == DMergeDiscipline::multimap);

    // ... on carriers with the keyed mark and NO equivalence mark
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<
                        DCmPairSequence>::value == true )
               && ( internal::merge_equivalence_helper<
                        DCmPairSequence>::value == false ));
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<
                        DCmPairVector>::value == true )
               && ( internal::merge_equivalence_helper<
                        DCmPairVector>::value == false ));

    // every genuine associative container carries BOTH marks
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<DCmMap>::value == true )
               && ( internal::merge_equivalence_helper<DCmMap>::value
                        == true ));
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<DCmMultimap>::value
                        == true )
               && ( internal::merge_equivalence_helper<DCmMultimap>::value
                        == true ));
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<DCmUmap>::value == true )
               && ( internal::merge_equivalence_helper<DCmUmap>::value
                        == true ));

    // consequence 1: a keyed merge is claimed against a real map
    D_CM_CHECK(merge_kind_of<DCmPairVector, DCmMap>::value
                   == DMergeKind::keyed_merge);
    D_CM_CHECK((is_mergeable<DCmPairVector, DCmMap>::value) == true);

    // consequence 2: a key conflict is reported for a keyless operand
    D_CM_CHECK((merge_has_key_conflict<DCmPairVector, DCmMap>::value)
                   == true);

    // consequence 3: two sequences are refused a concatenation
    D_CM_CHECK(merge_kind_of<DCmPairVector, DCmVector>::value
                   == DMergeKind::incompatible);
    D_CM_CHECK(merge_discipline_of<DCmPairVector>::value
                   != merge_discipline_of<DCmVector>::value);

    return ok;
}

/*
tests_discipline_signal_order
  Verifies the ORDER in which the verdict consults its signals, independently
  of whether that order is the right one.

  The reading is a chain: not a container, else keyed, else equivalence, else
  sequence.  Each branch is reachable, and each earlier branch masks the later
  ones - which is what the misread above is a consequence of.

  Tests the following:
  - the container guard masks all three signals
  - the keyed branch masks the equivalence branch, shown by a carrier that
    satisfies both, and by one that satisfies only the keyed mark
  - the equivalence branch masks the sequence fallback
  - the fallback is reached only when all three earlier tests fail
  - each of the four branches is exercised by some carrier, so none is dead
*/
bool tests_discipline_signal_order()
{
    bool ok = true;

    // branch 1: the container guard masks everything
    D_CM_CHECK(merge_discipline_of<DCmKeyNoIter>::value
                   == DMergeDiscipline::unknown);

    // branch 2: keyed, and it masks the equivalence branch
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<DCmMapLike>::value
                        == true )
               && ( internal::merge_equivalence_helper<DCmMapLike>::value
                        == true )
               && ( merge_discipline_of<DCmMapLike>::value
                        == DMergeDiscipline::map ));

    // ... and is taken with the equivalence mark ABSENT
    D_CM_CHECK(   ( internal::merge_equivalence_helper<
                        DCmPairSequence>::value == false )
               && ( merge_discipline_of<DCmPairSequence>::value
                        == DMergeDiscipline::multimap ));

    // branch 3: equivalence, masking the fallback
    D_CM_CHECK(   ( internal::merge_keyed_value_helper<DCmSetLike>::value
                        == false )
               && ( internal::merge_equivalence_helper<DCmSetLike>::value
                        == true )
               && ( merge_discipline_of<DCmSetLike>::value
                        == DMergeDiscipline::set ));

    // branch 4: the fallback, all earlier tests failing
    D_CM_CHECK(   ( is_iterable_container<DCmSeq>::value == true )
               && ( internal::merge_keyed_value_helper<DCmSeq>::value
                        == false )
               && ( internal::merge_equivalence_helper<DCmSeq>::value
                        == false )
               && ( merge_discipline_of<DCmSeq>::value
                        == DMergeDiscipline::sequence ));

    // every branch reached
    D_CM_CHECK(merge_discipline_of<DCmNotContainer>::value
                   == DMergeDiscipline::unknown);
    D_CM_CHECK(merge_discipline_of<DCmMultimapLike>::value
                   == DMergeDiscipline::multimap);
    D_CM_CHECK(merge_discipline_of<DCmMultisetLike>::value
                   == DMergeDiscipline::multiset);
    D_CM_CHECK(merge_discipline_of<DCmVector>::value
                   == DMergeDiscipline::sequence);

    return ok;
}

/*
tests_merge_discipline_cv_ref
  Verifies that the verdict and its probes honour the clean_t contract.
  Tests the following:
  - the verdict is unchanged across all seven cv- and reference-qualified
    spellings, on carriers of several disciplines
  - the three signal probes likewise
  - the volatile spellings in particular
*/
bool tests_merge_discipline_cv_ref()
{
    bool ok = true;

    // the verdict
    D_CM_CHECK(merge_discipline_of<const DCmVector>::value
                   == merge_discipline_of<DCmVector>::value);
    D_CM_CHECK(merge_discipline_of<volatile DCmVector>::value
                   == merge_discipline_of<DCmVector>::value);
    D_CM_CHECK(merge_discipline_of<const volatile DCmVector>::value
                   == merge_discipline_of<DCmVector>::value);
    D_CM_CHECK(merge_discipline_of<DCmVector&>::value
                   == merge_discipline_of<DCmVector>::value);
    D_CM_CHECK(merge_discipline_of<const DCmVector&>::value
                   == merge_discipline_of<DCmVector>::value);
    D_CM_CHECK(merge_discipline_of<DCmVector&&>::value
                   == merge_discipline_of<DCmVector>::value);

    D_CM_CHECK(merge_discipline_of<const DCmMap&>::value
                   == merge_discipline_of<DCmMap>::value);
    D_CM_CHECK(merge_discipline_of<volatile DCmMultiset>::value
                   == merge_discipline_of<DCmMultiset>::value);
    D_CM_CHECK(merge_discipline_of<const volatile DCmSetLike&>::value
                   == merge_discipline_of<DCmSetLike>::value);
    D_CM_CHECK(merge_discipline_of<DCmPairSequence&&>::value
                   == merge_discipline_of<DCmPairSequence>::value);

    // the probes
    D_CM_CV_REF_AGREE(internal::merge_equivalence_helper, DCmSetLike,  true);
    D_CM_CV_REF_AGREE(internal::merge_equivalence_helper, DCmSeq,       false);
    D_CM_CV_REF_AGREE(internal::merge_keyed_value_helper, DCmMapLike,  true);
    D_CM_CV_REF_AGREE(internal::merge_keyed_value_helper, DCmSeq,       false);
    D_CM_CV_REF_AGREE(internal::has_unique_insert_helper, DCmSetLike, true);
    D_CM_CV_REF_AGREE(internal::has_unique_insert_helper,
                      DCmMultisetLike, false);

    return ok;
}

/*
tests_merge_discipline_companions
  Verifies the companions of the discipline verdict.
  Tests the following:
  - the `_t` alias is the integral_constant carrying the verdict, so a caller
    can tag-dispatch on it
  - the `_v` companion agrees with ::value
  - both are usable in a constant expression
  - the trait does NOT derive from integral_constant - it carries `value` and
    a nested `type` as members - so the standard members reachable through
    inheritance are absent here
  - the block is gated on variable-template support, as the header's own
    definition is
*/
bool tests_merge_discipline_companions()
{
    bool ok = true;

    // the `_t` alias
    D_CM_STATIC_CHECK(
        std::is_same<merge_discipline_of_t<DCmVector>,
                     std::integral_constant<DMergeDiscipline,
                                            DMergeDiscipline::sequence>
                    >::value);
    D_CM_STATIC_CHECK(
        std::is_same<merge_discipline_of_t<DCmMap>,
                     std::integral_constant<DMergeDiscipline,
                                            DMergeDiscipline::map>
                    >::value);
    D_CM_CHECK(merge_discipline_of_t<DCmSet>::value
                   == merge_discipline_of<DCmSet>::value);

    // the trait is NOT itself an integral_constant
    D_CM_STATIC_CHECK(
        std::is_base_of<merge_discipline_of_t<DCmVector>,
                        merge_discipline_of<DCmVector> >::value == false);

    // constexpr
    D_CM_STATIC_CHECK(merge_discipline_of<DCmVector>::value
                          == DMergeDiscipline::sequence);

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    D_CM_STATIC_CHECK(merge_discipline_of_v<DCmMap> == DMergeDiscipline::map);

    D_CM_CHECK(merge_discipline_of_v<DCmVector>
                   == merge_discipline_of<DCmVector>::value);
    D_CM_CHECK(merge_discipline_of_v<DCmMultiset>
                   == merge_discipline_of<DCmMultiset>::value);
    D_CM_CHECK(merge_discipline_of_v<DCmPairVector>
                   == merge_discipline_of<DCmPairVector>::value);
    D_CM_CHECK(merge_discipline_of_v<int>
                   == merge_discipline_of<int>::value);
    D_CM_CHECK(merge_discipline_of_v<const DCmMap&>
                   == merge_discipline_of<DCmMap>::value);

#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    return ok;
}

NS_END  // testing
NS_END  // djinterp

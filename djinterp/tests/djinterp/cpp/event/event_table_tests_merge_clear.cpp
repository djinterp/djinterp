/*******************************************************************************
* djinterp [event]                             event_table_tests_merge_clear.cpp
*
*   Section III (merge + clear) - whole-table composition and teardown.
* merge realizes the pointwise concatenation rho (+) rho': it appends _other's
* entries key by key, assigns FRESH ids from this table's id space (the
* source's ids are not preserved), keeps this table's existing entries first
* within each key, preserves each entry's enabled state, returns the number of
* entries merged, and leaves the source untouched; the empty table is the
* identity.  clear empties every bucket and zeroes the counts.  clear_for
* erases a single key's bucket and adjusts the counts by exactly that bucket's
* total/enabled contribution (a no-op on a missing key), including a bucket
* mixing enabled and disabled entries.
*   A table moved from is empty, its counts 0, whether by construction or by
* assignment. An assignment over a table whose handlers' states edit it as
* they go (unbinding a letter, clearing all or a key, binding more) leaves it
* holding the source's letters, its counts agreeing with them; and a running
* dispatch has the letters the assignment removes on record, as clear's are.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_table_tests_merge_clear.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.26
*******************************************************************************/

// std
#include <memory>  // std::make_shared, std::shared_ptr
// djinterp
#include "event_table_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

namespace
{
    // DTableEditor
    //   fixture: a handler's state that edits its table as it is destroyed:
    // 'r' unbinds another letter, 'k' clears the table, 'f' clears KEY_A, and
    // 'i' binds eight letters under KEY_B.
    struct DTableEditor
    {
        DTableEditor(
            DEventTable* _table,
            DHandlerId   _other,
            char         _act
        )
            : table(_table),
              other(_other),
              act(_act)
        {}

        ~DTableEditor()
        {
            switch (act)
            {
                case 'r':
                    table->remove(other);
                    break;

                case 'k':
                    table->clear();
                    break;

                case 'f':
                    table->clear_for(KEY_A);
                    break;

                default:
                    for (int i = 0; i < 8; ++i)
                    {
                        table->insert(KEY_B,
                                      &ret_pass);
                    }
                    break;
            }
        }

        DEventTable* table;
        DHandlerId   other;
        char         act;
    };

    // table_agrees
    //   helper: whether a table's counts are those of the letters it holds.
    bool
    table_agrees(
        const DEventTable& _table
    )
    {
        std::size_t total   = 0;
        std::size_t enabled = 0;

        _table.for_each_entry(
            [&total, &enabled](std::size_t,
                               const internal::DHandlerEntry& _entry)
            {
                ++total;

                // the mask's count
                if (_entry.m_enabled)
                {
                    ++enabled;
                }
            });

        return ( (total == _table.total_count())     &&
                 (enabled == _table.enabled_count()) );
    }

    // fill_with_editor
    //   helper: three letters under KEY_A and KEY_B, the last held by a state
    // that edits the table as it goes, its only owner the table.
    void
    fill_with_editor(
        DEventTable& _table,
        char         _act
    )
    {
        const DHandlerId first = _table.insert(KEY_A,
                                               &ret_pass);

        _table.insert(KEY_B,
                      &ret_consume);

        const std::shared_ptr<DTableEditor> editor =
            std::make_shared<DTableEditor>(&_table,
                                           first,
                                           _act);

        _table.insert(KEY_A,
                      [editor](void*) -> DVerdict
                      {
                          return DVerdict::pass;
                      });

        return;
    }
}

// tests_merge_into_empty
bool tests_merge_into_empty()
{
    bool ok = true;

    // merging a populated source into an empty table copies every entry, with
    // counts and the returned tally reflecting the source.
    DEventTable src;
    src.insert(KEY_A, &ret_pass);
    src.insert(KEY_A, &ret_consume);
    src.insert(KEY_B, &ret_pass);

    DEventTable dst;
    std::size_t merged = dst.merge(src);

    ok = D_ET_CHECK(merged == 3u) && ok;
    ok = D_ET_CHECK(dst.total_count() == 3u) && ok;
    ok = D_ET_CHECK(dst.enabled_count() == 3u) && ok;
    ok = D_ET_CHECK(dst.type_key_count() == 2u) && ok;
    ok = D_ET_CHECK(dst.count_for(KEY_A) == 2u) && ok;
    ok = D_ET_CHECK(dst.count_for(KEY_B) == 1u) && ok;

    // the copied callables are intact and in source order within the key.
    const std::vector<internal::DHandlerEntry>* la = dst.entries_for(KEY_A);
    ok = D_ET_CHECK(la != nullptr && la->size() == 2u) && ok;
    // the entries, only where both are there to read.
    if (la != nullptr && la->size() == 2u)
    {
        ok = D_ET_CHECK((*la)[0].m_invoke(nullptr) == DVerdict::pass) && ok;
        ok = D_ET_CHECK((*la)[1].m_invoke(nullptr) == DVerdict::consume) && ok;
    }

    return ok;
}

// tests_merge_order_and_fresh_ids
bool tests_merge_order_and_fresh_ids()
{
    bool ok = true;

    // dst already holds an entry under KEY_A (id 1). src holds an entry under
    // KEY_A whose own id also happens to be 1.
    DEventTable dst;
    dst.insert(KEY_A, &ret_pass);        // dst id 1

    DEventTable src;
    src.insert(KEY_A, &ret_consume);     // src id 1

    std::size_t merged = dst.merge(src);
    ok = D_ET_CHECK(merged == 1u) && ok;
    ok = D_ET_CHECK(dst.count_for(KEY_A) == 2u) && ok;

    const std::vector<internal::DHandlerEntry>* la = dst.entries_for(KEY_A);
    ok = D_ET_CHECK(la != nullptr && la->size() == 2u) && ok;
    // the entries, only where both are there to read.
    if (la != nullptr && la->size() == 2u)
    {
        // this table's existing entry stays first...
        ok = D_ET_CHECK((*la)[0].m_id.m_value == 1u) && ok;
        ok = D_ET_CHECK((*la)[0].m_invoke(nullptr) == DVerdict::pass) && ok;

        // ...and the merged copy receives a FRESH id from dst's space (2),
        // not the source's id (1).
        ok = D_ET_CHECK((*la)[1].m_id.m_value == 2u) && ok;
        ok = D_ET_CHECK((*la)[1].m_invoke(nullptr) == DVerdict::consume) && ok;
    }

    // a subsequent insert continues from the advanced counter.
    DHandlerId after = dst.insert(KEY_A, &ret_pass);
    ok = D_ET_CHECK(after.m_value == 3u) && ok;

    return ok;
}

// tests_merge_preserves_enabled
bool tests_merge_preserves_enabled()
{
    bool ok = true;

    // a disabled source entry stays disabled after merging, and contributes to
    // the total but not the enabled count.
    DEventTable src;
    DHandlerId s1 = src.insert(KEY_A, &ret_pass);    // enabled
    DHandlerId s2 = src.insert(KEY_A, &ret_pass);    // will disable
    src.disable(s2);
    (void)s1;

    DEventTable dst;
    std::size_t merged = dst.merge(src);

    ok = D_ET_CHECK(merged == 2u) && ok;
    ok = D_ET_CHECK(dst.total_count() == 2u) && ok;
    ok = D_ET_CHECK(dst.enabled_count() == 1u) && ok;

    const std::vector<internal::DHandlerEntry>* la = dst.entries_for(KEY_A);
    ok = D_ET_CHECK(la != nullptr && la->size() == 2u) && ok;
    // the entries, only where both are there to read.
    if (la != nullptr && la->size() == 2u)
    {
        ok = D_ET_CHECK((*la)[0].m_enabled) && ok;
        ok = D_ET_CHECK(!(*la)[1].m_enabled) && ok;
    }

    return ok;
}

// tests_merge_identity_and_src_untouched
bool tests_merge_identity_and_src_untouched()
{
    bool ok = true;

    // X (+) empty leaves X unchanged and merges nothing.
    DEventTable x;
    x.insert(KEY_A, &ret_pass);
    DEventTable empty;

    std::size_t merged_empty = x.merge(empty);
    ok = D_ET_CHECK(merged_empty == 0u) && ok;
    ok = D_ET_CHECK(x.total_count() == 1u) && ok;
    ok = D_ET_CHECK(x.type_key_count() == 1u) && ok;

    // merging X into a fresh table leaves the source X untouched.
    DEventTable src;
    src.insert(KEY_A, &ret_pass);
    src.insert(KEY_B, &ret_pass);

    DEventTable dst;
    dst.merge(src);

    ok = D_ET_CHECK(src.total_count() == 2u) && ok;
    ok = D_ET_CHECK(src.enabled_count() == 2u) && ok;
    ok = D_ET_CHECK(src.type_key_count() == 2u) && ok;

    return ok;
}

// tests_clear
bool tests_clear()
{
    bool ok = true;

    DEventTable t;
    t.insert(KEY_A, &ret_pass);
    t.insert(KEY_A, &ret_pass);
    t.insert(KEY_B, &ret_pass);

    // clear empties every bucket and zeroes the counts.
    t.clear();
    ok = D_ET_CHECK(t.total_count() == 0u) && ok;
    ok = D_ET_CHECK(t.enabled_count() == 0u) && ok;
    ok = D_ET_CHECK(t.type_key_count() == 0u) && ok;
    ok = D_ET_CHECK(t.entries_for(KEY_A) == nullptr) && ok;
    ok = D_ET_CHECK(!t.has_entries_for(KEY_B)) && ok;

    // clearing an already-empty table is a safe no-op.
    t.clear();
    ok = D_ET_CHECK(t.total_count() == 0u) && ok;

    // the table is reusable after clear.
    DHandlerId a = t.insert(KEY_A, &ret_pass);
    ok = D_ET_CHECK(t.total_count() == 1u && t.contains(a)) && ok;

    return ok;
}

// tests_clear_for
bool tests_clear_for()
{
    bool ok = true;

    DEventTable t;
    t.insert(KEY_A, &ret_pass);
    t.insert(KEY_A, &ret_pass);    // KEY_A: 2 entries
    t.insert(KEY_B, &ret_pass);    // KEY_B: 1 entry

    // clearing one key erases its bucket and subtracts exactly that bucket's
    // contribution from the counts, leaving other keys intact.
    t.clear_for(KEY_A);
    ok = D_ET_CHECK(t.total_count() == 1u) && ok;
    ok = D_ET_CHECK(t.enabled_count() == 1u) && ok;
    ok = D_ET_CHECK(t.type_key_count() == 1u) && ok;
    ok = D_ET_CHECK(t.entries_for(KEY_A) == nullptr) && ok;   // key erased
    ok = D_ET_CHECK(t.count_for(KEY_B) == 1u) && ok;          // other key kept

    return ok;
}

// tests_clear_for_missing_noop
bool tests_clear_for_missing_noop()
{
    bool ok = true;

    DEventTable t;
    t.insert(KEY_A, &ret_pass);

    // clearing a key with no bucket changes nothing.
    t.clear_for(KEY_C);
    ok = D_ET_CHECK(t.total_count() == 1u) && ok;
    ok = D_ET_CHECK(t.enabled_count() == 1u) && ok;
    ok = D_ET_CHECK(t.type_key_count() == 1u) && ok;

    return ok;
}

// tests_clear_for_mixed_enabled
bool tests_clear_for_mixed_enabled()
{
    bool ok = true;

    // a bucket mixing enabled and disabled entries adjusts both counts
    // correctly: total drops by the bucket size, enabled drops by only the
    // enabled members.
    DEventTable t;
    t.insert(KEY_A, &ret_pass);                  // enabled
    DHandlerId a2 = t.insert(KEY_A, &ret_pass);  // disabled below
    t.insert(KEY_A, &ret_pass);                  // enabled
    t.disable(a2);
    t.insert(KEY_B, &ret_pass);                  // enabled, other key

    // totals now: 4 entries, 3 enabled.
    ok = D_ET_CHECK(t.total_count() == 4u) && ok;
    ok = D_ET_CHECK(t.enabled_count() == 3u) && ok;

    t.clear_for(KEY_A);   // removes 3 entries, 2 of them enabled
    ok = D_ET_CHECK(t.total_count() == 1u) && ok;
    ok = D_ET_CHECK(t.enabled_count() == 1u) && ok;
    ok = D_ET_CHECK(t.type_key_count() == 1u) && ok;

    return ok;
}

// tests_move_leaves_empty
bool tests_move_leaves_empty()
{
    bool ok = true;

    // a table moved from by construction is empty, its counts 0, and the new
    // table holds every letter with its mask.
    DEventTable t;
    t.insert(KEY_A, &ret_pass);
    DHandlerId off = t.insert(KEY_A, &ret_pass);
    t.insert(KEY_B, &ret_pass);
    t.disable(off);

    DEventTable moved(std::move(t));
    ok = D_ET_CHECK(moved.total_count() == 3u) && ok;
    ok = D_ET_CHECK(moved.enabled_count() == 2u) && ok;
    ok = D_ET_CHECK(moved.type_key_count() == 2u) && ok;
    ok = D_ET_CHECK(!moved.is_enabled(off)) && ok;
    ok = D_ET_CHECK(t.total_count() == 0u) && ok;
    ok = D_ET_CHECK(t.enabled_count() == 0u) && ok;
    ok = D_ET_CHECK(t.type_key_count() == 0u) && ok;

    // it is reusable, and counts from 0.
    t.insert(KEY_C, &ret_pass);
    ok = D_ET_CHECK(t.total_count() == 1u && table_agrees(t)) && ok;

    // a table moved from by assignment is as empty.
    DEventTable other;
    other.insert(KEY_C, &ret_consume);
    other = std::move(moved);
    ok = D_ET_CHECK(other.total_count() == 3u) && ok;
    ok = D_ET_CHECK(other.enabled_count() == 2u) && ok;
    ok = D_ET_CHECK(other.count_for(KEY_C) == 0u) && ok;
    ok = D_ET_CHECK(moved.total_count() == 0u) && ok;
    ok = D_ET_CHECK(moved.enabled_count() == 0u) && ok;
    ok = D_ET_CHECK(moved.type_key_count() == 0u) && ok;

    return ok;
}

// tests_assign_states_edit
bool tests_assign_states_edit()
{
    static const char ACTS[] = { 'r', 'k', 'f', 'i' };
    bool              ok     = true;

    // whatever a state does to its table as the assignment lets it go, the
    // table ends with the source's letters, its counts agreeing with them.
    for (std::size_t i = 0; i < sizeof(ACTS); ++i)
    {
        DEventTable source;
        source.insert(KEY_C, &ret_pass);
        source.insert(KEY_C, &ret_consume);

        // by copy: the source is unchanged
        {
            DEventTable t;
            fill_with_editor(t, ACTS[i]);

            t = source;
            ok = D_ET_CHECK(t.total_count() == 2u) && ok;
            ok = D_ET_CHECK(t.enabled_count() == 2u) && ok;
            ok = D_ET_CHECK(t.type_key_count() == 1u) && ok;
            ok = D_ET_CHECK(t.count_for(KEY_C) == 2u) && ok;
            ok = D_ET_CHECK(table_agrees(t)) && ok;
            ok = D_ET_CHECK(source.total_count() == 2u) && ok;
        }

        // by move: the source is left empty
        {
            DEventTable t;
            fill_with_editor(t, ACTS[i]);

            t = std::move(source);
            ok = D_ET_CHECK(t.total_count() == 2u) && ok;
            ok = D_ET_CHECK(t.type_key_count() == 1u) && ok;
            ok = D_ET_CHECK(t.count_for(KEY_C) == 2u) && ok;
            ok = D_ET_CHECK(table_agrees(t)) && ok;
            ok = D_ET_CHECK(source.total_count() == 0u) && ok;
            ok = D_ET_CHECK(source.type_key_count() == 0u) && ok;
        }
    }

    return ok;
}

// tests_assign_records_for_dispatch
bool tests_assign_records_for_dispatch()
{
    bool ok = true;

    // a dispatch running over a table assigned to has the letters the
    // assignment removes on record with their masks, as clear's are, and the
    // record goes when the dispatch ends.
    DEventTable t;
    DHandlerId on  = t.insert(KEY_A, &ret_pass);
    DHandlerId off = t.insert(KEY_B, &ret_pass);
    t.disable(off);

    DEventTable source;
    source.insert(KEY_C, &ret_pass);

    t.watch();
    t = source;
    ok = D_ET_CHECK(t.departed_enabled(on, false)) && ok;
    ok = D_ET_CHECK(!t.departed_enabled(off, true)) && ok;
    ok = D_ET_CHECK(t.total_count() == 1u && table_agrees(t)) && ok;
    t.unwatch();
    ok = D_ET_CHECK(!t.departed_enabled(on, false)) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp

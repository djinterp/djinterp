/*******************************************************************************
* djinterp [tools]                                                 test_daudit.c
*
* Exercises `daudit.h`: replays repairs from this tool's own history against
* the audit.  Each case states the verdict the gate must reach; a case that
* passes when it should fail means the gate cannot be trusted.
*
*
* requires:  C11
* path:      /tests/djinterp/tools/dawk/test_daudit.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/daudit.h"  // corresponding header
// std
#include <stdio.h>   // printf
#include <string.h>  // memset


static int dj_internal_failed = 0;

/**
 * @brief Replays one repair against the audit, and prints its verdict.
 *
 * @param[in] _name     what the case is, as printed.
 * @param[in] _before   the line before the repair.
 * @param[in] _after    the line after it.
 * @param[in] _claim    what the repair claims to have done.
 * @param[in] _want_ok  1 when the gate must accept the repair, 0 when it must
 *                      refuse it.
 *
 * A case whose verdict is not the one wanted is counted in dj_internal_failed.
 */
static
void
d_tests_audit_case(
    const char*           _name,
    const char*           _before,
    const char*           _after,
    struct dj_audit_claim _claim,
    int                   _want_ok
)
{
    const char* why = NULL;
    const int   ok  = d_audit_verify(_before,
                                     _after,
                                     &_claim,
                                     &why);
    const int   hit = (ok == _want_ok);

    // the wrong verdict
    if (!hit)
    {
        ++dj_internal_failed;
    }

    printf("  %s  %-44s %s%s%s\n",
           hit ? "ok  " : "FAIL",
           _name,
           ok ? "accepted" : "refused",
           ok ? "" : ": ",
           ok ? "" : why);

    return;
}

/*
d_tests_audit_right
  Repairs that were right: the gate accepts each.
  Tests the following:
  - a date's unit moved to column 80
  - a closing rule widened by one star
  - a tag list swapped
  - a bare #endif given a comment
  - a stale block comment converted
*/
static
void
d_tests_audit_right(void)
{
    struct dj_audit_claim claim = {0};

    printf("-- repairs that were right --\n");
    claim.kind = D_AUDIT_GEOMETRY;
    d_tests_audit_case("date unit moved to column 80",
                       "* author(s): X          created: 2023.03.12",
                       "* author(s): X                created: 2023.03.12",
                       claim,
                       1);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind = D_AUDIT_FILL;
    d_tests_audit_case("closing rule widened by one star",
                       "***/",
                       "****/",
                       claim,
                       1);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind    = D_AUDIT_SWAP;
    claim.head    = 12;
    claim.run     = 2;
    claim.expect  = "db";
    claim.head2   = 16;
    claim.run2    = 6;
    claim.expect2 = "config";
    d_tests_audit_case("tag list swapped",
                       "* djinterp [db][config]  x.h",
                       "* djinterp [config][db]  x.h",
                       claim,
                       1);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind  = D_AUDIT_INSERT;
    claim.head  = 6;
    claim.value = "  // G_H";
    d_tests_audit_case("bare #endif given a comment",
                       "#endif",
                       "#endif  // G_H",
                       claim,
                       1);
    claim.replaces = 1;
    d_tests_audit_case("stale block comment converted",
                       "#endif  /*  OLD_ */",
                       "#endif  // G_H",
                       claim,
                       1);

    return;
}

/*
d_tests_audit_caught
  Corruptions this tool actually produced: the gate refuses each.
  Tests the following:
  - a value glued to its label
  - a title rebuilt from the node's text, not the line
  - stale offsets that spliced a name into itself
  - a fill repair that changed other text
  - a block comment holding prose, discarded
*/
static
void
d_tests_audit_caught(void)
{
    struct dj_audit_claim claim = {0};

    printf("-- corruptions this tool actually produced --\n");
    claim.kind = D_AUDIT_GEOMETRY;
    d_tests_audit_case("value glued to its label",
                       "* x created:   2023.03.12",
                       "* x created:2023.03.12",
                       claim,
                       0);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind   = D_AUDIT_SUBSTITUTE;
    claim.head   = 65;
    claim.run    = 13;
    claim.expect = "cfg_archive.h";
    claim.value  = "cfg_archive.h";
    d_tests_audit_case("title rebuilt from the node's text, not the line",
                       "cfg_archive.h",
                       "cfg_archive.h",
                       claim,
                       0);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind   = D_AUDIT_SUBSTITUTE;
    claim.head   = 19;
    claim.run    = 6;
    claim.expect = "fn_bui";
    claim.value  = "fn_builder.h";
    d_tests_audit_case("stale offsets spliced a name into itself",
                       "* djinterp [c]     fn_builder.h",
                       "* djinterp [c]     fn_builder.huilder.h",
                       claim,
                       0);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind = D_AUDIT_FILL;
    d_tests_audit_case("fill repair that changed other text",
                       "***/",
                       "**x*/",
                       claim,
                       0);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind     = D_AUDIT_INSERT;
    claim.head     = 6;
    claim.value    = "  // G_H";
    claim.replaces = 1;
    d_tests_audit_case("block comment holding prose discarded",
                       "#endif  /* keep this note */",
                       "#endif  // G_H",
                       claim,
                       0);

    return;
}

/*
d_tests_audit_unseen
  Corruptions the gate cannot see: a wrong node, faithfully repaired.  The
  gate accepts each; the cases record what it cannot promise.
  Tests the following:
  - 'date:' inside 'update:' relabelled
  - a comment appended beside a block comment
*/
static
void
d_tests_audit_unseen(void)
{
    struct dj_audit_claim claim = {0};

    printf("-- corruptions the gate CANNOT see (a wrong node, faithfully "
           "repaired) --\n");
    claim.kind   = D_AUDIT_SUBSTITUTE;
    claim.head   = 24;
    claim.run    = 4;
    claim.expect = "date";
    claim.value  = "created";
    d_tests_audit_case("'date:' inside 'update:' relabelled",
                       "*     rcu - read-copy-update: x",
                       "*     rcu - read-copy-upcreated: x",
                       claim,
                       1);
    memset(&claim,
           0,
           sizeof(claim));
    claim.kind  = D_AUDIT_INSERT;
    claim.head  = 17;
    claim.value = "  // G_H";
    d_tests_audit_case("comment appended beside a block comment",
                       "#endif  /* OLD */",
                       "#endif  /* OLD */  // G_H",
                       claim,
                       1);

    return;
}

/*
main
  Runs the cases.
*/
int
main(void)
{
    d_tests_audit_right();
    d_tests_audit_caught();
    d_tests_audit_unseen();

    printf("\n%d case(s) reached the wrong verdict\n",
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}

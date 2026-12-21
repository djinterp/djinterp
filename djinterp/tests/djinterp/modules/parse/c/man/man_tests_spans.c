/*******************************************************************************
* djinterp [parse.man]                                         man_tests_spans.c
*
* The man suite's code spans block: each kind HELP_JSON.md gives a span,
* told by its form and by its mark, in each mode, and the errors and caveats
* a span can give, against djinterp's own description.
*   A KIND LINE writes each code span of a page, in its order, as its kind's
* digit, enum dj_parse_man_kind: 0 plain, 1 an option, 2 a setting, 3 a
* variable, 4 a command, 5 a file, 6 an argument, 7 a djin, 8 a value, 9
* literal.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/man/man_tests_spans.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./man_tests.h"  // corresponding header


/**
 * @brief Writes each code span below a node, in order, as its kind's digit.
 *
 * @param[in]     _page   the page.
 * @param[in]     _index  the node.
 * @param[out]    _out    the line.
 * @param[in]     _room   its bytes.
 * @param[in,out] _used   the bytes written.
 */
static
void
d_internal_kinds_of(
    const struct dj_parse_man_page* _page,
    uint32_t                        _index,
    char*                           _out,
    size_t                          _room,
    size_t*                         _used
)
{
    const struct dj_parse_man_page_node* node = d_parse_man_page_node(_page,
                                                                      _index);
    uint32_t                             at   = node->first;

    if ( (node->type == (uint8_t)D_PARSE_MAN_NODE_CODE) &&
         (*_used + 1u < _room) )
    {
        _out[*_used] = (char)('0' + (node->kind % 10u));
        *_used      += 1u;
    }

    while (at != D_PARSE_MAN_NO_NODE)
    {
        d_internal_kinds_of(_page,
                            at,
                            _out,
                            _room,
                            _used);
        at = d_parse_man_page_node(_page,
                                   at)->next;
    }

    _out[*_used] = '\0';

    return;
}

/**
 * @brief Whether a prose's code spans are of the kinds wanted, in a mode,
 *        with the diagnostics wanted; where not, what they are is noted.
 *
 * @param[in] _prose  the prose, NUL-terminated.
 * @param[in] _spans  D_PARSE_MAN_SPANS_* bits.
 * @param[in] _kinds  the kind line wanted.
 * @param[in] _diags  the diagnostics wanted.
 * @return true where they are.
 */
static
bool
d_internal_kinds(
    const char* _prose,
    unsigned    _spans,
    const char* _kinds,
    const char* _diags
)
{
    static struct dj_tests_man_run run;
    char                           kinds[128];  // filled before it is read
    size_t                         used = 0u;
    bool                           ok   = false;
    uint32_t                       root = D_PARSE_MAN_NO_NODE;

    kinds[0] = '\0';
    d_tests_man_djinterp(&run,
                         _prose,
                         _spans);
    root = d_parse_man_page_root(&run.page);

    // the spans of the prose's DESCRIPTION, the page's own left out
    if (root != D_PARSE_MAN_NO_NODE)
    {
        const uint32_t section = d_tests_man_find(
                                     &run.page,
                                     (int)D_PARSE_MAN_NODE_SECTION,
                                     "NOTES");

        if (section != D_PARSE_MAN_NO_NODE)
        {
            d_internal_kinds_of(&run.page,
                                section,
                                kinds,
                                sizeof(kinds),
                                &used);
        }
    }

    ok = (strcmp(kinds,
                 _kinds) == 0);

    if (!ok)
    {
        D_TEST_NOTE("kinds: \"%s\", not \"%s\"",
                    kinds,
                    _kinds);
    }

    ok = ( (d_tests_man_diags_are(&run,
                                  _diags)) &&
           (ok) );
    d_tests_man_close(&run);

    return ok;
}

/*
d_tests_man_spans_forms
  Each kind by its form.
  Tests the following:
  - options, long and short, settings with and without a value, variables
    by name and by prefix, commands by their path, files, arguments by
    their upper case, and a djin alone
  - a number, and a span of no form, plain: a value comes only from a mark,
    or after an option's or a setting's =
*/
bool
d_tests_man_spans_forms(void)
{
    D_TEST_REQUIRE(d_internal_kinds(
        "# NOTES\n\n"
        "`--color` and `-q`; `desc.style` and `desc.style=facts`;\n"
        "`NO_COLOR` and `DJINTERP_DESC_STYLE`; `djinterp get`;\n"
        "`~/lib` and `./plugins`; `SETTING`; `desc`; `3`; `x + y`.\n",
        D_PARSE_MAN_SPANS_FORMS,
        "1122334556700",
        ""));

    return true;
}

/*
d_tests_man_spans_marks
  Each kind by its mark.
  Tests the following:
  - a span marked with each kind's mark is of that kind, its value checked
    as its form's would be
  - a mark of no kind refused at the span
*/
bool
d_tests_man_spans_marks(void)
{
    D_TEST_REQUIRE(d_internal_kinds(
        "# NOTES\n\n"
        "`--color`{.opt} `desc.style`{.set} `TERM`{.env} `list`{.cmd}\n"
        "`a/b`{.file} `NAME`{.arg} `log`{.djin} `json`{.val} `--`{.lit}\n",
        D_PARSE_MAN_SPANS_FORMS | D_PARSE_MAN_SPANS_MARKUP,
        "123456789",
        ""));
    D_TEST_REQUIRE(d_internal_kinds(
        "# NOTES\n\n"
        "`x`{.nosuch}\n",
        D_PARSE_MAN_SPANS_FORMS | D_PARSE_MAN_SPANS_MARKUP,
        "0",
        "3:4:mark"));

    return true;
}

/*
d_tests_man_spans_modes
  The modes against each other.
  Tests the following:
  - off: every span plain, nothing checked
  - options: an option where it begins with -, else plain
  - markup alone: a mark read, a span with none plain
*/
bool
d_tests_man_spans_modes(void)
{
    static const char prose[] =
        "# NOTES\n\n"
        "`--color` `--nosuch` `desc.style` `json`{.val}\n";

    D_TEST_REQUIRE(d_internal_kinds(prose,
                                    D_PARSE_MAN_SPANS_OFF,
                                    "0000",
                                    ""));
    D_TEST_REQUIRE(d_internal_kinds(prose,
                                    D_PARSE_MAN_SPANS_OPTIONS,
                                    "1100",
                                    "3:11:unknown"));
    D_TEST_REQUIRE(d_internal_kinds(prose,
                                    D_PARSE_MAN_SPANS_MARKUP,
                                    "0008",
                                    ""));

    return true;
}

/*
d_tests_man_spans_errors
  What a span can be wrong in.
  Tests the following:
  - an option the program does not have, refused as unknown
  - a value its setting does not take, refused as value
  - a dotted name under a djin that names no setting, refused as unknown
  - a dotted name under no djin, near a known one, plain, with a caveat
  - an option near a known one, refused as unknown: an option is checked
*/
bool
d_tests_man_spans_errors(void)
{
    D_TEST_REQUIRE(d_internal_kinds("# NOTES\n\n`--nosuch`\n",
                                    D_PARSE_MAN_SPANS_FORMS,
                                    "1",
                                    "3:1:unknown"));
    D_TEST_REQUIRE(d_internal_kinds("# NOTES\n\n`desc.style=wide`\n",
                                    D_PARSE_MAN_SPANS_FORMS,
                                    "2",
                                    "3:1:value"));
    D_TEST_REQUIRE(d_internal_kinds("# NOTES\n\n`desc.styel`\n",
                                    D_PARSE_MAN_SPANS_FORMS,
                                    "2",
                                    "3:1:unknown"));
    D_TEST_REQUIRE(d_internal_kinds("# NOTES\n\n`dsc.style`\n",
                                    D_PARSE_MAN_SPANS_FORMS,
                                    "0",
                                    "3:1:near"));
    D_TEST_REQUIRE(d_internal_kinds("# NOTES\n\n`--colour`\n",
                                    D_PARSE_MAN_SPANS_FORMS,
                                    "1",
                                    "3:1:unknown"));

    return true;
}

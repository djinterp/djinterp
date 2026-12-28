/*******************************************************************************
* djinterp [parse.man]                                         man_tests_write.c
*
* The man suite's writers block: djinterp's page in each form, held byte for
* byte to golden/, which mandoc's lint passes and a reader has checked;
* roff's escapes and CommonMark's, each where its text needs it; an option's
* name and its value told apart where a bracket is the name's; lines kept
* within 80 columns where their words let them, and none ending in a blank;
* and an output that refuses what it is given.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/man/man_tests_write.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./man_tests.h"  // corresponding header


// D_INTERNAL_BOTH
//   constant: forms and markup, the modes djinterp's prose is written for.
#define D_INTERNAL_BOTH  (D_PARSE_MAN_SPANS_FORMS | D_PARSE_MAN_SPANS_MARKUP)

/**
 * @brief Whether a form is as written in a file of the data, its lines'
 *        carriage returns aside, as a checkout on Windows gives every text
 *        file them; where not, the first line it differs at is noted.
 *
 * @param[in] _out   the form.
 * @param[in] _name  the file's name under data/.
 * @return true where it is, byte for byte.
 */
static
bool
d_internal_golden(
    const struct dj_tests_man_out* _out,
    const char*                    _name
)
{
    const struct dj_tests_man_datum* golden = d_tests_man_datum(_name);
    size_t                           i      = 0u;
    size_t                           at     = 0u;
    size_t                           line   = 1u;

    if (golden == NULL)
    {
        D_TEST_NOTE("%s: not in the data",
                    _name);

        return false;
    }

    // the first byte they differ at, and its line, a line's carriage return
    // passed over
    while ( (i < golden->size) &&
            (at < _out->used) )
    {
        if ( (golden->bytes[i] == '\r')  &&
             (i + 1u < golden->size)     &&
             (golden->bytes[i + 1u] == '\n') )
        {
            ++i;

            continue;
        }

        if ((unsigned char)_out->bytes[at] != golden->bytes[i])
        {
            break;
        }

        line += (golden->bytes[i] == '\n') ? 1u : 0u;
        ++i;
        ++at;
    }

    if ( (i != golden->size) ||
         (at != _out->used) )
    {
        D_TEST_NOTE("%s: differs at line %u",
                    _name,
                    (unsigned)line);

        return false;
    }

    return true;
}

/**
 * @brief Whether every line of a text is within 80 columns, a character a
 *        column, but a line of one word or a roff request's, and none ends
 *        in a blank but a CommonMark hard break.
 *
 * @param[in] _text  the text, NUL-terminated.
 * @param[in] _name  what it is, for the note.
 * @return true where it is.
 */
static
bool
d_internal_lines(
    const char* _text,
    const char* _name
)
{
    const char* at     = _text;
    size_t      number = 1u;

    while (*at != '\0')
    {
        const char*  end  = strchr(at,
                                   '\n');
        const size_t size = (end != NULL) ? (size_t)(end - at) : strlen(at);
        const char*  gap  = (const char*)memchr(at,
                                                ' ',
                                                size);
        size_t       wide = 0u;
        size_t       i    = 0u;

        // its columns, a character a column
        for (i = 0u; i < size; ++i)
        {
            wide += ( ((unsigned char)at[i] & 0xC0u) != 0x80u ) ? 1u : 0u;
        }

        // past 80 with a space to break at, or ending in a blank
        if ( ( (wide > 80u)   &&
               (gap != NULL)  &&
               (at[0] != '.') ) ||
             ( (size != 0u)                 &&
               ( (at[size - 1u] == ' ') ||
                 (at[size - 1u] == '\t') )  &&
               ( (size < 2u) ||
                 (at[size - 2u] != ' ') ) ) )
        {
            D_TEST_NOTE("%s: line %u",
                        _name,
                        (unsigned)number);

            return false;
        }

        at      += size + ((end != NULL) ? 1u : 0u);
        number  += 1u;
    }

    return true;
}

/*
d_tests_man_write_golden
  djinterp's page.
  Tests the following:
  - its mdoc, its man(7) and its wiki page, each as golden/ holds it
*/
bool
d_tests_man_write_golden(void)
{
    static struct dj_tests_man_run   run;
    static struct dj_tests_man_out   out;
    const struct dj_tests_man_datum* prose =
        d_tests_man_datum("djinterp.prose.txt");

    D_TEST_REQUIRE(prose != NULL);
    d_tests_man_djinterp(&run,
                         (const char*)prose->bytes,
                         D_INTERNAL_BOTH);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MDOC,
                                     &out));
    D_TEST_REQUIRE(d_internal_golden(&out,
                                     "golden/djinterp.1.expected"));
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MAN,
                                     &out));
    D_TEST_REQUIRE(d_internal_golden(&out,
                                     "golden/djinterp.man.expected"));
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_WIKI,
                                     &out));
    D_TEST_REQUIRE(d_internal_golden(&out,
                                     "golden/djinterp.md.expected"));
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_write_escapes
  Escapes.
  Tests the following:
  - roff: a backslash as \e, a line's leading dot and apostrophe after \&,
    a character past ASCII as \[uXXXX], an option's minus as \-
  - CommonMark: * _ ` [ ] < > escaped everywhere, # - + = at a line's start
*/
bool
d_tests_man_write_escapes(void)
{
    static struct dj_tests_man_run run;
    static struct dj_tests_man_out out;

    d_tests_man_djinterp(&run,
                         "# NOTES\n\n"
                         "A back\\\\slash, caf\xC3\xA9, and `--color`.\n"
                         ".dot\n"
                         "'quote\n\n"
                         "Stars \\* and \\_ and \\[x\\] and \\<y\\>;\n"
                         "\\# not a heading.\n",
                         D_INTERNAL_BOTH);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MAN,
                                     &out));
    D_TEST_REQUIRE(strstr(out.bytes,
                          "A back\\eslash, caf\\[u00E9], and "
                          "\\fB\\-\\-color\\fR.\n"
                          "\\&.dot\n"
                          "\\&'quote\n") != NULL);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MDOC,
                                     &out));
    D_TEST_REQUIRE(strstr(out.bytes,
                          "A back\\eslash, caf\\[u00E9], and\n"
                          ".Fl \\-color .\n"
                          "\\&.dot\n"
                          "\\&'quote\n") != NULL);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_WIKI,
                                     &out));
    D_TEST_REQUIRE(strstr(out.bytes,
                          "Stars \\* and \\_ and \\[x\\] and \\<y\\>;\n"
                          "\\# not a heading.\n") != NULL);
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_write_brackets
  An option whose span has a bracket.
  Tests the following:
  - a bracket no = follows is the name's own, at the name's end and before
    more of it: written whole as mdoc, as man(7) and as CommonMark, with no
    value read from past it
  - [= still begins an optional value, which man(7) sets in italic
*/
bool
d_tests_man_write_brackets(void)
{
    static struct dj_tests_man_run run;
    static struct dj_tests_man_out out;

    d_tests_man_mdoc(&run,
                     ".Dd December 20, 2026\n"
                     ".Dt X 1\n"
                     ".Os\n"
                     ".Sh NAME\n"
                     ".Nm x\n"
                     ".Nd a page of options\n"
                     ".Sh DESCRIPTION\n"
                     "First\n"
                     ".Fl b[\n"
                     "then\n"
                     ".Fl o[FILE]\n"
                     "then\n"
                     ".Fl c Ns Op = Ns Ar WHEN\n"
                     "last.\n");
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MAN,
                                     &out));
    D_TEST_REQUIRE(strstr(out.bytes,
                          "First \\fB\\-b[\\fR then "
                          "\\fB\\-o[FILE]\\fR then "
                          "\\fB\\-c\\fR[=\\fIWHEN\\fR]\\fR") != NULL);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_MDOC,
                                     &out));
    D_TEST_REQUIRE(strstr(out.bytes,
                          "First\n"
                          ".Fl b[\n"
                          "then\n"
                          ".Fl o[FILE]\n"
                          "then\n"
                          ".Fl c Ns Op = Ns Ar WHEN\n") != NULL);
    D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                     D_PARSE_MAN_FORMAT_WIKI,
                                     &out));
    D_TEST_REQUIRE(strstr(out.bytes,
                          "First `-b[` then `-o[FILE]` then "
                          "`-c[=WHEN]`") != NULL);
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_write_lines
  Lines.
  Tests the following:
  - in each form of djinterp's page and of the hand-written page, no line
    past 80 bytes where it has a space to break at, and none ending in a
    blank but a CommonMark hard break
*/
bool
d_tests_man_write_lines(void)
{
    static struct dj_tests_man_run   run;
    static struct dj_tests_man_out   out;
    const struct dj_tests_man_datum* prose =
        d_tests_man_datum("djinterp.prose.txt");
    const struct dj_tests_man_datum* hand  =
        d_tests_man_datum("pages/hand.1.txt");
    int                              form  = 0;

    D_TEST_REQUIRE( (prose != NULL) &&
                    (hand != NULL) );
    d_tests_man_djinterp(&run,
                         (const char*)prose->bytes,
                         D_INTERNAL_BOTH);

    for (form = (int)D_PARSE_MAN_FORMAT_MDOC;
         form <= (int)D_PARSE_MAN_FORMAT_WIKI;
         ++form)
    {
        D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                         (enum dj_parse_man_format)form,
                                         &out));
        D_TEST_REQUIRE(d_internal_lines(out.bytes,
                                        "djinterp"));
    }

    d_tests_man_close(&run);
    d_tests_man_mdoc(&run,
                     (const char*)hand->bytes);

    for (form = (int)D_PARSE_MAN_FORMAT_MAN;
         form <= (int)D_PARSE_MAN_FORMAT_WIKI;
         ++form)
    {
        D_TEST_REQUIRE(d_tests_man_write(&run.page,
                                         (enum dj_parse_man_format)form,
                                         &out));
        D_TEST_REQUIRE(d_internal_lines(out.bytes,
                                        "hand.1"));
    }

    d_tests_man_close(&run);

    return true;
}

/**
 * @brief An output that refuses everything.
 *
 * @param[in] _ctx    unused.
 * @param[in] _bytes  unused.
 * @param[in] _size   unused.
 * @return false.
 */
static
bool
d_internal_refuse(
    void*       _ctx,
    const char* _bytes,
    size_t      _size
)
{
    (void)_ctx;
    (void)_bytes;
    (void)_size;

    return false;
}

/*
d_tests_man_write_refused
  Writing that cannot be done.
  Tests the following:
  - an output that refuses its bytes fails the write
  - a form there is not, and an empty page, written as nothing
*/
bool
d_tests_man_write_refused(void)
{
    static struct dj_tests_man_run run;
    static struct dj_tests_man_out out;
    struct dj_parse_man_page       empty = {0};

    d_tests_man_djinterp(&run,
                         NULL,
                         D_PARSE_MAN_SPANS_FORMS);
    D_TEST_REQUIRE(run.built);
    D_TEST_REQUIRE(!d_parse_man_write(&run.page,
                                      D_PARSE_MAN_FORMAT_MAN,
                                      d_internal_refuse,
                                      NULL));
    D_TEST_REQUIRE(!d_tests_man_write(&run.page,
                                      (enum dj_parse_man_format)9,
                                      &out));
    D_TEST_REQUIRE(out.used == 0u);
    d_tests_man_close(&run);
    D_TEST_REQUIRE(d_parse_man_page_init(&empty));
    D_TEST_REQUIRE(!d_tests_man_write(&empty,
                                      D_PARSE_MAN_FORMAT_MDOC,
                                      &out));
    D_TEST_REQUIRE(out.used == 0u);
    d_parse_man_page_release(&empty);

    return true;
}

/*******************************************************************************
* djinterp [parse.mdoc]                                        mdoc_tests_roff.c
*
* The mdoc suite's roff block: the parts of roff(7) a page leans on.
* Comments, kept as events where asked; escapes, decoded and flagged, and
* those roff does not have; quoted words; strings the page defines and
* changes; and the requests the reader keeps, runs, or passes over with
* their bodies, each one it does not run said.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_roff.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/*
d_tests_mdoc_roff_comments
  Comments, kept or not.
  Tests the following:
  - \" to the end of its line, a line holding only one nothing at all, the
    spaces before one not the line's
  - \# to the end of its line and its newline, which joins the next line
    to what stands before it
  - with D_PARSE_MDOC_OPT_COMMENTS, each comment an event, as written, after
    its line's nodes
*/
bool
d_tests_mdoc_roff_comments(void)
{
    static const char page[]                    =
        ".\\\" a comment\ntext \\\" trailing\n.Ar x \\\" c\n";
    char              trace[D_TESTS_MDOC_TRACE] = {0};

    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".\\\" a comment\ntext \\\" "
                                         "trailing\n.Ar x \\\" c\n",
                                         0u,
                                         "+document text'text' +element:Ar "
                                         "text'x' -element -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("a \\#comment\nb\n\\# alone\n.Ar x\n",
                                         0u,
                                         "+document text'a b' +element:Ar "
                                         "text'x' -element -document",
                                         ""));

    // kept as events
    D_TEST_REQUIRE(d_tests_mdoc_trace(page,
                                      D_PARSE_MDOC_OPT_COMMENTS,
                                      0u,
                                      trace,
                                      sizeof(trace)));
    D_TEST_REQUIRE(strcmp(trace,
                          "+document comment' a comment' text'text' "
                          "comment' trailing' +element:Ar text'x' -element "
                          "comment' c' -document") == 0);

    return true;
}

/*
d_tests_mdoc_roff_escapes
  Escapes decoded, and those roff does not have.
  Tests the following:
  - characters by name, by bracketed name, by code point and by number
  - \e, \-, predefined strings, zero-width escapes, all decoded and
    flagged so
  - font changes dropped, the text flagged
  - a name roff does not have: U+FFFD in its place, the text flagged, and
    said at the escape
*/
bool
d_tests_mdoc_roff_escapes(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("\\(em \\[em] \\[u2014] \\N'45' \\e "
                                         "\\- \\(aq \\(lq\\(rq\n",
                                         D_PARSE_MDOC_FLAG_DECODED,
                                         "+document text'\xE2\x80\x94 "
                                         "\xE2\x80\x94 \xE2\x80\x94 - \\ - ' "
                                         "\xE2\x80\x9C\xE2\x80\x9D'{D} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("\\*q\\*(Lq\\*(Rq \\*R \\*(Ba "
                                         "a\\&b\\|c\\^d\n",
                                         D_PARSE_MDOC_FLAG_DECODED,
                                         "+document "
                                         "text'\"\xE2\x80\x9C\xE2\x80\x9D "
                                         "\xC2\xAE | abcd'{D} -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("\\fBbold\\fP \\fIit\\fR "
                                         "\\f(BIboth\\f[]\n",
                                         D_PARSE_MDOC_FLAG_DECODED |
                                         D_PARSE_MDOC_FLAG_FONT,
                                         "+document text'bold it both'{DF} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("a \\[nonesuch] b \\(xx\n",
                                         D_PARSE_MDOC_FLAG_DECODED |
                                         D_PARSE_MDOC_FLAG_REPLACED,
                                         "+document text'a \xEF\xBF\xBD b "
                                         "\xEF\xBF\xBD'{DR} -document",
                                         "1:3:escape 1:17:escape"));

    return true;
}

/*
d_tests_mdoc_roff_quoting
  Quoted words.
  Tests the following:
  - a quoted word of spaces one word, flagged quoted; "" in it a quote; an
    empty one a word too
  - a quote inside a word a quote
  - a quote left open: the word runs to the end of its line, and that is
    said
*/
bool
d_tests_mdoc_roff_quoting(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar \"a b\" \"say \"\"hi\"\"\" \"\" "
                                         "c\n",
                                         D_PARSE_MDOC_FLAG_QUOTED,
                                         "+document +element:Ar text'a b'{Q} "
                                         "text'say \"hi\"'{Q} text''{Q} "
                                         "text'c' -element -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar a\"b c\n",
                                         D_PARSE_MDOC_FLAG_QUOTED,
                                         "+document +element:Ar text'a\"b' "
                                         "text'c' -element -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar \"open quote\n",
                                         D_PARSE_MDOC_FLAG_QUOTED,
                                         "+document +element:Ar text'open "
                                         "quote'{Q} -element -document",
                                         "1:5:quote"));

    return true;
}

/*
d_tests_mdoc_roff_strings
  Strings the page defines, changes and names.
  Tests the following:
  - .ds defining a string, a leading quote kept out of its value; \*x,
    \*(xx and \*[name] naming one
  - .as appending to one, .rn renaming it, .rm removing it
  - a string never defined, or no longer: empty, and said where it is named
*/
bool
d_tests_mdoc_roff_strings(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".ds x ex\n.ds yy \"why not\n.ds "
                                         "long Long one\n\\*x \\*(yy "
                                         "\\*[long]\n",
                                         D_PARSE_MDOC_FLAG_DECODED,
                                         "+document +element:ds text'x' "
                                         "text'ex' -element +element:ds "
                                         "text'yy' text'\"why' text'not' "
                                         "-element +element:ds text'long' "
                                         "text'Long' text'one' -element "
                                         "text'ex why not Long one'{D} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".ds x ex\n.as x tra\n\\*x\n.rn x "
                                         "z\n\\*z \\*x\n.rm z\n\\*z\n",
                                         0u,
                                         "+document +element:ds text'x' "
                                         "text'ex' -element +element:as "
                                         "text'x' text'tra' -element "
                                         "text'extra' +element:rn text'x' "
                                         "text'z' -element text'extra ' "
                                         "+element:rm text'z' -element text'' "
                                         "-document",
                                         "5:5:undefined 7:1:undefined"));

    return true;
}

/*
d_tests_mdoc_roff_requests
  The requests the reader keeps, runs and passes over.
  Tests the following:
  - .br, .sp and the like kept as elements of their words
  - .nf to .fi: text lines literal, their spaces as written
  - .ig's body passed over, quietly; .de's, and .if's, .ie's and .el's,
    said; a braced body to its \}, the line's continuation joined
  - .TS and .EQ passed over to .TE and .EN, .so not read, each said
  - .cc not run, said; the no-break control character as the usual one
*/
bool
d_tests_mdoc_roff_requests(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".br\n.sp 2v\n.ft B\n",
                                         0u,
                                         "+document +element:br -element "
                                         "+element:sp text'2v' -element "
                                         "+element:ft text'B' -element "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".nf\n  kept  spaces\n.fi\nfilled  "
                                         "text\n",
                                         D_PARSE_MDOC_FLAG_LITERAL,
                                         "+document +element:nf -element "
                                         "text'  kept  spaces'{X} +element:fi "
                                         "-element text'filled  text' "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".ig\nskipped\n..\n.de XX\n.Ar "
                                         "body\n..\nafter\n",
                                         0u,
                                         "+document +element:ig -element "
                                         "+element:de text'XX' -element "
                                         "text'after' -document",
                                         "4:1:unsupported"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".if n text\n.ie t a\n.el b\n.if n "
                                         "\\{\\\n.Ar a\nb\n.\\}\nafter\n",
                                         0u,
                                         "+document +element:if text'n' "
                                         "text'text' -element +element:ie "
                                         "text't' text'a' -element "
                                         "+element:el text'b' -element "
                                         "+element:if text'n' text'.Ar' "
                                         "text'a' -element text'after' "
                                         "-document",
                                         "1:1:unsupported 2:1:unsupported "
                                         "3:1:unsupported 4:1:unsupported"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".TS\ntab;\n.TE\n.EQ\nx\n.EN\n.so "
                                         "other.1\n",
                                         0u,
                                         "+document +element:TS -element "
                                         "+element:EQ -element +element:so "
                                         "text'other.1' -element -document",
                                         "1:1:unsupported 4:1:unsupported "
                                         "7:1:unsupported"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".cc ,\n,Ar x\n'Ar y\n",
                                         0u,
                                         "+document +element:cc text',' "
                                         "-element text',Ar x' +element:Ar "
                                         "text'y' -element -document",
                                         "1:1:unsupported"));

    return true;
}

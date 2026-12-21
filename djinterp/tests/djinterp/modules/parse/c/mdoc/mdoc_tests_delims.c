/*******************************************************************************
* djinterp [parse.mdoc]                                      mdoc_tests_delims.c
*
* The mdoc suite's delimiters block: the words mdoc(7)'s Delimiters names,
* quoted or not, and those it does not; its own examples; the macros and
* the escape that take spaces away; and the words and lines that end a
* sentence, as roff(7)'s Sentence Spacing has it.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_delims.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/*
d_tests_mdoc_delims_kinds
  The words that are delimiters, and those that are not.
  Tests the following:
  - each opening, closing and middle delimiter, flagged by its kind:
    opening ones before the macro, with no space after them; closing ones
    after it, with no space before them; the middle one between, spaced
  - a delimiter quoted is one still, as the reference reader reads it
  - \. a period, \*(Ba the middle one; \& before one makes it a word, and a
    word of more than one character is never one
*/
bool
d_tests_mdoc_delims_kinds(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar ( [ a ] ) . , : ; ? ! |\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE |
                                         D_PARSE_MDOC_FLAG_DELIM_OPEN |
                                         D_PARSE_MDOC_FLAG_DELIM_CLOSE |
                                         D_PARSE_MDOC_FLAG_DELIM_MIDDLE,
                                         "+document text'('{(} text'['{N(} "
                                         "+element:Ar{N} text'a' -element "
                                         "text']'{N)} text')'{N)} text'.'{N)} "
                                         "text','{N)} text':'{N)} text';'{N)} "
                                         "text'?'{N)} text'!'{N)} text'|'{|} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar a \"(\" b \"|\" c \")\" d\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE |
                                         D_PARSE_MDOC_FLAG_DELIM_OPEN |
                                         D_PARSE_MDOC_FLAG_DELIM_CLOSE |
                                         D_PARSE_MDOC_FLAG_DELIM_MIDDLE |
                                         D_PARSE_MDOC_FLAG_QUOTED,
                                         "+document +element:Ar text'a' "
                                         "-element text'('{(Q} +element:Ar{N} "
                                         "text'b' -element text'|'{|Q} "
                                         "+element:Ar text'c' -element "
                                         "text')'{N)Q} +element:Ar text'd' "
                                         "-element -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar \\&. a.b \\. \\*(Ba\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE |
                                         D_PARSE_MDOC_FLAG_DELIM_OPEN |
                                         D_PARSE_MDOC_FLAG_DELIM_CLOSE |
                                         D_PARSE_MDOC_FLAG_DELIM_MIDDLE,
                                         "+document +element:Ar text'.' "
                                         "text'a.b' -element text'.'{N)} "
                                         "text'|'{|} -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_delims_examples
  mdoc(7)'s own examples of delimiters.
  Tests the following:
  - ".Aq ( [ word ] ) .": the opening ones before the enclosure, the closing
    ones after it, a sentence ended
  - ".Fl a ( b | c \*(Ba d ) e": the scope interrupted at each delimiter and
    resumed after it
*/
bool
d_tests_mdoc_delims_examples(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Aq ( [ word ] ) .\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE |
                                         D_PARSE_MDOC_FLAG_DELIM_OPEN |
                                         D_PARSE_MDOC_FLAG_DELIM_CLOSE |
                                         D_PARSE_MDOC_FLAG_DELIM_MIDDLE |
                                         D_PARSE_MDOC_FLAG_EOS,
                                         "+document +block:Aq text'('{(} "
                                         "text'['{N(} +body:Aq text'word'{N} "
                                         "-body -block text']'{N)} "
                                         "text')'{N)} text'.'{N)E} -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Fl a ( b | c \\*(Ba d ) e\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE |
                                         D_PARSE_MDOC_FLAG_DELIM_OPEN |
                                         D_PARSE_MDOC_FLAG_DELIM_CLOSE |
                                         D_PARSE_MDOC_FLAG_DELIM_MIDDLE,
                                         "+document +element:Fl text'a' "
                                         "-element text'('{(} +element:Fl{N} "
                                         "text'b' -element text'|'{|} "
                                         "+element:Fl text'c' -element "
                                         "text'|'{|} +element:Fl text'd' "
                                         "-element text')'{N)} +element:Fl "
                                         "text'e' -element -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_delims_spacing
  The macros and the escape that take spaces away.
  Tests the following:
  - .Ns before the next node, .Ap on both sides, .Pf after its prefix
  - .Sm off: no space before any node of a macro line, to .Sm on; text
    lines keep theirs
  - \c joining the next node to the text it ends, on the next line too
*/
bool
d_tests_mdoc_delims_spacing(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar a Ns b Ap s\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Ar text'a' "
                                         "-element +element:Ns -element "
                                         "text'b'{N} +element:Ap{N} -element "
                                         "text's'{N} -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Pf ( Ar x\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Pf text'(' "
                                         "-element +element:Ar{N} text'x' "
                                         "-element -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Sm off\n.Fl a Ar b\ntext line\n.Sm "
                                         "on\n.Fl c Ar d\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Sm text'off' "
                                         "-element +element:Fl{N} text'a'{N} "
                                         "-element +element:Ar{N} text'b'{N} "
                                         "-element text'text line' "
                                         "+element:Sm{N} text'on'{N} -element "
                                         "+element:Fl text'c' -element "
                                         "+element:Ar text'd' -element "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("a\\c\nb\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document text'a' text'b'{N} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar a\\c\nb\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +element:Ar text'a' "
                                         "-element text'b'{N} -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_delims_sentences
  The words and lines that end a sentence.
  Tests the following:
  - a text line ending in . ? or !, past closing ) ] ' and ", flagged; one
    ending in \& after them, or in anything else, not
  - a macro line's closing punctuation at its end, not in its middle
*/
bool
d_tests_mdoc_delims_sentences(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as("One. Two? Three! "
                                         "Four.)\nfive.\nsix\\&.\nseven.\"\nen"
                                         "d.\\&\nFig. 1\n",
                                         D_PARSE_MDOC_FLAG_EOS,
                                         "+document text'One. Two? Three! "
                                         "Four.)'{E} text'five.'{E} "
                                         "text'six.'{E} text'seven.\"'{E} "
                                         "text'end.' text'Fig. 1' -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar a . Ar b\n",
                                         D_PARSE_MDOC_FLAG_EOS,
                                         "+document +element:Ar text'a' "
                                         "-element text'.' +element:Ar "
                                         "text'b' -element -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar x ) .\n",
                                         D_PARSE_MDOC_FLAG_EOS,
                                         "+document +element:Ar text'x' "
                                         "-element text')' text'.'{E} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ar x ?\n",
                                         D_PARSE_MDOC_FLAG_EOS,
                                         "+document +element:Ar text'x' "
                                         "-element text'?'{E} -document",
                                         ""));

    return true;
}

/*******************************************************************************
* djinterp [parse.mdoc]                                      mdoc_tests_blocks.c
*
* The mdoc suite's blocks block: each class of block MACRO SYNTAX has, to
* what closes it, as events; each list type's items, and column lists'
* cells; .Nm and .Vt where they begin a SYNOPSIS line; and blocks broken,
* left open, closed by nothing or standing where they cannot, each reported
* at its place, with a note at the macro that opened the block.
*
*
* path:      /tests/djinterp/modules/parse/c/mdoc/mdoc_tests_blocks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.15
*******************************************************************************/
#include "./mdoc_tests.h"  // corresponding header


/*
d_tests_mdoc_blocks_full_explicit
  Displays, lists, font and keep blocks, to their closing macros.
  Tests the following:
  - a block of its flags, then its body, closed by its closing macro
  - a literal display's text flagged literal, its spaces as written
  - .Bf's font as a flag, or as a word in its head
  - .Bk around a line of its own
  - a display of no type: -ragged taken, and said
*/
bool
d_tests_mdoc_blocks_full_explicit(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bd -literal -offset indent\nline  "
                                         "one\n.Ed\n",
                                         D_PARSE_MDOC_FLAG_LITERAL,
                                         "+document +block:Bd "
                                         "+argument:Bd-literal -argument "
                                         "+argument:Bd-offset text'indent' "
                                         "-argument +body:Bd text'line  "
                                         "one'{X} -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bd -ragged -compact\nx\n.Ed\n",
                                         0u,
                                         "+document +block:Bd "
                                         "+argument:Bd-ragged -argument "
                                         "+argument:Bd-compact -argument "
                                         "+body:Bd text'x' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bf -emphasis\nx\n.Ef\n",
                                         0u,
                                         "+document +block:Bf "
                                         "+argument:Bf-emphasis -argument "
                                         "+body:Bf text'x' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bf Em\nx\n.Ef\n",
                                         0u,
                                         "+document +block:Bf +head:Bf "
                                         "text'Em' -head +body:Bf text'x' "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bk -words\n.Op Fl a\n.Ek\n",
                                         0u,
                                         "+document +block:Bk "
                                         "+argument:Bk-words -argument "
                                         "+body:Bk +block:Op +body:Op "
                                         "+element:Fl text'a' -element -body "
                                         "-block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bd\nx\n.Ed\n",
                                         0u,
                                         "+document +block:Bd +body:Bd "
                                         "text'x' -body -block -document",
                                         "1:1:defaulted"));

    return true;
}

/*
d_tests_mdoc_blocks_full_implicit
  Sections, subsections, the description and items, to what ends them.
  Tests the following:
  - .Sh and .Ss as a head of their words and a body to the next .Sh, or
    .Ss, closing every block in them
  - .Nd's body to the next .Sh
  - .It's head of its words, its body to the next .It or the list's .El
*/
bool
d_tests_mdoc_blocks_full_implicit(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Sh A\n.Ss B\nx\n.Ss C\n.Sh D\n",
                                         0u,
                                         "+document +block:Sh +head:Sh "
                                         "text'A' -head +body:Sh +block:Ss "
                                         "+head:Ss text'B' -head +body:Ss "
                                         "text'x' -body -block +block:Ss "
                                         "+head:Ss text'C' -head +body:Ss "
                                         "-body -block -body -block +block:Sh "
                                         "+head:Sh text'D' -head +body:Sh "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Sh NAME\n.Nm a\n.Nd b c\n.Sh D\n",
                                         0u,
                                         "+document +block:Sh +head:Sh "
                                         "text'NAME' -head +body:Sh "
                                         "+element:Nm text'a' -element "
                                         "+block:Nd +body:Nd text'b' text'c' "
                                         "-body -block -body -block +block:Sh "
                                         "+head:Sh text'D' -head +body:Sh "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -tag -width x\n.It a b\nc\n.It "
                                         "d\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-tag -argument "
                                         "+argument:Bl-width text'x' "
                                         "-argument +body:Bl +block:It "
                                         "+head:It text'a' text'b' -head "
                                         "+body:It text'c' -body -block "
                                         "+block:It +head:It text'd' -head "
                                         "+body:It -body -block -body -block "
                                         "-document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_blocks_partial_explicit
  Enclosures to their closing macros, on one line or many.
  Tests the following:
  - each closed on its line, the rest of the line read on after it
  - each closed on a later line
  - .Eo's opening word as a head, .Ec's closing word as a tail
  - .Fo's name as a head, its arguments in its body
  - .Rs around its %-macros
  - .Xo carrying an item head across lines to its .Xc
*/
bool
d_tests_mdoc_blocks_partial_explicit(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ao a Ac b\n",
                                         0u,
                                         "+document +block:Ao +body:Ao "
                                         "text'a' -body -block text'b' "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bo a\n.Bc\n",
                                         0u,
                                         "+document +block:Bo +body:Bo "
                                         "text'a' -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Oo a Oc\n",
                                         0u,
                                         "+document +block:Oo +body:Oo "
                                         "text'a' -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ao\nx\n.Ac\n",
                                         0u,
                                         "+document +block:Ao +body:Ao "
                                         "text'x' -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Eo [ a Ec ]\n",
                                         0u,
                                         "+document +block:Eo +head:Eo "
                                         "text'[' -head +body:Eo text'a' "
                                         "-body +tail:Ec text']' -tail -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Fo f\n.Fa int\n.Fc\n",
                                         0u,
                                         "+document +block:Fo +head:Fo "
                                         "text'f' -head +body:Fo +element:Fa "
                                         "text'int' -element -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Rs\n.%A N\n.%T T\n.Re\n",
                                         0u,
                                         "+document +block:Rs +body:Rs "
                                         "+element:%A text'N' -element "
                                         "+element:%T text'T' -element -body "
                                         "-block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -tag\n.It Xo\n.Fl a\n.Ar "
                                         "b\n.Xc\nx\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-tag -argument +body:Bl "
                                         "+block:It +head:It +block:Xo "
                                         "+body:Xo +element:Fl text'a' "
                                         "-element +element:Ar text'b' "
                                         "-element -body -block -head "
                                         "+body:It text'x' -body -block -body "
                                         "-block -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_blocks_partial_implicit
  Enclosures to the end of the line or the punctuation that ends it.
  Tests the following:
  - a body to the end of its line, the closing delimiters that end it after
    the block, and the innermost block where they nest
  - .D1 and .Dl over one line, .D1 calling the macros on it
  - mdoc(7)'s rule as the reference reader's tests of .Op give it: opening
    delimiters before the scope, closing ones that end the line after it,
    the middle one in it
*/
bool
d_tests_mdoc_blocks_partial_implicit(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Aq a b .\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Aq +body:Aq "
                                         "text'a' text'b' -body -block "
                                         "text'.'{N} -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op Fl a Op Ar b ) ,\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "+element:Fl text'a' -element "
                                         "+block:Op +body:Op +element:Ar "
                                         "text'b' -element -body -block "
                                         "text')'{N} text','{N} -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".D1 Fl a\n",
                                         0u,
                                         "+document +block:D1 +body:D1 "
                                         "+element:Fl text'a' -element -body "
                                         "-block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Dl % ls -l\n",
                                         0u,
                                         "+document +block:Dl +body:Dl "
                                         "text'%' text'ls' text'-l' -body "
                                         "-block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Dq a Dq b\n",
                                         0u,
                                         "+document +block:Dq +body:Dq "
                                         "text'a' +block:Dq +body:Dq text'b' "
                                         "-body -block -body -block -document",
                                         ""));

    // opening, middle and closing delimiters first, between, and last
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op ( z\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op text'(' "
                                         "+body:Op text'z'{N} -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op | z\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'|' text'z' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op . z\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'.'{N} text'z' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op a ( z\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'a' text'(' text'z'{N} -body "
                                         "-block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op a | z\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'a' text'|' text'z' -body "
                                         "-block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op a . z\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'a' text'.'{N} text'z' -body "
                                         "-block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op a (\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'a' text'(' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op a |\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'a' text'|' -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op a .\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'a' -body -block text'.'{N} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op ( (\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op text'(' "
                                         "text'('{N} +body:Op -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op . .\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op -body "
                                         "-block text'.'{N} text'.'{N} "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op a.\n",
                                         D_PARSE_MDOC_FLAG_NOSPACE,
                                         "+document +block:Op +body:Op "
                                         "text'a.' -body -block -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_blocks_lists
  Each list type's items, heads and bodies.
  Tests the following:
  - the types whose items have heads: their words as a head
  - the types whose items do not: no head where .It has no words, and words
    given read into a head, macros called, and said
*/
bool
d_tests_mdoc_blocks_lists(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -tag -width Ds\n.It h\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-tag -argument "
                                         "+argument:Bl-width text'Ds' "
                                         "-argument +body:Bl +block:It "
                                         "+head:It text'h' -head +body:It "
                                         "text'b' -body -block -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -hang\n.It h\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-hang -argument "
                                         "+body:Bl +block:It +head:It text'h' "
                                         "-head +body:It text'b' -body -block "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -ohang\n.It h\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-ohang -argument "
                                         "+body:Bl +block:It +head:It text'h' "
                                         "-head +body:It text'b' -body -block "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -inset\n.It h\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-inset -argument "
                                         "+body:Bl +block:It +head:It text'h' "
                                         "-head +body:It text'b' -body -block "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -diag\n.It h\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-diag -argument "
                                         "+body:Bl +block:It +head:It text'h' "
                                         "-head +body:It text'b' -body -block "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -bullet\n.It\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-bullet -argument "
                                         "+body:Bl +block:It +body:It text'b' "
                                         "-body -block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -dash\n.It\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-dash -argument "
                                         "+body:Bl +block:It +body:It text'b' "
                                         "-body -block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -hyphen\n.It\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-hyphen -argument "
                                         "+body:Bl +block:It +body:It text'b' "
                                         "-body -block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -enum\n.It\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-enum -argument "
                                         "+body:Bl +block:It +body:It text'b' "
                                         "-body -block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -item\n.It\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-item -argument "
                                         "+body:Bl +block:It +body:It text'b' "
                                         "-body -block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -bullet\n.It h\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-bullet -argument "
                                         "+body:Bl +block:It +head:It text'h' "
                                         "-head +body:It text'b' -body -block "
                                         "-body -block -document",
                                         "2:5:ignored"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -bullet\n.It Sy h\nb\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-bullet -argument "
                                         "+body:Bl +block:It +head:It "
                                         "+element:Sy text'h' -element -head "
                                         "+body:It text'b' -body -block -body "
                                         "-block -document",
                                         "2:5:ignored"));

    return true;
}

/*
d_tests_mdoc_blocks_columns
  Column lists' cells.
  Tests the following:
  - an item's cells, begun by .Ta and by tabs, the tabs' flagged
  - .Ta beginning its own line
  - a text line in a column list: an item implied, flagged so, its cells
    begun by tabs
  - a macro called in a cell
  - .Ta outside a column list's item, dropped and said
*/
bool
d_tests_mdoc_blocks_columns(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -column a b\n.It x Ta y\n.It "
                                         "p\tq\n.El\n",
                                         D_PARSE_MDOC_FLAG_LINE |
                                         D_PARSE_MDOC_FLAG_TAB,
                                         "+document +block:Bl{L} "
                                         "+argument:Bl-column text'a' text'b' "
                                         "-argument +body:Bl +block:It{L} "
                                         "+body:It +cell:It text'x' -cell "
                                         "+cell:Ta text'y' -cell -body -block "
                                         "+block:It{L} +body:It +cell:It "
                                         "text'p' -cell +cell:Ta{T} text'q' "
                                         "-cell -body -block -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -column a\n.It x\n.Ta y\n.El\n",
                                         D_PARSE_MDOC_FLAG_LINE |
                                         D_PARSE_MDOC_FLAG_TAB,
                                         "+document +block:Bl{L} "
                                         "+argument:Bl-column text'a' "
                                         "-argument +body:Bl +block:It{L} "
                                         "+body:It +cell:It text'x' -cell "
                                         "+cell:Ta{L} text'y' -cell -body "
                                         "-block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -column a b\nx\ty\n.El\n",
                                         D_PARSE_MDOC_FLAG_LINE |
                                         D_PARSE_MDOC_FLAG_IMPLIED |
                                         D_PARSE_MDOC_FLAG_TAB,
                                         "+document +block:Bl{L} "
                                         "+argument:Bl-column text'a' text'b' "
                                         "-argument +body:Bl +block:It{LI} "
                                         "+body:It +cell:It text'x' -cell "
                                         "+cell:Ta{T} text'y' -cell -body "
                                         "-block -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -column xxx yyy\n.It a Ta Ar "
                                         "b\n.El\n",
                                         0u,
                                         "+document +block:Bl "
                                         "+argument:Bl-column text'xxx' "
                                         "text'yyy' -argument +body:Bl "
                                         "+block:It +body:It +cell:It text'a' "
                                         "-cell +cell:Ta +element:Ar text'b' "
                                         "-element -cell -body -block -body "
                                         "-block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ta x\n",
                                         0u,
                                         "+document -document",
                                         "1:1:misplaced"));

    return true;
}

/*
d_tests_mdoc_blocks_synopsis
  .Nm and .Vt as blocks where they begin a SYNOPSIS line.
  Tests the following:
  - .Nm beginning a SYNOPSIS line: a block whose head is its words, and
    whose body holds the lines to the next .Nm, .Sh or .Ss
  - .Nm elsewhere, and in a SYNOPSIS line not first, an element
  - .Vt beginning a SYNOPSIS line: a block to the end of its line
*/
bool
d_tests_mdoc_blocks_synopsis(void)
{
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Sh SYNOPSIS\n.Nm cmd\n.Op Fl "
                                         "a\n.Ar file\n.Nm cmd2\n.Fl b\n.Sh "
                                         "DESCRIPTION\n.Nm cmd\n",
                                         0u,
                                         "+document +block:Sh +head:Sh "
                                         "text'SYNOPSIS' -head +body:Sh "
                                         "+block:Nm +head:Nm text'cmd' -head "
                                         "+body:Nm +block:Op +body:Op "
                                         "+element:Fl text'a' -element -body "
                                         "-block +element:Ar text'file' "
                                         "-element -body -block +block:Nm "
                                         "+head:Nm text'cmd2' -head +body:Nm "
                                         "+element:Fl text'b' -element -body "
                                         "-block -body -block +block:Sh "
                                         "+head:Sh text'DESCRIPTION' -head "
                                         "+body:Sh +element:Nm text'cmd' "
                                         "-element -body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Sh SYNOPSIS\n.Nm\n.Ar x\n.Ss "
                                         "Sub\nt\n",
                                         0u,
                                         "+document +block:Sh +head:Sh "
                                         "text'SYNOPSIS' -head +body:Sh "
                                         "+block:Nm +head:Nm -head +body:Nm "
                                         "+element:Ar text'x' -element -body "
                                         "-block +block:Ss +head:Ss text'Sub' "
                                         "-head +body:Ss text't' -body -block "
                                         "-body -block -document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Sh SYNOPSIS\n.Vt int x ;\n.Vt "
                                         "long\n",
                                         0u,
                                         "+document +block:Sh +head:Sh "
                                         "text'SYNOPSIS' -head +body:Sh "
                                         "+block:Vt +body:Vt text'int' "
                                         "text'x' -body -block text';' "
                                         "+block:Vt +body:Vt text'long' -body "
                                         "-block -body -block -document",
                                         ""));

    return true;
}

/*
d_tests_mdoc_blocks_broken
  Blocks badly nested, each reported at its place.
  Tests the following:
  - a block that ends while a block inside it is open: both scopes kept,
    as mandoc keeps them; the inner block flagged broken, said once where
    the end stands, with a note at its macro; an END node there; the outer
    block closing when the inner one does
  - a list's .El inside an item's display; two blocks broken at once,
    said once, naming the outermost; a partial-implicit block a closing
    macro breaks, closing at its line's end; an explicit block a line's
    end breaks, holding the rest of its line; .Ec's word in its END
  - a closing macro whose block has already ended: it closes nothing
  - an item's head an explicit block holds open: not broken, the head
    ending with the block
  - a block a section closes: flagged unclosed, reported at the .Sh, with a
    note at the block's macro; a partial-explicit one too
  - a closing macro with nothing open, and .It outside a list, dropped and
    said
  - a block the page's end closes: reported past the last line's last
    character, flagged incomplete, its note a continuation over the line of
    its macro; where it is a broken block, only it is reported, not the
    block that waits for it
*/
bool
d_tests_mdoc_blocks_broken(void)
{
    static const char               open_end[] = ".Bd -ragged\nx\n";
    static struct dj_tests_mdoc_run run;

    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ao a Bo b Ac c Bc d\n",
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Ao +body:Ao "
                                         "text'a' +block:Bo{B} +body:Bo "
                                         "text'b' +end:Ac -end text'c' -body "
                                         "-block -body -block text'd' "
                                         "-document",
                                         "1:12:broken 1:7:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -tag\n.It a\n.Bd "
                                         "-literal\nx\n.El\ny\n.Ed\nz\n",
                                         D_PARSE_MDOC_FLAG_UNCLOSED |
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Bl "
                                         "+argument:Bl-tag -argument +body:Bl "
                                         "+block:It +head:It text'a' -head "
                                         "+body:It +block:Bd{B} "
                                         "+argument:Bd-literal -argument "
                                         "+body:Bd text'x' +end:El -end "
                                         "text'y' -body -block -body -block "
                                         "-body -block text'z' -document",
                                         "5:1:broken 3:1:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Do 1\n.Op 12 Op 123 Dc 23\n",
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Do +body:Do "
                                         "text'1' +block:Op{B} +body:Op "
                                         "text'12' +block:Op{B} +body:Op "
                                         "text'123' +end:Dc -end text'23' "
                                         "-body -block -body -block -body "
                                         "-block -document",
                                         "2:15:broken 2:1:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bo bo\n.Aq aq Bc bc\nx\n",
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Bo +body:Bo "
                                         "text'bo' +block:Aq{B} +body:Aq "
                                         "text'aq' +end:Bc -end text'bc' "
                                         "-body -block -body -block text'x' "
                                         "-document",
                                         "2:8:broken 2:1:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op Ao a\nb\n.Ac c\n",
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Op +body:Op "
                                         "+block:Ao{B} +body:Ao text'a' "
                                         "+end:Op -end text'b' -body -block "
                                         "-body -block text'c' -document",
                                         "1:1:broken 1:5:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Op Ao a ) .\nb\n.Ac\n",
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Op +body:Op "
                                         "+block:Ao{B} +body:Ao text'a' "
                                         "text')' text'.' +end:Op -end "
                                         "text'b' -body -block -body -block "
                                         "-document",
                                         "1:1:broken 1:5:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Eo [ a Bo b Ec ] c Bc\n",
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Eo +head:Eo "
                                         "text'[' -head +body:Eo text'a' "
                                         "+block:Bo{B} +body:Bo text'b' "
                                         "+end:Ec text']' -end text'c' -body "
                                         "-block -body -block -document",
                                         "1:14:broken 1:9:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ao a Bo b Ac c Ac\n.Bc\n",
                                         D_PARSE_MDOC_FLAG_UNCLOSED |
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Ao +body:Ao "
                                         "text'a' +block:Bo{B} +body:Bo "
                                         "text'b' +end:Ac -end text'c' -body "
                                         "-block -body -block -document",
                                         "1:12:broken 1:7:opened 1:17:stray"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ao a Bo b Ac c\n.Sh B\nd\n",
                                         D_PARSE_MDOC_FLAG_UNCLOSED |
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Ao +body:Ao "
                                         "text'a' +block:Bo{UB} +body:Bo "
                                         "text'b' +end:Ac -end text'c' -body "
                                         "-block -body -block +block:Sh "
                                         "+head:Sh text'B' -head +body:Sh "
                                         "text'd' -body -block -document",
                                         "1:12:broken 1:7:opened "
                                         "2:1:unclosed 1:7:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bl -tag\n.It Ao a\nb\n.Ac "
                                         "c\nd\n.El\n",
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Bl "
                                         "+argument:Bl-tag -argument +body:Bl "
                                         "+block:It +head:It +block:Ao "
                                         "+body:Ao text'a' text'b' -body "
                                         "-block text'c' -head +body:It "
                                         "text'd' -body -block -body -block "
                                         "-document",
                                         ""));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ao a Bo b Ac c\n",
                                         D_PARSE_MDOC_FLAG_UNCLOSED |
                                         D_PARSE_MDOC_FLAG_BROKEN,
                                         "+document +block:Ao +body:Ao "
                                         "text'a' +block:Bo{UB} +body:Bo "
                                         "text'b' +end:Ac -end text'c' -body "
                                         "-block -body -block -document",
                                         "1:12:broken 1:7:opened "
                                         "1:16:unclosed 1:7:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Bd -ragged\nx\n.Sh B\n",
                                         D_PARSE_MDOC_FLAG_UNCLOSED,
                                         "+document +block:Bd{U} "
                                         "+argument:Bd-ragged -argument "
                                         "+body:Bd text'x' -body -block "
                                         "+block:Sh +head:Sh text'B' -head "
                                         "+body:Sh -body -block -document",
                                         "3:1:unclosed 1:1:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ao a\n.Sh B\nx Ac\n",
                                         D_PARSE_MDOC_FLAG_UNCLOSED,
                                         "+document +block:Ao{U} +body:Ao "
                                         "text'a' -body -block +block:Sh "
                                         "+head:Sh text'B' -head +body:Sh "
                                         "text'x Ac' -body -block -document",
                                         "2:1:unclosed 1:1:opened"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".Ed\n",
                                         0u,
                                         "+document -document",
                                         "1:1:stray"));
    D_TEST_REQUIRE(d_tests_mdoc_reads_as(".It x\n",
                                         0u,
                                         "+document -document",
                                         "1:1:misplaced"));

    // the page's end
    D_TEST_REQUIRE(d_tests_mdoc_read(&run,
                                     open_end,
                                     strlen(open_end),
                                     D_PARSE_MDOC_OPT_NONE));
    D_TEST_REQUIRE(run.sink.count == 2u);
    D_TEST_REQUIRE( (run.items[0].code ==
                     (uint16_t)D_PARSE_MDOC_DIAG_UNCLOSED)                &&
                    ((run.items[0].flags &
                      D_PARSE_DIAG_FLAG_INCOMPLETE) != 0u)                &&
                    (run.items[0].span.line == 2u)                        &&
                    (run.items[0].span.column == 2u) );
    D_TEST_REQUIRE( (run.items[1].code ==
                     (uint16_t)D_PARSE_MDOC_DIAG_OPENED)                  &&
                    (run.items[1].severity ==
                     (uint8_t)D_PARSE_SEVERITY_NOTE)                      &&
                    ((run.items[1].flags &
                      D_PARSE_DIAG_FLAG_CONTINUATION) != 0u)              &&
                    (run.items[1].span.line == 1u)                        &&
                    (run.items[1].span.column == 1u)                      &&
                    (run.items[1].span.length == 11u) );
    D_TEST_REQUIRE(run.reader.warnings == 1u);
    d_tests_mdoc_close(&run);

    return true;
}

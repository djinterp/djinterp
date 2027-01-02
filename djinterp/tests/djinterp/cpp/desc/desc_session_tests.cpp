/*******************************************************************************
* djinterp [desc]                                         desc_session_tests.cpp
*
*   Tests of desc's C++ face itself: sessions and reports, ties, the reader
* a session reads with, terms, lexicons, styles and English, each
* against what the C core gives.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/desc/desc_session_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./desc_session_tests.hpp"  // corresponding header
// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/desc/desc_session.hpp"  // DSession
#include "../../../../inc/djinterp/cpp/desc/desc_en.hpp"       // english
#include "../../../../inc/djinterp/cpp/desc/desc_fr.hpp"       // french
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // int64_t


using namespace djinterp::desc;

namespace
{

// words for a stack, as a module's lexicon gives them
const char* const STACK_WORDS =
    "@domain container.stack\n"
    "noun stack\nnoun number\nnoun top\n"
    "verb push\nverb pop\nadj empty\n";

/**
 * @brief Checks a C++ string against the text it should be.
 *
 * @param[in,out] _suite     the suite.
 * @param[in]     _name      the check's name.
 * @param[in]     _actual    the string.
 * @param[in]     _expected  the text.
 */
void
check_text(
    struct dj_test_suite* _suite,
    const char*           _name,
    const std::string&    _actual,
    const char*           _expected
)
{
    D_TEST_CHECK_TEXT(_suite,
                      _name,
                      d_test_text_cstr(_actual.c_str()),
                      d_test_text_cstr(_expected));

    return;
}

}  // namespace


//==============================================================================
// 1.  SESSIONS AND REPORTS
//==============================================================================

/*
d_tests_desc_face_sessions
  Sessions and readings through the face.
  Tests the following:
  - a session opens for a pack, and reads with a module's words
  - a reading is looked into as the C core would
  - an empty term is safe to ask
  - nothing read: where it stopped, and a suggestion
  - a reading quotes its own copy of the sentence, though the caller's is gone
*/
static void
d_tests_desc_face_sessions(
    struct dj_test_suite* _suite
)
{
    DSession    session(english());
    DLexicon    words(english(),
                      "stack");
    std::string why;

    (void)d_test_suite_test(_suite,
                            "a session opens for a pack, and reads "
                            "with a module's words");

    D_TEST_CHECK(_suite,
                 ( (session.is_open()) &&
                   (words.is_open()) ));
    D_TEST_CHECK(_suite,
                 ( (session.language() != D_NULLPTR) &&
                   (std::string(session.language()->tag) == "en") ));
    D_TEST_CHECK(_suite,
                 words.load(STACK_WORDS,
                            &why) == 0);
    D_TEST_CHECK(_suite,
                 session.use(words) == 0);

    DReport report = session.read("push 3, 8 and 13");
    D_TEST_CHECK(_suite,
                 ( (report.ok()) &&
                   (report.count() >= 1u) ));
    check_text(_suite,
               "push 3, 8 and 13",
               report.reading().write(),
               "(command (clause push (obj (and 3 8 13))))");
    D_TEST_CHECK(_suite,
                 report.construction() == "cmd");

    (void)d_test_suite_test(_suite,
                            "a reading is looked into as the C core "
                            "would");
    {
        DTerm   meaning = report.reading();
        DTerm   clause  = meaning.item(1);
        DTerm   items   = clause.part("obj").item(1);
        int64_t first   = 0;

        D_TEST_CHECK(_suite,
                     ( (meaning.is("command")) &&
                       (clause.is("clause")) ));
        D_TEST_CHECK(_suite,
                     ( (clause.item(1).named("push")) &&
                       (clause.item(1).name() == "push") ));
        D_TEST_CHECK(_suite,
                     ( (items.is("and")) &&
                       (items.count() == 4u) ));
        D_TEST_CHECK(_suite,
                     ( (items.item(1).integer(first)) &&
                       (first == 3) ));
        D_TEST_CHECK(_suite,
                     ( (items.head() == "and") &&
                       (clause.part("subj").valid() == false) ));
        D_TEST_CHECK(_suite,
                     items.item(3).source() == "13");
    }

    (void)d_test_suite_test(_suite,
                            "an empty term is safe to ask");
    {
        DTerm   none;
        int64_t value = 7;

        D_TEST_CHECK(_suite,
                     ( (!none.valid())                   &&
                       (none.kind() == DTermKind::none)  &&
                       (none.count() == 0u)              &&
                       (!none.is("x"))                   &&
                       (!none.item(0).valid())           &&
                       (!none.part("x").valid()) ));
        D_TEST_CHECK(_suite,
                     ( (none.name().empty())   &&
                       (none.head().empty())   &&
                       (!none.integer(value))  &&
                       (value == 7)            &&
                       (!none.named("x"))      &&
                       (none.source().empty()) ));
    }

    (void)d_test_suite_test(_suite,
                            "nothing read: where it stopped, and a "
                            "suggestion");

    report = session.read(std::string("psh 5"));
    D_TEST_CHECK(_suite,
                 ( (report.status() == DStatus::no_reading)  &&
                   (report.count() == 0u)                    &&
                   (!report.reading().valid()) ));
    check_text(_suite,
               "psh 5: why",
               report.message(),
               "I don't know the word 'psh'.");
    check_text(_suite,
               "psh 5: suggested",
               report.suggestion(),
               "push 5");
    D_TEST_CHECK(_suite,
                 std::string(DStatus::name(report.status())) ==
                 "no_reading");

    (void)d_test_suite_test(_suite,
                            "a reading quotes its own copy of the "
                            "sentence, though the caller's is gone");

    report = session.read(std::string("pop 2 nubmers"));
    {
        DTerm noun = report.reading().item(1).part("obj").item(1).item(1);

        D_TEST_CHECK(_suite,
                     ( (noun.is_new()) &&
                       (noun.name() == "nubmer") ));
        check_text(_suite,
                   "the new word, as written",
                   noun.source(),
                   "nubmers");
    }

    return;
}

/*
d_tests_desc_face_ties
  Ties through the face.
  Tests the following:
  - a session's ties, read and set, and what a report says of a tie
*/
static void
d_tests_desc_face_ties(
    struct dj_test_suite* _suite
)
{
    static const char* const top = "the top of the stack that is empty is 5";
    DSession       session(english());
    DLexicon       words(english(),
                         "stack");
    std::string    why;

    (void)d_test_suite_test(_suite,
                            "a session's ties, read and set, and "
                            "what a report says of a tie");

    D_TEST_CHECK(_suite,
                 ( (words.load(STACK_WORDS,
                               &why) == 0) &&
                   (session.use(words) == 0) ));
    D_TEST_CHECK(_suite,
                 ( (session.ties().accept == D_CFG_DESC_TIES) &&
                   (session.ties().count != 0u) ));
    D_TEST_CHECK(_suite,
                 session.set_ties(D_DESC_TIES_RESOLVE,
                                  1u,
                                  "near") ==
                 0);

    DReport report = session.read(top);
    D_TEST_CHECK(_suite,
                 ( (report.ok())                         &&
                   (report.tied() == 2u)                 &&
                   (report.parted() == D_DESC_TIE_NEAR)  &&
                   (report.rank(0) == 0u)                &&
                   (report.rank(1) == 1u) ));
    D_TEST_CHECK(_suite,
                 ( (report.part_count() > 2u)     &&
                   (report.parts() != D_NULLPTR)  &&
                   (report.parts()[0].parent == 0u) ));
    D_TEST_CHECK(_suite,
                 ( (report.part_count(99u) == 0u)    &&
                   (report.parts(99u) == D_NULLPTR)  &&
                   (report.rank(99u) == 0u) ));
    D_TEST_CHECK(_suite,
                 session.set_ties(D_DESC_TIES_RESOLVE,
                                  1u,
                                  "nigh") ==
                 D_DESC_BAD_ARGUMENT);

    ::dj_desc_ties ties = session.ties();

    ties.accept = D_DESC_TIES_REFUSE;
    D_TEST_CHECK(_suite,
                 session.set_ties(ties) == 0);

    report = session.read(top);
    D_TEST_CHECK(_suite,
                 ( (report.ok())            &&
                   (report.tied() == 2u)    &&
                   (report.parted() == 0u)  &&
                   (report.rank(1) == 0u) ));

    return;
}

/*
d_tests_desc_face_reader
  The reader, and filler words, through the face.
  Tests the following:
  - the reader a session reads with, and the filler words a reading left out
*/
static void
d_tests_desc_face_reader(
    struct dj_test_suite* _suite
)
{
    DSession    session(english());
    DLexicon    words(english(),
                      "stack");
    std::string why;

    (void)d_test_suite_test(_suite,
                            "the reader a session reads with, and "
                            "the filler words a reading left out");

    D_TEST_CHECK(_suite,
                 ( (words.load(STACK_WORDS,
                               &why) == 0) &&
                   (session.use(words) == 0) ));

    DReport report = session.read("please push 5");
    D_TEST_CHECK(_suite,
                 ( (report.ok()) &&
                   (report.penalty(0) == 0u) ));
    check_text(_suite,
               "please push 5: ignored",
               report.ignored(),
               "'please'");
    D_TEST_CHECK(_suite,
                 ( (session.reader() == D_DESC_READER_GLR) &&
                   (report.left_out(0) == 1u) ));
    D_TEST_CHECK(_suite,
                 session.set_reader(D_DESC_READER_CHART) == 0);

    report = session.read("please push 5");
    D_TEST_CHECK(_suite,
                 ( (report.ok())               &&
                   (report.left_out(0) == 0u)  &&
                   (session.reader() == D_DESC_READER_CHART) ));
    check_text(_suite,
               "the chart reader's ignored",
               report.ignored(),
               "'please'");
    D_TEST_CHECK(_suite,
                 ( (session.set_reader(9u) == D_DESC_BAD_ARGUMENT) &&
                   (report.left_out(99u) == 0u) ));

    return;
}


//==============================================================================
// 2.  TERMS AND WRITING
//==============================================================================

/*
d_tests_desc_face_terms
  Terms, styles and sums through the face.
  Tests the following:
  - terms made and read write back
  - a term said in a style
  - a sum read, its value worked out, and said in each style
*/
static void
d_tests_desc_face_terms(
    struct dj_test_suite* _suite
)
{
    DSession session(english());
    DLexicon words(english(),
                   "stack");

    (void)words.load(STACK_WORDS);
    (void)session.use(words);

    (void)d_test_suite_test(_suite,
                            "terms made and read write back");
    {
        DTerm parts[3];

        parts[0] = session.symbol("members");
        parts[1] = session.integer(-12);
        parts[2] = session.text("Try again");

        DTerm made = session.list(parts,
                                  3u);

        check_text(_suite,
                   "made",
                   made.write(),
                   "(members -12 \"Try again\")");
        D_TEST_CHECK(_suite,
                     made == session.term("(members -12 \"Try "
                                          "again\")"));
        D_TEST_CHECK(_suite,
                     made != session.term("(members 12)"));
        D_TEST_CHECK(_suite,
                     session.keep(made) == made);
        D_TEST_CHECK(_suite,
                     ( (parts[2].is_text()) &&
                       (parts[2].name() == "Try again") ));
    }

    (void)d_test_suite_test(_suite,
                            "a term said in a style");
    {
        DTerm empty = session.term("(statement (clause be (subj (np stack "
                                   "(det the))) (comp (adj empty))))");
        DTerm three = session.term("(statement (clause exist (subj (np "
                                   "number (num 3))) (on (np stack (det "
                                   "the)))))");

        check_text(_suite,
                   "empty",
                   session.say(empty),
                   "The stack is empty.");
        check_text(_suite,
                   "three, plain",
                   session.say(three),
                   "There are three numbers on the stack.");
        check_text(_suite,
                   "three, counts in digits",
                   session.say(three,
                               DStyle().counts(DNumbers::digits)),
                   "There are 3 numbers on the stack.");
        D_TEST_CHECK(_suite,
                     session.say(DTerm()).empty());
    }

    (void)d_test_suite_test(_suite,
                            "a sum read, its value worked out, and "
                            "said in each style");
    {
        DReport          report = session.read("push 2 plus 3 times 4");
        DTerm            sum;
        ::dj_desc_number value  = ::dj_desc_number();
        int64_t          whole  = 0;

        D_TEST_CHECK(_suite,
                     ( (report.ok()) &&
                       (report.count() >= 1u) ));

        // a reading: the sum's term
        if ( (report.ok()) &&
             (report.count() >= 1u) )
        {
            sum = report.reading().item(1).part("obj").item(1);
            D_TEST_CHECK(_suite,
                         ( (sum.is_sum()) &&
                           (!sum.item(1).is_sum()) ));
            D_TEST_CHECK(_suite,
                         ( (sum.value(value) == D_DESC_CALC_EXACT)  &&
                           (session.number(value).integer(whole))   &&
                           (whole == 14) ));
            check_text(_suite,
                       "plain",
                       session.say(report.reading()),
                       "Push 2 plus the product of 3 and 4.");
            check_text(_suite,
                       "written",
                       session.say(report.reading(),
                                   DStyle().sums(DSums::written)),
                       "Push 2 plus 3 times 4.");
        }

        D_TEST_CHECK(_suite,
                     session.term("(calc (/ 1 3))").value(value) ==
                     D_DESC_CALC_NOT_EXACT);
    }

    return;
}

/*
d_tests_desc_face_scratch
  A session that only writes, through the face (DS188 A).
  Tests the following:
  - a term written 1500 times by a session that reads nothing, each the
    same; clear_scratch gives back the rest, and a term read after it is
    written
*/
static void
d_tests_desc_face_scratch(
    struct dj_test_suite* _suite
)
{
    DSession session(english());
    DTerm    push = session.term("(command (clause push (obj 5)))");
    bool     each = true;

    (void)d_test_suite_test(_suite,
                            "a session that only writes lasts; "
                            "clear_scratch gives back the rest");

    // the term, written again and again with nothing read
    for (unsigned i = 0u;
         ( (each) &&
           (i < 1500u) );
         ++i)
    {
        each = (session.say(push) == "Push 5.");
    }

    D_TEST_CHECK(_suite,
                 each);
    D_TEST_CHECK(_suite,
                 session.clear_scratch() == 0);
    check_text(_suite,
               "read after it",
               session.say(session.term("(command (clause pop))")),
               "Pop.");

    return;
}


//==============================================================================
// 3.  LEXICONS, STYLES AND ENGLISH
//==============================================================================

/*
d_tests_desc_face_lexicons
  Lexicons, styles and English's words through the face.
  Tests the following:
  - lexicons load, find, merge and split back, by hash
  - a verb's frames, one string each, the phrases it refuses, its to=, its
    se= (DS170 A) and its obj= (DS168 A)
  - a style is its C struct, set in one expression
  - English numbers and articles as strings
*/
static void
d_tests_desc_face_lexicons(
    struct dj_test_suite* _suite
)
{
    DLexicon    solids(english(),
                       "math.solids");
    DLexicon    core(english(),
                     "core");
    DLexicon    both(english(),
                     "both");
    DLexicon    back(english(),
                     "back");
    std::string why;

    (void)d_test_suite_test(_suite,
                            "lexicons load, find, merge and split "
                            "back, by hash");

    D_TEST_CHECK(_suite,
                 solids.load("@domain math.solids\nnoun "
                             "rhombicosidodecahedron plural="
                             "rhombicosidodecahedra\n@domain "
                             "math\nnoun vertex plural=vertices\n",
                             &why) == 0);
    D_TEST_CHECK(_suite,
                 core.load("noun box\nverb go s=goes past=went\n")
                 == 0);
    D_TEST_CHECK(_suite,
                 core.load("nown box\n",
                           &why) == 1);
    D_TEST_CHECK(_suite,
                 !why.empty());
    D_TEST_CHECK(_suite,
                 ( (solids.count() == 2u) &&
                   (solids.name() ==
                    "math.solids") ));
    D_TEST_CHECK(_suite,
                 core.find("go",
                           D_DESC_CATEGORY_VERB).form(D_DESC_WORD_FORM_PAST) ==
                 "went");
    D_TEST_CHECK(_suite,
                 core.find("box").form(D_DESC_WORD_FORM_PLURAL) ==
                 "boxes");
    D_TEST_CHECK(_suite,
                 !core.find("rhombicosidodecahedron").valid());
    D_TEST_CHECK(_suite,
                 ( (both.merge(solids) == 0) &&
                   (both.merge(core) == 0) ));
    D_TEST_CHECK(_suite,
                 back.split(both,
                            "math") == 2);
    D_TEST_CHECK(_suite,
                 ( (back.hash() == solids.hash()) &&
                   (back.write() == solids.write()) ));
    D_TEST_CHECK(_suite,
                 back.hash() ==
                 ::d_desc_lexicon_hash(solids.core()));

    (void)d_test_suite_test(_suite,
                            "a verb's frames, one string each, the phrases "
                            "it refuses, its to=, its se= and its obj=");
    {
        DLexicon verbs(english(),
                       "verbs");

        D_TEST_CHECK(_suite,
                     verbs.load("verb call frame=\"obj? as?\" frame=obj\n"
                                "verb wait frame=\"\" refuses=\"at during\"\n"
                                "verb try frame=to? to=de\n"
                                "verb remember se=yes\n"
                                "verb allow frame=\"obj to?\" obj=to\n"
                                "verb go\n") == 0);
        std::vector<std::string> call =
            verbs.find("call",
                       D_DESC_CATEGORY_VERB).frames();
        D_TEST_CHECK(_suite,
                     ( (call.size() == 2u)      &&
                       (call[0] == "obj? as?")  &&
                       (call[1] == "obj") ));
        D_TEST_CHECK(
            _suite,
            ( (verbs.find("wait",
                          D_DESC_CATEGORY_VERB).frames().size() == 1u) &&
              (verbs.find("wait",
                          D_DESC_CATEGORY_VERB).frames()[0].empty()) ));
        D_TEST_CHECK(_suite,
                     ( (verbs.find("go",
                                   D_DESC_CATEGORY_VERB).frames().empty()) &&
                       (verbs.find("nothing").frames().empty()) ));
        D_TEST_CHECK(_suite,
                     ( (verbs.find("wait",
                                   D_DESC_CATEGORY_VERB).refuses().size() ==
                        2u)        &&
                       (verbs.find("wait",
                                   D_DESC_CATEGORY_VERB).refuses()[1] ==
                        "during")  &&
                       (verbs.find("call",
                                   D_DESC_CATEGORY_VERB).refuses().empty()) ));
        D_TEST_CHECK(_suite,
                     ( (verbs.find("try",
                                   D_DESC_CATEGORY_VERB).to() == "de") &&
                       (verbs.find("go",
                                   D_DESC_CATEGORY_VERB).to().empty()) ));
        D_TEST_CHECK(_suite,
                     ( (verbs.find("remember",
                                   D_DESC_CATEGORY_VERB).se() ==
                        D_DESC_SE_YES)                    &&
                       (verbs.find("go",
                                   D_DESC_CATEGORY_VERB).se() ==
                        D_DESC_SE_NONE)                   &&
                       (DEntry().se() == D_DESC_SE_NONE)  &&
                       (verbs.find("allow",
                                   D_DESC_CATEGORY_VERB).obj() ==
                        D_DESC_OBJ_TO)                    &&
                       (verbs.find("go",
                                   D_DESC_CATEGORY_VERB).obj() ==
                        D_DESC_OBJ_DIRECT)                &&
                       (DEntry().obj() == D_DESC_OBJ_DIRECT) ));
    }

    (void)d_test_suite_test(_suite,
                            "a style is its C struct, set in one "
                            "expression");
    {
        DStyle style;

        (void)style.tone(DTone::terse).serial(false).echo(true)
                   .values(DNumbers::words).group(1u)
                   .spelling(DSpelling::ize).address(DAddress::infinitive)
                   .asking(DAsking::inverted);

        D_TEST_CHECK(_suite,
                     ( (style.core().tone == D_DESC_TONE_TERSE)       &&
                       (style.core().serial == D_DESC_SERIAL_OFF)     &&
                       (style.core().echo == 1u)                      &&
                       (style.core().values == D_DESC_NUMBERS_WORDS)  &&
                       (style.core().group == 1u)                     &&
                       (style.core().spelling ==
                        D_DESC_SPELLING_IZE)                          &&
                       (style.core().address ==
                        D_DESC_ADDRESS_INFINITIVE)                    &&
                       (style.core().asking ==
                        D_DESC_ASKING_INVERTED) ));
    }

    (void)d_test_suite_test(_suite,
                            "English numbers and articles as "
                            "strings");

    D_TEST_CHECK(_suite,
                 english_cardinal(21) == "twenty-one");
    D_TEST_CHECK(_suite,
                 english_ordinal(21) == "twenty-first");
    D_TEST_CHECK(_suite,
                 english_cardinal(-1000000,
                                  0u) ==
                 "negative one million");
    D_TEST_CHECK(_suite,
                 ( (english_article("hour") == "an")    &&
                   (english_article("unicorn") == "a")  &&
                   (english_article("SQLite") == "an") ));

    return;
}

/*
d_tests_desc_face_french
  French through the face (DS120).
  Tests the following:
  - DFrench is French's C language, a DLanguage; a session reads French
  - what it reads it writes back in French, its meaning English's
  - a style addresses with tu and asks inverted: "Empile 5.", "La pile
    est-elle vide ?" (DS123 B)
  - an -ayer verb's form in its other spelling, other_form(), "paye" where
    form() is "paie"; a style's other spelling, "Je paye 5." (DS173 A)
  - an infinitive after a verb's past, asked inverted, read, and written
    "Est-ce que vous avez essayé d'empiler 5 ?", "As-tu essayé d'empiler
    5 ?" (DS169 A)
  - French numbers as strings, in either gender
*/
static void
d_tests_desc_face_french(
    struct dj_test_suite* _suite
)
{
    DFrench  language;
    DSession session(language);

    (void)d_test_suite_test(_suite,
                            "DFrench is French's C language, a DLanguage; a "
                            "session reads French");
    D_TEST_CHECK(_suite,
                 ( (&language.base() == &french())    &&
                   (language.tag() == "fr")           &&
                   (session.is_open())                &&
                   (session.language() != D_NULLPTR)  &&
                   (std::string(session.language()->tag) == "fr") ));

    (void)d_test_suite_test(_suite,
                            "what it reads it writes back in French, its "
                            "meaning English's");

    DReport report = session.read("est-ce que la pile est vide ?");
    D_TEST_CHECK(_suite,
                 ( (report.ok()) &&
                   (report.count() >= 1u) ));
    check_text(_suite,
               "est-ce que la pile est vide ?",
               report.reading().write(),
               "(question (clause be (subj (np stack (det the))) (comp (adj "
               "empty))))");
    check_text(_suite,
               "est-ce que la pile est vide ?",
               session.say(report.reading()),
               "Est-ce que la pile est vide ?");

    (void)d_test_suite_test(_suite,
                            "a style addresses with tu and asks inverted "
                            "(DS123 B)");
    {
        DStyle familiar;

        // the question first: a reading lasts until the session reads again
        (void)familiar.address(DAddress::familiar)
                      .asking(DAsking::inverted);
        check_text(_suite,
                   "est-ce que la pile est vide ?",
                   session.say(report.reading(),
                               familiar),
                   "La pile est-elle vide ?");

        DReport push = session.read("empilez 5");
        D_TEST_CHECK(_suite,
                     push.ok());
        check_text(_suite,
                   "empilez 5",
                   session.say(push.reading(),
                               familiar),
                   "Empile 5.");
    }

    (void)d_test_suite_test(_suite,
                            "an infinitive after a verb's past, asked "
                            "inverted, read and written (DS169 A)");
    {
        DStyle  inverted;
        DReport tried = session.read("avez-vous essayé d'empiler 5 ?");

        (void)inverted.address(DAddress::familiar)
                      .asking(DAsking::inverted);
        D_TEST_CHECK(_suite,
                     tried.ok());
        check_text(_suite,
                   "avez-vous essayé d'empiler 5 ?",
                   tried.reading().write(),
                   "(question (clause try (subj (pronoun you)) (tense past) "
                   "(to (clause push (obj 5)))))");
        check_text(_suite,
                   "avez-vous essayé d'empiler 5 ?",
                   session.say(tried.reading()),
                   "Est-ce que vous avez essayé d'empiler 5 ?");
        check_text(_suite,
                   "avez-vous essayé d'empiler 5 ?",
                   session.say(tried.reading(),
                               inverted),
                   "As-tu essayé d'empiler 5 ?");
    }

    (void)d_test_suite_test(_suite,
                            "an -ayer verb's form in its other spelling; a "
                            "style's other spelling (DS173 A)");
    {
        DLexicon verbs(french(),
                       "verbs");
        unsigned je = D_DESC_FORMS;

        // je's form, by its name
        for (const ::dj_desc_form_spec* f = french().forms;
             ( (f != D_NULLPTR) &&
               (f->category != 0u) );
             ++f)
        {
            if ( (f->category == D_DESC_CATEGORY_VERB) &&
                 (std::string(f->name) == "je") )
            {
                je = f->form;
            }
        }

        D_TEST_CHECK(_suite,
                     verbs.load("verb payer sense=pay\n"
                                "verb empiler sense=push\n") == 0);
        DEntry pay  = verbs.find("payer",
                                 D_DESC_CATEGORY_VERB);
        DEntry push = verbs.find("empiler",
                                 D_DESC_CATEGORY_VERB);
        D_TEST_CHECK(_suite,
                     ( (pay.form(je) == "paie")        &&
                       (pay.other_form(je) == "paye")  &&
                       (push.form(je) == "empile")     &&
                       (push.other_form(je).empty())   &&
                       (DEntry().other_form(je).empty()) ));

        DStyle  other;
        DReport paid = session.read("je paie 5");

        (void)other.spelling(DSpelling::other);
        D_TEST_CHECK(_suite,
                     ( (paid.ok()) &&
                       (other.core().spelling == D_DESC_SPELLING_OTHER) ));
        check_text(_suite,
                   "je paie 5",
                   session.say(paid.reading(),
                               other),
                   "Je paye 5.");
        check_text(_suite,
                   "je paie 5",
                   session.say(paid.reading()),
                   "Je paie 5.");
    }

    (void)d_test_suite_test(_suite,
                            "French numbers as strings, in either gender");
    D_TEST_CHECK(_suite,
                 ( (french_cardinal(21) == "vingt et un")     &&
                   (french_cardinal(21,
                                    true) == "vingt et une")  &&
                   (french_cardinal(80) == "quatre-vingts")   &&
                   (french_ordinal(1,
                                   true) == "première")       &&
                   (french_ordinal(21) == "vingt et unième") ));

    return;
}


//==============================================================================
// 4.  THE SECTION
//==============================================================================

/*
d_tests_desc_face
  The C++ face's section of the suite.
  Tests the following:
  - d_tests_desc_face_sessions
  - d_tests_desc_face_ties
  - d_tests_desc_face_reader
  - d_tests_desc_face_terms
  - d_tests_desc_face_scratch
  - d_tests_desc_face_lexicons
  - d_tests_desc_face_french
*/
void
d_tests_desc_face(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "desc (C++)");
    (void)d_test_suite_describe(_suite,
                                "desc's C++ face: the C core "
                                "wearing C++ clothes");

    (void)d_test_suite_block(_suite,
                             "desc_session.hpp");
    d_tests_desc_face_sessions(_suite);
    d_tests_desc_face_ties(_suite);
    d_tests_desc_face_reader(_suite);
    d_tests_desc_face_terms(_suite);
    d_tests_desc_face_scratch(_suite);

    (void)d_test_suite_block(_suite,
                             "desc_lexicon.hpp, desc_style.hpp, "
                             "desc_en.hpp");
    d_tests_desc_face_lexicons(_suite);

    (void)d_test_suite_block(_suite,
                             "desc_fr.hpp");
    d_tests_desc_face_french(_suite);

    return;
}

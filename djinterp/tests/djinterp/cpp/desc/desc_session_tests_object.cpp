/*******************************************************************************
* djinterp [desc]                                  desc_session_tests_object.cpp
*
*   desc's C++ hierarchy and typed views, tested: one root, each class known
* by its DMeta and cast by it; a language's hooks overridden in C++ and called
* by the C engine (DBritishEnglish's "one hundred and five", an article, a hook
* that throws); features<lang::english>, one octet, and what it can and cannot
* say; constructions as handles, preferred by a style; a C++ source of live
* words; and the stack named, the same through the face as through C.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/desc/desc_session_tests_object.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./desc_session_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::strlen
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/desc/desc_session.hpp"       // DSession
#include "../../../../inc/djinterp/cpp/desc/desc_en.hpp"            // DEnglish
#include "../../../../inc/djinterp/cpp/desc/desc_features.hpp"      // features
#include "../../../../inc/djinterp/cpp/container/stack/min_stack_desc.hpp"  // the stack


using namespace djinterp::desc;

namespace
{
/**
 * @brief Sentences run to a stack in a language, in a style.
 *
 * @param[in] _language   the language.
 * @param[in] _sentences  the sentences, ended by `NULL`.
 * @param[in] _style      the style.
 * @return every line it said back, joined.
 */
std::string
said(
    const DLanguage&   _language,
    const char* const* _sentences,
    const DStyle&      _style
)
{
    DSession        session(_language);
    DMinStackDesc   stack(session);
    DLines          lines;
    std::size_t     i;

    // each sentence, run
    for (i = 0; _sentences[i] != D_NULLPTR; ++i)
    {
        (void)session.run(_sentences[i],
                          stack.receiver(),
                          _style,
                          lines);
    }

    return lines.joined();
}

// DAnEnglish
//   class: an English whose article is always "an".
class DAnEnglish : public DEnglish
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DAnEnglish, DEnglish)

public:
    /**
     * @brief "an" before every word.
     *
     * @param[in] _word   the word; unread.
     * @param[in] _size   its size; unread.
     * @param[in] _flags  its entry's flags; unread.
     * @return "an".
     */
    const char*
    article(
        const char* _word,
        std::size_t _size,
        unsigned    _flags
    ) const D_OVERRIDE
    {
        (void)_word;
        (void)_size;
        (void)_flags;

        return "an";
    }
};

#if D_ENV_CPP98_HAS_EXCEPTION
// DThrowingEnglish
//   class: an English whose number words throw: the C boundary stops it.
class DThrowingEnglish : public DEnglish
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DThrowingEnglish, DEnglish)

public:
    /**
     * @brief Throws, so that the C boundary is tried.
     *
     * @param[in]  _value     the number; unread.
     * @param[in]  _flags     the flags; unread.
     * @param[in]  _features  the features; unread.
     * @param[out] _out       the buffer; unwritten.
     * @param[in]  _capacity  its size; unread.
     * @return nothing: it throws 42.
     */
    std::size_t
    number_write(
        const ::dj_desc_number& _value,
        unsigned                _flags,
        ::dj_desc_features      _features,
        char*                   _out,
        std::size_t             _capacity
    ) const D_OVERRIDE
    {
        (void)_value;
        (void)_flags;
        (void)_features;
        (void)_out;
        (void)_capacity;

        throw 42;
    }
};
#endif  // D_ENV_CPP98_HAS_EXCEPTION

// DNames
//   class: a C++ source of names: each a name of the category NAME, there
// while set.
class DNames : public DSource
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DNames, DSource)

public:
    /**
     * @brief Sets the names the source gives, each a word of the category NAME.
     *
     * @param[in] _names  the names.
     */
    void
    set(
        const std::vector<std::string>& _names
    )
    {
        std::size_t i;

        m_names = _names;
        m_entries.assign(m_names.size(),
                         ::dj_desc_entry());

        // each name, an entry
        for (i = 0; i < m_names.size(); ++i)
        {
            m_entries[i].lemma    = m_names[i].c_str();
            m_entries[i].category = D_DESC_CATEGORY_NAME;
        }
    }

    /**
     * @brief The source's entry at an index.
     *
     * @param[in] _index  the index, from 0.
     * @return the entry, which lasts until the next set; NULL past the last.
     */
    const ::dj_desc_entry*
    entry(
        std::size_t _index
    ) const D_OVERRIDE
    {
        return (_index < m_entries.size()) ? &m_entries[_index] : D_NULLPTR;
    }

private:
    std::vector<std::string>       m_names;
    std::vector< ::dj_desc_entry   > m_entries;
};

}  // namespace


//==============================================================================
// 1.  ONE ROOT
//==============================================================================

/*
d_tests_desc_object_root
  One root class, and casts by it.
  Tests the following:
  - one root: each class by its DMeta, cast by it
*/
static void
d_tests_desc_object_root(
    struct dj_test_suite* _suite
)
{
    DEnglish        english;
    DBritishEnglish british;
    DSession        session(english);
    DLexicon        words(english,
                          "words");
    DObject*        object     = &british;
    DObject*        as_session = &session;

    (void)d_test_suite_test(_suite,
                            "one root: each class by its DMeta, cast "
                            "by it");

    D_TEST_CHECK(
        _suite,
        ( (DBritishEnglish::static_meta().inherits(DLanguage::static_meta())) &&
          (!DLanguage::static_meta().inherits(DEnglish::static_meta())) ));
    D_TEST_CHECK(_suite,
                 ( (british.is<DEnglish>())  &&
                   (british.is<DObject>())   &&
                   (!english.is<DBritishEnglish>()) ));
    D_TEST_CHECK(_suite,
                 ( (object_cast<DEnglish>(object) == &british)   &&
                   (object_cast<DSession>(object) == D_NULLPTR)  &&
                   (object_cast<DSession>(as_session) == &session) ));
    D_TEST_CHECK(_suite,
                 std::string(object->class_name()) ==
                 "DBritishEnglish");
    D_TEST_CHECK_TEXT(_suite,
                      "british",
                      d_test_text_cstr(british.summary().c_str()),
                      d_test_text_cstr("DBritishEnglish en-GB (British "
                                       "English)"));
    D_TEST_CHECK(_suite,
                 ( (session.summary() == "DSession en") &&
                   (words.summary() == "DLexicon words") ));

    // C++'s root derives from C's (DS50 C): DObject's class is based on C's
    // root's, and the C objects held carry C's root, their class C's
    D_TEST_CHECK(
        _suite,
        ( (DObject::static_meta().base == &::dj_desc_object_meta)      &&
          (DSession::static_meta().inherits(::dj_desc_object_meta))    &&
          (!DSession::static_meta().inherits(::dj_desc_session_meta))  &&
          (::d_desc_object_is(D_DESC_ROOT(&english.core()),
                              &::dj_desc_en_meta))                     &&
          (::d_desc_object_is(D_DESC_ROOT(words.core()),
                              &::dj_desc_lexicon_meta)) ));

    // a language object's pack is its own, the same data as its base's
    D_TEST_CHECK(_suite,
                 ( (english.core().context == &english)            &&
                   (english.core().layout == ::dj_desc_en.layout)  &&
                   (&english.base() == &::dj_desc_en) ));

    return;
}


//==============================================================================
// 2.  HOOKS IN C++, CALLED FROM C
//==============================================================================

/*
d_tests_desc_object_hooks
  A language's hooks in C++.
  Tests the following:
  - a language's hooks overridden in C++, called by the C engine
*/
static void
d_tests_desc_object_hooks(
    struct dj_test_suite* _suite
)
{
    static const char* const push[] = { "push 105", D_NULLPTR };
    DEnglish                 english;
    DBritishEnglish          british;
    DAnEnglish               an_english;
    DStyle                   words;

    (void)d_test_suite_test(_suite,
                            "a language's hooks overridden in C++, "
                            "called by the C engine");

    (void)words.values(DNumbers::words);

    // the one override of British English, number_write; and its stack, whose
    // words it finds by its primary subtag ("en-GB": "en")
    D_TEST_CHECK_TEXT(_suite,
                      "English",
                      d_test_text_cstr(said(english,
                                            push,
                                            words).c_str()),
                      d_test_text_cstr("I pushed one hundred five; one "
                                       "hundred five is on top."));
    D_TEST_CHECK_TEXT(_suite,
                      "British",
                      d_test_text_cstr(said(british,
                                            push,
                                            words).c_str()),
                      d_test_text_cstr("I pushed one hundred and five; one "
                                       "hundred and five is on top."));

    // what is not overridden is the pack's: the conversation as C has it
    D_TEST_CHECK(_suite,
                 said(british,
                      push,
                      DStyle()) ==
                 "I pushed 105; 105 is on top.");

    {
        DSession plain(english);
        DSession an(an_english);

        D_TEST_CHECK(_suite,
                     ( (plain.say(plain.term("(np stack (det a))")) ==
                        "A stack") &&
                       (an.say(an.term("(np stack (det a))")) ==
                        "An stack") ));
    }

#if D_ENV_CPP98_HAS_EXCEPTION
    {
        // a hook that throws says nothing; the writer falls back to digits
        DThrowingEnglish throwing;

        D_TEST_CHECK(_suite,
                     said(throwing,
                          push,
                          words) ==
                     "I pushed 105; 105 is on top.");
    }
#endif  // D_ENV_CPP98_HAS_EXCEPTION

    return;
}


//==============================================================================
// 3.  FEATURES, TYPED
//==============================================================================

/*
d_tests_desc_object_features
  A language's features, as a C++ type.
  Tests the following:
  - features<lang::english>: its layout's octets, its dimensions checked
*/
static void
d_tests_desc_object_features(
    struct dj_test_suite* _suite
)
{
    typedef features<lang::english> english_features;

    english_features third_sg;
    english_features plural;
    english_features present;

    (void)d_test_suite_test(_suite,
                            "features<lang::english>: its layout's "
                            "octets, its dimensions checked");

    (void)third_sg.set(dimension::number::sg).set(dimension::person::third);
    (void)plural.set(dimension::number::pl);
    (void)present.set(dimension::tense::present);

    D_TEST_CHECK(_suite,
                 sizeof(english_features) == D_DESC_EN_OCTETS);
    D_TEST_CHECK(_suite,
                 third_sg.word() == (D_DESC_FEATURE_SG |
                                     D_DESC_FEATURE_THIRD));
    D_TEST_CHECK(
        _suite,
        ( (third_sg.get<dimension::number>() == dimension::number::sg)  &&
          (third_sg.says<dimension::person>())                          &&
          (!third_sg.says<dimension::tense>()) ));
    D_TEST_CHECK(_suite,
                 ( (!third_sg.agrees(plural))  &&
                   (third_sg.agrees(present))  &&
                   (third_sg.agrees(present) ==
                    (::d_desc_features_agree(&::dj_desc_en,
                                             third_sg.word(),
                                             present.word()) != 0)) ));
    D_TEST_CHECK(_suite,
                 third_sg.merged(present).word() ==
                 ::d_desc_features_merge(&::dj_desc_en,
                                         third_sg.word(),
                                         present.word()));
    D_TEST_CHECK(_suite,
                 english_features(0xFFFFFFFFu).word() ==
                 D_DESC_EN_FIELDS);

    // what set cannot see, a value's use, asked at run time
    D_TEST_CHECK(_suite,
                 ( (english_features::uses(dimension::number::pl))     &&
                   (!english_features::uses(dimension::number::dual))  &&
                   (!english_features::uses(dimension::gender::fem)) ));
    D_TEST_CHECK(_suite,
                 ( (has_dimension<lang::english,
                                  dimension::number>::value)  &&
                   (has_dimension<lang::english,
                                  dimension::case_>::value)   &&
                   (!has_dimension<lang::english,
                                   dimension::mood>::value) ));

    return;
}


//==============================================================================
// 4.  CONSTRUCTIONS AS HANDLES
//==============================================================================

/*
d_tests_desc_object_constructions
  Constructions as handles.
  Tests the following:
  - constructions as handles, preferred by a style
*/
static void
d_tests_desc_object_constructions(
    struct dj_test_suite* _suite
)
{
    static const char* const call[] = { "call the stack todo", D_NULLPTR };
    DEnglish                 english;
    DPreferences<lang::english> named(en::stack::cl_named);
    DStyle                   style;

    (void)d_test_suite_test(_suite,
                            "constructions as handles, preferred by "
                            "a style");

    D_TEST_CHECK(_suite,
                 ( (std::string(en::cl_be.name) == "cl.be")   &&
                   (std::string(en::cl_be.category) == "CL")  &&
                   (std::string(en::whnp_how_many.name) ==
                    "whnp.how-many") ));
    D_TEST_CHECK(_suite,
                 ( (named.count() == 1u)         &&
                   (std::string(named.names()[0]) ==
                    "container.stack:cl.named")  &&
                   (named.names()[1] == D_NULLPTR) ));

    D_TEST_CHECK(_suite,
                 said(english,
                      call,
                      style) ==
                 "I called the stack todo.");
    (void)style.prefer(named);
    D_TEST_CHECK(_suite,
                 said(english,
                      call,
                      style) ==
                 "I named the stack todo.");

    return;
}


//==============================================================================
// 5.  LIVE WORDS FROM C++
//==============================================================================

/*
d_tests_desc_object_source
  Live words from a C++ source.
  Tests the following:
  - live words from a C++ source
*/
static void
d_tests_desc_object_source(
    struct dj_test_suite* _suite
)
{
    DEnglish                 english;
    DSession                 session(english);
    DLexicon                 names(english,
                                   "names");
    DNames                   source;
    std::vector<std::string> some;

    (void)d_test_suite_test(_suite,
                            "live words from a C++ source");

    some.push_back("Rex");
    some.push_back("Fido");
    source.set(some);
    names.source(source);
    (void)session.use(names);

    D_TEST_CHECK(_suite,
                 ( (names.count() == 2u) &&
                   (names.find("Fido",
                               D_DESC_CATEGORY_NAME).lemma() ==
                    "Fido") ));
    D_TEST_CHECK(_suite,
                 ( (::d_desc_known(session.core(),
                                   "rex",
                                   3)) &&
                   (!::d_desc_known(session.core(),
                                    "spot",
                                    4)) ));

    some.clear();
    some.push_back("Spot");
    source.set(some);
    D_TEST_CHECK(_suite,
                 ( (!::d_desc_known(session.core(),
                                    "rex",
                                    3))  &&
                   (::d_desc_known(session.core(),
                                   "spot",
                                   4))   &&
                   (names.count() == 1u) ));

    names.no_source();
    D_TEST_CHECK(_suite,
                 names.count() == 0u);

    return;
}


//==============================================================================
// 6.  THE STACK NAMED, THROUGH THE FACE AND THROUGH C
//==============================================================================

namespace
{
const char* const NAMING[] =
{
    "push 5 onto todo", "call the stack todo", "push 3 onto todo",
    "what is on todo?", "push 4 onto tood", "is todo empty?", "call the stack",
    "call the stack top", "call 5 todo", "call it scratchpad",
    "push 1 onto todo", "push 1 onto scratchpad", "name the stack ToDo",
    "describe todo", D_NULLPTR
};

extern "C"
{
    static int
    d_tests_desc_object_put(
        void*       _context,
        const char* _text,
        std::size_t _size
    )
    {
        std::string* heard = static_cast<std::string*>(_context);

        // a line break between lines
        if (!heard->empty())
        {
            *heard += '\n';
        }

        heard->append(_text,
                      _size);

        return 0;
    }
}

}  // namespace

/*
d_tests_desc_object_naming
  The stack named, through the face.
  Tests the following:
  - the stack named, the same through the face as through C
*/
static void
d_tests_desc_object_naming(
    struct dj_test_suite* _suite
)
{
    struct dj_desc*             c_session = ::d_desc_new(&::dj_desc_en);
    struct dj_min_stack_desc*   c_stack   = ::d_min_stack_desc_new(c_session);
    struct dj_desc_style        c_style = {};
    DEnglish                    english;
    DSession                    session(english);
    DMinStackDesc               stack(session);
    DStyle                      style;
    std::size_t                 i;
    std::size_t                 differ = 0;

    (void)d_test_suite_test(_suite,
                            "the stack named, the same through the "
                            "face as through C");

    ::d_desc_style_init(&c_style);

    // each naming, in C and in C++
    for (i = 0; NAMING[i] != D_NULLPTR; ++i)
    {
        std::string in_c;
        DLines      lines;

        (void)::d_desc_converse(c_session,
                                NAMING[i],
                                std::strlen(NAMING[i]),
                                ::d_min_stack_desc_receiver(c_stack),
                                &c_style,
                                &d_tests_desc_object_put,
                                &in_c);
        (void)session.run(NAMING[i],
                          stack.receiver(),
                          style,
                          lines);

        // the two differ
        if (in_c != lines.joined())
        {
            ++differ;
            (void)d_test_suite_note(_suite,
                                    "%s: C '%s', C++ '%s'",
                                    NAMING[i],
                                    in_c.c_str(),
                                    lines.joined().c_str());
        }
    }

    D_TEST_CHECK(_suite,
                 differ == 0u);
    D_TEST_CHECK(_suite,
                 ( (stack.name() == "ToDo") &&
                   (stack.summary() == "DMinStackDesc ToDo") ));

    ::d_min_stack_desc_free(c_stack);
    ::d_desc_free(c_session);

    return;
}


//==============================================================================
// 7.  THE SECTION
//==============================================================================

/*
d_tests_desc_object
  The C++ object model's section of the suite.
  Tests the following:
  - d_tests_desc_object_root
  - d_tests_desc_object_hooks
  - d_tests_desc_object_features
  - d_tests_desc_object_constructions
  - d_tests_desc_object_source
  - d_tests_desc_object_naming
*/
void
d_tests_desc_object(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc's C++ objects and views");

    d_tests_desc_object_root(_suite);
    d_tests_desc_object_hooks(_suite);
    d_tests_desc_object_features(_suite);
    d_tests_desc_object_constructions(_suite);
    d_tests_desc_object_source(_suite);
    d_tests_desc_object_naming(_suite);

    return;
}

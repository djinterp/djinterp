/*******************************************************************************
* djinterp [desc]                                                  desc_elicit.h
*
*   The word form (the parser plan's step 8; L23 A, L31 B, DS28 A, DS33 A to
* DS37 A): a machine that asks people about a word, by sentences they judge,
* and settles its lexicon line from their answers. For a verb it asks its
* forms, what it takes besides its subject, the phrases it takes and the role
* each marks, which of the phrases any verb may take it does not, and its
* gloss; for a noun its plural, whether it is counted, "a" or "an" before it,
* which of the lexicons' words of its spelling it is, and its gloss; for an
* adjective, whether it grades, its comparative and superlative (DS61 A), and
* its gloss; for an adverb, its gloss. What no lexicon field holds yet (a
* verb's aspect, passive, subject and object; a noun's kind and whether it is
* a name; an adjective's complements; an adverb's position and kind) it asks
* too, for the review Sheet only (DS36 C). It then
* shows the sentences the settled line should take, and those it should not,
* to confirm, having read each through a session with the line loaded: a
* sentence reads when its first reading puts the word where the sentence
* puts it and holds no word desc does not know, whatever its cost (DS104 A).
* Its check sentences are its other questions' and those each category's
* check question gives every word of it (DS102 A).
*   The machine has no input or output of its own: a program asks it for the
* next question and gives it the answer, so that desc's djin, a batch run over
* the review Sheet's rows and the tests all drive the same machine. Its
* questions are the language's data (res/desc/<tag>/elicit.def, compiled into
* dj_desc_<tag>_elicit), read as strictly as desc_elicit.abnf says them (L48
* B); what each answer means is the machine's. The questions name the forms
* the machine asks about, what an answer sets besides (a flag, or a value of
* a feature, such as a French noun's gender), and words said otherwise where
* the word has a value; where the language's meanings are another's words,
* they ask what the word means (DS127 A).
*
* HOW TO USE
* ----------
*   Make a form on a word: d_desc_elicit_new(session, dj_desc_en_elicit,
* D_DESC_CATEGORY_VERB, "push", why, sizeof(why)). While d_desc_elicit_next
* gives a question (1), ask it and give the answer to d_desc_elicit_answer,
* which takes it (0) or says why not (1). When d_desc_elicit_next gives 0,
* d_desc_elicit_line is the lexicon line, d_desc_elicit_corpus its corpus lines
* and d_desc_elicit_row its review row; then d_desc_elicit_free. An answer is
* "yes" or "no" to a judge question; one or more choices, by name or number,
* or "none", to a pick; one choice to a one; and the words to a type.
* d_desc_elicit_read reads a language's questions alone, and
* d_desc_elicit_gloss holds a gloss to the rule a form holds one typed to, for
* a gate.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ELICIT_CHOICES (64), the most choices a question has, and
* D_CFG_DESC_ELICIT_LINES (256), the most lines of a kind its questions
* have (cfg_desc_session.h, section 1.8).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_elicit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  QUESTIONS
    ---------
    1.  Kinds
    2.  Limits
    3.  The question
2.  THE FORM
    --------
    1.  Making and freeing
    2.  Asking and answering
    3.  What it settled
    4.  The questions and glosses alone
*/

#ifndef DJINTERP_C_DESC_ELICIT_H
#define DJINTERP_C_DESC_ELICIT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"     // framework root
#include "./desc_session.h"  // dj_desc


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  QUESTIONS
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// D_DESC_ELICIT_JUDGE
//   constant: a question answered yes or no.
#define D_DESC_ELICIT_JUDGE   1u

// D_DESC_ELICIT_PICK
//   constant: a question answered by any of its choices, or none.
#define D_DESC_ELICIT_PICK    2u

// D_DESC_ELICIT_ONE
//   constant: a question answered by one of its choices.
#define D_DESC_ELICIT_ONE     3u

// D_DESC_ELICIT_TYPE
//   constant: a question answered by words typed.
#define D_DESC_ELICIT_TYPE    4u

// 1.2    Limits
//------------------------------------------------------------------------------
// D_DESC_ELICIT_CHOICES
//   constant: the most choices a question has, and the most sentences its
// check reads, D_CFG_DESC_ELICIT_CHOICES (DS102 A).
#define D_DESC_ELICIT_CHOICES ((unsigned)D_CFG_DESC_ELICIT_CHOICES)

// D_DESC_ELICIT_TEXT
//   constant: the most bytes of a question's prompt or a choice, its end
// included.
#define D_DESC_ELICIT_TEXT    192u

// D_DESC_ELICIT_NAME
//   constant: the most bytes of a question's or a choice's name, its end
// included.
#define D_DESC_ELICIT_NAME    64u

// 1.3    The question
//------------------------------------------------------------------------------
// dj_desc_elicit_question
//   struct: a question the form asks: its name, which names its answer in a
// review row and a Sheet's column ("verb.takes", "verb.role.on",
// "noun.count"); its kind; its prompt; and its choices, each a name and a
// text, the text a sentence where the question is about sentences.
struct dj_desc_elicit_question
{
    char     name[D_DESC_ELICIT_NAME];
    unsigned kind;                                       // D_DESC_ELICIT_*
    char     prompt[D_DESC_ELICIT_TEXT];
    size_t   count;                                      // its choices
    char     choice_names[D_DESC_ELICIT_CHOICES][D_DESC_ELICIT_NAME];
    char     choices[D_DESC_ELICIT_CHOICES][D_DESC_ELICIT_TEXT];
};

// dj_desc_elicit
//   struct: a form, its questions and what its answers settled so far; only
// desc_elicit.c reads it.
struct dj_desc_elicit;


//==============================================================================
// 2.  THE FORM
//==============================================================================

// 2.1    Making and freeing
//------------------------------------------------------------------------------
/**
 * @brief Makes a form about a word, from a language's questions.
 *
 * @param[in,out] _session       the session the word is read through; the
 *                               form uses its lexicons and grammar, and a
 *                               layer of its own while it checks.
 * @param[in]     _elicit        the questions: elicit.def's lines, NULL-ended
 *                               (dj_desc_en_elicit); they must outlive the
 *                               form.
 * @param[in]     _category      the word's category: D_DESC_CATEGORY_VERB,
 *                               _NOUN, _ADJ or _ADV.
 * @param[in]     _lemma         the word.
 * @param[out]    _why           why it could not be made; may be NULL.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return the form, or NULL for questions that do not read or lack one the
 *         category's form asks, a category it does not ask about, a lemma
 *         too long, or no memory.
 */
struct dj_desc_elicit*
d_desc_elicit_new(
    struct dj_desc*    _session,
    const char* const* _elicit,
    unsigned           _category,
    const char*        _lemma,
    char*              _why,
    size_t             _why_capacity
);

/**
 * @brief Frees a form.
 *
 * @param[in] _form  the form; NULL does nothing.
 */
void
d_desc_elicit_free(
    struct dj_desc_elicit* _form
);

// 2.2    Asking and answering
//------------------------------------------------------------------------------
/**
 * @brief The next question: of those its answers so far leave to ask, the one
 *        whose answer is least foreseen from the words whose answers are
 *        known.
 *
 * @param[in,out] _form      the form.
 * @param[out]    _question  the question; asked again until it is answered.
 * @return 1 for a question; 0 when the word is settled and confirmed; -1 for
 *         no form or no question, or a session that could not check.
 */
int
d_desc_elicit_next(
    struct dj_desc_elicit*          _form,
    struct dj_desc_elicit_question* _question
);

/**
 * @brief Gives the answer to the question d_desc_elicit_next gave last.
 *
 * @param[in,out] _form          the form.
 * @param[in]     _answer        the answer: yes or no, choices by name or
 *                               number, none, or the words.
 * @param[out]    _why           why it was not taken; may be NULL.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0 when taken; 1 when not, the question asked again; -1 for no form
 *         or no question asked.
 */
int
d_desc_elicit_answer(
    struct dj_desc_elicit* _form,
    const char*            _answer,
    char*                  _why,
    size_t                 _why_capacity
);

// 2.3    What it settled
//------------------------------------------------------------------------------
/**
 * @brief The word's lexicon line, as settled: the fields it had and the form
 *        did not ask about, kept.
 *
 * @param[in]  _form      the form.
 * @param[out] _out       where to write; always ended when _capacity is not 0.
 * @param[in]  _capacity  _out's size in bytes.
 * @return the line's length, its end not counted, though _out was too short.
 */
size_t
d_desc_elicit_line(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity
);

/**
 * @brief The corpus lines the answers give: each sentence accepted that desc
 *        reads, and "x " and each rejected that it does not, a line each.
 *
 * @param[in]  _form      the form.
 * @param[out] _out       where to write; always ended when _capacity is not 0.
 * @param[in]  _capacity  _out's size in bytes.
 * @return the lines' length, the end not counted.
 */
size_t
d_desc_elicit_corpus(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity
);

/**
 * @brief The word's review row: its questions' names and answers, a tab
 *        between each name and its answer and a line each, then the line it
 *        settled, and what the check found.
 *
 * @param[in]  _form      the form.
 * @param[out] _out       where to write; always ended when _capacity is not 0.
 * @param[in]  _capacity  _out's size in bytes.
 * @return the row's length, the end not counted.
 */
size_t
d_desc_elicit_row(
    const struct dj_desc_elicit* _form,
    char*                        _out,
    size_t                       _capacity
);

// 2.4    The questions and glosses alone
//------------------------------------------------------------------------------
/**
 * @brief Reads a language's questions as a form reads them, each line held to
 *        desc_elicit.abnf, without a word or a session: for a gate, or a
 *        program that checks elicit.def's lines before it asks.
 *
 * @param[in]  _elicit        the lines, NULL-ended.
 * @param[out] _why           which line did not read, and why; may be NULL.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return 0 when every line reads; -1 when one does not, or for no lines or
 *         no memory.
 */
int
d_desc_elicit_read(
    const char* const* _elicit,
    char*              _why,
    size_t             _why_capacity
);

/**
 * @brief Whether a gloss is said only in words the session's lexicons have,
 *        or its language's number words, a possessive's 's left out (L23
 *        A): the rule a form holds a gloss typed to, and desc's gate every
 *        lexicon's glosses.
 *
 * @param[in]  _session   the session whose lexicons the words are looked up
 *                        in, in every category and form.
 * @param[in]  _gloss     the gloss.
 * @param[out] _word      the first word no lexicon has, when there is one.
 * @param[in]  _capacity  _word's size in bytes.
 * @return 1 when every word is one a lexicon has; 0 when one is not, or for
 *         no session, gloss or room.
 */
int
d_desc_elicit_gloss(
    const struct dj_desc* _session,
    const char*           _gloss,
    char*                 _word,
    size_t                _capacity
);

/**
 * @brief The names of every question a form on a word of its category can
 *        ask, in its language's order: CATEGORY.form's one a form, the role
 *        question one a preposition the form asks about, the adjuncts' one a
 *        group; the batch run's columns (DS42 B).
 *
 * @param[in]  _form      a form, on any word of the category.
 * @param[out] _names     the names; may be NULL when _capacity is 0.
 * @param[in]  _capacity  how many _names holds.
 * @return how many names there are, though _names held fewer; 0 for no form.
 */
size_t
d_desc_elicit_names(
    const struct dj_desc_elicit* _form,
    char                       (*_names)[D_DESC_ELICIT_NAME],
    size_t                       _capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_ELICIT_H

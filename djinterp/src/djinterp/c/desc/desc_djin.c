/*******************************************************************************
* djinterp [c][desc]                                                 desc_djin.c
*
*   desc's djin record and its `form` command, declared in desc_djin.h. The
* command reads its word and category from the parse's command, opens a
* session on English and a form on the word (desc_elicit.h), then asks: each
* question, its choices numbered and named, and a hint at what it takes, on
* the call's standard output; each answer a line of standard input, given to
* the form, which takes it or says why not and asks again. Once the form has
* nothing left to ask, the command writes what it settled.
*   The command keeps nothing between calls: the session and the form are
* the call's, and freed before it returns.
*
*
* path:      /src/djinterp/c/desc/desc_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.10
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_djin.h"  // its API
// std
#include <stdio.h>   // fgets, getc, snprintf, stdin
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_elicit.h"  // the form
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // English
#include "../../../../inc/djinterp/c/desc/desc_lexicon.h"  // categories
#include "../../../../inc/djinterp/c/desc/desc_options.h"  // desc's frame
#include "../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../inc/djinterp/c/util/sink_common.h"  // d_sink_emit
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_command.h"  // commands
#include "../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_option.h"  // options
#include "../../../../inc/djinterp/tools/cli/c/cli_program.h"  // reports


/*
TABLE OF CONTENTS
=================
1.  WRITING AND READING
2.  ASKING
3.  THE COMMAND
4.  THE RECORD
*/

//==============================================================================
// 1.  WRITING AND READING
//==============================================================================

// D_INTERNAL_DESC_DJIN_ANSWER
//   constant: the most bytes of an answer, its end included.
#define D_INTERNAL_DESC_DJIN_ANSWER 1024u

// D_INTERNAL_DESC_DJIN_WHY
//   constant: the room for why a form was not made, or an answer not taken.
#define D_INTERNAL_DESC_DJIN_WHY    256u

/**
 * @brief Writes a text to the call's standard output.
 *
 * @param[in] _call  the call.
 * @param[in] _text  the text, ended.
 * @return 1 if the output took it all, else 0.
 */
static
int
d_internal_desc_djin_put(
    const struct dj_djin_call* _call,
    const char*                _text
)
{
    return (d_sink_emit(_call->out,
                        _text,
                        strlen(_text)) == 1) ? 1 : 0;
}

/**
 * @brief Copies an operand's or an option's one value, ended.
 *
 * @param[in]  _command   the parse's command.
 * @param[in]  _name      the operand's or option's name.
 * @param[out] _out       where to copy it.
 * @param[in]  _capacity  _out's size in bytes.
 * @return 1 for one value that fits; 0 for none, or one too long.
 */
static
int
d_internal_desc_djin_value(
    struct dj_arg_command* _command,
    const char*            _name,
    char*                  _out,
    size_t                 _capacity
)
{
    size_t                           count = 0u;
    const struct dj_pack_text* const value =
        d_arg_option_values(d_arg_command_option(_command,
                                                 _name),
                            &count);

    // one value, with room for its end
    if ( (count != 1u) ||
         (value == NULL) ||
         (value->length >= _capacity) )
    {
        return 0;
    }

    memcpy(_out,
           value->data,
           value->length);
    _out[value->length] = '\0';

    return 1;
}

/**
 * @brief Names a category by its word, as `--category` gives it.
 *
 * @param[in] _word  verb, noun, adjective or adverb; adj and adv too.
 * @return the category, D_DESC_CATEGORY_VERB and the rest; 0 for none.
 */
static
unsigned
d_internal_desc_djin_category(
    const char* _word
)
{
    // each word and its category
    static const struct
    {
        const char* word;
        unsigned    category;
    } dj_internal_desc_djin_categories[] =
    {
        { "verb",      D_DESC_CATEGORY_VERB },
        { "noun",      D_DESC_CATEGORY_NOUN },
        { "adjective", D_DESC_CATEGORY_ADJ  },
        { "adj",       D_DESC_CATEGORY_ADJ  },
        { "adverb",    D_DESC_CATEGORY_ADV  },
        { "adv",       D_DESC_CATEGORY_ADV  }
    };

    for (size_t i = 0u;
         i < sizeof(dj_internal_desc_djin_categories) /
             sizeof(dj_internal_desc_djin_categories[0]);
         ++i)
    {
        if (strcmp(_word,
                   dj_internal_desc_djin_categories[i].word) == 0)
        {
            return dj_internal_desc_djin_categories[i].category;
        }
    }

    return 0u;
}

/**
 * @brief Reads an answer, a line of standard input, its line's end dropped.
 *
 * @param[out] _out       where to put it.
 * @param[in]  _capacity  _out's size in bytes.
 * @return 1 for a line; 0 for a blank line or the input's end; -1 for a line
 *         longer than _out, read to its end and dropped.
 */
static
int
d_internal_desc_djin_answer(
    char*  _out,
    size_t _capacity
)
{
    size_t length = 0u;

    // the input's end
    if (fgets(_out,
              (int)_capacity,
              stdin) == NULL)
    {
        return 0;
    }

    length = strlen(_out);

    // a line longer than the room: the rest of it read and dropped
    if ( (length == _capacity - 1u) &&
         (_out[length - 1u] != '\n') )
    {
        int c = getc(stdin);

        while ( (c != EOF) &&
                (c != '\n') )
        {
            c = getc(stdin);
        }

        return -1;
    }

    // its end, \n or \r\n, dropped
    while ( (length > 0u) &&
            ( (_out[length - 1u] == '\n') ||
              (_out[length - 1u] == '\r') ) )
    {
        _out[--length] = '\0';
    }

    return (length > 0u) ? 1 : 0;
}


//==============================================================================
// 2.  ASKING
//==============================================================================

/**
 * @brief Writes a question: its name and prompt, its choices numbered and
 *        named, and what it takes.
 *
 * @param[in] _call      the call.
 * @param[in] _question  the question.
 * @return 1 if the output took it all, else 0.
 */
static
int
d_internal_desc_djin_ask(
    const struct dj_djin_call*            _call,
    const struct dj_desc_elicit_question* _question
)
{
    char line[D_DESC_ELICIT_NAME + D_DESC_ELICIT_TEXT + 16u] = { 0 };
    int  held = 1;

    (void)snprintf(line,
                   sizeof(line),
                   "\n[%s] %s\n",
                   _question->name,
                   _question->prompt);
    held = d_internal_desc_djin_put(_call,
                                    line);

    // each choice, its number and its name
    for (size_t i = 0u; ( (held) && (i < _question->count) ); ++i)
    {
        (void)snprintf(line,
                       sizeof(line),
                       "  %2u. %s  (%s)\n",
                       (unsigned)(i + 1u),
                       _question->choices[i],
                       _question->choice_names[i]);
        held = d_internal_desc_djin_put(_call,
                                        line);
    }

    // what it takes
    return ( (held) &&
             (d_internal_desc_djin_put(_call,
                  (_question->kind == D_DESC_ELICIT_JUDGE)
                      ? "yes or no:\n"
                  : (_question->kind == D_DESC_ELICIT_PICK)
                      ? "the numbers or names of those that hold, with "
                        "spaces, or none:\n"
                  : (_question->kind == D_DESC_ELICIT_ONE)
                      ? "one number or name:\n"
                      : "the words:\n")) ) ? 1 : 0;
}

/**
 * @brief Writes one of what the form settled: its heading, then its text, which
 *        is measured first.
 *
 * @param[in] _call     the call.
 * @param[in] _form     the form.
 * @param[in] _heading  the heading's line.
 * @param[in] _what     d_desc_elicit_line, _corpus or _row.
 * @return 1 if written; 0 for an output that refused it; -1 for no memory.
 */
static
int
d_internal_desc_djin_settled(
    const struct dj_djin_call*   _call,
    const struct dj_desc_elicit* _form,
    const char*                  _heading,
    size_t                     (*_what)(const struct dj_desc_elicit*,
                                        char*,
                                        size_t)
)
{
    char         probe[1] = { 0 };
    const size_t length   = _what(_form,
                                  probe,
                                  sizeof(probe));
    char* const  text     = (char*)malloc(length + 2u);
    int          held     = 0;

    // no memory
    if (text == NULL)
    {
        return -1;
    }

    (void)_what(_form,
                text,
                length + 1u);

    // a line's end after the text, where it has none
    if ( (length == 0u) ||
         (text[length - 1u] != '\n') )
    {
        text[length]      = '\n';
        text[length + 1u] = '\0';
    }

    held = ( (d_internal_desc_djin_put(_call,
                                       _heading)) &&
             (d_internal_desc_djin_put(_call,
                                       text)) ) ? 1 : 0;
    free(text);

    return held;
}

/**
 * @brief Asks the form's questions until it has none left, then writes the
 *        word's lexicon line, its corpus lines and its review row.
 *
 * @param[in]     _call  the call.
 * @param[in,out] _form  the form.
 * @return D_CLI_EXIT_OK once written; D_CLI_EXIT_NO where the input ended
 *         first, said; D_CLI_EXIT_TROUBLE for an output that refused a
 *         write, no memory, or a form that could not go on, said.
 */
static
int
d_internal_desc_djin_ask_all(
    const struct dj_djin_call* _call,
    struct dj_desc_elicit*     _form
)
{
    struct dj_desc_elicit_question question = { 0 };
    char answer[D_INTERNAL_DESC_DJIN_ANSWER] = { 0 };
    char why[D_INTERNAL_DESC_DJIN_WHY]       = { 0 };
    int  next = d_desc_elicit_next(_form,
                                   &question);

    // each question, until the form has none
    while (next == 1)
    {
        int read = 0;

        if (d_internal_desc_djin_ask(_call,
                                     &question) == 0)
        {
            return D_CLI_EXIT_TROUBLE;
        }

        read = d_internal_desc_djin_answer(answer,
                                           sizeof(answer));

        // the input ended, or a blank line: the word left unsettled
        if (read == 0)
        {
            d_cli_report(_call->program,
                         D_CLI_SEVERITY_ERROR,
                         "desc form: the answers ended before the word was "
                         "settled");

            return D_CLI_EXIT_NO;
        }

        // an answer not taken: why, and the question again
        if ( (read < 0) ||
             (d_desc_elicit_answer(_form,
                                   answer,
                                   why,
                                   sizeof(why)) != 0) )
        {
            char line[D_INTERNAL_DESC_DJIN_WHY + 16u] = { 0 };

            (void)snprintf(line,
                           sizeof(line),
                           "not taken: %s\n",
                           (read < 0) ? "the answer is too long" : why);

            if (d_internal_desc_djin_put(_call,
                                         line) == 0)
            {
                return D_CLI_EXIT_TROUBLE;
            }
        }

        next = d_desc_elicit_next(_form,
                                  &question);
    }

    // a form that could not go on
    if (next < 0)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: the form could not check the word");

        return D_CLI_EXIT_TROUBLE;
    }

    return ( (d_internal_desc_djin_settled(_call,
                                           _form,
                                           "\n# lexicon\n",
                                           d_desc_elicit_line) == 1) &&
             (d_internal_desc_djin_settled(_call,
                                           _form,
                                           "# corpus\n",
                                           d_desc_elicit_corpus) == 1) &&
             (d_internal_desc_djin_settled(_call,
                                           _form,
                                           "# review\n",
                                           d_desc_elicit_row) == 1) )
        ? D_CLI_EXIT_OK
        : D_CLI_EXIT_TROUBLE;
}


//==============================================================================
// 3.  THE COMMAND
//==============================================================================

/**
 * @brief `form`'s define: its word, an operand, and its category, an option,
 *        both required.
 *
 * @param[in]     _program  the program; unused.
 * @param[in,out] _command  the command.
 * @return D_ARG_OK, or D_ARG_ERROR_OUT_OF_MEMORY where either was not added.
 */
static
int
d_internal_desc_djin_form_define(
    struct dj_cli_program* _program,
    struct dj_arg_command* _command
)
{
    struct dj_arg_option* const word     =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_WORD,
                                 "the word to ask about, as a lexicon "
                                 "spells it");
    struct dj_arg_option* const category =
        d_arg_command_add_option(_command,
                                 D_DESC_DJIN_CATEGORY,
                                 "the word's category: verb, noun, "
                                 "adjective or adverb");

    (void)_program;

    // both added
    if ( (word == NULL) ||
         (category == NULL) )
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    d_arg_option_set_required(word,
                              true);
    d_arg_option_set_required(category,
                              true);
    (void)d_arg_option_set_type_name(category,
                                     "CATEGORY");

    return D_ARG_OK;
}

/**
 * @brief `form`'s run: the word and its category from the parse, a session
 *        on English, a form on the word, and its questions asked.
 *
 * @param[in,out] _call  the call.
 * @return as d_internal_desc_djin_ask_all; D_CLI_EXIT_TROUBLE for a word or
 *         category it does not take, a build without English, or a session
 *         or form that could not be made, each said.
 */
static
int
d_internal_desc_djin_form_run(
    struct dj_djin_call* _call
)
{
    char     word[D_DESC_ELICIT_NAME]  = { 0 };
    char     named[D_DESC_ELICIT_NAME] = { 0 };
    char     why[D_INTERNAL_DESC_DJIN_WHY] = { 0 };
    unsigned category = 0u;

    // the word, and its category by name
    if ( (d_internal_desc_djin_value(_call->parsed,
                                     D_DESC_DJIN_WORD,
                                     word,
                                     sizeof(word)) == 0) ||
         (d_internal_desc_djin_value(_call->parsed,
                                     D_DESC_DJIN_CATEGORY,
                                     named,
                                     sizeof(named)) == 0) )
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: a word and its category, each shorter "
                     "than %u bytes",
                     (unsigned)D_DESC_ELICIT_NAME);

        return D_CLI_EXIT_TROUBLE;
    }

    category = d_internal_desc_djin_category(named);

    if (category == 0u)
    {
        d_cli_report(_call->program,
                     D_CLI_SEVERITY_ERROR,
                     "desc form: '%s' is not a category: verb, noun, "
                     "adjective or adverb",
                     named);

        return D_CLI_EXIT_TROUBLE;
    }

#if D_CFG_DESC_ENGLISH
    {
        struct dj_desc* const  session = d_desc_new(&dj_desc_en);
        struct dj_desc_elicit* form    = (session != NULL)
            ? d_desc_elicit_new(session,
                                dj_desc_en_elicit,
                                category,
                                word,
                                why,
                                sizeof(why))
            : NULL;
        int                    status  = D_CLI_EXIT_TROUBLE;

        // a session, and a form on the word
        if (form == NULL)
        {
            d_cli_report(_call->program,
                         D_CLI_SEVERITY_ERROR,
                         "desc form: %s",
                         (session == NULL) ? "no session on English"
                                           : why);
        }
        else
        {
            status = d_internal_desc_djin_ask_all(_call,
                                                  form);
        }

        d_desc_elicit_free(form);
        d_desc_free(session);

        return status;
    }
#else
    (void)why;
    d_cli_report(_call->program,
                 D_CLI_SEVERITY_ERROR,
                 "desc form: this build has no English to ask in "
                 "(D_CFG_DESC_ENGLISH)");

    return D_CLI_EXIT_TROUBLE;
#endif  // D_CFG_DESC_ENGLISH
}


//==============================================================================
// 4.  THE RECORD
//==============================================================================

// dj_internal_desc_djin_commands
//   constant: desc's commands.
static const struct dj_djin_command dj_internal_desc_djin_commands[] =
{
    D_DJIN_COMMAND(D_DESC_DJIN_FORM,
                   "ask about a word, and settle its lexicon line",
                   d_internal_desc_djin_form_define,
                   d_internal_desc_djin_form_run)
};

// dj_internal_desc_djin_record
//   variable: desc's record; its frame is set when it is asked for, since
// desc's frame is another unit's.
static struct dj_djin dj_internal_desc_djin_record =
    D_DJIN("desc",
           D_VERSION_STRING,
           "desc's natural language: its settings, and its word form",
           dj_internal_desc_djin_commands,
           sizeof(dj_internal_desc_djin_commands) /
               sizeof(dj_internal_desc_djin_commands[0]),
           NULL);

/*
d_desc_djin_record
  The static record, its frame desc's.
*/
const struct dj_djin*
d_desc_djin_record(void)
{
    dj_internal_desc_djin_record.settings = d_desc_djin();

    return &dj_internal_desc_djin_record;
}

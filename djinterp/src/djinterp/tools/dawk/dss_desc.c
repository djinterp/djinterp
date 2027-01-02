/*******************************************************************************
* djinterp [tools]                                                    dss_desc.c
*
*   A style sheet's rules said in English (dss_desc.h): the sheet's words read,
* and each rule told said as selectors, those of its kind's nodes with a test
* for each condition, and for where what must be so is not.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dss_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dss_desc.h"  // corresponding header

// std
#include <stdarg.h>  // va_list
#include <stdio.h>   // vsnprintf, snprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_language.h"  // d_desc_pack_*
#include "../../../../inc/djinterp/c/desc/desc_logic.h"     // d_desc_logic_say
#include "../../../../inc/djinterp/c/desc/desc_pack.h"      // dj_desc_pack
#include "./dss_desc_data.h"  // dj_internal_dss_tongues, _keys


/*
TABLE OF CONTENTS
=================
1.  TEXT
2.  A SHEET'S WORDS
3.  A FACT AS A TEST
4.  A RULE AS SELECTORS
5.  THE RECEIVER
6.  THE SHEET
*/


//==============================================================================
// 1.  TEXT
//==============================================================================

// dj_internal_dss_text
//   struct: a text that grows; none once memory is spent.
struct dj_internal_dss_text
{
    char*  data;   // the text, NUL-ended; NULL for none yet
    size_t size;   // its length
    size_t room;   // how many bytes data has
    int    spent;  // 1 once memory is
};

/**
 * @brief Adds to a text.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _add   what to add.
 * @param[in]     _size  its length.
 */
static void
d_internal_dss_text_add(
    struct dj_internal_dss_text* _text,
    const char*                  _add,
    size_t                       _size
)
{
    // room for it and the NUL
    if ( (!_text->spent) &&
         (_text->size + _size + 1u > _text->room) )
    {
        const size_t room = 2u * (_text->size + _size) + 64u;
        char* const  data = (char*)realloc(_text->data,
                                           room);

        _text->spent = (data == NULL);
        _text->data  = (data != NULL) ? data : _text->data;
        _text->room  = (data != NULL) ? room : _text->room;
    }

    // added, and ended
    if (!_text->spent)
    {
        memcpy(_text->data + _text->size,
               _add,
               _size);
        _text->size              += _size;
        _text->data[_text->size]  = '\0';
    }

    return;
}

/**
 * @brief Adds a string to a text.
 *
 * @param[in,out] _text  the text.
 * @param[in]     _add   the string.
 */
static void
d_internal_dss_text_put(
    struct dj_internal_dss_text* _text,
    const char*                  _add
)
{
    d_internal_dss_text_add(_text,
                            _add,
                            strlen(_add));

    return;
}

/**
 * @brief A text's bytes.
 *
 * @param[in] _text  the text.
 * @return the bytes, "" for none.
 */
static const char*
d_internal_dss_text_of(
    const struct dj_internal_dss_text* _text
)
{
    return (_text->data != NULL) ? _text->data : "";
}

/**
 * @brief Frees a text, and leaves it empty.
 *
 * @param[in,out] _text  the text.
 */
static void
d_internal_dss_text_free(
    struct dj_internal_dss_text* _text
)
{
    free(_text->data);
    memset(_text,
           0,
           sizeof(*_text));

    return;
}


//==============================================================================
// 2.  A SHEET'S WORDS
//==============================================================================

// dj_internal_dss_word
//   struct: a line of a sheet's words: a kind's nodes, or a fact's test.
struct dj_internal_dss_word
{
    const char* name;   // the kind's, or the fact's
    const char* of;     // the kind whose fact it is, or "" for each kind's
    const char* path;   // the way from the thing to the node tested, or ""
    const char* test;   // the test, or the kind's selector
    int         fact;   // 1 for a fact, 0 for a kind
    int         fails;  // 1 where it says when the fact is not so
    int         let;    // 1 where a rule's repair does not reach what it finds
};

struct dj_dss_words
{
    char*                        text;   // its own copy, cut into strings
    struct dj_internal_dss_word* words;  // its lines
    size_t                       count;  // how many
};

/**
 * @brief The next word of a line, NUL-ended, and the line after it.
 *
 * @param[in,out] _rest  the line; past the word and the white space after it.
 * @return the word, "" at the line's end.
 */
static char*
d_internal_dss_words_next(
    char** _rest
)
{
    char* const word = *_rest + strspn(*_rest,
                                       " \t");
    char*       end  = word + strcspn(word,
                                      " \t");

    // ended, where the line goes on
    if (*end != '\0')
    {
        *end++ = '\0';
        end   += strspn(end,
                        " \t");
    }

    *_rest = end;

    return word;
}

/**
 * @brief A line's end without its white space, and without its comment, a "#"
 *        at its start.
 *
 * @param[in,out] _line  the line, NUL-ended.
 * @return the line, from its first character that is no white space.
 */
static char*
d_internal_dss_words_trim(
    char* _line
)
{
    char*  start = _line + strspn(_line,
                                  " \t\r");
    size_t size  = strlen(start);

    // no white space at its end
    while ( (size > 0u) &&
            (strchr(" \t\r",
                    start[size - 1u]) != NULL) )
    {
        start[--size] = '\0';
    }

    // a comment: no line
    if (start[0] == '#')
    {
        start[0] = '\0';
    }

    return start;
}

/**
 * @brief A line read: "kind NAME : SELECTOR", or "fact NAME [of KIND] [fails]
 *        [unrepaired] : [PATH |] TEST".
 *
 * @param[in,out] _line  the line.
 * @param[out]    _word  what it says.
 * @return 1 for such a line, else 0.
 */
static int
d_internal_dss_words_line(
    char*                        _line,
    struct dj_internal_dss_word* _word
)
{
    const char* const what = d_internal_dss_words_next(&_line);
    const char*       next = NULL;
    char*             bar  = NULL;

    memset(_word,
           0,
           sizeof(*_word));
    _word->fact = (strcmp(what,
                          "fact") == 0);
    _word->name = d_internal_dss_words_next(&_line);
    _word->of   = "";
    _word->path = "";
    next        = d_internal_dss_words_next(&_line);

    // the kind whose fact it is
    if ( (_word->fact) &&
         (strcmp(next,
                 "of") == 0) )
    {
        _word->of = d_internal_dss_words_next(&_line);
        next      = d_internal_dss_words_next(&_line);
    }

    // where it is not so
    if ( (_word->fact) &&
         (strcmp(next,
                 "fails") == 0) )
    {
        _word->fails = 1;
        next         = d_internal_dss_words_next(&_line);
    }

    // where a repair does not reach
    if ( (_word->fact) &&
         (strcmp(next,
                 "unrepaired") == 0) )
    {
        _word->let = 1;
        next       = d_internal_dss_words_next(&_line);
    }

    // a way to the node tested, before a "|" alone
    bar = _word->fact ? strstr(_line,
                               " |") : NULL;

    if (bar != NULL)
    {
        *bar        = '\0';
        _word->path = _line;
        _line       = bar + 2 + strspn(bar + 2,
                                       " \t");
    }

    _word->test = _line;

    return ( ( (_word->fact) ||
               (strcmp(what,
                       "kind") == 0) )  &&
             (_word->name[0] != '\0')   &&
             (strcmp(next,
                     ":") == 0) ) ? 1 : 0;
}

/*
d_dss_words_new
  A copy of the text, cut at its lines' ends, each line but a comment's or an
empty one's read into a word.
*/
struct dj_dss_words*
d_dss_words_new(
    const char* _text,
    size_t      _size,
    char*       _why,
    size_t      _capacity
)
{
    struct dj_dss_words* w      = (struct dj_dss_words*)malloc(sizeof(*w));
    unsigned             number = 0u;
    char*                line   = NULL;
    size_t               lines  = 1u;

    // how many lines, the most it can have
    for (size_t i = 0; i < _size; ++i)
    {
        lines += (_text[i] == '\n');
    }

    // room for the copy and the words
    if (w != NULL)
    {
        w->text  = (char*)malloc(_size + 1u);
        w->words = (struct dj_internal_dss_word*)malloc(lines *
                                                        sizeof(*w->words));
        w->count = 0u;
    }

    // no memory
    if ( (w == NULL)        ||
         (w->text == NULL)  ||
         (w->words == NULL) )
    {
        d_dss_words_free(w);
        (void)snprintf(_why,
                       _capacity,
                       "no memory");

        return NULL;
    }

    memcpy(w->text,
           _text,
           _size);
    w->text[_size] = '\0';
    line           = w->text;

    // each line
    while (line != NULL)
    {
        char* const end = strchr(line,
                                 '\n');

        ++number;

        // cut from the next
        if (end != NULL)
        {
            *end = '\0';
        }

        line = d_internal_dss_words_trim(line);

        // one that says nothing the sheet reads
        if ( (line[0] != '\0') &&
             (!d_internal_dss_words_line(line,
                                         &w->words[w->count++])) )
        {
            (void)snprintf(_why,
                           _capacity,
                           "line %u: \"kind NAME : SELECTOR\", or \"fact NAME "
                           "[of KIND] [fails] [unrepaired] : [PATH |] TEST\"",
                           number);
            d_dss_words_free(w);

            return NULL;
        }

        line = (end != NULL) ? end + 1 : NULL;
    }

    return w;
}

/*
d_dss_words_free
  The copy, the words and itself.
*/
void
d_dss_words_free(
    struct dj_dss_words* _words
)
{
    // each part of it
    if (_words != NULL)
    {
        free(_words->text);
        free(_words->words);
    }

    free(_words);

    return;
}

/**
 * @brief The next line that says what a line does, a fact told, or a kind's
 *        nodes, in more than one way.
 *
 * @param[in] _words  the words.
 * @param[in] _word   the line.
 * @return the next of its name, its kind and its sense, or NULL for no more.
 */
static const struct dj_internal_dss_word*
d_internal_dss_words_more(
    const struct dj_dss_words*         _words,
    const struct dj_internal_dss_word* _word
)
{
    // each line after it
    for (const struct dj_internal_dss_word* w = _word + 1;
         w < _words->words + _words->count;
         ++w)
    {
        // of the same
        if ( (w->fact == _word->fact)    &&
             (w->fails == _word->fails)  &&
             (strcmp(w->name,
                     _word->name) == 0)  &&
             (strcmp(w->of,
                     _word->of) == 0) )
        {
            return w;
        }
    }

    return NULL;
}

/**
 * @brief A kind's selector, or a fact's test for a kind's things: the first
 *        line of it that is the kind's own or each kind's.
 *
 * @param[in] _words  the words.
 * @param[in] _fact   1 for a fact, 0 for a kind.
 * @param[in] _name   its name.
 * @param[in] _of     the kind whose fact it is; "" for a kind.
 * @param[in] _fails  1 for the line that says where the fact is not so.
 * @return the line, or NULL for none.
 */
static const struct dj_internal_dss_word*
d_internal_dss_words_find(
    const struct dj_dss_words* _words,
    int                        _fact,
    const char*                _name,
    const char*                _of,
    int                        _fails
)
{
    // each line
    for (size_t i = 0; i < _words->count; ++i)
    {
        const struct dj_internal_dss_word* w = &_words->words[i];

        // this one's
        if ( (w->fact == _fact)    &&
             (w->fails == _fails)  &&
             (strcmp(w->name,
                     _name) == 0)  &&
             ( (w->of[0] == '\0') ||
               (strcmp(w->of,
                       _of) == 0) ) )
        {
            return w;
        }
    }

    return NULL;
}


//==============================================================================
// 3.  A FACT AS A TEST
//==============================================================================

// dj_internal_dss_saying
//   struct: what saying a rule needs: the session, the words, the kind the rule
// is of, where the selectors a repair does not reach go, and why it is not
// said.
struct dj_internal_dss_saying
{
    struct dj_desc*              session;  // the session
    const struct dj_dss_words*   words;    // the sheet's words
    const char*                  kind;     // the rule's kind
    struct dj_internal_dss_text* let;      // those a repair does not reach, or
                                           // NULL where the rule has none
    const char*                  key;      // the message that says why it is
                                           // not said
    char                         what[64]; // of what, or ""
};

/**
 * @brief A term's head, or a symbol's own name; "" for neither.
 *
 * @param[in] _s     the saying.
 * @param[in] _term  the term, or NULL.
 * @return the name.
 */
static const char*
d_internal_dss_say_name(
    const struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*           _term
)
{
    const struct dj_desc_term* head =
        ( (_term != NULL) &&
          (_term->kind == D_DESC_TERM_LIST) ) ? d_desc_term_item(_term,
                                                                 0)
                                              : _term;

    return ( (head != NULL) &&
             (head->kind == D_DESC_TERM_SYMBOL) )
               ? d_desc_symbol_text(_s->session,
                                    head->symbol)
               : "";
}

/**
 * @brief Keeps why a rule is not said, the first reason there is.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _key   the pack's message.
 * @param[in]     _what  what it is said of.
 * @return 0.
 */
static int
d_internal_dss_say_bad(
    struct dj_internal_dss_saying* _s,
    const char*                    _key,
    const char*                    _what
)
{
    // the first
    if (_s->what[0] == '\0')
    {
        _s->key = _key;
        (void)snprintf(_s->what,
                       sizeof(_s->what),
                       "%s",
                       _what);
    }

    return 0;
}

/**
 * @brief An argument as a selector has it: a text in quotes, or a number with
 *        how it stands, ">100", "=2".
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _term  the argument.
 * @param[in,out] _out   the selector.
 * @return 1, or 0 for an argument no selector has.
 */
static int
d_internal_dss_say_value(
    struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*     _term,
    struct dj_internal_dss_text*   _out
)
{
    const struct dj_desc_term* number = _term;
    char                       text[64] = { 0 };

    // a text, its quotes about it
    if ( (_term != NULL) &&
         (_term->kind == D_DESC_TERM_TEXT) )
    {
        d_internal_dss_text_put(_out,
                                "\"");
        d_internal_dss_text_put(_out,
                                d_desc_symbol_text(_s->session,
                                                   _term->symbol));
        d_internal_dss_text_put(_out,
                                "\"");

        return 1;
    }

    // how it stands to a number: more than, at least
    if (strcmp(d_internal_dss_say_name(_s,
                                       _term),
               "rel") == 0)
    {
        d_internal_dss_text_put(_out,
                                d_internal_dss_say_name(
                                    _s,
                                    d_desc_term_item(_term,
                                                     1)));
        number = d_desc_term_item(_term,
                                  2);
    }
    else
    {
        d_internal_dss_text_put(_out,
                                "=");
    }

    // the number itself
    if ( (number == NULL) ||
         (number->kind != D_DESC_TERM_NUMBER) )
    {
        return d_internal_dss_say_bad(_s,
                                      "no-words",
                                      d_internal_dss_say_name(_s,
                                                              _term));
    }

    (void)d_desc_term_write(_s->session,
                            number,
                            text,
                            sizeof(text));
    d_internal_dss_text_put(_out,
                            text);

    return 1;
}

/**
 * @brief The next "$N" in a test, N a digit; not the "$=" a selector ends a
 *        value with.
 *
 * @param[in] _test  the test.
 * @return where it is, or NULL for no more.
 */
static const char*
d_internal_dss_say_hole(
    const char* _test
)
{
    const char* at = strchr(_test,
                            '$');

    // each "$" that is no argument's
    while ( (at != NULL) &&
            ( (at[1] < '1') ||
              (at[1] > '9') ) )
    {
        at = strchr(at + 1,
                    '$');
    }

    return at;
}

/**
 * @brief Whether a selector is a list: a comma in it outside its parentheses,
 *        its brackets and its texts.
 *
 * @param[in] _selector  the selector.
 * @return 1 when it is, else 0.
 */
static int
d_internal_dss_say_listed(
    const char* _selector
)
{
    int depth  = 0;
    int quoted = 0;

    // each character, to a comma of its own
    for (; *_selector != '\0'; ++_selector)
    {
        quoted ^= (*_selector == '"');
        depth  += ( (!quoted) &&
                    ( (*_selector == '(') ||
                      (*_selector == '[') ) );
        depth  -= ( (!quoted) &&
                    ( (*_selector == ')') ||
                      (*_selector == ']') ) );

        // between two of it
        if ( (!quoted)     &&
             (depth == 0)  &&
             (*_selector == ',') )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief A test with its fact's arguments in it, each "$N" the fact's Nth.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _test  the test.
 * @param[in]     _fact  the fact.
 * @param[in,out] _out   the selector.
 * @return 1, or 0 for an argument no selector has.
 */
static int
d_internal_dss_say_filled(
    struct dj_internal_dss_saying* _s,
    const char*                    _test,
    const struct dj_desc_term*     _fact,
    struct dj_internal_dss_text*   _out
)
{
    // each "$N" in it, and what is before it
    for (const char* at = d_internal_dss_say_hole(_test);
         at != NULL;
         at = d_internal_dss_say_hole(_test))
    {
        d_internal_dss_text_add(_out,
                                _test,
                                (size_t)(at - _test));
        _test = at + 2;

        // an argument no selector has
        if (!d_internal_dss_say_value(_s,
                                      d_desc_term_item(_fact,
                                                       (size_t)(at[1] - '0')),
                                      _out))
        {
            return 0;
        }
    }

    d_internal_dss_text_put(_out,
                            _test);

    return 1;
}

/**
 * @brief A fact's line as a selector's test: what is tested, or not, of its
 *        node; of several facts of the line, each where all are to hold, else
 *        one of them, as :is() has it.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _word  the line.
 * @param[in]     _fact  the fact, or several of it, (or F ...), (and F ...).
 * @param[in]     _not   1 for where the test does not hold.
 * @param[in,out] _out   the selector.
 * @return 1, or 0 for an argument no selector has.
 */
static int
d_internal_dss_say_test(
    struct dj_internal_dss_saying*     _s,
    const struct dj_internal_dss_word* _word,
    const struct dj_desc_term*         _fact,
    int                                _not,
    struct dj_internal_dss_text*       _out
)
{
    const char* const           name  = d_internal_dss_say_name(_s,
                                                                _fact);
    const int                   some  = (strcmp(name,
                                                "or") == 0);
    const int                   many  = ( (some) ||
                                          (strcmp(name,
                                                  "and") == 0) );
    struct dj_internal_dss_text each  = { NULL, 0u, 0u, 0 };
    const char*                 test  = NULL;
    int                         comma = 0;
    int                         ok    = 1;

    // each fact's
    for (size_t i = many ? 1u : 0u;
         i < (many ? (size_t)_fact->count : 1u);
         ++i)
    {
        d_internal_dss_text_put(&each,
                                ( (some) &&
                                  (i > 1u) ) ? ", " : "");
        ok &= d_internal_dss_say_filled(_s,
                                        _word->test,
                                        many ? _fact->items[i] : _fact,
                                        &each);
    }

    test  = d_internal_dss_text_of(&each);
    comma = d_internal_dss_say_listed(test);
    d_internal_dss_text_put(_out,
                            _not    ? ":not("
                            : comma ? ":is("
                                    : "");
    d_internal_dss_text_put(_out,
                            ( (_not) &&
                              (test[0] == '\0') ) ? "*" : test);
    d_internal_dss_text_put(_out,
                            ( (_not) ||
                              (comma) ) ? ")" : "");
    _out->spent |= each.spent;
    d_internal_dss_text_free(&each);

    return ok;
}

/**
 * @brief Whether a fact is of what the rule is of, (the K), which its test is
 *        made on; else why, "if a function is static, every macro must ...".
 *
 * @param[in,out] _s     the saying: the rule's kind.
 * @param[in]     _fact  the fact.
 * @return 1 when it is, else 0.
 */
static int
d_internal_dss_say_same(
    struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*     _fact
)
{
    const struct dj_desc_term* of   = d_desc_term_item(_fact,
                                                       1);
    const char* const          kind = d_internal_dss_say_name(
        _s,
        d_desc_term_item(of,
                         1));

    // of it, or of nothing at all
    return ( (of == NULL) ||
             ( (strcmp(d_internal_dss_say_name(_s,
                                               of),
                       "the") == 0) &&
               (strcmp(kind,
                       _s->kind) == 0) ) )
               ? 1
               : d_internal_dss_say_bad(_s,
                                        "no-other",
                                        kind);
}

/**
 * @brief The line that says a fact so, or not so, and whether its test is to
 *        hold: its own for that, else the other's, not so.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _fact  the fact, or several of one name.
 * @param[in]     _not   1 for where it is not so.
 * @param[out]    _swap  1 where the line's test is not to hold.
 * @return the line, or NULL for a fact no line says.
 */
static const struct dj_internal_dss_word*
d_internal_dss_say_line(
    struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*     _fact,
    int                            _not,
    int*                           _swap
)
{
    const char*                        name = d_internal_dss_say_name(_s,
                                                                      _fact);
    const struct dj_internal_dss_word* word = NULL;
    const int                          many = ( (strcmp(name,
                                                        "or") == 0) ||
                                                (strcmp(name,
                                                        "and") == 0) );

    // several: the name they have
    name = many ? d_internal_dss_say_name(_s,
                                          _fact->items[1]) : name;

    // each, or it alone, for one of another thing
    for (size_t i = 1; i < (many ? (size_t)_fact->count : 2u); ++i)
    {
        if (!d_internal_dss_say_same(_s,
                                     many ? _fact->items[i] : _fact))
        {
            return NULL;
        }
    }

    word   = d_internal_dss_words_find(_s->words,
                                       1,
                                       name,
                                       _s->kind,
                                       _not);
    *_swap = (word == NULL);

    // said by where it is the other way
    if (word == NULL)
    {
        word = d_internal_dss_words_find(_s->words,
                                         1,
                                         name,
                                         _s->kind,
                                         !_not);
    }

    // no line of it
    if (word == NULL)
    {
        (void)d_internal_dss_say_bad(_s,
                                     "no-words",
                                     name);
    }

    return word;
}

/**
 * @brief A fact as what a node's selector has after it, in each way its words
 *        tell it: one of them, :is(A, B); or, where they tell the other, none
 *        of them, :not(A):not(B). A way that is of a node by it is that there
 *        is one, :has(PATH TEST).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _word  the first line that tells it.
 * @param[in]     _fact  the fact.
 * @param[in]     _not   1 where the lines tell the other.
 * @param[in,out] _out   the selector.
 * @return 1, or 0 for an argument its lines cannot have.
 */
static int
d_internal_dss_say_ways(
    struct dj_internal_dss_saying*     _s,
    const struct dj_internal_dss_word* _word,
    const struct dj_desc_term*         _fact,
    int                                _not,
    struct dj_internal_dss_text*       _out
)
{
    const int one = ( (!_not) &&
                      (d_internal_dss_words_more(_s->words,
                                                 _word) != NULL) );
    int       ok  = 1;

    d_internal_dss_text_put(_out,
                            one ? ":is(" : "");

    // each way
    for (const struct dj_internal_dss_word* w = _word;
         ( (ok) &&
           (w != NULL) );
         w = d_internal_dss_words_more(_s->words,
                                       w))
    {
        const int by = (w->path[0] != '\0');

        d_internal_dss_text_put(_out,
                                ( (one) &&
                                  (w != _word) ) ? ", " : "");
        d_internal_dss_text_put(_out,
                                !by    ? ""
                                : _not ? ":not(:has("
                                       : ":has(");
        d_internal_dss_text_put(_out,
                                w->path);
        ok = d_internal_dss_say_test(_s,
                                     w,
                                     _fact,
                                     ( (_not) &&
                                       (!by) ),
                                     _out);
        d_internal_dss_text_put(_out,
                                !by    ? ""
                                : _not ? "))"
                                       : ")");
    }

    d_internal_dss_text_put(_out,
                            one ? ")" : "");

    return ok;
}

/**
 * @brief A condition as what a node's selector has after it: (not P), (and P
 *        Q), (or P Q), or a fact.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _cond  the condition.
 * @param[in]     _not   1 for where it is not so.
 * @param[in,out] _out   the selector.
 * @return 1, or 0 for one no words say.
 */
static int
d_internal_dss_say_cond(
    struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*     _cond,
    int                            _not,
    struct dj_internal_dss_text*   _out
)
{
    const char* const                  name = d_internal_dss_say_name(_s,
                                                                      _cond);
    const int                          both = (strcmp(name,
                                                      "and") == 0);
    const int                          some = (strcmp(name,
                                                      "or") == 0);
    const struct dj_internal_dss_word* word = NULL;
    int                                swap = 0;
    int                                ok   = 1;

    // that it is not so
    if (strcmp(name,
               "not") == 0)
    {
        return d_internal_dss_say_cond(_s,
                                       d_desc_term_item(_cond,
                                                        1),
                                       !_not,
                                       _out);
    }

    // each of several, one after another where every one is to hold, else one
    // of them, as :is() has it
    if ( (both) ||
         (some) )
    {
        const int one = (both == _not);

        d_internal_dss_text_put(_out,
                                one ? ":is(" : "");

        // each
        for (size_t i = 1; i < _cond->count; ++i)
        {
            d_internal_dss_text_put(_out,
                                    ( (one) &&
                                      (i > 1u) ) ? ", " : "");
            ok &= d_internal_dss_say_cond(_s,
                                          _cond->items[i],
                                          _not,
                                          _out);
        }

        d_internal_dss_text_put(_out,
                                one ? ")" : "");

        return ok;
    }

    word = d_internal_dss_say_line(_s,
                                   _cond,
                                   _not,
                                   &swap);

    return (word != NULL) ? d_internal_dss_say_ways(_s,
                                                    word,
                                                    _cond,
                                                    swap,
                                                    _out)
                          : 0;
}


//==============================================================================
// 4.  A RULE AS SELECTORS
//==============================================================================

/**
 * @brief What a rule's conditions are as what a node's selector has after it:
 *        those of its kind's "that", then when and unless.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _rule  the rule, (rule Q FORCE P COND ...).
 * @param[in,out] _out   the conditions.
 * @return 1, or 0 for one a sheet does not have, or no words say.
 */
static int
d_internal_dss_say_conds(
    struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*     _rule,
    struct dj_internal_dss_text*   _out
)
{
    const struct dj_desc_term* that = d_desc_term_item(_rule->items[1],
                                                       2);
    int                        ok   = 1;

    // what each of the kind is one of
    if (that != NULL)
    {
        ok = d_internal_dss_say_cond(_s,
                                     d_desc_term_item(that,
                                                      1),
                                     0,
                                     _out);
    }

    // each condition
    for (size_t i = 4;
         ( (ok) &&
           (i < _rule->count) );
         ++i)
    {
        const char* const tag    = d_internal_dss_say_name(_s,
                                                           _rule->items[i]);
        const int         unless = (strcmp(tag,
                                           "unless") == 0);

        // a time: a file has none
        if ( (!unless) &&
             (strcmp(tag,
                     "when") != 0) )
        {
            return d_internal_dss_say_bad(_s,
                                          "no-time",
                                          tag);
        }

        ok = d_internal_dss_say_cond(_s,
                                     d_desc_term_item(_rule->items[i],
                                                      1),
                                     unless,
                                     _out);
    }

    return ok;
}

/**
 * @brief Whether a rule's fact is several of more than one name, "must be void
 *        or static", which no one line tells.
 *
 * @param[in] _s     the saying.
 * @param[in] _fact  the fact.
 * @return 1 when it is, else 0.
 */
static int
d_internal_dss_say_unlike(
    const struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*           _fact
)
{
    const char* const name = d_internal_dss_say_name(_s,
                                                     _fact);
    const int         many = ( (strcmp(name,
                                       "or") == 0) ||
                               (strcmp(name,
                                       "and") == 0) );

    // each but the first
    for (size_t i = 2; ( (many) && (i < _fact->count) ); ++i)
    {
        if (strcmp(d_internal_dss_say_name(_s,
                                           _fact->items[i]),
                   d_internal_dss_say_name(_s,
                                           _fact->items[1])) != 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief What breaks a rule in one of the ways its kind is told: a selector for
 *        each way its fact is told, of the node that way tests; or one of the
 *        kind's node, where its fact is several, or is told so by several ways
 *        and must be so. A way a repair does not reach goes with the others
 *        like it, where the rule has a repair.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _rule  the rule.
 * @param[in]     _node  the kind's node with the rule's conditions.
 * @param[in]     _must  1 for what must be so, 0 for what may not be.
 * @param[in,out] _out   the selectors.
 * @return 1, or 0 for a fact no selector says, why in _s.
 */
static int
d_internal_dss_say_broken(
    struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*     _rule,
    const char*                    _node,
    int                            _must,
    struct dj_internal_dss_text*   _out
)
{
    const struct dj_desc_term* const   what   = _rule->items[3];
    const int                          unlike = d_internal_dss_say_unlike(_s,
                                                                          what);
    int                                swap   = 0;
    const struct dj_internal_dss_word* fact   = unlike ? NULL
        : d_internal_dss_say_line(_s,
                                  what,
                                  _must,
                                  &swap);
    int                                ok     = ( (unlike) ||
                                                  (fact != NULL) );

    // one selector, of the node itself
    if ( (unlike) ||
         ( (ok)    &&
           (swap)  &&
           (d_internal_dss_words_more(_s->words,
                                      fact) != NULL) ) )
    {
        d_internal_dss_text_put(_out,
                                (_out->size != 0u) ? ",\n" : "");
        d_internal_dss_text_put(_out,
                                _node);

        return d_internal_dss_say_cond(_s,
                                       what,
                                       _must,
                                       _out);
    }

    // each way it is told
    for (const struct dj_internal_dss_word* f = fact;
         ( (ok) &&
           (f != NULL) );
         f = d_internal_dss_words_more(_s->words,
                                       f))
    {
        struct dj_internal_dss_text* const out =
            ( (f->let) &&
              (_s->let != NULL) ) ? _s->let : _out;

        d_internal_dss_text_put(out,
                                (out->size != 0u) ? ",\n" : "");
        d_internal_dss_text_put(out,
                                _node);
        d_internal_dss_text_put(out,
                                (f->path[0] != '\0') ? " " : "");
        d_internal_dss_text_put(out,
                                f->path);
        ok = d_internal_dss_say_test(_s,
                                     f,
                                     what,
                                     swap,
                                     out);
    }

    return ok;
}

/**
 * @brief A rule as a sheet's selectors, each match of which breaks it: its
 *        kind's nodes, its conditions, and what must be so not so, or what may
 *        not be, so.
 *
 * @param[in,out] _s     the saying: the kind.
 * @param[in]     _rule  the rule.
 * @param[in,out] _out   the selectors, a comma and a line's end between.
 * @return 1, or 0 for a rule no selector says, why in _s.
 */
static int
d_internal_dss_say_rule(
    struct dj_internal_dss_saying* _s,
    const struct dj_desc_term*     _rule,
    struct dj_internal_dss_text*   _out
)
{
    const char* const                  force = d_internal_dss_say_name(
        _s,
        d_desc_term_item(_rule,
                         2));
    const struct dj_internal_dss_word* kind  = NULL;
    int                                ok    = 1;

    // what may be breaks nothing
    if (strcmp(force,
               "may") == 0)
    {
        return d_internal_dss_say_bad(_s,
                                      "no-may",
                                      force);
    }

    _s->kind = d_internal_dss_say_name(_s,
                                       d_desc_term_item(_rule->items[1],
                                                        1));
    kind     = d_internal_dss_words_find(_s->words,
                                         0,
                                         _s->kind,
                                         "",
                                         0);

    // a kind with no nodes
    if (kind == NULL)
    {
        return d_internal_dss_say_bad(_s,
                                      "no-words",
                                      _s->kind);
    }

    // each of the kind's nodes, with the rule's conditions
    for (const struct dj_internal_dss_word* k = kind;
         ( (ok) &&
           (k != NULL) );
         k = d_internal_dss_words_more(_s->words,
                                       k))
    {
        struct dj_internal_dss_text node = { NULL, 0u, 0u, 0 };

        d_internal_dss_text_put(&node,
                                k->test);
        ok = ( (d_internal_dss_say_conds(_s,
                                         _rule,
                                         &node)) &&
               (d_internal_dss_say_broken(_s,
                                          _rule,
                                          d_internal_dss_text_of(&node),
                                          (strcmp(force,
                                                  "must") == 0),
                                          _out)) );
        _out->spent |= node.spent;
        d_internal_dss_text_free(&node);
    }

    return ok;
}


//==============================================================================
// 5.  THE RECEIVER
//==============================================================================

struct dj_dss_desc
{
    struct dj_desc_receiver     receiver;     // hears its rules
    struct dj_desc*             session;      // the session
    struct dj_desc_pack*        pack;         // what its sentences mean
    const struct dj_dss_words*  words;        // what they are in the tree
    struct dj_internal_dss_text text;         // the sheet's
    size_t                      count;        // how many rules it has
    char                        severity[16]; // those told now are reported so
    char                        repair[96];   // and mended so, or ""
    struct dj_desc_report       report;       // how a sentence told read
    struct dj_desc_reply        reply;        // what was said back
};

/**
 * @brief A text as a string of a sheet has it: a backslash before each quote
 *        and each backslash.
 *
 * @param[in,out] _out   the sheet's text.
 * @param[in]     _text  the text.
 */
static void
d_internal_dss_desc_quoted(
    struct dj_internal_dss_text* _out,
    const char*                  _text
)
{
    d_internal_dss_text_put(_out,
                            "\"");

    // each character
    for (; *_text != '\0'; ++_text)
    {
        d_internal_dss_text_put(_out,
                                ( (*_text == '"') ||
                                  (*_text == '\\') ) ? "\\" : "");
        d_internal_dss_text_add(_out,
                                _text,
                                1u);
    }

    d_internal_dss_text_put(_out,
                            "\"");

    return;
}

/**
 * @brief Selectors added to the sheet as a rule of it, with what is said of a
 *        match, how it is reported, and how it is mended.
 *
 * @param[in,out] _d          the sheet: the severity.
 * @param[in]     _selectors  the selectors; "" adds nothing.
 * @param[in]     _said       what is said of a match.
 * @param[in]     _repair     the repair, or "" for none.
 */
static void
d_internal_dss_desc_block(
    struct dj_dss_desc* _d,
    const char*         _selectors,
    const char*         _said,
    const char*         _repair
)
{
    // no selectors: no rule
    if (_selectors[0] == '\0')
    {
        return;
    }

    d_internal_dss_text_put(&_d->text,
                            _selectors);
    d_internal_dss_text_put(&_d->text,
                            " {\n    violation: ");
    d_internal_dss_desc_quoted(&_d->text,
                               _said);
    d_internal_dss_text_put(&_d->text,
                            ";\n    severity:  ");
    d_internal_dss_text_put(&_d->text,
                            _d->severity);
    d_internal_dss_text_put(&_d->text,
                            (_repair[0] != '\0') ? ";\n    repair:    " : "");
    d_internal_dss_text_put(&_d->text,
                            _repair);
    d_internal_dss_text_put(&_d->text,
                            ";\n}\n");

    return;
}

/**
 * @brief A rule added to the sheet: its sentence, its selectors, and what is
 *        said of a match, the sentence without its conditions.
 *
 * @param[in,out] _d          the sheet.
 * @param[in]     _rule       the rule.
 * @param[in]     _selectors  its selectors, those its repair reaches, or ""
 *                            for none.
 * @param[in]     _let        those its repair does not reach, or "".
 * @return D_DESC_OK, or D_DESC_NO_MEMORY.
 */
static int
d_internal_dss_desc_add(
    struct dj_dss_desc*        _d,
    const struct dj_desc_term* _rule,
    const char*                _selectors,
    const char*                _let
)
{
    const struct dj_desc_term* bare = d_desc_term_list(_d->session,
                                                       _rule->items,
                                                       4u);
    char                       said[D_DESC_REPORT_TEXT] = { 0 };

    said[0] = '\0';
    (void)d_desc_logic_say(_d->session,
                           _d->receiver.logic,
                           _rule,
                           NULL,
                           said,
                           sizeof(said));
    d_internal_dss_text_put(&_d->text,
                            "#  ");
    d_internal_dss_text_put(&_d->text,
                            said);
    d_internal_dss_text_put(&_d->text,
                            "\n");
    (void)d_desc_logic_say(_d->session,
                           _d->receiver.logic,
                           bare,
                           NULL,
                           said,
                           sizeof(said));
    d_internal_dss_desc_block(_d,
                              _selectors,
                              said,
                              _d->repair);
    d_internal_dss_desc_block(_d,
                              _let,
                              said,
                              "");
    ++_d->count;

    return _d->text.spent ? D_DESC_NO_MEMORY : D_DESC_OK;
}

/**
 * @brief Why a sentence is no rule of the sheet: the pack's message, its "%s"
 *        filled by what it is of.
 *
 * @param[in]     _d         the sheet: its pack.
 * @param[in]     _key       the message's key.
 * @param[in]     _what      what it is of.
 * @param[out]    _why       the message.
 * @param[in]     _capacity  _why's size in bytes.
 */
static void
d_internal_dss_desc_why(
    const struct dj_dss_desc* _d,
    const char*               _key,
    const char*               _what,
    char*                     _why,
    size_t                    _capacity
)
{
    const char* const said = d_desc_pack_say(_d->pack,
                                             _key);
    const char* const text = (said != NULL) ? said : "%s";
    const char* const at   = strstr(text,
                                    "%s");

    (void)snprintf(_why,
                   _capacity,
                   "%.*s%s%s",
                   (int)((at != NULL) ? (size_t)(at - text) : strlen(text)),
                   text,
                   (at != NULL) ? _what : "",
                   (at != NULL) ? at + 2 : "");

    return;
}

/*
d_internal_dss_desc_accept
  A rule as selectors, added when it is told and not only asked of; the reply,
the rule as the sheet has it, one sentence. Anything else is refused by the
pack's "not-rule".
*/
static int
d_internal_dss_desc_accept(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_dss_desc* const     d         =
        (struct dj_dss_desc*)_context;
    struct dj_internal_dss_text   selectors = { NULL, 0u, 0u, 0 };
    struct dj_internal_dss_text   let       = { NULL, 0u, 0u, 0 };
    struct dj_internal_dss_saying s = { 0 };
    int                           status    = D_DESC_REFUSED;

    memset(&s,
           0,
           sizeof(s));
    s.session = _session;
    s.words   = d->words;
    s.kind    = "";
    s.let     = (d->repair[0] != '\0') ? &let : NULL;
    s.key     = "not-rule";

    // a rule, as selectors
    if ( (strcmp(d_internal_dss_say_name(&s,
                                         _meaning),
                 "rule") == 0)    &&
         (_meaning->count >= 4u)  &&
         (d_internal_dss_say_rule(&s,
                                  _meaning,
                                  &selectors)) )
    {
        status = _dry ? D_DESC_OK
                      : d_internal_dss_desc_add(
                            d,
                            _meaning,
                            d_internal_dss_text_of(&selectors),
                            d_internal_dss_text_of(&let));
        _reply->say[0] = d_desc_logic_meaning(_session,
                                              d->receiver.logic,
                                              _meaning);
        _reply->count  = (_reply->say[0] != NULL) ? 1u : 0u;
    }
    else
    {
        d_internal_dss_desc_why(d,
                                s.key,
                                s.what,
                                _reply->why,
                                sizeof(_reply->why));
    }

    d_internal_dss_text_free(&selectors);
    d_internal_dss_text_free(&let);

    return status;
}


//==============================================================================
// 6.  THE SHEET
//==============================================================================

/**
 * @brief The pack's lines in a language, by its tag, else by its primary
 *        subtag's: "en-GB" has "en"'s.
 *
 * @param[in] _tag  the language's tag.
 * @return the lines, NULL-ended, or NULL for a language it is not in.
 */
static const char* const*
d_internal_dss_desc_lines(
    const char* _tag
)
{
    const char* const* primary = NULL;

    // each language's
    for (const struct dj_internal_dss_tongue* t = dj_internal_dss_tongues;
         t->tag != NULL;
         ++t)
    {
        const size_t size = strlen(t->tag);

        // its own
        if (strcmp(t->tag,
                   _tag) == 0)
        {
            return t->pack;
        }

        primary = ( (strncmp(t->tag,
                             _tag,
                             size) == 0) &&
                    (_tag[size] == '-') ) ? t->pack : primary;
    }

    return primary;
}

/**
 * @brief The sheet's pack in its session's language, loaded as the program's
 *        own (compiled in, made by desc_gen from the files desc's gates hold to
 *        their specs), or shared with a sheet's made before.
 *
 * @param[in,out] _d  the sheet: its session; its pack is set.
 * @return D_DESC_OK, or why not.
 */
static int
d_internal_dss_desc_load(
    struct dj_dss_desc* _d
)
{
    const char* const*          line   = d_internal_dss_desc_lines(
        d_desc_language(_d->session)->tag);
    struct dj_internal_dss_text text   = { NULL, 0u, 0u, 0 };
    int                         status = D_DESC_REFUSED;

    // each line of it, joined
    while ( (line != NULL) &&
            (*line != NULL) )
    {
        d_internal_dss_text_put(&text,
                                *line++);
        d_internal_dss_text_put(&text,
                                "\n");
    }

    // there is one, and memory for it
    if ( (text.size != 0u) &&
         (!text.spent) )
    {
        status = d_desc_pack_load(_d->session,
                                  text.data,
                                  text.size,
                                  D_DESC_PACK_TRUSTED,
                                  NULL,
                                  &_d->pack,
                                  NULL,
                                  0u);
    }

    d_internal_dss_text_free(&text);

    return status;
}

/*
d_dss_desc_new
  A sheet with no rules, its receiver the pack's domain's, given the logic forms
of its logic part.
*/
struct dj_dss_desc*
d_dss_desc_new(
    struct dj_desc*            _session,
    const struct dj_dss_words* _words
)
{
    struct dj_dss_desc* const d =
        ( (_session != NULL) &&
          (_words != NULL) ) ? (struct dj_dss_desc*)malloc(sizeof(*d)) : NULL;

    // nothing to hear with, or no memory
    if (d == NULL)
    {
        return NULL;
    }

    memset(d,
           0,
           sizeof(*d));
    d->session = _session;
    d->words   = _words;

    // no pack in its language, or one its session does not take
    if (d_internal_dss_desc_load(d) != D_DESC_OK)
    {
        d_dss_desc_free(d);

        return NULL;
    }

    d->receiver.object.meta = &dj_desc_receiver_meta;
    d->receiver.name        = "sheet";
    d->receiver.context     = d;
    d->receiver.accept      = d_internal_dss_desc_accept;
    d->receiver.domain      = d_desc_pack_name(d->pack);
    d->receiver.logic       = d_desc_pack_logic(d->pack);
    d_dss_desc_severity(d,
                        NULL);

    return d;
}

/*
d_dss_desc_free
  Its text, its hold on the session's pack, and itself.
*/
void
d_dss_desc_free(
    struct dj_dss_desc* _sheet
)
{
    // its text
    if (_sheet != NULL)
    {
        d_internal_dss_text_free(&_sheet->text);
    }

    // its pack, which another sheet of the session's may hold too
    if ( (_sheet != NULL) &&
         (_sheet->pack != NULL) )
    {
        (void)d_desc_pack_unload(_sheet->session,
                                 _sheet->pack);
    }

    free(_sheet);

    return;
}

/*
d_dss_desc_receiver
  Its receiver, kept in it.
*/
const struct dj_desc_receiver*
d_dss_desc_receiver(
    const struct dj_dss_desc* _sheet
)
{
    return (_sheet != NULL) ? &_sheet->receiver : NULL;
}

/*
d_dss_desc_tell
  The sentence read, and its readings offered to the sheet's receiver.
*/
int
d_dss_desc_tell(
    struct dj_dss_desc* _sheet,
    const char*         _said,
    char*               _why,
    size_t              _capacity
)
{
    const size_t size   = strlen(_said);
    int          status = d_desc_read(_sheet->session,
                                      _said,
                                      size,
                                      &_sheet->report);

    memset(&_sheet->reply,
           0,
           sizeof(_sheet->reply));

    // read: offered
    if (status == D_DESC_OK)
    {
        status = d_desc_offer(_sheet->session,
                              _said,
                              size,
                              &_sheet->receiver,
                              &_sheet->report,
                              &_sheet->reply);
    }

    // why not
    if (_why != NULL)
    {
        (void)snprintf(_why,
                       _capacity,
                       "%s",
                       (status == D_DESC_OK)           ? ""
                       : (_sheet->reply.why[0] != '\0')
                           ? _sheet->reply.why
                           : _sheet->report.message);
    }

    return status;
}

/*
d_dss_desc_line
  The line and its end, after what the text has.
*/
int
d_dss_desc_line(
    struct dj_dss_desc* _sheet,
    const char*         _line
)
{
    d_internal_dss_text_put(&_sheet->text,
                            _line);
    d_internal_dss_text_put(&_sheet->text,
                            "\n");

    return _sheet->text.spent ? D_DESC_NO_MEMORY : D_DESC_OK;
}

/*
d_dss_desc_severity
  A copy, cut to its room; "warn" for none.
*/
void
d_dss_desc_severity(
    struct dj_dss_desc* _sheet,
    const char*         _severity
)
{
    (void)snprintf(_sheet->severity,
                   sizeof(_sheet->severity),
                   "%s",
                   (_severity != NULL) ? _severity : "warn");

    return;
}

/*
d_dss_desc_repair
  A copy; one longer than its room is none, as half of one would be another.
*/
int
d_dss_desc_repair(
    struct dj_dss_desc* _sheet,
    const char*         _repair
)
{
    const size_t size = (_repair != NULL) ? strlen(_repair) : 0u;
    const int    fits = (size < sizeof(_sheet->repair));

    memcpy(_sheet->repair,
           (size != 0u) ? _repair : "",
           fits ? size : 0u);
    _sheet->repair[fits ? size : 0u] = '\0';

    return fits ? D_DESC_OK : D_DESC_REFUSED;
}

/*
d_dss_desc_count
  How many it has been told.
*/
size_t
d_dss_desc_count(
    const struct dj_dss_desc* _sheet
)
{
    return (_sheet != NULL) ? _sheet->count : 0u;
}

/*
d_dss_desc_text
  Its text, "" for none.
*/
const char*
d_dss_desc_text(
    const struct dj_dss_desc* _sheet
)
{
    return (_sheet != NULL) ? d_internal_dss_text_of(&_sheet->text) : "";
}

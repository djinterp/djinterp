/*******************************************************************************
* djinterp [text]                                     command_line_tests_split.c
*
* The command_line suite: every block. A split's words are kept in a small
* list of the test's own, each word's bytes back to back with a separator
* byte after it that no test text holds, so that a list can be held against
* one literal.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/command_line_tests_split.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./command_line_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp, memcpy
// djinterp
#include "../../../../inc/djinterp/c/text/command_line.h"        // d_command_line_*
#include "../../../../inc/djinterp/c/util/sink_common.h"         // sinks
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// D_INTERNAL_WORDS_ROOM
//   constant: the bytes a test's list of words holds.
#define D_INTERNAL_WORDS_ROOM  512u

// D_INTERNAL_TEXT
//   macro: a string literal and its length less its NUL, as two arguments.
// A macro because sizeof must see the literal itself: a function would get
// a pointer, and lose the length of a literal with a NUL inside it.
#define D_INTERNAL_TEXT(_literal)                                             \
    (_literal), (sizeof(_literal) - 1u)

// dj_internal_word_list
//   struct: a split's words, each followed by '|'; how many; and how many
// pieces the list takes before it refuses, or none.
struct dj_internal_word_list
{
    char   bytes[D_INTERNAL_WORDS_ROOM];
    size_t length;
    size_t words;
    size_t refuse_after;
};

/**
 * @brief Keeps a piece of the word under way.
 *
 * @param[in] _context  the list.
 * @param[in] _bytes    the piece.
 * @param[in] _length   its length.
 * @return 1 when kept; 0 when the list is full, or refuses as asked.
 */
static int
d_internal_take(
    void*       _context,
    const char* _bytes,
    size_t      _length
)
{
    struct dj_internal_word_list* const list =
        (struct dj_internal_word_list*)_context;

    // a list that refuses after a number of pieces, or is full
    if ( ( (list->refuse_after > 0u) &&
           (--list->refuse_after == 0u) )  ||
         ((list->length + _length) >= D_INTERNAL_WORDS_ROOM) )
    {
        return 0;
    }

    memcpy(list->bytes + list->length,
           _bytes,
           _length);
    list->length += _length;

    return 1;
}

/**
 * @brief Ends the word under way with its separator.
 *
 * @param[in] _context  the list.
 * @return 1 when kept; 0 when the list is full.
 */
static int
d_internal_end(
    void* _context
)
{
    struct dj_internal_word_list* const list =
        (struct dj_internal_word_list*)_context;

    // no room for the separator
    if ((list->length + 1u) >= D_INTERNAL_WORDS_ROOM)
    {
        return 0;
    }

    list->bytes[list->length++] = '|';
    list->words++;

    return 1;
}

/**
 * @brief Splits a line, and holds its words against what is expected.
 *
 * @param[in] _line      the line.
 * @param[in] _length    its length.
 * @param[in] _style     the rules.
 * @param[in] _flags     the flags.
 * @param[in] _status    the status expected.
 * @param[in] _expected  the words expected, each followed by '|'.
 * @return true when both match.
 */
static bool
d_internal_splits(
    const char* _line,
    size_t      _length,
    int         _style,
    unsigned    _flags,
    int         _status,
    const char* _expected
)
{
    struct dj_internal_word_list       list  = { { '\0' }, 0u, 0u, 0u };
    const struct dj_command_line_words words = { d_internal_take,
                                                 d_internal_end,
                                                 &list };

    return ( (d_command_line_split(_line,
                                   _length,
                                   _style,
                                   _flags,
                                   words) == _status)  &&
             (list.length == strlen(_expected))        &&
             (memcmp(list.bytes,
                     _expected,
                     list.length) == 0) );
}

/**
 * @brief Quotes a word, and holds the text against what is expected.
 *
 * @param[in] _word      the word.
 * @param[in] _length    its length.
 * @param[in] _style     the rules.
 * @param[in] _flags     the flags.
 * @param[in] _expected  the text expected.
 * @return true when it matches.
 */
static bool
d_internal_quotes(
    const char* _word,
    size_t      _length,
    int         _style,
    unsigned    _flags,
    const char* _expected
)
{
    char                       out[128];  // filled before it is read
    struct dj_pack_buffer_sink buffer;  // filled before it is read

    d_pack_buffer_sink_init(&buffer,
                            out,
                            sizeof(out));

    return ( (d_command_line_quote(d_pack_sink_from_buffer(&buffer),
                                   _word,
                                   _length,
                                   _style,
                                   _flags) == D_COMMAND_LINE_OK)  &&
             (!buffer.overflow)                                   &&
             (buffer.written == strlen(_expected))                &&
             (memcmp(out,
                     _expected,
                     buffer.written) == 0) );
}

/*
d_tests_command_line_posix
  A POSIX shell's words.
  Tests the following:
  - blanks separate; single quotes keep all; double quotes keep all but the
    escapes they honour
  - empty quotes make an empty word; a backslash keeps the next byte, and a
    backslash before a line break joins the lines
  - a carriage return is an ordinary byte; whitespace alone makes no word
  - a quote that is not closed is refused, after the words before it, and
    after the pieces of the word under way, which is never ended
*/
bool
d_tests_command_line_posix(void)
{
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("a 'b c' \"d\\\"e\\x\""),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "a|b c|d\"e\\x|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("'' x\\ y z\\\nw"),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "|x y|zw|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("a\rb \t\n "),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "a\rb|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("   "),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    ""));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("a 'b"),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    D_COMMAND_LINE_UNCLOSED_SINGLE,
                                    "a|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("\"b"),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    D_COMMAND_LINE_UNCLOSED_DOUBLE,
                                    "b"));

    return true;
}

/*
d_tests_command_line_windows
  The C runtime's arguments.
  Tests the following:
  - 2n backslashes before a quote are n and a quote; 2n + 1 are n and a
    literal quote; other backslashes are themselves
  - two quotes within quotes are one; empty quotes make an empty argument
  - a program's name keeps its backslashes and drops its quotes
  - line breaks separate only where asked
*/
bool
d_tests_command_line_windows(void)
{
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("a\\\\\"b c\" d\\\"e f\\g"),
                                    D_COMMAND_LINE_WINDOWS,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "a\\b c|d\"e|f\\g|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("\"a\"\"b\" \"\""),
                                    D_COMMAND_LINE_WINDOWS,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "a\"b||"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("\"C:\\Program Files"
                                                    "\\x.exe\" -v"),
                                    D_COMMAND_LINE_WINDOWS,
                                    D_COMMAND_LINE_PROGRAM_NAME,
                                    D_COMMAND_LINE_OK,
                                    "C:\\Program Files\\x.exe|-v|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("a\nb"),
                                    D_COMMAND_LINE_WINDOWS,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "a\nb|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("a\r\nb"),
                                    D_COMMAND_LINE_WINDOWS,
                                    D_COMMAND_LINE_LINE_BREAKS,
                                    D_COMMAND_LINE_OK,
                                    "a|b|"));

    return true;
}

/*
d_tests_command_line_gnu
  GNU's arguments.
  Tests the following:
  - single and double quotes keep all up to their match
  - a backslash keeps the next byte, inside quotes as outside
  - a quote never closed runs to the end; whitespace alone makes nothing
*/
bool
d_tests_command_line_gnu(void)
{
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("-o 'a b' \"c\\\"d\""
                                                    " e\\ f"),
                                    D_COMMAND_LINE_GNU,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "-o|a b|c\"d|e f|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT("'open x"),
                                    D_COMMAND_LINE_GNU,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    "open x|"));
    D_TEST_EXPECT(d_internal_splits(D_INTERNAL_TEXT(" \t\r\n"),
                                    D_COMMAND_LINE_GNU,
                                    0u,
                                    D_COMMAND_LINE_OK,
                                    ""));

    return true;
}

/*
d_tests_command_line_refusal
  A refusal and bad arguments.
  Tests the following:
  - a caller that refuses a piece stops the split with D_COMMAND_LINE_REFUSED
  - a style that is none of the three, NULL text with a length, and a missing
    callback are bad arguments
*/
bool
d_tests_command_line_refusal(void)
{
    struct dj_internal_word_list       list  = { { '\0' }, 0u, 0u, 2u };
    const struct dj_command_line_words words = { d_internal_take,
                                                 d_internal_end,
                                                 &list };
    const struct dj_command_line_words none  = { NULL,
                                                 d_internal_end,
                                                 &list };

    D_TEST_EXPECT(d_command_line_split(D_INTERNAL_TEXT("a b c"),
                                       D_COMMAND_LINE_POSIX,
                                       0u,
                                       words) == D_COMMAND_LINE_REFUSED);
    D_TEST_EXPECT(list.words == 1u);
    D_TEST_EXPECT(d_command_line_split(D_INTERNAL_TEXT("a"),
                                       7,
                                       0u,
                                       words) == D_COMMAND_LINE_BAD_ARGUMENT);
    D_TEST_EXPECT(d_command_line_split(NULL,
                                       3u,
                                       D_COMMAND_LINE_GNU,
                                       0u,
                                       words) == D_COMMAND_LINE_BAD_ARGUMENT);
    D_TEST_EXPECT(d_command_line_split(D_INTERNAL_TEXT("a"),
                                       D_COMMAND_LINE_GNU,
                                       0u,
                                       none) == D_COMMAND_LINE_BAD_ARGUMENT);

    return true;
}

/*
d_tests_command_line_quote
  Each set of rules' quoting.
  Tests the following:
  - a safe word as it is; an empty word as an empty pair of quotes
  - POSIX's single quotes, a single quote written '\''
  - the C runtime's double quotes, backslashes doubled before a quote and at
    the end
  - GNU's backslashes before special bytes
  - quotes always, where asked; needs_quotes for each set of rules
*/
bool
d_tests_command_line_quote(void)
{
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT("a-b_c.d"),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    "a-b_c.d"));
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT(""),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    "''"));
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT("it's $x"),
                                    D_COMMAND_LINE_POSIX,
                                    0u,
                                    "'it'\\''s $x'"));
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT("a b\\\"c\\"),
                                    D_COMMAND_LINE_WINDOWS,
                                    0u,
                                    "\"a b\\\\\\\"c\\\\\""));
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT("a\\b"),
                                    D_COMMAND_LINE_WINDOWS,
                                    0u,
                                    "a\\b"));
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT("a b'c"),
                                    D_COMMAND_LINE_GNU,
                                    0u,
                                    "a\\ b\\'c"));
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT(""),
                                    D_COMMAND_LINE_GNU,
                                    0u,
                                    "''"));
    D_TEST_EXPECT(d_internal_quotes(D_INTERNAL_TEXT("plain"),
                                    D_COMMAND_LINE_POSIX,
                                    D_COMMAND_LINE_ALWAYS_QUOTE,
                                    "'plain'"));
    D_TEST_EXPECT(!d_command_line_needs_quotes(D_INTERNAL_TEXT("a=b:c"),
                                               D_COMMAND_LINE_POSIX));
    D_TEST_EXPECT(d_command_line_needs_quotes(D_INTERNAL_TEXT("a*"),
                                              D_COMMAND_LINE_POSIX));
    D_TEST_EXPECT(!d_command_line_needs_quotes(D_INTERNAL_TEXT("a*"),
                                               D_COMMAND_LINE_WINDOWS));
    D_TEST_EXPECT(d_command_line_needs_quotes(NULL,
                                              0u,
                                              D_COMMAND_LINE_GNU));

    return true;
}

/*
d_tests_command_line_round_trip
  Random words quoted and split back.
  Tests the following:
  - for each set of rules, words of random bytes - every byte but NUL, the
    rules' specials among them - quoted then split come back as one word
*/
bool
d_tests_command_line_round_trip(void)
{
    const int     styles[3] = { D_COMMAND_LINE_POSIX,
                                D_COMMAND_LINE_WINDOWS,
                                D_COMMAND_LINE_GNU };
    unsigned long state     = 2463534242ul;
    bool          whole     = true;

    // each set of rules
    for (size_t s = 0u; s < D_ARRAY_COUNT(styles); ++s)
    {
        // a sweep of random words
        for (unsigned n = 0u; n < 3000u; ++n)
        {
            char                       word[12];  // filled before it is read
            char                       quoted[160];  // filled before it is read
            struct dj_pack_buffer_sink buffer;  // filled before it is read
            const size_t               length = n % sizeof(word);

            // random bytes, a third of them from the specials
            for (size_t at = 0u; at < length; ++at)
            {
                state    = (state * 1103515245ul) + 12345ul;
                word[at] = ((state >> 8) % 3u == 0u)
                           ? " \t\n'\"\\$`*"[(state >> 12) % 10u]
                           : (char)(1u + ((state >> 16) % 255u));
            }

            d_pack_buffer_sink_init(&buffer,
                                    quoted,
                                    sizeof(quoted));

            struct dj_internal_word_list       list  = { { '\0' }, 0u, 0u,
                                                         0u };
            const struct dj_command_line_words words = { d_internal_take,
                                                         d_internal_end,
                                                         &list };

            whole = ( (whole)                                             &&
                      (d_command_line_quote(d_pack_sink_from_buffer(&buffer),
                                            word,
                                            length,
                                            styles[s],
                                            0u) == D_COMMAND_LINE_OK)     &&
                      (!buffer.overflow)                                  &&
                      (d_command_line_split(quoted,
                                            buffer.written,
                                            styles[s],
                                            0u,
                                            words) == D_COMMAND_LINE_OK)  &&
                      (list.words == 1u)                                  &&
                      (list.length == (length + 1u))                      &&
                      (memcmp(list.bytes,
                              word,
                              length) == 0) );
        }
    }

    D_TEST_EXPECT(whole);

    return true;
}

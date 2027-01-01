/*******************************************************************************
* djinterp [interp]                                            djin_tests_text.c
*
*   The text's tests: the list, a djin's description and a frame's, each to
* the byte by DTest's text check, with no CR; a full name and a default too
* long to show, cut short; a text default with a settings file's escapes;
* and every writer's refusal of a sink that takes less than it is given.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/interp/c/djin_tests_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stdbool.h>  // bool
#include <string.h>   // memchr, memcpy, memset, strlen
// djinterp
#include "./djin_tests.h"           // the suite's tests
#include "./djin_tests_fixtures.h"  // the fixtures


// D_TESTS_DJIN_TEXT_ROOM
//   constant: the room a test's text is written into.
#define D_TESTS_DJIN_TEXT_ROOM 2048u

// dj_tests_djin_world
//   struct: what the text tests write about: a registry with the djins
// "awk" (commands and settings) and "bare" (neither), and the frame
// "printer", which no djin names.
struct dj_tests_djin_world
{
    struct dj_option_env_registry registry;
    struct dj_tests_djin_room     rooms[2];
    struct dj_option_env          awk_frame;
    struct dj_option_env          printer_frame;
    struct dj_djin                awk;
    struct dj_djin                bare;
    const struct dj_djin*         slots[4];
    struct dj_djin_set            set;
};

/**
 * @brief Makes the world the text's tests write about, registered.
 *
 * @param[out] _world  the world.
 * @return whether every step went as it should.
 */
static
bool
d_internal_djin_world_make(
    struct dj_tests_djin_world* _world
)
{
    const struct dj_djin awk = D_DJIN("awk",
                                      "0.9.0",
                                      "the awk machine",
                                      dj_tests_djin_awk_commands,
                                      2,
                                      NULL);

    _world->awk = awk;

    const struct dj_djin bare = D_DJIN("bare",
                                       "1",
                                       "nothing",
                                       NULL,
                                       0,
                                       NULL);

    _world->bare         = bare;
    _world->awk.settings = &_world->awk_frame;

    return ( (d_option_env_registry_init(&_world->registry,
                                         "djinterp").is_ok)                 &&
             (d_tests_djin_frame_make(&_world->awk_frame,
                                      &_world->rooms[0],
                                      "awk",
                                      dj_tests_djin_awk_rows,
                                      4))                                   &&
             (d_tests_djin_frame_make(&_world->printer_frame,
                                      &_world->rooms[1],
                                      "printer",
                                      dj_tests_djin_printer_rows,
                                      1))                                   &&
             (d_djin_set_init(&_world->set,
                              _world->slots,
                              4,
                              &_world->registry,
                              dj_tests_djin_reserved) == D_DJIN_STATUS_OK)  &&
             (d_djin_register(&_world->set,
                              &_world->awk) ==
                  D_DJIN_STATUS_OK)                                         &&
             (d_djin_register(&_world->set,
                              &_world->bare) ==
                  D_DJIN_STATUS_OK)                                         &&
             (d_option_env_registry_add(&_world->registry,
                                        &_world->printer_frame).is_ok) );
}

/**
 * @brief Checks what a writer wrote into a buffer.
 *
 * @param[in,out] _suite     the suite the checks are counted in.
 * @param[in]     _name      the check's name.
 * @param[in]     _wrote     whether the writer answered that it wrote it all.
 * @param[in]     _buffer    the buffer sink it wrote into.
 * @param[in]     _expected  the text expected.
 * @return whether it was written whole - `_wrote`, and no overflow - with no CR
 *         in it, which the text check would pass over before an LF, and exactly
 *         `_expected`, by DTest's text check.
 */
static
bool
d_internal_djin_text(
    struct dj_test_suite*             _suite,
    const char*                       _name,
    bool                              _wrote,
    const struct dj_pack_buffer_sink* _buffer,
    const char*                       _expected
)
{
    const char* const text   = (const char*)_buffer->buffer;
    bool              result = true;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "written_whole",
                                 ( (_wrote) &&
                                   (!_buffer->overflow) ),
                                 "the writer wrote it whole")) &&
               (result) );
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "no_cr",
                                 memchr(text,
                                        '\r',
                                        _buffer->written) == NULL,
                                 "no CR in what the writer wrote")) &&
               (result) );

    return ( (D_TEST_CHECK_TEXT(_suite,
                                _name,
                                d_test_text_buffer(text,
                                                   _buffer->written),
                                d_test_text_cstr(_expected))) &&
             (result) );
}

/**
 * @brief Writes at most what is left of a budget, so that the sink answers
 *        short.
 *
 * @param[in,out] _context  the budget, a size_t.
 * @param[in]     _data     unused.
 * @param[in]     _size     how many bytes it is given.
 * @return how many it takes.
 *
 * The buffer sink would record an overflow instead.
 */
static
size_t
d_internal_djin_budget_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    size_t* const left = (size_t*)_context;
    const size_t  take = (_size < *left) ? _size : *left;

    (void)_data;
    *left -= take;

    return take;
}

/*
d_tests_djin_write_list
  The list, to the byte.
  Tests the following:
  - the djins, a line each in the order registered, then the frame no djin
    names, as "settings only"
  - each column as wide as its widest entry, the last unpadded
  - no CR in it
*/
bool
d_tests_djin_write_list(
    struct dj_test_suite* _suite
)
{
    static const char EXPECTED[] =
        "awk      0.9.0  the awk machine\n"
        "bare     1      nothing\n"
        "printer  -      settings only\n";

    d_test_suite_test(_suite,
                      "write_list");
    d_test_suite_describe(_suite,
                          "the list, to the byte");

    struct dj_tests_djin_world world = {0};
    const bool                 made = d_internal_djin_world_make(&world);
    struct dj_pack_buffer_sink buffer = {0};
    unsigned char              text[D_TESTS_DJIN_TEXT_ROOM] = {0};
    bool                       written = false;

    d_pack_buffer_sink_init(&buffer,
                            text,
                            sizeof(text));
    written = ( (made) &&
                (d_djin_write_list(&world.set,
                                   d_pack_sink_from_buffer(&buffer)) == 0) );

    return d_internal_djin_text(_suite,
                                "write_list",
                                written,
                                &buffer,
                                EXPECTED);
}

/*
d_tests_djin_write_description
  A djin's description and a frame's.
  Tests the following:
  - a djin's heading, summary, commands and settings, to the byte: each
    setting's full name, kind, default, knob and help
  - a setting with no help ends at its knob
  - a frame no djin names is described as settings only
  - no CR in either
*/
bool
d_tests_djin_write_description(
    struct dj_test_suite* _suite
)
{
    static const char AWK[]     =
        "awk  0.9.0\n"
        "  the awk machine\n"
        "\n"
        "commands\n"
        "  run       run an awk program over the input\n"
        "  dump-ast  print the program's tree\n"
        "\n"
        "settings\n"
        "  awk.fs      text    \" \"   D_TESTS_DJIN_FS      "
            "the field separator\n"
        "  awk.strict  bool    true  D_TESTS_DJIN_STRICT  "
            "refuse what POSIX leaves out\n"
        "  awk.mode    choice  gawk  -                    the dialect\n"
        "  awk.depth   int     64    -\n";
    static const char PRINTER[] =
        "printer\n"
        "  settings only\n"
        "\n"
        "settings\n"
        "  printer.style  text  unset  -  how values are shown\n";

    d_test_suite_test(_suite,
                      "write_description");
    d_test_suite_describe(_suite,
                          "a djin's description and a frame's");

    struct dj_tests_djin_world world = {0};
    const bool                 made = d_internal_djin_world_make(&world);
    struct dj_pack_buffer_sink buffer = {0};
    unsigned char              text[D_TESTS_DJIN_TEXT_ROOM] = {0};

    d_pack_buffer_sink_init(&buffer,
                            text,
                            sizeof(text));

    bool result = true;
    result = ( (d_internal_djin_text(
                    _suite,
                    "write_description",
                    ( (made) &&
                      (d_djin_write_description(
                           &world.awk,
                           d_pack_sink_from_buffer(&buffer)) == 0) ),
                    &buffer,
                    AWK)) &&
               (result) );

    d_pack_buffer_sink_init(&buffer,
                            text,
                            sizeof(text));
    result = ( (d_internal_djin_text(
                    _suite,
                    "write_frame",
                    ( (made) &&
                      (d_djin_write_frame(
                           &world.printer_frame,
                           d_pack_sink_from_buffer(&buffer)) == 0) ),
                    &buffer,
                    PRINTER)) &&
               (result) );

    return result;
}

// dj_tests_djin_flaky
//   struct: a sink's context that refuses one write, the one at `refuse`
// counting from 0, and takes every other whole; `calls` counts them.
struct dj_tests_djin_flaky
{
    size_t calls;
    size_t refuse;
};

/**
 * @brief Takes every write but the one its context names.
 *
 * @param[in,out] _context  the dj_tests_djin_flaky: the writes counted, and the
 *                          one refused.
 * @param[in]     _data     unused.
 * @param[in]     _size     how many bytes it is given.
 * @return 0 for the write refused; `_size` for any other.
 */
static
size_t
d_internal_djin_flaky_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_tests_djin_flaky* const flaky =
        (struct dj_tests_djin_flaky*)_context;
    const size_t                     call  = flaky->calls++;

    (void)_data;

    return (call == flaky->refuse) ? 0 : _size;
}

/**
 * @brief Writes with the writer a number names.
 *
 * @param[in] _world  the world.
 * @param[in] _which  0 the list, 1 the djin's description, 2 the frame's.
 * @param[in] _sink   the sink it writes to.
 * @return the writer's answer.
 */
static
int
d_internal_djin_write_which(
    struct dj_tests_djin_world* _world,
    int                         _which,
    struct dj_pack_sink         _sink
)
{
    switch (_which)
    {
        case 0:
            return d_djin_write_list(&_world->set,
                                     _sink);
        case 1:
            return d_djin_write_description(&_world->awk,
                                            _sink);
        default:
            return d_djin_write_frame(&_world->printer_frame,
                                      _sink);
    }
}

/**
 * @brief Refuses each of a writer's writes in turn.
 *
 * @param[in] _world  the world.
 * @param[in] _which  the writer, as d_internal_djin_write_which numbers it.
 * @return whether it answers 0 when none of its writes is refused, and -1 when
 *         any one is.
 */
static
bool
d_internal_djin_one_refused(
    struct dj_tests_djin_world* _world,
    int                         _which
)
{
    struct dj_pack_sink sink = {0};

    sink.write = d_internal_djin_flaky_write;

    struct dj_tests_djin_flaky flaky = {0};

    sink.context = &flaky;

    // a run that refuses nothing answers 0, and counts the writes
    flaky.calls  = 0;
    flaky.refuse = (size_t)-1;
    bool         held   = (d_internal_djin_write_which(_world,
                                                       _which,
                                                       sink) == 0);
    const size_t writes = flaky.calls;

    // each write, while the sink takes them
    for (size_t i = 0;
         ( (held) &&
           (i < writes) );
         ++i)
    {
        flaky.calls  = 0;
        flaky.refuse = i;
        held         = (d_internal_djin_write_which(_world,
                                                    _which,
                                                    sink) ==
                            -1);
    }

    return ( (held) &&
             (writes > 0) );
}

/**
 * @brief Appends a text, or its first character a number of times, keeping the
 *        result NUL-terminated.
 *
 * @param[in,out] _to     the text appended to.
 * @param[in,out] _at     where it ends.
 * @param[in]     _text   the text.
 * @param[in]     _times  0 for the whole text; else how many times its first
 *                        character is appended.
 */
static
void
d_internal_djin_append(
    char*       _to,
    size_t*     _at,
    const char* _text,
    size_t      _times
)
{
    const size_t length = (_times > 0) ? _times : strlen(_text);

    // a run of the byte, where there is one
    if (_times > 0)
    {
        memset(_to + *_at,
               _text[0],
               length);
    }
    else
    {
        memcpy(_to + *_at,
               _text,
               length);
    }

    *_at      += length;
    _to[*_at] = '\0';

    return;
}

/*
d_tests_djin_write_long
  A name and a default too long, cut short.
  Tests the following:
  - a full name longer than the room shows as the room's 127 characters,
    ending in "..."
  - a text default longer than the room shows as 95 characters, its quote
    and 91 of its own, ending in "..."
*/
bool
d_tests_djin_write_long(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "write_long");
    d_test_suite_describe(_suite,
                          "a name and a default too long, cut short");

    char row_name[131] = {0};

    memset(row_name,
           'n',
           sizeof(row_name) - 1);
    row_name[sizeof(row_name) - 1] = '\0';
    char row_text[121] = {0};

    memset(row_text,
           'v',
           sizeof(row_text) - 1);
    row_text[sizeof(row_text) - 1] = '\0';
    struct dj_option_env_var rows[1] = {0};

    {
        const struct dj_option_env_var row = D_OPTION_ENV_TEXT(row_name,
                                                               row_text,
                                                               "h");

        rows[0] = row;
    }

    // "printer." and 116 of the name's characters, then "..."; the
    // default's quote and 91 of its characters, then "..."; the knob; the
    // help
    size_t at                               = 0;
    char   expected[D_TESTS_DJIN_TEXT_ROOM] = {0};

    d_internal_djin_append(expected,
                           &at,
                           "printer\n  settings only\n\n",
                           0);
    d_internal_djin_append(expected,
                           &at,
                           "settings\n  printer.",
                           0);
    d_internal_djin_append(expected,
                           &at,
                           "n",
                           116);
    d_internal_djin_append(expected,
                           &at,
                           "...  text  \"",
                           0);
    d_internal_djin_append(expected,
                           &at,
                           "v",
                           91);
    d_internal_djin_append(expected,
                           &at,
                           "...  -  h\n",
                           0);

    struct dj_option_env       frame = {0};
    struct dj_tests_djin_room  room = {0};
    const bool                 made = d_tests_djin_frame_make(&frame,
                                                              &room,
                                                              "printer",
                                                              rows,
                                                              1);
    struct dj_pack_buffer_sink buffer = {0};
    unsigned char              text[D_TESTS_DJIN_TEXT_ROOM] = {0};
    bool                       written = false;

    d_pack_buffer_sink_init(&buffer,
                            text,
                            sizeof(text));
    written = ( (made) &&
                (d_djin_write_frame(&frame,
                                    d_pack_sink_from_buffer(&buffer)) == 0) );

    return d_internal_djin_text(_suite,
                                "write_long",
                                written,
                                &buffer,
                                expected);
}

/*
d_tests_djin_write_escaped
  A text default holding what a settings file escapes, written as the file's
  quoted value writes it.
  Tests the following:
  - a text default's line feed, return and tab show as \n, \r and \t
  - its quote and backslash show after a backslash
  - any other control character shows as \xHH, upper case
  - so the row stays on one line
*/
bool
d_tests_djin_write_escaped(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "write_escaped");
    d_test_suite_describe(_suite,
                          "a text default with a settings file's escapes");

    static const struct dj_option_env_var rows[1] =
    {
        D_OPTION_ENV_TEXT("sep",
                          "a\n\r\t\"\\\x01\x7F",
                          "h")
    };
    const char* const expected =
        "printer\n"
        "  settings only\n"
        "\n"
        "settings\n"
        "  printer.sep  text  \"a\\n\\r\\t\\\"\\\\\\x01\\x7F\"  -  h\n";

    struct dj_option_env       frame = {0};
    struct dj_tests_djin_room  room = {0};
    const bool                 made = d_tests_djin_frame_make(&frame,
                                                              &room,
                                                              "printer",
                                                              rows,
                                                              1);
    struct dj_pack_buffer_sink buffer = {0};
    unsigned char              text[D_TESTS_DJIN_TEXT_ROOM] = {0};
    bool                       written = false;

    d_pack_buffer_sink_init(&buffer,
                            text,
                            sizeof(text));
    written = ( (made) &&
                (d_djin_write_frame(&frame,
                                    d_pack_sink_from_buffer(&buffer)) == 0) );

    return d_internal_djin_text(_suite,
                                "write_escaped",
                                written,
                                &buffer,
                                expected);
}

/*
d_tests_djin_write_refused
  A short sink, a refused write, nothing to write.
  Tests the following:
  - each writer answers -1 to a sink that takes less than it is given, at
    every length short of the whole text
  - each answers -1 when any one of its writes is refused and the rest are
    taken, and 0 when none is
  - each answers -1 to what it cannot write about: no set, no djin, a frame
    with no name
*/
bool
d_tests_djin_write_refused(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "write_refused");
    d_test_suite_describe(_suite,
                          "a short sink, a refused write, nothing to write");

    struct dj_tests_djin_world world = {0};
    const bool                 made = d_internal_djin_world_make(&world);
    struct dj_pack_buffer_sink buffer = {0};
    unsigned char              text[D_TESTS_DJIN_TEXT_ROOM] = {0};

    // a sink that takes less than the whole list, at every length, refuses
    // it, and the description, which is longer
    d_pack_buffer_sink_init(&buffer,
                            text,
                            sizeof(text));
    (void)d_djin_write_list(&world.set,
                            d_pack_sink_from_buffer(&buffer));
    const size_t whole         = buffer.written;
    bool         short_refused = made;

    // each room short of the whole text
    for (size_t room_given = 0; room_given < whole; ++room_given)
    {
        struct dj_pack_sink budget = {0};

        budget.write = d_internal_djin_budget_write;

        size_t left = 0u;

        budget.context = &left;

        left          = room_given;
        short_refused = ( (d_djin_write_list(&world.set,
                                             budget) == -1) &&
                          (short_refused) );
        left          = room_given;
        short_refused = ( (d_djin_write_description(&world.awk,
                                                    budget) ==
                              -1) &&
                          (short_refused) );
    }

    bool result = true;
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "write_short_sink",
                                 short_refused,
                                 "a sink with too little room is refused")) &&
               (result) );

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "write_one_refused",
                                 ( (made)                            &&
                                   (d_internal_djin_one_refused(&world,
                                                                0))  &&
                                   (d_internal_djin_one_refused(&world,
                                                                1))  &&
                                   (d_internal_djin_one_refused(&world,
                                                                2)) ),
                                 "any one write refused is answered -1")) &&
               (result) );

    struct dj_tests_djin_room room = {0};

    memset(&room,
           0,
           sizeof(room));

    struct dj_option_env nameless = {0};

    (void)D_OPTION_ENV_VIEW(&nameless,
                            room);
    d_pack_buffer_sink_init(&buffer,
                            text,
                            sizeof(text));
    result = ( (D_TEST_CHECK_MSG(
                    _suite,
                    "write_nothing",
                    ( (d_djin_write_list(
                          NULL,
                          d_pack_sink_from_buffer(&buffer)) == -1)   &&
                      (d_djin_write_description(
                           NULL,
                           d_pack_sink_from_buffer(&buffer)) == -1)  &&
                      (d_djin_write_frame(
                           &nameless,
                           d_pack_sink_from_buffer(&buffer)) == -1) ),
                    "nothing to write about is refused")) &&
               (result) );

    return result;
}

/*
d_tests_djin_text_all
  Section 2's aggregation.
  Tests the following:
  - d_tests_djin_write_list
  - d_tests_djin_write_description
  - d_tests_djin_write_long
  - d_tests_djin_write_escaped
  - d_tests_djin_write_refused
*/
bool
d_tests_djin_text_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "text");

    bool result = true;

    result = ( (d_tests_djin_write_list(_suite)) &&
               (result) );
    result = ( (d_tests_djin_write_description(_suite)) &&
               (result) );
    result = ( (d_tests_djin_write_long(_suite)) &&
               (result) );
    result = ( (d_tests_djin_write_escaped(_suite)) &&
               (result) );
    result = ( (d_tests_djin_write_refused(_suite)) &&
               (result) );

    return result;
}

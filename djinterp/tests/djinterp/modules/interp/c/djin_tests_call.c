/*******************************************************************************
* djinterp [interp]                                            djin_tests_call.c
*
*   The call record's tests: its members, in their order, each inside the
* size it gives; a command run through one, which reads the djin, the
* command and the value it is given, writes to the output and error it is
* given, and leaves the value it comes to in the program's, its status the
* one `run` returns; and a command's blocks: a raw block's end found in its
* djin's dialect, a block of the language run on an item through the call,
* and both said in the djin's description.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/interp/c/djin_tests_call.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // offsetof
#include <string.h>   // memcmp, memset, strcmp, strstr
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // the tagged value
#include "./djin_tests.h"                               // the suite's tests
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t


// D_TESTS_DJIN_CALL_TEXT
//   constant: room for what a test's command writes to each sink.
#define D_TESTS_DJIN_CALL_TEXT 64

// D_TESTS_DJIN_CALL_DESCRIPTION
//   constant: room for the description of the fixture djin `rows`.
#define D_TESTS_DJIN_CALL_DESCRIPTION 256

/**
 * @brief Runs the fixture command `twice`.
 *
 * @param[in,out] _call  the call: its input, output and sinks.
 * @return 0 when an integer given comes to twice itself, said on the output; 1,
 *         no, for any other value, the output left nothing; 2, trouble, for no
 *         value given, said on the error, or an output that refuses.
 */
static
int
d_internal_djin_call_twice(
    struct dj_djin_call* _call
)
{
    // the call as it should come
    if ( (_call == NULL)                                        ||
         (_call->size < (uint32_t)sizeof(struct dj_djin_call))  ||
         (strcmp(_call->djin->name,
                 "calc") != 0)                                  ||
         (strcmp(_call->command->name,
                 "twice") != 0) )
    {
        return 2;
    }

    // no input: said, and refused
    if (_call->input == NULL)
    {
        (void)d_sink_emit(_call->err,
                          "no value\n",
                          9);

        return 2;
    }

    int64_t integer = 0;

    // an input that is no integer
    if (!d_value_get_integer(_call->input,
                             &integer))
    {
        return 1;
    }

    d_value_set_integer(_call->output,
                        integer * 2);

    return d_sink_emit(_call->out,
                       "twice\n",
                       6) ? 0 : 2;
}

// the fixture djin "calc", with its one command
static const struct dj_djin_command dj_internal_tests_djin_call_commands[1] =
{
    D_DJIN_COMMAND("twice",
                   "an integer, twice",
                   NULL,
                   d_internal_djin_call_twice)
};

static const struct dj_djin dj_internal_tests_djin_call_calc =
    D_DJIN("calc",
           "1",
           "arithmetic",
           dj_internal_tests_djin_call_commands,
           1,
           NULL);

/**
 * @brief Finds the end of a raw block of the fixture djin `rows`, whose
 *        dialect has strings in double quotes, in which a brace closes
 *        nothing, and braces that nest.
 *
 * @param[in]     _text    the bytes after the block's opening brace.
 * @param[in]     _length  how many there are.
 * @param[in]     _at      unread.
 * @param[in,out] _diag    unread: the fixture reports nothing.
 * @param[out]    _end     the closing brace's offset, when found.
 * @return `true` if the closing brace was found; `false` when the text ends
 *         first, inside a string or a brace it opened.
 */
static
bool
d_internal_djin_call_rows_end(
    const char*                 _text,
    size_t                      _length,
    const struct dj_parse_span* _at,
    struct dj_parse_diag_sink*  _diag,
    size_t*                     _end
)
{
    size_t depth     = 0;
    bool   in_string = false;

    (void)_at;
    (void)_diag;

    // each byte, until the brace that closes the block
    for (size_t i = 0; i < _length; ++i)
    {
        // a string's end, or a byte inside one
        if (in_string)
        {
            in_string = (_text[i] != '"');

            continue;
        }

        // a string, a brace opened, or one closed
        if (_text[i] == '"')
        {
            in_string = true;
        }
        else if (_text[i] == '{')
        {
            ++depth;
        }
        else if (_text[i] == '}')
        {
            // the block's own
            if (depth == 0)
            {
                *_end = i;

                return true;
            }

            --depth;
        }
    }

    return false;
}

/**
 * @brief Runs the fixture command `where`, which takes a block of the
 *        language: it runs its block on the value it is given, through the
 *        call, and comes to what the block came to.
 *
 * @param[in,out] _call  the call: its input, output and blocks.
 * @return the block's status; 2, trouble, for no block or no interpreter to
 *         run one, said on the error.
 */
static
int
d_internal_djin_call_where(
    struct dj_djin_call* _call
)
{
    // no block, or nothing to run it: said, and refused
    if ( (_call->block_count != 1) ||
         (_call->run_block == NULL) )
    {
        (void)d_sink_emit(_call->err,
                          "no block\n",
                          9);

        return 2;
    }

    return _call->run_block(_call,
                            &_call->blocks[0],
                            _call->input,
                            _call->output);
}

/**
 * @brief Runs a block of the language as the fixture interpreter does: its
 *        text must be the one the test wrote, and an integer given comes to
 *        ten times itself.
 *
 * @param[in]     _call   the call the block came in.
 * @param[in]     _block  the block.
 * @param[in]     _item   the value it is given.
 * @param[in,out] _out    the value it comes to.
 * @return 0, done and yes, for an integer; 1, no, for any other value; 2,
 *         trouble, for a block the test did not write.
 */
static
int
d_internal_djin_call_run_block(
    struct dj_djin_call*        _call,
    const struct dj_djin_block* _block,
    const struct dj_value*      _item,
    struct dj_value*            _out
)
{
    int64_t integer = 0;

    // the block as the test gave it
    if ( (_call == NULL)                          ||
         (_block->kind != D_DJIN_BLOCK_LANGUAGE)  ||
         (_block->length != 6u)                   ||
         (memcmp(_block->text,
                 " * 10 ",
                 6) != 0) )
    {
        return 2;
    }

    // a value that is no integer
    if ( (_item == NULL) ||
         (!d_value_get_integer(_item,
                               &integer)) )
    {
        return 1;
    }

    d_value_set_integer(_out,
                        integer * 10);

    return 0;
}

// the fixture djin "rows", with a command for each kind of block
static const struct dj_djin_command
dj_internal_tests_djin_call_rows_commands[3] =
{
    D_DJIN_COMMAND("count",
                   "the rows",
                   NULL,
                   NULL),
    D_DJIN_COMMAND_BLOCK("where",
                         "the rows a block keeps",
                         NULL,
                         d_internal_djin_call_where,
                         D_DJIN_BLOCK_LANGUAGE,
                         NULL),
    D_DJIN_COMMAND_BLOCK("script",
                         "the rows a program in the dialect writes",
                         NULL,
                         NULL,
                         D_DJIN_BLOCK_RAW,
                         d_internal_djin_call_rows_end)
};

static const struct dj_djin dj_internal_tests_djin_call_rows =
    D_DJIN("rows",
           "1",
           "rows of text",
           dj_internal_tests_djin_call_rows_commands,
           3,
           NULL);

/*
d_tests_djin_call_record
  The call record's members, in order, in its size.
  Tests the following:
  - the members are in the order djin.h gives them, the two values, then
    the blocks, their count and `run_block` last
  - the size covers every member
*/
bool
d_tests_djin_call_record(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "call_record");
    d_test_suite_describe(_suite,
                          "the call record's members, in order, in its size");

    bool result = true;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_order",
                                 ( (offsetof(struct dj_djin_call,
                                             size) == 0u)       &&
                                   (offsetof(struct dj_djin_call,
                                             program) <
                                        offsetof(struct dj_djin_call,
                                                 djin))         &&
                                   (offsetof(struct dj_djin_call,
                                             djin) <
                                        offsetof(struct dj_djin_call,
                                                 command))      &&
                                   (offsetof(struct dj_djin_call,
                                             command) <
                                        offsetof(struct dj_djin_call,
                                                 parsed))       &&
                                   (offsetof(struct dj_djin_call,
                                             parsed) <
                                        offsetof(struct dj_djin_call,
                                                 out))          &&
                                   (offsetof(struct dj_djin_call,
                                             out) <
                                        offsetof(struct dj_djin_call,
                                                 err))          &&
                                   (offsetof(struct dj_djin_call,
                                             err) <
                                        offsetof(struct dj_djin_call,
                                                 input))        &&
                                   (offsetof(struct dj_djin_call,
                                             input) <
                                        offsetof(struct dj_djin_call,
                                                 output))       &&
                                   (offsetof(struct dj_djin_call,
                                             output) <
                                        offsetof(struct dj_djin_call,
                                                 blocks))       &&
                                   (offsetof(struct dj_djin_call,
                                             blocks) <
                                        offsetof(struct dj_djin_call,
                                                 block_count))  &&
                                   (offsetof(struct dj_djin_call,
                                             block_count) <
                                        offsetof(struct dj_djin_call,
                                                 run_block)) ),
                                 "the members in djin.h's order, the two "
                                 "values, then the blocks")) &&
               (result) );
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_size",
                                 offsetof(struct dj_djin_call,
                                          run_block) +
                                     sizeof(((struct dj_djin_call*)0)->
                                                run_block) <=
                                     sizeof(struct dj_djin_call),
                                 "the size covers the last member")) &&
               (result) );

    return result;
}

/*
d_tests_djin_call_run
  A command run through a call, its value and its text.
  Tests the following:
  - a command reads the djin and the command reached, and the value given
  - it leaves the value it comes to in the program's, and says so on the
    output; its status is the one `run` returns
  - with no value given, it says why on the error, its output nothing
  - a value it cannot take is no, its output left nothing
*/
bool
d_tests_djin_call_run(
    struct dj_test_suite* _suite
)
{
    const struct dj_djin_command* const twice =
        d_djin_command_find(&dj_internal_tests_djin_call_calc,
                            "twice",
                            5);

    d_test_suite_test(_suite,
                      "call_run");
    d_test_suite_describe(_suite,
                          "a command run through a call, its value and its "
                          "text");

    struct dj_value input = {0};

    d_value_init(&input);

    struct dj_value output = {0};

    d_value_init(&output);

    struct dj_pack_buffer_sink out                              = {0};
    unsigned char              out_text[D_TESTS_DJIN_CALL_TEXT] = {0};

    d_pack_buffer_sink_init(&out,
                            out_text,
                            sizeof(out_text));

    struct dj_pack_buffer_sink err                              = {0};
    unsigned char              err_text[D_TESTS_DJIN_CALL_TEXT] = {0};

    d_pack_buffer_sink_init(&err,
                            err_text,
                            sizeof(err_text));
    d_value_set_integer(&input,
                        21);

    struct dj_djin_call call = {0};

    memset(&call,
           0,
           sizeof(call));
    call.size    = (uint32_t)sizeof(call);
    call.program = NULL;
    call.djin    = &dj_internal_tests_djin_call_calc;
    call.command = twice;
    call.parsed  = NULL;
    call.out     = d_pack_sink_from_buffer(&out);
    call.err     = d_pack_sink_from_buffer(&err);
    call.input   = &input;
    call.output  = &output;

    int status = ( (twice != NULL) &&
                   (twice->run != NULL) )
                     ? twice->run(&call)
                     : -1;

    int64_t integer = 0;
    bool    result  = true;
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_value",
                                 ( (status == 0)                    &&
                                   (d_value_get_integer(&output,
                                                        &integer))  &&
                                   (integer == 42) ),
                                 "21 given comes to 42, and done and yes")) &&
               (result) );
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_text",
                                 ( (out.written == 6u)  &&
                                   (memcmp(out_text,
                                           "twice\n",
                                           6) == 0)     &&
                                   (err.written == 0u) ),
                                 "the output said it; the error nothing")) &&
               (result) );

    // no value given: trouble, said on the error
    d_value_clear(&output);
    call.input = NULL;
    status     = (twice != NULL) ? twice->run(&call) : -1;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_no_input",
                                 ( (status == 2)                           &&
                                   (d_value_tag(&output) == D_VALUE_NONE)  &&
                                   (err.written == 9u)                     &&
                                   (memcmp(err_text,
                                           "no value\n",
                                           9) == 0) ),
                                 "no value given is trouble, said on the "
                                 "error, the output nothing")) &&
               (result) );

    // a value it cannot take: no
    (void)d_value_set_text(&input,
                           "21",
                           2);
    call.input = &input;
    status     = (twice != NULL) ? twice->run(&call) : -1;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_no",
                                 ( (status == 1) &&
                                   (d_value_tag(&output) == D_VALUE_NONE) ),
                                 "a text is no, its output left nothing")) &&
               (result) );

    d_value_clear(&input);
    d_value_clear(&output);

    return result;
}

/*
d_tests_djin_call_blocks
  A command's blocks: registered, read, run and described.
  Tests the following:
  - a djin whose commands take each kind of block registers, and its
    records say so: none, a block of the language, a raw block
  - a raw block's end is found in the djin's dialect, a brace inside a
    string or a pair closing nothing; text that ends inside one is not
  - a block of the language runs on the value given, through the call's
    `run_block`, and the command comes to what it came to
  - with no `run_block`, as on the command line, the command says so
  - the djin's description says which commands take a block
*/
bool
d_tests_djin_call_blocks(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "call_blocks");
    d_test_suite_describe(_suite,
                          "a command's blocks: registered, read, run and "
                          "described");

    struct dj_djin_set    set      = {0};
    const struct dj_djin* slots[1] = {0};

    (void)d_djin_set_init(&set,
                          slots,
                          1,
                          NULL,
                          NULL);

    const struct dj_djin_command* const count  =
        d_djin_command_find(&dj_internal_tests_djin_call_rows,
                            "count",
                            5);
    const struct dj_djin_command* const where  =
        d_djin_command_find(&dj_internal_tests_djin_call_rows,
                            "where",
                            5);
    const struct dj_djin_command* const script =
        d_djin_command_find(&dj_internal_tests_djin_call_rows,
                            "script",
                            6);

    bool result = true;
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "blocks_registered",
                                 ( (d_djin_register(
                                        &set,
                                        &dj_internal_tests_djin_call_rows) ==
                                        D_DJIN_STATUS_OK)               &&
                                   (count != NULL)                      &&
                                   (count->block == D_DJIN_BLOCK_NONE)  &&
                                   (count->block_end == NULL)           &&
                                   (where != NULL)                      &&
                                   (where->block ==
                                        D_DJIN_BLOCK_LANGUAGE)          &&
                                   (script != NULL)                     &&
                                   (script->block == D_DJIN_BLOCK_RAW)  &&
                                   (script->block_end != NULL) ),
                                 "each kind of block registers, as its "
                                 "record says")) &&
               (result) );

    // a raw block's end, past a brace in a string and a pair
    static const char closed[]   = " print \"}\" { x } } | count";
    static const char unclosed[] = " print \"}\" { x }";
    size_t            end        = 0;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "blocks_raw_end",
                                 ( (script != NULL)           &&
                                   (script->block_end(closed,
                                                      sizeof(closed) - 1,
                                                      NULL,
                                                      NULL,
                                                      &end))  &&
                                   (end == 17u)               &&
                                   (!script->block_end(unclosed,
                                                       sizeof(unclosed) - 1,
                                                       NULL,
                                                       NULL,
                                                       &end)) ),
                                 "the end found in the dialect; none in "
                                 "text that ends first")) &&
               (result) );

    // a block of the language, run on the value given
    struct dj_value input = {0};

    d_value_init(&input);

    struct dj_value output = {0};

    d_value_init(&output);

    struct dj_pack_buffer_sink err                              = {0};
    unsigned char              err_text[D_TESTS_DJIN_CALL_TEXT] = {0};

    d_pack_buffer_sink_init(&err,
                            err_text,
                            sizeof(err_text));
    d_value_set_integer(&input,
                        21);

    struct dj_djin_block block = {0};

    memset(&block,
           0,
           sizeof(block));
    block.size     = (uint32_t)sizeof(block);
    block.kind     = D_DJIN_BLOCK_LANGUAGE;
    block.text     = " * 10 ";
    block.length   = 6u;
    block.argument = 0u;

    struct dj_djin_call call = {0};

    memset(&call,
           0,
           sizeof(call));
    call.size        = (uint32_t)sizeof(call);
    call.djin        = &dj_internal_tests_djin_call_rows;
    call.command     = where;
    call.out         = d_pack_sink_from_buffer(&err);
    call.err         = d_pack_sink_from_buffer(&err);
    call.input       = &input;
    call.output      = &output;
    call.blocks      = &block;
    call.block_count = 1u;
    call.run_block   = d_internal_djin_call_run_block;

    int status = ( (where != NULL) &&
                   (where->run != NULL) )
                     ? where->run(&call)
                     : -1;

    int64_t integer = 0;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "blocks_run",
                                 ( (status == 0)                    &&
                                   (d_value_get_integer(&output,
                                                        &integer))  &&
                                   (integer == 210) ),
                                 "21 given to ` * 10 ` comes to 210")) &&
               (result) );

    // no interpreter to run it: trouble, said
    d_value_clear(&output);
    call.run_block = NULL;
    status         = (where != NULL) ? where->run(&call) : -1;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "blocks_no_interpreter",
                                 ( (status == 2)                           &&
                                   (d_value_tag(&output) == D_VALUE_NONE)  &&
                                   (err.written == 9u)                     &&
                                   (memcmp(err_text,
                                           "no block\n",
                                           9) == 0) ),
                                 "no run_block is trouble, said on the "
                                 "error")) &&
               (result) );

    d_value_clear(&input);
    d_value_clear(&output);

    // the description says which commands take a block
    struct dj_pack_buffer_sink text = {0};
    unsigned char text_bytes[D_TESTS_DJIN_CALL_DESCRIPTION] = {0};

    d_pack_buffer_sink_init(&text,
                            text_bytes,
                            sizeof(text_bytes) - 1);

    const int written =
        d_djin_write_description(&dj_internal_tests_djin_call_rows,
                                 d_pack_sink_from_buffer(&text));

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "blocks_described",
                                 ( (written == 0)                    &&
                                   (strstr((const char*)text_bytes,
                                           "  count   the rows\n"))  &&
                                   (strstr((const char*)text_bytes,
                                           "  where   the rows a block "
                                           "keeps [block]\n"))       &&
                                   (strstr((const char*)text_bytes,
                                           "  script  the rows a program "
                                           "in the dialect writes "
                                           "[raw block]\n")) ),
                                 "the blocks said after each summary")) &&
               (result) );

    return result;
}

/*
d_tests_djin_call_all
  Section 3's aggregation.
  Tests the following:
  - d_tests_djin_call_record
  - d_tests_djin_call_run
  - d_tests_djin_call_blocks
*/
bool
d_tests_djin_call_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "call");

    bool result = true;

    result = ( (d_tests_djin_call_record(_suite)) &&
               (result) );
    result = ( (d_tests_djin_call_run(_suite)) &&
               (result) );
    result = ( (d_tests_djin_call_blocks(_suite)) &&
               (result) );

    return result;
}

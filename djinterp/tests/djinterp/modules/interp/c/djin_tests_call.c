/*******************************************************************************
* djinterp [interp]                                            djin_tests_call.c
*
*   The call record's tests: its members, in their order, each inside the
* size it gives; and a command run through one, which reads the djin, the
* command and the value it is given, writes to the output and error it is
* given, and leaves the value it comes to in the program's, its status the
* one `run` returns.
*
*
* path:      /tests/djinterp/modules/interp/c/djin_tests_call.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/
// std
#include <stddef.h>  // offsetof
#include <string.h>  // memcmp, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // the tagged value
#include "./djin_tests.h"                               // the suite's tests


// D_TESTS_DJIN_CALL_TEXT
//   constant: room for what a test's command writes to each sink.
#define D_TESTS_DJIN_CALL_TEXT 64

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
d_tests_djin_call_twice(
    struct dj_djin_call* _call
)
{
    // the call as it should come
    if ( (_call == NULL)                                       ||
         (_call->size < (uint32_t)sizeof(struct dj_djin_call)) ||
         (strcmp(_call->djin->name,
                 "calc") != 0)                                 ||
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
static const struct dj_djin_command d_tests_djin_call_commands[1] =
{
    D_DJIN_COMMAND("twice",
                   "an integer, twice",
                   NULL,
                   d_tests_djin_call_twice)
};

static const struct dj_djin d_tests_djin_call_calc =
    D_DJIN("calc",
           "1",
           "arithmetic",
           d_tests_djin_call_commands,
           1,
           NULL);

/*
d_tests_djin_call_record
  Tests the following:
  - the members are in the order djin.h gives them, the two values last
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
                                             size) == 0u)  &&
                                   (offsetof(struct dj_djin_call,
                                             program) <
                                        offsetof(struct dj_djin_call,
                                                 djin))    &&
                                   (offsetof(struct dj_djin_call,
                                             djin) <
                                        offsetof(struct dj_djin_call,
                                                 command)) &&
                                   (offsetof(struct dj_djin_call,
                                             command) <
                                        offsetof(struct dj_djin_call,
                                                 parsed))  &&
                                   (offsetof(struct dj_djin_call,
                                             parsed) <
                                        offsetof(struct dj_djin_call,
                                                 out))     &&
                                   (offsetof(struct dj_djin_call,
                                             out) <
                                        offsetof(struct dj_djin_call,
                                                 err))     &&
                                   (offsetof(struct dj_djin_call,
                                             err) <
                                        offsetof(struct dj_djin_call,
                                                 input))   &&
                                   (offsetof(struct dj_djin_call,
                                             input) <
                                        offsetof(struct dj_djin_call,
                                                 output)) ),
                                 "the members in djin.h's order, the two "
                                 "values last")) &&
               (result) );
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_size",
                                 offsetof(struct dj_djin_call,
                                          output) +
                                     sizeof(struct dj_value*) <=
                                     sizeof(struct dj_djin_call),
                                 "the size covers the last member")) &&
               (result) );

    return result;
}

/*
d_tests_djin_call_run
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
        d_djin_command_find(&d_tests_djin_call_calc,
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
    call.djin    = &d_tests_djin_call_calc;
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
                                 ( (status == 0)                   &&
                                   (d_value_get_integer(&output,
                                                        &integer)) &&
                                   (integer == 42) ),
                                 "21 given comes to 42, and done and yes")) &&
               (result) );
    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_text",
                                 ( (out.written == 6u) &&
                                   (memcmp(out_text,
                                           "twice\n",
                                           6) == 0)    &&
                                   (err.written == 0u) ),
                                 "the output said it; the error nothing")) &&
               (result) );

    // no value given: trouble, said on the error
    d_value_clear(&output);
    call.input = NULL;
    status     = (twice != NULL) ? twice->run(&call) : -1;

    result = ( (D_TEST_CHECK_MSG(_suite,
                                 "call_no_input",
                                 ( (status == 2)                          &&
                                   (d_value_tag(&output) == D_VALUE_NONE) &&
                                   (err.written == 9u)                    &&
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
d_tests_djin_call_all
  Section 3's aggregation.
  Tests the following:
  - d_tests_djin_call_record
  - d_tests_djin_call_run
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

    return result;
}

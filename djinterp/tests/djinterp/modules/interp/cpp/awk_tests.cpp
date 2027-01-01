/*******************************************************************************
* djinterp [interp]                                                awk_tests.cpp
*
* The suite of awk's djin, declared in awk_tests.hpp.
*   awk's record is registered in a set of the suite's own, over the
* process's registry, which then holds the awk frame; no row is set but
* where a case sets one and clears it after, so each is its default: a
* space for FS and OFS, a newline for RS and ORS. A call is made through
* djins.hpp's run, as a script makes it; the scripts run with the set's
* djins and one command of their own, `lines`, which comes to the text
* "x y\nz w\n", so that a pipeline gives awk a value. A file a case writes,
* -f's program and the record standard input is reopened from, is claimed
* by a name of its own (d_file_temp_create), since the suite's build at each
* level runs at once with the others under ctest -j.
*
*
* requires:  C++11 <--> C++23
* path:      /tests/djinterp/modules/interp/cpp/awk_tests.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./awk_tests.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // stdin
#include <cstring>  // std::strlen
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_close_fd
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_write_all
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_reopen_stream
#include "../../../../../inc/djinterp/c/filesys/file_ops.h"  // d_file_remove
#include "../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_file_temp_create
#include "../../../../../inc/djinterp/c/option/option_env.h"  // d_option_env_put
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // the registry
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/interp/c/awk_djin.h"  // awk
#include "../../../../../inc/djinterp/modules/interp/c/djin.h"  // the set
#include "../../../../../inc/djinterp/modules/interp/cpp/djins.hpp"  // run, add_djins
#include "../../../../../inc/djinterp/modules/interp/cpp/evaluate.hpp"  // the fold
#include "../../../../../inc/djinterp/modules/interp/cpp/language.hpp"  // the reader
#include "../../../../../inc/djinterp/tools/dawk/dframe.h"  // the awk frame


using djinterp::interp::DCommands;
using djinterp::interp::DOutcome;
using djinterp::interp::DRawBlocks;
using djinterp::interp::DScript;
using djinterp::interp::DValue;
using djinterp::interp::add_djins;
using djinterp::interp::evaluate;
using djinterp::interp::parse_script;
using djinterp::interp::raw_blocks;
using djinterp::interp::run;


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

/**
 * @brief Claims a file in the run's folder by a name no other run has, from
 *        a template, and writes a text to it: the suite's builds at each
 *        level run at once under ctest -j, each its own files.
 *
 * @param[in,out] _name    a template ending in six X's; receives the name.
 * @param[in]     _text    the text.
 * @param[in]     _length  how many bytes it has.
 * @return whether the file was made and written.
 */
static
bool
write_unique(
    char*       _name,
    const char* _text,
    std::size_t _length
)
{
    const int descriptor = d_file_temp_create(_name);

    // no name claimed
    if (descriptor < 0)
    {
        return false;
    }

    (void)d_file_close_fd(descriptor);

    return (d_file_write_all(_name,
                             _text,
                             _length) == 0);
}

/**
 * @brief Gives the suite's set: awk, registered once.
 *
 * @return the set; `nullptr` where awk was refused.
 */
static
const struct dj_djin_set*
awk_set()
{
    static const struct dj_djin* room[1];  // filled before it is read
    static struct dj_djin_set    set;      // filled before it is read
    static const bool            made    =
        ( (d_djin_set_init(&set,
                           room,
                           1u,
                           d_option_env_registry(),
                           nullptr) == D_DJIN_STATUS_OK) &&
          (d_djin_register(&set,
                           d_awk_djin_record()) == D_DJIN_STATUS_OK) );

    return (made) ? &set : nullptr;
}

/**
 * @brief Gives awk's `run` command.
 *
 * @return the command; the record's first, which is `run`.
 */
static
const struct dj_djin_command&
run_command()
{
    const struct dj_djin* const          awk   = d_awk_djin_record();
    const struct dj_djin_command* const  found =
        d_djin_command_find(awk,
                            "run",
                            3u);

    return (found != nullptr) ? *found : awk->commands[0];
}

/**
 * @brief Runs `awk run` with words and a value.
 *
 * @param[in] _argv   the words, `run` first.
 * @param[in] _input  the value it is given.
 * @return what it came to.
 */
static
DOutcome
awk(
    const std::vector<std::string>& _argv,
    const DValue&                   _input
)
{
    return run(*d_awk_djin_record(),
               run_command(),
               _argv,
               _input);
}

/**
 * @brief Makes the scripts' commands: the set's djins, and `lines`.
 *
 * @return the commands.
 */
static
DCommands
table()
{
    DCommands out;

    out.add("lines",
            [](const std::vector<std::string>&,
               const DValue&)
            {
                return DOutcome{ DValue::of_text("x y\nz w\n"), 0, "", 0u,
                                 0u };
            });

    // the djins, where the set was made
    if (awk_set() != nullptr)
    {
        add_djins(out,
                  *awk_set());
    }

    return out;
}

/**
 * @brief Whether an outcome is the value, status and message given.
 *
 * @param[in] _what     what came to it, for the note.
 * @param[in] _out      the outcome.
 * @param[in] _value    the value it should be.
 * @param[in] _status   the status it should be.
 * @param[in] _message  the message it should be.
 * @return `true` if it is.
 */
static
bool
came_to(
    const char*     _what,
    const DOutcome& _out,
    const DValue&   _value,
    int             _status,
    const char*     _message
)
{
    const bool held = ( (_out.result == _value)   &&
                        (_out.status == _status)  &&
                        (_out.message == _message) );

    // it came to something else: said
    if (!held)
    {
        D_TEST_NOTE("%s came to %s, status %d, message '%s'",
                    _what,
                    _out.result.show().c_str(),
                    _out.status,
                    _out.message.c_str());
    }

    return D_TEST_EXPECT(held);
}

/**
 * @brief Whether a text begins with another.
 *
 * @param[in] _what    what the text is, for the note.
 * @param[in] _text    the text.
 * @param[in] _prefix  what it should begin with.
 * @return `true` if it does.
 */
static
bool
begins(
    const char*        _what,
    const std::string& _text,
    const char*        _prefix
)
{
    const bool held = (_text.compare(0u,
                                     std::strlen(_prefix),
                                     _prefix) == 0);

    // it does not: said
    if (!held)
    {
        D_TEST_NOTE("%s does not begin with '%s': '%s'",
                    _what,
                    _prefix,
                    _text.c_str());
    }

    return D_TEST_EXPECT(held);
}


//==============================================================================
// 1.  A CALL
//==============================================================================

/*
d_tests_interp_awk_run
  `awk run` over a value.
  Tests the following:
  - the program is the first operand where no block or -f gives it, and
    what print writes is the outcome, a text
  - a text goes to awk whole, RS splitting it into records
  - -F sets FS, and -v a variable, before the run starts
  - a list is a record for each item: a text as it is, a number or a
    truth as its text
  - exit 0 is status 0, and exit 1 status 1, done and no
  - the awk frame's rows are given before the run, and -F wins over its
    FS
*/
bool
d_tests_interp_awk_run()
{
    bool held = D_TEST_EXPECT(awk_set() != nullptr);

    held = ( (came_to("{ print $1 }",
                      awk({ "run", "{ print $1 }" },
                          DValue::of_text("a b\nc d\n")),
                      DValue::of_text("a\nc\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("-F : { print $2 }",
                      awk({ "run", "-F", ":", "{ print $2 }" },
                          DValue::of_text("a:b\n")),
                      DValue::of_text("b\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("-v x=7 BEGIN { print x }",
                      awk({ "run", "-v", "x=7", "BEGIN { print x }" },
                          DValue()),
                      DValue::of_text("7\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("-v twice",
                      awk({ "run", "-v", "a=1", "-v", "b=2",
                            "BEGIN { print a + b }" },
                          DValue()),
                      DValue::of_text("3\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("a list's items",
                      awk({ "run", "{ print NR \":\" $1 }" },
                          DValue::of_list({ DValue::of_text("a b"),
                                            DValue::of_integer(3),
                                            DValue::of_truth(true) })),
                      DValue::of_text("1:a\n2:3\n3:1\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("exit 1",
                      awk({ "run", "BEGIN { exit 1 }" },
                          DValue()),
                      DValue(),
                      1,
                      "")) &&
             (held) );

    struct dj_option_env* const frame = d_awk_frame();

    held = ( (D_TEST_EXPECT( ( (d_option_env_put(frame,
                                                 "ofs=-").is_ok) &&
                               (d_option_env_put(frame,
                                                 "fs=,").is_ok) ) )) &&
             (held) );
    held = ( (came_to("awk.ofs and awk.fs set",
                      awk({ "run", "{ print $1, $2 }" },
                          DValue::of_text("a,b\n")),
                      DValue::of_text("a-b\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("-F over awk.fs",
                      awk({ "run", "-F", ":", "{ print $1, $2 }" },
                          DValue::of_text("a:b\n")),
                      DValue::of_text("a-b\n"),
                      0,
                      "")) &&
             (held) );
    d_option_env_clear(frame);

    return held;
}

/*
d_tests_interp_awk_refused
  What `awk run` refuses, and what it says.
  Tests the following:
  - no program is trouble, said
  - a program that does not parse is trouble, dawk's words the message
  - an exit past 1 is trouble
  - what the program writes to "/dev/stderr" is the message, its status
    its own
  - a list holding a list is refused before the run
*/
bool
d_tests_interp_awk_refused()
{
    const DOutcome none   = awk({ "run" },
                                DValue());
    const DOutcome broken = awk({ "run", "{ print ( }" },
                                DValue::of_text("a\n"));
    const DOutcome nested =
        awk({ "run", "{ print }" },
            DValue::of_list({ DValue::of_list({ DValue::of_text("a") }) }));
    bool           held   = true;

    held = ( (came_to("no program",
                      none,
                      DValue(),
                      2,
                      "awk run: no program: give one as a block, a text or "
                      "-f FILE")) &&
             (held) );
    held = ( (D_TEST_EXPECT(broken.status == 2)) &&
             (held) );
    held = ( (begins("a program that does not parse",
                     broken.message,
                     "awk run: ")) &&
             (held) );
    held = ( (came_to("exit 3",
                      awk({ "run", "BEGIN { exit 3 }" },
                          DValue()),
                      DValue(),
                      2,
                      "awk run: the program exited with 3")) &&
             (held) );
    held = ( (came_to("to /dev/stderr",
                      awk({ "run",
                            "BEGIN { print \"e\" > \"/dev/stderr\"; "
                            "print \"o\" }" },
                          DValue()),
                      DValue::of_text("o\n"),
                      0,
                      "e")) &&
             (held) );
    held = ( (came_to("a list in a list",
                      nested,
                      DValue(),
                      2,
                      "awk run: a list's items are texts, numbers or "
                      "truths")) &&
             (held) );

    return held;
}

/*
d_tests_interp_awk_file
  -f: the program read from a file.
  Tests the following:
  - the file's text is the program, and every operand is awk's
  - a file that cannot be read is trouble, said
*/
bool
d_tests_interp_awk_file()
{
    static const char program[] = "{ print $2 }\n";
    char              file[]    = "awk_tests_program_XXXXXX";
    bool              held      =
        D_TEST_EXPECT(write_unique(file,
                                   program,
                                   sizeof(program) - 1u));

    // no file written: nothing more to check
    if (!held)
    {
        return false;
    }

    held = ( (came_to("-f FILE",
                      awk({ "run", "-f", file },
                          DValue::of_text("a b\n")),
                      DValue::of_text("b\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("-f, a file that is not there",
                      awk({ "run", "-f", "awk_tests_no_such_file.awk" },
                          DValue()),
                      DValue(),
                      2,
                      "awk run: the program's file could not be read")) &&
             (held) );

    (void)d_file_remove(file);

    return held;
}


//==============================================================================
// 2.  A SCRIPT
//==============================================================================

/*
d_tests_interp_awk_read
  awk's raw blocks, read in a script.
  Tests the following:
  - `awk run` takes a raw block, its end found by dawk's scanner: a brace
    in one of awk's strings or regular expressions closes nothing
  - a block the text ends inside, in a string or not, is incomplete
  - one awk's lexer refuses, a string a newline ends, is an error and not
    incomplete
*/
bool
d_tests_interp_awk_read()
{
    const DRawBlocks raw = (awk_set() != nullptr)
                           ? raw_blocks(*awk_set())
                           : DRawBlocks();
    bool             held = D_TEST_EXPECT(static_cast<bool>(raw));

    // no resolver: nothing more to check
    if (!held)
    {
        return false;
    }

    const DScript braces  = parse_script("awk run { print \"}\" ; x = /}/ }",
                                         raw);
    const DScript open    = parse_script("awk run { print $1",
                                         raw);
    const DScript quoted  = parse_script("awk run { print \"a",
                                         raw);
    const DScript newline = parse_script("awk run { print \"a\nb\" }",
                                         raw);

    held = ( (D_TEST_EXPECT(braces.ok())) &&
             (held) );
    held = ( (D_TEST_EXPECT(braces.sexpr() ==
                            "cmd(awk, run, { print \"}\" ; x = /}/ })")) &&
             (held) );
    held = ( (D_TEST_EXPECT( ( (!open.ok()) &&
                               (open.incomplete()) ) )) &&
             (held) );
    held = ( (D_TEST_EXPECT( ( (!quoted.ok()) &&
                               (quoted.incomplete()) ) )) &&
             (held) );
    held = ( (D_TEST_EXPECT( ( (!newline.ok()) &&
                               (!newline.incomplete()) ) )) &&
             (held) );

    return held;
}

/*
d_tests_interp_awk_script
  awk in a script.
  Tests the following:
  - a raw block is `run`'s program, over the pipeline's value
  - a brace in one of its strings reaches awk as written
  - its output is the next stage's value
  - with no value, a run from a script reads nothing, standard input
    not
*/
bool
d_tests_interp_awk_script()
{
    const DCommands  table_of = table();
    const DRawBlocks raw      = (awk_set() != nullptr)
                                ? raw_blocks(*awk_set())
                                : DRawBlocks();

    bool held = D_TEST_EXPECT(static_cast<bool>(raw));

    held = ( (came_to("lines | awk run { print $2 }",
                      evaluate(parse_script("lines | awk run { print $2 }",
                                            raw),
                               table_of),
                      DValue::of_text("y\nw\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("lines | awk run { print \"}\" $1 }",
                      evaluate(parse_script("lines | "
                                            "awk run { print \"}\" $1 }",
                                            raw),
                               table_of),
                      DValue::of_text("}x\n}z\n"),
                      0,
                      "")) &&
             (held) );
    held = ( (came_to("lines | awk run { print $1 } | awk run { print NR }",
                      evaluate(parse_script("lines | awk run { print $1 } | "
                                            "awk run { print NR }",
                                            raw),
                               table_of),
                      DValue::of_text("1\n2\n"),
                      0,
                      "")) &&
             (held) );
    static const char record[] = "zzz\n";
    char              file[]   = "awk_tests_stdin_XXXXXX";
    const bool        written  = write_unique(file,
                                              record,
                                              sizeof(record) - 1u);

    held = ( (D_TEST_EXPECT(written)) &&
             (held) );

    // standard input, read from a file of one record
    if (written)
    {
        held = ( (D_TEST_EXPECT(d_file_reopen_stream(file,
                                                     "r",
                                                     stdin) != nullptr)) &&
                 (held) );
    }

    held = ( (came_to("awk run { print NR }, no value",
                      evaluate(parse_script("awk run { print NR }",
                                            raw),
                               table_of),
                      DValue(),
                      0,
                      "")) &&
             (held) );

    (void)d_file_reopen_stream("/dev/null",
                               "r",
                               stdin);
    (void)d_file_remove(file);

    return held;
}


//==============================================================================
// THE SUITE
//==============================================================================

// dj_tests_interp_awk
//   constant: the suite's sections, in the order they run.
static const struct dj_test_case_spec dj_tests_interp_awk[] =
{
    { "interp_awk_run",
      "awk run over a value: -F, -v, texts and lists, the status",
      d_tests_interp_awk_run, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_awk_refused",
      "no program, one that does not parse, an exit past 1, stderr",
      d_tests_interp_awk_refused, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_awk_file",
      "-f: the program read from a file",
      d_tests_interp_awk_file, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_awk_read",
      "awk's raw blocks read in a script, their end dawk's to find",
      d_tests_interp_awk_read, 0, NULL, NULL, __FILE__, __LINE__ },
    { "interp_awk_script",
      "awk in a script: a raw block over the pipeline's value",
      d_tests_interp_awk_script, 0, NULL, NULL, __FILE__, __LINE__ }
};

// dj_tests_interp_awk_blocks
//   constant: the suite's one block.
static const struct dj_test_block_spec dj_tests_interp_awk_blocks[] =
{
    { "awk",
      "awk's djin, run through the interpreter",
      dj_tests_interp_awk,
      sizeof(dj_tests_interp_awk) / sizeof(dj_tests_interp_awk[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

const struct dj_test_module_spec dj_tests_interp_awk_module =
{
    "interp",
    "awk's djin, run through the interpreter (awk_djin.h)",
    dj_tests_interp_awk_blocks,
    1u,
    NULL,
    NULL,
    NULL
};

#else  // below C++11

// below the interpreter's floor the module has no blocks
const struct dj_test_module_spec dj_tests_interp_awk_module =
{
    "interp",
    "awk's djin, run through the interpreter: none below C++11",
    NULL,
    0u,
    NULL,
    NULL,
    NULL
};


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

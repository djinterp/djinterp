/*******************************************************************************
* djinterp [math]                                           t_math_djin_face.cpp
*
* Tests for the math module's settings (math/c/settings.h) and its djin
* (math/c/math_djin.h), whose commands evaluate, simplify, differentiate,
* integrate and read a term.
*   - in every build of the language: that the settings are as many as the test
*     knows;
*   - where the language's calls for C are defined, D_CFG_MATH_EXPR_ENTRY 1
*     (cfg_expr.h), linked with the djin, the language, the interpreter and the
*     kit: each setting by its knob's name and default, and what it changes of
*     the language's options;
*   - the record, registered in a set, its commands and its settings;
*   - each command as a call: its answer as a value and as text, its status, and
*     what it says of a term, an operand or an option it does not take;
*   - each in a script of the command language: a raw block, a pipeline, and a
*     block left open;
*   - and as the command line runs one, with a term from standard input.
*   Build (from the repo root), at any level from C++98, as
* scripts/ci/check_math_tests.sh builds it, its compiled tier with the knob, the
* sources of the djin, the language and the interpreter, and the C units they
* call, each compiled first as C99:
*     cc -std=c99 -D_XOPEN_SOURCE=700 -Iinc -c <the C units>
*     c++ -std=c++11 -DD_CFG_MATH_EXPR_COMPILED=1 -Iinc                       \
*         tests/djinterp/modules/math/cpp/t_math_djin_face.cpp                \
*         src/djinterp/modules/math/cpp/expr/expr_entry.cpp                   \
*         src/djinterp/modules/math/cpp/expr/expr.cpp                         \
*         src/djinterp/modules/interp/cpp/[a-z]*.cpp                          \
*         *.o -o t_djin
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/t_math_djin_face.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/math/c/settings.h"  // the settings
#include "../../../../../inc/djinterp/modules/math/config/cpp/expr/cfg_expr.h"  // the knob
// std
#include <cstdio>  // std::fclose, std::printf, stdin
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64


// D_TESTS_KNOWN
//   constant: how many settings this test knows.
#define D_TESTS_KNOWN 46

// D_TESTS_SETTINGS
//   constant: how many the module has; or those known, where the option core has
// none, for want of a 64-bit integer.
#if RE_STD_HAS_INT64
    #define D_TESTS_SETTINGS static_cast<int>(d_math_settings)
#else
    #define D_TESTS_SETTINGS D_TESTS_KNOWN
#endif  // RE_STD_HAS_INT64

namespace
{
    long g_checks   = 0;
    long g_failures = 0;

    //==========================================================================
    // 1.  REPORTING
    //==========================================================================

    // d_tests_expect
    //   one check, reported where it fails.
    void
    d_tests_expect(
        bool        _ok,
        const char* _what,
        int         _line
    )
    {
        ++g_checks;

        // report the first few failures with what was checked, and where
        if (!_ok)
        {
            ++g_failures;

            if (g_failures <= 40)
            {
                std::printf("  FAIL line %d: %s\n", _line, _what);
            }
        }

        return;
    }

    #define D_TESTS_EXPECT(ok, what)                                          \
        d_tests_expect((ok), (what), __LINE__)

    // d_tests_count
    //   the settings the table has: one more, and this file's own table wants
    // its row.
    void
    d_tests_count()
    {
        D_TESTS_EXPECT( (D_TESTS_SETTINGS == D_TESTS_KNOWN),
                        "the settings, as many as the test knows");

        return;
    }
}  // namespace

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER)  &&                                      \
      (D_CFG_MATH_EXPR_ENTRY)          &&                                      \
      (RE_STD_HAS_INT64) )

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::strcmp, std::strlen
#include <string>   // std::string, std::to_string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_close_fd
#include "../../../../../inc/djinterp/c/filesys/file_io.h"    // d_file_write_all
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_reopen_stream
#include "../../../../../inc/djinterp/c/filesys/file_ops.h"   // d_file_remove
#include "../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_file_temp_create
#include "../../../../../inc/djinterp/c/option/option_env.h"  // the frame
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // the registry
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // a call's values
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_sink
#include "../../../../../inc/djinterp/modules/interp/c/djin.h"  // the set
#include "../../../../../inc/djinterp/modules/interp/cpp/djins.hpp"  // run, add_djins
#include "../../../../../inc/djinterp/modules/interp/cpp/evaluate.hpp"  // the fold
#include "../../../../../inc/djinterp/modules/interp/cpp/language.hpp"  // the reader
#include "../../../../../inc/djinterp/modules/math/c/math_djin.h"  // the djin
#include "../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_parser.h"  // a command line
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t,
                                                              // re_std::uint32_t

namespace i = djinterp::interp;

namespace
{
    //==========================================================================
    // 2.  THE SETTINGS
    //==========================================================================

    // d_tests_setting
    //   struct: a setting: its name; a value that is not its default, as text;
    // and what d_tests_read gives of it then.
    struct d_tests_setting
    {
        const char* name;
        const char* value;
        const char* read;
    };

    // g_settings
    //   each setting, in the table's order.
    const d_tests_setting g_settings[] =
    {
        { "expr_implied_multiplication",  "true",      "1" },
        { "expr_absolute_bars",           "true",      "1" },
        { "expr_declare_after",           "false",     "0" },
        { "expr_declare_where",           "true",      "1" },
        { "expr_declare_before",          "true",      "1" },
        { "expr_declare_inline",          "true",      "1" },
        { "expr_declare_word",            "given",     "given" },
        { "expr_redeclare",               "keep_last", "2" },
        { "expr_real_results",            "true",      "1" },
        { "expr_precision",               "needed",    "4" },
        { "expr_precision_units",         "11",        "11" },
        { "expr_summation",               "pairs",     "3" },
        { "expr_sum_terms",               "12",        "12" },
        { "expr_failure",                 "error",     "2" },
        { "expr_series",                  "levin",     "2" },
        { "expr_series_terms",            "13",        "13" },
        { "expr_series_precision",        "own",       "1" },
        { "expr_series_tolerance",        "0.25",      "0.250000" },
        { "expr_series_epsilons",         "14",        "14" },
        { "expr_series_scale",            "terms",     "2" },
        { "expr_series_exact",            "false",     "0" },
        { "expr_limit",                   "numeric",   "1" },
        { "expr_limit_side",              "left",      "2" },
        { "expr_limit_precision",         "wide",      "2" },
        { "expr_limit_step",              "0.5",       "0.500000" },
        { "expr_limit_tolerance",         "0.125",     "0.125000" },
        { "expr_limit_epsilons",          "15",        "15" },
        { "expr_limit_steps",             "17",        "17" },
        { "expr_limit_generic",           "true",      "1" },
        { "expr_quadrature",              "romberg",   "4" },
        { "expr_quadrature_subintervals", "18",        "18" },
        { "expr_quadrature_levels",       "19",        "19" },
        { "expr_quadrature_pieces",       "20",        "20" },
        { "expr_quadrature_points",       "21",        "21" },
        { "expr_quadrature_precision",    "own",       "1" },
        { "expr_quadrature_tolerance",    "-0.5",      "-0.500000" },
        { "expr_quadrature_epsilons",     "22",        "22" },
        { "expr_quadrature_scale",        "answer",    "1" },
        { "expr_quadrature_exact",        "false",     "0" },
        { "expr_quadrature_exact_steps",  "23",        "23" },
        { "expr_derivative_form",         "fraction",  "3" },
        { "expr_antiderivative_logarithm", "plain",    "2" },
        { "expr_antiderivative_generic",  "cases",     "3" },
        { "expr_antiderivative_proved",   "false",     "0" },
        { "expr_antiderivative_steps",    "24",        "24" },
        { "eval_type",                    "double",    "3" }
    };

    // d_tests_number
    //   a number as text.
    template<typename Type>
    std::string
    d_tests_number(
        Type _x
    )
    {
        return std::to_string(_x);
    }

    // d_tests_read
    //   what a setting is in the language's options: a syntax's member, a
    // context's, a derivative's, an antiderivative's or eval's type, as text;
    // "?" for a name there is not.
    std::string
    d_tests_read(
        const std::string&                                _name,
        const struct dj_math_expr_syntax&                 _syntax,
        const struct dj_math_expr_context&                _context,
        const struct dj_math_expr_derivative_options&     _slope,
        const struct dj_math_expr_antiderivative_options& _found,
        enum dj_math_expr_type                            _type
    )
    {
        const struct dj_math_expr_series_options&     series   =
            _context.series;
        const struct dj_math_expr_limit_options&      limits   =
            _context.limits;
        const struct dj_math_expr_quadrature_options& integral =
            _context.integrals;
        const unsigned                                places   =
            _syntax.declarations;
        const std::vector<std::pair<std::string, std::string> > members =
        {
            { "expr_implied_multiplication",
              d_tests_number(static_cast<int>(
                  _syntax.implied_multiplication)) },
            { "expr_absolute_bars",
              d_tests_number(static_cast<int>(_syntax.absolute_bars)) },
            { "expr_declare_after",
              d_tests_number(static_cast<int>(
                  (places & D_MATH_EXPR_DECLARE_AFTER) != 0u)) },
            { "expr_declare_where",
              d_tests_number(static_cast<int>(
                  (places & D_MATH_EXPR_DECLARE_WHERE) != 0u)) },
            { "expr_declare_before",
              d_tests_number(static_cast<int>(
                  (places & D_MATH_EXPR_DECLARE_BEFORE) != 0u)) },
            { "expr_declare_inline",
              d_tests_number(static_cast<int>(
                  (places & D_MATH_EXPR_DECLARE_INLINE) != 0u)) },
            { "expr_declare_word",     _syntax.declaration_word },
            { "expr_redeclare",        d_tests_number(_syntax.redeclaration) },
            { "expr_real_results",
              d_tests_number(static_cast<int>(_context.real_results)) },
            { "expr_precision",        d_tests_number(_context.precision) },
            { "expr_precision_units",
              d_tests_number(_context.precision_units) },
            { "expr_summation",        d_tests_number(_context.summation) },
            { "expr_sum_terms",        d_tests_number(_context.most_terms) },
            { "expr_failure",          d_tests_number(_context.failures) },
            { "expr_series",           d_tests_number(series.method) },
            { "expr_series_terms",     d_tests_number(series.terms) },
            { "expr_series_precision", d_tests_number(series.precision) },
            { "expr_series_tolerance", d_tests_number(series.tolerance) },
            { "expr_series_epsilons",  d_tests_number(series.epsilons) },
            { "expr_series_scale",     d_tests_number(series.relative_to) },
            { "expr_series_exact",
              d_tests_number(static_cast<int>(series.exact)) },
            { "expr_limit",            d_tests_number(limits.method) },
            { "expr_limit_side",       d_tests_number(limits.side) },
            { "expr_limit_precision",  d_tests_number(limits.precision) },
            { "expr_limit_step",       d_tests_number(limits.step) },
            { "expr_limit_tolerance",  d_tests_number(limits.tolerance) },
            { "expr_limit_epsilons",   d_tests_number(limits.epsilons) },
            { "expr_limit_steps",      d_tests_number(limits.steps) },
            { "expr_limit_generic",
              d_tests_number(static_cast<int>(limits.generic)) },
            { "expr_quadrature",       d_tests_number(integral.rule) },
            { "expr_quadrature_subintervals",
              d_tests_number(integral.subintervals) },
            { "expr_quadrature_levels",
              d_tests_number(integral.levels) },
            { "expr_quadrature_pieces",
              d_tests_number(integral.pieces) },
            { "expr_quadrature_points",
              d_tests_number(integral.points) },
            { "expr_quadrature_precision",
              d_tests_number(integral.precision) },
            { "expr_quadrature_tolerance",
              d_tests_number(integral.tolerance) },
            { "expr_quadrature_epsilons",
              d_tests_number(integral.epsilons) },
            { "expr_quadrature_scale",
              d_tests_number(integral.relative_to) },
            { "expr_quadrature_exact",
              d_tests_number(static_cast<int>(integral.exact)) },
            { "expr_quadrature_exact_steps",
              d_tests_number(integral.exact_steps) },
            { "expr_derivative_form",  d_tests_number(_slope.form) },
            { "expr_antiderivative_logarithm",
              d_tests_number(_found.logarithm) },
            { "expr_antiderivative_generic",
              d_tests_number(_found.generic) },
            { "expr_antiderivative_proved",
              d_tests_number(static_cast<int>(_found.proved)) },
            { "expr_antiderivative_steps",
              d_tests_number(_found.steps) },
            { "eval_type",
              d_tests_number(static_cast<int>(_type)) }
        };

        // the member of that name
        for (std::size_t k = 0u; k < members.size(); ++k)
        {
            if (members[k].first == _name)
            {
                return members[k].second;
            }
        }

        return "?";
    }

    // d_tests_in_force
    //   what a setting is in the options the settings in force give.
    std::string
    d_tests_in_force(
        const std::string& _name
    )
    {
        return d_tests_read(_name,
                            d_math_settings_syntax(),
                            d_math_settings_context(),
                            d_math_settings_derivative(),
                            d_math_settings_antiderivative(),
                            d_math_settings_eval_type());
    }

    // d_tests_knob_of
    //   the knob a setting is named for: D_CFG_MATH_ and its name in capitals.
    std::string
    d_tests_knob_of(
        const std::string& _name
    )
    {
        std::string knob = "D_CFG_MATH_";

        // each letter, a capital
        for (std::size_t k = 0u; k < _name.size(); ++k)
        {
            knob += static_cast<char>(
                ( (_name[k] >= 'a') && (_name[k] <= 'z') )
                    ? (_name[k] - 'a') + 'A'
                    : _name[k]);
        }

        return knob;
    }

    // d_tests_settings
    //   the frame: its rows, each named as its knob is and by default what the
    // language does; and each changed, alone, by its name.
    void
    d_tests_settings()
    {
        struct dj_option_env* const frame  = d_math_djin();
        std::string                 unread;
        std::string                 unnamed;
        std::string                 other;
        std::string                 unset;
        std::size_t                 knobs  = 0u;

        D_TESTS_EXPECT(d_option_env_verify(frame).is_ok,
                       "each row well formed, and no name twice");

        // each setting: its name, its default, and a value of its own
        for (std::size_t k = 0u; k < sizeof(g_settings) / sizeof(g_settings[0]);
             ++k)
        {
            const d_tests_setting&                setting = g_settings[k];
            const std::string                     name    = setting.name;
            const struct dj_option_env_var* const row     =
                d_option_env_var_at(frame,
                                    D_OPTION_ENV_ID(
                                        frame->depth,
                                        static_cast<re_std::uint32_t>(k)));
            const std::string                     given   =
                d_tests_read(name,
                             d_math_expr_syntax_default(),
                             d_math_expr_context_default(),
                             d_math_expr_derivative_options_default(),
                             d_math_expr_antiderivative_options_default(),
                             D_MATH_EXPR_TYPE_VALUE);

            // another row in its place, or a knob of another name
            if ( (row == D_NULLPTR)        ||
                 (name != row->name)       ||
                 (row->help == D_NULLPTR)  ||
                 ( (row->knob != D_NULLPTR) &&
                   (d_tests_knob_of(name) != row->knob) ) )
            {
                unnamed += name + " ";

                continue;
            }

            knobs += ( (row->knob != D_NULLPTR) ? 1u : 0u );
            unset += ( (d_tests_in_force(name) == given) ? "" : name + " " );

            const std::string                     word    =
                std::string(setting.name) + "=" + setting.value;

            unread += ( ( (d_option_env_put(frame, word.c_str()).is_ok)  &&
                          (d_tests_in_force(name) == setting.read)       &&
                          (given != setting.read) )
                            ? ""
                            : name + " " );

            // the others as they were
            for (std::size_t n = 0u;
                 n < sizeof(g_settings) / sizeof(g_settings[0]);
                 ++n)
            {
                const std::string beside = g_settings[n].name;

                const std::string before =
                    d_tests_read(beside,
                                 d_math_expr_syntax_default(),
                                 d_math_expr_context_default(),
                                 d_math_expr_derivative_options_default(),
                                 d_math_expr_antiderivative_options_default(),
                                 D_MATH_EXPR_TYPE_VALUE);

                other += ( ( (n == k) ||
                             (d_tests_in_force(beside) == before) )
                               ? ""
                               : name + " changed " + beside + "; " );
            }

            d_option_env_clear(frame);
        }

        D_TESTS_EXPECT( (unnamed.empty()), unnamed.c_str());
        D_TESTS_EXPECT( (knobs == 41u),
                        "each row its knob's, but for the five with none");
        D_TESTS_EXPECT( (unset.empty()), unset.c_str());
        D_TESTS_EXPECT( (unread.empty()), unread.c_str());
        D_TESTS_EXPECT( (other.empty()), other.c_str());
        D_TESTS_EXPECT( (!d_option_env_put(frame,
                                           "expr_series_terms=0").is_ok)  &&
                        (!d_option_env_put(frame,
                                           "expr_limit=guess").is_ok)     &&
                        (!d_option_env_put(frame,
                                           "eval_type=quad").is_ok),
                        "a count below its least, and a choice there is not, "
                        "refused");
        d_option_env_clear(frame);

        return;
    }

    //==========================================================================
    // 3.  THE RECORD
    //==========================================================================

    // d_tests_set
    //   the suite's set: math's djin, registered once.
    const struct dj_djin_set&
    d_tests_set()
    {
        static const struct dj_djin* room[1];  // filled before it is read
        static struct dj_djin_set    set;      // filled before it is read
        static const bool            made =
            ( (d_djin_set_init(&set,
                               room,
                               1u,
                               d_option_env_registry(),
                               D_NULLPTR) == D_DJIN_STATUS_OK) &&
              (d_djin_register(&set,
                               d_math_djin_record()) == D_DJIN_STATUS_OK) );

        static_cast<void>(made);

        return set;
    }

    // d_tests_keep
    //   a sink's write: into a std::string.
    std::size_t
    d_tests_keep(
        void*       _context,
        const void* _data,
        std::size_t _size
    )
    {
        static_cast<std::string*>(_context)->append(
            static_cast<const char*>(_data),
            _size);

        return _size;
    }

    // d_tests_record
    //   the record: what a program lists, describes and sets by name.
    void
    d_tests_record()
    {
        const struct dj_djin* const     math   = d_math_djin_record();
        const struct dj_djin_set&       set    = d_tests_set();
        static const char* const        names[] =
            { "eval", "simplify", "diff", "integrate", "parse" };
        std::string                     text;
        const struct dj_pack_sink       sink   = { d_tests_keep, &text };
        std::size_t                     offset = 0u;
        bool                            whole  = (math->command_count == 5u);

        D_TESTS_EXPECT( (d_djin_set_count(&set) == 1u)               &&
                        (d_djin_set_find(&set, "math", 4u) == math)  &&
                        (math->settings == d_math_djin())            &&
                        (std::strcmp(math->settings->name,
                                     "math") == 0),
                        "registered, its settings the module's");

        // each command, with what it needs
        for (std::size_t k = 0u; k < 5u; ++k)
        {
            const struct dj_djin_command* const command =
                d_djin_command_find(math,
                                    names[k],
                                    std::strlen(names[k]));

            whole = ( (command != D_NULLPTR)          &&
                      (command->define != D_NULLPTR)  &&
                      (command->run != D_NULLPTR)     &&
                      (command->block ==
                           static_cast<re_std::uint32_t>(
                               D_DJIN_BLOCK_RAW))     &&
                      (command->block_end ==
                           d_math_djin_block_end)     &&
                      (whole) );
        }

        D_TESTS_EXPECT(whole, "its five commands, each of a raw block");
        D_TESTS_EXPECT( (d_djin_write_description(math, sink) == 0)  &&
                        (text.find("math.expr_series_terms") !=
                             std::string::npos)                      &&
                        (text.find("D_CFG_MATH_EXPR_SERIES_TERMS") !=
                             std::string::npos)                      &&
                        (text.find("differentiate") !=
                             std::string::npos),
                        "its description: the commands, the settings and their "
                        "knobs");
        D_TESTS_EXPECT( (d_option_env_registry_load(
                             d_option_env_registry(),
                             "math.expr_sum_terms = 5\n",
                             D_OPTION_ENV_SOURCE_FILE,
                             &offset).is_ok)                            &&
                        (d_math_settings_context().most_terms == 5u),
                        "a setting by its full name, from a file's text");
        d_option_env_clear(d_math_djin());
        D_TESTS_EXPECT( (!d_math_register(D_NULLPTR).is_ok),
                        "the frame, in the registry already");

        return;
    }

    //==========================================================================
    // 4.  A CALL
    //==========================================================================

    // d_tests_call
    //   a command run with words and a value, as the language runs it.
    i::DOutcome
    d_tests_call(
        const std::vector<std::string>& _words,
        const i::DValue&                _input = i::DValue()
    )
    {
        const struct dj_djin* const         math    = d_math_djin_record();
        const struct dj_djin_command* const command =
            d_djin_command_find(math,
                                _words[0].c_str(),
                                _words[0].size());

        return i::run(*math,
                      *command,
                      _words,
                      _input);
    }

    // d_tests_came
    //   whether an outcome is a value, with its status, and with _said said,
    // or nothing.
    bool
    d_tests_came(
        const i::DOutcome& _outcome,
        const i::DValue&   _value,
        int                _status = 0,
        const std::string& _said   = std::string()
    )
    {
        const bool came = ( (_outcome.result == _value)   &&
                            (_outcome.status == _status)  &&
                            (_outcome.message == _said) );

        if (!came)
        {
            std::printf("  came to %s, %d, '%s'\n",
                        _outcome.result.show().c_str(),
                        _outcome.status,
                        _outcome.message.c_str());
        }

        return came;
    }

    // d_tests_said
    //   whether an outcome is trouble, with no value, and what was said.
    bool
    d_tests_said(
        const i::DOutcome& _outcome,
        const std::string& _message
    )
    {
        const bool said = ( (_outcome.result == i::DValue())  &&
                            (_outcome.status == 2)            &&
                            (_outcome.message == _message) );

        if (!said)
        {
            std::printf("  came to %s, %d, '%s'\n",
                        _outcome.result.show().c_str(),
                        _outcome.status,
                        _outcome.message.c_str());
        }

        return said;
    }

    // d_tests_eval
    //   `math eval`: a term's value, in each kind a call's value has.
    void
    d_tests_eval()
    {
        typedef i::DValue value;

        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval", "2 + 2" }),
                                      value::of_integer(4)))          &&
                        (d_tests_came(d_tests_call({ "eval", "1/3" }),
                                      value::of_text("1/3")))         &&
                        (d_tests_came(d_tests_call({ "eval", "--",
                                                     "-1/2" }),
                                      value::of_text("-1/2")))        &&
                        (d_tests_came(d_tests_call({ "eval", "sqrt(-4)" }),
                                      value::of_text("0 + 2 * im")))  &&
                        (d_tests_came(d_tests_call({ "eval", "[1, 2] * 2" }),
                                      value::of_text("[2, 4]")))      &&
                        (d_tests_came(d_tests_call({ "eval", "sqrt(2)" }),
                                      value::of_real(1.4142135623730951))),
                        "an integer, a real, and as text what is neither");
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval", "2 < 3" }),
                                      value::of_truth(true)))  &&
                        (d_tests_came(d_tests_call({ "eval", "2 > 3" }),
                                      value::of_truth(false),
                                      1)),
                        "a truth, and a status of 1 where it is false");
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval", "a * x ^ 2",
                                                     "x=1/2", "a=x + 3/2" }),
                                      value::of_text("1/2")))  &&
                        (d_tests_came(d_tests_call({ "eval", "x", "x=1",
                                                     "x=2" }),
                                      value::of_integer(2)))   &&
                        (d_tests_came(d_tests_call({ "eval", "x = 2",
                                                     "x=2" }),
                                      value::of_truth(true)))  &&
                        (d_tests_came(d_tests_call({ "eval", "A * v",
                                                     "A=[1, 2; 3, 4]",
                                                     "v=[1; 1]" }),
                                      value::of_text("[3; 7]"))),
                        "its variables' values, each a term of those before "
                        "it");
        // the types' own thirds are written out, since an x87 divides here in
        // registers wider than either
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval", "-t", "double",
                                                     "1/3" }),
                                      value::of_real(0.3333333333333333)))  &&
                        (d_tests_came(d_tests_call({ "eval",
                                                     "--type=float",
                                                     "1/3" }),
                                      value::of_real(0.3333333432674408)))  &&
                        (d_tests_came(d_tests_call({ "eval", "-t",
                                                     "long_double",
                                                     "1/4" }),
                                      value::of_real(0.25))),
                        "in the type asked for");
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval",
                                                     "integral(exp(-x ^ 2), x, "
                                                     "-inf, inf)" }),
                                      value::of_real(1.7724538509055161)))  &&
                        (d_tests_came(d_tests_call({ "eval", "-t", "double",
                                                     "integral(sin(a * x) / x, "
                                                     "x, 0, inf)", "a=3" }),
                                      value::of_real(1.5707963267948966))),
                        "an integral, over an infinite range");
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval", "x=3" },
                                                   value::of_text("x ^ 2")),
                                      value::of_integer(9)))   &&
                        (d_tests_came(d_tests_call({ "eval" },
                                                   value::of_integer(7)),
                                      value::of_integer(7)))   &&
                        (d_tests_came(d_tests_call({ "eval" },
                                                   value::of_real(0.1)),
                                      value::of_real(0.1)))    &&
                        (d_tests_came(d_tests_call({ "eval" },
                                                   value::of_truth(true)),
                                      value::of_truth(true)))  &&
                        (d_tests_came(d_tests_call({ "eval", "1 + 1" },
                                                   value::of_text("x")),
                                      value::of_integer(2))),
                        "the call's value as the term, where no operand is it");

        return;
    }

    // d_tests_refusals
    //   what `math eval` says of what it does not take.
    void
    d_tests_refusals()
    {
        typedef i::DValue value;

        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval", "1 + ) 2" }),
                                      "math eval: ')' closes no bracket\n"
                                      "    1 + ) 2\n"
                                      "        ^"))   &&
                        (d_tests_said(d_tests_call({ "eval",
                                                     "1 +\n\t(2 $" }),
                                      "math eval: no token begins with '$'\n"
                                      "    \t(2 $\n"
                                      "    \t   ^"))  &&
                        (d_tests_said(d_tests_call({ "eval", "x" }),
                                      "math eval: the variable x is bound to "
                                      "no value")),
                        "a term that is none, its place marked, on the line it "
                        "is in; and one of a variable with no value");
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval", "1 / 0" }),
                                      "math eval: the term has no value: a "
                                      "pole, as 1 / 0 is"))         &&
                        (d_tests_said(d_tests_call({ "eval", "0 / 0" }),
                                      "math eval: the term has no value: no "
                                      "number, as 0 / 0 is none"))  &&
                        (d_tests_said(d_tests_call({ "eval", "x + 1",
                                                     "x=log(0)" }),
                                      "math eval: x has no value: a pole, as "
                                      "1 / 0 is")),
                        "a term, and a variable's, of no value");
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval", "x", "5" }),
                                      "math eval: '5' gives no variable a "
                                      "value: NAME=VALUE does"))  &&
                        (d_tests_said(d_tests_call({ "eval", "x",
                                                     "x=(2" }),
                                      "math eval: '(' is never closed\n"
                                      "    (2\n"
                                      "    ^"))                   &&
                        (d_tests_said(d_tests_call({ "eval", "-t", "quad",
                                                     "1" }),
                                      "math eval: a type is value, float, "
                                      "double or long_double")),
                        "an operand that gives no value, one whose term is "
                        "none, and a type there is not");
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval" }),
                                      "math eval: no term: give one as a "
                                      "block, a text or the value"))      &&
                        (d_tests_said(d_tests_call(
                                          { "eval" },
                                          value::of_list({ value() })),
                                      "math eval: the value given is no term: "
                                      "a text or a number is")),
                        "no term, and a value that is none");

        return;
    }

    // d_tests_rewrites
    //   `math simplify`, `math parse` and `math diff`: a term's.
    void
    d_tests_rewrites()
    {
        typedef i::DValue value;

        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "simplify",
                                                     "x + x" }),
                                      value::of_text("2 * x")))            &&
                        (d_tests_came(d_tests_call({ "simplify",
                                                     "sqrt(x ^ 2); "
                                                     "x: real" }),
                                      value::of_text("abs(x); x: real")))  &&
                        (d_tests_came(d_tests_call({ "parse",
                                                     "((a)+(b*c))" }),
                                      value::of_text("a + b * c")))        &&
                        (d_tests_came(d_tests_call({ "parse" },
                                                   value::of_integer(3)),
                                      value::of_text("3"))),
                        "a term simplified, and one as the language writes it");
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "diff", "x ^ 3" }),
                                      value::of_text("3 * x ^ 2")))   &&
                        (d_tests_came(d_tests_call({ "diff", "x * y",
                                                     "y" }),
                                      value::of_text("x")))           &&
                        (d_tests_came(d_tests_call({ "diff", "-v", "x",
                                                     "x * y" }),
                                      value::of_text("y")))           &&
                        (d_tests_came(d_tests_call({ "diff", "-n", "3",
                                                     "x ^ 5" }),
                                      value::of_text("60 * x ^ 2")))  &&
                        (d_tests_came(d_tests_call({ "diff", "-n", "0",
                                                     "x ^ 5" }),
                                      value::of_text("x ^ 5")))       &&
                        (d_tests_came(d_tests_call({ "diff",
                                                     "--variable=y" },
                                                   value::of_text("x * y")),
                                      value::of_text("x"))),
                        "a term's derivative, by its only variable or the one "
                        "named, as many times as asked");
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "diff", "x * y" }),
                                      "math diff: the term has more than one "
                                      "variable, x and y: name one"))  &&
                        (d_tests_said(d_tests_call({ "diff", "3" }),
                                      "math diff: the term has no variable: "
                                      "name one"))                     &&
                        (d_tests_said(d_tests_call({ "diff", "x", "x ^ 2" }),
                                      "math diff: 'x ^ 2' is no variable's "
                                      "name"))                         &&
                        (d_tests_said(d_tests_call({ "diff", "-v", "x", "x",
                                                     "x" }),
                                      "math diff: one variable, not more")),
                        "no variable, more than one, and one that is no name");
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "diff", "-n", "2x",
                                                     "x" }),
                                      "math diff: an order is a whole number "
                                      "from 0"))  &&
                        (d_tests_said(d_tests_call({ "diff", "-n",
                                                     "99999999999", "x" }),
                                      "math diff: an order is a whole number "
                                      "from 0"))  &&
                        (d_tests_call({ "diff", "abs(x)" }).status == 2),
                        "an order that is none, and a term with no "
                        "derivative");

        return;
    }

    // d_tests_integrates
    //   `math integrate`: a term's antiderivative, and its integral between
    // two terms.
    void
    d_tests_integrates()
    {
        typedef i::DValue value;

        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "integrate",
                                                     "x * exp(x)" }),
                                      value::of_text("(x - 1) * exp(x)")))  &&
                        (d_tests_came(d_tests_call({ "integrate", "x * y",
                                                     "y" }),
                                      value::of_text("x * y ^ 2 / 2")))     &&
                        (d_tests_came(d_tests_call({ "integrate", "-v", "t" },
                                                   value::of_text("cos(t)")),
                                      value::of_text("sin(t)"))),
                        "a term's antiderivative, by its only variable or the "
                        "one named");
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "integrate", "--from",
                                                     "0", "--to", "1",
                                                     "x ^ 2" }),
                                      value::of_text("(1/3)")))  &&
                        (d_tests_came(d_tests_call({ "integrate",
                                                     "--from=-inf", "--to=inf",
                                                     "1 / (1 + x ^ 2)" }),
                                      value::of_text("pi")))     &&
                        (d_tests_came(d_tests_call({ "integrate", "-a", "0",
                                                     "-b", "a", "-v", "x",
                                                     "sin(x)" }),
                                      value::of_text("1 - cos(a)"))),
                        "its integral between two terms");
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "integrate", "--from",
                                                     "0", "x" }),
                                      "math integrate: both bounds, or "
                                      "neither"))                          &&
                        (d_tests_said(d_tests_call({ "integrate", "x * y" }),
                                      "math integrate: the term has more than "
                                      "one variable, x and y: name one"))  &&
                        (d_tests_call({ "integrate", "--from=0", "--to=1 +",
                                        "x" }).status == 2)                &&
                        (d_tests_call({ "integrate", "exp(-x ^ 2)" })
                             .status == 2)                                 &&
                        (d_tests_call({ "integrate", "--from=0", "--to=1",
                                        "1 / x" }).status == 2),
                        "one bound alone, no variable named, a bound that is "
                        "no term, and none the rules find");
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "integrate", "x ^ n",
                                                     "x" }),
                                      value::of_text("x ^ (n + 1) / (n + 1)"),
                                      0,
                                      "math integrate: taken not to be 0: "
                                      "n + 1"))                            &&
                        (d_tests_came(d_tests_call({ "integrate", "--from=1",
                                                     "--to=2", "-v", "x",
                                                     "x ^ n + exp(a * x)" }),
                                      value::of_text(
                                          "2 ^ (n + 1) / (n + 1) + exp(a * 2) "
                                          "/ a - (1 / (n + 1) + exp(a) / a)"),
                                      0,
                                      "math integrate: taken not to be 0: "
                                      "n + 1, a")),
                        "what an answer took not to be 0, said beside it");

        return;
    }

    //==========================================================================
    // 5.  A SCRIPT
    //==========================================================================

    // d_tests_script
    //   a script's outcome, its raw blocks read as math's.
    i::DOutcome
    d_tests_script(
        const char* _text
    )
    {
        i::DCommands commands;

        i::add_djins(commands,
                     d_tests_set());

        return i::evaluate(i::parse_script(_text,
                                           i::raw_blocks(d_tests_set())),
                           commands);
    }

    // d_tests_scripts
    //   the commands in the command language.
    void
    d_tests_scripts()
    {
        typedef i::DValue value;

        D_TESTS_EXPECT( (d_tests_came(d_tests_script(
                                          "math eval { x ^ 2 + 1 } x=3"),
                                      value::of_integer(10)))            &&
                        (d_tests_came(d_tests_script(
                                          "math diff { x ^ 3 * y } x"),
                                      value::of_text("3 * x ^ 2 * y")))  &&
                        (d_tests_came(d_tests_script(
                                          "math integrate { 2 * x } x"),
                                      value::of_text("x ^ 2")))          &&
                        (d_tests_came(d_tests_script(
                                          "math simplify { x + x }"),
                                      value::of_text("2 * x"))),
                        "a term as a raw block, and the operands after it");
        D_TESTS_EXPECT( (d_tests_came(d_tests_script(
                                          "math diff 'x ^ 3' | math eval x=2"),
                                      value::of_integer(12)))  &&
                        (d_tests_came(d_tests_script(
                                          "math parse 'x * y' | "
                                          "math diff -v y"),
                                      value::of_text("x")))    &&
                        (d_tests_came(d_tests_script(
                                          "math eval 'sum(k ^ 2, k, 1, 10)' "
                                          "== 385"),
                                      value::of_truth(true)))  &&
                        (d_tests_came(d_tests_script(
                                          "math eval '1 > 2' or "
                                          "math eval '2 > 1'"),
                                      value::of_truth(true))),
                        "one command's answer another's term, a number's "
                        "comparison, and a truth's");
        D_TESTS_EXPECT( (d_tests_said(d_tests_script("math parse { x } y"),
                                      "math parse: one term: the block is "
                                      "it"))                              &&
                        (d_tests_said(d_tests_script(
                                          "math parse { x } { y }"),
                                      "math parse: one term, so one block")),
                        "a block, and another term");
        D_TESTS_EXPECT( (i::parse_script("math eval { 1 + ",
                                         i::raw_blocks(d_tests_set()))
                             .incomplete())                               &&
                        (!i::parse_script("math eval { 1 + ",
                                          i::raw_blocks(d_tests_set()))
                              .ok()),
                        "a block the text ends inside, incomplete");

        return;
    }

    // d_tests_choices
    //   the settings, by what they change of a command's answer.
    void
    d_tests_choices()
    {
        typedef i::DValue           value;
        struct dj_option_env* const frame = d_math_djin();

        static_cast<void>(d_option_env_put(frame,
                                           "expr_implied_multiplication=true"));
        static_cast<void>(d_option_env_put(frame, "eval_type=double"));
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval", "2x",
                                                     "x=1/6" }),
                                      value::of_real(0.3333333333333333)))  &&
                        (d_tests_came(d_tests_call({ "eval", "--type=value",
                                                     "2x", "x=1/6" }),
                                      value::of_text("1/3"))),
                        "2x, in double by the setting, and in values by the "
                        "option");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(frame, "expr_declare_after=false"));
        static_cast<void>(d_option_env_put(frame, "expr_declare_where=true"));
        static_cast<void>(d_option_env_put(frame, "expr_declare_word=given"));
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "simplify",
                                                     "sqrt(x ^ 2) given "
                                                     "x: real" }),
                                      value::of_text("abs(x) given "
                                                     "x: real"))),
                        "a text's domains, read and written after a word");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(frame,
                                           "expr_series_tolerance=2"));
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval", "1" }),
                                      "math eval: math.expr_series_tolerance "
                                      "must be from 0 to below 1")),
                        "a tolerance the language does not take, by name");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(frame, "expr_limit_tolerance=-1"));
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval", "1" }),
                                      "math eval: math.expr_limit_tolerance "
                                      "must be from 0 to below 1")),
                        "a limit's");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(frame, "expr_limit_step=-1"));
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval", "1" }),
                                      "math eval: math.expr_limit_step must be "
                                      "from 0")),
                        "and its step");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(frame,
                                           "expr_quadrature_tolerance=1"));
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "eval", "1" }),
                                      "math eval: "
                                      "math.expr_quadrature_tolerance must be "
                                      "below 1")),
                        "an integral's");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(frame,
                                           "expr_quadrature=trapezoid"));
        static_cast<void>(d_option_env_put(frame,
                                           "expr_quadrature_subintervals=2"));
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "eval",
                                                     "integral(x ^ 2, x, 0, "
                                                     "1)" }),
                                      value::of_real(0.375))),
                        "an integral by the rule the settings name");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(
            frame, "expr_antiderivative_logarithm=magnitude"));
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "integrate", "1 / x" }),
                                      value::of_text("log(abs(x))"))),
                        "an antiderivative's logarithm as the settings have "
                        "it");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(
            frame, "expr_antiderivative_generic=cases"));
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "integrate", "x ^ n",
                                                     "x" }),
                                      value::of_text(
                                          "piecewise(when(n = (-1), log(x)), "
                                          "otherwise(x ^ (n + 1) / (n + "
                                          "1)))"))),
                        "by cases, with nothing to say");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(
            frame, "expr_antiderivative_generic=refused"));
        D_TESTS_EXPECT( (d_tests_said(d_tests_call({ "integrate",
                                                     "1 / (x ^ 2 - a ^ 2)",
                                                     "x" }),
                                      "math integrate: expr_antiderivative: "
                                      "no antiderivative by the rules but one "
                                      "that divides by what may be 0\n"
                                      "math integrate: may be 0: a")),
                        "refused, and what for");
        d_option_env_clear(frame);
        static_cast<void>(d_option_env_put(frame,
                                           "expr_derivative_form=fraction"));
        D_TESTS_EXPECT( (d_tests_came(d_tests_call({ "diff",
                                                     "sin(x) / x" }),
                                      value::of_text("(x * cos(x) - sin(x)) / "
                                                     "x ^ 2"))),
                        "a derivative's form as the settings have it");
        d_option_env_clear(frame);

        return;
    }

    // d_tests_blocks
    //   a raw block's end.
    void
    d_tests_blocks()
    {
        static const char text[] = " {a} b } c";
        std::size_t       end    = 0u;

        D_TESTS_EXPECT( (d_math_djin_block_end(text,
                                               sizeof(text) - 1u,
                                               D_NULLPTR,
                                               D_NULLPTR,
                                               &end))   &&
                        (end == 7u)                     &&
                        (!d_math_djin_block_end(text,
                                                7u,
                                                D_NULLPTR,
                                                D_NULLPTR,
                                                &end))  &&
                        (!d_math_djin_block_end(D_NULLPTR,
                                                0u,
                                                D_NULLPTR,
                                                D_NULLPTR,
                                                &end)),
                        "the brace that closes a block, past one opened in it; "
                        "and none");

        return;
    }

    //==========================================================================
    // 6.  THE COMMAND LINE
    //==========================================================================

    // d_tests_command_line
    //   a command as the program runs it from the command line: its call has no
    // run_block, so that a term that is not given is standard input's.
    void
    d_tests_command_line()
    {
        // a name of its own, since the builds of this test run side by side
        char                                name[]  = "t_math_djin_XXXXXX";
        const int                           made    = d_file_temp_create(name);
        char                                verb[]  = "eval";
        char                                bound[] = "x=5";
        char* const                         argv[]  = { verb, bound };
        const struct dj_djin* const         math    = d_math_djin_record();
        const struct dj_djin_command* const command =
            d_djin_command_find(math,
                                "eval",
                                4u);
        std::string                         out;
        std::string                         err;
        const struct dj_pack_sink           outs    = { d_tests_keep, &out };
        const struct dj_pack_sink           errs    = { d_tests_keep, &err };
        struct dj_arg_parser                parser;  // filled before it is read
        struct dj_value                     value;   // filled before it is read
        int                                 status  = 2;

        D_TESTS_EXPECT( (made >= 0)                   &&
                        (d_file_close_fd(made) == 0)  &&
                        (d_file_write_all(name,
                                          "x ^ 2\n",
                                          6u) == 0)   &&
                        (d_file_reopen_stream(name,
                                              "r",
                                              stdin) != D_NULLPTR),
                        "standard input, from a file");
        d_value_init(&value);
        D_TESTS_EXPECT( (d_arg_parser_init(&parser,
                                           command->summary,
                                           "math eval") == D_ARG_OK)    &&
                        (command->define(D_NULLPTR,
                                         &parser.command) == D_ARG_OK)  &&
                        (d_arg_parser_parse(&parser,
                                            2,
                                            argv) == D_ARG_OK),
                        "a command line, parsed");

        struct dj_djin_call call =
        {
            static_cast<re_std::uint32_t>(sizeof(struct dj_djin_call)),
            D_NULLPTR,
            math,
            command,
            &parser.command,
            outs,
            errs,
            D_NULLPTR,
            &value,
            D_NULLPTR,
            0u,
            D_NULLPTR
        };

        status = command->run(&call);

        re_std::int64_t given = 0;

        D_TESTS_EXPECT( (status == 0)                          &&
                        (out == "25\n")                        &&
                        (err.empty())                          &&
                        (d_value_get_integer(&value, &given))  &&
                        (given == 25),
                        "a term from standard input: its value, and its text "
                        "with a newline");
        d_value_clear(&value);
        d_arg_parser_release(&parser);
        // closed first, as Windows removes no file that is open
        static_cast<void>(std::fclose(stdin));
        static_cast<void>(d_file_remove(name));

        return;
    }

    //==========================================================================
    // 7.  THE MODULE
    //==========================================================================

    // d_tests_module
    //   every part, from the language's floor.
    void
    d_tests_module()
    {
        d_tests_count();
        d_tests_settings();
        d_tests_record();
        d_tests_eval();
        d_tests_refusals();
        d_tests_rewrites();
        d_tests_integrates();
        d_tests_scripts();
        d_tests_choices();
        d_tests_blocks();
        d_tests_command_line();

        return;
    }
}  // namespace

#else

namespace
{
    //==========================================================================
    // 7.  THE MODULE
    //==========================================================================

    // d_tests_module
    //   in the language's default form, or below its floor: the table alone.
    void
    d_tests_module()
    {
        d_tests_count();

        return;
    }
}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER, the entry, and int64_t

int
main(void)
{
    d_tests_module();

    std::printf("t_math_djin_face: %ld checks, %ld failures\n",
                g_checks,
                g_failures);

    return ( (g_failures == 0) ? 0 : 1 );
}

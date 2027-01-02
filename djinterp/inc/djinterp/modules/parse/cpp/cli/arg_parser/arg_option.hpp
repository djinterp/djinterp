/*******************************************************************************
* djinterp [parse.cli]                                            arg_option.hpp
*
* The argument parser's C++ face: options.
*   `cli::option` is a handle on a struct dj_arg_option - one pointer, the
* cost of CLI11's Option* - with CLI11's Option interface as members: its
* settings, which return the handle so that calls chain with `.` and, as
* CLI11's do, with `->`; its readers; and its results, read as text, as a
* value of any type, or into a variable. A handle does not own its option:
* the command that made it does, and the handle is valid while the option
* is. A handle on no option - the one a definition that failed returns -
* is ignored by every call, as the C library ignores NULL, so a chain on a
* failed definition is harmless, and the failure is the parser's definition
* error, which its next parse reports.
*   Callbacks are any function object: an each() function, a callback over
* the option's values, a function writing the type name or the default.
* Each is copied, the option owning the copy, and called under the guard of
* arg_common.hpp, so what it throws becomes a status rather than crossing
* the C library. A callback may return nothing, a cli::status, or - where
* CLI11's returns one - a bool.
*
* HOW TO USE
* ----------
*   Add an option, a flag or a positional to a command and keep the cli::option
* handle it returns; chain its settings on the handle, and read its results
* after the parse as text, as a value or into a variable.
*
* OPTIONS
* -------
*   An option's settings - CLI11's Option settings - are chosen at run time by
* the calls that set them.
*
* CONFIGURATION
* -------------
*   The D_CFG_ knobs it reads, each described where it is set:
* D_CFG_ARG_PARSER_INTEGER_RULE, set in
* modules/parse/config/c/cli/arg_parser/cfg_arg_parser.h.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/cli/arg_parser/arg_option.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.17
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  The handle
         1.  DOption
         2.  option_list
    2.  Comparing handles
         1.  operator== / operator!=
    3.  Layout
         1.  The handle is one pointer
2.  INTERNALS
    ---------
    1.  Callbacks
         1.  DCallbackFailure
         2.  DEachCall
             each_function
         3.  DResultsCall
             results_function
         4.  DTextCall
             text_function
    2.  Transformations
         1.  is_validator
         2.  DTransformCall
3.  DEFINITIONS
    -----------
    1.  DOption
    2.  Comparing handles
    3.  Internals
*/

#ifndef DJINTERP_PARSE_CLI_ARG_PARSER_ARG_OPTION_HPP
#define DJINTERP_PARSE_CLI_ARG_PARSER_ARG_OPTION_HPP 1

// std
#include <cstddef>    // std::size_t
#include <exception>  // std::exception
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"         // framework root
#include "../../../../../c/util/sink_common.h"     // dj_pack_text, dj_pack_sink
#include "../../../../../env/env.h"                // language levels
#include "./arg_common.hpp"                        // DStatus, DText, lists,
                                                   // guard, callables
#include "./arg_type.hpp"                          // type_traits, to_text
#include "./arg_validator.hpp"                     // DValidator,
                                                   // DValidatorHandle
#include "../../../c/cli/arg_parser/arg_option.h"  // dj_arg_option
#include "../../../c/cli/arg_parser/arg_parser.h"  // d_arg_option_fail


namespace djinterp
{
namespace parse
{
namespace cli
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    The handle
//------------------------------------------------------------------------------
// 1.1.1
// DOption
//   class: CLI11's Option*, as a handle. Settings return the handle; readers
// read the C option's fields through the C calls, a NULL handle reading as
// an option with nothing set; results are views valid until the option's
// values change. Its `explicit operator bool`, from C++11, is CLI11's: a
// value was given, or the callback is forced - `if (*opt)` reads as
// CLI11's does - beside the named predicate is_given(); valid() is whether
// the handle refers to an option.
class DOption
{
public:
    // making: a handle on no option, or on a C option, which C may have made
    DOption() D_NOEXCEPT;
    explicit
    DOption(
        ::dj_arg_option* _option
    ) D_NOEXCEPT;

    // the handle: CLI11's ports read `opt->x()` and `*opt`
    DOption* operator->() D_NOEXCEPT;
    const DOption* operator->() const D_NOEXCEPT;
    DOption& operator*() D_NOEXCEPT;
    const DOption& operator*() const D_NOEXCEPT;
    ::dj_arg_option* get() const D_NOEXCEPT;
    bool valid() const D_NOEXCEPT;

    // text: CLI11's description(), option_text(), group(), type_name() and
    // envname(), each copying its text; a failure is the definition error
    DOption description(
        DCString _description
    );
    DOption option_text(
        DCString _text
    );
    DOption group(
        DCString _group
    );
    DOption type_name(
        DCString _type_name
    );
    DOption envname(
        DCString _name
    );

    /**
     * @brief Makes the type name be written when help asks for it; CLI11's
     *        type_name_fn().
     *
     * @param[in] _function  a function object taking nothing and returning
     *                       the name as a std::string, a C string or a text;
     *                       copied, the option owning the copy.
     * @return the handle.
     */
    template<typename Function>
    DOption type_name_fn(
        Function _function
    );

    // counts: CLI11's expected(), type_size() and allow_extra_args()
    DOption expected(
        int _count
    ) D_NOEXCEPT;
    DOption expected(
        int _minimum,
        int _maximum
    ) D_NOEXCEPT;
    DOption type_size(
        int _size
    ) D_NOEXCEPT;
    DOption type_size(
        int _minimum,
        int _maximum
    ) D_NOEXCEPT;
    DOption allow_extra_args(
        bool _value = true
    ) D_NOEXCEPT;

    // policies: CLI11's multi_option_policy() and its shorthands,
    // delimiter() and callback_priority(), and the integer rule the
    // option's values convert by
    DOption multi_option_policy(
        DMultiOptionPolicy::value _policy = DMultiOptionPolicy::throw_error
    ) D_NOEXCEPT;
    DOption take_last() D_NOEXCEPT;
    DOption take_first() D_NOEXCEPT;
    DOption take_all() D_NOEXCEPT;
    DOption join() D_NOEXCEPT;
    DOption join(
        char _delimiter
    ) D_NOEXCEPT;
    DOption delimiter(
        char _delimiter = '\0'
    ) D_NOEXCEPT;
    DOption callback_priority(
        DCallbackPriority::value _priority = DCallbackPriority::normal
    ) D_NOEXCEPT;
    DOption integer_rule(
        DIntegerRule::value _rule
    ) D_NOEXCEPT;

    // switches: CLI11's; ignore_case and ignore_underscore refuse, as the
    // definition error, a setting that makes a name another option's
    DOption required(
        bool _value = true
    ) D_NOEXCEPT;
    DOption mandatory(
        bool _value = true
    ) D_NOEXCEPT;
    DOption configurable(
        bool _value = true
    ) D_NOEXCEPT;
    DOption disable_flag_override(
        bool _value = true
    ) D_NOEXCEPT;
    DOption always_capture_default(
        bool _value = true
    ) D_NOEXCEPT;
    DOption trigger_on_parse(
        bool _value = true
    ) D_NOEXCEPT;
    DOption force_callback(
        bool _value = true
    ) D_NOEXCEPT;
    DOption run_callback_for_default(
        bool _value = true
    ) D_NOEXCEPT;
    DOption inject_separator(
        bool _value = true
    ) D_NOEXCEPT;
    DOption ignore_case(
        bool _value = true
    ) D_NOEXCEPT;
    DOption ignore_underscore(
        bool _value = true
    ) D_NOEXCEPT;

    // defaults: CLI11's default_str(), default_val() - the value written as
    // its type writes it, text as it is, then checked as a value - and
    // capture_default_str(); a failure is the definition error
    DOption default_str(
        DCString _text
    );
    template<typename Type>
    DOption default_val(
        const Type& _value
    );
    DOption default_val(
        const char* _value
    );
    DOption capture_default_str();

    /**
     * @brief Sets how the default is captured; CLI11's default_function().
     *
     * @param[in] _function  a function object taking nothing and returning
     *                       the default as a std::string, a C string or a
     *                       text; copied, the option owning the copy.
     * @return the handle.
     */
    template<typename Function>
    DOption default_function(
        Function _function
    );

    // relations: CLI11's needs() and excludes(), by handle or by name -
    // from C++11, several at once - and their removal, which answers
    // whether there was one
    DOption needs(
        const DOption& _other
    );
    DOption needs(
        DCString _name
    );
    DOption excludes(
        const DOption& _other
    );
    DOption excludes(
        DCString _name
    );
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename First,
             typename Second,
             typename... Rest>
    DOption needs(
        const First&   _first,
        const Second&  _second,
        const Rest&... _rest
    );
    template<typename First,
             typename Second,
             typename... Rest>
    DOption excludes(
        const First&   _first,
        const Second&  _second,
        const Rest&... _rest
    );
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
    bool remove_needs(
        const DOption& _other
    ) D_NOEXCEPT;
    bool remove_excludes(
        const DOption& _other
    ) D_NOEXCEPT;

    // validators: CLI11's check() and transform(), given a validator -
    // copied, or, from C++11, moved - or a function: check()'s judges a
    // copy of the value, as CLI11's std::string(const std::string&); a
    // transformation's returns the new value, as CLI11's
    // std::string(std::string). A validator that failed, or could not be
    // copied, is the definition error. A validator is not a function here:
    // its description and name are its own, set on it.
    DOption check(
        const DValidator& _validator,
        DCString          _name = DCString()
    );
    DOption transform(
        const DValidator& _validator,
        DCString          _name = DCString()
    );
    DOption transform(
        const DValidator& _validator,
        DCString          _description,
        DCString          _name
    );
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DOption check(
        DValidator&& _validator,
        DCString     _name = DCString()
    );
    DOption transform(
        DValidator&& _validator,
        DCString     _name = DCString()
    );
    DOption transform(
        DValidator&& _validator,
        DCString     _description,
        DCString     _name
    );
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename Function>
    DOption check(
        Function _function,
        DCString _description = DCString(),
        DCString _name = DCString()
    );
    template<typename Function>
    DOption transform(
        Function _function,
        DCString _description = DCString(),
        DCString _name = DCString()
    );

    /**
     * @brief Runs a function on each value as it is validated; CLI11's
     *        each().
     *
     * @note The function is called with the value as a std::string, and
     *       returns nothing or a cli::status: validation_error rejects the
     *       value; any other status but ok ends the parse with it. An
     *       exception rejects it with what() as the reason, as CLI11's
     *       ValidationError.
     *
     * @param[in] _function  the function object; copied, the option owning
     *                       the copy.
     * @return the handle.
     */
    template<typename Function>
    DOption each(
        Function _function
    );

    // the validators held: CLI11's get_validator(name) and
    // get_validator(index); a NULL handle when there is none
    DValidatorHandle get_validator(
        DCString _name = DCString()
    ) const D_NOEXCEPT;
    DValidatorHandle get_validator(
        std::size_t _index
    ) const D_NOEXCEPT;

    /**
     * @brief Sets the function the option's values are given to, as CLI11's
     *        callback_t.
     *
     * @note The function is called with the values as a cli::DTextList -
     *       or a std::vector<std::string>, to which the list converts -
     *       after validation and the multi-option policy, and returns
     *       nothing, a cli::status, or a bool, false being CLI11's
     *       "Could not convert". A variable bound to the option is written
     *       before it is called.
     *
     * @param[in] _function  the function object; copied, the option owning
     *                       the copy.
     * @return the handle.
     */
    template<typename Function>
    DOption callback(
        Function _function
    );

    // binding: the variable an option's values convert into, as CLI11's
    // add_option(name, variable) binds one, through type_traits; the
    // variable must outlive the option's use. unbind() drops it.
    template<typename Type>
    DOption bind(
        Type& _variable
    );
    DOption unbind() D_NOEXCEPT;

    // text, read: never NULL, "" when unset; get_type_name() and get_name()
    // compose, as CLI11's do, and are empty when they cannot be built
    const char* get_description() const D_NOEXCEPT;
    const char* get_option_text() const D_NOEXCEPT;
    const char* get_group() const D_NOEXCEPT;
    const char* get_envname() const D_NOEXCEPT;
    const char* get_default_str() const D_NOEXCEPT;
    const char* get_single_name() const D_NOEXCEPT;
    const char* get_positional_name() const D_NOEXCEPT;
    std::string get_type_name() const;
    std::string get_name(
        bool _positional = false,
        bool _all_options = false,
        bool _disable_default_flag_values = false
    ) const;
    DNameList get_lnames() const D_NOEXCEPT;
    DNameList get_snames() const D_NOEXCEPT;
    DNameList get_fnames() const D_NOEXCEPT;
    bool has_description() const D_NOEXCEPT;

    // switches and counts, read
    bool get_required() const D_NOEXCEPT;
    bool get_ignore_case() const D_NOEXCEPT;
    bool get_ignore_underscore() const D_NOEXCEPT;
    bool get_configurable() const D_NOEXCEPT;
    bool get_disable_flag_override() const D_NOEXCEPT;
    bool get_always_capture_default() const D_NOEXCEPT;
    bool get_allow_extra_args() const D_NOEXCEPT;
    bool get_trigger_on_parse() const D_NOEXCEPT;
    bool get_force_callback() const D_NOEXCEPT;
    bool get_run_callback_for_default() const D_NOEXCEPT;
    bool get_inject_separator() const D_NOEXCEPT;
    char get_delimiter() const D_NOEXCEPT;
    DMultiOptionPolicy::value get_multi_option_policy() const D_NOEXCEPT;
    DCallbackPriority::value get_callback_priority() const D_NOEXCEPT;
    DIntegerRule::value get_integer_rule() const D_NOEXCEPT;
    int get_type_size() const D_NOEXCEPT;
    int get_type_size_min() const D_NOEXCEPT;
    int get_type_size_max() const D_NOEXCEPT;
    int get_expected() const D_NOEXCEPT;
    int get_expected_min() const D_NOEXCEPT;
    int get_expected_max() const D_NOEXCEPT;
    int get_items_expected() const D_NOEXCEPT;
    int get_items_expected_min() const D_NOEXCEPT;
    int get_items_expected_max() const D_NOEXCEPT;
    bool get_positional() const D_NOEXCEPT;
    bool nonpositional() const D_NOEXCEPT;

    // relations, read: the options needed and excluded, as CLI11's
    // get_needs() and get_excludes(), valid until they change
    DBasicHandleList<DOption, ::dj_arg_option> get_needs() const D_NOEXCEPT;
    DBasicHandleList<DOption, ::dj_arg_option> get_excludes() const D_NOEXCEPT;

    // names, matched: CLI11's check_name(), check_sname(), check_lname()
    // and check_fname(), and matching_name(), NULL when the two share none
    bool check_name(
        const DText& _name
    ) const D_NOEXCEPT;
    bool check_sname(
        const DText& _name
    ) const D_NOEXCEPT;
    bool check_lname(
        const DText& _name
    ) const D_NOEXCEPT;
    bool check_fname(
        const DText& _name
    ) const D_NOEXCEPT;
    const char* matching_name(
        const DOption& _other
    ) const D_NOEXCEPT;

    /**
     * @brief Writes the value a flag name given with an input stands for;
     *        CLI11's get_flag_value.
     *
     * @param[in]  _name   the name the flag was given by, without dashes.
     * @param[in]  _input  the input after `=`, or empty.
     * @param[out] _out    receives the value, replacing what it held.
     * @return status_code::ok; argument_mismatch for a disallowed override,
     *         as CLI11 throws; out_of_memory when the value could not be
     *         built.
     */
    cli::DStatus get_flag_value(
        const DText& _name,
        const DText& _input,
        std::string& _out
    ) const;

    // results: CLI11's count(), empty(), results() and reduced_results(),
    // the values as given and as the policy kept them; is_given() is
    // CLI11's operator bool. The lists are valid until the values change.
    std::size_t count() const D_NOEXCEPT;
    bool empty() const D_NOEXCEPT;
    bool is_given() const D_NOEXCEPT;
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_EXPLICIT_BOOL
    operator bool() const D_NOEXCEPT;
#endif
    DTextList results() const D_NOEXCEPT;
    DTextList values() const D_NOEXCEPT;
    DTextList reduced_results() const D_NOEXCEPT;
    bool get_callback_run() const D_NOEXCEPT;

    /**
     * @brief Converts the values into a variable; CLI11's results(T&).
     *
     * @note Reduces the values first, as their callback would; with no
     *       values, the default is converted, else nothing.
     *
     * @param[out] _output  receives the value; written only on success.
     * @return status_code::ok; conversion_error, "Could not convert: <name>
     *         = <values>"; or a status of reduce().
     */
    template<typename Type>
    cli::DStatus results(
        Type& _output
    ) const;

    /**
     * @brief Converts the values into a value of a type; CLI11's as<T>().
     *
     * @note CLI11 throws when the values do not convert; here the result is
     *       then Type(), and results(T&) gives the failure.
     *
     * @return the converted value, or Type().
     */
    template<typename Type>
    Type as() const;

    // working the values: CLI11's add_result() - each value split as a
    // given one is - run_callback() and clear(); reduce() validates and
    // reduces the values now. Each status is the C call's.
    cli::DStatus add_result(
        const DText& _value
    ) const;
    cli::DStatus add_result(
        const DText& _value,
        int&         _results_added
    ) const;
    cli::DStatus add_result(
        const std::vector<std::string>& _values
    ) const;
    cli::DStatus reduce() const;
    cli::DStatus run_callback() const;
    void clear() const D_NOEXCEPT;

    // failing from a callback: records why the option's callback ends the
    // parse, naming the option, and returns the status, for the callback
    // to return; the message's own text when none is given
    cli::DStatus fail(
        const cli::DStatus& _status,
        DCString            _message = DCString()
    ) const;

private:
    ::dj_arg_option* m_option;
};

// 1.1.2
// option_list
//   type: a view of options a record refers to, whose elements are handles.
typedef DBasicHandleList<DOption, ::dj_arg_option> DOptionList;

// 1.2    Comparing handles
//------------------------------------------------------------------------------
// 1.2.1
// operator== / operator!=
//   functions: two handles are equal when they refer to the same option, as
// two of CLI11's Option* are.
bool operator==(
    const DOption& _first,
    const DOption& _second
) D_NOEXCEPT;

bool operator!=(
    const DOption& _first,
    const DOption& _second
) D_NOEXCEPT;

// 1.3    Layout
//------------------------------------------------------------------------------
// 1.3.1
// The handle is one pointer
//   assertion: an option handle costs what CLI11's Option* costs.
D_STATIC_ASSERT( (sizeof(DOption) == sizeof(::dj_arg_option*)),
                 "cli::option is one pointer" );


//==============================================================================
// 2.  INTERNALS
//==============================================================================

// 2.1    Callbacks
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // DCallbackFailure
    //   class: the handler of guard for an option's callback: memory that ran
    //   out is status_code::out_of_memory; any other exception ends the parse
    //   with the status given - a validation error for each(), a conversion
    //   error for the callback over the values - what() its message, or,
    //   with no words, the status's own.
    class DCallbackFailure
    {
    public:
        typedef int result_type;

        DCallbackFailure(
            const ::dj_arg_option* _option,
            int                    _status
        ) D_NOEXCEPT;

        int operator()(
            const std::exception* _exception,
            bool                  _out_of_memory
        ) const;

    private:
        const ::dj_arg_option* m_option;
        int                    m_status;
    };

    // 2.1.2
    // DEachCall / each_function
    //   class, function: an each() function's work, as dj_arg_each_fn: the
    //   value as a std::string, given to the function.
    template<typename Function>
    class DEachCall
    {
    public:
        typedef int result_type;

        DEachCall(
            ::dj_pack_text _value,
            void*          _context
        ) D_NOEXCEPT;

        int operator()() const;

    private:
        ::dj_pack_text m_value;
        Function*      m_function;
    };
    template<typename Function>
    int each_function(
        const ::dj_arg_option* _option,
        ::dj_pack_text         _value,
        void*                  _context
    );

    // 2.1.3
    // DResultsCall / results_function
    //   class, function: a callback over the values, as dj_arg_results_fn:
    //   the values as a DTextList, given to the function.
    template<typename Function>
    class DResultsCall
    {
    public:
        typedef int result_type;

        DResultsCall(
            const ::dj_pack_text* _results,
            std::size_t           _count,
            void*                 _context
        ) D_NOEXCEPT;

        int operator()() const;

    private:
        const ::dj_pack_text* m_results;
        std::size_t           m_count;
        Function*             m_function;
    };
    template<typename Function>
    int results_function(
        ::dj_arg_option*      _option,
        const ::dj_pack_text* _results,
        std::size_t           _count,
        void*                 _context
    );

    // 2.1.4
    // DTextCall / text_function
    //   class, function: a function writing an option's text - its type
    //   name, its default - as dj_arg_option_text_fn: what it returns,
    //   written to the sink as a text.
    template<typename Function>
    class DTextCall
    {
    public:
        typedef int result_type;

        DTextCall(
            ::dj_pack_sink _sink,
            void*          _context
        ) D_NOEXCEPT;

        int operator()() const;

        template<typename Result>
        int write(
            const Result& _result
        ) const;

    private:
        ::dj_pack_sink m_sink;
        Function*      m_function;
    };
    template<typename Function>
    int text_function(
        const ::dj_arg_option* _option,
        ::dj_pack_sink         _sink,
        void*                  _context
    );

NS_END  // internal

// 2.2    Transformations
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // is_validator
    //   traits: whether a type is a validator, or a handle on one, which the
    //   function forms of check() and transform() refuse, as `value`.
    template<typename Type>
    struct is_validator
    {
        enum
        {
            value = 0
        };
    };

    template<>
    struct is_validator<DValidator>
    {
        enum
        {
            value = 1
        };
    };

    template<>
    struct is_validator<DValidatorHandle>
    {
        enum
        {
            value = 1
        };
    };

    // 2.2.2
    // DTransformCall
    //   class: a transformation function as a validator's function: the
    //   value replaced with what it returns, as CLI11's transform(func)
    //   wraps it.
    template<typename Function>
    class DTransformCall
    {
    public:
        explicit
        DTransformCall(
            const Function& _function
        );

        std::string operator()(
            std::string& _value
        );

    private:
        Function m_function;
    };

NS_END  // internal


//==============================================================================
// 3.  DEFINITIONS
//==============================================================================

// 3.1    option
//------------------------------------------------------------------------------
// option::option / operator-> / operator* / get / valid
//   The pointer; the handle itself, for CLI11's arrow and star.
inline
DOption::DOption() D_NOEXCEPT
    : m_option(D_NULLPTR)
{}

inline
DOption::DOption(
    ::dj_arg_option* _option
) D_NOEXCEPT
    : m_option(_option)
{}

inline
DOption* DOption::operator->() D_NOEXCEPT
{
    return this;
}

inline
const DOption* DOption::operator->() const D_NOEXCEPT
{
    return this;
}

inline
DOption& DOption::operator*() D_NOEXCEPT
{
    return *this;
}

inline
const DOption& DOption::operator*() const D_NOEXCEPT
{
    return *this;
}

inline
::dj_arg_option* DOption::get() const D_NOEXCEPT
{
    return m_option;
}

inline
bool DOption::valid() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR);
}

// option::description and kin
//   The C text settings, whose failures the C library records.
inline
DOption DOption::description(
    DCString _description
)
{
    (void)d_arg_option_set_description(m_option,
                                       _description.get());

    return *this;
}

inline
DOption DOption::option_text(
    DCString _text
)
{
    (void)d_arg_option_set_option_text(m_option,
                                       _text.get());

    return *this;
}

inline
DOption DOption::group(
    DCString _group
)
{
    (void)d_arg_option_set_group(m_option,
                                 _group.get());

    return *this;
}

inline
DOption DOption::type_name(
    DCString _type_name
)
{
    (void)d_arg_option_set_type_name(m_option,
                                     _type_name.get());

    return *this;
}

inline
DOption DOption::envname(
    DCString _name
)
{
    (void)d_arg_option_set_env_name(m_option,
                                    _name.get());

    return *this;
}

// option::type_name_fn
//   A copy of the function, owned by the option through its release
// function, written by text_function.
template<typename Function>
inline
DOption DOption::type_name_fn(
    Function _function
)
{
    d_arg_option_set_type_name_fn(m_option,
                                  &internal::text_function<Function>,
                                  new Function(_function),
                                  &internal::release_context<Function>);

    return *this;
}

// option::expected and kin
//   The C count settings.
inline
DOption DOption::expected(
    int _count
) D_NOEXCEPT
{
    d_arg_option_set_expected(m_option,
                              _count);

    return *this;
}

inline
DOption DOption::expected(
    int _minimum,
    int _maximum
) D_NOEXCEPT
{
    d_arg_option_set_expected_range(m_option,
                                    _minimum,
                                    _maximum);

    return *this;
}

inline
DOption DOption::type_size(
    int _size
) D_NOEXCEPT
{
    d_arg_option_set_type_size(m_option,
                               _size);

    return *this;
}

inline
DOption DOption::type_size(
    int _minimum,
    int _maximum
) D_NOEXCEPT
{
    d_arg_option_set_type_size_range(m_option,
                                     _minimum,
                                     _maximum);

    return *this;
}

inline
DOption DOption::allow_extra_args(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_allow_extra_args(m_option,
                                      _value);

    return *this;
}

// option::multi_option_policy and kin
//   The C policy settings; join(char) sets the delimiter, then the policy,
// as CLI11's does.
inline
DOption DOption::multi_option_policy(
    DMultiOptionPolicy::value _policy
) D_NOEXCEPT
{
    d_arg_option_set_multi_option_policy(m_option,
                                         static_cast<int>(_policy));

    return *this;
}

inline
DOption DOption::take_last() D_NOEXCEPT
{
    return multi_option_policy(DMultiOptionPolicy::take_last);
}

inline
DOption DOption::take_first() D_NOEXCEPT
{
    return multi_option_policy(DMultiOptionPolicy::take_first);
}

inline
DOption DOption::take_all() D_NOEXCEPT
{
    return multi_option_policy(DMultiOptionPolicy::take_all);
}

inline
DOption DOption::join() D_NOEXCEPT
{
    return multi_option_policy(DMultiOptionPolicy::join);
}

inline
DOption DOption::join(
    char _delimiter
) D_NOEXCEPT
{
    d_arg_option_set_delimiter(m_option,
                               _delimiter);

    return multi_option_policy(DMultiOptionPolicy::join);
}

inline
DOption DOption::delimiter(
    char _delimiter
) D_NOEXCEPT
{
    d_arg_option_set_delimiter(m_option,
                               _delimiter);

    return *this;
}

inline
DOption DOption::callback_priority(
    DCallbackPriority::value _priority
) D_NOEXCEPT
{
    d_arg_option_set_callback_priority(m_option,
                                       static_cast<int>(_priority));

    return *this;
}

inline
DOption DOption::integer_rule(
    DIntegerRule::value _rule
) D_NOEXCEPT
{
    d_arg_option_set_integer_rule(m_option,
                                  static_cast<int>(_rule));

    return *this;
}

// option::required and kin
//   The C switches; mandatory is required, as in CLI11.
inline
DOption DOption::required(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_required(m_option,
                              _value);

    return *this;
}

inline
DOption DOption::mandatory(
    bool _value
) D_NOEXCEPT
{
    return required(_value);
}

inline
DOption DOption::configurable(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_configurable(m_option,
                                  _value);

    return *this;
}

inline
DOption DOption::disable_flag_override(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_disable_flag_override(m_option,
                                           _value);

    return *this;
}

inline
DOption DOption::always_capture_default(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_always_capture_default(m_option,
                                            _value);

    return *this;
}

inline
DOption DOption::trigger_on_parse(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_trigger_on_parse(m_option,
                                      _value);

    return *this;
}

inline
DOption DOption::force_callback(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_force_callback(m_option,
                                    _value);

    return *this;
}

inline
DOption DOption::run_callback_for_default(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_run_callback_for_default(m_option,
                                              _value);

    return *this;
}

inline
DOption DOption::inject_separator(
    bool _value
) D_NOEXCEPT
{
    d_arg_option_set_inject_separator(m_option,
                                      _value);

    return *this;
}

inline
DOption DOption::ignore_case(
    bool _value
) D_NOEXCEPT
{
    (void)d_arg_option_set_ignore_case(m_option,
                                       _value);

    return *this;
}

inline
DOption DOption::ignore_underscore(
    bool _value
) D_NOEXCEPT
{
    (void)d_arg_option_set_ignore_underscore(m_option,
                                             _value);

    return *this;
}

// option::default_str / default_val / capture_default_str /
// default_function
//   The C default settings; default_val given a value through the type's
// traits, so that the C library writes it, and text as it is.
inline
DOption DOption::default_str(
    DCString _text
)
{
    (void)d_arg_option_set_default_text(m_option,
                                        _text.get());

    return *this;
}

template<typename Type>
inline
DOption DOption::default_val(
    const Type& _value
)
{
    (void)d_arg_option_set_default_typed(m_option,
                                         type_traits<Type>::descriptor(),
                                         type_traits<Type>::source(_value));

    return *this;
}

inline
DOption DOption::default_val(
    const char* _value
)
{
    (void)d_arg_option_set_default_value(m_option,
                                         _value);

    return *this;
}

inline
DOption DOption::capture_default_str()
{
    (void)d_arg_option_capture_default(m_option);

    return *this;
}

template<typename Function>
inline
DOption DOption::default_function(
    Function _function
)
{
    d_arg_option_set_default_fn(m_option,
                                &internal::text_function<Function>,
                                new Function(_function),
                                &internal::release_context<Function>);

    return *this;
}

// option::needs / excludes / remove_needs / remove_excludes
//   The C relations, by record or by name; several, one at a time, in
// order, as CLI11's.
inline
DOption DOption::needs(
    const DOption& _other
)
{
    (void)d_arg_option_needs(m_option,
                             _other.get());

    return *this;
}

inline
DOption DOption::needs(
    DCString _name
)
{
    (void)d_arg_option_needs_name(m_option,
                                  _name.get());

    return *this;
}

inline
DOption DOption::excludes(
    const DOption& _other
)
{
    (void)d_arg_option_excludes(m_option,
                                _other.get());

    return *this;
}

inline
DOption DOption::excludes(
    DCString _name
)
{
    (void)d_arg_option_excludes_name(m_option,
                                     _name.get());

    return *this;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

template<typename First,
         typename Second,
         typename... Rest>
inline
DOption DOption::needs(
    const First&   _first,
    const Second&  _second,
    const Rest&... _rest
)
{
    (void)needs(_first);

    return needs(_second,
                 _rest...);
}

template<typename First,
         typename Second,
         typename... Rest>
inline
DOption DOption::excludes(
    const First&   _first,
    const Second&  _second,
    const Rest&... _rest
)
{
    (void)excludes(_first);

    return excludes(_second,
                    _rest...);
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

inline
bool DOption::remove_needs(
    const DOption& _other
) D_NOEXCEPT
{
    return d_arg_option_remove_needs(m_option,
                                     _other.get());
}

inline
bool DOption::remove_excludes(
    const DOption& _other
) D_NOEXCEPT
{
    return d_arg_option_remove_excludes(m_option,
                                        _other.get());
}

// option::check / transform
//   A copy of the validator, or the one moved, handed to the C call, which
// consumes it; a function made a validator first, a transformation's
// wrapped to replace the value.
inline
DOption DOption::check(
    const DValidator& _validator,
    DCString          _name
)
{
    DValidator held(_validator);

    (void)d_arg_option_check(m_option,
                             held.detach(),
                             _name.get());

    return *this;
}

inline
DOption DOption::transform(
    const DValidator& _validator,
    DCString          _name
)
{
    DValidator held(_validator);

    (void)d_arg_option_transform(m_option,
                                 held.detach(),
                                 _name.get(),
                                 D_NULLPTR);

    return *this;
}

inline
DOption DOption::transform(
    const DValidator& _validator,
    DCString          _description,
    DCString          _name
)
{
    DValidator held(_validator);

    (void)d_arg_option_transform(m_option,
                                 held.detach(),
                                 _name.get(),
                                 _description.get());

    return *this;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

inline
DOption DOption::check(
    DValidator&& _validator,
    DCString     _name
)
{
    (void)d_arg_option_check(m_option,
                             _validator.detach(),
                             _name.get());

    return *this;
}

inline
DOption DOption::transform(
    DValidator&& _validator,
    DCString     _name
)
{
    (void)d_arg_option_transform(m_option,
                                 _validator.detach(),
                                 _name.get(),
                                 D_NULLPTR);

    return *this;
}

inline
DOption DOption::transform(
    DValidator&& _validator,
    DCString     _description,
    DCString     _name
)
{
    (void)d_arg_option_transform(m_option,
                                 _validator.detach(),
                                 _name.get(),
                                 _description.get());

    return *this;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

template<typename Function>
inline
DOption DOption::check(
    Function _function,
    DCString _description,
    DCString _name
)
{
    D_INTERNAL_ARG_ASSERT_DEPENDENT(
        (!internal::is_validator<Function>::value),
        "a validator is checked by check(validator, name)" );

    DValidator made(_function,
                    _description,
                    _name);

    (void)d_arg_option_check(m_option,
                             made.detach(),
                             D_NULLPTR);

    return *this;
}

template<typename Function>
inline
DOption DOption::transform(
    Function _function,
    DCString _description,
    DCString _name
)
{
    D_INTERNAL_ARG_ASSERT_DEPENDENT(
        (!internal::is_validator<Function>::value),
        "a validator transforms by transform(validator, name)" );

    DValidator made(internal::DTransformCall<Function>(_function),
                    _description,
                    _name);

    (void)d_arg_option_transform(m_option,
                                 made.detach(),
                                 D_NULLPTR,
                                 D_NULLPTR);

    return *this;
}

// option::each
//   A copy of the function, owned by the option, called by each_function.
template<typename Function>
inline
DOption DOption::each(
    Function _function
)
{
    (void)d_arg_option_each(m_option,
                            &internal::each_function<Function>,
                            new Function(_function),
                            &internal::release_context<Function>);

    return *this;
}

// option::get_validator
//   The C lookups, as handles.
inline
DValidatorHandle DOption::get_validator(
    DCString _name
) const D_NOEXCEPT
{
    return DValidatorHandle(d_arg_option_validator(m_option,
                                                   _name.get()));
}

inline
DValidatorHandle DOption::get_validator(
    std::size_t _index
) const D_NOEXCEPT
{
    return DValidatorHandle(d_arg_option_validator_at(m_option,
                                                      _index));
}

// option::callback
//   A copy of the function, owned by the option, called by
// results_function.
template<typename Function>
inline
DOption DOption::callback(
    Function _function
)
{
    d_arg_option_set_callback(m_option,
                              &internal::results_function<Function>,
                              new Function(_function),
                              &internal::release_context<Function>);

    return *this;
}

// option::bind / unbind
//   d_arg_option_bind through the type's traits; with no variable.
template<typename Type>
inline
DOption DOption::bind(
    Type& _variable
)
{
    (void)d_arg_option_bind(m_option,
                            type_traits<Type>::target(_variable),
                            type_traits<Type>::descriptor());

    return *this;
}

inline
DOption DOption::unbind() D_NOEXCEPT
{
    (void)d_arg_option_bind(m_option,
                            D_NULLPTR,
                            D_NULLPTR);

    return *this;
}

// option::get_description and kin
//   The C lookups, which read NULL as an option with nothing set; the
// single and positional names; names composed into a scratch buffer.
inline
const char* DOption::get_description() const D_NOEXCEPT
{
    return d_arg_option_description(m_option);
}

inline
const char* DOption::get_option_text() const D_NOEXCEPT
{
    return d_arg_option_option_text(m_option);
}

inline
const char* DOption::get_group() const D_NOEXCEPT
{
    return d_arg_option_group(m_option);
}

inline
const char* DOption::get_envname() const D_NOEXCEPT
{
    return d_arg_option_env_name(m_option);
}

inline
const char* DOption::get_default_str() const D_NOEXCEPT
{
    return d_arg_option_default_text(m_option);
}

inline
const char* DOption::get_single_name() const D_NOEXCEPT
{
    return d_arg_option_single_name(m_option);
}

inline
const char* DOption::get_positional_name() const D_NOEXCEPT
{
    return d_arg_option_positional_name(m_option);
}

inline
std::string DOption::get_type_name() const
{
    internal::DScratch written;

    return (d_arg_option_type_name(m_option,
                                   written.get()) == D_ARG_OK)
           ? written.str()
           : std::string();
}

inline
std::string DOption::get_name(
    bool _positional,
    bool _all_options,
    bool _disable_default_flag_values
) const
{
    const re_std::uint32_t form =
        (_positional ? D_ARG_NAME_POSITIONAL : 0u) |
        (_all_options ? D_ARG_NAME_ALL : 0u) |
        (_disable_default_flag_values ? D_ARG_NAME_NO_FLAG_VALUES : 0u);

    internal::DScratch written;

    return (d_arg_option_name(m_option,
                              form,
                              written.get()) == D_ARG_OK)
           ? written.str()
           : std::string();
}

// option::get_lnames / get_snames / get_fnames / has_description
//   The C option's name lists, read in place.
inline
DNameList DOption::get_lnames() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? DNameList(m_option->long_names.items,
                       m_option->long_names.count)
           : DNameList();
}

inline
DNameList DOption::get_snames() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? DNameList(m_option->short_names.items,
                       m_option->short_names.count)
           : DNameList();
}

inline
DNameList DOption::get_fnames() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? DNameList(m_option->flag_names.items,
                       m_option->flag_names.count)
           : DNameList();
}

inline
bool DOption::has_description() const D_NOEXCEPT
{
    return (*d_arg_option_description(m_option) != '\0');
}

// option::get_required and kin
//   The C option's switches and counts, read; a NULL handle reads as an
// option with nothing set, the defaults of an option made bare.
inline
bool DOption::get_required() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_REQUIRED);
}

inline
bool DOption::get_ignore_case() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_IGNORE_CASE);
}

inline
bool DOption::get_ignore_underscore() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_IGNORE_UNDERSCORE);
}

inline
bool DOption::get_configurable() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_CONFIGURABLE);
}

inline
bool DOption::get_disable_flag_override() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_DISABLE_FLAG_OVERRIDE);
}

inline
bool DOption::get_always_capture_default() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_ALWAYS_CAPTURE_DEFAULT);
}

inline
bool DOption::get_allow_extra_args() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_ALLOW_EXTRA_ARGS);
}

inline
bool DOption::get_trigger_on_parse() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_TRIGGER_ON_PARSE);
}

inline
bool DOption::get_force_callback() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_FORCE_CALLBACK);
}

inline
bool DOption::get_run_callback_for_default() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_RUN_CALLBACK_FOR_DEFAULT);
}

inline
bool DOption::get_inject_separator() const D_NOEXCEPT
{
    return d_arg_option_has_flag(m_option,
                                 D_ARG_OPTION_INJECT_SEPARATOR);
}

inline
char DOption::get_delimiter() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR) ? m_option->delimiter : '\0';
}

inline
DMultiOptionPolicy::value DOption::get_multi_option_policy() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? static_cast<DMultiOptionPolicy::value>(
                 m_option->multi_option_policy)
           : DMultiOptionPolicy::throw_error;
}

inline
DCallbackPriority::value DOption::get_callback_priority() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? static_cast<DCallbackPriority::value>(
                 m_option->callback_priority)
           : DCallbackPriority::normal;
}

inline
DIntegerRule::value DOption::get_integer_rule() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? static_cast<DIntegerRule::value>(m_option->integer_rule)
           : static_cast<DIntegerRule::value>(
                 D_INTERNAL_ARG_PARSER_INTEGER_RULE);
}

inline
int DOption::get_type_size() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR) ? m_option->type_size_min : 0;
}

inline
int DOption::get_type_size_min() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR) ? m_option->type_size_min : 0;
}

inline
int DOption::get_type_size_max() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR) ? m_option->type_size_max : 0;
}

inline
int DOption::get_expected() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR) ? m_option->expected_min : 0;
}

inline
int DOption::get_expected_min() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR) ? m_option->expected_min : 0;
}

inline
int DOption::get_expected_max() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR) ? m_option->expected_max : 0;
}

inline
int DOption::get_items_expected() const D_NOEXCEPT
{
    return d_arg_option_items_expected_min(m_option);
}

inline
int DOption::get_items_expected_min() const D_NOEXCEPT
{
    return d_arg_option_items_expected_min(m_option);
}

inline
int DOption::get_items_expected_max() const D_NOEXCEPT
{
    return d_arg_option_items_expected_max(m_option);
}

inline
bool DOption::get_positional() const D_NOEXCEPT
{
    return d_arg_option_is_positional(m_option);
}

inline
bool DOption::nonpositional() const D_NOEXCEPT
{
    return d_arg_option_is_nonpositional(m_option);
}

// option::get_needs / get_excludes
//   The C option's lists, read in place.
inline
DOptionList DOption::get_needs() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? DOptionList(m_option->needs.items,
                         m_option->needs.count)
           : DOptionList();
}

inline
DOptionList DOption::get_excludes() const D_NOEXCEPT
{
    return (m_option != D_NULLPTR)
           ? DOptionList(m_option->excludes.items,
                         m_option->excludes.count)
           : DOptionList();
}

// option::check_name and kin / matching_name
//   The C matching.
inline
bool DOption::check_name(
    const DText& _name
) const D_NOEXCEPT
{
    return d_arg_option_check_name(m_option,
                                   _name);
}

inline
bool DOption::check_sname(
    const DText& _name
) const D_NOEXCEPT
{
    return d_arg_option_check_short_name(m_option,
                                         _name);
}

inline
bool DOption::check_lname(
    const DText& _name
) const D_NOEXCEPT
{
    return d_arg_option_check_long_name(m_option,
                                        _name);
}

inline
bool DOption::check_fname(
    const DText& _name
) const D_NOEXCEPT
{
    return d_arg_option_check_flag_name(m_option,
                                        _name);
}

inline
const char* DOption::matching_name(
    const DOption& _other
) const D_NOEXCEPT
{
    return d_arg_option_matching_name(m_option,
                                      _other.get());
}

// option::get_flag_value
//   The value written into a scratch buffer, then copied out.
inline
cli::DStatus DOption::get_flag_value(
    const DText& _name,
    const DText& _input,
    std::string& _out
) const
{
    internal::DScratch written;

    const cli::DStatus result(d_arg_option_flag_value(m_option,
                                                      _name,
                                                      _input,
                                                      written.get()));

    // the value replaces the output only when it was made
    if (result.ok())
    {
        _out = written.str();
    }

    return result;
}

// option::count and kin
//   The C results, as lists over the option's own arrays.
inline
std::size_t DOption::count() const D_NOEXCEPT
{
    return d_arg_option_count(m_option);
}

inline
bool DOption::empty() const D_NOEXCEPT
{
    return (d_arg_option_count(m_option) == 0u);
}

inline
bool DOption::is_given() const D_NOEXCEPT
{
    return d_arg_option_is_given(m_option);
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

inline
DOption::operator bool() const D_NOEXCEPT
{
    return is_given();
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

inline
DTextList DOption::results() const D_NOEXCEPT
{
    std::size_t                 size  = 0u;
    const ::dj_pack_text* const items = d_arg_option_results(m_option,
                                                             &size);

    return DTextList(items,
                     size);
}

inline
DTextList DOption::values() const D_NOEXCEPT
{
    std::size_t                 size  = 0u;
    const ::dj_pack_text* const items = d_arg_option_values(m_option,
                                                            &size);

    return DTextList(items,
                     size);
}

inline
DTextList DOption::reduced_results() const D_NOEXCEPT
{
    (void)d_arg_option_reduce(m_option);

    return values();
}

inline
bool DOption::get_callback_run() const D_NOEXCEPT
{
    return d_arg_option_callback_run(m_option);
}

// option::results (into a variable) / as
//   d_arg_option_as through the type's traits; as() into a Type() it
// returns whatever came of it.
template<typename Type>
inline
cli::DStatus DOption::results(
    Type& _output
) const
{
    return cli::DStatus(d_arg_option_as(m_option,
                                        type_traits<Type>::descriptor(),
                                        type_traits<Type>::target(_output)));
}

template<typename Type>
inline
Type DOption::as() const
{
    Type converted = Type();

    (void)results(converted);

    return converted;
}

// option::add_result and kin / reduce / run_callback / clear
//   The C calls; a vector's values added one by one, the first failure
// ending it.
inline
cli::DStatus DOption::add_result(
    const DText& _value
) const
{
    return cli::DStatus(d_arg_option_add_result(m_option,
                                                _value,
                                                D_NULLPTR));
}

inline
cli::DStatus DOption::add_result(
    const DText& _value,
    int&         _results_added
) const
{
    return cli::DStatus(d_arg_option_add_result(m_option,
                                                _value,
                                                &_results_added));
}

inline
cli::DStatus DOption::add_result(
    const std::vector<std::string>& _values
) const
{
    cli::DStatus added;

    // each value as the command line would give it
    for (std::size_t index = 0u;
         ( (added.ok()) &&
           (index < _values.size()) );
         ++index)
    {
        added = add_result(DText(_values[index]));
    }

    return added;
}

inline
cli::DStatus DOption::reduce() const
{
    return cli::DStatus(d_arg_option_reduce(m_option));
}

inline
cli::DStatus DOption::run_callback() const
{
    return cli::DStatus(d_arg_option_run_callback(m_option));
}

inline
void DOption::clear() const D_NOEXCEPT
{
    d_arg_option_clear(m_option);

    return;
}

// option::fail
//   d_arg_option_fail with the message as its format's one argument, or no
// format for the status's own text.
inline
cli::DStatus DOption::fail(
    const cli::DStatus& _status,
    DCString            _message
) const
{
    return cli::DStatus((_message.get() != D_NULLPTR)
                       ? d_arg_option_fail(m_option,
                                           _status.code(),
                                           "%s",
                                           _message.get())
                       : d_arg_option_fail(m_option,
                                           _status.code(),
                                           D_NULLPTR));
}

// 3.2    Comparing handles
//------------------------------------------------------------------------------
// operator== / operator!= (option)
//   By record.
inline
bool operator==(
    const DOption& _first,
    const DOption& _second
) D_NOEXCEPT
{
    return (_first.get() == _second.get());
}

inline
bool operator!=(
    const DOption& _first,
    const DOption& _second
) D_NOEXCEPT
{
    return (_first.get() != _second.get());
}

// 3.3    Internals
//------------------------------------------------------------------------------
// internal::callback_failure
//   Out of memory, or the status given with the exception's words, or with
// none for the status's own.
inline
internal::DCallbackFailure::DCallbackFailure(
    const ::dj_arg_option* _option,
    int                    _status
) D_NOEXCEPT
    : m_option(_option),
      m_status(_status)
{}

inline
int internal::DCallbackFailure::operator()(
    const std::exception* _exception,
    bool                  _out_of_memory
) const
{
    // a refused allocation is the C library's out-of-memory error
    if (_out_of_memory)
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    const char* const words = internal::exception_words(_exception);

    return (words != D_NULLPTR)
           ? d_arg_option_fail(m_option,
                               m_status,
                               "%s",
                               words)
           : d_arg_option_fail(m_option,
                               m_status,
                               D_NULLPTR);
}

// internal::DEachCall / each_function
//   The value as a string, given to the function, whose result - nothing
// or a status - is the each() status.
template<typename Function>
inline
internal::DEachCall<Function>::DEachCall(
    ::dj_pack_text _value,
    void*          _context
) D_NOEXCEPT
    : m_value(_value),
      m_function(static_cast<Function*>(_context))
{}

template<typename Function>
inline
int internal::DEachCall<Function>::operator()() const
{
    const int kind = internal::call_kind1<Function, std::string>::value;

    D_INTERNAL_ARG_ASSERT_DEPENDENT(
        ( (kind == internal::DResultKind::none) ||
          (kind == internal::DResultKind::status) ),
        "an each() function returns nothing or a status" );

    std::string value = DText(m_value).str();

    return internal::call_status<kind>::call(*m_function,
                                             value);
}

template<typename Function>
inline
int internal::each_function(
    const ::dj_arg_option* _option,
    ::dj_pack_text         _value,
    void*                  _context
)
{
    return internal::guard(internal::DEachCall<Function>(_value,
                                                         _context),
                           internal::DCallbackFailure(
                               _option,
                               D_ARG_ERROR_VALIDATION));
}

// internal::DResultsCall / results_function
//   The values as a list, given to the function, whose result - nothing, a
// status or a bool - is the callback's status.
template<typename Function>
inline
internal::DResultsCall<Function>::DResultsCall(
    const ::dj_pack_text* _results,
    std::size_t           _count,
    void*                 _context
) D_NOEXCEPT
    : m_results(_results),
      m_count(_count),
      m_function(static_cast<Function*>(_context))
{}

template<typename Function>
inline
int internal::DResultsCall<Function>::operator()() const
{
    const int kind = internal::call_kind1<Function, DTextList>::value;

    D_INTERNAL_ARG_ASSERT_DEPENDENT(
        (kind != internal::DResultKind::other),
        "an option callback returns nothing, a status or a "
        "bool" );

    DTextList results(m_results,
                      m_count);

    return internal::call_status<kind>::call(*m_function,
                                             results);
}

template<typename Function>
inline
int internal::results_function(
    ::dj_arg_option*      _option,
    const ::dj_pack_text* _results,
    std::size_t           _count,
    void*                 _context
)
{
    return internal::guard(internal::DResultsCall<Function>(_results,
                                                            _count,
                                                            _context),
                           internal::DCallbackFailure(
                               _option,
                               D_ARG_ERROR_CONVERSION));
}

// internal::DTextCall / text_function
//   The function's result, whatever text type it is, written whole.
template<typename Function>
inline
internal::DTextCall<Function>::DTextCall(
    ::dj_pack_sink _sink,
    void*          _context
) D_NOEXCEPT
    : m_sink(_sink),
      m_function(static_cast<Function*>(_context))
{}

template<typename Function>
inline
int internal::DTextCall<Function>::operator()() const
{
    return write((*m_function)());
}

template<typename Function>
template<typename Result>
inline
int internal::DTextCall<Function>::write(
    const Result& _result
) const
{
    const DText written(_result);

    return d_arg_sink_write(m_sink,
                            written.data(),
                            written.size());
}

template<typename Function>
inline
int internal::text_function(
    const ::dj_arg_option* _option,
    ::dj_pack_sink         _sink,
    void*                  _context
)
{
    (void)_option;

    return internal::guard(internal::DTextCall<Function>(_sink,
                                                         _context),
                           internal::DConversionFailure(D_NULLPTR));
}

// internal::DTransformCall
//   The function kept by value; the value replaced with its result.
template<typename Function>
inline
internal::DTransformCall<Function>::DTransformCall(
    const Function& _function
)
    : m_function(_function)
{}

template<typename Function>
inline
std::string internal::DTransformCall<Function>::operator()(
    std::string& _value
)
{
    _value = m_function(_value);

    return std::string();
}

}  // namespace cli
}  // namespace parse
}  // namespace djinterp


#endif  // DJINTERP_PARSE_CLI_ARG_PARSER_ARG_OPTION_HPP

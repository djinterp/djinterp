/*******************************************************************************
* djinterp [parse.cli]                                         arg_formatter.hpp
*
* The argument parser's C++ face: help's formatter.
*   `cli::formatter` is CLI11's Formatter: a struct dj_arg_formatter - the
* widths, switches and labels of arg_formatter.h - whose steps are CLI11's
* virtual make_* functions. It derives from the C struct, so that it is
* given to a command (DCommandInterface::formatter) as the C formatter it
* is, and its table of steps calls the virtual functions, so that a class
* deriving from it replaces a step as CLI11's subclasses do, wherever help
* calls the step. Each default step is the C library's, which calls the
* others through the table, as CLI11's call through the virtual functions.
*   A step appends its piece of help to a cli::buffer and returns a
* cli::status, where CLI11's returns a std::string: the text is built in
* place, a function that fails - a usage function, a type name - ends
* help with its status, and nothing is thrown. What a step throws ends help
* as a conversion error, or as out_of_memory for std::bad_alloc.
*   DFormatterLambda is CLI11's FormatterLambda: a formatter whose whole
* help is a function's.
*   A command borrows its formatter, which must outlive it.
*
* HOW TO USE
* ----------
*   Give a command a cli::formatter, or a class deriving from it that replaces a
* make_* step, through DCommandInterface::formatter; help then calls each step
* through it.
*
* OPTIONS
* -------
*   A formatter's widths, switches and labels are chosen at run time on the
* formatter itself, as CLI11's Formatter chooses them.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/cli/arg_parser/arg_formatter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.17
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORMATTERS
    ----------
    1.  The formatter
         1.  DFormatter
    2.  A function as help
         1.  DFormatterLambda
2.  INTERNALS
    ---------
    1.  Steps
         1.  DStepCall2
             DStepCall3
             DStepCall4
         2.  formatter_table
         3.  The step functions
    2.  Lambdas
         1.  lambda_append
3.  DEFINITIONS
    -----------
    1.  DFormatter
    2.  DFormatterLambda
    3.  Internals
*/

#ifndef DJINTERP_PARSE_CLI_ARG_PARSER_ARG_FORMATTER_HPP
#define DJINTERP_PARSE_CLI_ARG_PARSER_ARG_FORMATTER_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../../../cpp/djinterp.hpp"            // framework root
#include "../../../../../c/util/sink_common.h"        // dj_pack_text
#include "../../../../../env/env.h"                   // language levels
#include "./arg_command.hpp"                          // DCommand,
                                                      // raise_out_of_memory
#include "./arg_common.hpp"                           // DStatus, DText,
                                                      // DBuffer, guard
#include "./arg_option.hpp"                           // DOption, option_list
#include "./arg_type.hpp"                             // DConversionFailure
#include "../../../c/cli/arg_parser/arg_formatter.h"  // dj_arg_formatter
// re_std
#include "../../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


namespace djinterp
{
namespace parse
{
namespace cli
{


//==============================================================================
// 1.  FORMATTERS
//==============================================================================

// 1.1    The formatter
//------------------------------------------------------------------------------
// 1.1.1
// DFormatter
//   class: CLI11's Formatter, over a dj_arg_formatter made by its constructor
// and released by its destructor, whose table calls the virtual steps with
// the object as its context. The settings are CLI11's FormatterBase's, and
// return the formatter; line_width and terminal_width are this module's
// (arg_formatter.h). A copy has the settings and labels of the original and
// its own table; copying throws std::bad_alloc, as CLI11's std::map of
// labels does, when a label cannot be copied. A member function hides the
// field of its name.
class DFormatter : public ::dj_arg_formatter
{
public:
    // making, copying and releasing
    DFormatter() D_NOEXCEPT;
    DFormatter(
        const DFormatter& _other
    );
    DFormatter& operator=(
        const DFormatter& _other
    );
    virtual
    ~DFormatter();

    // labels: CLI11's label() and get_label(), which translate help's fixed
    // words and type names; a label that cannot be copied is not set, and
    // std::bad_alloc is thrown, as by CLI11's std::map
    DFormatter& label(
        DCString _key,
        DCString _value
    );
    std::string get_label(
        DCString _key
    ) const;

    // settings: CLI11's widths, ratio and switches
    DFormatter& column_width(
        std::size_t _width
    ) D_NOEXCEPT;
    DFormatter& right_column_width(
        std::size_t _width
    ) D_NOEXCEPT;
    DFormatter& description_paragraph_width(
        std::size_t _width
    ) D_NOEXCEPT;
    DFormatter& footer_paragraph_width(
        std::size_t _width
    ) D_NOEXCEPT;
    DFormatter& long_option_alignment_ratio(
        float _ratio
    ) D_NOEXCEPT;
    DFormatter& enable_description_formatting(
        bool _value = true
    ) D_NOEXCEPT;
    DFormatter& enable_footer_formatting(
        bool _value = true
    ) D_NOEXCEPT;
    DFormatter& enable_option_defaults(
        bool _value = true
    ) D_NOEXCEPT;
    DFormatter& enable_option_type_names(
        bool _value = true
    ) D_NOEXCEPT;
    DFormatter& enable_default_flag_values(
        bool _value = true
    ) D_NOEXCEPT;

    // settings beyond CLI11: the longest line help writes, 0 for no limit,
    // and whether the terminal's width narrows it (arg_formatter.h)
    DFormatter& line_width(
        std::size_t _width
    ) D_NOEXCEPT;
    DFormatter& terminal_width(
        bool _value = true
    ) D_NOEXCEPT;

    // settings, read
    std::size_t get_column_width() const D_NOEXCEPT;
    std::size_t get_right_column_width() const D_NOEXCEPT;
    std::size_t get_description_paragraph_width() const D_NOEXCEPT;
    std::size_t get_footer_paragraph_width() const D_NOEXCEPT;
    std::size_t get_line_width() const D_NOEXCEPT;
    float get_long_option_alignment_ratio() const D_NOEXCEPT;
    bool is_description_paragraph_formatting_enabled() const D_NOEXCEPT;
    bool is_footer_paragraph_formatting_enabled() const D_NOEXCEPT;
    bool is_option_defaults_enabled() const D_NOEXCEPT;
    bool is_option_type_names_enabled() const D_NOEXCEPT;
    bool is_default_flag_values_enabled() const D_NOEXCEPT;
    bool is_terminal_width_enabled() const D_NOEXCEPT;

    // the steps: CLI11's make_* functions, each appending its piece of help
    // to `_out` and returning status_code::ok or the status that stopped it,
    // what it appended before then left in place. `_name` is the command's
    // name as help shows it, and `_options` a group's options. The default
    // of each is the C library's step (arg_formatter.h), which calls the
    // others through this formatter; make_groups, as in CLI11, is not
    // replaceable.
    virtual
    cli::DStatus make_help(
        const cli::DCommand& _command,
        const DText&         _name,
        DHelpMode::value     _mode,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_group(
        const DText&       _group,
        bool               _positional,
        const DOptionList& _options,
        DBuffer&           _out
    ) const;
    virtual
    cli::DStatus make_positionals(
        const cli::DCommand& _command,
        DBuffer&             _out
    ) const;
    cli::DStatus make_groups(
        const cli::DCommand& _command,
        DHelpMode::value     _mode,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_subcommands(
        const cli::DCommand& _command,
        DHelpMode::value     _mode,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_subcommand(
        const cli::DCommand& _command,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_expanded(
        const cli::DCommand& _command,
        DHelpMode::value     _mode,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_footer(
        const cli::DCommand& _command,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_description(
        const cli::DCommand& _command,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_usage(
        const cli::DCommand& _command,
        const DText&         _name,
        DBuffer&             _out
    ) const;
    virtual
    cli::DStatus make_option(
        const cli::DOption& _option,
        bool                _positional,
        DBuffer&            _out
    ) const;
    virtual
    cli::DStatus make_option_name(
        const cli::DOption& _option,
        bool                _positional,
        DBuffer&            _out
    ) const;
    virtual
    cli::DStatus make_option_opts(
        const cli::DOption& _option,
        DBuffer&            _out
    ) const;
    virtual
    cli::DStatus make_option_desc(
        const cli::DOption& _option,
        DBuffer&            _out
    ) const;
    virtual
    cli::DStatus make_option_usage(
        const cli::DOption& _option,
        DBuffer&            _out
    ) const;

private:
    DFormatter& set_flag(
        re_std::uint32_t _flag,
        bool             _value
    ) D_NOEXCEPT;
    bool has_flag(
        re_std::uint32_t _flag
    ) const D_NOEXCEPT;
    void own_table() D_NOEXCEPT;
};

// 1.2    A function as help
//------------------------------------------------------------------------------
// 1.2.1
// DFormatterLambda
//   class: CLI11's FormatterLambda: a formatter whose help is what a function
// returns, given the command - `const cli::command&` - the name help
// shows, as a `const cli::text&`, and the mode, a help_mode::value, and
// returning the help as a std::string, a C string or a text. The function
// is copied, and called as the caller's own copy would be, const or not;
// the other steps stay the formatter's.
template<typename Function>
class DFormatterLambda : public DFormatter
{
public:
    explicit
    DFormatterLambda(
        const Function& _function
    );

    virtual
    cli::DStatus make_help(
        const cli::DCommand& _command,
        const DText&         _name,
        DHelpMode::value     _mode,
        DBuffer&             _out
    ) const D_OVERRIDE;

private:
    mutable Function m_function;
};


//==============================================================================
// 2.  INTERNALS
//==============================================================================

// 2.1    Steps
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // DStepCall2 / DStepCall3 / DStepCall4
    //   classes: the work guard runs for a step: the virtual function, by its
    //   member pointer, called on the formatter with the arguments given, its
    //   status as a dj_arg_status.
    template<typename First>
    class DStepCall2
    {
    public:
        typedef int result_type;
        typedef cli::DStatus (DFormatter::*method_type)(First,
                                                        DBuffer&) const;

        DStepCall2(
            const DFormatter& _self,
            method_type       _method,
            First             _first,
            DBuffer&          _out
        ) D_NOEXCEPT;

        int operator()() const;

    private:
        const DFormatter& m_self;
        method_type       m_method;
        First             m_first;
        DBuffer&          m_out;
    };

    template<typename First,
             typename Second>
    class DStepCall3
    {
    public:
        typedef int result_type;
        typedef cli::DStatus (DFormatter::*method_type)(First,
                                                        Second,
                                                        DBuffer&) const;

        DStepCall3(
            const DFormatter& _self,
            method_type       _method,
            First             _first,
            Second            _second,
            DBuffer&          _out
        ) D_NOEXCEPT;

        int operator()() const;

    private:
        const DFormatter& m_self;
        method_type       m_method;
        First             m_first;
        Second            m_second;
        DBuffer&          m_out;
    };

    template<typename First,
             typename Second,
             typename Third>
    class DStepCall4
    {
    public:
        typedef int result_type;
        typedef cli::DStatus (DFormatter::*method_type)(First,
                                                        Second,
                                                        Third,
                                                        DBuffer&) const;

        DStepCall4(
            const DFormatter& _self,
            method_type       _method,
            First             _first,
            Second            _second,
            Third             _third,
            DBuffer&          _out
        ) D_NOEXCEPT;

        int operator()() const;

    private:
        const DFormatter& m_self;
        method_type       m_method;
        First             m_first;
        Second            m_second;
        Third             m_third;
        DBuffer&          m_out;
    };

    // 2.1.2
    // formatter_table
    //   function: the table of steps every cli::formatter holds, one for the
    //   program, each entry the step function of 2.1.3.
    const ::dj_arg_formatter_vtable& formatter_table() D_NOEXCEPT;

    // 2.1.3
    // The step functions
    //   functions: the table's entries, with the C steps' parameters: each
    //   reads the formatter object from the C formatter's context, makes the
    //   handles, views and buffer the virtual step takes, and calls it under
    //   guard, an exception answered as conversion_failure answers it.
    int step_help(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        ::dj_pack_text            _name,
        int                       _mode,
        ::dj_arg_buffer*          _out
    );

    int step_group(
        const ::dj_arg_formatter*   _formatter,
        ::dj_pack_text              _group,
        bool                        _positional,
        const ::dj_arg_option_list* _options,
        ::dj_arg_buffer*            _out
    );

    int step_positionals(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        ::dj_arg_buffer*          _out
    );

    int step_subcommands(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        int                       _mode,
        ::dj_arg_buffer*          _out
    );

    int step_subcommand(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        ::dj_arg_buffer*          _out
    );

    int step_expanded(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        int                       _mode,
        ::dj_arg_buffer*          _out
    );

    int step_footer(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        ::dj_arg_buffer*          _out
    );

    int step_description(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        ::dj_arg_buffer*          _out
    );

    int step_usage(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_command*   _command,
        ::dj_pack_text            _name,
        ::dj_arg_buffer*          _out
    );

    int step_option(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_option*    _option,
        bool                      _positional,
        ::dj_arg_buffer*          _out
    );

    int step_option_name(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_option*    _option,
        bool                      _positional,
        ::dj_arg_buffer*          _out
    );

    int step_option_opts(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_option*    _option,
        ::dj_arg_buffer*          _out
    );

    int step_option_desc(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_option*    _option,
        ::dj_arg_buffer*          _out
    );

    int step_option_usage(
        const ::dj_arg_formatter* _formatter,
        const ::dj_arg_option*    _option,
        ::dj_arg_buffer*          _out
    );

NS_END  // internal

// 2.2    Lambdas
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // lambda_append
    //   function: DFormatterLambda's help: the function's result, whatever
    //   text type it is, appended whole.
    template<typename Result>
    cli::DStatus lambda_append(
        const Result& _result,
        DBuffer&      _out
    );

NS_END  // internal


//==============================================================================
// 3.  DEFINITIONS
//==============================================================================

// 3.1    formatter
//------------------------------------------------------------------------------
// formatter::formatter / operator= / ~formatter / own_table
//   d_arg_formatter_init over the base, which is plain data and so already
// there to be made, then the table and this object as its context;
// d_arg_formatter_copy, whose failure for a label is std::bad_alloc, the
// copy then holding the settings and no labels; d_arg_formatter_release.
inline
DFormatter::DFormatter() D_NOEXCEPT
{
    d_arg_formatter_init(this);
    own_table();
}

inline
DFormatter::DFormatter(
    const DFormatter& _other
)
    : ::dj_arg_formatter()
{
    d_arg_formatter_init(this);

    const int copied = d_arg_formatter_copy(this,
                                            &_other);

    own_table();
    internal::raise_out_of_memory(copied);
}

inline DFormatter&
DFormatter::operator=(
    const DFormatter& _other
)
{
    // a formatter given itself is left as it is
    if (this != &_other)
    {
        const int copied = d_arg_formatter_copy(this,
                                                &_other);

        own_table();
        internal::raise_out_of_memory(copied);
    }

    return *this;
}

inline
DFormatter::~DFormatter()
{
    d_arg_formatter_release(this);
}

inline
void DFormatter::own_table() D_NOEXCEPT
{
    this->dj_arg_formatter::vtable  = &internal::formatter_table();
    this->dj_arg_formatter::context = this;

    return;
}

// formatter::label / get_label
//   The C label calls; a label not set for want of memory is std::bad_alloc,
// and the label read is copied before the key it may be dies.
inline
DFormatter& DFormatter::label(
    DCString _key,
    DCString _value
)
{
    internal::raise_out_of_memory(d_arg_formatter_set_label(this,
                                                            _key.get(),
                                                            _value.get()));

    return *this;
}

inline
std::string DFormatter::get_label(
    DCString _key
) const
{
    return DText(d_arg_formatter_label(this,
                                       DText(_key.get()))).str();
}

// formatter::column_width and kin
//   The C settings; the switches through set_flag.
inline
DFormatter& DFormatter::column_width(
    std::size_t _width
) D_NOEXCEPT
{
    d_arg_formatter_set_column_width(this,
                                     _width);

    return *this;
}

inline
DFormatter& DFormatter::right_column_width(
    std::size_t _width
) D_NOEXCEPT
{
    d_arg_formatter_set_right_column_width(this,
                                           _width);

    return *this;
}

inline
DFormatter& DFormatter::description_paragraph_width(
    std::size_t _width
) D_NOEXCEPT
{
    d_arg_formatter_set_description_paragraph_width(this,
                                                    _width);

    return *this;
}

inline
DFormatter& DFormatter::footer_paragraph_width(
    std::size_t _width
) D_NOEXCEPT
{
    d_arg_formatter_set_footer_paragraph_width(this,
                                               _width);

    return *this;
}

inline
DFormatter& DFormatter::long_option_alignment_ratio(
    float _ratio
) D_NOEXCEPT
{
    d_arg_formatter_set_long_option_alignment_ratio(this,
                                                    _ratio);

    return *this;
}

inline
DFormatter& DFormatter::enable_description_formatting(
    bool _value
) D_NOEXCEPT
{
    return set_flag(D_ARG_FORMAT_DESCRIPTION_PARAGRAPHS,
                    _value);
}

inline
DFormatter& DFormatter::enable_footer_formatting(
    bool _value
) D_NOEXCEPT
{
    return set_flag(D_ARG_FORMAT_FOOTER_PARAGRAPHS,
                    _value);
}

inline
DFormatter& DFormatter::enable_option_defaults(
    bool _value
) D_NOEXCEPT
{
    return set_flag(D_ARG_FORMAT_OPTION_DEFAULTS,
                    _value);
}

inline
DFormatter& DFormatter::enable_option_type_names(
    bool _value
) D_NOEXCEPT
{
    return set_flag(D_ARG_FORMAT_OPTION_TYPE_NAMES,
                    _value);
}

inline
DFormatter& DFormatter::enable_default_flag_values(
    bool _value
) D_NOEXCEPT
{
    return set_flag(D_ARG_FORMAT_DEFAULT_FLAG_VALUES,
                    _value);
}

inline
DFormatter& DFormatter::line_width(
    std::size_t _width
) D_NOEXCEPT
{
    d_arg_formatter_set_line_width(this,
                                   _width);

    return *this;
}

inline
DFormatter& DFormatter::terminal_width(
    bool _value
) D_NOEXCEPT
{
    return set_flag(D_ARG_FORMAT_TERMINAL_WIDTH,
                    _value);
}

// formatter::get_column_width and kin
//   The C formatter's fields, read.
inline
std::size_t DFormatter::get_column_width() const D_NOEXCEPT
{
    return this->dj_arg_formatter::column_width;
}

inline
std::size_t DFormatter::get_right_column_width() const D_NOEXCEPT
{
    return this->dj_arg_formatter::right_column_width;
}

inline
std::size_t DFormatter::get_description_paragraph_width() const D_NOEXCEPT
{
    return this->dj_arg_formatter::description_paragraph_width;
}

inline
std::size_t DFormatter::get_footer_paragraph_width() const D_NOEXCEPT
{
    return this->dj_arg_formatter::footer_paragraph_width;
}

inline
std::size_t DFormatter::get_line_width() const D_NOEXCEPT
{
    return this->dj_arg_formatter::line_width;
}

inline
float DFormatter::get_long_option_alignment_ratio() const D_NOEXCEPT
{
    return this->dj_arg_formatter::long_option_alignment_ratio;
}

inline
bool DFormatter::is_description_paragraph_formatting_enabled() const D_NOEXCEPT
{
    return has_flag(D_ARG_FORMAT_DESCRIPTION_PARAGRAPHS);
}

inline
bool DFormatter::is_footer_paragraph_formatting_enabled() const D_NOEXCEPT
{
    return has_flag(D_ARG_FORMAT_FOOTER_PARAGRAPHS);
}

inline
bool DFormatter::is_option_defaults_enabled() const D_NOEXCEPT
{
    return has_flag(D_ARG_FORMAT_OPTION_DEFAULTS);
}

inline
bool DFormatter::is_option_type_names_enabled() const D_NOEXCEPT
{
    return has_flag(D_ARG_FORMAT_OPTION_TYPE_NAMES);
}

inline
bool DFormatter::is_default_flag_values_enabled() const D_NOEXCEPT
{
    return has_flag(D_ARG_FORMAT_DEFAULT_FLAG_VALUES);
}

inline
bool DFormatter::is_terminal_width_enabled() const D_NOEXCEPT
{
    return has_flag(D_ARG_FORMAT_TERMINAL_WIDTH);
}

// formatter::make_help and kin
//   The C library's default steps, with this formatter, whose table brings
// the steps they call back here.
inline
cli::DStatus DFormatter::make_help(
    const cli::DCommand& _command,
    const DText&         _name,
    DHelpMode::value     _mode,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_help_default(this,
                                                  _command.get(),
                                                  _name,
                                                  static_cast<int>(_mode),
                                                  &_out.get()));
}

inline
cli::DStatus DFormatter::make_group(
    const DText&       _group,
    bool               _positional,
    const DOptionList& _options,
    DBuffer&           _out
) const
{
    const ::dj_arg_option_list options =
    {
        const_cast< ::dj_arg_option**>(_options.data()),
        _options.size(),
        _options.size()
    };

    return cli::DStatus(d_arg_format_group_default(this,
                                                   _group,
                                                   _positional,
                                                   &options,
                                                   &_out.get()));
}

inline
cli::DStatus DFormatter::make_positionals(
    const cli::DCommand& _command,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_positionals_default(this,
                                                         _command.get(),
                                                         &_out.get()));
}

inline
cli::DStatus DFormatter::make_groups(
    const cli::DCommand& _command,
    DHelpMode::value     _mode,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_groups(this,
                                            _command.get(),
                                            static_cast<int>(_mode),
                                            &_out.get()));
}

inline
cli::DStatus DFormatter::make_subcommands(
    const cli::DCommand& _command,
    DHelpMode::value     _mode,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_subcommands_default(
                           this,
                           _command.get(),
                           static_cast<int>(_mode),
                           &_out.get()));
}

inline
cli::DStatus DFormatter::make_subcommand(
    const cli::DCommand& _command,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_subcommand_default(this,
                                                        _command.get(),
                                                        &_out.get()));
}

inline
cli::DStatus DFormatter::make_expanded(
    const cli::DCommand& _command,
    DHelpMode::value     _mode,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_expanded_default(this,
                                                      _command.get(),
                                                      static_cast<int>(_mode),
                                                      &_out.get()));
}

inline
cli::DStatus DFormatter::make_footer(
    const cli::DCommand& _command,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_footer_default(this,
                                                    _command.get(),
                                                    &_out.get()));
}

inline
cli::DStatus DFormatter::make_description(
    const cli::DCommand& _command,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_description_default(this,
                                                         _command.get(),
                                                         &_out.get()));
}

inline
cli::DStatus DFormatter::make_usage(
    const cli::DCommand& _command,
    const DText&         _name,
    DBuffer&             _out
) const
{
    return cli::DStatus(d_arg_format_usage_default(this,
                                                   _command.get(),
                                                   _name,
                                                   &_out.get()));
}

inline
cli::DStatus DFormatter::make_option(
    const cli::DOption& _option,
    bool                _positional,
    DBuffer&            _out
) const
{
    return cli::DStatus(d_arg_format_option_default(this,
                                                    _option.get(),
                                                    _positional,
                                                    &_out.get()));
}

inline
cli::DStatus DFormatter::make_option_name(
    const cli::DOption& _option,
    bool                _positional,
    DBuffer&            _out
) const
{
    return cli::DStatus(d_arg_format_option_name_default(this,
                                                         _option.get(),
                                                         _positional,
                                                         &_out.get()));
}

inline
cli::DStatus DFormatter::make_option_opts(
    const cli::DOption& _option,
    DBuffer&            _out
) const
{
    return cli::DStatus(d_arg_format_option_opts_default(this,
                                                         _option.get(),
                                                         &_out.get()));
}

inline
cli::DStatus DFormatter::make_option_desc(
    const cli::DOption& _option,
    DBuffer&            _out
) const
{
    return cli::DStatus(d_arg_format_option_desc_default(this,
                                                         _option.get(),
                                                         &_out.get()));
}

inline
cli::DStatus DFormatter::make_option_usage(
    const cli::DOption& _option,
    DBuffer&            _out
) const
{
    return cli::DStatus(d_arg_format_option_usage_default(this,
                                                          _option.get(),
                                                          &_out.get()));
}

// formatter::set_flag / has_flag
//   One D_ARG_FORMAT_* switch, set through the C call or read from the
// field.
inline
DFormatter& DFormatter::set_flag(
    re_std::uint32_t _flag,
    bool             _value
) D_NOEXCEPT
{
    d_arg_formatter_set_flag(this,
                             _flag,
                             _value);

    return *this;
}

inline
bool DFormatter::has_flag(
    re_std::uint32_t _flag
) const D_NOEXCEPT
{
    return ((this->dj_arg_formatter::flags & _flag) != 0u);
}

// 3.2    DFormatterLambda
//------------------------------------------------------------------------------
// DFormatterLambda::DFormatterLambda / make_help
//   The function kept by value; help its result.
template<typename Function>
inline
DFormatterLambda<Function>::DFormatterLambda(
    const Function& _function
)
    : DFormatter(),
      m_function(_function)
{}

template<typename Function>
inline
cli::DStatus DFormatterLambda<Function>::make_help(
    const cli::DCommand& _command,
    const DText&         _name,
    DHelpMode::value     _mode,
    DBuffer&             _out
) const
{
    return internal::lambda_append(m_function(_command,
                                              _name,
                                              _mode),
                                   _out);
}

// 3.3    Internals
//------------------------------------------------------------------------------
// internal::DStepCall2 / DStepCall3 / DStepCall4
//   The arguments kept as given - references to the step function's locals
// - and the virtual function called through its member pointer.
template<typename First>
inline
internal::DStepCall2<First>::DStepCall2(
    const DFormatter& _self,
    method_type       _method,
    First             _first,
    DBuffer&          _out
) D_NOEXCEPT
    : m_self(_self),
      m_method(_method),
      m_first(_first),
      m_out(_out)
{}

template<typename First>
inline
int internal::DStepCall2<First>::operator()() const
{
    return (m_self.*m_method)(m_first,
                              m_out).code();
}

template<typename First,
         typename Second>
inline
internal::DStepCall3<First, Second>::DStepCall3(
    const DFormatter& _self,
    method_type       _method,
    First             _first,
    Second            _second,
    DBuffer&          _out
) D_NOEXCEPT
    : m_self(_self),
      m_method(_method),
      m_first(_first),
      m_second(_second),
      m_out(_out)
{}

template<typename First,
         typename Second>
inline
int internal::DStepCall3<First, Second>::operator()() const
{
    return (m_self.*m_method)(m_first,
                              m_second,
                              m_out).code();
}

template<typename First,
         typename Second,
         typename Third>
inline
internal::DStepCall4<First, Second, Third>::DStepCall4(
    const DFormatter& _self,
    method_type       _method,
    First             _first,
    Second            _second,
    Third             _third,
    DBuffer&          _out
) D_NOEXCEPT
    : m_self(_self),
      m_method(_method),
      m_first(_first),
      m_second(_second),
      m_third(_third),
      m_out(_out)
{}

template<typename First,
         typename Second,
         typename Third>
inline
int internal::DStepCall4<First, Second, Third>::operator()() const
{
    return (m_self.*m_method)(m_first,
                              m_second,
                              m_third,
                              m_out).code();
}

// internal::formatter_table
//   A table of constant addresses, made before any code runs.
inline
const ::dj_arg_formatter_vtable& internal::formatter_table() D_NOEXCEPT
{
    static const ::dj_arg_formatter_vtable table =
    {
        &internal::step_help,
        &internal::step_group,
        &internal::step_positionals,
        &internal::step_subcommands,
        &internal::step_subcommand,
        &internal::step_expanded,
        &internal::step_footer,
        &internal::step_description,
        &internal::step_usage,
        &internal::step_option,
        &internal::step_option_name,
        &internal::step_option_opts,
        &internal::step_option_desc,
        &internal::step_option_usage
    };

    return table;
}

// internal::step_help and kin
//   The formatter object from the context; the C records as handles, the
// spans as views, the C buffer as a buffer; the virtual step under guard.
inline
int internal::step_help(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    ::dj_pack_text            _name,
    int                       _mode,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    const DText         name(_name);
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall4<const cli::DCommand&,
                                    const DText&,
                                    DHelpMode::value>(
                   self,
                   &DFormatter::make_help,
                   subject,
                   name,
                   static_cast<DHelpMode::value>(_mode),
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_group(
    const ::dj_arg_formatter*   _formatter,
    ::dj_pack_text              _group,
    bool                        _positional,
    const ::dj_arg_option_list* _options,
    ::dj_arg_buffer*            _out
)
{
    const DFormatter&  self = *static_cast<const DFormatter*>(
                                 _formatter->context);
    const DText        group(_group);
    const DOptionList options(_options->items,
                              _options->count);
    DBuffer            out(*_out);

    return internal::guard(
               internal::DStepCall4<const DText&,
                                    bool,
                                    const DOptionList&>(
                   self,
                   &DFormatter::make_group,
                   group,
                   _positional,
                   options,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_positionals(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall2<const cli::DCommand&>(
                   self,
                   &DFormatter::make_positionals,
                   subject,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_subcommands(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    int                       _mode,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall3<const cli::DCommand&,
                                    DHelpMode::value>(
                   self,
                   &DFormatter::make_subcommands,
                   subject,
                   static_cast<DHelpMode::value>(_mode),
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_subcommand(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall2<const cli::DCommand&>(
                   self,
                   &DFormatter::make_subcommand,
                   subject,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_expanded(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    int                       _mode,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall3<const cli::DCommand&,
                                    DHelpMode::value>(
                   self,
                   &DFormatter::make_expanded,
                   subject,
                   static_cast<DHelpMode::value>(_mode),
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_footer(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall2<const cli::DCommand&>(
                   self,
                   &DFormatter::make_footer,
                   subject,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_description(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall2<const cli::DCommand&>(
                   self,
                   &DFormatter::make_description,
                   subject,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_usage(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_command*   _command,
    ::dj_pack_text            _name,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&   self = *static_cast<const DFormatter*>(
                                  _formatter->context);
    const cli::DCommand subject(const_cast< ::dj_arg_command*>(_command));
    const DText         name(_name);
    DBuffer             out(*_out);

    return internal::guard(
               internal::DStepCall3<const cli::DCommand&,
                                    const DText&>(
                   self,
                   &DFormatter::make_usage,
                   subject,
                   name,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_option(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_option*    _option,
    bool                      _positional,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&  self = *static_cast<const DFormatter*>(
                                 _formatter->context);
    const cli::DOption subject(const_cast< ::dj_arg_option*>(_option));
    DBuffer            out(*_out);

    return internal::guard(
               internal::DStepCall3<const cli::DOption&,
                                    bool>(
                   self,
                   &DFormatter::make_option,
                   subject,
                   _positional,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_option_name(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_option*    _option,
    bool                      _positional,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&  self = *static_cast<const DFormatter*>(
                                 _formatter->context);
    const cli::DOption subject(const_cast< ::dj_arg_option*>(_option));
    DBuffer            out(*_out);

    return internal::guard(
               internal::DStepCall3<const cli::DOption&,
                                    bool>(
                   self,
                   &DFormatter::make_option_name,
                   subject,
                   _positional,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_option_opts(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_option*    _option,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&  self = *static_cast<const DFormatter*>(
                                 _formatter->context);
    const cli::DOption subject(const_cast< ::dj_arg_option*>(_option));
    DBuffer            out(*_out);

    return internal::guard(
               internal::DStepCall2<const cli::DOption&>(
                   self,
                   &DFormatter::make_option_opts,
                   subject,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_option_desc(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_option*    _option,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&  self = *static_cast<const DFormatter*>(
                                 _formatter->context);
    const cli::DOption subject(const_cast< ::dj_arg_option*>(_option));
    DBuffer            out(*_out);

    return internal::guard(
               internal::DStepCall2<const cli::DOption&>(
                   self,
                   &DFormatter::make_option_desc,
                   subject,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

inline
int internal::step_option_usage(
    const ::dj_arg_formatter* _formatter,
    const ::dj_arg_option*    _option,
    ::dj_arg_buffer*          _out
)
{
    const DFormatter&  self = *static_cast<const DFormatter*>(
                                 _formatter->context);
    const cli::DOption subject(const_cast< ::dj_arg_option*>(_option));
    DBuffer            out(*_out);

    return internal::guard(
               internal::DStepCall2<const cli::DOption&>(
                   self,
                   &DFormatter::make_option_usage,
                   subject,
                   out),
               internal::DConversionFailure(D_NULLPTR));
}

// internal::lambda_append
//   The result as a text, appended.
template<typename Result>
inline
cli::DStatus internal::lambda_append(
    const Result& _result,
    DBuffer&      _out
)
{
    return _out.append(DText(_result));
}

}  // namespace cli
}  // namespace parse
}  // namespace djinterp


#endif  // DJINTERP_PARSE_CLI_ARG_PARSER_ARG_FORMATTER_HPP

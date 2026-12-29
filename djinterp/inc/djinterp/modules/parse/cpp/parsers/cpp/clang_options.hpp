/*******************************************************************************
* djinterp [parse]                                             clang_options.hpp
*
* The libclang front ends' options, and the statuses they fail with.
*   DCParser, DCppParser and DCppDefParser take a DClangOptions: how the buffer
* is compiled, which of its symbols are recorded and with what, and which of the
* compiler's diagnostics are recorded and which refuse the parse. It names no
* type of libclang's, so a program can fill one in wherever it is built.
*
* HOW TO USE
* ----------
*   Fill one in, and give it to a front end's constructor:
*     DClangOptions options;
*     options.m_filename  = "vector.hpp";
*     options.m_standard  = "c++20";
*     options.m_arguments = { "-Iinc", "-DNDEBUG" };
*     options.m_report    = DClangSeverity::warning;
*     DCppParser parser(context, options);
*
* OPTIONS
* -------
*   DClangOptions' members: how the buffer is compiled (m_filename, m_standard,
* m_arguments, m_files, m_skip_bodies), which diagnostics count (m_report,
* m_refuse), and what is recorded, each described where it is declared, in 2.2.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_LIBCLANG, set in modules/parse/config/c/cfg_parse.h, compiles
* the front ends. This header compiles whatever it is, from C++11; below it this
* file is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/clang_options.hpp
* link(s):   https://clang.llvm.org/docs/LibClang.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUSES
    --------
    1.  What a parse fails with
         1.  clang_status
         2.  clang_unavailable
2.  OPTIONS
    -------
    1.  What an option takes
         1.  DClangSeverity
         2.  DClangSpan
         3.  DClangFile
    2.  The options
         1.  DClangOptions
*/

#ifndef DJINTERP_PARSE_PARSERS_CPP_CLANG_OPTIONS_HPP
#define DJINTERP_PARSE_PARSERS_CPP_CLANG_OPTIONS_HPP 1

// below C++11 this file is empty, rather than an error, as parse.hpp is
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"  // framework root
#include "../../parse.hpp"                  // DParseError, DParseStatus,
                                            // DParseStatusUserBase
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  STATUSES
//==============================================================================

// 1.1    What a parse fails with
//------------------------------------------------------------------------------
// 1.1.1
// clang_status
//   constants: the statuses of the front ends' errors, above parse.hpp's own.
// The first four are a compiler diagnostic's severity: of one recorded in the
// context, and of the one that refused a parse. An empty buffer fails with
// DParseStatusEndOfInput, and one past 2 GiB, which the compiler cannot hold,
// with DParseStatusOverflow.
namespace clang_status
{
    D_CONSTEXPR_VAR DParseStatus note        = DParseStatusUserBase + 1;
    D_CONSTEXPR_VAR DParseStatus warning     = DParseStatusUserBase + 2;
    D_CONSTEXPR_VAR DParseStatus error       = DParseStatusUserBase + 3;
    D_CONSTEXPR_VAR DParseStatus fatal       = DParseStatusUserBase + 4;

    // unread
    //   constant: libclang made no translation unit of the buffer: an argument
    // it does not know, or a fault of its own.
    D_CONSTEXPR_VAR DParseStatus unread      = DParseStatusUserBase + 5;

    // unavailable
    //   constant: the build that compiled the front ends had no libclang.
    D_CONSTEXPR_VAR DParseStatus unavailable = DParseStatusUserBase + 6;
}

// 1.1.2
/**
 * @brief The error a front end fails with where its build had no libclang.
 *
 * @param[in] _offset  where in the buffer the parse was asked for.
 * @return the error, of status clang_status::unavailable.
 */
D_NODISCARD inline
DParseError
clang_unavailable(
    std::size_t _offset
)
{
    return DParseError(clang_status::unavailable,
                       _offset,
                       "built without libclang: <clang-c/Index.h> not found");
}


//==============================================================================
// 2.  OPTIONS
//==============================================================================

// 2.1    What an option takes
//------------------------------------------------------------------------------
// 2.1.1
// DClangSeverity
//   enum: how grave a compiler's diagnostic is, the gravest last; never is
// graver than any, so an option that takes it asks for none.
enum class DClangSeverity : re_std::uint8_t
{
    ignored,  // turned off by an argument
    note,     // what an earlier one points at
    warning,  // the code is suspect
    error,    // the code is ill-formed
    fatal,    // the compiler does not go on, as when a header is not found
    never     // no diagnostic is as grave
};

// 2.1.2
// DClangSpan
//   enum: what a symbol's m_location covers.
enum class DClangSpan : re_std::uint8_t
{
    whole,  // the declaration, from its first token to its last
    name    // its name alone; where it has none, its place, of no length
};

// 2.1.3
// DClangFile
//   struct: a file held in memory, which the compiler finds as though it were
// on disk, and before one that is.
struct DClangFile
{
    std::string m_name;  // its path, as the compiler comes to it: from the
                         // directory of a file that includes it in quotes, or
                         // from one that -I names
    std::string m_text;
};

// 2.2    The options
//------------------------------------------------------------------------------
// 2.2.1
// DClangOptions
//   struct: what a libclang front end is asked for. As made, it reads the
// buffer at the front end's own level and records every declaration of the
// buffer and the headers it includes, but the system's; the compiler's errors
// are recorded, and a fatal one refuses the parse.
struct DClangOptions
{
    // m_filename
    //   option: the buffer's name, which its symbols' locations and the
    // compiler's messages give; a quoted include is looked for beside it. Empty
    // for the front end's own, input.c or input.cpp.
    std::string              m_filename;

    // m_standard
    //   option: the language's level, as -std= takes it ("c17", "gnu++20").
    // Empty for the front end's own, c17 or c++17.
    std::string              m_standard;

    // m_arguments
    //   option: the compiler's other arguments, each its own ("-Iinc",
    // "-DNAME=1"). They come last, so one that contradicts the front end's own
    // holds, "-x" and a language among them. A function template's body is read
    // where it stands, for Windows too; code that only compiles where that is
    // put off, as some of Microsoft's older headers do, asks for it with
    // "-fdelayed-template-parsing", and such a function is then not known for a
    // definition.
    std::vector<std::string> m_arguments;

    // m_files
    //   option: files held in memory, for the buffer to include.
    std::vector<DClangFile>  m_files;

    // m_span
    //   option: what each symbol's location covers.
    DClangSpan               m_span;

    // m_report
    //   option: the least grave diagnostic recorded in the context.
    DClangSeverity           m_report;

    // m_refuse
    //   option: the least grave diagnostic that refuses the parse, which then
    // records no symbol. At never the compiler goes on past a fatal one, a
    // missing header among them, and what it made of the code is recorded,
    // whatever it thought of it: names it did not know, and what needs them,
    // are then wrong or missing.
    DClangSeverity           m_refuse;

    // m_system_headers
    //   option: whether system headers' symbols are recorded too.
    bool                     m_system_headers;

    // m_included_headers
    //   option: whether the symbols of the headers the buffer includes are
    // recorded, or the buffer's alone.
    bool                     m_included_headers;

    // m_macros
    //   option: whether macro definitions are recorded.
    bool                     m_macros;

    // m_includes
    //   option: whether #include directives are recorded.
    bool                     m_includes;

    // m_bodies
    //   option: whether what functions' bodies hold is recorded: by DCParser
    // and DCppParser, the variables and types they declare; by DCppDefParser,
    // what they call, name and return.
    bool                     m_bodies;

    // m_skip_bodies
    //   option: whether the compiler skips the functions' bodies it can, which
    // is faster. A symbol of such a function then ends before its body, and is
    // not known for a definition; and what the body would have made the
    // compiler say is not said. DCppDefParser, which is there for the bodies,
    // does not take it.
    bool                     m_skip_bodies;

    // m_all_comments
    //   option: whether any comment before a declaration is its comment, or a
    // documentation comment alone (/** */ or ///).
    bool                     m_all_comments;

    // m_signatures
    //   option: whether each symbol keeps its declaration's text.
    bool                     m_signatures;

    // m_initializers
    //   option: whether that text has a variable's or a member's initializer,
    // which a table's makes as long as the table.
    bool                     m_initializers;

    /**
     * @brief Makes the options every front end takes unless told otherwise.
     */
    DClangOptions()
        : m_filename(),
          m_standard(),
          m_arguments(),
          m_files(),
          m_span(DClangSpan::whole),
          m_report(DClangSeverity::error),
          m_refuse(DClangSeverity::fatal),
          m_system_headers(false),
          m_included_headers(true),
          m_macros(true),
          m_includes(true),
          m_bodies(true),
          m_skip_bodies(false),
          m_all_comments(false),
          m_signatures(true),
          m_initializers(true)
    {
    }
};

NS_END  // parse
NS_END  // djinterp

#endif  // the floor


#endif  // DJINTERP_PARSE_PARSERS_CPP_CLANG_OPTIONS_HPP

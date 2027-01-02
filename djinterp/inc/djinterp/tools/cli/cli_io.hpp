/*******************************************************************************
* djinterp [tools]                                                    cli_io.hpp
*
* The command-line kit's C++ face: streams, terminals and files.
*   The C calls of cli_io.h for C++: the standard streams as sinks, whether a
* stream is a terminal and how wide, whether it takes colour, and a file read
* whole or written whole - `-` the standard stream either way - with
* std::string for the bytes. A file call returns 0 or an errno value, as the
* C call does, for d_cli_file_error or program::file_error to report.
*
* HOW TO USE
* ----------
*   Write a result through output_sink() and a diagnostic through error_sink();
* ask colour_wanted whether a stream is to be coloured, and is_terminal and
* terminal_columns about the terminal. Read and write a whole file with
* read_file and write_file, the bytes in a std::string and `-` the standard
* stream (is_standard); each returns 0 or an errno value, for
* program::file_error to report.
*
* OPTIONS
* -------
*   `--color` (always, auto, never; colour::automatic is auto), and NO_COLOR and
* TERM=dumb from the environment.
*
* CONFIGURATION
* -------------
*   As cli_io.h's: D_CFG_CLI_COLOUR 0 never colours; D_CFG_CLI_CONSOLE_WIDE 0
* writes UTF-8 bytes to a Windows console (cfg_cli.h);
* D_CFG_FILE_WRITE_CREATE_MODE is the mode a new file is made with.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/tools/cli/cli_io.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Streams and colour
         1.  DStream
         2.  DColour
2.  STREAMS AND TERMINALS
    ---------------------
    1.  Sinks
         1.  output_sink
             error_sink
    2.  Terminals
         1.  is_terminal
         2.  terminal_columns
         3.  colour_wanted
3.  FILES
    -----
    1.  Names
         1.  is_standard
    2.  Reading and writing
         1.  read_file
         2.  write_file
4.  DEFINITIONS
    -----------
    1.  Streams and terminals
    2.  Files
*/

#ifndef DJINTERP_TOOLS_CLI_IO_HPP
#define DJINTERP_TOOLS_CLI_IO_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
#include "../../c/util/sink_common.h"  // dj_pack_sink
#include "../../modules/parse/cpp/cli/arg_parser/arg_common.hpp"  // DCString,
                                                                  // DText
#include "./c/cli_io.h"                                           // the C calls


namespace djinterp
{
namespace cli
{

// the argument parser's names, which a program makes its definitions
// with, carried by the kit's namespace, so that `kit::command` and
// `kit::program` are spelled alike
using namespace ::djinterp::parse::cli;


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Streams and colour
//------------------------------------------------------------------------------
// 1.1.1
// DStream
//   enum: the dj_cli_stream values: the standard streams by what they hold.
struct DStream
{
    // value
    //   enum: the streams, as the kit numbers them.
    enum value
    {
        input  = D_CLI_STREAM_INPUT,
        output = D_CLI_STREAM_OUTPUT,
        error  = D_CLI_STREAM_ERROR
    };
};

// 1.1.2
// DColour
//   enum: the dj_cli_colour values, `--color`'s three words; `auto` being a
// keyword, its word is automatic.
struct DColour
{
    // value
    //   enum: the modes, as the kit numbers them.
    enum value
    {
        automatic = D_CLI_COLOUR_AUTO,
        always    = D_CLI_COLOUR_ALWAYS,
        never     = D_CLI_COLOUR_NEVER
    };
};


//==============================================================================
// 2.  STREAMS AND TERMINALS
//==============================================================================

// 2.1    Sinks
//------------------------------------------------------------------------------
// 2.1.1
// output_sink / error_sink
/**
 * @brief Standard output as a sink (d_cli_sink_output).
 *
 * @note Written through the console's wide interface on a Windows console; it
 *       neither allocates nor fails.
 *
 * @return the sink.
 */
::dj_pack_sink
output_sink() D_NOEXCEPT;

/**
 * @brief Standard error as a sink (d_cli_sink_error).
 *
 * @note Written through the console's wide interface on a Windows console; it
 *       neither allocates nor fails.
 *
 * @return the sink.
 */
::dj_pack_sink
error_sink() D_NOEXCEPT;

// 2.2    Terminals
//------------------------------------------------------------------------------
// 2.2.1
// is_terminal
/**
 * @brief Whether a standard stream is a terminal (d_cli_is_terminal).
 *
 * @param[in] _stream  the stream.
 * @return whether it is a terminal.
 */
bool
is_terminal(
    DStream::value _stream
) D_NOEXCEPT;

// 2.2.2
// terminal_columns
/**
 * @brief The width, in columns, of the terminal standard output is
 *        (d_cli_terminal_columns).
 *
 * @return the terminal's width; `COLUMNS` where it is none; 0 where neither
 *         says.
 */
std::size_t
terminal_columns() D_NOEXCEPT;

// 2.2.3
// colour_wanted
/**
 * @brief Whether a stream takes colour under a mode (d_cli_colour_wanted).
 *
 * @param[in] _stream  the stream.
 * @param[in] _mode    the mode: always, never or automatic.
 * @return whether it takes colour: always, never, or, automatically, for a
 *         terminal that is not `TERM=dumb`, with `NO_COLOR` unset or empty, and
 *         one the console takes ANSI sequences for.
 */
bool
colour_wanted(
    DStream::value _stream,
    DColour::value _mode
) D_NOEXCEPT;


//==============================================================================
// 3.  FILES
//==============================================================================

// 3.1    Names
//------------------------------------------------------------------------------
// 3.1.1
// is_standard
/**
 * @brief Whether a file operand names a standard stream, as `-` does
 *        (d_cli_is_standard, R11).
 *
 * @param[in] _path  the operand.
 * @return whether it is `-`.
 */
bool
is_standard(
    DCString _path
) D_NOEXCEPT;

// 3.2    Reading and writing
//------------------------------------------------------------------------------
// 3.2.1
// read_file
/**
 * @brief Reads a file whole, or standard input for `-`; d_cli_read_file.
 *
 * @param[in]  _path  the file's name in UTF-8, or `-`.
 * @param[out] _data  receives the bytes, replacing what it held, when they
 *                    are read; left as it was otherwise.
 * @return 0 when read, or the C call's errno value; std::bad_alloc, as
 *         std::string throws it, when the string cannot hold the bytes.
 */
int
read_file(
    DCString     _path,
    std::string& _data
);

// 3.2.2
// write_file
/**
 * @brief Writes a file whole or not at all, or standard output for `-`;
 *        d_cli_write_file.
 *
 * @param[in] _path  the file's name in UTF-8, or `-`.
 * @param[in] _data  the bytes; a std::string or a C string converts.
 * @return 0 when written, or the C call's errno value; the file is then as
 *         it was, but where only its folder could not be flushed (cli_io.h).
 */
int
write_file(
    DCString    _path,
    const DText& _data
) D_NOEXCEPT;


//==============================================================================
// 4.  DEFINITIONS
//==============================================================================

// 4.1    Streams and terminals
//------------------------------------------------------------------------------
/*
output_sink
  The C call: d_cli_sink_output.
*/
inline
::dj_pack_sink
output_sink() D_NOEXCEPT
{
    return d_cli_sink_output();
}

/*
error_sink
  The C call: d_cli_sink_error.
*/
inline
::dj_pack_sink
error_sink() D_NOEXCEPT
{
    return d_cli_sink_error();
}

/*
is_terminal
  The C call, d_cli_is_terminal, the stream as the int it takes.
*/
inline
bool
is_terminal(
    DStream::value _stream
) D_NOEXCEPT
{
    return d_cli_is_terminal(static_cast<int>(_stream));
}

/*
terminal_columns
  The C call: d_cli_terminal_columns.
*/
inline
std::size_t
terminal_columns() D_NOEXCEPT
{
    return d_cli_terminal_columns();
}

/*
colour_wanted
  The C call, d_cli_colour_wanted, the enumerations as the ints it takes.
*/
inline
bool
colour_wanted(
    DStream::value _stream,
    DColour::value _mode
) D_NOEXCEPT
{
    return d_cli_colour_wanted(static_cast<int>(_stream),
                               static_cast<int>(_mode));
}

// 4.2    Files
//------------------------------------------------------------------------------
/*
is_standard
  The C call: d_cli_is_standard.
*/
inline
bool
is_standard(
    DCString _path
) D_NOEXCEPT
{
    return d_cli_is_standard(_path.get());
}

/*
read_file
  The C call, d_cli_read_file; the bytes read are copied into the string, then
freed, before the string is touched, so that a std::bad_alloc leaks nothing.
*/
inline
int
read_file(
    DCString     _path,
    std::string& _data
)
{
    char*       bytes  = D_NULLPTR;
    std::size_t length = 0u;
    const int   result = d_cli_read_file(_path.get(),
                                         &bytes,
                                         &length);

    // nothing read
    if (result != 0)
    {
        return result;
    }

    // the bytes, owned by a string before the C buffer is freed
    struct owner
    {
        char* m_bytes;

        ~owner()
        {
            d_cli_free(m_bytes);
        }
    } const held = { bytes };

    std::string(held.m_bytes,
                length).swap(_data);

    return 0;
}

/*
write_file
  The C call: d_cli_write_file.
*/
inline
int
write_file(
    DCString    _path,
    const DText& _data
) D_NOEXCEPT
{
    return d_cli_write_file(_path.get(),
                            _data.data(),
                            _data.size());
}

}  // namespace cli
}  // namespace djinterp


#endif  // DJINTERP_TOOLS_CLI_IO_HPP

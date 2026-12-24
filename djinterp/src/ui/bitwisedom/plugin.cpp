/*******************************************************************************
* djinterp [tools]                                                    plugin.cpp
*
* The window's module: what `bitwisedom gui` loads (GRAMMAR.html, section 7).
*   The module is a program of its own, made from the host that runs it -
* its name, version, verbosity and colours bitwisedom's - so that
* `bitwisedom gui --help` is the window's help, and what the window says, it
* says as bitwisedom does. Its operands are SHEETs, every one handed to the
* window, what it will not open said on standard error as it starts and the
* run ending in trouble when it closes (window_sheet_opens); or, by --sheets,
* the setting `bitwisedom.sheets` or the build (D_CFG_BITWISEDOM_GUI_SHEETS),
* refused by the commands' own rules before any window opens
* (window_sheet_of) - ruling cli-taken 25. The module registers bitwisedom's
* djin before its program runs, so that its own run reads the setting from
* the user's file, the environment and its command line.
* Its options are the window's size and the
* display's scale, and, for building and testing, the events posted before
* the first frame and what the host linked can do besides: a screenshot on
* GLFW's, WARP on Win32's (window_features). Its `--version --verbose` says,
* after how the module was built, the host linked (window_host) and the Dear
* ImGui it draws with.
*   Each sheet named is posted to the window as the Examples menu or File >
* Open posts one, then each --do in order, before the first frame; and the
* window opens where it was left, its session kept, unless it is taking a
* screenshot.
*   On Windows, a console made for this run alone - one it was started in
* from a shortcut, not a terminal it shares - is let go before the window
* opens, so that no empty console stands behind it.
*   Nothing escapes the run function: the program's work is guarded by the
* kit, and what is made before it - the options, the request they fill -
* here.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/plugin.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <cstddef>    // std::size_t
#include <cstdio>     // std::snprintf
#include <cstdlib>    // std::strtol, std::strtod
#include <exception>  // std::exception
#include <memory>     // std::make_shared
#include <new>        // std::bad_alloc
#include <string>     // std::string
#include <vector>     // std::vector
// windows
#if defined(_WIN32)
    // NOMINMAX
    //   constant: windows.h without its min and max macros, which would
    // replace std::min and std::max, unless the build already asks for that.
    #ifndef NOMINMAX
        #define NOMINMAX 1
    #endif  // NOMINMAX
    // WIN32_LEAN_AND_MEAN
    //   constant: windows.h without the parts of the API the window does not
    // use, unless the build already asks for that.
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN 1
    #endif  // WIN32_LEAN_AND_MEAN
    #include <windows.h>  // GetConsoleProcessList, FreeConsole
#endif  // _WIN32
// djinterp
#include "../../../inc/djinterp/tools/cli/cli.hpp"  // DProgram, command,
                                                    // D_CLI_PLUGIN
#include "../../../inc/djinterp/config/tools/bitwisedom/cfg_bitwisedom.h"  // D_INTERNAL_BITWISEDOM_GUI_SHEETS
// bitwisedom
#include "../../../inc/djinterp/tools/bitwisedom/cli.hpp"  // window_sheet_of,
                                                           // window_sheet_opens,
                                                           // register_djin
#include "../../../inc/djinterp/tools/bitwisedom/version.hpp"  // BITWISEDOM_PROGRAM,
                                                               // BITWISEDOM_VERSION
#include "../../../inc/ui/bitwisedom/host.hpp"          // run_window,
                                                        // window_host
#include "../../../inc/ui/bitwisedom/host_options.hpp"  // DWindowOptions
// imgui
#include <imgui.h>  // IMGUI_VERSION, IMGUI_HAS_DOCK

namespace
{

namespace kit = ::djinterp::cli;

using bitwisedom::gui::DWindowOptions;

// DESCRIPTION
//   constant: what the module does, as its help begins.
const char* const DESCRIPTION =
    "open bitwisedom's window on the sheets named, or where it was left";

// TESTING
//   constant: the heading the options for building and testing are listed
// under.
const char* const TESTING = "Testing";

// SIZE_LARGEST
//   constant: the most points either side of the window may be asked for.
const long SIZE_LARGEST = 32767L;

// SCALE_LEAST / SCALE_MOST
//   constants: the display scales the window may be asked to draw at -
// beyond them its fonts are too small to make or too large to hold.
const double SCALE_LEAST = 0.25;
const double SCALE_MOST  = 8.0;

// SHEETS_WORDS
//   constant: the words of --sheets, in the order of
// D_CFG_BITWISEDOM_GUI_SHEETS_*: refuse a SHEET the window cannot open
// before it opens, or report it and open the rest.
const char* const SHEETS_WORDS[] = { "refuse", "report" };

// DWindowRequest
//   struct: what `bitwisedom gui` was given: the sheets, the --do events,
// the size as typed and what to do with a sheet the window cannot open, and
// the rest of the window's options as they bind.
struct DWindowRequest
{
    std::vector<std::string> sheets;
    std::vector<std::string> events;
    std::string              size;
    std::string              unopened =
        SHEETS_WORDS[D_INTERNAL_BITWISEDOM_GUI_SHEETS - 1];
    DWindowOptions           options;
};

/**
 * @brief A --do field as the payload value it means.
 *
 * @param[in] _text  the field.
 * @return `true` or `false` for those words; a whole number; a real one; else
 *         the text.
 */
::djinterp::DOptionValue
value_of(
    const std::string& _text
)
{
    if (_text == "true")
    {
        return ::djinterp::DOptionValue(true);
    }

    if (_text == "false")
    {
        return ::djinterp::DOptionValue(false);
    }

    char*      end   = nullptr;
    const long whole = std::strtol(_text.c_str(),
                                   &end,
                                   10);

    if ( (!_text.empty()) &&
         (*end == '\0') )
    {
        return ::djinterp::DOptionValue(whole);
    }

    const double real = std::strtod(_text.c_str(),
                                    &end);

    if ( (!_text.empty()) &&
         (*end == '\0') )
    {
        return ::djinterp::DOptionValue(real);
    }

    return ::djinterp::DOptionValue(_text);
}

/**
 * @brief A --do argument as the event it posts.
 *
 * @param[in] _text  the argument: KIND, then :VALUE and :TARGET where it gives
 *                   them.
 * @return the event, its payload's "value" and "target" where the argument
 *         gives them, each as value_of reads it.
 */
uxoxo::event
event_of(
    const std::string& _text
)
{
    uxoxo::event      made;
    const std::size_t first  = _text.find(':');
    const std::size_t second = (first == std::string::npos)
                                   ? std::string::npos
                                   : _text.find(':',
                                                first + 1);

    made.kind = _text.substr(0,
                             first);

    if (first != std::string::npos)
    {
        made.payload.set("value",
                         value_of(_text.substr(first + 1,
                                               second - first - 1)));
    }

    if (second != std::string::npos)
    {
        made.payload.set("target",
                         value_of(_text.substr(second + 1)));
    }

    return made;
}

/**
 * @brief One side of a WxH size.
 *
 * @param[in]  _text  where the side begins.
 * @param[out] _end   where it stopped.
 * @return the side - digits alone, from 1 to SIZE_LARGEST - or -1 for anything
 *         else.
 */
long
side_of(
    const char*  _text,
    const char*& _end
)
{
    long side = 0L;

    _end = _text;

    while ( (*_end >= '0')  &&
            (*_end <= '9')  &&
            (side <= SIZE_LARGEST) )
    {
        side = side * 10L + static_cast<long>(*_end - '0');
        ++_end;
    }

    return ( (_end != _text)  &&
             (side >= 1L)     &&
             (side <= SIZE_LARGEST) )
           ? side
           : -1L;
}

/**
 * @brief A WxH size as its two sides: each as side_of takes one, an x between
 *        them and nothing after.
 *
 * @param[in]  _text    the size, as typed.
 * @param[out] _width   its width.
 * @param[out] _height  its height.
 * @return `true` for a size; `false`, the sides untouched, for anything else.
 */
bool
size_of(
    const std::string& _text,
    int&               _width,
    int&               _height
)
{
    const char* end   = nullptr;
    const long  width = side_of(_text.c_str(),
                                end);

    if ( (width < 0L) ||
         (*end != 'x') )
    {
        return false;
    }

    const long height = side_of(end + 1,
                                end);

    if ( (height < 0L) ||
         (*end != '\0') )
    {
        return false;
    }

    _width  = static_cast<int>(width);
    _height = static_cast<int>(height);

    return true;
}

/**
 * @brief --size's check.
 *
 * @param[in] _text  the size, as typed.
 * @return nothing for a size, else what one is.
 */
std::string
size_problem(
    const std::string& _text
)
{
    int width  = 0;
    int height = 0;

    return size_of(_text,
                   width,
                   height)
               ? std::string()
               : "'" + _text + "' is not WxH: two whole numbers of points, "
                 "from 1 to " + std::to_string(SIZE_LARGEST) +
                 ", as 1600x960";
}

/**
 * @brief --scale's check.
 *
 * @param[in] _text  the scale, as typed.
 * @return nothing for a number from SCALE_LEAST to SCALE_MOST, else what a
 *         scale is.
 */
std::string
scale_problem(
    const std::string& _text
)
{
    char*        end   = nullptr;
    const double scale = std::strtod(_text.c_str(),
                                     &end);

    if ( (!_text.empty())        &&
         (*end == '\0')          &&
         (scale >= SCALE_LEAST)  &&
         (scale <= SCALE_MOST) )
    {
        return std::string();
    }

    char what[64];  // filled before it is read

    (void)std::snprintf(what,
                        sizeof(what),
                        "a number from %g to %g, as 1.5",
                        SCALE_LEAST,
                        SCALE_MOST);

    return "'" + _text + "' is not a scale: " + what;
}

/**
 * @brief --sheets' check.
 *
 * @param[in] _text  the word, as typed.
 * @return nothing for one of SHEETS_WORDS, else what they are.
 */
std::string
sheets_problem(
    const std::string& _text
)
{
    return ( (_text == SHEETS_WORDS[0]) ||
             (_text == SHEETS_WORDS[1]) )
               ? std::string()
               : "'" + _text + "' is not " + SHEETS_WORDS[0] + " or " +
                 SHEETS_WORDS[1];
}

/**
 * @brief --do's check.
 *
 * @param[in] _text  the event, as typed.
 * @return nothing for an event that begins with its kind, else that it needs
 *         one.
 */
std::string
event_problem(
    const std::string& _text
)
{
    return ( (_text.empty()) ||
             (_text[0] == ':') )
               ? std::string("an event begins with its KIND")
               : std::string();
}

/**
 * @brief Adds the operands and the options every host acts on to the command,
 *        then, under their heading, the testing options the host linked acts
 *        on.
 *
 * @param[in]  _root     the command; a handle, so the options go on the
 *                       program's own.
 * @param[out] _request  what the options bind to.
 */
void
add_options(
    kit::DCommand   _root,
    DWindowRequest& _request
)
{
    const int features = bitwisedom::gui::window_features();

    _root.add_option("SHEET",
                     _request.sheets,
                     "a sheet to open: a sheet file, a bitfield, an export or "
                     "a header to import; example:NAME for a built-in "
                     "example");
    _root.add_option("--sheets",
                     _request.unopened,
                     "what to do with a SHEET the window cannot open: report "
                     "it on standard error, open the rest and end in "
                     "trouble; or refuse it before the window opens "
                     "(default: the setting bitwisedom.sheets, " +
                     _request.unopened + " unless set)")
         .type_name("HOW")
         .check(sheets_problem);
    _root.add_option("--size",
                     _request.size,
                     "the window's size, in points (default 1600x960)")
         .type_name("WxH")
         .check(size_problem);
    _root.add_option("--scale",
                     _request.options.scale,
                     "the display's scale, in place of the one it reports")
         .type_name("S")
         .check(scale_problem);
    _root.add_option("--do",
                     _request.events,
                     "post an event before the first frame, as an element "
                     "would: VALUE and TARGET are numbers where they read as "
                     "one, true or false, or text")
         .type_name("KIND[:VALUE[:TARGET]]")
         .check(event_problem)
         .group(TESTING);

    if ((features & bitwisedom::gui::window_feature_screenshot) != 0)
    {
        _root.add_option("--screenshot",
                         _request.options.screenshot,
                         "draw the frames --frames says, write the last to "
                         "FILE as a binary PPM, - for standard output, and "
                         "close; nothing read from or kept in the settings "
                         "or the session")
             .type_name("FILE")
             .group(TESTING);
        _root.add_option("--frames",
                         _request.options.frames,
                         "the frames a screenshot draws (default 6)")
             .type_name("N")
             .check(kit::range(1,
                               100000))
             .needs("--screenshot")
             .group(TESTING);
    }

    if ((features & bitwisedom::gui::window_feature_warp) != 0)
    {
        _root.add_flag("--warp",
                       _request.options.warp,
                       "draw with Direct3D's software rasterizer, WARP, "
                       "whatever the GPU, to tell the GPU's faults from the "
                       "drawing's")
             .group(TESTING);
    }

    return;
}

/**
 * @brief Posts each SHEET as the window opens it: an example as the Examples
 *        menu posts one, by its place; a file as File > Open posts one, by its
 *        path.
 *
 * @param[in,out] _program   the program, which says what the window will not
 *                           open.
 * @param[in]     _sheets    the sheets, as given.
 * @param[in]     _report    whether a sheet the window will not open is
 *                           reported, the rest opened, rather than refused.
 * @param[in,out] _options   the window's options, whose events the sheets join.
 * @param[out]    _unopened  whether, reporting, a sheet was met that the window
 *                           will not open.
 * @return `true`, reporting; refusing, `false` at the first sheet the window
 *         could not open, having said why.
 */
bool
post_sheets(
    kit::DProgram&                  _program,
    const std::vector<std::string>& _sheets,
    bool                            _report,
    DWindowOptions&                 _options,
    bool&                           _unopened
)
{
    _unopened = false;

    for (const std::string& each : _sheets)
    {
        bitwisedom::DWindowSheet sheet;
        uxoxo::event             made;

        if (_report)
        {
            _unopened = ( (!bitwisedom::window_sheet_opens(_program,
                                                           each,
                                                           sheet)) ||
                          (_unopened) );
        }
        else if (!bitwisedom::window_sheet_of(_program,
                                              each,
                                              sheet))
        {
            return false;
        }

        made.kind = (sheet.example >= 0) ? "file.example" : "file.open";
        made.payload.set("value",
                         (sheet.example >= 0)
                             ? ::djinterp::DOptionValue(
                                   static_cast<long>(sheet.example))
                             : ::djinterp::DOptionValue(sheet.path));
        _options.events.push_back(made);
    }

    return true;
}

#if defined(_WIN32)

/**
 * @brief Lets go of a console this run alone holds, so that no empty
 *        console stands behind the window.
 *
 * On Windows: a console made for the run, as a shortcut starts a console
 * program, is let go; one shared with the terminal that started the run is
 * kept, to be heard.
 */
void
leave_console()
{
    DWORD holders[2] = { 0, 0 };

    // this run the console's only holder: it was made for the run
    if (::GetConsoleProcessList(holders,
                                2) == 1)
    {
        (void)::FreeConsole();
    }

    return;
}

#else

/**
 * @brief Lets go of a console this run alone holds, so that no empty console
 *        stands behind the window.
 *
 * Nothing, beyond Windows: a terminal's console is the terminal's own.
 */
void
leave_console()
{
    return;
}

#endif  // _WIN32

/**
 * @brief Whether a SHEET the window cannot open is reported, the rest opened,
 *        rather than refused.
 *
 * @param[in] _root     the command, parsed.
 * @param[in] _request  what it was given: its --sheets.
 * @return as --sheets says, or where it was not given, as `bitwisedom.sheets`
 *         does.
 */
bool
reporting(
    kit::DCommand         _root,
    const DWindowRequest& _request
)
{
    const int setting = bitwisedom::sheets_setting();

    if ( (_root.count("--sheets") == 0u) &&
         ( (setting == D_CFG_BITWISEDOM_GUI_SHEETS_REFUSE) ||
           (setting == D_CFG_BITWISEDOM_GUI_SHEETS_REPORT) ) )
    {
        return (setting == D_CFG_BITWISEDOM_GUI_SHEETS_REPORT);
    }

    return (_request.unopened == SHEETS_WORDS[1]);
}

/**
 * @brief The module's work: the sheets named, then each --do, as the events the
 *        window posts first; the size asked; and the window, run.
 *
 * @param[in,out] _program  the program.
 * @param[in]     _root     the command, parsed.
 * @param[in,out] _request  what it was given; its options are completed here.
 * @return the window's status, or D_CLI_EXIT_TROUBLE where a sheet it was
 *         handed could not be opened.
 */
int
open_window(
    kit::DProgram&  _program,
    kit::DCommand   _root,
    DWindowRequest& _request
)
{
    DWindowOptions& options  = _request.options;
    const bool      report   = reporting(_root,
                                         _request);
    bool            unopened = false;

    if (!post_sheets(_program,
                     _request.sheets,
                     report,
                     options,
                     unopened))
    {
        return D_CLI_EXIT_TROUBLE;
    }

    for (const std::string& each : _request.events)
    {
        options.events.push_back(event_of(each));
    }

    // checked as it was parsed
    if (!_request.size.empty())
    {
        (void)size_of(_request.size,
                      options.width,
                      options.height);
    }

    leave_console();

    const int status = bitwisedom::gui::run_window(_program,
                                                   options);

    return (unopened) ? D_CLI_EXIT_TROUBLE : status;
}

/**
 * @brief Adds the window's lines to the program's version: the host as it names
 *        itself, and Dear ImGui - its docking branch, where it is that - each a
 *        line.
 *
 * @param[in,out] _window  the program; a want of memory is kept in it, which
 *                         its run says.
 */
void
add_window_build(
    kit::DProgram& _window
)
{
#if defined(IMGUI_HAS_DOCK)
    const char* const branch = ", docking";
#else
    const char* const branch = "";
#endif

    (void)_window.add_build("window",
                            bitwisedom::gui::window_host());
    (void)_window.add_build("imgui",
                            std::string(IMGUI_VERSION) + branch);

    return;
}

/**
 * @brief The module's run function.
 *
 * @param[in] _host  the host that loaded the module.
 * @param[in] _argc  the count of arguments.
 * @param[in] _argv  the arguments.
 * @return the run's status: D_CLI_EXIT_TROUBLE where making the program's
 *         options threw.
 *
 * Its program is made from the host; then the operands and options, the
 * window's lines in its version, and the work, the window. What making them
 * throws is said, and the run is trouble: nothing crosses into the program that
 * loaded it.
 */
int
run_gui(
    const dj_cli_plugin_host* _host,
    int                       _argc,
    const char* const*        _argv
)
{
    kit::DProgram window(*_host,
                         DESCRIPTION);

    try
    {
        const std::shared_ptr<DWindowRequest> request =
            std::make_shared<DWindowRequest>();
        kit::DCommand                         root(window);

        add_options(root,
                    *request);
        add_window_build(window);
        window.set_main(
            [request](kit::DProgram& _program, kit::DCommand _root)
            {
                return open_window(_program,
                                   _root,
                                   *request);
            });

        // bitwisedom's djin, so that this program reads its settings too
        if (!bitwisedom::register_djin())
        {
            window.report(kit::DSeverity::warning,
                          "bitwisedom's settings could not be registered: "
                          "the build's defaults stand");
        }

        return window.run(_argc,
                          _argv);
    }
    catch (const std::bad_alloc&)
    {
        window.report(kit::DSeverity::error,
                      "out of memory");
    }
    catch (const std::exception& _exception)
    {
        window.report(kit::DSeverity::error,
                      _exception.what());
    }
    catch (...)
    {
        window.report(kit::DSeverity::error,
                      "the window's options could not be made");
    }

    return D_CLI_EXIT_TROUBLE;
}

}  // anonymous namespace

D_CLI_PLUGIN(BITWISEDOM_PROGRAM,
             BITWISEDOM_VERSION,
             "gui",
             "open the window",
             run_gui)

/*******************************************************************************
* djinterp [tools]                                                cli_plugin.hpp
*
* The command-line kit's C++ face: modules.
*   A program's side of a plugin is program::add_plugin (cli_program.hpp),
* and a module's side is a program made from its host, program(host); what
* is here is the rest of cli_plugin.h for C++: the program's own file, the
* search for a module, and DPluginModule, which holds one loaded. A module
* written in C++ defines its entry point with D_CLI_PLUGIN, as a C module
* does: the macro is C and C++ alike, and the module's run function must
* not let an exception out into the C frame that calls it - running a
* cli::program, whose work is guarded, is the usual way to be sure.
*
* HOW TO USE
* ----------
*   A program declares a command that is a module with program::add_plugin, and
* the run finds, loads, checks and runs it. A module defines its entry point
* with D_CLI_PLUGIN and makes its own program from the host, program(host). For
* a loader's tests and tools: executable_path is the program's own file,
* find_plugin searches for a command's module, and a DPluginModule loads one and
* unloads it when it goes.
*
* OPTIONS
* -------
*   As cli_plugin.h's: `cli.plugin_search`, the root's `plugin_path` and
* `cli.plugin_strict_version` (cli_settings.h); a program's own path, its say on
* versions, and its say on a privileged run, `cli.privileged_refuse`, which only
* the program sets in such a run.
*
* CONFIGURATION
* -------------
*   As cli_plugin.h's: the D_CFG_CLI_PLUGIN* and D_CFG_CLI_PRIVILEGED_* knobs of
* cfg_cli.h (1.6), which remove the loader, set the settings' defaults, and
* decide what a privileged run does.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/tools/cli/cli_plugin.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILES
    -----
    1.  The program's file
         1.  executable_path
    2.  Finding a module
         1.  find_plugin
2.  MODULES
    -------
    1.  The class
         1.  DPluginModule
3.  DEFINITIONS
    -----------
    1.  Files
    2.  DPluginModule
*/

#ifndef DJINTERP_TOOLS_CLI_PLUGIN_HPP
#define DJINTERP_TOOLS_CLI_PLUGIN_HPP 1

// std
#include <string>  // std::string
// djinterp
#include "../../cpp/djinterp.hpp"                         // framework root
#include "../../modules/parse/cpp/cli/arg_parser/arg_common.hpp"  // DCString,
                                                                  // DStatus,
                                                                  // DScratch
#include "./c/cli_io.h"                                   // d_cli_free
#include "./c/cli_plugin.h"                               // the C calls,
                                                          // dj_cli_module


namespace djinterp
{
namespace cli
{

// the argument parser's names, which a program makes its definitions
// with, carried by the kit's namespace, so that `kit::command` and
// `kit::program` are spelled alike
using namespace ::djinterp::parse::cli;


//==============================================================================
// 1.  FILES
//==============================================================================

// 1.1    The program's file
//------------------------------------------------------------------------------
// 1.1.1
// executable_path
/**
 * @brief Finds the file the running program was started from;
 *        d_cli_executable_path.
 *
 * @param[in]  _argv0  the program's `argv[0]`, for the fallback.
 * @param[out] _path   receives the absolute path in UTF-8 when found; left
 *                     as it was otherwise.
 * @return 0 when found, or the C call's errno value; std::bad_alloc, as
 *         std::string throws it, when the string cannot hold the path.
 */
int
executable_path(
    DCString     _argv0,
    std::string& _path
);

// 1.2    Finding a module
//------------------------------------------------------------------------------
// 1.2.1
// find_plugin
/**
 * @brief Finds the module of a program's command; d_cli_plugin_find.
 *
 * @param[in]  _program     the program's name.
 * @param[in]  _name        the command's.
 * @param[in]  _executable  the program's own file; empty leaves only
 *                          PROGRAM_PLUGIN_PATH to search.
 * @param[out] _found       receives the module's path when found.
 * @param[out] _searched    receives the directories searched, a line each.
 * @return the C call's status: ok when found, D_ARG_ERROR_FILE when no
 *         directory held it; std::bad_alloc, as std::string throws it,
 *         when a string cannot be made.
 */
DStatus
find_plugin(
    DCString     _program,
    DCString     _name,
    DCString     _executable,
    std::string& _found,
    std::string& _searched
);


//==============================================================================
// 2.  MODULES
//==============================================================================

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DPluginModule
//   class: a dj_cli_module: a module loaded, or none. Its destructor unloads
// it, as unload() does - for a loader's tests and tools; a program that
// runs a window keeps the module for the process's life, as add_plugin's
// command does. Neither copied nor moved.
class DPluginModule
{
public:
    /**
     * @brief Makes a holder of no module.
     */
    DPluginModule() D_NOEXCEPT;

    /**
     * @brief Unloads the module held, if any, as unload() does.
     */
    ~DPluginModule();

    /**
     * @brief Loads a module, and checks it belongs to a program; the one
     *        held before is unloaded first; d_cli_module_load.
     *
     * @param[in]  _path     the module's file, in UTF-8.
     * @param[in]  _program  the program it must belong to.
     * @param[in]  _version  the version it must belong to; NULL accepts any.
     * @param[out] _why      receives why, when it was refused.
     * @return the C call's status: ok when loaded; std::bad_alloc, as
     *         std::string throws it, when `_why` cannot be made.
     */
    DStatus load(
        DCString     _path,
        DCString     _program,
        DCString     _version,
        std::string& _why
    );

    /**
     * @brief Unloads the module held, if any; d_cli_module_unload.
     *
     * @warning What the module started that outlives its run then runs code
     *          that is gone; see d_cli_module_unload.
     */
    void unload() D_NOEXCEPT;

    /**
     * @brief Says whether a module is held.
     *
     * @return whether one is.
     */
    bool loaded() const D_NOEXCEPT;

    /**
     * @brief The record of the module held.
     *
     * @return the record; NULL for none.
     */
    const ::dj_cli_plugin* plugin() const D_NOEXCEPT;

    /**
     * @brief The file the module held came from.
     *
     * @return the file's name; "" for none.
     */
    const char* path() const D_NOEXCEPT;

    /**
     * @brief The C record.
     *
     * @return the record.
     */
    const ::dj_cli_module& get() const D_NOEXCEPT;

private:
    D_DELETED_FN(DPluginModule(const DPluginModule& _other))
    D_DELETED_FN(DPluginModule& operator=(const DPluginModule& _other))

    ::dj_cli_module m_module;
};


//==============================================================================
// 3.  DEFINITIONS
//==============================================================================

// 3.1    Files
//------------------------------------------------------------------------------
/*
executable_path
  The C call, d_cli_executable_path; what it allocates is freed before the
string is touched, so that a std::bad_alloc leaks nothing.
*/
inline
int
executable_path(
    DCString     _argv0,
    std::string& _path
)
{
    char*     found  = D_NULLPTR;
    const int result = d_cli_executable_path(_argv0.get(),
                                             &found);

    // not found
    if (result != 0)
    {
        return result;
    }

    // the path, owned by a string before the C copy is freed
    struct owner
    {
        char* m_text;

        ~owner()
        {
            d_cli_free(m_text);
        }
    } const held = { found };

    std::string(held.m_text).swap(_path);

    return 0;
}

/*
find_plugin
  The C call, d_cli_plugin_find; what it allocates is freed before a string is
touched, so that a std::bad_alloc leaks nothing.
*/
inline
DStatus
find_plugin(
    DCString     _program,
    DCString     _name,
    DCString     _executable,
    std::string& _found,
    std::string& _searched
)
{
    ::djinterp::parse::cli::internal::DScratch found;
    ::djinterp::parse::cli::internal::DScratch searched;
    const char* const executable = ( (_executable.get() != D_NULLPTR) &&
                                     (_executable.get()[0] != '\0') )
                                   ? _executable.get()
                                   : D_NULLPTR;
    const DStatus      result(d_cli_plugin_find(_program.get(),
                                                _name.get(),
                                                executable,
                                                found.get(),
                                                searched.get()));

    _found    = found.str();
    _searched = searched.str();

    return result;
}

// 3.2    DPluginModule
//------------------------------------------------------------------------------
/*
DPluginModule
  The C record, made empty.
*/
inline
DPluginModule::DPluginModule() D_NOEXCEPT
{
    const ::dj_cli_module none = D_CLI_MODULE_INIT;

    m_module = none;
}

/*
DPluginModule::~DPluginModule
  The C call: d_cli_module_unload.
*/
inline
DPluginModule::~DPluginModule()
{
    d_cli_module_unload(&m_module);
}

/*
DPluginModule::load
  The C call, d_cli_module_load; the reason is kept in a scratch buffer until it
is copied out.
*/
inline
DStatus DPluginModule::load(
    DCString     _path,
    DCString     _program,
    DCString     _version,
    std::string& _why
)
{
    ::djinterp::parse::cli::internal::DScratch why;

    d_cli_module_unload(&m_module);

    const DStatus result(d_cli_module_load(&m_module,
                                           _path.get(),
                                           _program.get(),
                                           _version.get(),
                                           why.get()));

    _why = why.str();

    return result;
}

/*
DPluginModule::unload
  The C call: d_cli_module_unload.
*/
inline
void DPluginModule::unload() D_NOEXCEPT
{
    d_cli_module_unload(&m_module);

    return;
}

/*
DPluginModule::loaded
  A module is held while the record has its plugin.
*/
inline
bool DPluginModule::loaded() const D_NOEXCEPT
{
    return (m_module.plugin != D_NULLPTR);
}

/*
DPluginModule::plugin
  The record's plugin.
*/
inline
const ::dj_cli_plugin* DPluginModule::plugin() const D_NOEXCEPT
{
    return m_module.plugin;
}

/*
DPluginModule::path
  The record's path, or "" for none.
*/
inline
const char* DPluginModule::path() const D_NOEXCEPT
{
    return (m_module.path != D_NULLPTR) ? m_module.path : "";
}

/*
DPluginModule::get
  The record itself.
*/
inline
const ::dj_cli_module& DPluginModule::get() const D_NOEXCEPT
{
    return m_module;
}

}  // namespace cli
}  // namespace djinterp


#endif  // DJINTERP_TOOLS_CLI_PLUGIN_HPP

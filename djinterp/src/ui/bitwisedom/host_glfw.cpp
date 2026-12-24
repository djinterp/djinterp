/*******************************************************************************
* djinterp [tools]                                                 host_glfw.cpp
*
* The window's host on GLFW and OpenGL 3: Linux, macOS, and Windows where GLFW
* is installed.
*   The host owns the window, the GL context and ImGui's context and
* backends; each frame it runs the app between NewFrame and Render. It reads
* no command line: `bitwisedom gui` reads that (plugin.cpp), and gives it the
* events to post before the first frame, the window's size, the display's
* scale, and a screenshot - for building and testing rather than for users:
* the frames asked for drawn, the last written as a binary PPM, whole or not
* at all as the kit writes a file, and the window closed. So a script can
* open an example, select a row, bring a tab to the front and photograph the
* result.
*   The window keeps the user's settings file, at preferences_path() - the
* layout of its windows, the tables' column widths and the user's own
* preferences last from one run to the next - and its session, at
* session_path(): its workspaces and every sheet in them, unsaved changes
* too, so it opens where it was left. A screenshot neither reads nor writes
* either, so it shows the window as built. A file dropped on the window is
* opened as File > Open opens one.
*   What GLFW says is said through the module's program: why a window could
* not be opened, as an error that ends the run in trouble; anything after,
* as a warning. The window's version names GLFW as the window runs it, and
* the GL context it asks for.
*
*
* requires:  C++17 <--> C++26
* path:      /src/ui/bitwisedom/host_glfw.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../inc/ui/bitwisedom/host.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string, std::to_string
#include <vector>   // std::vector
// imgui
#include <imgui.h>               // ImGui
#include <imgui_impl_glfw.h>     // the GLFW platform backend
#include <imgui_impl_opengl3.h>  // the OpenGL 3 renderer backend
// glfw
#include <GLFW/glfw3.h>  // glfw*, and the system's GL 1.1 header
// djinterp
#include "../../../inc/djinterp/tools/cli/cli.hpp"  // DProgram, DSeverity,
                                                    // exit statuses
// bitwisedom
#include "../../../inc/ui/bitwisedom/app.hpp"    // DApp, preferences_path
#include "../../../inc/ui/bitwisedom/theme.hpp"  // dpi_scale


namespace
{

namespace kit = ::djinterp::cli;

using bitwisedom::gui::DApp;
using bitwisedom::gui::DWindowOptions;

// CONTEXT_MAJOR / CONTEXT_MINOR / SHADER_VERSION / CONTEXT_NAME
//   constants: the GL context the window asks for - 3.2 core where the
// platform insists (macOS), 3.0 elsewhere - the shaders' version to match,
// and the context as the window's version names it.
#if defined(__APPLE__)
const int         CONTEXT_MAJOR  = 3;
const int         CONTEXT_MINOR  = 2;
const char* const SHADER_VERSION = "#version 150";
const char* const CONTEXT_NAME   = "OpenGL 3.2 core";
#else
const int         CONTEXT_MAJOR  = 3;
const int         CONTEXT_MINOR  = 0;
const char* const SHADER_VERSION = "#version 130";
const char* const CONTEXT_NAME   = "OpenGL 3.0";
#endif

// DGlfwVoice
//   struct: what GLFW said last - the reason a window that could not be
// opened gives - and, once the window is open, the program that says the
// rest as warnings.
struct DGlfwVoice
{
    const kit::DProgram* program = nullptr;
    std::string          last;
};

/**
 * @brief What GLFW said last, and the program that says the rest, for GLFW's
 *        error callback, which has no other way to reach them.
 *
 * @return the voice, a function-local static.
 */
DGlfwVoice&
voice()
{
    static DGlfwVoice held;

    return held;
}

/**
 * @brief GLFW's error callback.
 *
 * @param[in] _code     GLFW's error code.
 * @param[in] _message  its words; `nullptr` for none.
 *
 * Its words are kept, for an error that keeps the window from opening; once the
 * window is open, they are said as a warning.
 */
void
report_glfw_error(
    int         _code,
    const char* _message
)
{
    DGlfwVoice& said = voice();

    said.last = "GLFW error " + std::to_string(_code) + ": " +
                ((_message != nullptr) ? _message : "no words");

    if (said.program != nullptr)
    {
        said.program->report(kit::DSeverity::warning,
                             said.last);
    }

    return;
}

/**
 * @brief Says that the window could not be opened, with what GLFW said last.
 *
 * @param[in] _program  the program, which says it.
 * @return D_CLI_EXIT_TROUBLE.
 */
int
cannot_open(
    const kit::DProgram& _program
)
{
    const std::string& last = voice().last;

    _program.report(kit::DSeverity::error,
                    last.empty() ? std::string("cannot open the window")
                                 : "cannot open the window: " + last);

    return D_CLI_EXIT_TROUBLE;
}

/**
 * @brief Writes the framebuffer as a binary PPM, top row first, as the kit
 *        writes a file: whole or not at all.
 *
 * @param[in] _path    the file; "-" is standard output.
 * @param[in] _width   the framebuffer's width, in pixels.
 * @param[in] _height  its height, in pixels.
 * @return 0, or the errno value the write failed with.
 */
int
write_ppm(
    const std::string& _path,
    int                _width,
    int                _height
)
{
    const std::size_t row = static_cast<std::size_t>(_width) * 3u;
    std::vector<unsigned char> pixels(row *
                                      static_cast<std::size_t>(_height));
    std::string image = "P6\n" + std::to_string(_width) +
                        " " + std::to_string(_height) +
                        "\n255\n";

    glPixelStorei(GL_PACK_ALIGNMENT,
                  1);
    glReadPixels(0,
                 0,
                 _width,
                 _height,
                 GL_RGB,
                 GL_UNSIGNED_BYTE,
                 pixels.data());
    image.reserve(image.size() + pixels.size());

    // GL's rows run bottom to top; a PPM's top to bottom
    for (int y = _height - 1; y >= 0; --y)
    {
        const unsigned char* const first =
            pixels.data() + static_cast<std::size_t>(y) * row;

        image.append(reinterpret_cast<const char*>(first),
                     row);
    }

    return kit::write_file(_path,
                           image);
}

/**
 * @brief The files dropped on the window since the last frame, as GLFW gives
 *        their paths: in UTF-8.
 *
 * @return the list, a function-local static.
 */
std::vector<std::string>&
dropped()
{
    static std::vector<std::string> held;

    return held;
}

/**
 * @brief GLFW's drop callback: the paths dropped added to dropped(), for the
 *        next frame to post.
 *
 * @param[in,out] _window  the window; not read.
 * @param[in]     _count   how many paths.
 * @param[in]     _paths   the paths, in UTF-8.
 */
void
take_drop(
    GLFWwindow*  _window,
    int          _count,
    const char** _paths
)
{
    (void)_window;

    for (int i = 0; i < _count; ++i)
    {
        dropped().emplace_back(_paths[i]);
    }

    return;
}

/**
 * @brief Starts GLFW, then opens the window and its GL context.
 *
 * @param[in]  _options  the window's options: its size, and whether it is
 *                       hidden, for a screenshot.
 * @param[out] _glsl     the shaders' version, to match the context.
 * @return the window, or `nullptr`, GLFW let go, when either fails.
 *
 * The context is CONTEXT_MAJOR.CONTEXT_MINOR, core and forward-compatible on
 * macOS.
 */
GLFWwindow*
open_window(
    const DWindowOptions& _options,
    const char*&          _glsl
)
{
    if (!glfwInit())
    {
        return nullptr;
    }

    _glsl = SHADER_VERSION;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,
                   CONTEXT_MAJOR);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,
                   CONTEXT_MINOR);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_PROFILE,
                   GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,
                   GL_TRUE);
#endif

    if (!_options.screenshot.empty())
    {
        glfwWindowHint(GLFW_VISIBLE,
                       GLFW_FALSE);
    }

    GLFWwindow* const window = glfwCreateWindow(_options.width,
                                                _options.height,
                                                "bitwis(e)dom",
                                                nullptr,
                                                nullptr);

    if (window == nullptr)
    {
        glfwTerminate();

        return nullptr;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    return window;
}

/**
 * @brief Starts ImGui over the window: its context and backends, and the fonts
 *        at the display's scale.
 *
 * @param[in,out] _window   the window, its GL context current.
 * @param[in]     _options  the window's options: the scale asked for, or 0 for
 *                          the window's content scale.
 * @param[in]     _glsl     the shaders' version, as open_window gave it.
 *
 * The window keeps its own settings file, so ImGui keeps none.
 */
void
start_imgui(
    GLFWwindow*           _window,
    const DWindowOptions& _options,
    const char*           _glsl
)
{
    float scale = _options.scale;

    if (scale <= 0.0f)
    {
        float x = 1.0f;
        float y = 1.0f;

        glfwGetWindowContentScale(_window,
                                  &x,
                                  &y);
        scale = (x > 0.0f) ? x : 1.0f;
    }

    bitwisedom::gui::dpi_scale() = scale;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui_ImplGlfw_InitForOpenGL(_window,
                                 true);
    ImGui_ImplOpenGL3_Init(_glsl);
    glfwSetDropCallback(_window,
                        take_drop);
    DApp::load_fonts(16.0f * scale);

    return;
}

/**
 * @brief Draws one frame: the files dropped since the last posted to the
 *        window, then the window between NewFrame and Render, over the theme's
 *        background.
 *
 * @param[in,out] _window  the GLFW window.
 * @param[in,out] _app     the window's state.
 * @param[out]    _width   the framebuffer's width, for a screenshot.
 * @param[out]    _height  its height.
 */
void
draw_frame(
    GLFWwindow* _window,
    DApp&       _app,
    int&        _width,
    int&        _height
)
{
    glfwPollEvents();

    for (const std::string& each : dropped())
    {
        uxoxo::event made;

        made.kind = "file.drop";
        made.payload.set("value",
                         each);
        _app.post(made);
    }

    dropped().clear();

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    _app.frame();
    ImGui::Render();

    glfwGetFramebufferSize(_window,
                           &_width,
                           &_height);
    glViewport(0,
               0,
               _width,
               _height);

    const ImVec4 clear = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);

    glClearColor(clear.x,
                 clear.y,
                 clear.z,
                 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    return;
}

/**
 * @brief Takes the screenshot, before the buffers swap: written, and said with
 *        -v; or not, and said as the kit says a file it could not write.
 *
 * @param[in] _program  the program, which says it.
 * @param[in] _options  the window's options: the screenshot's path.
 * @param[in] _width    the framebuffer's width.
 * @param[in] _height   its height.
 * @return D_CLI_EXIT_OK, or the kit's status for a file it could not write.
 */
int
photograph(
    const kit::DProgram&  _program,
    const DWindowOptions& _options,
    int                   _width,
    int                   _height
)
{
    const int failed = write_ppm(_options.screenshot,
                                 _width,
                                 _height);

    if (failed != 0)
    {
        return _program.file_error("write",
                                   _options.screenshot,
                                   failed);
    }

    _program.note(1,
                  "wrote " + _options.screenshot + " (" +
                  std::to_string(_width) + "x" + std::to_string(_height) +
                  ")");

    return D_CLI_EXIT_OK;
}

/**
 * @brief Runs the window: its events posted, then its frames until it is closed
 *        - by the user, by the window quitting, or by the screenshot, the last
 *        frame.
 *
 * @param[in]     _program  the program, which says what goes wrong.
 * @param[in,out] _window   the GLFW window, ImGui started over it.
 * @param[in]     _options  the window's options: its events, and the
 *                          screenshot's path.
 * @return D_CLI_EXIT_OK, or the screenshot's status.
 *
 * The window's session and settings are kept unless a screenshot is taken.
 */
int
run_frames(
    const kit::DProgram&  _program,
    GLFWwindow*           _window,
    const DWindowOptions& _options
)
{
    const bool kept   = _options.screenshot.empty();
    int        status = D_CLI_EXIT_OK;
    int        frame  = 0;
    DApp        bitwisedom(kept ? bitwisedom::gui::preferences_path()
                                : std::string(),
                           kept ? bitwisedom::gui::session_path()
                                : std::string());

    for (const uxoxo::event& each : _options.events)
    {
        bitwisedom.post(each);
    }

    while (!glfwWindowShouldClose(_window))
    {
        int width  = 0;
        int height = 0;

        draw_frame(_window,
                   bitwisedom,
                   width,
                   height);

        if ( (!kept) &&
             (++frame >= _options.frames) )
        {
            status = photograph(_program,
                                _options,
                                width,
                                height);
            glfwSetWindowShouldClose(_window,
                                     GLFW_TRUE);
        }

        glfwSwapBuffers(_window);

        if (bitwisedom.quitting())
        {
            glfwSetWindowShouldClose(_window,
                                     GLFW_TRUE);
        }
    }

    return status;
}

}  // anonymous namespace

/*
window_features
  A screenshot reads GL's framebuffer; WARP is Direct3D's.
*/
int
bitwisedom::gui::window_features()
{
    return static_cast<int>(window_feature_screenshot);
}

/*
window_host
  GLFW as the window runs it - glfwGetVersion may be asked before
glfwInit - the headers' too where they differ, and the context asked for.
*/
std::string
bitwisedom::gui::window_host()
{
    int major    = 0;
    int minor    = 0;
    int revision = 0;

    glfwGetVersion(&major,
                   &minor,
                   &revision);

    std::string name = "GLFW " + std::to_string(major) + "." +
                       std::to_string(minor) + "." +
                       std::to_string(revision);

    // built with other headers than the library it runs with
    if ( (major != GLFW_VERSION_MAJOR)  ||
         (minor != GLFW_VERSION_MINOR)  ||
         (revision != GLFW_VERSION_REVISION) )
    {
        name += " (built with " + std::to_string(GLFW_VERSION_MAJOR) + "." +
                std::to_string(GLFW_VERSION_MINOR) + "." +
                std::to_string(GLFW_VERSION_REVISION) + ")";
    }

    return name + ", " + CONTEXT_NAME;
}

/*
run_window
  GLFW's errors said through the program, the window opened, the frames
run, and everything let go in the order it was made.
*/
int
bitwisedom::gui::run_window(
    kit::DProgram&        _program,
    const DWindowOptions& _options
)
{
    const char* glsl = nullptr;

    voice() = DGlfwVoice();
    glfwSetErrorCallback(report_glfw_error);

    GLFWwindow* const window = open_window(_options,
                                           glsl);

    if (window == nullptr)
    {
        return cannot_open(_program);
    }

    voice().program = &_program;
    start_imgui(window,
                _options,
                glsl);

    const int status = run_frames(_program,
                                  window,
                                  _options);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    voice() = DGlfwVoice();
    glfwSetErrorCallback(nullptr);

    return status;
}

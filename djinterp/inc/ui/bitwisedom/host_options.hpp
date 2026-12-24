/*******************************************************************************
* djinterp [tools]                                              host_options.hpp
*
* What `bitwisedom gui` asks of the window's host: the events to post before
* the first frame, the window's size and scale, and the testing options. The
* module's run function (plugin.cpp) fills one from the command line and
* passes it to run_window (host.hpp), so a host reads no command line of its
* own.
*
* HOW TO USE
* ----------
*   Fill a DWindowOptions - each member left as it is here unless asked for -
* and pass it to run_window().
*
* OPTIONS
* -------
*   DWindowOptions: the window's size and scale, and, for a scripted run,
* the events to post, the frames to run and the screenshot to take.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/ui/bitwisedom/host_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_UI_BITWISEDOM_HOST_OPTIONS_HPP
#define DJINTERP_UI_BITWISEDOM_HOST_OPTIONS_HPP 1

// std
#include <string>  // std::string
#include <vector>  // std::vector
// uxoxo
#include <uxoxo/cpp/templates/element.hpp>  // event


namespace bitwisedom
{
namespace gui
{

// DWindowOptions
//   struct: what `bitwisedom gui` asked of the window: the events to post
// before the first frame - the sheets named, then each --do - and the
// testing options, each left as it is here unless asked for.
struct DWindowOptions
{
    // the events posted before the first frame, in order
    std::vector<uxoxo::event> events;

    // a screenshot: the file a binary PPM of the last of `frames` frames is
    // written to, after which the window closes; empty for none. A
    // screenshot reads and writes neither the settings nor the session
    std::string screenshot;
    int         frames = 6;

    // the window's size, in the display's points, and the display's scale:
    // 0 for the one the display reports
    int   width  = 1600;
    int   height = 960;
    float scale  = 0.0f;

    // Direct3D's software rasterizer, WARP, whatever the GPU
    bool warp = false;
};

}  // namespace gui
}  // namespace bitwisedom


#endif  // DJINTERP_UI_BITWISEDOM_HOST_OPTIONS_HPP

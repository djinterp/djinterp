/*******************************************************************************
* djinterp [tools]                                                      view.hpp
*
* The interface, as a uxoxo template built from the window's state: the
* workspace in front, its documents, and the document in front of it.
*
* HOW TO USE
* ----------
*   Build the interface from a DShellView of the window's state, and hand
* the template to uxoxo to realize; the app does this whenever the document
* in front or the window around it has changed.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/ui/bitwisedom/view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_UI_BITWISEDOM_VIEW_HPP
#define DJINTERP_UI_BITWISEDOM_VIEW_HPP 1

// std
#include <vector>  // std::vector
// uxoxo
#include <uxoxo/cpp/templates/element.hpp>  // element_template
// bitwisedom
#include "./model.hpp"  // DModel
#include "./shell.hpp"  // DShellState


namespace bitwisedom
{
namespace gui
{

// DShellView
//   struct: what the interface is built from: the window around the
// documents; the document in front; the documents of the workspace in
// front, in the order they were opened; and every document open, in every
// workspace.
struct DShellView
{
    const DShellState&         shell;
    const DModel&              front;
    std::vector<const DModel*> here;
    std::vector<const DModel*> every;
};

/**
 * @brief The whole window, as a template.
 *
 * @param[in] _view  the window's state; read, never written.
 * @return the template the app realizes on the ImGui platform.
 */
uxoxo::element_template
build_ui(
    const DShellView& _view
);

}  // namespace gui
}  // namespace bitwisedom


#endif  // DJINTERP_UI_BITWISEDOM_VIEW_HPP

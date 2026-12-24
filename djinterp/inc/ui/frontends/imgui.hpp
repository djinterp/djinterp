/*******************************************************************************
* djinterp [tools]                                                     imgui.hpp
*
*   The Dear ImGui binding: the interactive frontend.  It translates the
* framework-agnostic DDrawList (draw.hpp) into ImGui draw-list calls and offers
* two panels.  draw_scene() owns a canvas, drives an orbit camera from the mouse
* (drag to orbit, right-drag to pan, wheel to zoom) and draws the projected
* scene; the camera frames the scene the first time it is drawn.  draw_field()
* draws a scene's scalar field as a labelled grid and reports the cell under
* the mouse.  Both draw into the current window, filling the space left in it,
* so they embed in any layout; show_scene() and show_field() wrap them in a
* window of their own.
*   It lives beside the tools' windows, not in djinterp::ui, because it needs
* Dear ImGui and djinterp does not: include it only in a window that links
* Dear ImGui, with imgui.h on the include path.  Like djinterp::ui, it needs
* C++17, and below that it is empty.
*
*   USAGE (per frame, inside an ImGui frame):
*     static DViewer view;                 // camera + hover/selection, persists
*     DScene s = vis.build_scene(frame);   // rebuilt when the data changes
*     draw_scene(s, view, cfg);            // or show_scene("title", ...)
*     DFieldHit hit = draw_field(s, scale_of(s.field.value()));
*
* HOW TO USE
* ----------
*   A DViewer holds the camera; draw_scene() draws a DDrawList (draw.hpp)
* on its canvas and moves the camera from the mouse, and the two panels show
* what the scene holds and what lies under the cursor.
*
* OPTIONS
* -------
*   A DViewer's members: its camera and what the panels show.
*
* CONFIGURATION
* -------------
*   Built only at C++17 or later (D_ENV_LANG_IS_CPP17_OR_HIGHER), with Dear
* ImGui on the include path.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/ui/frontends/imgui.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_UI_FRONTENDS_IMGUI_HPP
#define DJINTERP_UI_FRONTENDS_IMGUI_HPP 1

// djinterp
#include "../../djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER  // djinterp::ui's floor

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string, std::to_string
// imgui
#include "imgui.h"  // ImGui, ImDrawList, ImVec2, IM_COL32
// djinterp
#include "../../djinterp/cpp/functional/maybe.hpp"  // DMaybe
// djinterp [ui]
#include "../../djinterp/tools/ui/config.hpp"  // DConfig
#include "../../djinterp/tools/ui/draw.hpp"    // DDrawList, DFieldLayout,
                                               // DFieldCell, project_scene,
                                               // pick_cell, layout_field,
                                               // pick_field, field_cell_rect
#include "../../djinterp/tools/ui/scene.hpp"   // DScene, DRenderCell,
                                               // DScalarField
#include "../../djinterp/tools/ui/types.hpp"   // DScalar, DVec, DCamera,
                                               // DViewport
// re_std
#include "../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_UI

NS_INTERNAL

    /**
     * @brief Converts a normalised colour channel to 0-255.
     *
     * @param[in] _v  the channel, clamped to 0..1.
     * @return the channel, 0 to 255.
     */
    D_NODISCARD inline
    int
    color_channel(
        DScalar _v
    )
    {
        DScalar v = _v;

        if (v < static_cast<DScalar>(0))
        {
            v = static_cast<DScalar>(0);
        }

        if (v > static_cast<DScalar>(1))
        {
            v = static_cast<DScalar>(1);
        }

        return static_cast<int>(v * static_cast<DScalar>(255) +
                                static_cast<DScalar>(0.5));
    }

    /**
     * @brief The space left in the current window, at least _min square.
     *
     * @param[in] _min  the least width and height.
     * @return the size.
     */
    D_NODISCARD inline
    ImVec2
    canvas(
        float _min
    )
    {
        ImVec2 size = ImGui::GetContentRegionAvail();

        size.x = (size.x < _min) ? _min : size.x;
        size.y = (size.y < _min) ? _min : size.y;

        return size;
    }

NS_END  // internal

/**
 * @brief Packs an rgba colour into ImGui's 32-bit colour.
 *
 * @param[in] _c  the colour.
 * @return the colour as ImGui packs it.
 */
D_NODISCARD inline
ImU32
to_imu32(
    const DRgba& _c
)
{
    return IM_COL32(internal::color_channel(_c.r),
                    internal::color_channel(_c.g),
                    internal::color_channel(_c.b),
                    internal::color_channel(_c.a));
}

/**
 * @brief Draws a DDrawList into an ImGui draw list, every point offset by
 *        the canvas's origin: the rectangles first, as a backdrop, then the
 *        quads, back to front, the segments over them, and the labels on
 *        top.
 *
 * @param[in] _list    the list to draw.
 * @param[in] _dl      ImGui's draw list.
 * @param[in] _origin  the canvas's origin on the screen.
 */
inline
void
render_draw_list(
    const DDrawList& _list,
    ImDrawList*      _dl,
    const ImVec2&    _origin
)
{
    // filled rectangles first, as a backdrop
    for (std::size_t i = 0; i < _list.rects.size(); ++i)
    {
        const DDrawRect& r = _list.rects[i];
        const ImVec2     p0(_origin.x + static_cast<float>(r.min[0]),
                            _origin.y + static_cast<float>(r.min[1]));
        const ImVec2     p1(_origin.x + static_cast<float>(r.max[0]),
                            _origin.y + static_cast<float>(r.max[1]));

        _dl->AddRectFilled(p0,
                           p1,
                           to_imu32(r.color));
    }

    // translucent filled quads (shape faces), back to front
    for (std::size_t i = 0; i < _list.quads.size(); ++i)
    {
        const DDrawQuad& q = _list.quads[i];
        const ImVec2     p0(_origin.x + static_cast<float>(q.a[0]),
                            _origin.y + static_cast<float>(q.a[1]));
        const ImVec2     p1(_origin.x + static_cast<float>(q.b[0]),
                            _origin.y + static_cast<float>(q.b[1]));
        const ImVec2     p2(_origin.x + static_cast<float>(q.c[0]),
                            _origin.y + static_cast<float>(q.c[1]));
        const ImVec2     p3(_origin.x + static_cast<float>(q.d[0]),
                            _origin.y + static_cast<float>(q.d[1]));

        _dl->AddQuadFilled(p0,
                           p1,
                           p2,
                           p3,
                           to_imu32(q.color));
    }

    // stroked segments over them
    for (std::size_t i = 0; i < _list.segments.size(); ++i)
    {
        const DDrawSegment& seg = _list.segments[i];
        const ImVec2        p0(_origin.x + static_cast<float>(seg.a[0]),
                               _origin.y + static_cast<float>(seg.a[1]));
        const ImVec2        p1(_origin.x + static_cast<float>(seg.b[0]),
                               _origin.y + static_cast<float>(seg.b[1]));

        _dl->AddLine(p0,
                     p1,
                     to_imu32(seg.color),
                     static_cast<float>(seg.thickness));
    }

    // text labels on top
    for (std::size_t i = 0; i < _list.labels.size(); ++i)
    {
        const DDrawLabel& lab = _list.labels[i];
        const ImVec2      p(_origin.x + static_cast<float>(lab.position[0]),
                            _origin.y + static_cast<float>(lab.position[1]));

        _dl->AddText(p,
                     to_imu32(lab.color),
                     lab.text.c_str());
    }

    return;
}

/**
 * @brief The current font's metrics, for layout_field.
 *
 * @return the metrics: the line's height and a text's width.
 */
D_NODISCARD inline
DTextMetrics
imgui_text_metrics()
{
    DTextMetrics out;

    out.line_height = static_cast<DScalar>(ImGui::GetTextLineHeight());
    out.width       = [](const std::string& _text)
    {
        return static_cast<DScalar>(ImGui::CalcTextSize(_text.c_str()).x);
    };

    return out;
}

// DViewer
//   struct: the persistent per-panel view state - the orbit camera, the
// hovered and selected cell indices (no_cell when none), and whether the
// camera has been framed on the scene yet.  Hold one per scene panel, across
// frames; clear `framed` to frame the camera again.
struct DViewer
{
    DCamera<DScalar> cam;
    std::size_t      hovered  = no_cell;
    std::size_t      selected = no_cell;
    bool             framed   = false;
};

NS_INTERNAL

    /**
     * @brief Drives the view's camera from the mouse over the canvas: drag
     *        to orbit, right-drag to pan, wheel to zoom (up is closer).
     *
     * @param[in,out] _view     the view, its camera moved.
     * @param[in]     _hovered  whether the mouse is over the canvas.
     * @param[in]     _active   whether the canvas holds a drag.
     */
    inline
    void
    scene_input(
        DViewer& _view,
        bool     _hovered,
        bool     _active
    )
    {
        const DScalar orbit_rate = static_cast<DScalar>(0.01);
        const DScalar pan_rate   = static_cast<DScalar>(0.002);
        const DScalar zoom_in    = static_cast<DScalar>(0.90);
        const DScalar zoom_out   = static_cast<DScalar>(1.10);
        ImGuiIO&      io         = ImGui::GetIO();

        if (_active)
        {
            const DScalar dx = static_cast<DScalar>(io.MouseDelta.x);
            const DScalar dy = static_cast<DScalar>(io.MouseDelta.y);

            if (io.MouseDown[0])
            {
                // drag to orbit
                _view.cam.orbit(-dx * orbit_rate,
                                -dy * orbit_rate);
            }
            else if (io.MouseDown[1])
            {
                // right-drag to pan
                _view.cam.pan(-dx * pan_rate,
                              dy * pan_rate);
            }
        }

        if ( (_hovered) &&
             (io.MouseWheel != 0.0f) )
        {
            _view.cam.zoom((io.MouseWheel > 0.0f) ? zoom_in : zoom_out);
        }

        return;
    }

    /**
     * @brief The cell under the mouse becomes the view's hovered cell, and a
     *        left release that was not a drag selects it (or clears the
     *        selection, over empty space).
     *
     * @param[in]     _scene    the scene.
     * @param[in,out] _view     the view, its hovered and selected cells set.
     * @param[in]     _vp       the canvas's viewport.
     * @param[in]     _origin   the canvas's origin on the screen.
     * @param[in]     _hovered  whether the mouse is over the canvas.
     * @param[in]     _active   whether the canvas holds a drag.
     */
    inline
    void
    scene_pick(
        const DScene&             _scene,
        DViewer&                  _view,
        const DViewport<DScalar>& _vp,
        const ImVec2&             _origin,
        bool                      _hovered,
        bool                      _active
    )
    {
        const float click_eps = 4.0f;  // a release within this is a click
        ImGuiIO&    io        = ImGui::GetIO();

        _view.hovered = no_cell;

        if ( (_hovered) &&
             (!_active) )
        {
            const DVec<2, DScalar> screen(
                static_cast<DScalar>(io.MousePos.x - _origin.x),
                static_cast<DScalar>(io.MousePos.y - _origin.y));

            _view.hovered = pick_cell(_scene,
                                      _view.cam,
                                      _vp,
                                      screen);
        }

        // the drag delta stays zero until the mouse passes the threshold, so
        // a zero delta on release means the press was a click
        const ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left,
                                                     click_eps);

        if ( (_hovered)                                       &&
             (ImGui::IsMouseReleased(ImGuiMouseButton_Left))  &&
             (drag.x == 0.0f)                                 &&
             (drag.y == 0.0f) )
        {
            _view.selected = _view.hovered;
        }

        return;
    }

    /**
     * @brief The tooltip over the hovered cell, if any: its level, its index
     *        and its value.
     *
     * @param[in] _scene    the scene.
     * @param[in] _hovered  the hovered cell's index, or no_cell.
     */
    inline
    void
    scene_tooltip(
        const DScene& _scene,
        std::size_t   _hovered
    )
    {
        if ( (_hovered == no_cell) ||
             (_hovered >= _scene.cells.size()) )
        {
            return;
        }

        const DRenderCell& hc    = _scene.cells[_hovered];
        std::string        index = "[";

        for (std::size_t k = 0; k < hc.source.indices.size(); ++k)
        {
            if (k > 0)
            {
                index += ", ";
            }

            index += std::to_string(hc.source.indices[k]);
        }

        index += "]";

        ImGui::BeginTooltip();
        ImGui::Text("level %u",
                    static_cast<unsigned>(hc.level));
        ImGui::Text("cell  %s",
                    index.c_str());

        if (hc.value.has_value())
        {
            ImGui::Text("value %.6g",
                        static_cast<double>(hc.value.value()));
        }
        else
        {
            ImGui::TextUnformatted("value --");
        }

        ImGui::EndTooltip();

        return;
    }

NS_END  // internal

/**
 * @brief An interactive canvas filling the space left in the current
 *        window: drives the orbit camera in the view from the mouse over it
 *        (drag to orbit, right-drag to pan, wheel to zoom), projects the
 *        scene, and draws it. The camera frames the scene's bounds on the
 *        first draw. Hovering a cell highlights it and shows a tooltip; a
 *        click selects it (clicking empty space clears the selection).
 *
 * @param[in]     _scene   the scene.
 * @param[in,out] _view    the view: its camera, and the hovered and
 *                         selected cells.
 * @param[in]     _config  what the scene is drawn with.
 */
inline
void
draw_scene(
    const DScene&  _scene,
    DViewer&       _view,
    const DConfig& _config
)
{
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size   = internal::canvas(64.0f);

    // a canvas-sized hit target that captures left and right drags
    ImGui::InvisibleButton(
        "##djinterp_canvas",
        size,
        ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);

    const bool               hovered = ImGui::IsItemHovered();
    const bool               active  = ImGui::IsItemActive();
    const DViewport<DScalar> vp(static_cast<DScalar>(size.x),
                                static_cast<DScalar>(size.y));

    _view.cam.set_viewport(vp);

    // the first draw aims the camera at the whole scene
    if (!_view.framed)
    {
        _view.cam.frame(_scene.bounds);
        _view.framed = true;
    }

    internal::scene_input(_view,
                          hovered,
                          active);
    internal::scene_pick(_scene,
                         _view,
                         vp,
                         origin,
                         hovered,
                         active);

    // the canvas, clipped, over a dark backdrop
    const ImVec2 canvas_end(origin.x + size.x,
                            origin.y + size.y);
    ImDrawList*  dl = ImGui::GetWindowDrawList();

    dl->PushClipRect(origin,
                     canvas_end,
                     true);
    dl->AddRectFilled(origin,
                      canvas_end,
                      IM_COL32(20,
                               22,
                               28,
                               255));

    const DDrawList list = project_scene(_scene,
                                         _view.cam,
                                         vp,
                                         _config,
                                         _view.hovered,
                                         _view.selected);

    render_draw_list(list,
                     dl,
                     origin);

    dl->PopClipRect();

    internal::scene_tooltip(_scene,
                            _view.hovered);

    return;
}

/**
 * @brief draw_scene in a window of its own.
 *
 * @param[in]     _label   the window's title.
 * @param[in]     _scene   the scene.
 * @param[in,out] _view    the view, as draw_scene takes it.
 * @param[in]     _config  what the scene is drawn with.
 */
inline
void
show_scene(
    const char*    _label,
    const DScene&  _scene,
    DViewer&       _view,
    const DConfig& _config
)
{
    ImGui::Begin(_label);
    draw_scene(_scene,
               _view,
               _config);
    ImGui::End();

    return;
}

// DFieldHit
//   struct: what the mouse is doing over a field panel - the cell under it,
// if any, and whether that cell was clicked this frame.
struct DFieldHit
{
    DMaybe<DFieldCell> hovered;
    bool               clicked = false;
};

NS_INTERNAL

    /**
     * @brief The field's cell under the mouse, if the mouse is over the
     *        panel's grid.
     *
     * @param[in] _field   the field.
     * @param[in] _layout  the panel's layout.
     * @param[in] _origin  the panel's origin on the screen.
     * @return the cell, or nothing.
     */
    D_NODISCARD inline
    DMaybe<DFieldCell>
    field_pick(
        const DScalarField& _field,
        const DFieldLayout& _layout,
        const ImVec2&       _origin
    )
    {
        const ImVec2           mouse = ImGui::GetIO().MousePos;
        const DVec<2, DScalar> point(
            static_cast<DScalar>(mouse.x - _origin.x) - _layout.grid_min[0],
            static_cast<DScalar>(mouse.y - _origin.y) - _layout.grid_min[1]);

        return pick_field(_field,
                          _layout.grid_size,
                          point);
    }

    /**
     * @brief Outlines a field's cell in the style's highlight colour.
     *
     * @param[in] _dl      ImGui's draw list.
     * @param[in] _origin  the panel's origin on the screen.
     * @param[in] _layout  the panel's layout.
     * @param[in] _field   the field.
     * @param[in] _cell    the cell.
     * @param[in] _style   the panel's style.
     */
    inline
    void
    field_outline(
        ImDrawList*         _dl,
        const ImVec2&       _origin,
        const DFieldLayout& _layout,
        const DScalarField& _field,
        const DFieldCell&   _cell,
        const DFieldStyle&  _style
    )
    {
        const DDrawRect r  = field_cell_rect(_field,
                                             _layout.grid_size,
                                             _cell);
        const DScalar   x0 = _layout.grid_min[0] + r.min[0];
        const DScalar   y0 = _layout.grid_min[1] + r.min[1];
        const DScalar   x1 = _layout.grid_min[0] + r.max[0];
        const DScalar   y1 = _layout.grid_min[1] + r.max[1];
        const ImVec2    lo(_origin.x + static_cast<float>(x0),
                           _origin.y + static_cast<float>(y0));
        const ImVec2    hi(_origin.x + static_cast<float>(x1),
                           _origin.y + static_cast<float>(y1));

        _dl->AddRect(lo,
                     hi,
                     to_imu32(_style.highlight),
                     0.0f,
                     0,
                     2.0f);

        return;
    }

    /**
     * @brief The tooltip over a field's cell: its place on each axis, by the
     *        axis's tick label where it has one, and its value.
     *
     * @param[in] _scene  the scene, for its axes.
     * @param[in] _field  the scene's field.
     * @param[in] _cell   the cell.
     */
    inline
    void
    field_tooltip(
        const DScene&       _scene,
        const DScalarField& _field,
        const DFieldCell&   _cell
    )
    {
        const DScalar v    =
            _field.values[(_cell.row * _field.width) + _cell.col];
        const auto    tick = [&_scene](std::size_t      _axis,
                                       re_std::uint32_t _i)
        {
            return ( (_axis < _scene.axes.size()) &&
                     (_i < _scene.axes[_axis].tick_labels.size()) )
                       ? _scene.axes[_axis].tick_labels[_i]
                       : std::to_string(_i);
        };

        ImGui::BeginTooltip();
        ImGui::Text("x %s   y %s",
                    tick(0,
                         _cell.col).c_str(),
                    tick(1,
                         _cell.row).c_str());

        // a value that is not equal to itself is NaN: no value
        if (v == v)
        {
            ImGui::Text("value %.6g",
                        static_cast<double>(v));
        }
        else
        {
            ImGui::TextUnformatted("value --");
        }

        ImGui::EndTooltip();

        return;
    }

NS_END  // internal

/**
 * @brief Draws the scene's scalar field as a labelled grid (layout_field)
 *        filling the space left in the current window, with the overlay on
 *        top. The cell under the mouse is outlined in the style's highlight
 *        colour and, if the style asks, described in a tooltip; the result
 *        reports it, and whether it was clicked, so a caller can add its own
 *        tooltip or act on the click instead.
 *
 * @param[in] _scene    the scene.
 * @param[in] _scale    the field's value scale.
 * @param[in] _style    the panel's style.
 * @param[in] _overlay  what is drawn over the grid.
 * @return the cell under the mouse, if any, and whether it was clicked.
 */
inline
DFieldHit
draw_field(
    const DScene&        _scene,
    const DFieldScale&   _scale,
    const DFieldStyle&   _style = DFieldStyle(),
    const DFieldOverlay& _overlay = DFieldOverlay()
)
{
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size   = internal::canvas(32.0f);

    ImGui::InvisibleButton("##djinterp_field",
                           size);

    const bool         hovered = ImGui::IsItemHovered();
    const bool         clicked = ImGui::IsItemClicked();
    const DFieldLayout layout  =
        layout_field(_scene,
                     DVec<2, DScalar>(static_cast<DScalar>(size.x),
                                      static_cast<DScalar>(size.y)),
                     _scale,
                     _style,
                     imgui_text_metrics(),
                     _overlay);
    ImDrawList*        dl      = ImGui::GetWindowDrawList();

    dl->PushClipRect(origin,
                     ImVec2(origin.x + size.x,
                            origin.y + size.y),
                     true);
    render_draw_list(layout.list,
                     dl,
                     origin);

    DFieldHit hit;

    // hit-test only a field the mouse is actually over
    if ( (hovered) &&
         (_scene.field.has_value()) )
    {
        const DScalarField& field = _scene.field.value();

        hit.hovered = internal::field_pick(field,
                                           layout,
                                           origin);

        if (hit.hovered.has_value())
        {
            internal::field_outline(dl,
                                    origin,
                                    layout,
                                    field,
                                    hit.hovered.value(),
                                    _style);
            hit.clicked = clicked;

            if (_style.tooltip)
            {
                internal::field_tooltip(_scene,
                                        field,
                                        hit.hovered.value());
            }
        }
    }

    dl->PopClipRect();

    return hit;
}

/**
 * @brief draw_field in a window of its own, with the field's own value
 *        range and the default style.
 *
 * @param[in] _label  the window's title.
 * @param[in] _scene  the scene.
 */
inline
void
show_field(
    const char*   _label,
    const DScene& _scene
)
{
    ImGui::Begin(_label);

    if (_scene.field.has_value())
    {
        (void)draw_field(_scene,
                         scale_of(_scene.field.value()));
    }
    else
    {
        ImGui::TextUnformatted("(this scene has no scalar field)");
    }

    ImGui::End();

    return;
}

NS_END  // ui
NS_END  // djinterp

#endif  // djinterp::ui's floor


#endif  // DJINTERP_UI_FRONTENDS_IMGUI_HPP

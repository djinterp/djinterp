# =============================================================================
# djinterp - build/cmake/djinterp/render.cmake
#
#   djinterp_c_render: the render module's C side (modules/render/c): paths,
# letters and pictures to pixels and PNG files; scenes, which are drawn so, as
# SVG or in a terminal's cells; scales, axes and looks for what a picture is
# made from; charts, and diagrams of what is tied to what; and solids on a
# stage, with a painter in C. Needs libm, and the core for numbers as text,
# UTF-8, colours, sinks and the layouts of a graph.
#   djinterp_cpp_render: the stage's other painter, the module's 3D renderer,
# whose headers are C++17 and in no library (modules/render/cpp); a program of
# C or C++ asks for it by d_stage3d_painter_fine (stage3d_fine.h). Without it
# nothing of the C side needs C++.
# =============================================================================

file(GLOB _djinterp_render CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/render/c/*.c")

djinterp_add_library(djinterp_c_render
    SOURCES
        ${_djinterp_render}
    LINKS
        djinterp_c_core)

file(GLOB _djinterp_render_cpp CONFIGURE_DEPENDS
    "${DJINTERP_SRC_ROOT}/djinterp/modules/render/cpp/*.cpp")

djinterp_add_library(djinterp_cpp_render
    SOURCES
        ${_djinterp_render_cpp}
    LINKS
        djinterp_c_render)
target_compile_features(djinterp_cpp_render PRIVATE cxx_std_17)

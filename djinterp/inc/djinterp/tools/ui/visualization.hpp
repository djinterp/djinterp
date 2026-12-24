/*******************************************************************************
* djinterp [tools]                                             visualization.hpp
*
*   The top-level, UI-framework-agnostic handle (roadmap phase 1d): binds a
* `config`, a `DStateSource`, and a `lens` into one renderable object.  Every
* frontend — the interactive ImGui binding, the file exporter, the DSL — reads
* its configuration, swaps its lens, and asks it to build the scene for a
* frame.  It owns its lens but only references its state source.
*
* HOW TO USE
* ----------
*   Make one from a config, a DStateSource it only refers to, which must outlive
* it, and a lens it owns: `visualization v(cfg, source,
* std::make_unique<DHeatmapLens>());`. A frontend edits configuration(), swaps
* the lens with set_lens when the user changes mode, and calls
* build_scene(frame) for each frame it draws; with no lens, build_scene answers
* unsupported_mode.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* the config it holds.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of
* djinterp::ui's is, though the module's own floor is C++11: the FLOOR note
* below says why.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/ui/visualization.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.18
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TOOLS_UI_VISUALIZATION_HPP
#define DJINTERP_TOOLS_UI_VISUALIZATION_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::unique_ptr
// djinterp
#include "../../cpp/functional/result.hpp"  // DResult<T,E>, err
#include "./state.hpp"                      // DStateSource
#include "./config.hpp"                     // DConfig
#include "./scene.hpp"                      // DScene
#include "./lens.hpp"                       // DLens, DLensError


NS_DJINTERP
NS_UI

// DVisualization
//   class: the top-level handle that binds a configuration, a state source,
// and a lens into one renderable object.  Frontends operate on this alone:
// they read and edit its configuration, swap its lens when the user changes
// mode, and ask it to build the scene for a given frame.
class DVisualization
{
public:
    /**
     * @brief Binds a configuration, a state source and a lens.
     *
     * @param[in] _config  the configuration, taken.
     * @param[in] _state   the state source; it must outlive the visualization.
     * @param[in] _lens    the lens, taken; empty for none.
     */
    DVisualization(
        DConfig                _config,
        const DStateSource&    _state,
        std::unique_ptr<DLens> _lens
    )
        : m_config(static_cast<DConfig&&>(_config)),
          m_state(&_state),
          m_lens(static_cast<std::unique_ptr<DLens>&&>(_lens))
    {}

    /**
     * @brief The configuration, to edit.
     *
     * @return the configuration.
     */
    D_NODISCARD
    DConfig& configuration()
    {
        return m_config;
    }

    /**
     * @brief The configuration, to read.
     *
     * @return the configuration.
     */
    D_NODISCARD
    const DConfig& configuration() const
    {
        return m_config;
    }

    /**
     * @brief The state source.
     *
     * @return the source.
     */
    D_NODISCARD
    const DStateSource& state() const
    {
        return *m_state;
    }

    /**
     * @brief Replaces the lens, when the user changes mode.
     *
     * @param[in] _lens  the lens, taken.
     */
    void set_lens(
        std::unique_ptr<DLens> _lens
    )
    {
        m_lens = static_cast<std::unique_ptr<DLens>&&>(_lens);

        return;
    }

    /**
     * @brief Builds the scene for a frame with the lens.
     *
     * @param[in] _frame  the frame, from 0.
     * @return the scene, or why it could not be built;
     *         `DLensError::unsupported_mode` when there is no lens.
     */
    D_NODISCARD
    DResult<DScene, DLensError> build_scene(
        std::size_t _frame
    ) const
    {
        // a visualization with no lens cannot build a scene
        if (!m_lens)
        {
            return err<DScene, DLensError>(DLensError::unsupported_mode);
        }

        return m_lens->build(*m_state,
                             m_config,
                             _frame);
    }

private:
    DConfig                m_config;
    const DStateSource*    m_state;
    std::unique_ptr<DLens> m_lens;
};

NS_END  // ui
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TOOLS_UI_VISUALIZATION_HPP

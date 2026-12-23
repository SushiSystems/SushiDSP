/**************************************************************************/
/* top_bar.hpp                                                            */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file top_bar.hpp
 * @brief Declares the bar over the rig: its presets, the tracks and the settings.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <optional>
#include <string>

#include "preset_library.hpp"
#include "rig_presets.hpp"
#include "ui/canvas.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"

namespace ui
{
    /// @brief Names the rig's preset, steps through the presets, saves and opens them, and holds
    /// the switches for the tracks and the settings.
    class TopBar
    {
        public:
            /// @brief Holds what the bar shows and changes outside itself.
            struct Surroundings
            {
                    RigPresets* rig = nullptr; ///< Holds the rig's preset, or nullptr without one.
                    PresetLibrary& library;    ///< Holds the presets.
                    Notice& notice;            ///< Takes what came of an action.
                    std::string device;        ///< Holds the line that describes the device.
                    Page& page;                ///< Holds the page on show.
                    bool& settings_open;       ///< Holds whether the settings are open.
            };

            /// @brief Holds the bar's height, in design units.
            static constexpr float K_HEIGHT = 52.0f;

            /// @brief Draws the bar across the canvas's top.
            void draw(const Canvas& canvas, float width, const Surroundings& around);

        private:
            /// @brief Draws the preset's name with its steps, its list and its save button.
            void draw_preset(const Canvas& canvas, const Surroundings& around);

            /// @brief Draws the list of presets while it is open.
            void draw_list(const Surroundings& around, const std::string& current);

            /// @brief Draws the field that names a preset to save while it is open.
            void draw_save(const Surroundings& around);

            /// @brief Draws the browser that opens a preset from any folder.
            void draw_browser(const Surroundings& around);

            /// @brief Loads a preset into the selected track.
            void load(const std::string& path, const Surroundings& around);

            std::array<char, 96> name_{};
            std::string directory_;
            bool browser_open_ = false;
    };
} // namespace ui

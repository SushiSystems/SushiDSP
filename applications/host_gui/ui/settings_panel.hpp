/**************************************************************************/
/* settings_panel.hpp                                                     */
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
 * @file settings_panel.hpp
 * @brief Declares the settings of the window: shown, worn and remembered.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "audio_devices.hpp"
#include "host_settings.hpp"
#include "remembered_settings.hpp"
#include "text_files.hpp"
#include "ui/settings_window.hpp"

namespace ui
{
    /// @brief Shows the settings, wears the look of the last run and remembers what is chosen for
    /// the next one. It opens no device; it says which one is asked for.
    class SettingsPanel
    {
        public:
            /// @brief Reads the settings of the last run and wears their look.
            /// @param drivers The ASIO drivers the window offers.
            /// @param path The settings file.
            /// @param files Holds the file; it outlives the object.
            SettingsPanel(std::vector<std::string> drivers, std::string path,
                          SushiDSP::host::TextFiles& files);

            /// @brief Reads the settings as they were last read or kept.
            const HostSettings& settings() const noexcept;

            /// @brief Returns the switch that opens the window and closes it.
            bool& open() noexcept;

            /// @brief Returns the device of the last run, the first time it is called.
            std::optional<DeviceChoice> take_first_device();

            /// @brief Draws the window while it is open.
            /// @return The device to open, on the frame it is asked for.
            std::optional<DeviceChoice> draw();

            /// @brief Remembers a device that opened and closes the window.
            void accept(const DeviceChoice& device);

            /// @brief Shows why a device did not open.
            void refuse(std::string problem);

            /// @brief Keeps the look, the delay and the device; the file is written when one of
            /// them changed. Call once per GUI frame.
            /// @param count_in_bars The bars clicked before a take, or nothing while no session
            /// knows them.
            void keep(std::optional<std::uint32_t> count_in_bars);

        private:
            RememberedSettings memory_;
            SettingsWindow window_;
            bool open_ = true;
            bool starting_ = true;
            std::string problem_;
            std::optional<DeviceChoice> opened_;
    };
} // namespace ui

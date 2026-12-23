/**************************************************************************/
/* settings_window.hpp                                                    */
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
 * @file settings_window.hpp
 * @brief Declares the window that chooses the audio device and the look.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>
#include <vector>

#include "audio_devices.hpp"
#include "host_settings.hpp"

namespace ui
{
    /// @brief Holds the choices of the settings window between frames.
    class SettingsWindow
    {
        public:
            /// @brief Binds the window to the drivers it offers.
            /// @param remembered What stands chosen when it first opens.
            SettingsWindow(std::vector<std::string> drivers, const HostSettings& remembered);

            /// @brief Draws the window while it is open.
            /// @param open In/out: whether it is open.
            /// @param problem Why the last device did not open, or "".
            /// @return True on the frame the chosen device is to be opened.
            bool draw(bool& open, const std::string& problem);

            /// @brief Reads the device chosen.
            const DeviceChoice& choice() const noexcept;

            /// @brief Reads the delay the device does not report, in milliseconds.
            double extra_latency_ms() const noexcept;

        private:
            /// @brief Draws the two looks.
            void draw_look() const;

            /// @brief Draws the devices and the channels of an ASIO one.
            void draw_device();

            /// @brief Draws the delay the device does not report.
            void draw_latency();

            std::vector<std::string> drivers_;
            DeviceChoice choice_;
            float extra_latency_ms_ = 0.0f;
    };
} // namespace ui

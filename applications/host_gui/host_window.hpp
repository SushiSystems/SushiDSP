/**************************************************************************/
/* host_window.hpp                                                        */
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
 * @file host_window.hpp
 * @brief Declares the desktop window the GUI is drawn in.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "file_drop_queue.hpp"
#include "ui/geometry.hpp"

/// @brief Owns the window, its OpenGL context and ImGui, and keeps the theme and the fonts at the
/// size the window asks for.
class HostWindow
{
    public:
        /// @brief Opens the window.
        /// @param font_folder The folder the fonts are read from.
        /// @throws std::runtime_error when the window or its context cannot be made.
        HostWindow(const std::string& title, std::string font_folder);

        /// @brief Closes the window and lets ImGui and GLFW go.
        ~HostWindow();

        HostWindow(const HostWindow&) = delete;
        HostWindow& operator=(const HostWindow&) = delete;
        HostWindow(HostWindow&&) = delete;
        HostWindow& operator=(HostWindow&&) = delete;

        /// @brief Waits for the next frame and begins it.
        void begin_frame();

        /// @brief Reports whether the window was asked to close since the last call. It stays open
        /// until the object goes.
        bool take_close_request();

        /// @brief Draws what the frame gathered and shows it.
        void end_frame();

        /// @brief Reads the drawing area's size, in pixels.
        ui::Vec2 size() const noexcept;

        /// @brief Reads how many pixels one design unit takes at this size.
        float scale() const noexcept;

        /// @brief Moves the files dropped since the last call out.
        void take_drops(std::vector<SushiDSP::host::FileDrop>& drops_out);

    private:
        /// @brief Holds what belongs to GLFW, kept out of this header.
        struct Native;

        /// @brief Follows the window's size: the theme at once, the fonts when it rests.
        void follow_size();

        std::string font_folder_;
        std::unique_ptr<Native> native_;
        SushiDSP::host::FileDropQueue drops_;
        ui::Vec2 size_{0.0f, 0.0f};
        float scale_ = 1.0f;
        float applied_scale_ = 0.0f;
        double resized_at_ = 0.0;
        int applied_theme_ = -1;
};

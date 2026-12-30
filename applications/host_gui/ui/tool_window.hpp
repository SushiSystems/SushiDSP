/**************************************************************************/
/* tool_window.hpp                                                        */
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
 * @file tool_window.hpp
 * @brief Declares a small window with a canvas that floats over a page.
 * @author Mustafa Garip
 */

#pragma once

#include <string>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Opens an ImGui window of a fixed size for as long as it lives. It is moved by its
    /// title and closed by its cross, and leaves the page behind it at work.
    class ToolWindow
    {
        public:
            /// @brief Opens the window.
            /// @param page The canvas of the page, whose scale the window takes over.
            /// @param title What the title says; "###" and an id after it keep the window the same
            /// when that changes.
            /// @param place Where it opens on the page, and its size without the title.
            /// @param is_open Set to false when the cross is clicked.
            ToolWindow(const Canvas& page, const std::string& title, const Rect& place,
                       bool& is_open);
            ~ToolWindow();
            ToolWindow(const ToolWindow&) = delete;
            ToolWindow& operator=(const ToolWindow&) = delete;
            ToolWindow(ToolWindow&&) = delete;
            ToolWindow& operator=(ToolWindow&&) = delete;

            /// @brief Reads the canvas, its origin at the window's top-left corner under the title.
            const Canvas& canvas() const noexcept;

        private:
            /// @brief Opens the window and returns its canvas.
            static Canvas open(const Canvas& page, const std::string& title, const Rect& place,
                               bool& is_open);

            Canvas canvas_;
    };
} // namespace ui

/**************************************************************************/
/* region.hpp                                                             */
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
 * @file region.hpp
 * @brief Declares a part of the window with its own canvas, clipping and scrolling.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <imgui.h>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Opens an ImGui child over a rectangle of a canvas for as long as it lives. What is
    /// drawn on canvas() is clipped to the rectangle and moves with the child's scrolling.
    class Region
    {
        public:
            /// @brief Opens the child.
            /// @param content The size of what is drawn, for a region that scrolls; an axis of 0
            /// does not.
            Region(const Canvas& parent, const char* id, const Rect& rect, Vec2 content = {});
            ~Region();
            Region(const Region&) = delete;
            Region& operator=(const Region&) = delete;
            Region(Region&&) = delete;
            Region& operator=(Region&&) = delete;

            /// @brief Reads the canvas, its origin at the content's top-left corner.
            const Canvas& canvas() const noexcept;

        private:
            /// @brief Opens the child and returns the canvas of its content.
            static Canvas open(const Canvas& parent, const char* id, const Rect& rect,
                               Vec2 content);

            Canvas canvas_;
    };
} // namespace ui

/**************************************************************************/
/* field_frame.hpp                                                        */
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
 * @file field_frame.hpp
 * @brief Declares the frame that fits one of ImGui's own fields into a canvas.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Places the next ImGui field over a rectangle of a canvas for as long as it lives:
    /// its width, its height and its text size follow the canvas.
    class FieldFrame
    {
        public:
            /// @brief Places the field.
            /// @param text_size The text's height, in design units.
            FieldFrame(const Canvas& canvas, const Rect& rect, float text_size = 15.5f);
            ~FieldFrame();

            FieldFrame(const FieldFrame&) = delete;
            FieldFrame& operator=(const FieldFrame&) = delete;
            FieldFrame(FieldFrame&&) = delete;
            FieldFrame& operator=(FieldFrame&&) = delete;
    };
} // namespace ui

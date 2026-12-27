/**************************************************************************/
/* cabinet_curves.hpp                                                     */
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
 * @file cabinet_curves.hpp
 * @brief Draws what a cabinet and each of its responses let through.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include "cabinet_sound.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Returns the color a response's curve and its row share.
    Color response_color(std::size_t response) noexcept;

    /// @brief Draws a cabinet's curve, bold, over the thin ones of its responses. The curves are
    /// computed when the recipe changes.
    class CabinetCurves
    {
        public:
            /// @brief Draws the curves in a rectangle.
            void draw(const Canvas& canvas, const Rect& rect, CabinetSound& sound,
                      const SushiDSP::CabinetDesign& design);

        private:
            /// @brief Computes the curves of a recipe.
            void compute(CabinetSound& sound, const SushiDSP::CabinetDesign& design);

            SushiDSP::CabinetDesign shown_;
            std::vector<float> whole_;
            std::vector<std::vector<float>> single_;
    };
} // namespace ui

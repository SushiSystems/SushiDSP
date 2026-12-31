/**************************************************************************/
/* cabinet_curves.cpp                                                     */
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
 * @file cabinet_curves.cpp
 * @brief Implements the curves of a cabinet.
 * @author Mustafa Garip
 */

#include "ui/cabinet_curves.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "response_curve.hpp"
#include "track_palette.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        constexpr std::size_t K_POINTS = 220;
        constexpr float K_TOP_DB = 18.0f;
        constexpr float K_BOTTOM_DB = -42.0f;

        /// @brief Returns the height of a level inside a rectangle.
        float y_of(const Rect& rect, float decibels)
        {
            const float held = std::clamp(decibels, K_BOTTOM_DB, K_TOP_DB);
            return rect.y + rect.h * (K_TOP_DB - held) / (K_TOP_DB - K_BOTTOM_DB);
        }

        /// @brief Returns the place of a frequency inside a rectangle.
        float x_of(const Rect& rect, double hz)
        {
            const double octaves = std::log2(K_CURVE_HIGH_HZ / K_CURVE_LOW_HZ);
            return rect.x + rect.w * static_cast<float>(std::log2(hz / K_CURVE_LOW_HZ) / octaves);
        }

        /// @brief Draws one curve.
        void draw_curve(const Canvas& canvas, const Rect& rect, const std::vector<float>& curve,
                        Color color, float thickness)
        {
            const float step = rect.w / static_cast<float>(curve.size() - 1);
            for (std::size_t point = 1; point < curve.size(); ++point)
            {
                const float x = rect.x + step * static_cast<float>(point);
                canvas.line({x - step, y_of(rect, curve[point - 1])}, {x, y_of(rect, curve[point])},
                            color, thickness);
            }
        }

        /// @brief Draws the lines of the frequencies and of the file's own level.
        void draw_scale(const Canvas& canvas, const Rect& rect)
        {
            struct Mark
            {
                    double hz;
                    const char* text;
            };
            constexpr std::array<Mark, 5> K_MARKS{
                {{50.0, "50"}, {200.0, "200"}, {1000.0, "1k"}, {4000.0, "4k"}, {12000.0, "12k"}}};
            const Palette& colors = palette();
            for (const Mark& mark : K_MARKS)
            {
                const float x = x_of(rect, mark.hz);
                canvas.line({x, rect.y}, {x, rect.y + rect.h}, colors.edge);
                canvas.text({x + 4.0f, rect.y + rect.h - 9.0f}, mark.text,
                            {FontFace::Condensed, 12.0f, colors.dim});
            }
            canvas.line({rect.x, y_of(rect, 0.0f)}, {rect.x + rect.w, y_of(rect, 0.0f)},
                        colors.edge);
        }
    } // namespace

    Color response_color(std::size_t response) noexcept
    {
        return track_palette_color(response);
    }

    void CabinetCurves::compute(CabinetSound& sound, const SushiDSP::CabinetDesign& design)
    {
        whole_ = response_curve(sound.render_design(design), K_POINTS);
        single_.clear();
        for (const SushiDSP::CabinetResponse& response : design.responses)
        {
            SushiDSP::CabinetDesign alone;
            alone.build = design.build;
            alone.responses.push_back(response);
            single_.push_back(response.muted
                                  ? std::vector<float>()
                                  : response_curve(sound.render_design(alone), K_POINTS));
        }
        shown_ = design;
    }

    void CabinetCurves::draw(const Canvas& canvas, const Rect& rect, CabinetSound& sound,
                             const SushiDSP::CabinetDesign& design)
    {
        if (whole_.empty() || !(shown_ == design))
        {
            compute(sound, design);
        }
        canvas.fill(rect, palette().well, 4.0f);
        draw_scale(canvas, rect);
        // One response alone is the whole, so its thin line would lie under the bold one.
        for (std::size_t response = 0; single_.size() > 1 && response < single_.size(); ++response)
        {
            if (!single_[response].empty())
            {
                draw_curve(canvas, rect, single_[response],
                           with_opacity(response_color(response), 0.75f), 1.2f);
            }
        }
        draw_curve(canvas, rect, whole_, palette().ink, 2.4f);
    }
} // namespace ui

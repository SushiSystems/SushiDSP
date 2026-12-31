/**************************************************************************/
/* cabinet_build.cpp                                                      */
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
 * @file cabinet_build.cpp
 * @brief Implements the layouts, the limits and the comparison of a cabinet's build.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>

#include <algorithm>
#include <tuple>
#include <utility>

#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr float K_METRES_PER_INCH = 0.0254f;

        constexpr std::array<CabinetLayoutFigures, K_CABINET_LAYOUT_COUNT> K_LAYOUTS{{
            {CabinetLayout::OneByTwelve, "1x12", "1x12", 1, 1, 12, 0.30f, 0.40f, 0.45f, 0.28f,
             "lakeshore50"},
            {CabinetLayout::TwoByTwelve, "2x12", "2x12", 2, 1, 12, 0.30f, 0.75f, 0.50f, 0.30f,
             "regent75"},
            {CabinetLayout::TwoByTwelveUpright, "2x12_upright", "2x12 upright", 1, 2, 12, 0.30f,
             0.50f, 0.75f, 0.30f, "regent75"},
            {CabinetLayout::FourByTwelve, "4x12", "4x12", 2, 2, 12, 0.30f, 0.75f, 0.75f, 0.36f,
             "regent75"},
            {CabinetLayout::OneByTen, "1x10", "1x10", 1, 1, 10, 0.27f, 0.38f, 0.38f, 0.25f,
             "lakeshore25"},
            {CabinetLayout::TwoByTen, "2x10", "2x10", 2, 1, 10, 0.27f, 0.64f, 0.40f, 0.27f,
             "lakeshore25"},
            {CabinetLayout::FourByTen, "4x10", "4x10", 2, 2, 10, 0.27f, 0.64f, 0.64f, 0.27f,
             "lakeshore25"},
        }};

        /// @brief Returns the shortest outside one speaker fits behind.
        float shortest(const CabinetLayoutFigures& figures)
        {
            return static_cast<float>(figures.inches) * K_METRES_PER_INCH +
                   2.0f * CabinetBuild::K_WALL_M;
        }

        /// @brief Returns the shortest outside a row of speakers fits behind.
        float shortest(std::size_t speakers, const CabinetLayoutFigures& figures)
        {
            return static_cast<float>(speakers - 1u) * figures.spacing_m + shortest(figures);
        }

        /// @brief Returns how far apart the speakers of a row may stand behind an outside.
        float widest(float length, std::size_t speakers, const CabinetLayoutFigures& figures)
        {
            return speakers > 1u ? (length - shortest(figures)) / static_cast<float>(speakers - 1u)
                                 : CabinetBuild::K_WIDEST_M;
        }

        /// @brief Lists every setting of a build.
        auto settings(const CabinetBuild& b)
        {
            return std::tie(b.layout, b.width_m, b.height_m, b.depth_m, b.spacing_m, b.back_opening,
                            b.lining, b.power_watts, b.speakers);
        }
    } // namespace

    const std::array<CabinetLayoutFigures, K_CABINET_LAYOUT_COUNT>& cabinet_layouts() noexcept
    {
        return K_LAYOUTS;
    }

    const CabinetLayoutFigures& layout_figures(CabinetLayout layout) noexcept
    {
        return K_LAYOUTS[std::min(static_cast<std::size_t>(layout), K_CABINET_LAYOUT_COUNT - 1u)];
    }

    bool operator==(const CabinetSpeaker& left, const CabinetSpeaker& right)
    {
        return std::tie(left.model, left.file, left.hash) ==
               std::tie(right.model, right.file, right.hash);
    }

    bool operator==(const CabinetBuild& left, const CabinetBuild& right)
    {
        return settings(left) == settings(right);
    }

    CabinetBuild build_of(CabinetLayout layout)
    {
        const CabinetLayoutFigures& figures = layout_figures(layout);
        CabinetBuild build;
        build.layout = layout;
        build.width_m = figures.width_m;
        build.height_m = figures.height_m;
        build.depth_m = figures.depth_m;
        build.spacing_m = figures.spacing_m;
        build.speakers.assign(figures.columns * figures.rows, {figures.speaker, "", ""});
        return build;
    }

    CabinetBuild with_layout(const CabinetBuild& build, CabinetLayout layout)
    {
        CabinetBuild changed = build_of(layout);
        changed.back_opening = build.back_opening;
        changed.lining = build.lining;
        changed.power_watts = build.power_watts;
        changed.speakers = build.speakers;
        return within_limits(std::move(changed));
    }

    CabinetBuild within_limits(CabinetBuild build)
    {
        const CabinetLayoutFigures& figures = layout_figures(build.layout);
        const auto fitted = [&figures](float length, std::size_t speakers)
        {
            return std::clamp(length,
                              std::max(shortest(speakers, figures), CabinetBuild::K_SMALLEST_M),
                              CabinetBuild::K_LARGEST_M);
        };
        build.width_m = fitted(build.width_m, figures.columns);
        build.height_m = fitted(build.height_m, figures.rows);
        build.depth_m =
            std::clamp(build.depth_m, CabinetBuild::K_SHALLOWEST_M, CabinetBuild::K_DEEPEST_M);
        const float room = std::min(widest(build.width_m, figures.columns, figures),
                                    widest(build.height_m, figures.rows, figures));
        build.spacing_m =
            figures.columns * figures.rows > 1u
                ? std::clamp(build.spacing_m, figures.spacing_m, std::max(room, figures.spacing_m))
                : figures.spacing_m;
        build.back_opening = std::clamp(build.back_opening, 0.0f, 1.0f);
        build.lining = std::clamp(build.lining, 0.0f, 1.0f);
        build.power_watts = std::clamp(build.power_watts, 0.0f, CabinetBuild::K_MOST_WATTS);
        const CabinetSpeaker filler =
            build.speakers.empty() ? CabinetSpeaker{figures.speaker, "", ""} : build.speakers[0];
        build.speakers.resize(figures.columns * figures.rows, filler);
        for (CabinetSpeaker& speaker : build.speakers)
        {
            const SpeakerModel* const model = find_speaker_model(speaker.model);
            if (model == nullptr || model->inches != figures.inches)
            {
                speaker.model = figures.speaker;
            }
        }
        return build;
    }

    SpeakerPlace speaker_place(const CabinetBuild& build, std::size_t speaker) noexcept
    {
        const CabinetLayoutFigures& figures = layout_figures(build.layout);
        const auto along = [&build](std::size_t place, std::size_t count)
        {
            return (static_cast<double>(place) - 0.5 * static_cast<double>(count - 1u)) *
                   static_cast<double>(build.spacing_m);
        };
        return {along(speaker % figures.columns, figures.columns),
                along(speaker / figures.columns, figures.rows)};
    }
} // namespace SushiDSP

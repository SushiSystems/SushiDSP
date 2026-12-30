/**************************************************************************/
/* clip_window.cpp                                                        */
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
 * @file clip_window.cpp
 * @brief Implements the window with the level and the fades of the selected clips.
 * @author Mustafa Garip
 */

#include "ui/clip_window.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/clip_painter.hpp"
#include "ui/number_entry.hpp"
#include "ui/theme.hpp"
#include "ui/tool_window.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the space left and right of what the window shows.
        constexpr float K_SIDE = 14.0f;

        /// @brief Holds the height of a row with its name and its slider.
        constexpr float K_ROW = 45.0f;

        /// @brief Describes a clip's level and the length of a fade.
        constexpr SushiDSP::ParameterDescriptor K_CLIP_LEVEL = {
            "clip_level", "Level", -36.0f, 12.0f, 0.0f, SushiDSP::ParamKind::Decibel, "dB"};
        constexpr SushiDSP::ParameterDescriptor K_FADE_IN = {
            "clip_fade_in", "Fade in", 0.0f, 5000.0f, 0.0f, SushiDSP::ParamKind::Linear, "ms"};
        constexpr SushiDSP::ParameterDescriptor K_FADE_OUT = {
            "clip_fade_out", "Fade out", 0.0f, 5000.0f, 0.0f, SushiDSP::ParamKind::Linear, "ms"};

        /// @brief Returns frames as milliseconds.
        float milliseconds(std::uint64_t frames, double sample_rate)
        {
            return static_cast<float>(1000.0 * static_cast<double>(frames) / sample_rate);
        }
    } // namespace

    void ClipWindow::draw_row(const Canvas& canvas, float top, Row row, float value)
    {
        const Palette& colors = palette();
        const SushiDSP::ParameterDescriptor& param = row == Row::Level    ? K_CLIP_LEVEL
                                                     : row == Row::FadeIn ? K_FADE_IN
                                                                          : K_FADE_OUT;
        const float width = K_SIZE.x - 2.0f * K_SIDE;
        float shown = held_.row == row ? held_.value : value;
        ImGui::PushID(param.id);
        canvas.text({K_SIDE, top + 6.0f}, param.label, {FontFace::Regular, 13.0f, colors.dim});
        const bool is_typed =
            value_reading(canvas, "number", {K_SIDE + width, top + 6.0f}, value_text(param, shown),
                          {FontFace::Regular, 13.0f, colors.ink, Align::Right}, param, shown);
        if (slider(canvas, "slider", {K_SIDE, top + 16.0f, width, 18.0f}, false, param, shown) ||
            is_typed)
        {
            held_ = {row, shown};
        }
        ImGui::PopID();
    }

    void ClipWindow::commit(ArrangementDesk& desk, const ClipSelection& selection,
                            double sample_rate)
    {
        const Held held = std::exchange(held_, {});
        if (held.row == Row::Level)
        {
            desk.commit(with_level(desk.arrangement(), selection, held.value));
            return;
        }
        const auto frames =
            static_cast<std::uint64_t>(static_cast<double>(held.value) * sample_rate / 1000.0);
        const ClipEdge edge = held.row == Row::FadeIn ? ClipEdge::Begin : ClipEdge::End;
        Arrangement next = desk.arrangement();
        for (const std::uint64_t id : selection)
        {
            next = with_fade(next, id, edge, frames);
        }
        desk.commit(std::move(next));
    }

    void ClipWindow::draw(const Canvas& page, Vec2 corner, ArrangementDesk& desk,
                          const LaneEditor& editor, double sample_rate, bool& is_open)
    {
        const Palette& colors = palette();
        const ToolWindow window(page, "Clip###clip_window",
                                {corner.x, corner.y, K_SIZE.x, K_SIZE.y}, is_open);
        const Canvas& canvas = window.canvas();
        canvas.fill({0.0f, 0.0f, K_SIZE.x, K_SIZE.y}, colors.panel);
        const Arrangement& now = desk.arrangement();
        const ClipSelection& selection = editor.selection();
        const std::optional<ClipAddress> address =
            selection.empty() ? std::nullopt : address_of(now, *selection.begin());
        if (!address.has_value())
        {
            canvas.text({K_SIDE, 24.0f}, "Click a clip for its level",
                        {FontFace::Regular, 13.0f, colors.dim});
            held_ = {};
            return;
        }
        const ClipPlacement& clip = now.lanes[address->lane].clips[address->index];
        canvas.text_within({K_SIDE, 20.0f}, K_SIZE.x - 2.0f * K_SIDE,
                           selection.size() == 1 ? clip_name(clip)
                                                 : std::to_string(selection.size()) + " clips",
                           {FontFace::Condensed, 17.0f, colors.ink});
        constexpr float K_FIRST = 40.0f;
        draw_row(canvas, K_FIRST, Row::Level, clip.level_db);
        draw_row(canvas, K_FIRST + K_ROW, Row::FadeIn,
                 milliseconds(clip.fade_in_frames, sample_rate));
        draw_row(canvas, K_FIRST + 2.0f * K_ROW, Row::FadeOut,
                 milliseconds(clip.fade_out_frames, sample_rate));
        // A drag is one step of undo, so the clips change when the pointer lets go.
        if (held_.row != Row::None && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            commit(desk, selection, sample_rate);
        }
    }
} // namespace ui

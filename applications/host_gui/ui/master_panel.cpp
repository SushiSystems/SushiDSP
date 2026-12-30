/**************************************************************************/
/* master_panel.cpp                                                       */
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
 * @file master_panel.cpp
 * @brief Implements the panel of the master strip.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/master_panel.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>

#include "ui/knob_math.hpp"
#include "ui/level_text.hpp"
#include "ui/number_entry.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the space left and right of what the panel shows.
        constexpr float K_SIDE = 12.0f;

        /// @brief Holds the height of a row of knobs with their names.
        constexpr float K_KNOB_ROW = 60.0f;

        /// @brief Counts the knobs of a row.
        constexpr std::size_t K_KNOBS_IN_ROW = 5;

        /// @brief Holds the height of the readings of the loudness.
        constexpr float K_LOUDNESS = 118.0f;

        /// @brief Describes the fader and the ceiling, in decibels.
        constexpr SushiDSP::ParameterDescriptor K_MASTER_LEVEL = {
            "master_level", "Level", -60.0f, 12.0f, 0.0f, SushiDSP::ParamKind::Decibel, "dB"};
        constexpr SushiDSP::ParameterDescriptor K_CEILING = {
            "ceiling", "Ceiling", -12.0f, 0.0f, -1.0f, SushiDSP::ParamKind::Decibel, "dBTP"};

        /// @brief Returns the height a unit takes.
        float height_of(const SushiDSP::NodeDescriptor& descriptor)
        {
            const std::size_t rows =
                (descriptor.parameter_count + K_KNOBS_IN_ROW - 1) / K_KNOBS_IN_ROW;
            return 30.0f + K_KNOB_ROW * static_cast<float>(rows);
        }

        /// @brief Draws a unit's name with its switch and its knobs.
        /// @return True when a setting changed.
        bool draw_unit(const Canvas& canvas, float top, const char* name,
                       const SushiDSP::NodeDescriptor& descriptor, MasterUnit& unit)
        {
            const Palette& colors = palette();
            const float width = MasterPanel::K_WIDTH - 2.0f * K_SIDE;
            ImGui::PushID(descriptor.id);
            bool changed = false;
            canvas.text({K_SIDE + 48.0f, top + 14.0f}, name,
                        {FontFace::Condensed, 17.0f, unit.is_on ? colors.ink : colors.dim});
            if (rocker(canvas, "switch", {K_SIDE, top + 3.0f, 38.0f, 22.0f}, unit.is_on,
                       unit.is_on ? "Take it out of the mix" : "Put it into the mix"))
            {
                unit.is_on = !unit.is_on;
                changed = true;
            }
            const Canvas face = unit.is_on ? canvas : canvas.faded(0.55f);
            const float step = width / static_cast<float>(K_KNOBS_IN_ROW);
            const std::size_t count =
                std::min<std::size_t>(descriptor.parameter_count, unit.values.size());
            for (std::size_t index = 0; index < count; ++index)
            {
                const SushiDSP::ParameterDescriptor& param = descriptor.parameters[index];
                const Vec2 centre{
                    K_SIDE + step * (static_cast<float>(index % K_KNOBS_IN_ROW) + 0.5f),
                    top + 48.0f + K_KNOB_ROW * static_cast<float>(index / K_KNOBS_IN_ROW)};
                changed = knob(face, param.id, centre, 14.5f, panel_knob_skin(), param,
                               unit.values[index]) ||
                          changed;
                face.text({centre.x, centre.y + 25.0f}, param.label,
                          {FontFace::Condensed, 11.5f, colors.dim, Align::Centre});
            }
            ImGui::PopID();
            return changed;
        }

        /// @brief Writes a loudness, or two dashes for silence.
        std::string reading(float value)
        {
            if (value <= -70.0f)
            {
                return "--";
            }
            char text[16];
            std::snprintf(text, sizeof(text), "%.1f", static_cast<double>(value));
            return text;
        }
    } // namespace

    bool MasterPanel::draw_level(const Canvas& canvas, const Rect& rect, MasterSettings& settings,
                                 const SushiDSP::LoudnessReading& loudness, float reduction_db)
    {
        const Palette& colors = palette();
        const float bottom = rect.y + rect.h;
        const Rect way{rect.x + 14.0f, rect.y + 18.0f, 34.0f, rect.h - 40.0f};
        canvas.text({way.centre().x, rect.y + 6.0f}, "Level",
                    {FontFace::Condensed, 14.0f, colors.dim, Align::Centre});
        bool changed = fader(canvas, "level", way, colors.accent, colors.edge, K_MASTER_LEVEL,
                             settings.level_db);
        changed = value_reading(canvas, "level_number", {way.centre().x, bottom - 8.0f},
                                value_text(K_MASTER_LEVEL, settings.level_db),
                                {FontFace::SemiBold, 13.0f, colors.ink, Align::Centre},
                                K_MASTER_LEVEL, settings.level_db) ||
                  changed;

        const Rect momentary{rect.x + 76.0f, way.y, 12.0f, way.h};
        level_meter(canvas, momentary, std::pow(10.0f, loudness.momentary / 20.0f));
        canvas.text({momentary.centre().x, bottom - 8.0f}, reading(loudness.momentary),
                    {FontFace::Regular, 12.0f, colors.dim, Align::Centre});
        canvas.text({momentary.centre().x, rect.y + 6.0f}, "LUFS",
                    {FontFace::Condensed, 14.0f, colors.dim, Align::Centre});

        const float middle = rect.x + rect.w - 48.0f;
        const float strength = settings.ceiling_on ? 1.0f : 0.55f;
        canvas.text({middle, rect.y + 6.0f}, "Ceiling",
                    {FontFace::Condensed, 14.0f, colors.dim, Align::Centre});
        if (rocker(canvas, "ceiling_switch", {middle - 19.0f, rect.y + 18.0f, 38.0f, 22.0f},
                   settings.ceiling_on,
                   settings.ceiling_on ? "Let peaks through" : "Hold peaks under the ceiling"))
        {
            settings.ceiling_on = !settings.ceiling_on;
            changed = true;
        }
        changed = knob(canvas.faded(strength), "ceiling", {middle, rect.y + 70.0f}, 18.0f,
                       panel_knob_skin(), K_CEILING, settings.ceiling_db) ||
                  changed;
        changed = value_reading(
                      canvas, "ceiling_number", {middle, rect.y + 102.0f},
                      value_text(K_CEILING, settings.ceiling_db),
                      {FontFace::Regular, 13.0f, with_opacity(colors.ink, strength), Align::Centre},
                      K_CEILING, settings.ceiling_db) ||
                  changed;
        const float held = reduction_.update(reduction_db);
        char text[24];
        std::snprintf(text, sizeof(text), held > 0.05f ? "-%.1f dB" : "0 dB",
                      static_cast<double>(held));
        canvas.text({middle, rect.y + 124.0f}, "Held back",
                    {FontFace::Condensed, 13.0f, colors.dim, Align::Centre});
        canvas.text({middle, rect.y + 141.0f}, text,
                    {FontFace::Condensed, 17.0f, held > 0.05f ? colors.notice : colors.dim,
                     Align::Centre});
        return changed;
    }

    void MasterPanel::draw_loudness(const Canvas& canvas, const Rect& rect, MasterDesk& desk,
                                    const SushiDSP::LoudnessReading& loudness)
    {
        const Palette& colors = palette();
        canvas.fill(rect, colors.well, 5.0f);
        const auto line = [&](float y, const char* name, const std::string& value, const char* unit,
                              Color color)
        {
            canvas.text({rect.x + 10.0f, y}, name, {FontFace::Regular, 13.0f, colors.dim});
            canvas.text({rect.x + rect.w - 48.0f, y}, value,
                        {FontFace::Condensed, 18.0f, color, Align::Right});
            canvas.text({rect.x + rect.w - 43.0f, y}, unit,
                        {FontFace::Condensed, 13.0f, colors.dim});
        };
        line(rect.y + 15.0f, "Last 3 seconds", reading(loudness.short_term), "LUFS", colors.ink);
        line(rect.y + 39.0f, "Whole song", reading(loudness.integrated), "LUFS",
             colors.first_cable);
        line(rect.y + 63.0f, "Highest peak", reading(loudness.true_peak), "dBTP",
             loudness.true_peak > 0.0f ? colors.refusal : colors.ink);
        if (text_button(canvas, "restart_loudness",
                        {rect.x + 8.0f, rect.y + 82.0f, rect.w - 16.0f, 26.0f}, "Measure anew",
                        std::nullopt, "Start the whole song and the highest peak over"))
        {
            desk.restart_loudness();
        }
    }

    void MasterPanel::draw(const Canvas& canvas, Vec2 size, MasterDesk& desk)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, size.x, size.y}, colors.panel);
        canvas.text({K_SIDE, 18.0f}, "Master", {FontFace::Condensed, 21.0f, colors.accent});
        ImGui::PushID("master");
        MasterSettings settings = desk.settings();
        const float equalizer = 36.0f;
        const SushiDSP::NodeDescriptor& program = SushiDSP::program_eq_descriptor();
        const SushiDSP::NodeDescriptor& fet = SushiDSP::fet_limiter_descriptor();
        bool changed = draw_unit(canvas, equalizer, "Program EQ", program, settings.equalizer);
        const float limiter = equalizer + height_of(program) + 6.0f;
        canvas.fill({K_SIDE, limiter - 4.0f, K_WIDTH - 2.0f * K_SIDE, 1.0f}, colors.edge);
        changed = draw_unit(canvas, limiter, "FET Limiter", fet, settings.limiter) || changed;
        const float level = limiter + height_of(fet) + 6.0f;
        canvas.fill({K_SIDE, level - 4.0f, K_WIDTH - 2.0f * K_SIDE, 1.0f}, colors.edge);

        const SushiDSP::LoudnessReading loudness = desk.loudness();
        const Rect readings{K_SIDE, size.y - K_LOUDNESS - 10.0f, K_WIDTH - 2.0f * K_SIDE,
                            K_LOUDNESS};
        changed = draw_level(canvas,
                             {K_SIDE, level + 6.0f, K_WIDTH - 2.0f * K_SIDE,
                              std::max(readings.y - level - 18.0f, 150.0f)},
                             settings, loudness, desk.take_ceiling_reduction_db()) ||
                  changed;
        draw_loudness(canvas, readings, desk, loudness);
        if (changed)
        {
            desk.set_settings(settings);
        }
        ImGui::PopID();
    }
} // namespace ui

/**************************************************************************/
/* musical_grid.cpp                                                       */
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
 * @file musical_grid.cpp
 * @brief Implements the grid the tracks page draws and rounds to.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/musical_grid.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace ui
{
    namespace
    {
        /// @brief Holds the widest step, in bars.
        constexpr std::uint32_t K_WIDEST_STEP = 64;

        /// @brief Holds the note value the finest straight step stands for.
        constexpr std::uint32_t K_FINEST_NOTE = 16;

        /// @brief Returns the first frame of a beat counted from the start of the timeline.
        std::uint64_t frame_of_beat(std::uint64_t beat, const SushiDSP::MusicalClock& clock)
        {
            const std::uint64_t in_bar = std::max(clock.beats_per_bar(), 1u);
            return clock.frame_of(beat / in_bar + 1u,
                                  static_cast<std::uint32_t>(beat % in_bar) + 1u);
        }

        /// @brief Returns the frame of a line counted from the start of the timeline.
        std::uint64_t frame_of_line(std::uint64_t line, const GridStep& step,
                                    const SushiDSP::MusicalClock& clock)
        {
            if (step.bars > 0)
            {
                return clock.frame_of(line * step.bars + 1u, 1u);
            }
            const std::uint64_t beat = line / step.parts;
            const std::uint64_t part = line % step.parts;
            const std::uint64_t begin = frame_of_beat(beat, clock);
            const std::uint64_t length = part == 0 ? 0 : frame_of_beat(beat + 1u, clock) - begin;
            return begin + (length * part + step.parts / 2u) / step.parts;
        }

        /// @brief Returns a line at most one step before a frame.
        std::uint64_t line_before(std::uint64_t frame, const GridStep& step,
                                  const SushiDSP::MusicalClock& clock)
        {
            const SushiDSP::BarBeat place = clock.position_of(frame);
            if (step.bars > 0)
            {
                return (place.bar - 1u) / step.bars;
            }
            const std::uint64_t beat =
                (place.bar - 1u) * std::max(clock.beats_per_bar(), 1u) + (place.beat - 1u);
            return beat * step.parts +
                   static_cast<std::uint64_t>(place.fraction * static_cast<double>(step.parts));
        }

        /// @brief Returns the part of a beat a feel divides it into at a straight division.
        std::uint32_t parts_of(std::uint32_t straight, GridFeel feel)
        {
            return feel == GridFeel::Triplet && straight > 1 ? straight * 3u / 2u : straight;
        }
    } // namespace

    GridStep grid_step(const TimelineScale& scale, const SushiDSP::MusicalClock& clock,
                       GridFeel feel)
    {
        const double beat =
            static_cast<double>(frame_of_beat(1u, clock)) * scale.pixels_per_frame();
        for (std::uint32_t straight = std::max(K_FINEST_NOTE / std::max(clock.beat_unit(), 1u), 1u);
             straight > 0; straight /= 2u)
        {
            const std::uint32_t parts = parts_of(straight, feel);
            if (beat / parts >= static_cast<double>(K_LEAST_GRID_SPACING))
            {
                return {0, parts};
            }
        }
        std::uint32_t bars = 1;
        while (bars < K_WIDEST_STEP && beat * clock.beats_per_bar() * bars <
                                           static_cast<double>(K_LEAST_GRID_SPACING))
        {
            bars *= 2u;
        }
        return {bars, 1};
    }

    std::uint64_t snapped(std::uint64_t frame, const GridStep& step,
                          const SushiDSP::MusicalClock& clock)
    {
        const auto away = [frame](std::uint64_t line)
        {
            return line > frame ? line - frame : frame - line;
        };
        // position_of() rounds, so a frame on a line may read as the end of the step before it.
        const std::uint64_t first = line_before(frame, step, clock);
        std::uint64_t nearest = frame_of_line(first, step, clock);
        for (std::uint64_t line = first + 1u; line <= first + 2u; ++line)
        {
            const std::uint64_t at = frame_of_line(line, step, clock);
            nearest = away(at) < away(nearest) ? at : nearest;
        }
        return nearest;
    }

    std::vector<GridLine> grid_lines(const TimelineScale& scale,
                                     const SushiDSP::MusicalClock& clock, const GridStep& step,
                                     float width)
    {
        std::vector<GridLine> lines;
        const std::uint64_t in_bar = std::max(clock.beats_per_bar(), 1u);
        const auto most =
            static_cast<std::size_t>(std::max(width, 0.0f) / K_LEAST_GRID_SPACING) * 2u;
        for (std::uint64_t index = line_before(scale.scroll_frames(), step, clock);
             lines.size() <= most; ++index)
        {
            GridLine line;
            line.frame = frame_of_line(index, step, clock);
            line.x = scale.x_of(line.frame);
            if (line.x > width)
            {
                break;
            }
            if (step.bars > 0)
            {
                line.bar = index * step.bars + 1u;
            }
            else
            {
                const std::uint64_t beat = index / step.parts;
                line.bar = beat / in_bar + 1u;
                line.mark = index % step.parts != 0 ? GridMark::Part
                            : beat % in_bar != 0    ? GridMark::Beat
                                                    : GridMark::Bar;
            }
            if (line.x >= 0.0f)
            {
                lines.push_back(line);
            }
        }
        return lines;
    }
} // namespace ui

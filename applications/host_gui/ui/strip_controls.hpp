/**************************************************************************/
/* strip_controls.hpp                                                     */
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
 * @file strip_controls.hpp
 * @brief Declares the controls of a track's strip, wherever they are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "clip_lanes.hpp"
#include "freeze_desk.hpp"
#include "track_list.hpp"
#include "ui/canvas.hpp"
#include "ui/command.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Describes a track's fader, in decibels.
    extern const SushiDSP::ParameterDescriptor K_TRACK_LEVEL;

    /// @brief Describes a track's balance.
    extern const SushiDSP::ParameterDescriptor K_TRACK_PAN;

    /// @brief Draws record, mute and solo of a track side by side and carries out a click.
    /// @param rect Holds the three buttons.
    void draw_track_switches(const Canvas& canvas, const Rect& rect, TrackList& tracks,
                             ClipLanes& lanes, std::size_t track);

    /// @brief Has a take recorded onto a track, whose rig is then heard, or onto whichever track is
    /// selected when it already was that one.
    void toggle_record_track(TrackList& tracks, ClipLanes& lanes, std::size_t track);

    /// @brief Draws the ways to a track's rig side by side: the gear, the switch past it and the
    /// freezing of it.
    /// @param rect Holds the three buttons.
    /// @return The command one of them asked for this frame, for this track.
    std::optional<Command> draw_rig_row(const Canvas& canvas, const Rect& rect,
                                        const TrackList& tracks, const FreezeDesk& freezer,
                                        std::size_t track);

    /// @brief Draws the colours a track may have into the open popup.
    void draw_color_swatches(ClipLanes& lanes, std::size_t track);

    /// @brief Opens the colours a track may have under a rectangle, while "colors" is open.
    void draw_color_menu(const Canvas& canvas, const Rect& rect, ClipLanes& lanes,
                         std::size_t track);
} // namespace ui

/**************************************************************************/
/* microphone_list.hpp                                                    */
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
 * @file microphone_list.hpp
 * @brief Declares the list of the shipped microphones.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>

#include <SushiDSP/nodes/room/microphone_model.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Lists the shipped microphones with their pictures. Each is dragged into a room.
    /// @param marked The selected microphone's kind, or nullopt when none is selected.
    /// @return The kind that was clicked this frame.
    std::optional<SushiDSP::room::MicrophoneKind>
    draw_microphone_list(const Canvas& canvas, const Rect& rect,
                         std::optional<SushiDSP::room::MicrophoneKind> marked);
} // namespace ui

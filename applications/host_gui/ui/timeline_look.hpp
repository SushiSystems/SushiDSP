/**************************************************************************/
/* timeline_look.hpp                                                      */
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
 * @file timeline_look.hpp
 * @brief Declares how the tracks page looks at the timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <set>

#include "ui/musical_grid.hpp"
#include "ui/timeline_scale.hpp"

namespace ui
{
    /// @brief Holds the zoom, the scroll, the grid and which lanes show their takes.
    struct TimelineLook
    {
            TimelineScale scale;                ///< Holds the zoom and the scroll.
            GridFeel feel = GridFeel::Straight; ///< Holds how the grid divides a beat.
            bool is_snapping = true;            ///< Marks clips as laid against the grid.
            bool is_following = true;           ///< Marks the view as going with the tape.
            std::set<std::size_t> open_lanes;   ///< Holds the lanes that show their takes.
    };
} // namespace ui

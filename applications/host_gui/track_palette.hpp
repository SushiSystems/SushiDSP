/**************************************************************************/
/* track_palette.hpp                                                      */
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
 * @file track_palette.hpp
 * @brief Declares the colours a new track takes and a track's menu offers.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>

#include "clip_lanes.hpp"

/// @brief Returns the colour of a place in the palette, which repeats after its last entry.
ClipLanes::TrackColor track_palette_color(std::size_t index) noexcept;

/// @brief Counts the colours of the palette.
std::size_t track_palette_size() noexcept;

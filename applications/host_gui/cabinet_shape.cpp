/**************************************************************************/
/* cabinet_shape.cpp                                                      */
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
 * @file cabinet_shape.cpp
 * @brief Implements the way from a cabinet's recipe to its box in a room.
 * @author Mustafa Garip
 */

#include "cabinet_shape.hpp"

#include <cmath>
#include <cstddef>

namespace
{
    /// @brief Returns a length to the tenth of a millimetre, as the shipped boxes give theirs.
    double exact(float metres)
    {
        constexpr double K_STEPS_PER_METRE = 10000.0;
        return std::round(static_cast<double>(metres) * K_STEPS_PER_METRE) / K_STEPS_PER_METRE;
    }
} // namespace

SushiDSP::room::CabinetGeometry geometry_of(const SushiDSP::CabinetBuild& build)
{
    constexpr int K_TEN_INCHES = 10;
    const SushiDSP::CabinetLayoutFigures& figures = SushiDSP::layout_figures(build.layout);
    const bool is_ten = figures.inches == K_TEN_INCHES;
    SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET1X12;
    box.cone_radius_m = is_ten ? 0.1025 : 0.125;
    box.breakup_frequency_hz = is_ten ? 3000.0 : 2500.0;
    box.driver_columns = static_cast<std::uint32_t>(figures.columns);
    box.driver_rows = static_cast<std::uint32_t>(figures.rows);
    box.driver_spacing_m = box.driver_count() > 1u ? exact(build.spacing_m) : 0.0;
    box.baffle_width_m = exact(build.width_m);
    box.height_m = exact(build.height_m);
    box.depth_m = exact(build.depth_m);
    box.back_opening = static_cast<double>(build.back_opening);
    return box;
}

void fit_box(SushiDSP::Room::Arrangement& room, std::uint64_t cabinet,
             const SushiDSP::room::CabinetGeometry& box)
{
    if (const SushiDSP::Room::SourcePlacement* const held = room.find_source(cabinet))
    {
        // A box that stood on the floor, or a caster's height over it, stands on it again.
        constexpr double K_ON_THE_FLOOR_M = 0.2;
        SushiDSP::Room::Pose pose = held->pose;
        const double under = pose.position.z - 0.5 * held->cabinet.height_m;
        pose.position.z = 0.5 * box.height_m + (std::fabs(under) <= K_ON_THE_FLOOR_M ? 0.0 : under);
        room.move_source(cabinet, pose);
        room.set_source_cabinet(cabinet, box);
    }
}

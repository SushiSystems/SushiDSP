/**************************************************************************/
/* cabinet_design.cpp                                                     */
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
 * @file cabinet_design.cpp
 * @brief Implements the comparison and the limits of a cabinet's recipe.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include <algorithm>
#include <tuple>

namespace SushiDSP
{
    namespace
    {
        constexpr float K_LOWEST_DB = -60.0f;
        constexpr float K_HIGHEST_DB = 24.0f;
        constexpr float K_LOWEST_HZ = 20.0f;
        constexpr float K_HIGHEST_HZ = 20000.0f;

        /// @brief Holds a level inside its range.
        float level(float decibels)
        {
            return std::clamp(decibels, K_LOWEST_DB, K_HIGHEST_DB);
        }

        /// @brief Holds a corner inside its range; a corner of zero or less is none.
        float corner(float hz)
        {
            return hz > 0.0f ? std::clamp(hz, K_LOWEST_HZ, K_HIGHEST_HZ) : 0.0f;
        }

        /// @brief Lists every setting of a response.
        auto settings(const CabinetResponse& r)
        {
            return std::tie(r.name, r.file, r.hash, r.level_db, r.inverted, r.delay_ms, r.start_ms,
                            r.length_ms, r.fade_ms, r.low_cut_hz, r.high_cut_hz, r.muted, r.soloed);
        }

        /// @brief Lists every setting of a cabinet.
        auto settings(const CabinetDesign& d)
        {
            return std::tie(d.name, d.author, d.licence, d.notes, d.responses, d.low_cut_hz,
                            d.high_cut_hz, d.level_db);
        }
    } // namespace

    bool operator==(const CabinetResponse& left, const CabinetResponse& right)
    {
        return settings(left) == settings(right);
    }

    bool operator==(const CabinetDesign& left, const CabinetDesign& right)
    {
        return settings(left) == settings(right);
    }

    CabinetDesign within_limits(CabinetDesign design)
    {
        using Response = CabinetResponse;
        if (design.responses.size() > CabinetDesign::K_MOST_RESPONSES)
        {
            design.responses.resize(CabinetDesign::K_MOST_RESPONSES);
        }
        for (Response& response : design.responses)
        {
            response.level_db = level(response.level_db);
            response.delay_ms = std::clamp(response.delay_ms, 0.0f, Response::K_LONGEST_DELAY_MS);
            response.start_ms = std::clamp(response.start_ms, 0.0f, Response::K_LATEST_START_MS);
            response.length_ms =
                std::clamp(response.length_ms, Response::K_SHORTEST_MS, Response::K_LONGEST_MS);
            response.fade_ms = std::clamp(response.fade_ms, 0.0f, Response::K_LONGEST_FADE_MS);
            response.low_cut_hz = corner(response.low_cut_hz);
            response.high_cut_hz = corner(response.high_cut_hz);
        }
        design.low_cut_hz = corner(design.low_cut_hz);
        design.high_cut_hz = corner(design.high_cut_hz);
        design.level_db = level(design.level_db);
        return design;
    }

    CabinetDesign cabinet_of(const std::string& file)
    {
        CabinetDesign design;
        design.responses.emplace_back();
        design.responses.back().file = file;
        return design;
    }
} // namespace SushiDSP

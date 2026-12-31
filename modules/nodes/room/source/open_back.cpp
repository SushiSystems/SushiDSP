/**************************************************************************/
/* open_back.cpp                                                          */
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
 * @file open_back.cpp
 * @brief Implements the strength and the detour of an open back.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/room/open_back.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace SushiDSP::room
{
    namespace
    {
        /// @brief Holds pi.
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Holds the mass of air at a round opening, as a length over its radius.
        constexpr double K_OPENING_LENGTH = 1.7;

        /// @brief Names the frequency above which the magnets and baskets stand in the way.
        constexpr double K_BASKET_HZ = 1500.0;
    } // namespace

    OpenBack::OpenBack(const CabinetGeometry& geometry) noexcept
        : opening_(std::clamp(geometry.back_opening, 0.0, 1.0)),
          detour_m_(geometry.depth_m + 0.5 * std::min(geometry.baffle_width_m, geometry.height_m))
    {
        if (is_open())
        {
            const double back = geometry.baffle_width_m * geometry.height_m;
            const double area = opening_ * back;
            const double length = K_OPENING_LENGTH * std::sqrt(area / K_PI);
            resonance_hz_ = K_SPEED_OF_SOUND / (2.0 * K_PI) *
                            std::sqrt(area / (back * geometry.depth_m * length));
        }
    }

    bool OpenBack::is_open() const noexcept
    {
        return opening_ > 0.0;
    }

    double OpenBack::strength(double frequency_hz) const noexcept
    {
        if (!is_open())
        {
            return 0.0;
        }
        const double over = frequency_hz / resonance_hz_;
        const double basket = frequency_hz / K_BASKET_HZ;
        const double leaving = (1.0 + opening_ * over * over) / (1.0 + over * over);
        return std::sqrt(leaving / (1.0 + basket * basket * basket * basket));
    }

    BandResponse OpenBack::strengths() const noexcept
    {
        BandResponse response{};
        for (std::size_t band = 0; band < K_BAND_COUNT; ++band)
        {
            response.gain[band] = static_cast<float>(strength(K_BAND_CENTRES_HZ[band]));
        }
        return response;
    }

    double OpenBack::detour_m() const noexcept
    {
        return detour_m_;
    }
} // namespace SushiDSP::room

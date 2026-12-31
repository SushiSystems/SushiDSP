/**************************************************************************/
/* speaker_model.cpp                                                      */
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
 * @file speaker_model.cpp
 * @brief Holds the table of shipped loudspeakers and what follows from their data.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

#include <cmath>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the power of the frequency a voice coil's impedance rises with.
        constexpr double K_COIL_SLOPE = 0.69;

        /// @brief Holds the frequency data sheets give the inductance at.
        constexpr double K_INDUCTANCE_HZ = 1000.0;

        /// @brief Holds how many windows a basket has and the share of the cone's area they open.
        constexpr double K_WINDOWS = 8.0;
        constexpr double K_WINDOW_SHARE = 0.5;

        // Sources: docs/design/SUSHIDSP/COMPUTED_CABINETS.md, "The loudspeakers".
        constexpr std::array<SpeakerModel, K_SPEAKER_MODEL_COUNT> K_MODELS{{
            {"regent75", "Regent 75", "British, forward upper mids", 12, 101.0, 6.81, 0.41e-3,
             11.41, 15.3, 32.0e-3, 519.5e-4, 44.5e-3, 7.0e-3, 1.2e-3},
            {"moss50", "Moss 50", "British, softer and looser", 12, 96.0, 7.01, 0.49e-3, 18.19,
             13.5, 31.0e-3, 519.5e-4, 44.5e-3, 7.0e-3, 1.2e-3},
            {"lakeshore50", "Lakeshore 50", "American ceramic, clean", 12, 113.0, 6.05, 0.90e-3,
             7.52, 10.46, 29.9e-3, 490.9e-4, 38.0e-3, 5.5e-3, 1.0e-3},
            {"lakeshore40a", "Lakeshore 40 Alnico", "American alnico, round lows", 12, 90.5, 5.60,
             0.67e-3, 11.57, 5.88, 26.8e-3, 490.9e-4, 32.0e-3, 4.0e-3, 1.0e-3},
            {"lakeshore25", "Lakeshore 25", "American ten, quick", 10, 96.6, 6.70, 0.53e-3, 9.0,
             6.42, 17.6e-3, 330.1e-4, 25.0e-3, 2.5e-3, 0.8e-3},
            {"vanguard60", "Vanguard 60", "British, dense mids that cut", 12, 75.0, 7.30, 0.35e-3,
             10.9, 15.7, 29.0e-3, 519.5e-4, 44.0e-3, 7.0e-3, 1.2e-3},
            {"arena75", "Arena 75", "British, big lows, scooped", 12, 85.0, 6.77, 0.41e-3, 10.9,
             11.8, 32.0e-3, 519.5e-4, 44.0e-3, 7.0e-3, 1.2e-3},
            {"onyx90", "Onyx 90", "British, tight and even", 12, 85.0, 6.90, 0.41e-3, 10.9, 15.5,
             33.0e-3, 519.5e-4, 44.5e-3, 7.0e-3, 1.2e-3},
            {"voyager300", "Voyager 300", "American, full range and loud", 12, 55.0, 5.40, 1.27e-3,
             4.37, 16.5, 35.7e-3, 500.0e-4, 63.5e-3, 9.0e-3, 3.3e-3},
            {"foundry75", "Foundry 75", "American, heavy cone, deep", 12, 53.2, 5.21, 0.33e-3, 6.75,
             13.89, 50.0e-3, 520.0e-4, 60.0e-3, 12.0e-3, 3.6e-3},
        }};
    } // namespace

    double SpeakerModel::cone_radius_m() const noexcept
    {
        return std::sqrt(cone_area_m2 / Acoustics::K_PI);
    }

    double SpeakerModel::suspension_stiffness() const noexcept
    {
        const double speed = 2.0 * Acoustics::K_PI * resonance_hz;
        return speed * speed * moving_mass_kg;
    }

    double SpeakerModel::window_mass() const noexcept
    {
        const double open = K_WINDOW_SHARE * cone_area_m2;
        const double radius = std::sqrt(open / (K_WINDOWS * Acoustics::K_PI));
        // The box counts the air outside a window, so one end of it is left: 8 a / (3 pi).
        return Acoustics::K_AIR_DENSITY * 8.0 * radius / (3.0 * Acoustics::K_PI) / open;
    }

    std::complex<double> SpeakerModel::blocked_impedance(double hz) const noexcept
    {
        const double at_given = 2.0 * Acoustics::K_PI * K_INDUCTANCE_HZ * inductance_h /
                                std::sin(0.5 * Acoustics::K_PI * K_COIL_SLOPE);
        const double size = at_given * std::pow(hz / K_INDUCTANCE_HZ, K_COIL_SLOPE);
        return resistance_ohm + std::polar(size, 0.5 * Acoustics::K_PI * K_COIL_SLOPE);
    }

    const std::array<SpeakerModel, K_SPEAKER_MODEL_COUNT>& speaker_models() noexcept
    {
        return K_MODELS;
    }

    const SpeakerModel* find_speaker_model(const std::string& id) noexcept
    {
        for (const SpeakerModel& model : K_MODELS)
        {
            if (id == model.id)
            {
                return &model;
            }
        }
        return nullptr;
    }
} // namespace SushiDSP

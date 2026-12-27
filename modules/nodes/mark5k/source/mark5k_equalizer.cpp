/**************************************************************************/
/* mark5k_equalizer.cpp                                                   */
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
 * @file mark5k_equalizer.cpp
 * @brief Implements the Mark VK's equalizer from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark5k_equalizer.hpp"

#include <algorithm>

#include "mark5k_parameters.hpp"

namespace SushiDSP::Mark5kParts
{
    namespace
    {
        /// @brief The five traps and the 3.3 kOhm resistors both buses hang from.
        constexpr SliderBusEqualizer::Components K_PARTS{{{{470.0, 3.3e-6, 1.0},
                                                           {470.0, 0.47e-6, 0.39},
                                                           {1000.0, 0.22e-6, 0.22},
                                                           {1000.0, 0.15e-6, 0.068},
                                                           {1000.0, 0.033e-6, 0.033}}},
                                                         50000.0,
                                                         3300.0,
                                                         3300.0};

        /// @brief How far the output moves from its rest before the 24 V supply stops it.
        constexpr float K_RAIL_VOLTS = 10.5f;
    } // namespace

    Equalizer::Equalizer(AmplifierBench& bench)
        : bands_(bench.build<SliderBusEqualizer>("Equalizer", K_PARTS))
    {
    }

    void Equalizer::apply(const PanelValues& panel, std::size_t channel)
    {
        const bool engaged = panel.is_on(Control::of_channel(channel, ChannelControl::K_EQUALIZER));
        for (std::size_t band = 0; band < Control::K_BAND_COUNT; ++band)
        {
            bands_.set_band(band, engaged ? panel[Control::K_FIRST_BAND + band] : 0.0);
        }
    }

    float Equalizer::process_sample(float input)
    {
        return std::clamp(bands_.process_sample(input), -K_RAIL_VOLTS, K_RAIL_VOLTS);
    }
} // namespace SushiDSP::Mark5kParts

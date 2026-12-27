/**************************************************************************/
/* mark5k_equalizer.hpp                                                   */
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
 * @file mark5k_equalizer.hpp
 * @brief Declares the Mark VK's five-band equalizer with its supply rails.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/slider_bus_equalizer.hpp>

namespace SushiDSP::Mark5kParts
{
    /// @brief The resistance and capacitance the equalizer's input follower presents.
    inline constexpr double K_EQUALIZER_INPUT_OHMS = 320000.0;
    inline constexpr double K_EQUALIZER_INPUT_FARADS = 10.0e-12;

    /// @brief The panel equalizer: the slider traps around a transistor amplifier on 24 V.
    class Equalizer
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit Equalizer(AmplifierBench& bench);

            /// @brief Moves the sliders; switched out, every slider stands at its flat centre.
            /// @param channel The channel whose switch counts, zero-based.
            void apply(const PanelValues& panel, std::size_t channel);

            /// @brief Processes one sample, held between the amplifier's rails.
            float process_sample(float input);

            /// @brief Discharges the traps.
            void reset()
            {
                bands_.reset();
            }

        private:
            /// @brief The traps and the sliders.
            SliderBusEqualizer bands_;
    };
} // namespace SushiDSP::Mark5kParts

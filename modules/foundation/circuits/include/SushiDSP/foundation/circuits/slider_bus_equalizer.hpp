/**************************************************************************/
/* slider_bus_equalizer.hpp                                               */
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
 * @file slider_bus_equalizer.hpp
 * @brief Declares the inductor graphic equalizer whose sliders run between a cut and a boost bus.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <array>
#include <cstddef>

namespace SushiDSP
{
    /// @brief One band's series trap, from its slider's wiper to ground.
    struct SliderBusTrap
    {
            double resistance_ohms;    ///< The trap's resistor.
            double capacitance_farads; ///< The trap's capacitor.
            double inductance_henries; ///< The trap's inductor.
    };

    /// @brief Solves five series traps between the two inputs of one amplifier, so every slider
    /// loads the others and a slider off its end stop reaches its trap through its own track.
    class SliderBusEqualizer
    {
        public:
            /// @brief How many sliders the panel carries.
            static constexpr std::size_t K_BAND_COUNT = 5;

            /// @brief The parts the traps hang from.
            struct Components
            {
                    std::array<SliderBusTrap, K_BAND_COUNT> traps; ///< The traps, lowest first.
                    double slider_ohms;                            ///< Each slider's track.
                    double input_ohms;    ///< From the source to the cut bus.
                    double feedback_ohms; ///< From the output to the boost bus.
            };

            /// @brief Builds the traps. Control thread only.
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            SliderBusEqualizer(double sample_rate, const Components& components);

            /// @brief Moves one slider. Audio-thread safe.
            /// @param band Band index, lowest first; out of range is ignored.
            /// @param position In [-1, 1]; 0 is flat and 1 is the boost bus.
            void set_band(std::size_t band, double position);

            /// @brief Processes one sample. Audio-thread safe.
            float process_sample(float input);

            /// @brief Discharges every trap.
            void reset();

        private:
            /// @brief One trap discretised by the trapezoidal rule, with its slider's position.
            struct Band
            {
                    double boost_share = 0.5;     ///< The track's share toward the cut bus.
                    double siemens = 0.0;         ///< The trap's instantaneous conductance.
                    double inductor_ohms = 0.0;   ///< The inductor's companion resistance.
                    double capacitor_ohms = 0.0;  ///< The capacitor's companion resistance.
                    double current = 0.0;         ///< The last sample's current.
                    double inductor_volts = 0.0;  ///< The last sample's inductor voltage.
                    double capacitor_volts = 0.0; ///< The last sample's capacitor voltage.
                    double history_volts = 0.0;   ///< What the stored energy adds this sample.
            };

            /// @brief The parts the traps hang from.
            Components components_;

            /// @brief The discretised traps.
            std::array<Band, K_BAND_COUNT> bands_{};
    };
} // namespace SushiDSP

/**************************************************************************/
/* slider_bus_equalizer.cpp                                               */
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
 * @file slider_bus_equalizer.cpp
 * @brief Implements the two-bus solve of the inductor graphic equalizer.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/slider_bus_equalizer.hpp>

#include <algorithm>

namespace SushiDSP
{
    SliderBusEqualizer::SliderBusEqualizer(double sample_rate, const Components& components)
        : components_(components)
    {
        for (std::size_t band = 0; band < K_BAND_COUNT; ++band)
        {
            const SliderBusTrap& trap = components_.traps[band];
            bands_[band].inductor_ohms = 2.0 * trap.inductance_henries * sample_rate;
            bands_[band].capacitor_ohms = 1.0 / (2.0 * trap.capacitance_farads * sample_rate);
            set_band(band, 0.0);
        }
    }

    void SliderBusEqualizer::set_band(std::size_t band, double position)
    {
        if (band >= K_BAND_COUNT)
        {
            return;
        }
        Band& state = bands_[band];
        state.boost_share = 0.5 * (std::clamp(position, -1.0, 1.0) + 1.0);
        const double track_ohms =
            components_.slider_ohms * state.boost_share * (1.0 - state.boost_share);
        state.siemens = 1.0 / (components_.traps[band].resistance_ohms + track_ohms +
                               state.inductor_ohms + state.capacitor_ohms);
    }

    float SliderBusEqualizer::process_sample(float input)
    {
        double cut_siemens = 0.0;
        double cut_history_amps = 0.0;
        for (Band& band : bands_)
        {
            band.history_volts = band.capacitor_volts - band.inductor_volts +
                                 (band.capacitor_ohms - band.inductor_ohms) * band.current;
            const double cut = (1.0 - band.boost_share) * band.siemens;
            cut_siemens += cut;
            cut_history_amps += cut * band.history_volts;
        }

        // Both buses sit at one voltage, the amplifier's two inputs.
        const double bus_volts = (input + components_.input_ohms * cut_history_amps) /
                                 (1.0 + components_.input_ohms * cut_siemens);

        double boost_amps = 0.0;
        for (Band& band : bands_)
        {
            const double current = band.siemens * (bus_volts - band.history_volts);
            band.inductor_volts =
                band.inductor_ohms * (current - band.current) - band.inductor_volts;
            band.capacitor_volts += band.capacitor_ohms * (current + band.current);
            band.current = current;
            boost_amps += band.boost_share * current;
        }
        return static_cast<float>(bus_volts + components_.feedback_ohms * boost_amps);
    }

    void SliderBusEqualizer::reset()
    {
        for (Band& band : bands_)
        {
            band.current = 0.0;
            band.inductor_volts = 0.0;
            band.capacitor_volts = 0.0;
        }
    }
} // namespace SushiDSP

/**************************************************************************/
/* biased_triode_stage.cpp                                                */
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
 * @file biased_triode_stage.cpp
 * @brief Implements the derivation of a 12AX7 stage's shelf, impedances and transfer.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include <SushiDSP/foundation/circuits/stages/miller_input_capacitance.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr double K_TWO_PI = 6.283185307179586;

        /// @brief The leak TriodeStage is given; the driving network carries the real one.
        constexpr float K_OPEN_GRID_LEAK_OHMS = 1.0e9f;

        /// @brief Returns the cathode's impedance above every corner of its bypass.
        double bypassed_impedance_ohms(double cathode_ohms, const CathodeBypass& bypass)
        {
            if (bypass.capacitor_farads <= 0.0)
            {
                return cathode_ohms;
            }
            return cathode_ohms * bypass.series_ohms / (cathode_ohms + bypass.series_ohms);
        }

        /// @brief Returns the capacitance a grid presents in front of one gain.
        double grid_capacitance_farads(TriodeKind tube, double gain)
        {
            return 1.0 / (K_TWO_PI * miller_capacitance_of(tube).corner_hz(gain, 1.0));
        }

        /// @brief Returns a bypass of the drawing's after a change.
        CathodeBypass changed(const CathodeBypass& bypass, const BypassChange& change)
        {
            return {bypass.capacitor_farads * change.capacitor_ratio,
                    bypass.series_ohms * change.series_ratio};
        }

        /// @brief Builds the tube stage from a solved transfer.
        TriodeStage make_stage(const TriodeTransfer& transfer, double source_resistance_ohms)
        {
            return TriodeStage(static_cast<float>(source_resistance_ohms), K_OPEN_GRID_LEAK_OHMS,
                               transfer.conduction_bias_volts, transfer.gain,
                               K_TRIODE12_AX7_GRID_CONDUCTION, transfer.plate_swing);
        }
    } // namespace

    BiasedTriodeStage::BiasedTriodeStage(double sample_rate,
                                         const BiasedTriodeComponents& components)
        : sample_rate_(sample_rate), circuit_(components.circuit),
          point_(solve_triode_operating_point(components.circuit)),
          stage_gain_(gain_with(
              bypassed_impedance_ohms(components.circuit.cathode_resistor_ohms,
                                      changed(components.bypass, components.bypass_change)))),
          plate_load_ohms_(components.plate_load_ohms), built_bypass_(components.bypass),
          bypass_change_(components.bypass_change),
          stage_(make_stage(
              solve_triode_transfer(
                  components.circuit, point_,
                  bypassed_impedance_ohms(components.circuit.cathode_resistor_ohms,
                                          changed(components.bypass, components.bypass_change))),
              components.source_resistance_ohms))
    {
        set_bypass(components.bypass);
    }

    CathodeBypass BiasedTriodeStage::fitted(const CathodeBypass& bypass) const
    {
        return changed(bypass, bypass_change_);
    }

    double BiasedTriodeStage::gain_with(double cathode_impedance_ohms) const
    {
        return static_cast<double>(
            solve_triode_transfer(circuit_, point_, cathode_impedance_ohms).gain);
    }

    double BiasedTriodeStage::input_capacitance_farads(const CathodeBypass& bypass,
                                                       double grid_cathode_farads) const
    {
        const double cathode =
            bypassed_impedance_ohms(circuit_.cathode_resistor_ohms, fitted(bypass));
        const double source = output_impedance(bypass).ohms_above_corner();
        const double loaded =
            plate_load_ohms_ > 0.0 ? plate_load_ohms_ / (plate_load_ohms_ + source) : 1.0;
        const double gain = gain_with(cathode) * loaded;

        // The cathode's current is the plate's, so the cathode moves by the gain times Zk / RL.
        const double plate = circuit_.plate_resistor_ohms;
        const double load =
            plate_load_ohms_ > 0.0 ? plate * plate_load_ohms_ / (plate + plate_load_ohms_) : plate;
        return grid_capacitance_farads(circuit_.tube, gain) +
               grid_cathode_farads * (1.0 - gain * cathode / load);
    }

    FirstOrderImpedance BiasedTriodeStage::output_impedance(const CathodeBypass& drawn) const
    {
        const CathodeBypass bypass = fitted(drawn);
        // Zk of set_bypass() put into Rp || (ra + (mu + 1) Zk).
        const double cathode = circuit_.cathode_resistor_ohms;
        const double plate = circuit_.plate_resistor_ohms;
        const double tube = point_.plate_resistance_ohms;
        const double reflected = (point_.amplification_factor + 1.0) * cathode;
        const double leg_seconds = bypass.series_ohms * bypass.capacitor_farads;
        const double bypass_seconds = cathode * bypass.capacitor_farads + leg_seconds;
        const double below = tube + reflected;
        return {plate * below / (plate + below),
                (tube * bypass_seconds + reflected * leg_seconds) / below,
                ((plate + tube) * bypass_seconds + reflected * leg_seconds) / (plate + below)};
    }

    void BiasedTriodeStage::set_bypass(const CathodeBypass& drawn)
    {
        const CathodeBypass bypass = fitted(drawn);
        const double cathode = circuit_.cathode_resistor_ohms;
        const double plate = circuit_.plate_resistor_ohms;
        const double load =
            circuit_.driven_load_ohms > 0.0
                ? plate * circuit_.driven_load_ohms / (plate + circuit_.driven_load_ohms)
                : plate;
        const double plate_loop = load + point_.plate_resistance_ohms;
        const double reflected = (point_.amplification_factor + 1.0) * cathode;
        const double full_gain = point_.amplification_factor * load;
        const double low_ratio = full_gain / (plate_loop + reflected) / stage_gain_;
        if (bypass.capacitor_farads <= 0.0)
        {
            cathode_shelf_.set_coefficients(low_ratio, 0.0, 0.0, 0.0, 0.0);
            return;
        }

        // Zk = Rk (1 + s Rs C) / (1 + s (Rk + Rs) C), put into mu RL / (RL + ra + (mu + 1) Zk).
        const double zero_seconds = (cathode + bypass.series_ohms) * bypass.capacitor_farads;
        const double pole_seconds =
            (plate_loop * zero_seconds + reflected * bypass.series_ohms * bypass.capacitor_farads) /
            (plate_loop + reflected);
        cathode_shelf_.set_first_order_shelf(sample_rate_, 1.0 / (K_TWO_PI * zero_seconds),
                                             1.0 / (K_TWO_PI * pole_seconds), low_ratio);
    }

    void BiasedTriodeStage::reset()
    {
        cathode_shelf_.reset();
        stage_.reset();
    }
} // namespace SushiDSP

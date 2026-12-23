/**************************************************************************/
/* program_eq_circuit.cpp                                                 */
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
 * @file program_eq_circuit.cpp
 * @brief Implements the passive network of the program equalizer.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/program_eq/program_eq_circuit.hpp>

#include <algorithm>
#include <cmath>

#include <SushiDSP/foundation/circuits/audio_taper_pot.hpp>
#include <SushiDSP/foundation/math/dk/linear_port.hpp>

namespace SushiDSP::program_eq
{
    namespace
    {
        /// @brief Holds pi.
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Holds the highest share of the sample rate a corner is warped at.
        constexpr double K_HIGHEST_SHARE = 0.45;

        /// @brief Returns what a reactive element is scaled by so that the trapezoidal rule puts
        /// its corner where the continuous network has it.
        double warp_at(double frequency_hz, double sample_rate)
        {
            const double share = std::min(frequency_hz / sample_rate, K_HIGHEST_SHARE);
            return K_PI * share / std::tan(K_PI * share);
        }

        /// @brief Returns the resistance share of an audio-taper track at one turn.
        double taper(double turn)
        {
            return static_cast<double>(audio_taper_pot(static_cast<float>(turn)));
        }
    } // namespace

    bool Network::prepare(const Switches& switches, const Knobs& knobs, double sample_rate)
    {
        const double high_hz = K_HIGH_HZ[switches.high];
        const double high_warp = warp_at(high_hz, sample_rate);
        const double radians = 2.0 * K_PI * high_hz;
        const double cut_farads = K_HIGH_CUT_FARADS[switches.high_cut];
        const double cut_ohms = K_HIGH_CUT_OHMS * K_HIGH_BOOST_OHMS /
                                (K_HIGH_CUT_OHMS + K_HIGH_BOOST_OHMS);
        const double cut_corner_hz = 1.0 / (2.0 * K_PI * cut_ohms * cut_farads);

        Netlist netlist;
        netlist.node_count = kNodeCutWiper;
        netlist.voltage_source(kNodeSource, 0);
        // A track whose far end is its wiper is a variable resistor.
        low_cut_ = netlist.potentiometer(kNodeSource, kNodeAfterCut, kNodeAfterCut, K_LOW_CUT_OHMS);
        netlist.capacitor(kNodeSource, kNodeAfterCut, K_LOW_CUT_FARADS[switches.low]);
        high_boost_ =
            netlist.potentiometer(kNodeAfterCut, kNodeBoostWiper, kNodeOutput, K_HIGH_BOOST_OHMS);
        netlist.resistor(kNodeBoostWiper, kNodeCoilTop, K_COIL_OHMS);
        bandwidth_ = netlist.potentiometer(kNodeCoilTop, kNodeCoil, kNodeCoil, K_BANDWIDTH_OHMS);
        netlist.inductor(kNodeCoil, kNodeCapacitor, high_warp * K_RESONANCE_OHMS / radians);
        netlist.capacitor(kNodeCapacitor, kNodeOutput, high_warp / (K_RESONANCE_OHMS * radians));
        high_cut_ = netlist.potentiometer(kNodeOutput, kNodeCutWiper, kNodeFoot, K_HIGH_CUT_OHMS);
        netlist.capacitor(kNodeCutWiper, 0, cut_farads * warp_at(cut_corner_hz, sample_rate));
        low_boost_ = netlist.potentiometer(kNodeFoot, 0, 0, K_LOW_BOOST_OHMS);
        netlist.capacitor(kNodeFoot, 0, K_LOW_BOOST_FARADS[switches.low]);
        netlist.output(kNodeOutput, 0);

        const bool solvable = circuit_.prepare(netlist, sample_rate);
        turn(knobs);
        return solvable;
    }

    void Network::turn(const Knobs& knobs)
    {
        circuit_.set_potentiometer(low_cut_, taper(knobs.low_cut));
        circuit_.set_potentiometer(high_boost_, 1.0 - knobs.high_boost);
        circuit_.set_potentiometer(bandwidth_, knobs.bandwidth);
        circuit_.set_potentiometer(high_cut_, 1.0 - knobs.high_cut);
        circuit_.set_potentiometer(low_boost_, taper(knobs.low_boost));
        circuit_.update_matrices_if_dirty();
    }

    double Network::process_sample(double input)
    {
        dk::LinearPort port;
        std::array<double, 1> output{};
        circuit_.process_sample(port, {input}, output);
        return K_INSERTION_LOSS * output[0];
    }

    void Network::reset()
    {
        circuit_.reset();
    }
} // namespace SushiDSP::program_eq

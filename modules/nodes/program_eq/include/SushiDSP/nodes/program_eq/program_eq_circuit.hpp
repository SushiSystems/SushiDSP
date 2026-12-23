/**************************************************************************/
/* program_eq_circuit.hpp                                                 */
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
 * @file program_eq_circuit.hpp
 * @brief Declares the passive network of the program equalizer: values, nodes and netlist.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/program_eq/README.md
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/math/dk/dk_circuit.hpp>
#include <SushiDSP/foundation/math/dk/dk_netlist.hpp>

namespace SushiDSP::program_eq
{
    /// @brief Numbers the network's nodes; 0 is ground.
    enum NodeIndex : std::size_t
    {
        kNodeSource = 1,     /**< The input. */
        kNodeAfterCut = 2,   /**< After the low cut, on top of the high boost's track. */
        kNodeOutput = 3,     /**< The output, under that track. */
        kNodeBoostWiper = 4, /**< The high boost's wiper. */
        kNodeCoilTop = 5,    /**< After the coil's own resistance. */
        kNodeCoil = 6,       /**< After the bandwidth control. */
        kNodeCapacitor = 7,  /**< Between the coil and its capacitor. */
        kNodeFoot = 8,       /**< Under the high cut's track, on top of the low boost. */
        kNodeCutWiper = 9    /**< The high cut's wiper. */
    };

    inline constexpr double K_LOW_CUT_OHMS = 100.0e3;   ///< Holds the low cut's track.
    inline constexpr double K_HIGH_BOOST_OHMS = 10.0e3; ///< Holds the high boost's track.
    inline constexpr double K_COIL_OHMS = 470.0;        ///< Holds the coil's own resistance.
    inline constexpr double K_BANDWIDTH_OHMS = 2.2e3;   ///< Holds the bandwidth control's track.
    inline constexpr double K_HIGH_CUT_OHMS = 1.0e3;    ///< Holds the high cut's track.
    inline constexpr double K_LOW_BOOST_OHMS = 10.0e3;  ///< Holds the low boost's track.

    /// @brief Holds the reactance the coil and its capacitor each have at the frequency chosen.
    inline constexpr double K_RESONANCE_OHMS = 3.0e3;

    /// @brief Holds what the network divides a flat signal by: (10 k + 1 k) / 1 k.
    inline constexpr double K_INSERTION_LOSS = 11.0;

    /// @brief Holds the frequencies of the low switch, in hertz, and its two capacitors.
    inline constexpr std::array<double, 4> K_LOW_HZ = {20.0, 30.0, 60.0, 100.0};
    inline constexpr std::array<double, 4> K_LOW_BOOST_FARADS = {1.5e-6, 1.0e-6, 470.0e-9,
                                                                 330.0e-9};
    inline constexpr std::array<double, 4> K_LOW_CUT_FARADS = {68.0e-9, 47.0e-9, 22.0e-9,
                                                               15.0e-9};

    /// @brief Holds the frequencies the high boost peaks at, in hertz.
    inline constexpr std::array<double, 7> K_HIGH_HZ = {3.0e3,  4.0e3,  5.0e3, 8.0e3,
                                                        10.0e3, 12.0e3, 16.0e3};

    /// @brief Holds the frequencies of the high cut's switch, in hertz, and its capacitor.
    inline constexpr std::array<double, 3> K_HIGH_CUT_HZ = {5.0e3, 10.0e3, 20.0e3};
    inline constexpr std::array<double, 3> K_HIGH_CUT_FARADS = {33.0e-9, 18.0e-9, 8.2e-9};

    /// @brief Holds the places of the three frequency switches.
    struct Switches
    {
            std::size_t low = 2;      ///< Holds the place in K_LOW_HZ.
            std::size_t high = 2;     ///< Holds the place in K_HIGH_HZ.
            std::size_t high_cut = 1; ///< Holds the place in K_HIGH_CUT_HZ.

            /// @brief Compares every switch.
            bool operator==(const Switches& other) const noexcept
            {
                return low == other.low && high == other.high && high_cut == other.high_cut;
            }

            /// @brief Compares every switch.
            bool operator!=(const Switches& other) const noexcept
            {
                return !(*this == other);
            }
    };

    /// @brief Holds the turns of the five controls, each from 0 to 1.
    struct Knobs
    {
            double low_boost = 0.0;  ///< Holds the low boost.
            double low_cut = 0.0;    ///< Holds the low cut.
            double high_boost = 0.0; ///< Holds the high boost.
            double bandwidth = 0.5;  ///< Holds the width of the high boost, sharp at 0.
            double high_cut = 0.0;   ///< Holds the high cut.
    };

    /// @brief Solves the network one sample at a time: five reactive elements, none nonlinear.
    class Network
    {
        public:
            /// @brief Builds the network for a place of its switches, at rest. Allocates nothing.
            /// @return False when the nodal system has no solution at this rate.
            [[nodiscard]] bool prepare(const Switches& switches, const Knobs& knobs,
                                       double sample_rate);

            /// @brief Turns the controls; call it once a block, before its samples.
            void turn(const Knobs& knobs);

            /// @brief Runs one sample and makes up for the network's loss.
            double process_sample(double input);

            /// @brief Empties every capacitor and the coil.
            void reset();

        private:
            using Netlist = dk::DkNetlist<5, 0, 1, 1>;

            dk::DkCircuit<5, 0, 1, 1> circuit_;
            std::size_t low_cut_ = 0;
            std::size_t high_boost_ = 0;
            std::size_t bandwidth_ = 0;
            std::size_t high_cut_ = 0;
            std::size_t low_boost_ = 0;
    };
} // namespace SushiDSP::program_eq

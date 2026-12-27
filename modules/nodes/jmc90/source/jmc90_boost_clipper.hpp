/**************************************************************************/
/* jmc90_boost_clipper.hpp                                                */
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
 * @file jmc90_boost_clipper.hpp
 * @brief Declares channel B's diode bridge, the filter behind it and IC4b.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/diode_clipped_network.hpp>

#include "jmc90_supplies.hpp"

namespace SushiDSP::Jmc90Parts
{
    /// @brief The bridge that clips channel B to ground, its equalising network and its op-amp,
    /// solved as one circuit.
    class BoostClipper
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit BoostClipper(AmplifierBench& bench);

            /// @brief Processes one sample from IC6's output to IC4's.
            float process_sample(float input)
            {
                return held_by_rails(network_.process_sample(input));
            }

            /// @brief Discharges every capacitor.
            void reset()
            {
                network_.reset();
            }

        private:
            /// @brief The coupling capacitor, the filter's three and IC4b's.
            DiodeClippedNetwork<5> network_;
    };
} // namespace SushiDSP::Jmc90Parts

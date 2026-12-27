/**************************************************************************/
/* newton_overload.hpp                                                    */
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
 * @file newton_overload.hpp
 * @brief Counts the solves a tube stage leaves unfinished under a hard-driven grid.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/foundation/circuits/stages/README.md
 */

#pragma once

#include <cmath>
#include <cstdint>

#include <SushiDSP/foundation/math/newton_raphson_solver.hpp>

namespace TestSupport
{
    /// @brief Drives a stage by a swelling 220 Hz tone with a 1.6 kHz overtone at eight times 48
    /// kHz.
    /// @tparam Stage A type with process_sample(float) and take_newton_tally().
    /// @return The solves that stopped at their iteration cap.
    template <typename Stage> std::uint64_t newton_caps_under_overload(Stage& stage)
    {
        constexpr int K_SAMPLES = 16000;
        constexpr double K_RATE = 384000.0;
        constexpr double K_TWO_PI = 6.283185307179586;
        constexpr double K_PEAK_VOLTS = 400.0;
        for (int sample = 0; sample < K_SAMPLES; ++sample)
        {
            const double turn = K_TWO_PI * sample / K_RATE;
            const double level = K_PEAK_VOLTS * sample / K_SAMPLES;
            stage.process_sample(static_cast<float>(
                level * (std::sin(220.0 * turn) + 0.3 * std::sin(1606.0 * turn))));
        }
        SushiDSP::NewtonRaphsonSolver::Tally tally;
        stage.take_newton_tally(tally);
        return tally.iteration_caps;
    }
} // namespace TestSupport

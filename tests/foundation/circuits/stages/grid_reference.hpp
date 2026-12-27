/**************************************************************************/
/* grid_reference.hpp                                                     */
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
 * @file grid_reference.hpp
 * @brief Solves a conducting grid's node by bisection and bounds the float solve's error.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/foundation/circuits/stages/README.md
 */

#pragma once

#include <cmath>

#include "tolerance.hpp"

#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>

namespace TestSupport
{
    /// @brief The unit roundoff of a float.
    inline const double kU = unit_roundoff<float>();

    /// @brief The unit roundoff of a double.
    inline const double kUDouble = unit_roundoff<double>();

    /// @brief The six constants of one stage and the name its rows are reported under.
    struct GridCircuit
    {
            const char* name;
            float source_resistance;
            float grid_leak_resistance;
            float cathode_bias;
            float gain;
            SushiDSP::GridConductionLaw law;
            SushiDSP::PlateSwing swing;
    };

    /// @brief The JMC 80's V1a-shaped stage.
    inline constexpr GridCircuit K_JMC{"Jmc",
                                       10000.0f,
                                       1000000.0f,
                                       -1.5f,
                                       60.0f,
                                       SushiDSP::K_TRIODE12_AX7_GRID_CONDUCTION,
                                       SushiDSP::PlateSwing{194.0f, 115.0f}};

    /// @brief The grid-leak divider Rg / (Rs + Rg) the grid follows while it draws no current.
    inline double divider(const GridCircuit& c)
    {
        return static_cast<double>(c.grid_leak_resistance) /
               (static_cast<double>(c.grid_leak_resistance) + c.source_resistance);
    }

    /// @brief The softplus ln(1 + e^x) in double, written so that neither tail overflows.
    inline double softplus(double x)
    {
        return x > 0.0 ? x + std::log1p(std::exp(-x)) : std::log1p(std::exp(x));
    }

    /// @brief Solves the stage's own grid node by bisection in double, independently of the Newton
    /// solver.
    /// @return The signed excursion Vg - Vk at the root of the KCL the header states, for a DC
    /// input.
    inline double reference_excursion(const GridCircuit& c, double input)
    {
        double low = c.cathode_bias - 1000.0;
        double high = c.cathode_bias + 1000.0;
        for (int step = 0; step < 64; ++step)
        {
            const double middle = 0.5 * (low + high);
            const double residual = (middle - (c.cathode_bias + input)) / c.source_resistance +
                                    (middle - c.cathode_bias) / c.grid_leak_resistance +
                                    c.law.scale_amps * softplus((middle - c.law.threshold_volts) /
                                                                c.law.transition_volts);
            (residual > 0.0 ? high : low) = middle;
        }
        return 0.5 * (low + high) - c.cathode_bias;
    }

    /// @brief Bounds the bisection's own error at the grid, in volts; see README.md here.
    inline double reference_grid_bound(const GridCircuit& c, double input, double excursion)
    {
        const double bias = std::fabs(c.cathode_bias);
        return 1.1 * 16.0 * kUDouble *
               (std::fabs(bias + excursion) + std::fabs(bias + input) + bias);
    }

    /// @brief Bounds the float solve's rounding at the grid, in volts; see README.md here.
    inline double float_grid_bound(const GridCircuit& c, double input, double excursion)
    {
        const double bias = std::fabs(c.cathode_bias);
        return 8.0 * kU * (bias + std::fabs(input) + std::fabs(c.cathode_bias + excursion));
    }

    /// @brief Bounds what Newton leaves behind its last step, in volts; see README.md here.
    inline double newton_bound(const GridCircuit& c)
    {
        constexpr double K_SETTLED_STEP = 1.0e-4;
        const double curvature =
            c.law.scale_amps / (4.0 * c.law.transition_volts * c.law.transition_volts);
        const double slope = 1.0 / c.source_resistance + 1.0 / c.grid_leak_resistance;
        return 1.01 * curvature / (2.0 * slope) * K_SETTLED_STEP * K_SETTLED_STEP;
    }

    /// @brief The error in volts of the stage's grid for a DC input: reference, float rounding and
    /// Newton.
    inline double grid_error(const GridCircuit& c, double input)
    {
        const double excursion = reference_excursion(c, input);
        return reference_grid_bound(c, input, excursion) + float_grid_bound(c, input, excursion) +
               newton_bound(c);
    }
} // namespace TestSupport

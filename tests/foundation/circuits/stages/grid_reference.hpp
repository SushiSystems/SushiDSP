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

#include <algorithm>
#include <cmath>

#include "tolerance.hpp"

#include <SushiDSP/foundation/circuits/stages/conducting_grid_transfer.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/tabulated_transfer.hpp>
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

    /// @brief The 5051's V5A stage, whose plate reaches its supply headroom.
    inline constexpr GridCircuit K_V5A{"V5a",
                                       671730.0f,
                                       1000000.0f,
                                       -2.0f,
                                       25.3f,
                                       SushiDSP::K_TRIODE12_AX7_GRID_CONDUCTION,
                                       SushiDSP::PlateSwing{90.742f, 134.001f}};

    /// @brief An EL34 half, whose two headrooms lie an order of magnitude apart.
    inline constexpr GridCircuit K_EL34{"El34",
                                        33831.9f,
                                        220000.0f,
                                        -38.0f,
                                        6.882361f,
                                        SushiDSP::K_PENTODE_EL34_GRID_CONDUCTION,
                                        SushiDSP::PlateSwing{25.5f, 280.2777f}};

    /// @brief Returns the transfer the six constants describe.
    inline SushiDSP::ConductingGridTransfer transfer_of(const GridCircuit& c)
    {
        return SushiDSP::ConductingGridTransfer(c.source_resistance, c.grid_leak_resistance,
                                                c.cathode_bias, c.gain, c.law, c.swing);
    }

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

    /// @brief Solves the stage's own grid node by bisection in double, independently of the table.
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

    /// @brief The plate output at one input: the bisected grid through the plate's bound.
    inline double reference_plate(const GridCircuit& c, double input)
    {
        return c.swing.bound(-static_cast<double>(c.gain) * reference_excursion(c, input));
    }

    /// @brief The error the table may leave in the plate; see README.md here.
    inline double table_error(const GridCircuit& c)
    {
        return 2.0 * SushiDSP::TabulatedTransfer::K_RELATIVE_ERROR *
               std::min(c.swing.headroom_to_supply_volts, c.swing.headroom_to_bottom_volts);
    }

    /// @brief Bounds the distance of a stage's plate from reference_plate() at one input: the
    /// bisection's error times the gain, the table's, and the rounding of the input and the output.
    inline double plate_error(const GridCircuit& c, double input)
    {
        return c.gain * (reference_grid_bound(c, input, reference_excursion(c, input)) +
                         kU * std::fabs(input)) +
               table_error(c) + 4.0 * kU * std::fabs(reference_plate(c, input));
    }

    /// @brief The panels of the Simpson sum in mean_plate().
    inline constexpr int K_MEAN_PANELS = 20000;

    /// @brief The mean of the bisected plate over an input interval, by Simpson's rule.
    inline double mean_plate(const GridCircuit& c, double low, double high)
    {
        const double step = (high - low) / K_MEAN_PANELS;
        double sum = reference_plate(c, low) + reference_plate(c, high);
        for (int i = 1; i < K_MEAN_PANELS; ++i)
        {
            sum += (i % 2 == 1 ? 4.0 : 2.0) * reference_plate(c, low + i * step);
        }
        return sum / (3.0 * K_MEAN_PANELS);
    }

    /// @brief Bounds the distance of a table's mean from mean_plate(): the table's error, and
    /// Simpson's step^4 / 180 times the fourth derivative, at most H / T^4 at the knee.
    inline double mean_plate_error(const GridCircuit& c, double low, double high)
    {
        return table_error(c) + std::pow((high - low) / K_MEAN_PANELS, 4.0) / 180.0 *
                                    std::max(c.swing.headroom_to_supply_volts,
                                             c.swing.headroom_to_bottom_volts) /
                                    std::pow(c.law.transition_volts, 4.0);
    }
} // namespace TestSupport

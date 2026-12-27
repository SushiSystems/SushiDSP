/**************************************************************************/
/* triode_operating_point.cpp                                             */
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
 * @file triode_operating_point.cpp
 * @brief Implements the bisection solves behind a 12AX7 stage's operating point and transfer.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/stages/triode_operating_point.hpp>

#include <algorithm>
#include <array>
#include <cassert>

#include <SushiDSP/foundation/circuits/models/koren_triode.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Halvings of a bracket; 60 take any supply voltage below one femtovolt.
        constexpr int K_BISECTION_STEPS = 60;

        /// @brief Returns the Koren plate current at one pair of branch voltages.
        double plate_current(const KorenTriode& tube, double grid_cathode_volts,
                             double plate_cathode_volts)
        {
            std::array<double, 2> currents{};
            tube.current({grid_cathode_volts, std::max(plate_cathode_volts, 0.0)}, currents);
            return currents[1];
        }

        /// @brief Finds where an increasing function crosses zero.
        /// @param low An abscissa where the function is not positive.
        /// @param high An abscissa where it is not negative.
        template <typename Function> double bisect(double low, double high, Function function)
        {
            for (int step = 0; step < K_BISECTION_STEPS; ++step)
            {
                const double middle = 0.5 * (low + high);
                (function(middle) < 0.0 ? low : high) = middle;
            }
            return 0.5 * (low + high);
        }

        /// @brief Returns the load the plate drives at signal frequencies.
        double signal_load_ohms(const TriodeCircuit& circuit)
        {
            const double plate = circuit.plate_resistor_ohms;
            const double load = circuit.driven_load_ohms;
            return load > 0.0 ? plate * load / (plate + load) : plate;
        }

        /// @brief Returns the plate voltage at which a direct-coupled follower's grid conducts.
        double follower_conduction_volts(const TriodeCircuit& circuit)
        {
            const KorenTriode tube(triode_figures(circuit.tube).law);
            return bisect(0.0, circuit.supply_volts,
                          [&circuit, &tube](double cathode_volts)
                          {
                              return cathode_volts / circuit.follower_resistor_ohms -
                                     plate_current(tube, 0.0, circuit.supply_volts - cathode_volts);
                          });
        }
    } // namespace

    TriodeOperatingPoint solve_triode_operating_point(const TriodeCircuit& circuit)
    {
        assert(circuit.supply_volts > 0.0 && circuit.plate_resistor_ohms > 0.0 &&
               circuit.cathode_resistor_ohms > 0.0);

        const KorenTriode tube(triode_figures(circuit.tube).law);
        const double resistance = circuit.plate_resistor_ohms + circuit.cathode_resistor_ohms;
        const double current =
            bisect(0.0, circuit.supply_volts / resistance,
                   [&circuit, &tube, resistance](double amps)
                   {
                       return amps - plate_current(tube, -amps * circuit.cathode_resistor_ohms,
                                                   circuit.supply_volts - amps * resistance);
                   });

        const double cathode = current * circuit.cathode_resistor_ohms;
        const double plate = circuit.supply_volts - current * circuit.plate_resistor_ohms;
        std::array<std::array<double, 2>, 2> jacobian{};
        tube.jacobian({-cathode, plate - cathode}, jacobian);
        return TriodeOperatingPoint{current, cathode, plate, jacobian[1][0] / jacobian[1][1],
                                    1.0 / jacobian[1][1]};
    }

    TriodeTransfer solve_triode_transfer(const TriodeCircuit& circuit,
                                         const TriodeOperatingPoint& point,
                                         double cathode_impedance_ohms)
    {
        const KorenTriode tube(triode_figures(circuit.tube).law);
        const double load = signal_load_ohms(circuit);
        const double loop = load + cathode_impedance_ohms;
        const double rest_plate_cathode = point.plate_volts - point.cathode_volts;

        const double conducting_current =
            bisect(point.plate_current_amps, point.plate_current_amps + rest_plate_cathode / loop,
                   [&point, &tube, loop, rest_plate_cathode](double amps)
                   {
                       return amps - plate_current(tube, 0.0,
                                                   rest_plate_cathode -
                                                       (amps - point.plate_current_amps) * loop);
                   });
        const double current_rise = conducting_current - point.plate_current_amps;

        double to_supply = point.plate_current_amps * load;
        if (circuit.follower_resistor_ohms > 0.0)
        {
            to_supply = std::min(to_supply, follower_conduction_volts(circuit) - point.plate_volts);
        }

        const double gain = point.amplification_factor * load /
                            (load + point.plate_resistance_ohms +
                             (point.amplification_factor + 1.0) * cathode_impedance_ohms);
        return TriodeTransfer{
            -static_cast<float>(point.cathode_volts + current_rise * cathode_impedance_ohms),
            static_cast<float>(gain),
            PlateSwing{static_cast<float>(to_supply), static_cast<float>(current_rise * load)}};
    }
} // namespace SushiDSP

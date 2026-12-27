/**************************************************************************/
/* benchmark_linear_network.cpp                                           */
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
 * @file benchmark_linear_network.cpp
 * @brief Times the networks between two plates, one sample at a time.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/node_benchmark.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>

namespace
{
    using SushiDSP::bench::K_BLOCK_SIZE;
    using SushiDSP::bench::K_SAMPLE_RATE;

    /// @brief Prints the time a network takes over one block.
    template <typename Network> void time_network(const char* name, Network& network)
    {
        const std::vector<float> input = SushiDSP::bench::reference_tone(K_BLOCK_SIZE);
        std::vector<float> output(K_BLOCK_SIZE, 0.0f);
        SushiDSP::bench::print(
            SushiDSP::bench::measure(name, K_BLOCK_SIZE, K_SAMPLE_RATE,
                                     [&]
                                     {
                                         for (std::uint32_t i = 0; i < K_BLOCK_SIZE; ++i)
                                         {
                                             output[i] = network.process_sample(input[i]);
                                         }
                                     }));
    }

    const SushiDSP::bench::BenchmarkRegistration K_LINEAR_NETWORK_CASE{
        "LinearNetwork", []
        {
            SushiDSP::CoupledDividerComponents divider{};
            divider.source = SushiDSP::FirstOrderImpedance::resistor(38000.0);
            divider.coupling_farads = 22.0e-9;
            divider.series_ohms = 470000.0;
            divider.shunt_ohms = 1000000.0;
            divider.grid_farads = 100.0e-12;
            SushiDSP::CoupledDivider coupled(8.0 * K_SAMPLE_RATE, divider);
            time_network("CoupledDivider, 2 of 6 states in use (base rate)", coupled);

            SushiDSP::LoadedToneStackComponents stack{};
            stack.source = SushiDSP::FirstOrderImpedance::resistor(38000.0);
            stack.treble_farads = 250.0e-12;
            stack.slope_ohms = 100000.0;
            stack.bass_farads = 0.1e-6;
            stack.middle_farads = 0.047e-6;
            stack.treble_pot_ohms = 250000.0;
            stack.bass_pot_ohms = 250000.0;
            stack.middle_pot_ohms = 10000.0;
            stack.volume_pot_ohms = 1000000.0;
            stack.bright_farads = 180.0e-12;
            stack.grid_farads = 100.0e-12;
            SushiDSP::LoadedToneStack tone(8.0 * K_SAMPLE_RATE, stack);
            time_network("LoadedToneStack, 5 of 8 states in use (base rate)", tone);
        }};
} // namespace

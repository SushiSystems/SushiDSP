/**************************************************************************/
/* benchmark_biased_triode_stage.cpp                                      */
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
 * @file benchmark_biased_triode_stage.cpp
 * @brief Times a 12AX7 stage built from its parts, resting in its middle and driven to its ends.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/node_benchmark.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace
{
    using SushiDSP::bench::K_BLOCK_SIZE;
    using SushiDSP::bench::K_SAMPLE_RATE;

    /// @brief Prints the time the stage takes over one block at one level.
    void time_stage(const char* name, float gain)
    {
        SushiDSP::BiasedTriodeStage stage(
            8.0 * K_SAMPLE_RATE, {{400.0, 100000.0, 1500.0, 0.0}, {0.47e-6, 0.0}, 200000.0});
        const std::vector<float> input = SushiDSP::bench::reference_tone(K_BLOCK_SIZE);
        std::vector<float> output(K_BLOCK_SIZE, 0.0f);
        SushiDSP::bench::print(
            SushiDSP::bench::measure(name, K_BLOCK_SIZE, K_SAMPLE_RATE,
                                     [&]
                                     {
                                         for (std::uint32_t i = 0; i < K_BLOCK_SIZE; ++i)
                                         {
                                             output[i] = stage.process_sample(gain * input[i]);
                                         }
                                     }));
    }

    const SushiDSP::bench::BenchmarkRegistration K_BIASED_TRIODE_STAGE_CASE{
        "BiasedTriodeStage", []
        {
            time_stage("BiasedTriodeStage, small signal (base rate)", 0.1f);
            time_stage("BiasedTriodeStage, driven 40 V (base rate)", 100.0f);
        }};
} // namespace

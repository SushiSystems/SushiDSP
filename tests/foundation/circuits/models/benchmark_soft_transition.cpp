/**************************************************************************/
/* benchmark_soft_transition.cpp                                          */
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
 * @file benchmark_soft_transition.cpp
 * @brief Times the softplus pair the grid solves evaluate at every Newton step.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/reference_tone.hpp>
#include <SushiDSP/foundation/circuits/models/soft_transition.hpp>
#include <SushiDSP/foundation/circuits/models/tabulated_soft_transition.hpp>

namespace
{
    using SushiDSP::bench::K_BLOCK_SIZE;
    using SushiDSP::bench::K_SAMPLE_RATE;

    /// @brief Prints the time of one softplus pair, each on the last one's value.
    template <typename Pair> void time_pair(const char* name, Pair pair)
    {
        const std::vector<float> input = SushiDSP::bench::reference_tone(K_BLOCK_SIZE);
        std::vector<float> output(K_BLOCK_SIZE, 0.0f);
        SushiDSP::bench::print(SushiDSP::bench::measure(
            name, K_BLOCK_SIZE, K_SAMPLE_RATE,
            [&]
            {
                double softplus = 0.0;
                double logistic = 0.0;
                for (std::uint32_t i = 0; i < K_BLOCK_SIZE; ++i)
                {
                    pair(20.0 * input[i] - 1.0e-3 * softplus, softplus, logistic);
                    output[i] = static_cast<float>(softplus + logistic);
                }
            }));
    }

    const SushiDSP::bench::BenchmarkRegistration K_SOFT_TRANSITION_CASE{
        "SoftTransition", []
        {
            time_pair("softplus_and_logistic",
                      [](double t, double& softplus, double& logistic)
                      {
                          SushiDSP::models::softplus_and_logistic(t, softplus, logistic);
                      });
            time_pair("tabulated_softplus_and_logistic",
                      [](double t, double& softplus, double& logistic)
                      {
                          SushiDSP::models::tabulated_softplus_and_logistic(t, softplus, logistic);
                      });
        }};
} // namespace

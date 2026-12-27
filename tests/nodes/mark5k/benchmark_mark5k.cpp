/**************************************************************************/
/* benchmark_mark5k.cpp                                                   */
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
 * @file benchmark_mark5k.cpp
 * @brief Times Mark5k's process() over one block.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/node_benchmark.hpp>
#include <SushiDSP/nodes/mark5k/mark5k.hpp>

namespace
{
    const SushiDSP::bench::BenchmarkRegistration K_MARK5K_CASE{
        "Mark5k", []
        {
            SushiDSP::bench::report(SushiDSP::bench::measure_node<SushiDSP::Mark5k>(
                                        "Mark5k, channel 3 (no cabinet)",
                                        [](SushiDSP::Mark5k& node)
                                        {
                                            node.set_parameter_for_control_thread("ch3_gain", 0.7f);
                                            node.set_parameter_for_control_thread("ch3_treble",
                                                                                  0.7f);
                                            node.set_parameter_for_control_thread("eq_750", -0.5f);
                                        }),
                                    1.5, "nodes/mark5k/mark5k.checks.json");
        }};
} // namespace

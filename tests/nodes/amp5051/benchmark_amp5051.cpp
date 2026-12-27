/**************************************************************************/
/* benchmark_amp5051.cpp                                                  */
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
 * @file benchmark_amp5051.cpp
 * @brief Times Amp5051's process() over one block.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/node_benchmark.hpp>
#include <SushiDSP/nodes/amp5051/amp5051.hpp>

namespace
{
    const SushiDSP::bench::BenchmarkRegistration K_AMP5051_CASE{
        "Amp5051", []
        {
            SushiDSP::bench::report(SushiDSP::bench::measure_node<SushiDSP::Amp5051>(
                                        "Amp5051 (no cabinet)",
                                        [](SushiDSP::Amp5051& node)
                                        {
                                            node.set_parameter_for_control_thread("pre_gain", 0.7f);
                                            node.set_parameter_for_control_thread("low", 0.5f);
                                            node.set_parameter_for_control_thread("mid", 0.5f);
                                            node.set_parameter_for_control_thread("high", 0.6f);
                                            node.set_parameter_for_control_thread("presence", 0.5f);
                                        }),
                                    1.5, "nodes/amp5051/amp5051.checks.json");
        }};
} // namespace

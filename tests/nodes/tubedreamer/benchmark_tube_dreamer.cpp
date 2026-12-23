/**************************************************************************/
/* benchmark_tube_dreamer.cpp                                             */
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
 * @file benchmark_tube_dreamer.cpp
 * @brief Times TubeDreamer's process() over one block.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/node_benchmark.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

namespace
{
    const SushiDSP::bench::BenchmarkRegistration K_TUBE_DREAMER_CASE{
        "TubeDreamer",
        []
        {
            SushiDSP::bench::report(SushiDSP::bench::measure_node<SushiDSP::TubeDreamer>(
                                       "TubeDreamer",
                                       [](SushiDSP::TubeDreamer& node)
                                       {
                                        node.set_drive(0.7f);
                                        node.set_tone(0.5f);
                                        node.set_level(0.8f);
                                       }),
                                   0.25, "nodes/tubedreamer/tube_dreamer.checks.json");
        }};
} // namespace

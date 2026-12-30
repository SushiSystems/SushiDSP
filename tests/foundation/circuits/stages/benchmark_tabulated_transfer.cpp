/**************************************************************************/
/* benchmark_tabulated_transfer.cpp                                       */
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
 * @file benchmark_tabulated_transfer.cpp
 * @brief Times the building of a stage's table.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/circuits/stages/conducting_grid_transfer.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/tabulated_transfer.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>

namespace
{
    /// @brief Prints what one build of a stage's table takes, as if it were one block.
    void time_build(const char* name, const SushiDSP::StageTransfer& transfer)
    {
        volatile double read = 0.0;
        SushiDSP::bench::print(SushiDSP::bench::measure(
            name, SushiDSP::bench::K_BLOCK_SIZE, SushiDSP::bench::K_SAMPLE_RATE,
            [&]
            {
                const SushiDSP::TabulatedTransfer table(transfer);
                read = table.output(0.5);
            }));
    }

    const SushiDSP::bench::BenchmarkRegistration K_TABULATED_TRANSFER_CASE{
        "TabulatedTransfer", []
        {
            time_build("TabulatedTransfer (build, 12AX7)",
                       SushiDSP::ConductingGridTransfer(10000.0f, 1000000.0f, -1.5f, 60.0f,
                                                        SushiDSP::K_TRIODE12_AX7_GRID_CONDUCTION,
                                                        SushiDSP::PlateSwing{194.0f, 115.0f}));
            time_build("TabulatedTransfer (build, EL34)",
                       SushiDSP::ConductingGridTransfer(33831.9f, 220000.0f, -38.0f, 6.882361f,
                                                        SushiDSP::K_PENTODE_EL34_GRID_CONDUCTION,
                                                        SushiDSP::PlateSwing{25.5f, 280.2777f}));
        }};
} // namespace

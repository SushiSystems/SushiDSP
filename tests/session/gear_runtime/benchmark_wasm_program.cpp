/**************************************************************************/
/* benchmark_wasm_program.cpp                                             */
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
 * @file benchmark_wasm_program.cpp
 * @brief Times the example rack preamp as a compiled module and as plain C++, at four times the base rate.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/reference_tone.hpp>
#include <SushiDSP/session/gear_runtime/program_runtime.hpp>

#include "rack_preamp.cpp"

namespace
{
    using SushiDSP::bench::K_BLOCK_SIZE;
    using SushiDSP::bench::K_SAMPLE_RATE;

    constexpr std::uint32_t K_OVERSAMPLING = 4;
    constexpr std::uint32_t K_SAMPLES = K_OVERSAMPLING * K_BLOCK_SIZE;

    /// @brief Returns a running copy of the compiled preamp, or nullptr after a line that says why.
    std::unique_ptr<SushiDSP::RunningProgram> compiled_preamp()
    {
        std::ifstream file(std::string(SUSHIDSP_FIXTURE_DIR) + "/rack_preamp.wasm",
                           std::ios::binary);
        const std::string module{std::istreambuf_iterator<char>(file), {}};
        std::string reason;
        const std::shared_ptr<const SushiDSP::GearProgram> program =
            SushiDSP::program_runtime().load(module, reason);
        if (program == nullptr)
        {
            std::printf("rack_preamp.wasm was refused: %s\n", reason.c_str());
            return nullptr;
        }
        return program->start(K_OVERSAMPLING * K_SAMPLE_RATE, K_SAMPLES);
    }

    const SushiDSP::bench::BenchmarkRegistration K_WASM_PROGRAM_CASE{
        "WasmProgram", []
        {
            const std::unique_ptr<SushiDSP::RunningProgram> compiled = compiled_preamp();
            if (compiled == nullptr)
            {
                return;
            }
            const std::vector<float> input = SushiDSP::bench::reference_tone(K_SAMPLES);
            std::vector<float> output(K_SAMPLES, 0.0f);
            SushiDSP::bench::print(SushiDSP::bench::measure(
                "RackPreamp @4x, compiled module", K_BLOCK_SIZE, K_SAMPLE_RATE,
                [&]
                {
                    static_cast<void>(compiled->process(input.data(), output.data(), K_SAMPLES));
                }));
            const auto native = std::make_unique<SushiDSP::Programs::Runner<RackPreamp>>();
            float* const block = native->prepare(K_OVERSAMPLING * K_SAMPLE_RATE);
            SushiDSP::bench::print(
                SushiDSP::bench::measure("RackPreamp @4x, plain C++", K_BLOCK_SIZE, K_SAMPLE_RATE,
                                         [&]
                                         {
                                             std::copy(input.begin(), input.end(), block);
                                             native->process(static_cast<int>(K_SAMPLES));
                                         }));
        }};
} // namespace

/**************************************************************************/
/* benchmark_speaker_excursion.cpp                                        */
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
 * @file benchmark_speaker_excursion.cpp
 * @brief Times the driven speaker that runs ahead of a cabinet's response.
 * @author Mustafa Garip
 */

#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/reference_tone.hpp>
#include <SushiDSP/nodes/cabinet/speaker_excursion.hpp>

namespace
{
    using SushiDSP::bench::K_BLOCK_SIZE;
    using SushiDSP::bench::K_SAMPLE_RATE;

    /// @brief Times one block of a 4x12 that carries 100 W.
    SushiDSP::bench::Result measure_speaker_excursion()
    {
        SushiDSP::CabinetBuild build = SushiDSP::build_of(SushiDSP::CabinetLayout::FourByTwelve);
        build.power_watts = 100.0f;
        SushiDSP::SpeakerExcursion speaker(K_SAMPLE_RATE);
        speaker.publish(SushiDSP::speaker_motion_of(build));
        const std::vector<float> input = SushiDSP::bench::reference_tone(K_BLOCK_SIZE);
        std::vector<float> output(K_BLOCK_SIZE);
        return SushiDSP::bench::measure("SpeakerExcursion::process", K_BLOCK_SIZE, K_SAMPLE_RATE,
                                        [&]
                                        {
                                            speaker.process(input.data(), output.data(),
                                                            K_BLOCK_SIZE);
                                        });
    }

    const SushiDSP::bench::BenchmarkRegistration K_SPEAKER_EXCURSION_CASE{
        "CabinetSpeakerExcursion", []
        {
            SushiDSP::bench::print(measure_speaker_excursion());
        }};
} // namespace

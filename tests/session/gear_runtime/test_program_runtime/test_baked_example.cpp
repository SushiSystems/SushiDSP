/**************************************************************************/
/* test_baked_example.cpp                                                 */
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
 * @file test_baked_example.cpp
 * @brief Tests the example program as a compiled module against the same class in C++.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/catalog/node_registry/node_registry.hpp>
#include <SushiDSP/foundation/core/modifiable_gear.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>
#include <SushiDSP/session/gear_runtime/program_runtime.hpp>

#include "rack_preamp.cpp"

namespace
{
    constexpr double K_RATE = 192000.0;
    constexpr std::uint32_t K_SAMPLES = 4096;

    /// @brief Returns the module `sd gear build` makes of rack_preamp.cpp.
    std::shared_ptr<const SushiDSP::GearProgram> baked()
    {
        std::ifstream file(std::string(SUSHIDSP_FIXTURE_DIR) + "/rack_preamp.wasm",
                           std::ios::binary);
        const std::string module{std::istreambuf_iterator<char>(file), {}};
        std::string reason;
        return SushiDSP::program_runtime().load(module, reason);
    }

    /// @brief Returns a prepared Mark VK whose whole preamp is the compiled rack preamp.
    std::unique_ptr<SushiDSP::AudioNode> amplifier_behind_the_rack()
    {
        std::unique_ptr<SushiDSP::AudioNode> amplifier =
            SushiDSP::make_node("sushidsp.mark5k", {48000.0, 256, 1});
        dynamic_cast<SushiDSP::ModifiableGear&>(*amplifier).modify({{}, {{"preamp", baked()}}});
        return amplifier;
    }

    /// @brief Returns the largest difference of two signals.
    float largest_difference(const std::vector<float>& first, const float* second)
    {
        float largest = 0.0f;
        for (std::size_t sample = 0; sample < first.size(); ++sample)
        {
            largest = std::max(largest, std::abs(first[sample] - second[sample]));
        }
        return largest;
    }
} // namespace

TEST(Medium_ProgramRuntime, TheRackPreampShowsTheKnobsOfItsSource)
{
    const std::shared_ptr<const SushiDSP::GearProgram> program = baked();
    ASSERT_NE(program, nullptr);
    std::vector<std::string> ids;
    for (const SushiDSP::ProgramKnob& knob : program->knobs())
    {
        ids.push_back(knob.id);
    }

    EXPECT_EQ(ids,
              (std::vector<std::string>{"gain", "bass", "middle", "treble", "presence", "master"}));
}

TEST(Medium_ProgramRuntime, TheRackPreampPlaysThroughTheMarkVksPowerAmp)
{
    const std::unique_ptr<SushiDSP::AudioNode> amplifier = amplifier_behind_the_rack();

    const std::vector<float> output = SushiDSP::measure::render(
        *amplifier, SushiDSP::measure::sine_stimulus(110.0, 48000.0, 8192, 0.2f), 48000.0, 256);

    const std::vector<float> silence(output.size(), 0.0f);
    EXPECT_FALSE(dynamic_cast<const SushiDSP::ModifiableGear&>(*amplifier).has_stopped_program());
    EXPECT_GT(largest_difference(output, silence.data()), 0.01f);
    EXPECT_LT(largest_difference(output, silence.data()), 4.0f);
}

TEST(Medium_ProgramRuntime, TheRackPreampSoundsAsItDoesInCpp)
{
    const std::shared_ptr<const SushiDSP::GearProgram> program = baked();
    ASSERT_NE(program, nullptr);
    const std::unique_ptr<SushiDSP::RunningProgram> running = program->start(K_RATE, K_SAMPLES);
    ASSERT_NE(running, nullptr);
    const std::vector<float> sine =
        SushiDSP::measure::sine_stimulus(220.0, K_RATE, K_SAMPLES, 0.1f);
    const auto native = std::make_unique<SushiDSP::Programs::Runner<RackPreamp>>();
    float* const block = native->prepare(K_RATE);
    std::copy(sine.begin(), sine.end(), block);
    native->process(static_cast<int>(K_SAMPLES));
    std::vector<float> output(K_SAMPLES);

    ASSERT_TRUE(running->process(sine.data(), output.data(), K_SAMPLES));

    EXPECT_LT(largest_difference(output, block), 1.0e-6f);
}

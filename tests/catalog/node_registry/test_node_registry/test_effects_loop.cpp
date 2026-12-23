/**************************************************************************/
/* test_effects_loop.cpp                                                  */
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
 * @file test_effects_loop.cpp
 * @brief Tests the effects loop of every amplifier the node registry lists.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/catalog/node_registry/node_registry.hpp>
#include <SushiDSP/foundation/core/looped_amplifier.hpp>
#include <SushiDSP/foundation/golden_compare/golden_file.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

namespace
{
    using SushiDSP::AmplifierSection;
    using SushiDSP::AudioNode;
    using SushiDSP::LoopedAmplifier;
    using SushiDSP::NodeDescriptor;

    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief Holds the frames rendered, and the ones skipped while the supplies settle.
    constexpr std::size_t K_FRAMES = 24000;
    constexpr std::size_t K_SETTLE_FRAMES = 12000;

    /// @brief Holds the pitch of the test note, a guitar's low E, in hertz.
    constexpr double K_NOTE_HZ = 82.41;

    /// @brief Holds the peak of a quiet note, which leaves the send with little above the band the
    /// loop's converters pass.
    constexpr float K_QUIET_PEAK = 0.02f;

    /// @brief Holds the peak of a hard-played note, -12 dBFS.
    constexpr float K_LOUD_PEAK = 0.25f;

    /// @brief Holds how far the joined halves may stand from the whole amplifier, in dB against
    /// its output: the loop only removes what lies above the base rate's band.
    constexpr double K_JOINED_RESIDUAL_BOUND_DB = -30.0;

    /// @brief Holds the lowest peak a hard-played note may reach at a send, so that an effect in
    /// the loop works in the range it is built for (-26 dBFS).
    constexpr float K_SEND_PEAK_FLOOR = 0.05f;

    /// @brief Lists every amplifier of the registry.
    std::vector<const NodeDescriptor*> amplifiers()
    {
        std::vector<const NodeDescriptor*> result;
        for (const SushiDSP::NodeEntry& entry : SushiDSP::node_registry())
        {
            if (std::strcmp(entry.category.name, "Amp") == 0)
            {
                result.push_back(entry.descriptor);
            }
        }
        return result;
    }

    /// @brief Renders a note through one part of an amplifier at its default controls.
    /// @param latency_out Receives the part's latency.
    std::vector<float> render_part(const NodeDescriptor& descriptor, AmplifierSection section,
                                   const std::vector<float>& input, std::size_t& latency_out)
    {
        const std::unique_ptr<AudioNode> node = descriptor.make({K_SAMPLE_RATE, K_BLOCK, 1});
        auto& amplifier = dynamic_cast<LoopedAmplifier&>(*node);
        amplifier.set_section(section);
        std::vector<float> output =
            SushiDSP::measure::render(*node, input, K_SAMPLE_RATE, K_BLOCK);
        latency_out = node->latency_samples();
        return output;
    }

    /// @brief Returns the frames after the settling time, starting a latency late.
    std::vector<float> settled(const std::vector<float>& render, std::size_t latency)
    {
        const auto first =
            render.begin() + static_cast<std::ptrdiff_t>(K_SETTLE_FRAMES + latency);
        return {first, first + static_cast<std::ptrdiff_t>(K_FRAMES / 4)};
    }

    /// @brief Returns the largest magnitude of a render.
    float peak_of(const std::vector<float>& render)
    {
        return std::abs(*std::max_element(render.begin(), render.end(),
                                          [](float a, float b)
                                          {
                                              return std::abs(a) < std::abs(b);
                                          }));
    }

    /// @brief Holds the amplifier each case tests.
    class Medium_LoopedAmplifier : public ::testing::TestWithParam<const NodeDescriptor*>
    {
    };

    /// @brief Returns a case's name: the product's id without its prefix.
    std::string product_name(const ::testing::TestParamInfo<const NodeDescriptor*>& info)
    {
        const std::string id = info.param->id;
        return id.substr(id.rfind('.') + 1);
    }
} // namespace

TEST_P(Medium_LoopedAmplifier, ItsHalvesJoinedSoundLikeTheWholeAmplifier)
{
    const std::vector<float> note =
        SushiDSP::measure::sine_stimulus(K_NOTE_HZ, K_SAMPLE_RATE, K_FRAMES, K_QUIET_PEAK);
    std::size_t whole_latency = 0;
    std::size_t preamp_latency = 0;
    std::size_t power_latency = 0;

    const std::vector<float> whole =
        render_part(*GetParam(), AmplifierSection::Whole, note, whole_latency);
    const std::vector<float> send =
        render_part(*GetParam(), AmplifierSection::Preamp, note, preamp_latency);
    const std::vector<float> joined =
        render_part(*GetParam(), AmplifierSection::PowerAmp, send, power_latency);

    EXPECT_LE(SushiDSP::golden::residual_db(settled(whole, whole_latency),
                                            settled(joined, preamp_latency + power_latency)),
              K_JOINED_RESIDUAL_BOUND_DB);
}

TEST_P(Medium_LoopedAmplifier, ItsSendCarriesAHardPlayedNoteBelowFullScale)
{
    const std::vector<float> note =
        SushiDSP::measure::sine_stimulus(K_NOTE_HZ, K_SAMPLE_RATE, K_FRAMES, K_LOUD_PEAK);
    std::size_t latency = 0;

    const float peak = peak_of(
        settled(render_part(*GetParam(), AmplifierSection::Preamp, note, latency), latency));

    EXPECT_LT(peak, 1.0f);
    EXPECT_GT(peak, K_SEND_PEAK_FLOOR);
}

INSTANTIATE_TEST_SUITE_P(Registry, Medium_LoopedAmplifier, ::testing::ValuesIn(amplifiers()),
                         product_name);

/**************************************************************************/
/* test_amplifier_chain.cpp                                               */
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
 * @file test_amplifier_chain.cpp
 * @brief Tests the oversampled block shared by the multi-channel amplifiers.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_chain.hpp>

#include "power_parts.hpp"

namespace
{
    constexpr std::uint32_t K_FRAMES = 512;
    constexpr float K_LOOP_VOLTS = 5.0f;

    /// @brief Returns a chain without channels, so its preamplifier is a wire.
    SushiDSP::AmplifierChain wire_chain()
    {
        const double rate = 48000.0 * SushiDSP::AmplifierChain::K_OVERSAMPLING_FACTOR;
        return SushiDSP::AmplifierChain(K_FRAMES, SushiDSP::PanelStageSelector(rate, {}),
                                        SushiDSP::PanelStageSelector(rate, {}),
                                        SushiDSP::PowerAmplifier(rate, TestSupport::power_parts(1)),
                                        K_LOOP_VOLTS);
    }

    /// @brief A part behind the power amplifier that writes the panel's first value.
    class PanelWriter final : public SushiDSP::HostRateStage
    {
        public:
            void apply_knobs(const SushiDSP::PanelValues& panel) override
            {
                level_ = panel[0];
            }

            void process(float* samples, std::uint32_t count) override
            {
                std::fill_n(samples, count, level_);
            }

            void reset() override
            {
            }

        private:
            float level_ = 0.0f; ///< What the panel stood at.
    };

    /// @brief Returns a wire chain with parts outside its oversampled region.
    SushiDSP::AmplifierChain chain_with(SushiDSP::HostRateStages host_rate)
    {
        const double rate = 48000.0 * SushiDSP::AmplifierChain::K_OVERSAMPLING_FACTOR;
        return SushiDSP::AmplifierChain(K_FRAMES, SushiDSP::PanelStageSelector(rate, {}),
                                        SushiDSP::PanelStageSelector(rate, {}),
                                        SushiDSP::PowerAmplifier(rate, TestSupport::power_parts(1)),
                                        K_LOOP_VOLTS, {}, std::move(host_rate));
    }

    /// @brief Runs one block of a chain's preamplifier half.
    std::vector<float> preamp_block(SushiDSP::AmplifierChain& chain,
                                    const std::vector<float>& input, float input_gain)
    {
        constexpr SushiDSP::AmplifierHalves K_PREAMP{true, false};
        const float panel = 0.0f;
        std::vector<float> output(K_FRAMES);
        chain.load(input.data(), K_FRAMES, input_gain, K_PREAMP);
        chain.upsample(K_FRAMES);
        chain.render(0, SushiDSP::PanelValues(&panel), {}, 0, K_FRAMES, K_PREAMP);
        chain.unload(output.data(), K_FRAMES, 1.0f, K_PREAMP);
        return output;
    }

    /// @brief Returns a block of silence with one sample of a fifth in it.
    std::vector<float> impulse()
    {
        std::vector<float> input(K_FRAMES, 0.0f);
        input[100] = 0.2f;
        return input;
    }
} // namespace

TEST(Small_AmplifierChain, TheReportedLatencyIsWhereAnImpulseComesOut)
{
    SushiDSP::AmplifierChain chain = wire_chain();

    const std::vector<float> output = preamp_block(chain, impulse(), 1.0f);

    const auto loudest = std::max_element(output.begin(), output.end()) - output.begin();
    EXPECT_EQ(static_cast<std::uint32_t>(loudest), 100u + chain.latency_samples());
}

TEST(Small_AmplifierChain, ASendStandsForItsVoltsAtTheLoopsFullScale)
{
    // Ten volts at the input of a wire are twice the loop's full scale of five.
    SushiDSP::AmplifierChain chain = wire_chain();
    const std::vector<float> steady(K_FRAMES, 1.0f);

    preamp_block(chain, steady, 10.0f);

    EXPECT_NEAR(preamp_block(chain, steady, 10.0f).back(), 2.0f, 1.0e-3f);
}

TEST(Small_AmplifierChain, TheLimitCutsAndCountsWhatPassesFullScale)
{
    const SushiDSP::AmplifierChain chain = wire_chain();
    std::vector<float> samples{0.25f, 3.0f, -3.0f};

    const std::uint32_t cut = chain.limit(samples.data(), 3, 0.5f);

    EXPECT_EQ(cut, 2u);
    EXPECT_EQ(samples, (std::vector<float>{0.125f, 1.0f, -1.0f}));
}

TEST(Small_AmplifierChain, TheInputFilterStandsInFrontOfThePreamplifier)
{
    SushiDSP::HostRateStages host_rate;
    host_rate.input_filter.emplace();
    host_rate.input_filter->set_high_pass(48000.0, 2000.0, 0.707);
    SushiDSP::AmplifierChain chain = chain_with(std::move(host_rate));
    const std::vector<float> steady(K_FRAMES, 1.0f);

    preamp_block(chain, steady, 1.0f);

    EXPECT_NEAR(preamp_block(chain, steady, 1.0f).back(), 0.0f, 1.0e-3f);
}

TEST(Small_AmplifierChain, TheMasterSectionStandsBehindThePowerAmplifierAlone)
{
    SushiDSP::HostRateStages host_rate;
    host_rate.master_section = std::make_unique<PanelWriter>();
    SushiDSP::AmplifierChain chain = chain_with(std::move(host_rate));
    constexpr SushiDSP::AmplifierHalves K_POWER_AMP{false, true};
    const std::vector<float> silence(K_FRAMES, 0.0f);
    const float panel = 0.25f;
    std::vector<float> output(K_FRAMES);

    chain.load(silence.data(), K_FRAMES, 1.0f, K_POWER_AMP);
    chain.upsample(K_FRAMES);
    chain.render(0, SushiDSP::PanelValues(&panel), {}, 0, K_FRAMES, K_POWER_AMP);
    chain.unload(output.data(), K_FRAMES, 2.0f, K_POWER_AMP);

    EXPECT_EQ(output, std::vector<float>(K_FRAMES, 0.5f));
    EXPECT_NEAR(preamp_block(chain, silence, 1.0f).back(), 0.0f, 1.0e-3f);
}

/**************************************************************************/
/* test_panel_stage_selector.cpp                                          */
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
 * @file test_panel_stage_selector.cpp
 * @brief Tests the relay that chooses one part of an amplifier.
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

#include <SushiDSP/foundation/circuits/amplifier/panel_stage_selector.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;

    /// @brief A stage that multiplies by its gain, doubled while the panel's first switch is on.
    class GainStage final : public SushiDSP::PanelStage
    {
        public:
            explicit GainStage(float gain) : gain_(gain)
            {
            }

            std::uint32_t switch_positions(const SushiDSP::PanelValues& panel) const override
            {
                return panel.choice(0);
            }

            void apply_switches(const SushiDSP::PanelValues& panel) override
            {
                doubling_ = panel.is_on(0) ? 2.0f : 1.0f;
            }

            void apply_knobs(const SushiDSP::PanelValues&) override
            {
            }

            void process(const float* input, float* output, std::uint32_t samples) override
            {
                std::transform(input, input + samples, output,
                               [this](float sample)
                               {
                                   return sample * gain_ * doubling_;
                               });
            }

            void reset() override
            {
            }

            void take_newton_tally(SushiDSP::NewtonRaphsonSolver::Tally&) noexcept override
            {
            }

        private:
            float gain_;
            float doubling_ = 1.0f;
    };

    /// @brief Returns a relay between a gain of one and a gain of minus one.
    SushiDSP::PanelStageSelector relay()
    {
        std::vector<std::unique_ptr<SushiDSP::PanelStage>> stages;
        stages.push_back(std::make_unique<GainStage>(1.0f));
        stages.push_back(std::make_unique<GainStage>(-1.0f));
        return SushiDSP::PanelStageSelector(K_RATE, std::move(stages));
    }

    /// @brief Runs a steady one through a relay and returns what comes out.
    std::vector<float> run(SushiDSP::PanelStageSelector& relay, std::size_t wanted, float switched,
                           std::uint32_t samples)
    {
        const std::vector<float> input(samples, 1.0f);
        std::vector<float> output(samples);
        relay.process(wanted, SushiDSP::PanelValues(&switched), input.data(), output.data(),
                      samples);
        return output;
    }

    /// @brief Returns the largest step between two neighbouring samples.
    float largest_step(const std::vector<float>& samples)
    {
        float largest = 0.0f;
        for (std::size_t n = 1; n < samples.size(); ++n)
        {
            largest = std::max(largest, std::fabs(samples[n] - samples[n - 1]));
        }
        return largest;
    }
} // namespace

TEST(Small_PanelStageSelector, ARelayWithoutPartsIsAWire)
{
    SushiDSP::PanelStageSelector wire(K_RATE, {});

    EXPECT_EQ(run(wire, 0, 0.0f, 16), std::vector<float>(16, 1.0f));
}

TEST(Small_PanelStageSelector, TheFirstPartSoundsWithoutAFade)
{
    SushiDSP::PanelStageSelector relays = relay();

    EXPECT_EQ(run(relays, 1, 0.0f, 16), std::vector<float>(16, -1.0f));
}

TEST(Small_PanelStageSelector, AnIndexPastTheLastPartChoosesTheLast)
{
    SushiDSP::PanelStageSelector relays = relay();

    EXPECT_EQ(run(relays, 9, 0.0f, 16), std::vector<float>(16, -1.0f));
}

TEST(Small_PanelStageSelector, AChangeOfPartFadesThroughSilenceAndEndsOnTheNewPart)
{
    SushiDSP::PanelStageSelector relays = relay();
    run(relays, 0, 0.0f, 16);

    const std::vector<float> output = run(relays, 1, 0.0f, 480);

    // Each half of the change is 4 ms, so one sample moves the level by 1 in 192.
    EXPECT_LE(largest_step(output), 1.01f / 192.0f);
    EXPECT_EQ(output.back(), -1.0f);
}

TEST(Small_PanelStageSelector, ASwitchOfTheSoundingPartFadesTheSameWay)
{
    SushiDSP::PanelStageSelector relays = relay();
    run(relays, 0, 0.0f, 16);

    const std::vector<float> output = run(relays, 0, 1.0f, 480);

    EXPECT_LE(largest_step(output), 2.02f / 192.0f);
    EXPECT_EQ(output.back(), 2.0f);
}

TEST(Small_PanelStageSelector, ARelayHasNotSettledUntilTheNewPartIsIn)
{
    SushiDSP::PanelStageSelector relays = relay();
    const float at_rest = 0.0f;
    const SushiDSP::PanelValues panel(&at_rest);
    run(relays, 0, 0.0f, 16);

    EXPECT_TRUE(relays.has_settled(0, panel));
    EXPECT_FALSE(relays.has_settled(1, panel));
}

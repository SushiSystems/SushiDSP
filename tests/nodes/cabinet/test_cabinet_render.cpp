/**************************************************************************/
/* test_cabinet_render.cpp                                                */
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
 * @file test_cabinet_render.cpp
 * @brief Tests that a cabinet's recipe renders into the response its settings describe.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/io/ir_loader.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_convolver.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_render.hpp>

namespace
{
    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr double K_TOLERANCE = 1e-6;

    /// @brief Returns a decaying sine of a hundredth of a second.
    std::vector<float> tone(float step)
    {
        std::vector<float> samples(480);
        for (std::size_t i = 0; i < samples.size(); ++i)
        {
            const float n = static_cast<float>(i);
            samples[i] = std::cos(step * n) * std::exp(-0.02f * n);
        }
        return samples;
    }

    /// @brief Makes a source at the rate it is played at.
    SushiDSP::CabinetSource source_of(const std::vector<float>& samples)
    {
        return SushiDSP::make_cabinet_source(samples, K_SAMPLE_RATE, K_SAMPLE_RATE);
    }

    /// @brief Makes a cabinet of some responses at rest.
    SushiDSP::CabinetDesign design_of(std::size_t responses)
    {
        SushiDSP::CabinetDesign design;
        design.responses.resize(responses);
        return design;
    }

    /// @brief Renders a cabinet and pads it with silence to the longest response.
    std::vector<float> render(const SushiDSP::CabinetDesign& design,
                              const SushiDSP::CabinetSources& sources)
    {
        std::vector<float> samples =
            SushiDSP::render_cabinet(design, sources, K_SAMPLE_RATE).samples;
        samples.resize(SushiDSP::CabinetConvolver::longest_response(K_SAMPLE_RATE), 0.0f);
        return samples;
    }

    /// @brief Returns the largest difference between a signal and a weighted sum of two others.
    double worst(const std::vector<float>& actual, const std::vector<float>& a, double a_gain,
                 const std::vector<float>& b, double b_gain)
    {
        double largest = 0.0;
        for (std::size_t i = 0; i < actual.size(); ++i)
        {
            largest = std::max(largest, std::abs(actual[i] - (a_gain * a[i] + b_gain * b[i])));
        }
        return largest;
    }

    /// @brief Measures the level of a signal at one frequency by its direct transform.
    double level_db_at(const std::vector<float>& samples, double hz)
    {
        double real = 0.0;
        double imaginary = 0.0;
        for (std::size_t i = 0; i < samples.size(); ++i)
        {
            const double angle = 6.283185307179586 * hz * static_cast<double>(i) / K_SAMPLE_RATE;
            real += samples[i] * std::cos(angle);
            imaginary -= samples[i] * std::sin(angle);
        }
        return 20.0 * std::log10(std::hypot(real, imaginary));
    }

    /// Two sources and what each renders to alone.
    class CabinetRender : public ::testing::Test
    {
        protected:
            SushiDSP::CabinetSource first_ = source_of(tone(0.1f));
            SushiDSP::CabinetSource second_ = source_of(tone(0.4f));
            std::vector<float> first_alone_ = render(design_of(1), {&first_});
            std::vector<float> second_alone_ = render(design_of(1), {&second_});
    };

    using Small_CabinetRender = CabinetRender;
} // namespace

TEST_F(Small_CabinetRender, AResponseAtRestIsTheFileAsTheLoaderConditionsIt)
{
    const SushiDSP::Ir loaded =
        SushiDSP::IrLoader::prepare(tone(0.1f), K_SAMPLE_RATE, K_SAMPLE_RATE);

    const SushiDSP::Ir rendered = SushiDSP::render_cabinet(design_of(1), {&first_}, K_SAMPLE_RATE);

    EXPECT_EQ(rendered.samples, loaded.samples);
    EXPECT_EQ(rendered.sample_rate, K_SAMPLE_RATE);
}

TEST_F(Small_CabinetRender, TwoResponsesRenderToTheirSum)
{
    const std::vector<float> both = render(design_of(2), {&first_, &second_});

    EXPECT_LT(worst(both, first_alone_, 1.0, second_alone_, 1.0), K_TOLERANCE);
}

TEST_F(Small_CabinetRender, LevelAndPolarityScaleOneResponse)
{
    SushiDSP::CabinetDesign design = design_of(2);
    design.responses[1].level_db = 20.0f;
    design.responses[1].inverted = true;

    const std::vector<float> both = render(design, {&first_, &second_});

    EXPECT_LT(worst(both, first_alone_, 1.0, second_alone_, -10.0), 10.0 * K_TOLERANCE);
}

TEST_F(Small_CabinetRender, ADelayOfWholeSamplesShiftsAResponse)
{
    SushiDSP::CabinetDesign design = design_of(1);
    design.responses[0].delay_ms = 1.0f;
    std::vector<float> expected(48, 0.0f);
    expected.insert(expected.end(), first_alone_.begin(), first_alone_.end() - 48);

    EXPECT_EQ(render(design, {&first_}), expected);
}

TEST_F(Small_CabinetRender, AMutedResponseIsLeftOut)
{
    SushiDSP::CabinetDesign design = design_of(2);
    design.responses[0].muted = true;

    EXPECT_EQ(render(design, {&first_, &second_}), second_alone_);
}

TEST_F(Small_CabinetRender, ASoloedResponseLeavesTheOthersOut)
{
    SushiDSP::CabinetDesign design = design_of(2);
    design.responses[1].soloed = true;

    EXPECT_EQ(render(design, {&first_, &second_}), second_alone_);
}

TEST_F(Small_CabinetRender, AMissingFileLeavesTheOthersPlaying)
{
    EXPECT_EQ(render(design_of(2), {nullptr, &second_}), second_alone_);
}

TEST_F(Small_CabinetRender, ACabinetWithoutAFilePassesTheSoundOn)
{
    const SushiDSP::Ir rendered = SushiDSP::render_cabinet(design_of(1), {nullptr}, K_SAMPLE_RATE);

    EXPECT_EQ(rendered.samples, std::vector<float>{1.0f});
}

TEST_F(Small_CabinetRender, ACabinetWithEverythingMutedIsSilent)
{
    SushiDSP::CabinetDesign design = design_of(1);
    design.responses[0].muted = true;

    const SushiDSP::Ir rendered = SushiDSP::render_cabinet(design, {&first_}, K_SAMPLE_RATE);

    EXPECT_EQ(rendered.samples, std::vector<float>{0.0f});
}

TEST_F(Small_CabinetRender, StartAndLengthCutAPieceOutOfTheFile)
{
    SushiDSP::CabinetDesign design = design_of(1);
    design.responses[0].start_ms = 1.0f;
    design.responses[0].length_ms = 4.0f;
    design.responses[0].fade_ms = 0.0f;
    std::vector<float> expected(first_.samples.begin() + 48, first_.samples.begin() + 48 + 192);
    for (float& sample : expected)
    {
        sample = static_cast<float>(sample * first_.gain);
    }

    EXPECT_EQ(SushiDSP::render_cabinet(design, {&first_}, K_SAMPLE_RATE).samples, expected);
}

TEST_F(Small_CabinetRender, ALowCutOfTheSumFallsThreeDecibelsAtItsCorner)
{
    SushiDSP::CabinetDesign design = design_of(1);
    design.low_cut_hz = 500.0f;

    const std::vector<float> cut = render(design, {&first_});

    EXPECT_NEAR(level_db_at(cut, 500.0) - level_db_at(first_alone_, 500.0), -3.01, 0.05);
}

TEST_F(Small_CabinetRender, AResponseDelayedPastTheEndIsNoLongerThanACabinetPlays)
{
    const SushiDSP::CabinetSource long_source =
        source_of(std::vector<float>(static_cast<std::size_t>(K_SAMPLE_RATE / 4.0), 0.1f));
    SushiDSP::CabinetDesign design = design_of(1);
    design.responses[0].delay_ms = 20.0f;

    const SushiDSP::Ir rendered = SushiDSP::render_cabinet(design, {&long_source}, K_SAMPLE_RATE);

    EXPECT_LE(rendered.samples.size(), SushiDSP::CabinetConvolver::longest_response(K_SAMPLE_RATE));
    // One sample before its end, the 5 ms fade has let 4.3e-5 of the level through.
    const float level = std::abs(rendered.samples[rendered.samples.size() / 2]);
    EXPECT_LT(std::abs(rendered.samples.back()), 1e-4f * level);
}

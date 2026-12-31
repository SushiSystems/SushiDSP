/**************************************************************************/
/* test_cabinet_compiler.cpp                                              */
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
 * @file test_cabinet_compiler.cpp
 * @brief Tests the impulse responses compiled from a cabinet's build.
 * @author Mustafa Garip
 */

#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_compiler.hpp>

namespace
{
    using SushiDSP::CabinetBuild;
    using SushiDSP::CabinetSource;
    using SushiDSP::ComputedMicrophone;
    using Source = std::shared_ptr<const CabinetSource>;

    constexpr double K_RATE = 48000.0;
    constexpr double K_TWO_PI = 6.28318530717958647692;

    /// @brief Returns a 1x12 with that much of its back open.
    CabinetBuild box(float opening)
    {
        CabinetBuild build = SushiDSP::build_of(SushiDSP::CabinetLayout::OneByTwelve);
        build.back_opening = opening;
        return build;
    }

    /// @brief Returns a microphone in front of the cone or behind the cabinet.
    ComputedMicrophone microphone(float offset_mm, bool behind)
    {
        ComputedMicrophone result;
        result.offset_mm = offset_mm;
        result.behind = behind;
        return result;
    }

    /// @brief Returns the magnitude of a response at one frequency.
    double magnitude(const CabinetSource& source, double hz)
    {
        double real = 0.0;
        double imaginary = 0.0;
        for (std::size_t i = 0; i < source.samples.size(); ++i)
        {
            const double turn = K_TWO_PI * hz * static_cast<double>(i) / source.sample_rate;
            real += static_cast<double>(source.samples[i]) * std::cos(turn);
            imaginary -= static_cast<double>(source.samples[i]) * std::sin(turn);
        }
        return std::hypot(real, imaginary);
    }

    /// @brief Returns the energy of a response in nine steps between two frequencies.
    double energy(const CabinetSource& source, double from_hz, double to_hz)
    {
        double sum = 0.0;
        for (int step = 0; step < 9; ++step)
        {
            const double level = magnitude(source, from_hz + (to_hz - from_hz) * step / 8.0);
            sum += level * level;
        }
        return sum;
    }

    /// @brief Holds a compiler at 48 kHz.
    class Medium_CabinetCompiler : public ::testing::Test
    {
        protected:
            SushiDSP::CabinetCompiler compiler_{K_RATE};
    };
} // namespace

TEST_F(Medium_CabinetCompiler, AComputedCabinetFallsSteeplyAboveItsBreakUp)
{
    const Source source = compiler_.compile(box(0.0f), microphone(30.0f, false), {});

    // Every guitar speaker's data sheet shows more than 15 dB between 2 and 10 kHz.
    EXPECT_LT(energy(*source, 9000.0, 11000.0), 0.0316 * energy(*source, 1500.0, 3000.0));
}

TEST_F(Medium_CabinetCompiler, AMicrophoneNearTheEdgeHearsLessTreble)
{
    const Source middle = compiler_.compile(box(0.0f), microphone(0.0f, false), {});
    const Source edge = compiler_.compile(box(0.0f), microphone(110.0f, false), {});

    EXPECT_LT(energy(*edge, 3000.0, 6000.0) / energy(*edge, 200.0, 600.0),
              energy(*middle, 3000.0, 6000.0) / energy(*middle, 200.0, 600.0));
}

TEST_F(Medium_CabinetCompiler, AnOpenBackIsHeardBehindTheCabinet)
{
    const Source closed = compiler_.compile(box(0.0f), microphone(0.0f, true), {});
    const Source open = compiler_.compile(box(1.0f), microphone(0.0f, true), {});

    EXPECT_GT(energy(*open, 200.0, 600.0), 10.0 * energy(*closed, 200.0, 600.0));
}

TEST_F(Medium_CabinetCompiler, TheSameQuestionIsAnsweredWithTheSameResponse)
{
    const Source first = compiler_.compile(box(0.0f), microphone(30.0f, false), {});

    EXPECT_EQ(compiler_.compile(box(0.0f), microphone(30.0f, false), {}), first);
}

TEST_F(Medium_CabinetCompiler, ThePowerOfTheSpeakersIsNoPartOfTheResponse)
{
    CabinetBuild driven = box(0.0f);
    driven.power_watts = 100.0f;
    const Source quiet = compiler_.compile(box(0.0f), microphone(30.0f, false), {});

    EXPECT_EQ(compiler_.compile(driven, microphone(30.0f, false), {}), quiet);
}

TEST_F(Medium_CabinetCompiler, ASpeakerWithAFilePlaysTheFile)
{
    std::vector<float> samples(600, 0.0f);
    samples[0] = 0.5f;
    samples[7] = -0.25f;
    const CabinetSource file = SushiDSP::make_cabinet_source(samples, K_RATE, K_RATE);

    const Source source = compiler_.compile(box(0.0f), microphone(30.0f, false), {&file});

    ASSERT_GT(source->samples.size(), 7u);
    EXPECT_FLOAT_EQ(source->samples[7] / source->samples[0], -0.5f);
}

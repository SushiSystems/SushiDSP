/**************************************************************************/
/* test_program_knobs.cpp                                                 */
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
 * @file test_program_knobs.cpp
 * @brief Tests which knob of a panel turns which of a program's, and how far.
 * @author Mustafa Garip
 */

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/program_knobs.hpp>

#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::PanelValues;
    using SushiDSP::ParameterDescriptor;
    using SushiDSP::ParamKind;
    using SushiDSP::ProgramKnob;
    using SushiDSP::ProgramKnobs;

    /// @brief A panel of two channels: a Gain on each, one Presence, and a Tone on the second.
    constexpr std::array<ParameterDescriptor, 5> K_PANEL{{
        {"channel", "Channel", 0.0f, 1.0f, 0.0f, ParamKind::Choice, ""},
        {"ch1_gain", "Ch1 Gain", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
        {"ch2_gain", "Ch2 Gain", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
        {"presence", "Presence", -10.0f, 10.0f, 0.0f, ParamKind::Decibel, "dB"},
        {"ch2_tone", "Ch2 Tone", 0.0f, 1.0f, 0.5f, ParamKind::Linear, ""},
    }};

    /// @brief Where that panel stands: Gain at 0.25 and 0.75, Presence at 5 dB, Tone at 1.
    constexpr std::array<float, 5> K_STANDS{0.0f, 0.25f, 0.75f, 5.0f, 1.0f};

    /// @brief Returns the values with the selector on one channel.
    std::array<float, 5> on_channel(float channel)
    {
        std::array<float, 5> values = K_STANDS;
        values[0] = channel;
        return values;
    }

    /// @brief Returns what a program that writes its one knob hears from the panel.
    float heard(const ProgramKnob& knob, float channel)
    {
        const std::array<float, 5> values = on_channel(channel);
        const auto running = TestSupport::knob_program(knob)->start(48000.0, 1);
        ProgramKnobs({knob}, {K_PANEL.data(), K_PANEL.size()})
            .apply(PanelValues(values.data()), *running);
        float sample = 0.0f;
        static_cast<void>(running->process(&sample, &sample, 1));
        return sample;
    }

    /// @brief Returns the channel a program of one knob is told to stand on.
    std::uint32_t channel_of(const ProgramKnob& knob, float channel)
    {
        const std::array<float, 5> values = on_channel(channel);
        return ProgramKnobs({knob}, {K_PANEL.data(), K_PANEL.size()})
            .channel(PanelValues(values.data()));
    }

    const ProgramKnob K_GAIN{"gain", "Gain", "", 0.0f, 10.0f, 1.0f};
    const ProgramKnob K_PRESENCE{"presence", "Presence", "Hz", 1000.0f, 5000.0f, 2000.0f};
} // namespace

TEST(Small_ProgramKnobs, AKnobFollowsTheOneOfTheChannelInUse)
{
    EXPECT_FLOAT_EQ(heard(K_GAIN, 0.0f), 2.5f);
    EXPECT_FLOAT_EQ(heard(K_GAIN, 1.0f), 7.5f);
}

TEST(Small_ProgramKnobs, AKnobTheChannelsShareIsReadOverTheProgramsRange)
{
    // 5 dB stands three quarters along -10 to 10, which is 4000 on the way from 1000 to 5000.
    EXPECT_FLOAT_EQ(heard(K_PRESENCE, 0.0f), 4000.0f);
}

TEST(Small_ProgramKnobs, AKnobThePanelLacksIsNotTouched)
{
    // A copy that is never handed a value holds 0.
    EXPECT_EQ(heard({"grit", "Grit", "", 1.0f, 10.0f, 3.0f}, 0.0f), 0.0f);
}

TEST(Small_ProgramKnobs, AKnobOnlyOneChannelHasIsHeardOnThatChannel)
{
    const ProgramKnob tone{"tone", "Tone", "", 0.0f, 10.0f, 3.0f};

    EXPECT_EQ(heard(tone, 0.0f), 0.0f);
    EXPECT_FLOAT_EQ(heard(tone, 1.0f), 10.0f);
}

TEST(Small_ProgramKnobs, TheChannelCountsOnlyWhereItChangesAKnob)
{
    EXPECT_EQ(channel_of(K_GAIN, 1.0f), 1u);
    EXPECT_EQ(channel_of(K_PRESENCE, 1.0f), 0u);
}

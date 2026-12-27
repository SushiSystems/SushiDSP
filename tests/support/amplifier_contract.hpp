/**************************************************************************/
/* amplifier_contract.hpp                                                 */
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
 * @file amplifier_contract.hpp
 * @brief Holds the checks every multi-channel amplifier keeps.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/README.md
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/math/oversampler.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

#include "support/amplifier_bench.hpp"

namespace TestSupport
{
    /// @brief Holds one sound of an amplifier: a channel with its switches.
    struct Voice
    {
            const char* name;              ///< Holds the name a failure is reported under.
            std::vector<Setting> settings; ///< Holds what chooses it.
    };

    /// @brief Holds controls and the voice they work in.
    struct WorkingControls
    {
            std::vector<Setting> voice;       ///< Holds what chooses the voice.
            std::vector<const char*> audible; ///< Holds the controls that move its sound.
            std::vector<const char*> silent;  ///< Holds the ones that belong to another voice.
    };

    /// @brief Sets every parameter of a node a quarter of the way up its range, a choice on its
    /// last step, and lists the ones that read back something else.
    inline std::vector<std::string>
    parameters_that_do_not_read_back(SushiDSP::AudioNode& node,
                                     const SushiDSP::NodeDescriptor& descriptor)
    {
        std::vector<std::string> wrong;
        std::vector<float> written;
        for (std::uint16_t index = 0; index < descriptor.parameter_count; ++index)
        {
            const SushiDSP::ParameterDescriptor& row = descriptor.parameters[index];
            const bool steps =
                row.kind == SushiDSP::ParamKind::Choice || row.kind == SushiDSP::ParamKind::Boolean;
            written.push_back(steps ? row.max : row.min + 0.25f * (row.max - row.min));
            node.set_parameter_for_audio_thread(index, written.back());
        }
        for (std::uint16_t index = 0; index < descriptor.parameter_count; ++index)
        {
            if (node.get_parameter(descriptor.parameters[index].id) != written[index])
            {
                wrong.push_back(descriptor.parameters[index].id);
            }
        }
        return wrong;
    }

    /// @brief Returns the ids of a descriptor's parameters, in index order.
    inline std::vector<std::string> parameter_ids(const SushiDSP::NodeDescriptor& descriptor)
    {
        std::vector<std::string> ids(descriptor.parameter_count);
        std::transform(descriptor.parameters, descriptor.parameters + descriptor.parameter_count,
                       ids.begin(),
                       [](const SushiDSP::ParameterDescriptor& row)
                       {
                           return std::string(row.id);
                       });
        return ids;
    }

    /// @brief Lists the parameters of a descriptor that no WorkingControls names as audible.
    inline std::vector<std::string>
    parameters_nobody_hears(const SushiDSP::NodeDescriptor& descriptor,
                            const std::vector<WorkingControls>& groups)
    {
        std::vector<std::string> unheard;
        for (std::uint16_t index = 0; index < descriptor.parameter_count; ++index)
        {
            const std::string id = descriptor.parameters[index].id;
            const bool heard =
                std::any_of(groups.begin(), groups.end(),
                            [&id](const WorkingControls& group)
                            {
                                return std::any_of(group.audible.begin(), group.audible.end(),
                                                   [&id](const char* named)
                                                   {
                                                       return id == named;
                                                   });
                            });
            if (!heard)
            {
                unheard.push_back(id);
            }
        }
        return unheard;
    }
} // namespace TestSupport

/// @brief Holds the amplifier the checks run on.
/// @tparam Amplifier A type with descriptor(), voices() and controls(), all static.
template <typename Amplifier> class Small_AmplifierContract : public ::testing::Test
{
};

/// @brief Holds the amplifier the checks that render audio run on.
/// @tparam Amplifier A type with descriptor(), voices() and controls(), all static.
template <typename Amplifier> class Medium_AmplifierContract : public ::testing::Test
{
    protected:
        TestSupport::AmplifierBench bench_{Amplifier::descriptor()};
};

TYPED_TEST_SUITE_P(Small_AmplifierContract);
TYPED_TEST_SUITE_P(Medium_AmplifierContract);

TYPED_TEST_P(Small_AmplifierContract, EveryParameterReadsBackWhatItWasSetTo)
{
    const SushiDSP::NodeDescriptor& descriptor = TypeParam::descriptor();
    const std::unique_ptr<SushiDSP::AudioNode> node = descriptor.make({48000.0, 256, 1});

    EXPECT_EQ(TestSupport::parameters_that_do_not_read_back(*node, descriptor),
              std::vector<std::string>{});
}

TYPED_TEST_P(Small_AmplifierContract, EveryParameterIsUnderTestInSomeVoice)
{
    EXPECT_EQ(TestSupport::parameters_nobody_hears(TypeParam::descriptor(), TypeParam::controls()),
              std::vector<std::string>{});
}

TYPED_TEST_P(Small_AmplifierContract, TheLatencyIsOneOversampledRegion)
{
    const std::unique_ptr<SushiDSP::AudioNode> node =
        TypeParam::descriptor().make({48000.0, 256, 1});
    node->prepare({48000.0, 256, 1});

    EXPECT_EQ(node->latency_samples(), SushiDSP::Oversampler8x(256).latency_samples());
}

TYPED_TEST_P(Medium_AmplifierContract, TheDefaultPanelPlaysAQuietNoteAtTheLibrarysLevel)
{
    // Every amplifier turns -12 dBFS at 82 Hz into -6 dBFS; the first 12000 samples settle.
    const std::vector<float> output =
        this->bench_.render({}, SushiDSP::measure::sine_stimulus(82.0, 48000.0, 24000, 0.251189f));

    EXPECT_NEAR(20.0 * std::log10(TestSupport::peak_from(output, 12000)), -6.0, 1.0);
}

TYPED_TEST_P(Medium_AmplifierContract, EveryVoiceSettlesWithoutDirectCurrent)
{
    const std::vector<float> stimulus = TestSupport::three_tones(40, 0.25f);
    for (const TestSupport::Voice& voice : TypeParam::voices())
    {
        const std::vector<float> output = this->bench_.render(voice.settings, stimulus);
        EXPECT_LT(std::fabs(TestSupport::settled_mean(output)), 0.02) << voice.name;
        EXPECT_GT(TestSupport::rms_from(output, 5120), 0.01) << voice.name;
    }
}

TYPED_TEST_P(Medium_AmplifierContract, EveryVoiceStaysFiniteAtBothEndsOfItsKnobs)
{
    const std::vector<float> stimulus = TestSupport::three_tones(20, 1.0f);
    for (const TestSupport::Voice& voice : TypeParam::voices())
    {
        for (const bool to_the_top : {false, true})
        {
            const std::vector<float> output = this->bench_.render(
                this->bench_.with_every_knob(voice.settings, to_the_top), stimulus);
            EXPECT_EQ(TestSupport::non_finite_samples(output), 0u) << voice.name << to_the_top;
        }
    }
}

TYPED_TEST_P(Medium_AmplifierContract, EveryControlIsHeardInItsVoice)
{
    const std::vector<float> stimulus = TestSupport::three_tones(8, 0.1f);
    for (const TestSupport::WorkingControls& group : TypeParam::controls())
    {
        const std::vector<float> at_rest = this->bench_.render(group.voice, stimulus);
        for (const char* const id : group.audible)
        {
            const std::vector<float> moved =
                this->bench_.render(this->bench_.moved_far(group.voice, id), stimulus);
            EXPECT_GT(TestSupport::relative_difference(at_rest, moved), 0.01) << id;
        }
    }
}

TYPED_TEST_P(Medium_AmplifierContract, AControlOfAnotherVoiceIsNotHeard)
{
    const std::vector<float> stimulus = TestSupport::three_tones(12, 0.1f);
    for (const TestSupport::WorkingControls& group : TypeParam::controls())
    {
        EXPECT_EQ(
            this->bench_.render(this->bench_.moved(group.voice, group.silent, false), stimulus),
            this->bench_.render(this->bench_.moved(group.voice, group.silent, true), stimulus))
            << group.audible.front();
    }
}

TYPED_TEST_P(Medium_AmplifierContract, TheLoudestPanelReachesFullScaleAndNeverPassesIt)
{
    const std::vector<float> output = this->bench_.render(
        {{"output", 12.0f}, {"input_trim", 12.0f}}, TestSupport::three_tones(40, 1.0f));

    EXPECT_EQ(TestSupport::peak_from(output, 0), 1.0f);
}

TYPED_TEST_P(Medium_AmplifierContract, ANoteDiesAwayOnceItStops)
{
    // A feedback loop that rings on, or a bias that drifts, holds the output up.
    std::vector<float> stimulus = TestSupport::three_tones(40, 0.5f);
    stimulus.resize(stimulus.size() + 48000, 0.0f);
    for (const bool to_the_top : {false, true})
    {
        const std::vector<float> output =
            this->bench_.render(this->bench_.with_every_knob({}, to_the_top), stimulus);
        EXPECT_LT(TestSupport::peak_from(output, stimulus.size() - 2400), 1.0e-3f) << to_the_top;
    }
}

TYPED_TEST_P(Medium_AmplifierContract, ResetGivesTheFirstRenderAgain)
{
    const std::vector<float> stimulus = TestSupport::three_tones(12, 0.25f);
    const std::unique_ptr<SushiDSP::AudioNode> node = this->bench_.node_with({});
    const std::vector<float> first = SushiDSP::measure::render(*node, stimulus, 48000.0, 256);

    node->reset();

    std::vector<float> again(stimulus.size());
    const float* inputs[1] = {stimulus.data()};
    float* outputs[1] = {again.data()};
    SushiDSP::ProcessContext context{outputs, inputs, 256, 0.0};
    node->process(context);
    EXPECT_EQ(std::vector<float>(again.begin(), again.begin() + 256),
              std::vector<float>(first.begin(), first.begin() + 256));
}

TYPED_TEST_P(Medium_AmplifierContract, TheHostsBlockSizeDoesNotChangeTheSound)
{
    const std::vector<float> stimulus = TestSupport::three_tones(12, 0.25f);

    EXPECT_LT(TestSupport::relative_difference(this->bench_.render({}, stimulus, 256),
                                               this->bench_.render({}, stimulus, 96)),
              1.0e-5);
}

TYPED_TEST_P(Medium_AmplifierContract, ProcessPerformsNoHeapAllocation)
{
    const SushiDSP::NodeDescriptor& descriptor = TypeParam::descriptor();
    const std::unique_ptr<SushiDSP::AudioNode> node = this->bench_.node_with({});
    node->prepare({48000.0, 256, 1});
    const std::vector<float> input = TestSupport::three_tones(1, 0.25f);
    std::vector<float> output(256);
    const float* inputs[1] = {input.data()};
    float* outputs[1] = {output.data()};
    SushiDSP::ProcessContext context{outputs, inputs, 256, 0.0};

    SushiDSP::test::AllocationTrap trap;
    trap.arm();
    for (std::uint16_t block = 0; block < 4 * descriptor.parameter_count; ++block)
    {
        const std::uint16_t index = block % descriptor.parameter_count;
        const SushiDSP::ParameterDescriptor& row = descriptor.parameters[index];
        const float end = block < 2 * descriptor.parameter_count ? row.min : row.max;
        node->set_parameter_for_audio_thread(index, end);
        node->process(context);
    }
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}

REGISTER_TYPED_TEST_SUITE_P(Small_AmplifierContract, EveryParameterReadsBackWhatItWasSetTo,
                            EveryParameterIsUnderTestInSomeVoice, TheLatencyIsOneOversampledRegion);
REGISTER_TYPED_TEST_SUITE_P(Medium_AmplifierContract,
                            TheDefaultPanelPlaysAQuietNoteAtTheLibrarysLevel,
                            EveryVoiceSettlesWithoutDirectCurrent,
                            EveryVoiceStaysFiniteAtBothEndsOfItsKnobs,
                            EveryControlIsHeardInItsVoice, AControlOfAnotherVoiceIsNotHeard,
                            TheLoudestPanelReachesFullScaleAndNeverPassesIt,
                            ANoteDiesAwayOnceItStops, ResetGivesTheFirstRenderAgain,
                            TheHostsBlockSizeDoesNotChangeTheSound,
                            ProcessPerformsNoHeapAllocation);

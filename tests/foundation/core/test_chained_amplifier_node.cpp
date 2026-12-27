/**************************************************************************/
/* test_chained_amplifier_node.cpp                                        */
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
 * @file test_chained_amplifier_node.cpp
 * @brief Tests the node around an amplifier's circuit, with a chain that records what it is asked.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/chained_amplifier_node.hpp>

namespace
{
    /// @brief Holds what the node asked of its chain in one test.
    struct Record
    {
            float input_gain = 0.0f;           ///< The gain load() was given.
            float unload_gain = 0.0f;          ///< The gain unload() was given.
            float limit_gain = 0.0f;           ///< The gain limit() was given; 0 is never asked.
            bool preamp = false;               ///< Whether the preamplifier was to run.
            bool power_amp = false;            ///< Whether the power amplifier was to run.
            std::vector<std::uint32_t> parts;  ///< The frames of every render() call.
            std::vector<std::uint32_t> firsts; ///< The first frame of every render() call.
            std::vector<float> knob;           ///< The knob's value at every render() call.
            int resets = 0;                    ///< How often reset() was called.
            double bench_rate = 0.0;           ///< The rate the bench was opened at.
            std::uint32_t bench_samples = 0;   ///< The samples the bench was opened for.
            double resistor = 0.0;             ///< The one part the circuit asks for.
    };

    /// @brief A chain that copies its input and writes down its calls.
    class RecordingChain
    {
        public:
            /// @brief The stages of this chain run at twice the host's rate.
            static constexpr std::uint32_t K_OVERSAMPLING_FACTOR = 2;

            /// @brief Which halves run.
            struct Halves
            {
                    bool preamp;    ///< The preamplifier.
                    bool power_amp; ///< The power amplifier.
            };

            /// @brief What the node counts its solves from.
            struct Tally
            {
                    std::uint32_t solves = 0;           ///< None are run.
                    std::uint32_t iteration_caps = 0;   ///< None are run.
                    std::uint32_t non_finite_steps = 0; ///< None are run.
                    std::uint32_t worst_iterations = 0; ///< None are run.
            };

            explicit RecordingChain(Record& record) : record_(record)
            {
            }

            void load(const float* input, std::uint32_t frames, float gain, const Halves& halves)
            {
                held_.assign(input, input + frames);
                record_.input_gain = gain;
                record_.preamp = halves.preamp;
                record_.power_amp = halves.power_amp;
            }

            void upsample(std::uint32_t)
            {
            }

            void unload(float* output, std::uint32_t, float gain, const Halves&)
            {
                std::copy(held_.begin(), held_.end(), output);
                record_.unload_gain = gain;
            }

            std::uint32_t limit(float*, std::uint32_t, float gain) const
            {
                record_.limit_gain = gain;
                return 0;
            }

            Tally take_newton_tally() noexcept
            {
                return {};
            }

            void reset()
            {
                ++record_.resets;
            }

            std::uint32_t latency_samples() const
            {
                return 11;
            }

            /// @brief Writes down one part of a block.
            void note(float knob, std::uint32_t first, std::uint32_t frames)
            {
                record_.knob.push_back(knob);
                record_.firsts.push_back(first);
                record_.parts.push_back(frames);
            }

        private:
            Record& record_;
            std::vector<float> held_;
    };

    /// @brief A bench that writes down what the node opens it with.
    class RecordingBench
    {
        public:
            /// @brief The panel as the node names it.
            struct Controls
            {
                    const SushiDSP::ParameterDescriptor* first; ///< The first control.
                    std::size_t count;                          ///< How many there are.
            };

            RecordingBench(const SushiDSP::GearModification& modification, double sample_rate,
                           std::uint32_t max_samples, const Controls&, float)
                : parts_(modification.parts), sample_rate_(sample_rate), max_samples_(max_samples)
            {
            }

            SushiDSP::PartBench& parts()
            {
                return parts_;
            }

            std::vector<SushiDSP::GearSocket> sockets() const
            {
                return {{"send", "Behind the preamp", true}};
            }

            std::shared_ptr<const std::atomic<bool>> stopped() const
            {
                return std::make_shared<std::atomic<bool>>(true);
            }

            double sample_rate() const
            {
                return sample_rate_;
            }

            std::uint32_t max_samples() const
            {
                return max_samples_;
            }

        private:
            SushiDSP::PartBench parts_;
            double sample_rate_;
            std::uint32_t max_samples_;
    };

    /// @brief The circuit of a node with one knob, an input trim and an output.
    class RecordingCircuit
    {
        public:
            using Chain = RecordingChain;
            using Bench = RecordingBench;

            static constexpr float K_LOOP_FULL_SCALE_VOLTS = 5.0f;

            static constexpr std::size_t K_PARAMETER_COUNT = 3, K_INPUT_TRIM = 1, K_OUTPUT = 2;

            /// @brief The zones' names.
            struct Regions
            {
                    static constexpr auto K_GROUP = "Recording";
                    static constexpr auto K_INPUT_ZONE = "recording.input";
                    static constexpr auto K_UPSAMPLE_ZONE = "recording.upsample";
                    static constexpr auto K_LOOP_ZONE = "recording.loop";
                    static constexpr auto K_DOWNSAMPLE_ZONE = "recording.downsample";
                    static constexpr auto K_CLAMP_ZONE = "recording.clamp";
            };

            explicit RecordingCircuit(Record* record = nullptr) : record_(record)
            {
            }

            static const std::array<SushiDSP::ParameterDescriptor, K_PARAMETER_COUNT>& descriptors()
            {
                static constexpr std::array<SushiDSP::ParameterDescriptor, K_PARAMETER_COUNT>
                    K_ROWS{{
                        {"knob", "Knob", 0.0f, 1.0f, 0.5f, SushiDSP::ParamKind::Linear, ""},
                        {"input_trim", "Trim", -24.0f, 24.0f, 0.0f, SushiDSP::ParamKind::Decibel,
                         "dB"},
                        {"output", "Output", -60.0f, 12.0f, 0.0f, SushiDSP::ParamKind::Decibel,
                         "dB"},
                    }};
                return K_ROWS;
            }

            std::unique_ptr<Chain> make_chain(const SushiDSP::PrepareInfo&, Bench& bench) const
            {
                record_->bench_rate = bench.sample_rate();
                record_->bench_samples = bench.max_samples();
                record_->resistor = bench.parts().value("V1A", "plate_resistor", "Plate resistor",
                                                        SushiDSP::PartKind::Resistor, 100000.0);
                return std::make_unique<Chain>(*record_);
            }

            void render(Chain& chain, const float* panel, std::uint32_t first, std::uint32_t frames,
                        const Chain::Halves&) const
            {
                chain.note(panel[0], first, frames);
            }

            float output_unity_gain() const
            {
                return 0.35f;
            }

            const char* type_id() const
            {
                return "test.recording";
            }

        private:
            Record* record_;
    };

    using RecordingNode = SushiDSP::ChainedAmplifierNode<RecordingCircuit>;

    /// @brief Runs one block through a prepared node.
    void run_block(RecordingNode& node, std::uint32_t frames)
    {
        const std::vector<float> input(frames, 0.5f);
        std::vector<float> output(frames);
        const float* inputs[1] = {input.data()};
        float* outputs[1] = {output.data()};
        SushiDSP::ProcessContext context{outputs, inputs, frames, 0.0};
        node.process(context);
    }
} // namespace

TEST(Small_ChainedAmplifierNode, ABlockIsRenderedInPartsOfThirtyTwoFrames)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.prepare({48000.0, 128, 1});

    run_block(node, 80);

    EXPECT_EQ(record.firsts, (std::vector<std::uint32_t>{0, 32, 64}));
    EXPECT_EQ(record.parts, (std::vector<std::uint32_t>{32, 32, 16}));
}

TEST(Small_ChainedAmplifierNode, AMovedKnobGlidesFromPartToPart)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.prepare({48000.0, 128, 1});
    node.set_parameter_for_control_thread("knob", 1.0f);

    run_block(node, 64);

    EXPECT_GT(record.knob[0], 0.5f);
    EXPECT_GT(record.knob[1], record.knob[0]);
    EXPECT_LT(record.knob[1], 1.0f);
}

TEST(Small_ChainedAmplifierNode, TheTrimAndTheOutputReachTheChainAsGains)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.set_parameter_for_control_thread("input_trim", 20.0f);
    node.set_parameter_for_control_thread("output", -20.0f);
    node.prepare({48000.0, 128, 1});

    run_block(node, 32);

    EXPECT_NEAR(record.input_gain, 10.0f, 1.0e-4f);
    EXPECT_NEAR(record.limit_gain, 0.1f, 1.0e-6f);
    EXPECT_EQ(record.unload_gain, 0.35f);
}

TEST(Small_ChainedAmplifierNode, EachSectionRunsItsHalves)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.prepare({48000.0, 128, 1});

    node.set_section(SushiDSP::AmplifierSection::Preamp);
    run_block(node, 32);
    EXPECT_TRUE(record.preamp);
    EXPECT_FALSE(record.power_amp);

    node.set_section(SushiDSP::AmplifierSection::PowerAmp);
    run_block(node, 32);
    EXPECT_FALSE(record.preamp);
    EXPECT_TRUE(record.power_amp);
}

TEST(Small_ChainedAmplifierNode, APreamplifierAloneIsNotHeldInsideTheConvertersRange)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.prepare({48000.0, 128, 1});
    node.set_section(SushiDSP::AmplifierSection::Preamp);

    run_block(node, 32);

    EXPECT_EQ(record.limit_gain, 0.0f);
}

TEST(Small_ChainedAmplifierNode, TheLatencyIsTheChainsOnceItIsBuilt)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    EXPECT_EQ(node.latency_samples(), 0u);

    node.prepare({48000.0, 128, 1});

    EXPECT_EQ(node.latency_samples(), 11u);
}

TEST(Small_ChainedAmplifierNode, ResetReturnsTheChainToRest)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.prepare({48000.0, 128, 1});

    node.reset();

    EXPECT_EQ(record.resets, 1);
}

TEST(Small_ChainedAmplifierNode, AParameterReadsBackWhatWasWritten)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};

    node.set_parameter_for_audio_thread(0, 0.75f);

    EXPECT_EQ(node.get_parameter("knob"), 0.75f);
}

TEST(Small_ChainedAmplifierNode, TheBenchIsOpenedForTheRateAndTheBlockOfTheStages)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.prepare({48000.0, 128, 1});

    EXPECT_EQ(record.bench_rate, 96000.0);
    EXPECT_EQ(record.bench_samples, 256u);
}

TEST(Small_ChainedAmplifierNode, AChangedPartReachesTheCircuit)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.modify({{{"v1a.plate_resistor", 2.0f}}, {}});
    node.prepare({48000.0, 128, 1});

    EXPECT_EQ(record.resistor, 200000.0);
}

TEST(Small_ChainedAmplifierNode, TheNodeKeepsWhatItsBenchNoted)
{
    Record record;
    RecordingNode node{RecordingCircuit(&record)};
    node.prepare({48000.0, 128, 1});

    ASSERT_EQ(node.parts().size(), 1u);
    EXPECT_EQ(node.parts()[0].id, "v1a.plate_resistor");
    ASSERT_EQ(node.sockets().size(), 1u);
    EXPECT_EQ(node.sockets()[0].id, "send");
    EXPECT_TRUE(node.has_stopped_program());
}

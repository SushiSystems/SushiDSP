/**************************************************************************/
/* bake_check.cpp                                                         */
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
 * @file bake_check.cpp
 * @brief Implements the test a piece of gear passes before it is handed on.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_package/bake_check.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/modifiable_gear.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr std::uint32_t K_BLOCK = 256;
        constexpr double K_LISTENED_RATE = 48000.0;
        constexpr double K_SECONDS = 0.25;

        /// @brief Louder than this is an output that runs away, in full scales.
        constexpr float K_RUNAWAY = 1000.0f;

        /// @brief Quieter than this is silence, RMS in dBFS.
        constexpr float K_SILENCE_DB = -90.0f;

        /// @brief Where the knobs stand for one render.
        enum class KnobStand
        {
            Start,
            Bottom,
            Top
        };

        /// @brief Returns a string at 110 Hz: eight partials, each dying sooner than the last.
        std::vector<float> plucked_string(double sample_rate)
        {
            std::vector<float> samples(static_cast<std::size_t>(K_SECONDS * sample_rate));
            for (std::size_t index = 0; index < samples.size(); ++index)
            {
                const double time = static_cast<double>(index) / sample_rate;
                double sum = 0.0;
                for (int partial = 1; partial <= 8; ++partial)
                {
                    sum += std::sin(2.0 * 3.14159265358979323846 * 110.0 * partial * time) *
                           std::exp(-3.0 * partial * time) / partial;
                }
                samples[index] = static_cast<float>(0.2 * sum);
            }
            return samples;
        }

        /// @brief Sets every knob of a node.
        void set_knobs(AudioNode& node, const NodeDescriptor& product,
                       const std::map<std::string, float>& knobs, KnobStand stand)
        {
            for (std::uint16_t index = 0; index < product.parameter_count; ++index)
            {
                const ParameterDescriptor& row = product.parameters[index];
                const auto start = knobs.find(row.id);
                if (stand != KnobStand::Start)
                {
                    node.set_parameter_for_control_thread(
                        row.id, stand == KnobStand::Bottom ? row.min : row.max);
                }
                else if (start != knobs.end())
                {
                    node.set_parameter_for_control_thread(row.id, start->second);
                }
            }
        }

        /// @brief One render, and what it showed.
        struct Take
        {
                BakeVerdict verdict = BakeVerdict::Passed; ///< What went wrong.
                float loudness_db = 0.0f;                  ///< The level, RMS in dBFS.
                float load = 0.0f;                         ///< Computed time over played time.
        };

        /// @brief Plays the string through a prepared node, in place.
        void play(AudioNode& node, std::vector<float>& samples)
        {
            for (std::size_t first = 0; first < samples.size(); first += K_BLOCK)
            {
                const float* const inputs[] = {samples.data() + first};
                float* const outputs[] = {samples.data() + first};
                ProcessContext context{};
                context.inputs = inputs;
                context.outputs = outputs;
                context.frames = static_cast<std::uint32_t>(
                    std::min<std::size_t>(K_BLOCK, samples.size() - first));
                node.process(context);
            }
        }

        /// @brief Builds the gear at one rate and plays it once.
        Take render(const NodeDescriptor& product, const GearModification& modification,
                    const std::map<std::string, float>& knobs, double sample_rate, KnobStand stand)
        {
            const PrepareInfo info{sample_rate, K_BLOCK, 1};
            const std::unique_ptr<AudioNode> node = product.make(info);
            auto* const gear = dynamic_cast<ModifiableGear*>(node.get());
            try
            {
                if (gear != nullptr)
                {
                    gear->modify(modification);
                }
                set_knobs(*node, product, knobs, stand);
                node->prepare(info);
            }
            catch (const std::exception&)
            {
                // A node says that a circuit has no solution by throwing out of prepare().
                return {BakeVerdict::NotPrepared, 0.0f, 0.0f};
            }

            std::vector<float> samples = plucked_string(sample_rate);
            const auto began = std::chrono::steady_clock::now();
            play(*node, samples);
            const std::chrono::duration<double> took = std::chrono::steady_clock::now() - began;

            Take take;
            take.load = static_cast<float>(took.count() / K_SECONDS);
            double energy = 0.0;
            for (const float sample : samples)
            {
                energy += static_cast<double>(sample) * sample;
            }
            take.loudness_db = static_cast<float>(
                10.0 * std::log10(energy / static_cast<double>(samples.size()) + 1.0e-20));
            const bool is_sound =
                std::all_of(samples.begin(), samples.end(),
                            [](float sample)
                            {
                                return std::isfinite(sample) && std::fabs(sample) < K_RUNAWAY;
                            });
            if (gear != nullptr && gear->has_stopped_program())
            {
                take.verdict = BakeVerdict::StoppedProgram;
            }
            else if (!is_sound)
            {
                take.verdict = BakeVerdict::NotFinite;
            }
            else if (stand == KnobStand::Start && take.loudness_db < K_SILENCE_DB)
            {
                take.verdict = BakeVerdict::Silent;
            }
            else if (sample_rate == K_LISTENED_RATE && take.load >= 1.0f)
            {
                take.verdict = BakeVerdict::TooSlow;
            }
            return take;
        }
    } // namespace

    BakeReport check_gear(const NodeDescriptor& product, const GearModification& modification,
                          const std::map<std::string, float>& knobs)
    {
        BakeReport report;
        for (const double sample_rate : {K_LISTENED_RATE, 44100.0, 96000.0})
        {
            for (const KnobStand stand : {KnobStand::Start, KnobStand::Bottom, KnobStand::Top})
            {
                const Take take = render(product, modification, knobs, sample_rate, stand);
                if (sample_rate == K_LISTENED_RATE)
                {
                    report.loudness_db =
                        stand == KnobStand::Start ? take.loudness_db : report.loudness_db;
                    report.load = std::max(report.load, take.load);
                }
                if (take.verdict != BakeVerdict::Passed)
                {
                    report.verdict = take.verdict;
                    report.sample_rate = sample_rate;
                    return report;
                }
            }
        }
        return report;
    }

    const char* message_of(BakeVerdict verdict)
    {
        switch (verdict)
        {
        case BakeVerdict::Passed:
            return "The gear plays at every rate and at both ends of its knobs.";
        case BakeVerdict::NotPrepared:
            return "A circuit with these parts has no solution. Move the last part back.";
        case BakeVerdict::NotFinite:
            return "The output runs away. Look for a feedback path that is too strong.";
        case BakeVerdict::StoppedProgram:
            return "Your code broke off, or handed out something that is not a number.";
        case BakeVerdict::Silent:
            return "Nothing is heard where the knobs start.";
        case BakeVerdict::TooSlow:
            break;
        }
        return "The gear takes longer to compute than to play.";
    }
} // namespace SushiDSP

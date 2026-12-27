/**************************************************************************/
/* amplifier_bench.hpp                                                    */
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
 * @file amplifier_bench.hpp
 * @brief Renders an amplifier of the catalogue at one panel and reads levels off the result.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/looped_amplifier.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

namespace TestSupport
{
    /// @brief Holds one control and where it stands.
    struct Setting
    {
            const char* id; ///< Holds the parameter.
            float value;    ///< Holds its value, in the descriptor's units.
    };

    /// @brief Renders one amplifier of the catalogue at one panel.
    class AmplifierBench
    {
        public:
            static constexpr double K_RATE = 48000.0;
            static constexpr std::uint32_t K_BLOCK = 256;

            explicit AmplifierBench(const SushiDSP::NodeDescriptor& descriptor)
                : descriptor_(descriptor)
            {
            }

            /// @brief Returns a node with a panel set and not yet prepared.
            [[nodiscard]] std::unique_ptr<SushiDSP::AudioNode>
            node_with(const std::vector<Setting>& panel) const
            {
                std::unique_ptr<SushiDSP::AudioNode> node = descriptor_.make({K_RATE, K_BLOCK, 1});
                for (const Setting& setting : panel)
                {
                    node->set_parameter_for_control_thread(setting.id, setting.value);
                }
                return node;
            }

            /// @brief Returns what a panel makes of a stimulus.
            [[nodiscard]] std::vector<float> render(const std::vector<Setting>& panel,
                                                    const std::vector<float>& stimulus,
                                                    std::uint32_t block = K_BLOCK) const
            {
                return SushiDSP::measure::render(*node_with(panel), stimulus, K_RATE, block);
            }

            /// @brief Returns a panel with controls moved to one end of their ranges.
            [[nodiscard]] std::vector<Setting> moved(std::vector<Setting> panel,
                                                     const std::vector<const char*>& ids,
                                                     bool to_the_top) const
            {
                for (const char* id : ids)
                {
                    const SushiDSP::ParameterDescriptor& row = row_of(id);
                    panel.push_back({id, to_the_top ? row.max : row.min});
                }
                return panel;
            }

            /// @brief Returns a panel with one control at the end of its range its default is
            /// farther from.
            [[nodiscard]] std::vector<Setting> moved_far(const std::vector<Setting>& panel,
                                                         const char* id) const
            {
                const SushiDSP::ParameterDescriptor& row = row_of(id);
                return moved(panel, {id}, row.default_value < 0.5f * (row.min + row.max));
            }

            /// @brief Returns a panel with every knob between 0 and 1 at one end of its travel.
            [[nodiscard]] std::vector<Setting> with_every_knob(const std::vector<Setting>& voice,
                                                               bool to_the_top) const
            {
                std::vector<const char*> knobs;
                for (std::uint16_t index = 0; index < descriptor_.parameter_count; ++index)
                {
                    const SushiDSP::ParameterDescriptor& row = descriptor_.parameters[index];
                    if (row.kind == SushiDSP::ParamKind::Linear)
                    {
                        knobs.push_back(row.id);
                    }
                }
                return moved(voice, knobs, to_the_top);
            }

        private:
            /// @brief Returns the row of one parameter; the first when none has the id.
            [[nodiscard]] const SushiDSP::ParameterDescriptor& row_of(const std::string& id) const
            {
                const SushiDSP::ParameterDescriptor* const end =
                    descriptor_.parameters + descriptor_.parameter_count;
                const SushiDSP::ParameterDescriptor* const found =
                    std::find_if(descriptor_.parameters, end,
                                 [&id](const SushiDSP::ParameterDescriptor& row)
                                 {
                                     return id == row.id;
                                 });
                EXPECT_NE(found, end) << id;
                return found == end ? *descriptor_.parameters : *found;
            }

            /// @brief The amplifier.
            const SushiDSP::NodeDescriptor& descriptor_;
    };

    /// @brief Returns 187.5 Hz, 1.5 kHz and 6 kHz together: one period to a block of 256.
    inline std::vector<float> three_tones(std::size_t blocks, float peak)
    {
        const std::size_t length = blocks * AmplifierBench::K_BLOCK;
        std::vector<float> sum =
            SushiDSP::measure::sine_stimulus(187.5, AmplifierBench::K_RATE, length, 0.5f * peak);
        const std::vector<float> middle =
            SushiDSP::measure::sine_stimulus(1500.0, AmplifierBench::K_RATE, length, 0.3f * peak);
        const std::vector<float> treble =
            SushiDSP::measure::sine_stimulus(6000.0, AmplifierBench::K_RATE, length, 0.2f * peak);
        for (std::size_t n = 0; n < length; ++n)
        {
            sum[n] += middle[n] + treble[n];
        }
        return sum;
    }

    /// @brief Returns the root of the mean square of what follows the first @p skip samples.
    inline double rms_from(const std::vector<float>& samples, std::size_t skip)
    {
        double sum = 0.0;
        for (std::size_t n = skip; n < samples.size(); ++n)
        {
            sum += static_cast<double>(samples[n]) * samples[n];
        }
        return std::sqrt(sum / static_cast<double>(samples.size() - skip));
    }

    /// @brief Returns how far one render stands from another, as a share of the louder one.
    inline double relative_difference(const std::vector<float>& one,
                                      const std::vector<float>& other)
    {
        std::vector<float> difference(one.size());
        std::transform(one.begin(), one.end(), other.begin(), difference.begin(),
                       [](float a, float b)
                       {
                           return a - b;
                       });
        const double louder = std::max(rms_from(one, 0), rms_from(other, 0));
        return louder > 0.0 ? rms_from(difference, 0) / louder : 0.0;
    }

    /// @brief Returns the largest magnitude that follows the first @p skip samples.
    inline float peak_from(const std::vector<float>& samples, std::size_t skip)
    {
        float peak = 0.0f;
        for (std::size_t n = skip; n < samples.size(); ++n)
        {
            peak = std::max(peak, std::fabs(samples[n]));
        }
        return peak;
    }

    /// @brief Counts the samples that are not a finite number.
    inline std::size_t non_finite_samples(const std::vector<float>& samples)
    {
        return static_cast<std::size_t>(std::count_if(samples.begin(), samples.end(),
                                                      [](float sample)
                                                      {
                                                          return !std::isfinite(sample);
                                                      }));
    }

    /// @brief Returns the mean of the last ten blocks, over whole periods of three_tones().
    inline double settled_mean(const std::vector<float>& samples)
    {
        const std::size_t window = 10 * AmplifierBench::K_BLOCK;
        double sum = 0.0;
        for (std::size_t n = samples.size() - window; n < samples.size(); ++n)
        {
            sum += samples[n];
        }
        return sum / static_cast<double>(window);
    }

    /// @brief Returns the sine and the cosine a signal holds at one frequency.
    /// @pre What follows the first @p skip samples is a whole number of periods.
    inline std::complex<double> phasor(const std::vector<float>& samples, std::size_t skip,
                                       double frequency_hz)
    {
        constexpr double K_TWO_PI = 6.283185307179586;
        std::complex<double> sum = 0.0;
        for (std::size_t n = skip; n < samples.size(); ++n)
        {
            const double angle =
                K_TWO_PI * frequency_hz * static_cast<double>(n) / AmplifierBench::K_RATE;
            sum += static_cast<double>(samples[n]) * std::polar(1.0, angle);
        }
        return 2.0 * sum / static_cast<double>(samples.size() - skip);
    }

    /// @brief Holds the frequencies a preamplifier's gain is read at, each a multiple of 50 Hz.
    inline constexpr std::array<double, 5> K_GAIN_FREQUENCIES_HZ{100.0, 250.0, 1000.0, 3000.0,
                                                                 6000.0};

    /// @brief Returns the gain from the input to the effects loop's send at each of
    /// K_GAIN_FREQUENCIES_HZ, in decibels, all sounding at once 100 dB below any stage's clipping.
    inline std::array<double, 5> send_gains_db(const AmplifierBench& bench,
                                               const std::vector<Setting>& panel)
    {
        constexpr float K_PEAK = 1.0e-6f;
        constexpr std::size_t K_SETTLED = 24000;
        std::vector<float> stimulus(K_SETTLED + 4800);
        for (const double frequency : K_GAIN_FREQUENCIES_HZ)
        {
            const std::vector<float> tone = SushiDSP::measure::sine_stimulus(
                frequency, AmplifierBench::K_RATE, stimulus.size(), K_PEAK);
            std::transform(stimulus.begin(), stimulus.end(), tone.begin(), stimulus.begin(),
                           std::plus<float>());
        }
        const std::unique_ptr<SushiDSP::AudioNode> node = bench.node_with(panel);
        dynamic_cast<SushiDSP::LoopedAmplifier&>(*node).set_section(
            SushiDSP::AmplifierSection::Preamp);
        const std::vector<float> send = SushiDSP::measure::render(
            *node, stimulus, AmplifierBench::K_RATE, AmplifierBench::K_BLOCK);

        std::array<double, 5> gains{};
        std::transform(K_GAIN_FREQUENCIES_HZ.begin(), K_GAIN_FREQUENCIES_HZ.end(), gains.begin(),
                       [&send](double frequency)
                       {
                           return 20.0 *
                                  std::log10(std::abs(phasor(send, K_SETTLED, frequency)) / K_PEAK);
                       });
        return gains;
    }

    /// @brief Holds a panel and the gains nodal analysis of the whole preamplifier gives it.
    struct SchematicGains
    {
            const char* name;              ///< Holds the name a failure is reported under.
            std::vector<Setting> panel;    ///< Holds the controls off their defaults.
            std::array<double, 5> gain_db; ///< Holds the gain at each K_GAIN_FREQUENCIES_HZ.
    };

    /// @brief Expects a preamplifier to amplify what its schematic gives, within 0.75 dB: each
    /// network is solved with the next grid as its load, but not with what lies behind that grid.
    /// @param level_db How far the amplifier stands above its schematic, alike for every row.
    inline void expect_schematic_gains(const AmplifierBench& bench,
                                       const std::vector<SchematicGains>& rows,
                                       double level_db = 0.0)
    {
        constexpr double K_BAND_DB = 0.75;
        for (const SchematicGains& row : rows)
        {
            const std::array<double, 5> gains = send_gains_db(bench, row.panel);
            for (std::size_t index = 0; index < gains.size(); ++index)
            {
                EXPECT_NEAR(gains[index], row.gain_db[index] + level_db, K_BAND_DB)
                    << row.name << " at " << K_GAIN_FREQUENCIES_HZ[index] << " Hz";
            }
        }
    }

    /// @brief Returns what a 187.5 Hz sine leaves beside itself under a panel, in percent of it.
    inline double distortion_percent(const AmplifierBench& bench, const std::vector<Setting>& panel,
                                     float peak)
    {
        constexpr double K_FREQUENCY_HZ = 187.5;
        constexpr std::size_t K_SETTLED = 8192;
        const std::vector<float> output = bench.render(
            panel, SushiDSP::measure::sine_stimulus(K_FREQUENCY_HZ, AmplifierBench::K_RATE,
                                                    K_SETTLED + 4096, peak));
        const double fundamental = std::norm(phasor(output, K_SETTLED, K_FREQUENCY_HZ)) / 2.0;
        const double mean = std::real(phasor(output, K_SETTLED, 0.0)) / 2.0;
        const double total = std::pow(rms_from(output, K_SETTLED), 2.0);
        return 100.0 * std::sqrt(std::max(total - fundamental - mean * mean, 0.0) / fundamental);
    }
} // namespace TestSupport

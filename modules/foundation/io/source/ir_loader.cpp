/**************************************************************************/
/* ir_loader.cpp                                                          */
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
 * @file ir_loader.cpp
 * @brief Implements the loading and conditioning of cabinet impulse responses.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/io/ir_loader.hpp>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include <SushiDSP/foundation/io/io_log_category.hpp>
#include <SushiDSP/foundation/io/response_conditioning.hpp>
#include <SushiDSP/foundation/io/wav_file.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/foundation/math/sinc_resampler.hpp>

namespace SushiDSP
{
    Ir IrLoader::load(const std::string& path, double target_sample_rate,
                      const IrLoadOptions& options)
    {
        double source_rate = 0.0;
        auto samples = WavFile::load_mono(path, &source_rate);
        return prepare(std::move(samples), source_rate, target_sample_rate, options);
    }

    Ir IrLoader::prepare(std::vector<float> samples, double source_rate, double target_sample_rate,
                         const IrLoadOptions& options)
    {
        if (source_rate <= 0.0 || target_sample_rate <= 0.0)
        {
            throw std::invalid_argument("IrLoader::prepare: sample rates must be positive");
        }

        if (std::abs(source_rate - target_sample_rate) > 1e-6)
        {
            SD_LOG_INFO(K_IO_LOG_CATEGORY, "impulse response resampled from {} Hz to {} Hz",
                        source_rate, target_sample_rate);
            samples = SincResampler::resample(samples, source_rate, target_sample_rate);
        }

        const auto max_length = static_cast<std::size_t>(
            static_cast<double>(options.max_length_ms) * target_sample_rate / 1000.0);
        if (max_length > 0 && samples.size() > max_length)
        {
            SD_LOG_WARN(K_IO_LOG_CATEGORY,
                        "impulse response of {} ms is longer than the limit of {} ms; the tail is "
                        "cut",
                        1000.0 * static_cast<double>(samples.size()) / target_sample_rate,
                        options.max_length_ms);
            samples.resize(max_length);
        }

        fade_out(samples, static_cast<std::size_t>(static_cast<double>(options.fade_ms) *
                                                   target_sample_rate / 1000.0));

        if (options.normalise)
        {
            const double gain = band_level_gain(
                samples, target_sample_rate, options.normalise_low_hz, options.normalise_high_hz);
            for (float& sample : samples)
            {
                sample = static_cast<float>(sample * gain);
            }
        }

        return Ir{std::move(samples), target_sample_rate};
    }
} // namespace SushiDSP

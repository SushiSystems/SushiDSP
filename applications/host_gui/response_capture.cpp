/**************************************************************************/
/* response_capture.cpp                                                   */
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
 * @file response_capture.cpp
 * @brief Implements the way from recorded files of a test tone to files of impulse responses.
 * @author Mustafa Garip
 */

#include "response_capture.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <memory>

namespace
{
    constexpr double K_LEAST_SIGNAL_TO_NOISE_DB = 40.0;

    /// @brief Copies one channel of a take.
    std::vector<float> channel_of(const SushiDSP::Take& take, std::size_t channel)
    {
        const float* const samples = take.channel(channel);
        return {samples, samples + take.frames()};
    }

    /// @brief Holds where one recorded channel came from.
    struct Source
    {
            std::size_t row = 0; ///< Holds its place among the rows.
            std::string path;    ///< Holds its file.
            std::string suffix;  ///< Tells it from the file's other channels.
    };

    /// @brief Returns a number with one decimal.
    std::string number(double value)
    {
        char text[32];
        std::snprintf(text, sizeof(text), "%.1f", value);
        return text;
    }
} // namespace

std::string describe(const SushiDSP::RecordingReport& report)
{
    switch (report.status)
    {
    case SushiDSP::RecordingStatus::Usable:
        break;
    case SushiDSP::RecordingStatus::OtherSampleRate:
        return "Its sample rate is not the tone's.";
    case SushiDSP::RecordingStatus::TooShort:
        return "It ends before the tone does. Record until the last chirp is over.";
    case SushiDSP::RecordingStatus::Silent:
        return "It is silent.";
    case SushiDSP::RecordingStatus::MarkerNotFound:
        return "The tone is not in it.";
    }
    std::string line = report.drift_ppm.has_value() ? "Drift " + number(*report.drift_ppm) + " ppm"
                                                    : std::string("Drift unknown");
    if (report.signal_to_noise_db.has_value())
    {
        line += ", " + number(*report.signal_to_noise_db) + " dB over the noise";
        line += *report.signal_to_noise_db < K_LEAST_SIGNAL_TO_NOISE_DB ? " (noisy)" : "";
    }
    if (report.full_scale_samples > 0)
    {
        line += ", clipped: lower the input";
    }
    if (report.is_tail_cut)
    {
        line += ", still ringing at the end: use a longer tail";
    }
    return line;
}

bool is_doubtful(const SushiDSP::RecordingReport& report)
{
    return report.full_scale_samples > 0 || report.is_tail_cut ||
           report.signal_to_noise_db.value_or(K_LEAST_SIGNAL_TO_NOISE_DB) <
               K_LEAST_SIGNAL_TO_NOISE_DB;
}

ResponseCapture::ResponseCapture(SushiDSP::host::AudioFiles& files) : files_(files)
{
}

std::string ResponseCapture::write(const std::string& path, const std::vector<float>& samples,
                                   double sample_rate, SushiDSP::WavWriter::Format format)
{
    try
    {
        const std::unique_ptr<SushiDSP::AudioFileWriter> file =
            files_.writer_opener(format)(path, sample_rate, 1u);
        const float* const channels[1] = {samples.data()};
        file->append(channels, static_cast<std::uint32_t>(samples.size()));
        file->close();
        return {};
    }
    catch (const std::exception& error)
    {
        return error.what();
    }
}

std::string ResponseCapture::write_tone(const SushiDSP::SweepDesign& design,
                                        const std::string& path)
{
    files_.allow(path);
    const SushiDSP::TestTone tone = SushiDSP::make_test_tone(design);
    return write(path, tone.samples, tone.sample_rate, SushiDSP::WavWriter::Format::Pcm24);
}

std::string ResponseCapture::place_beside(const std::string& recording,
                                          const std::string& suffix) const
{
    const std::filesystem::path source = std::filesystem::u8path(recording);
    const std::string stem =
        (source.parent_path() / source.stem()).generic_u8string() + suffix + " IR";
    std::string path = stem + ".wav";
    for (int number = 2; files_.exists(path); ++number)
    {
        path = stem + " " + std::to_string(number) + ".wav";
    }
    return path;
}

CaptureResult ResponseCapture::run(const std::string& tone_path,
                                   const std::vector<std::string>& recordings,
                                   const SushiDSP::ResponseFormat& format)
{
    files_.allow(tone_path);
    for (const std::string& path : recordings)
    {
        files_.allow(path);
    }
    CaptureResult result;
    SushiDSP::TestTone tone;
    try
    {
        const SushiDSP::Take take = files_.read(tone_path);
        tone = SushiDSP::read_test_tone(channel_of(take, 0), take.sample_rate());
    }
    catch (const std::exception& error)
    {
        result.refusal = std::string("The test tone cannot be read: ") + error.what();
        return result;
    }
    if (tone.sweep_length == 0)
    {
        result.refusal = "The test tone is silent.";
        return result;
    }

    std::vector<SushiDSP::Recording> sounds;
    std::vector<Source> sources;
    for (const std::string& path : recordings)
    {
        const std::string name = std::filesystem::u8path(path).filename().u8string();
        try
        {
            const SushiDSP::Take take = files_.read(path);
            for (std::size_t channel = 0; channel < take.channels(); ++channel)
            {
                const std::string suffix =
                    take.channels() > 1 ? " ch " + std::to_string(channel + 1) : std::string();
                sounds.push_back({channel_of(take, channel), take.sample_rate()});
                sources.push_back({result.rows.size(), path, suffix});
                result.rows.push_back({name + suffix, {}, {}, false});
            }
        }
        catch (const std::exception& error)
        {
            result.rows.push_back({name, error.what(), {}, false});
        }
    }

    const std::vector<SushiDSP::CapturedResponse> captured =
        SushiDSP::capture_responses(tone, sounds, format);
    const SushiDSP::WavWriter::Format encoding = format.mode == SushiDSP::ResponseMode::Ready
                                                     ? SushiDSP::WavWriter::Format::Pcm24
                                                     : SushiDSP::WavWriter::Format::Float32;
    for (std::size_t index = 0; index < captured.size(); ++index)
    {
        const Source& source = sources[index];
        CaptureRow& row = result.rows[source.row];
        row.line = describe(captured[index].report);
        if (!captured[index].response.has_value())
        {
            continue;
        }
        const SushiDSP::Ir& response = *captured[index].response;
        const std::string path = place_beside(source.path, source.suffix);
        const std::string refusal = write(path, response.samples, response.sample_rate, encoding);
        row.is_doubtful = is_doubtful(captured[index].report);
        row.line = refusal.empty() ? row.line : refusal;
        row.written = refusal.empty() ? path : std::string();
    }
    return result;
}

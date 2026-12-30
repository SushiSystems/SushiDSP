/**************************************************************************/
/* captured_response.cpp                                                  */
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
 * @file captured_response.cpp
 * @brief Implements the way from recordings of a test tone to impulse responses.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/deconvolution/captured_response.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include <SushiDSP/foundation/deconvolution/deconvolution_log_category.hpp>
#include <SushiDSP/foundation/deconvolution/deconvolver.hpp>
#include <SushiDSP/foundation/log/log.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr double K_TAKE_SECONDS = 0.02;

        /// @brief Holds the recordings that were made at once.
        struct Take
        {
                double arrival = 0.0;                    ///< Holds where its first sound arrives.
                std::vector<std::size_t> members;        ///< Holds their places among the results.
                std::vector<MeasuredResponse> responses; ///< Holds their responses.
        };

        const char* reason_of(RecordingStatus status)
        {
            switch (status)
            {
            case RecordingStatus::Usable:
                return "it is usable";
            case RecordingStatus::OtherSampleRate:
                return "its sample rate is not the tone's";
            case RecordingStatus::TooShort:
                return "it ends before the tone does";
            case RecordingStatus::Silent:
                return "it is silent";
            case RecordingStatus::MarkerNotFound:
                return "the tone is not in it";
            }
            return "its status is unknown";
        }

        /// @brief Puts a response into the take it arrives with, or into one of its own.
        void put_into_take(std::vector<Take>& takes, std::size_t member, MeasuredResponse response,
                           double sample_rate)
        {
            const double arrival =
                static_cast<double>(response.position + arrival_of(response.samples, sample_rate));
            const auto take = std::find_if(takes.begin(), takes.end(),
                                           [arrival, sample_rate](const Take& other)
                                           {
                                               return std::abs(other.arrival - arrival) <=
                                                      K_TAKE_SECONDS * sample_rate;
                                           });
            Take& home = take != takes.end() ? *take : takes.emplace_back(Take{arrival, {}, {}});
            home.members.push_back(member);
            home.responses.push_back(std::move(response));
        }
    } // namespace

    std::vector<CapturedResponse> capture_responses(const TestTone& tone,
                                                    const std::vector<Recording>& recordings,
                                                    const ResponseFormat& format)
    {
        std::vector<CapturedResponse> results(recordings.size());
        if (tone.sweep_length == 0)
        {
            SD_LOG_WARN(K_DECONVOLUTION_LOG_CATEGORY,
                        "the test tone is silent; no response is made from {} recordings",
                        recordings.size());
            for (CapturedResponse& result : results)
            {
                result.report.status = RecordingStatus::MarkerNotFound;
            }
            return results;
        }

        std::vector<AlignedRecording> aligned;
        aligned.reserve(recordings.size());
        std::size_t longest = 0;
        for (std::size_t index = 0; index < recordings.size(); ++index)
        {
            aligned.push_back(align_recording(recordings[index], tone));
            results[index].report = aligned.back().report;
            longest = std::max(longest, aligned.back().samples.size());
            if (aligned.back().report.status != RecordingStatus::Usable)
            {
                SD_LOG_WARN(K_DECONVOLUTION_LOG_CATEGORY,
                            "recording {} of {} gives no response: {}", index + 1,
                            recordings.size(), reason_of(aligned.back().report.status));
            }
        }
        if (longest == 0)
        {
            return results;
        }

        const auto begin = tone.samples.begin() + static_cast<std::ptrdiff_t>(tone.sweep_begin);
        const Deconvolver deconvolver(
            std::vector<float>(begin, begin + static_cast<std::ptrdiff_t>(tone.sweep_length)),
            longest);
        std::vector<Take> takes;
        for (std::size_t index = 0; index < aligned.size(); ++index)
        {
            const std::vector<float>& samples = aligned[index].samples;
            if (!samples.empty())
            {
                put_into_take(takes, index,
                              {deconvolver.respond(samples, samples.size() - tone.sweep_length),
                               aligned[index].position},
                              tone.sample_rate);
            }
        }
        for (const Take& take : takes)
        {
            std::vector<Ir> finished = finish_responses(take.responses, tone.sample_rate, format);
            for (std::size_t n = 0; n < finished.size(); ++n)
            {
                results[take.members[n]].response = std::move(finished[n]);
            }
        }
        return results;
    }
} // namespace SushiDSP

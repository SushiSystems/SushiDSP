/**************************************************************************/
/* captured_response.hpp                                                  */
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
 * @file captured_response.hpp
 * @brief Declares the way from recordings of a test tone to impulse responses.
 * @author Mustafa Garip
 * @see docs/design/SUSHIDSP/DECONVOLVER.md
 */

#pragma once

#include <optional>
#include <vector>

#include <SushiDSP/foundation/deconvolution/recording_alignment.hpp>
#include <SushiDSP/foundation/deconvolution/response_finish.hpp>
#include <SushiDSP/foundation/deconvolution/test_tone.hpp>
#include <SushiDSP/foundation/io/ir.hpp>

namespace SushiDSP
{
    /// @brief Holds what became of one recording.
    struct CapturedResponse
    {
            RecordingReport report;     ///< Holds what was found in the recording.
            std::optional<Ir> response; ///< Holds the response of a usable one.
    };

    /// @brief Makes an impulse response from each recording of a tone. Recordings whose sound
    /// arrives within 20 ms of each other are one take: they are trimmed by one amount and levelled
    /// by one gain. Allocates and takes its time, so it stays off the audio thread.
    /// @return One result for each recording, in the same order.
    std::vector<CapturedResponse> capture_responses(const TestTone& tone,
                                                    const std::vector<Recording>& recordings,
                                                    const ResponseFormat& format = {});
} // namespace SushiDSP

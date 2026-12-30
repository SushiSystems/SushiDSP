/**************************************************************************/
/* response_capture.hpp                                                   */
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
 * @file response_capture.hpp
 * @brief Declares the way from recorded files of a test tone to files of impulse responses.
 * @author Mustafa Garip
 */

#pragma once

#include <string>
#include <vector>

#include <SushiDSP/foundation/deconvolution/captured_response.hpp>
#include <SushiDSP/foundation/deconvolution/test_tone.hpp>

#include "audio_files.hpp"

/// @brief Holds what became of one channel of one recorded file.
struct CaptureRow
{
        std::string name;         ///< Names the recording.
        std::string line;         ///< Says what was found in it.
        std::string written;      ///< Holds the path of its response, or "" when there is none.
        bool is_doubtful = false; ///< Marks a response made in spite of a fault.
};

/// @brief Holds what became of a whole run.
struct CaptureResult
{
        std::string refusal;          ///< Says why nothing was tried, or "".
        std::vector<CaptureRow> rows; ///< Holds one row for each channel of each file.
};

/// @brief Says in a line what was found in a recording.
std::string describe(const SushiDSP::RecordingReport& report);

/// @brief Reports whether a response was made from a recording with a fault.
bool is_doubtful(const SushiDSP::RecordingReport& report);

/// @brief Writes test tones and makes responses from the files they were recorded into. One call at
/// a time, and never on the audio thread.
class ResponseCapture
{
    public:
        /// @param files Reads and writes the files; it outlives the capture.
        explicit ResponseCapture(SushiDSP::host::AudioFiles& files);

        /// @brief Writes a test tone as a 24-bit file.
        /// @return Why it could not be written, or "".
        std::string write_tone(const SushiDSP::SweepDesign& design, const std::string& path);

        /// @brief Makes a response from every channel of every recording and writes each beside its
        /// recording: 24 bits when it is ready, 32-bit float when it is raw. No file is replaced.
        CaptureResult run(const std::string& tone_path, const std::vector<std::string>& recordings,
                          const SushiDSP::ResponseFormat& format);

    private:
        /// @brief Writes a mono file.
        /// @return Why it could not be written, or "".
        std::string write(const std::string& path, const std::vector<float>& samples,
                          double sample_rate, SushiDSP::WavWriter::Format format);

        /// @brief Names a file beside a recording that is not there yet.
        std::string place_beside(const std::string& recording, const std::string& suffix) const;

        SushiDSP::host::AudioFiles& files_;
};

/**************************************************************************/
/* recording_alignment.hpp                                                */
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
 * @file recording_alignment.hpp
 * @brief Declares the inspection of a recorded test tone and the removal of its drift.
 * @author Mustafa Garip
 * @see docs/design/SUSHIDSP/DECONVOLVER.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <SushiDSP/foundation/deconvolution/test_tone.hpp>

namespace SushiDSP
{
    /// @brief Holds one microphone's recording of a test tone.
    struct Recording
    {
            std::vector<float> samples; ///< Holds the sound.
            double sample_rate = 0.0;   ///< Holds its rate in Hz.
    };

    /// @brief Says whether a response can be made from a recording.
    enum class RecordingStatus : std::uint8_t
    {
        Usable,          /**< A response can be made. */
        OtherSampleRate, /**< Its rate is not the tone's. */
        TooShort,        /**< It ends before the tone does. */
        Silent,          /**< It holds no sound. */
        MarkerNotFound   /**< The tone is not in it. */
    };

    /// @brief Holds what was found in a recording.
    struct RecordingReport
    {
            RecordingStatus status = RecordingStatus::Usable; ///< Says whether it can be used.
            std::size_t full_scale_samples = 0; ///< Counts the samples at the converter's limit.
            std::optional<double> signal_to_noise_db; ///< Holds the sweep's level over the silence.
            std::optional<double> drift_ppm; ///< Holds how much faster the recorder's clock ran.
            bool is_tail_cut = false; ///< Marks a recording that still rang where it was cut.
    };

    /// @brief Holds the part of a recording that answers the sweep.
    struct AlignedRecording
    {
            RecordingReport report;     ///< Holds what was found.
            std::vector<float> samples; ///< Holds the part, empty when it is not usable.
            std::size_t position = 0;   ///< Holds the recording's sample the part starts at.
    };

    /// @brief Finds a tone in a recording, takes the drift of the clocks out and cuts the part that
    /// answers the sweep. A tone without markers leaves the recording whole and its drift unknown.
    AlignedRecording align_recording(const Recording& recording, const TestTone& tone);
} // namespace SushiDSP

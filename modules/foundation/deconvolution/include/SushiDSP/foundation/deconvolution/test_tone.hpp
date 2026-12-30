/**************************************************************************/
/* test_tone.hpp                                                          */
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
 * @file test_tone.hpp
 * @brief Declares the test tone a response is measured with.
 * @author Mustafa Garip
 * @see docs/design/SUSHIDSP/DECONVOLVER.md
 */

#pragma once

#include <cstddef>
#include <vector>

namespace SushiDSP
{
    /// @brief Holds what a test tone is made from.
    struct SweepDesign
    {
            double sample_rate = 48000.0; ///< Holds the tone's rate in Hz.
            double start_hz = 20.0;       ///< Holds the sweep's lowest frequency.
            double seconds = 15.0;        ///< Holds the sweep's length.
            double tail_seconds = 2.0;    ///< Holds the silence the equipment rings out in.
            double level_dbfs = -6.0;     ///< Holds the tone's peak.
    };

    /// @brief Holds a test tone and where its parts stand, all counted in samples.
    struct TestTone
    {
            std::vector<float> samples;   ///< Holds the whole tone.
            double sample_rate = 0.0;     ///< Holds its rate in Hz.
            std::size_t sweep_begin = 0;  ///< Holds where the sweep starts.
            std::size_t sweep_length = 0; ///< Holds how long the sweep is.
            std::size_t tail_length = 0;  ///< Holds the silence after it.
            std::size_t first_marker = 0; ///< Holds where the marker ahead of the sweep starts.
            std::size_t last_marker = 0;  ///< Holds where the marker after the tail starts.
            bool has_markers = false;     ///< Marks a tone of make_test_tone().
    };

    /// @brief Makes a tone: silence, a marker, the sweep up to half the rate, its tail, the marker.
    /// @pre The rate is 32 kHz or more, the sweep 0.2 s or longer and the tail not negative.
    TestTone make_test_tone(const SweepDesign& design);

    /// @brief Reads a tone back from the samples of its file. One without the markers is taken as
    /// another program's: everything between its first and its last sound is the sweep.
    TestTone read_test_tone(std::vector<float> samples, double sample_rate);
} // namespace SushiDSP

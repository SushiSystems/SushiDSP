/**************************************************************************/
/* take_reader.hpp                                                        */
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
 * @file take_reader.hpp
 * @brief Declares how the files of a session's clips are read into memory.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <SushiDSP/nodes/capture/take.hpp>

#include "audio_files.hpp"
#include "wave_peaks.hpp"

/// @brief Holds what reading one file gave.
struct ReadTake
{
        std::string path;                       ///< Holds the file.
        std::unique_ptr<SushiDSP::Take> take;   ///< Holds its sound at the session's rate, or null.
        std::shared_ptr<const WavePeaks> peaks; ///< Holds the sound's picture, or null.
        std::string problem;                    ///< Holds why it could not be read, or "".
};

/// @brief Reads a file, converts it to a rate and draws its picture. Any thread; it takes as long
/// as the file is.
ReadTake read_take(const SushiDSP::host::AudioFiles& files, const std::string& path,
                   double sample_rate);

/// @brief Reads files on request and gives back those that are done. GUI thread only.
class TakeReader
{
    public:
        virtual ~TakeReader() = default;

        /// @brief Asks for a file.
        virtual void request(const std::string& path) = 0;

        /// @brief Gives back what was read since the last call, in the order it was asked for.
        virtual std::vector<ReadTake> collect() = 0;
};

/// @brief Builds the reader of a session.
/// @param files Holds the files; it outlives the reader.
/// @param sample_rate The rate every take is converted to, in Hz.
using MakeTakeReader = std::function<std::unique_ptr<TakeReader>(
    const SushiDSP::host::AudioFiles& files, double sample_rate)>;

/// @brief Builds a reader that reads within request(), so a file is there on the next line.
std::unique_ptr<TakeReader> make_immediate_take_reader(const SushiDSP::host::AudioFiles& files,
                                                       double sample_rate);

/// @brief Builds a reader with a thread of its own, so a long file never holds the window up.
std::unique_ptr<TakeReader> make_background_take_reader(const SushiDSP::host::AudioFiles& files,
                                                        double sample_rate);

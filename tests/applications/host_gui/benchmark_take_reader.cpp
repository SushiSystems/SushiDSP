/**************************************************************************/
/* benchmark_take_reader.cpp                                              */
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
 * @file benchmark_take_reader.cpp
 * @brief Times how long the window waits for a song that is read.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <thread>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/nanosecond_clock.hpp>

#include "audio_files.hpp"
#include "take_reader.hpp"

namespace
{
    constexpr double K_SESSION_RATE = 48000.0;

    /// @brief Holds how long the song is, in seconds.
    constexpr double K_SONG_SECONDS = 300.0;

    /// @brief Holds how often each song is read.
    constexpr int K_REPETITIONS = 5;

    /// @brief Holds what reading a song took, in milliseconds.
    struct Waits
    {
            double window = 0.0; ///< Holds how long the call that asked for it took.
            double song = 0.0;   ///< Holds how long it took until the song was there.
    };

    /// @brief Returns the middle one of the values.
    double median(std::vector<double> values)
    {
        std::sort(values.begin(), values.end());
        return values[values.size() / 2];
    }

    /// @brief Reads a song a few times over.
    /// @return The middle one of each wait.
    Waits measure(const SushiDSP::host::AudioFiles& files, const MakeTakeReader& make_reader)
    {
        SushiDSP::bench::SteadyNanosecondClock clock;
        const std::unique_ptr<TakeReader> reader = make_reader(files, K_SESSION_RATE);
        std::vector<double> windows;
        std::vector<double> songs;
        for (int repetition = 0; repetition < K_REPETITIONS; ++repetition)
        {
            const double start = clock.now_nanoseconds();
            reader->request("song.wav");
            windows.push_back((clock.now_nanoseconds() - start) / 1e6);
            while (reader->collect().empty())
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            songs.push_back((clock.now_nanoseconds() - start) / 1e6);
        }
        return {median(windows), median(songs)};
    }

    /// @brief Times a stereo song of a rate with both readers and prints a row for each.
    void report(double song_rate)
    {
        std::vector<float> samples(static_cast<std::size_t>(K_SONG_SECONDS * song_rate));
        for (std::size_t frame = 0; frame < samples.size(); ++frame)
        {
            samples[frame] = 0.5f * std::sin(0.03f * static_cast<float>(frame % 20944));
        }
        SushiDSP::host::InMemoryAudioFiles files;
        files.add("song.wav", song_rate, {samples, samples});
        const Waits within = measure(files, make_immediate_take_reader);
        const Waits behind = measure(files, make_background_take_reader);
        std::printf("%.0f s stereo at %.0f Hz, within the call  window %9.3f ms  song %8.1f ms\n",
                    K_SONG_SECONDS, song_rate, within.window, within.song);
        std::printf("%.0f s stereo at %.0f Hz, on the worker    window %9.3f ms  song %8.1f ms\n",
                    K_SONG_SECONDS, song_rate, behind.window, behind.song);
    }

    const SushiDSP::bench::BenchmarkRegistration K_TAKE_READER_CASES{
        "TakeReader",
        []
        {
            report(K_SESSION_RATE);
            report(44100.0);
        }};
} // namespace

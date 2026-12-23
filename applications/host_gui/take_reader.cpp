/**************************************************************************/
/* take_reader.cpp                                                        */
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
 * @file take_reader.cpp
 * @brief Implements how the files of a session's clips are read into memory.
 * @author Mustafa Garip & Sushi Systems
 */

#include "take_reader.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <utility>

#include <SushiDSP/foundation/log/log.hpp>

#include "channel_resampler.hpp"
#include "host_gui_log_category.hpp"

namespace
{
    /// @brief Holds how far a file's rate may lie from the session's and still count as it, in Hz.
    constexpr double K_SAME_RATE_HZ = 0.5;

    /// @brief Converts a take to a rate.
    SushiDSP::Take converted(const SushiDSP::Take& take, double sample_rate)
    {
        std::vector<std::vector<float>> channels;
        for (std::uint32_t channel = 0; channel < take.channels(); ++channel)
        {
            const float* const samples = take.channel(channel);
            channels.emplace_back(samples, samples + take.frames());
        }
        channels =
            SushiDSP::host::resample_channels(channels, take.sample_rate(), sample_rate);
        const std::size_t frames = channels.empty() ? 0 : channels.front().size();
        SushiDSP::Take result(take.channels(), sample_rate, frames);
        for (std::uint32_t channel = 0; channel < take.channels(); ++channel)
        {
            std::copy(channels[channel].begin(), channels[channel].end(),
                      result.mutable_channel(channel));
        }
        return result;
    }

    /// @brief Draws a take's picture.
    std::shared_ptr<const WavePeaks> picture_of(const SushiDSP::Take& take)
    {
        auto peaks = std::make_shared<WavePeaks>();
        if (take.channels() > 0)
        {
            peaks->append(take.channel(0), take.channels() > 1 ? take.channel(1) : nullptr,
                          take.frames());
        }
        return peaks;
    }

    /// @brief Reads each file the moment it is asked for.
    class ImmediateTakeReader final : public TakeReader
    {
        public:
            ImmediateTakeReader(const SushiDSP::host::AudioFiles& files, double sample_rate)
                : files_(files), sample_rate_(sample_rate)
            {

            }

            void request(const std::string& path) override
            {
                done_.push_back(read_take(files_, path, sample_rate_));
            }

            std::vector<ReadTake> collect() override
            {
                return std::exchange(done_, {});
            }

        private:
            const SushiDSP::host::AudioFiles& files_;
            double sample_rate_;
            std::vector<ReadTake> done_;
    };

    /// @brief Reads the files one after the other on a thread of its own.
    class BackgroundTakeReader final : public TakeReader
    {
        public:
            BackgroundTakeReader(const SushiDSP::host::AudioFiles& files, double sample_rate)
                : files_(files), sample_rate_(sample_rate), worker_(
                                                                [this]
                                                                {
                                                                    run();
                                                                })
            {

            }

            ~BackgroundTakeReader() override
            {
                {
                    const std::lock_guard<std::mutex> lock(mutex_);
                    running_ = false;
                    waiting_.clear();
                }
                wakeup_.notify_one();
                worker_.join();
            }

            BackgroundTakeReader(const BackgroundTakeReader&) = delete;
            BackgroundTakeReader& operator=(const BackgroundTakeReader&) = delete;
            BackgroundTakeReader(BackgroundTakeReader&&) = delete;
            BackgroundTakeReader& operator=(BackgroundTakeReader&&) = delete;

            void request(const std::string& path) override
            {
                {
                    const std::lock_guard<std::mutex> lock(mutex_);
                    waiting_.push_back(path);
                }
                wakeup_.notify_one();
            }

            std::vector<ReadTake> collect() override
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                return std::exchange(done_, {});
            }

        private:
            /// @brief Reads files until the reader goes away.
            void run()
            {
                std::unique_lock<std::mutex> lock(mutex_);
                while (true)
                {
                    wakeup_.wait(lock,
                                 [this]
                                 {
                                     return !running_ || !waiting_.empty();
                                 });
                    if (!running_)
                    {
                        return;
                    }
                    const std::string path = std::move(waiting_.front());
                    waiting_.pop_front();
                    lock.unlock();
                    ReadTake read = read_take(files_, path, sample_rate_);
                    lock.lock();
                    done_.push_back(std::move(read));
                }
            }

            const SushiDSP::host::AudioFiles& files_;
            double sample_rate_;

            /// @brief Guards the files waiting, the takes done and the flag.
            std::mutex mutex_;

            /// @brief Wakes the worker for a file or for the end.
            std::condition_variable wakeup_;

            std::deque<std::string> waiting_;
            std::vector<ReadTake> done_;
            bool running_ = true;

            /// @brief Reads the files; declared last, so that all it reads is built before it.
            std::thread worker_;
    };
} // namespace

ReadTake read_take(const SushiDSP::host::AudioFiles& files, const std::string& path,
                   double sample_rate)
{
    ReadTake read;
    read.path = path;
    try
    {
        SushiDSP::Take take = files.read(path);
        if (std::abs(take.sample_rate() - sample_rate) > K_SAME_RATE_HZ)
        {
            SD_LOG_INFO(K_HOST_GUI_LOG_CATEGORY,
                        "take '{}' was recorded at {} Hz; it is converted to {} Hz", path,
                        take.sample_rate(), sample_rate);
            take = converted(take, sample_rate);
        }
        read.peaks = picture_of(take);
        read.take = std::make_unique<SushiDSP::Take>(std::move(take));
    }
    catch (const std::exception& error)
    {
        read.problem = error.what();
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY, "take '{}' could not be read: {}; it is silent",
                     path, read.problem);
    }
    return read;
}

std::unique_ptr<TakeReader> make_immediate_take_reader(const SushiDSP::host::AudioFiles& files,
                                                       double sample_rate)
{
    return std::make_unique<ImmediateTakeReader>(files, sample_rate);
}

std::unique_ptr<TakeReader> make_background_take_reader(const SushiDSP::host::AudioFiles& files,
                                                        double sample_rate)
{
    return std::make_unique<BackgroundTakeReader>(files, sample_rate);
}

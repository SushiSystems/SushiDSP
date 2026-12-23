/**************************************************************************/
/* in_memory_asio_driver.hpp                                              */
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
 * @file in_memory_asio_driver.hpp
 * @brief Provides an ASIO driver that lives in memory and switches its buffers when a test asks.
 * @author Mustafa Garip
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/device/asio_driver.hpp>
#include <SushiDSP/foundation/device/asio_driver_listener.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>

namespace SushiDSP::test
{
    /// @brief Holds what an InMemoryAsioDriver claims to be; by default two float channels each way.
    struct AsioDriverSetup
    {
            AsioChannelCounts channels{2, 2};          /**< What it offers. */
            AsioBlockSizes block_sizes{64, 512, 128, 64}; /**< What it accepts. */
            double clock = 44100.0;                    /**< The rate it runs at when loaded. */
            std::vector<double> rates{44100.0, 48000.0}; /**< The rates it can be set to. */
            std::vector<AsioSampleType> input_types{AsioSampleType::Float32Lsb,
                                                    AsioSampleType::Float32Lsb}; /**< Per input. */
            AsioStatus start_answer = AsioStatus::Ok;  /**< What start() answers. */
            AsioStatus ready_answer = AsioStatus::Ok;  /**< What signal_output_ready() answers. */
    };

    /// @brief A driver with no hardware and no thread, which writes its life down in a journal.
    class InMemoryAsioDriver final : public AsioDriver
    {
        public:
            /// @brief Makes a loaded driver that writes to @p journal, which outlives it.
            InMemoryAsioDriver(AsioDriverSetup setup, std::vector<std::string>& journal)
                : setup_(std::move(setup)), journal_(journal)
            {

            }

            ~InMemoryAsioDriver() override
            {
                journal_.push_back("unload");
            }

            InMemoryAsioDriver(const InMemoryAsioDriver&) = delete;
            InMemoryAsioDriver& operator=(const InMemoryAsioDriver&) = delete;
            InMemoryAsioDriver(InMemoryAsioDriver&&) = delete;
            InMemoryAsioDriver& operator=(InMemoryAsioDriver&&) = delete;

            const std::string& name() const noexcept override
            {
                return name_;
            }

            AsioStatus read_channel_counts(AsioChannelCounts& counts) override
            {
                counts = setup_.channels;
                return AsioStatus::Ok;
            }

            AsioStatus read_block_sizes(AsioBlockSizes& sizes) override
            {
                sizes = setup_.block_sizes;
                return AsioStatus::Ok;
            }

            bool can_run_at(double sample_rate) override
            {
                return std::count(setup_.rates.begin(), setup_.rates.end(), sample_rate) > 0;
            }

            AsioStatus set_sample_rate(double sample_rate) override
            {
                setup_.clock = sample_rate;
                return AsioStatus::Ok;
            }

            AsioStatus read_sample_rate(double& sample_rate) override
            {
                sample_rate = setup_.clock;
                return AsioStatus::Ok;
            }

            AsioStatus read_sample_type(AsioDirection direction, std::uint32_t channel,
                                        AsioSampleType& type) override
            {
                type = direction == AsioDirection::Input ? setup_.input_types.at(channel)
                                                         : AsioSampleType::Float32Lsb;
                return AsioStatus::Ok;
            }

            AsioStatus create_buffers(const DeviceFormat& format, AsioDriverListener& listener,
                                      std::vector<AsioDoubleBuffer>& buffers) override
            {
                listener_ = &listener;
                const std::size_t channels =
                    static_cast<std::size_t>(format.input_channels) + format.output_channels;
                storage_.assign(channels * 2, std::vector<float>(format.block_size, K_STALE_SAMPLE));
                buffers.clear();
                for (std::size_t slot = 0; slot < channels; ++slot)
                {
                    buffers.push_back(
                        AsioDoubleBuffer{{storage_[slot * 2].data(), storage_[slot * 2 + 1].data()}});
                }
                return AsioStatus::Ok;
            }

            AsioStatus start() override
            {
                journal_.push_back("start");
                return setup_.start_answer;
            }

            AsioStatus stop() override
            {
                journal_.push_back("stop");
                return AsioStatus::Ok;
            }

            AsioStatus signal_output_ready() noexcept override
            {
                return setup_.ready_answer;
            }

            void add_counters_to(RtCounterReporter& reporter) const override
            {
                static_cast<void>(reporter);
            }

            /// @brief Returns half @p index of the buffer of channel @p slot, inputs first.
            [[nodiscard]] const std::vector<float>& half(std::size_t slot, std::size_t index) const
            {
                return storage_[slot * 2 + index];
            }

            /// @brief Copies a block of 32-bit @p samples into half @p index of channel @p slot.
            template <typename Sample>
            void record(std::size_t slot, std::size_t index, const std::vector<Sample>& samples)
            {
                static_assert(sizeof(Sample) == sizeof(float), "every container here is 32 bits wide");
                std::vector<float>& block = storage_[slot * 2 + index];
                std::memcpy(block.data(), samples.data(),
                            std::min(samples.size(), block.size()) * sizeof(float));
            }

            /// @brief Hands half @p index to the host, as the hardware does once per block.
            void switch_to(std::size_t index)
            {
                listener_->on_buffer_switch(index);
            }

            /// @brief Changes what signal_output_ready() answers from now on.
            void answer_ready_with(AsioStatus status)
            {
                setup_.ready_answer = status;
            }

            /// @brief Holds the value every buffer has before the host writes to it.
            static constexpr float K_STALE_SAMPLE = 9.0f;

        private:
            AsioDriverSetup setup_;                   /**< What the driver claims to be. */
            std::vector<std::string>& journal_;       /**< Where its life is written down. */
            std::string name_ = "In memory";          /**< Its name. */
            AsioDriverListener* listener_ = nullptr;  /**< The host. */
            std::vector<std::vector<float>> storage_; /**< [channel * 2 + half][frame]. */
    };
} // namespace SushiDSP::test

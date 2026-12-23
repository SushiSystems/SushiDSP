/**************************************************************************/
/* asio_audio_device.cpp                                                  */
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
 * @file asio_audio_device.cpp
 * @brief Implements the audio device that plays and records through an ASIO driver.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/device/asio_audio_device.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

#include <SushiDSP/foundation/core/denormal_guard.hpp>
#include <SushiDSP/foundation/core/rt_counter_report.hpp>
#include <SushiDSP/foundation/device/device_log_category.hpp>
#include <SushiDSP/foundation/log/log.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the granularity by which a driver says "powers of two only".
        constexpr std::int32_t K_POWERS_OF_TWO = -1;

        /// @brief Holds the largest difference, in Hz, at which two rates are the same clock.
        constexpr double K_SAME_RATE_HZ = 0.5;

        /// @brief Throws when @p status is an error, naming the call that answered it.
        void throw_on_error(AsioStatus status, const char* what)
        {
            if (status != AsioStatus::Ok)
            {
                throw std::runtime_error(std::string(what) + " failed (ASIOError " +
                                         std::to_string(static_cast<std::int32_t>(status)) + ")");
            }
        }

        /// @brief Stops @p driver; a failure is logged, and the stream counts as stopped.
        void stop_driver(AsioDriver& driver)
        {
            const AsioStatus status = driver.stop();
            if (status != AsioStatus::Ok)
            {
                SD_LOG_WARN(K_DEVICE_LOG_CATEGORY,
                            "ASIOStop failed (ASIOError {}); the stream is treated as stopped",
                            static_cast<std::int32_t>(status));
            }
        }

        /// @brief Returns the converter's name for @p type, or throws for one it does not convert.
        AsioSampleFormat to_sample_format(AsioSampleType type)
        {
            switch (type)
            {
            case AsioSampleType::Int16Lsb:
                return AsioSampleFormat::Int16LSB;
            case AsioSampleType::Int32Lsb:
                return AsioSampleFormat::Int32LSB;
            case AsioSampleType::Float32Lsb:
                return AsioSampleFormat::Float32LSB;
            }

            throw std::runtime_error(
                "Unsupported ASIOSampleType " + std::to_string(static_cast<std::int32_t>(type)) +
                "; SushiDSP supports ASIOSTInt16LSB, ASIOSTInt32LSB and ASIOSTFloat32LSB only");
        }

        /// @brief Returns the bytes one sample of @p format takes.
        std::size_t sample_size_bytes(AsioSampleFormat format) noexcept
        {
            return format == AsioSampleFormat::Int16LSB ? 2u : 4u;
        }

        /// @brief Returns whether @p size is one of the block sizes a driver accepts.
        bool accepts_block_size(const AsioBlockSizes& sizes, std::int64_t size) noexcept
        {
            if (size < sizes.minimum || size > sizes.maximum)
            {
                return false;
            }
            if (sizes.granularity == K_POWERS_OF_TWO)
            {
                return (size & (size - 1)) == 0;
            }
            if (sizes.granularity <= 0)
            {
                return size == sizes.minimum;
            }
            return ((size - sizes.minimum) % sizes.granularity) == 0;
        }
    } // namespace

    AsioAudioDevice::AsioAudioDevice(std::unique_ptr<AsioDriver> driver,
                                     const DeviceFormat& requested_format)
        : format_(requested_format), monitor_(counters_), driver_(std::move(driver))
    {
        require_channels();
        format_.block_size = negotiate_block_size();
        format_.sample_rate = negotiate_sample_rate();
        input_sample_format_ = read_sample_format(AsioDirection::Input);
        output_sample_format_ = read_sample_format(AsioDirection::Output);
        allocate_scratch();
        throw_on_error(driver_->create_buffers(format_, *this, buffers_), "ASIOCreateBuffers");
        signals_output_ = driver_->signal_output_ready() == AsioStatus::Ok;
    }

    AsioAudioDevice::~AsioAudioDevice()
    {
        if (running_)
        {
            stop_driver(*driver_);
        }
        driver_.reset();
    }

    DeviceFormat AsioAudioDevice::format() const
    {
        return format_;
    }

    void AsioAudioDevice::start(DeviceCallback callback)
    {
        if (running_)
        {
            return;
        }

        // Installed before the driver starts, so the first block already sees it.
        callback_ = std::move(callback);

        const AsioStatus status = driver_->start();
        if (status != AsioStatus::Ok)
        {
            callback_ = {};
            throw_on_error(status, "ASIOStart");
        }
        running_ = true;
    }

    void AsioAudioDevice::stop()
    {
        if (!running_)
        {
            return;
        }

        // No block arrives after the driver has stopped, so the callback is released after it.
        stop_driver(*driver_);
        running_ = false;
        callback_ = {};
    }

    void AsioAudioDevice::add_counters_to(RtCounterReporter& reporter) const
    {
        counters_.add_to(reporter);
        driver_->add_counters_to(reporter);
    }

    const DeviceCounters& AsioAudioDevice::counters() const noexcept
    {
        return counters_;
    }

    void AsioAudioDevice::on_buffer_switch(std::size_t half) noexcept
    {
        DenormalGuard denormal_guard;
        const BlockScope block_scope(monitor_, format_.block_size, format_.sample_rate);
        read_inputs(half);
        render();
        write_outputs(half);
        if (signals_output_ && driver_->signal_output_ready() != AsioStatus::Ok)
        {
            counters_.driver_error.increment();
        }
    }

    void AsioAudioDevice::on_driver_message() noexcept
    {
        counters_.driver_message.increment();
    }

    void AsioAudioDevice::require_channels() const
    {
        AsioChannelCounts available;
        throw_on_error(driver_->read_channel_counts(available), "ASIOGetChannels");
        if (format_.input_channels > available.inputs || format_.output_channels > available.outputs)
        {
            throw std::runtime_error("ASIO driver '" + driver_->name() + "' offers " +
                                     std::to_string(available.inputs) + " input and " +
                                     std::to_string(available.outputs) + " output channels; " +
                                     std::to_string(format_.input_channels) + "/" +
                                     std::to_string(format_.output_channels) + " requested");
        }
    }

    std::uint32_t AsioAudioDevice::negotiate_block_size() const
    {
        AsioBlockSizes sizes;
        throw_on_error(driver_->read_block_sizes(sizes), "ASIOGetBufferSize");
        if (accepts_block_size(sizes, format_.block_size))
        {
            return format_.block_size;
        }
        SD_LOG_WARN(K_DEVICE_LOG_CATEGORY,
                    "ASIO driver '{}' cannot run blocks of {} frames (it accepts {} to {}); "
                    "using its preferred {} frames",
                    driver_->name(), format_.block_size, sizes.minimum, sizes.maximum,
                    sizes.preferred);
        return static_cast<std::uint32_t>(sizes.preferred);
    }

    double AsioAudioDevice::negotiate_sample_rate() const
    {
        const double requested = format_.sample_rate;
        // The rate is set only once the driver confirms it (modules/foundation/device/README.md).
        if (requested > 0.0 && driver_->can_run_at(requested))
        {
            throw_on_error(driver_->set_sample_rate(requested), "ASIOSetSampleRate");
        }

        double actual = 0.0;
        throw_on_error(driver_->read_sample_rate(actual), "ASIOGetSampleRate");
        if (actual <= 0.0)
        {
            throw std::runtime_error("ASIO driver '" + driver_->name() +
                                     "' reports no valid sample rate (no clock)");
        }
        if (requested > 0.0 && std::abs(actual - requested) > K_SAME_RATE_HZ)
        {
            SD_LOG_WARN(K_DEVICE_LOG_CATEGORY,
                        "ASIO driver '{}' cannot run at {} Hz; using its own clock at {} Hz",
                        driver_->name(), requested, actual);
        }
        return actual;
    }

    AsioSampleFormat AsioAudioDevice::read_sample_format(AsioDirection direction) const
    {
        const bool is_input = direction == AsioDirection::Input;
        const std::uint32_t channels = is_input ? format_.input_channels : format_.output_channels;

        AsioSampleFormat format = AsioSampleFormat::Float32LSB;
        for (std::uint32_t channel = 0; channel < channels; ++channel)
        {
            AsioSampleType type = AsioSampleType::Float32Lsb;
            throw_on_error(driver_->read_sample_type(direction, channel, type),
                           "ASIOGetChannelInfo");

            // One container per direction; a mixed one is refused (modules/foundation/device/README.md).
            const AsioSampleFormat channel_format = to_sample_format(type);
            if (channel > 0 && channel_format != format)
            {
                throw std::runtime_error(std::string("ASIO driver mixes sample formats across its ") +
                                         (is_input ? "input" : "output") + " channels");
            }
            format = channel_format;
        }
        return format;
    }

    void AsioAudioDevice::allocate_scratch()
    {
        input_scratch_.assign(format_.input_channels, std::vector<float>(format_.block_size, 0.0f));
        output_scratch_.assign(format_.output_channels, std::vector<float>(format_.block_size, 0.0f));
        for (const std::vector<float>& channel : input_scratch_)
        {
            input_pointers_.push_back(channel.data());
        }
        for (std::vector<float>& channel : output_scratch_)
        {
            output_pointers_.push_back(channel.data());
        }
    }

    void AsioAudioDevice::read_inputs(std::size_t half) noexcept
    {
        const std::size_t bytes = sample_size_bytes(input_sample_format_);
        for (std::size_t channel = 0; channel < input_scratch_.size(); ++channel)
        {
            const auto* source = static_cast<const unsigned char*>(buffers_[channel].halves[half]);
            for (float& sample : input_scratch_[channel])
            {
                sample = asio_sample_to_float(input_sample_format_, source);
                source += bytes;
            }
        }
    }

    void AsioAudioDevice::render() noexcept
    {
        if (!callback_)
        {
            counters_.no_callback.increment();
            for (std::vector<float>& channel : output_scratch_)
            {
                std::fill(channel.begin(), channel.end(), 0.0f);
            }
            return;
        }
        // AudioDevice's contract is that a device with no capture passes nullptr.
        const float* const* inputs = input_pointers_.empty() ? nullptr : input_pointers_.data();
        callback_(inputs, output_pointers_.data(), format_.block_size);
    }

    void AsioAudioDevice::write_outputs(std::size_t half) noexcept
    {
        const std::size_t bytes = sample_size_bytes(output_sample_format_);
        for (std::size_t channel = 0; channel < output_scratch_.size(); ++channel)
        {
            const std::size_t slot = input_scratch_.size() + channel;
            auto* destination = static_cast<unsigned char*>(buffers_[slot].halves[half]);
            for (const float sample : output_scratch_[channel])
            {
                float_to_asio_sample(output_sample_format_, sample, destination);
                destination += bytes;
            }
        }
    }
} // namespace SushiDSP

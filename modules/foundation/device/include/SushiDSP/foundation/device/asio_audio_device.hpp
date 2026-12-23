/**************************************************************************/
/* asio_audio_device.hpp                                                  */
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
 * @file asio_audio_device.hpp
 * @brief Declares the audio device that plays and records through an ASIO driver.
 * @author Mustafa Garip
 * @see modules/foundation/device/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/audio_device.hpp>
#include <SushiDSP/foundation/audio_format/asio_sample_converter.hpp>
#include <SushiDSP/foundation/device/asio_driver.hpp>
#include <SushiDSP/foundation/device/asio_driver_listener.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>
#include <SushiDSP/foundation/device/block_monitor.hpp>
#include <SushiDSP/foundation/device/device_counters.hpp>

namespace SushiDSP
{
    /// @brief The AudioDevice over an AsioDriver, which it negotiates a format with and owns.
    ///
    /// It is duplex: format() reports the inputs beside the outputs. It names no ASIO library, so
    /// the backend that opened the driver decides which one runs.
    class AsioAudioDevice final : public AudioDevice, private AsioDriverListener
    {
        public:
            /// @brief Takes an open driver and prepares its buffers.
            /// @param driver Never null.
            /// @param requested_format The rate and the block are requests, and format() tells what
            /// the driver runs at. The channel counts select channels from the driver's first on.
            /// @throws std::runtime_error when the driver has too few channels, no clock or a sample
            /// type this library does not convert, or answers a call with an error.
            AsioAudioDevice(std::unique_ptr<AsioDriver> driver, const DeviceFormat& requested_format);

            /// @brief Stops the stream if it runs, then unloads the driver.
            ~AsioAudioDevice() override;

            AsioAudioDevice(const AsioAudioDevice&) = delete;
            AsioAudioDevice& operator=(const AsioAudioDevice&) = delete;
            AsioAudioDevice(AsioAudioDevice&&) = delete;
            AsioAudioDevice& operator=(AsioAudioDevice&&) = delete;

            /// @brief Returns the format the driver runs at.
            DeviceFormat format() const override;

            /// @brief Starts the driver's real-time stream, invoking callback once per block.
            /// @param callback The per-block render callback.
            /// @throws std::runtime_error when the driver does not start.
            void start(DeviceCallback callback) override;

            /// @brief Stops the driver's real-time stream and releases the callback.
            void stop() override;

            /// @brief Adds this device's counters and its driver's to @p reporter.
            void add_counters_to(RtCounterReporter& reporter) const override;

            /// @brief Returns what the driver's thread counted; read it on the control thread.
            [[nodiscard]] const DeviceCounters& counters() const noexcept;

        private:
            /// @brief Runs one block: allocation-, lock-, syscall- and throw-free.
            void on_buffer_switch(std::size_t half) noexcept override;

            /// @brief Counts the message; reopening the driver is the host application's call.
            void on_driver_message() noexcept override;

            /// @brief Throws when the driver has fewer channels than format_ asks for.
            void require_channels() const;

            /// @brief Returns the requested block size, or the driver's preferred one when it refuses.
            [[nodiscard]] std::uint32_t negotiate_block_size() const;

            /// @brief Sets the requested rate when the driver can run at it, and returns its clock's.
            [[nodiscard]] double negotiate_sample_rate() const;

            /// @brief Returns the container every channel of @p direction shares.
            [[nodiscard]] AsioSampleFormat read_sample_format(AsioDirection direction) const;

            /// @brief Sizes everything the real-time thread writes to.
            void allocate_scratch();

            /// @brief Converts the driver's inputs to input_scratch_.
            void read_inputs(std::size_t half) noexcept;

            /// @brief Runs the callback, or fills output_scratch_ with silence without one.
            void render() noexcept;

            /// @brief Converts output_scratch_ to the driver's outputs.
            void write_outputs(std::size_t half) noexcept;

            /// @brief What was asked for until the constructor ends, and what runs from then on.
            DeviceFormat format_;

            /// @brief The per-block render callback; empty while stopped.
            DeviceCallback callback_;

            /// @brief Counts the blocks the driver thread could not serve, the dropouts and the
            /// driver's own messages.
            DeviceCounters counters_;

            /// @brief Marks each block on the timeline and counts the dropouts.
            BlockMonitor monitor_;

            /// @brief The container of every input channel.
            AsioSampleFormat input_sample_format_ = AsioSampleFormat::Float32LSB;

            /// @brief The container of every output channel.
            AsioSampleFormat output_sample_format_ = AsioSampleFormat::Float32LSB;

            /// @brief The driver's buffers, inputs first.
            std::vector<AsioDoubleBuffer> buffers_;

            std::vector<std::vector<float>> input_scratch_;  /**< [channel][frame]. */
            std::vector<std::vector<float>> output_scratch_; /**< [channel][frame]. */
            std::vector<const float*> input_pointers_;       /**< Into input_scratch_. */
            std::vector<float*> output_pointers_;            /**< Into output_scratch_. */

            /// @brief Whether the driver makes use of signal_output_ready().
            bool signals_output_ = false;

            /// @brief Whether the stream runs.
            bool running_ = false;

            /// @brief The driver; declared last, so it is unloaded before anything it calls into goes.
            std::unique_ptr<AsioDriver> driver_;
    };
} // namespace SushiDSP

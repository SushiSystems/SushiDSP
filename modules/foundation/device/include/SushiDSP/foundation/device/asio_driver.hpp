/**************************************************************************/
/* asio_driver.hpp                                                        */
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
 * @file asio_driver.hpp
 * @brief Declares the port through which AsioAudioDevice drives one loaded ASIO driver.
 * @author Mustafa Garip
 * @see modules/foundation/device/README.md
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/audio_device.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>

namespace SushiDSP
{
    class AsioDriverListener;
    class RtCounterReporter;

    /// @brief One loaded and initialised ASIO driver; destroying it frees its buffers and unloads it.
    ///
    /// An adapter implements it over one ASIO library and only translates: every decision about what
    /// to ask for and what to do with an error is the caller's.
    /// @pre It is used and destroyed on the thread that opened it, and stop() came before.
    class AsioDriver
    {
        public:
            virtual ~AsioDriver() = default;

            /// @brief Returns the name the driver was opened by.
            [[nodiscard]] virtual const std::string& name() const noexcept = 0;

            /// @brief Reads how many channels the driver offers.
            [[nodiscard]] virtual AsioStatus read_channel_counts(AsioChannelCounts& counts) = 0;

            /// @brief Reads which block sizes the driver accepts.
            [[nodiscard]] virtual AsioStatus read_block_sizes(AsioBlockSizes& sizes) = 0;

            /// @brief Returns whether the driver can run at @p sample_rate, changing nothing.
            [[nodiscard]] virtual bool can_run_at(double sample_rate) = 0;

            /// @brief Sets the hardware's clock to @p sample_rate.
            [[nodiscard]] virtual AsioStatus set_sample_rate(double sample_rate) = 0;

            /// @brief Reads the rate the hardware's clock runs at.
            [[nodiscard]] virtual AsioStatus read_sample_rate(double& sample_rate) = 0;

            /// @brief Reads the container one channel's samples are held in.
            [[nodiscard]] virtual AsioStatus read_sample_type(AsioDirection direction,
                                                              std::uint32_t channel,
                                                              AsioSampleType& type) = 0;

            /// @brief Allocates the buffers of @p format, inputs first and outputs after them, and
            /// sends the driver's blocks and messages to @p listener from here on.
            /// @pre @p listener outlives this driver.
            [[nodiscard]] virtual AsioStatus create_buffers(const DeviceFormat& format,
                                                            AsioDriverListener& listener,
                                                            std::vector<AsioDoubleBuffer>& buffers) = 0;

            /// @brief Starts the stream.
            [[nodiscard]] virtual AsioStatus start() = 0;

            /// @brief Stops the stream; no block arrives after it returns.
            [[nodiscard]] virtual AsioStatus stop() = 0;

            /// @brief Tells the driver, from the real-time thread, that the outputs are filled.
            /// @return AsioStatus::Ok from a driver that makes use of the call.
            [[nodiscard]] virtual AsioStatus signal_output_ready() noexcept = 0;

            /// @brief Adds the counters the driver's own callbacks raise to @p reporter.
            virtual void add_counters_to(RtCounterReporter& reporter) const = 0;
    };
} // namespace SushiDSP

/**************************************************************************/
/* asio_buffer_infos.hpp                                                  */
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
 * @file asio_buffer_infos.hpp
 * @brief Converts between a DeviceFormat and the buffer records an ASIO library exchanges.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/core/audio_device.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>

namespace SushiDSP
{
    /// @brief Makes the records that ask for the channels of @p format, inputs first.
    /// @tparam BufferInfo A library's record: isInput, channelNum and buffers[2].
    template <typename BufferInfo>
    std::vector<BufferInfo> make_asio_buffer_infos(const DeviceFormat& format)
    {
        std::vector<BufferInfo> infos;
        infos.reserve(static_cast<std::size_t>(format.input_channels) + format.output_channels);
        const auto append = [&infos](std::uint32_t channels, bool is_input)
        {
            for (std::uint32_t channel = 0; channel < channels; ++channel)
            {
                BufferInfo info{};
                info.isInput = is_input ? 1 : 0;
                info.channelNum = static_cast<long>(channel);
                infos.push_back(info);
            }
        };
        append(format.input_channels, true);
        append(format.output_channels, false);
        return infos;
    }

    /// @brief Returns the buffers a driver wrote into @p infos, in their order.
    /// @tparam BufferInfo A library's record: isInput, channelNum and buffers[2].
    template <typename BufferInfo>
    std::vector<AsioDoubleBuffer> read_asio_double_buffers(const std::vector<BufferInfo>& infos)
    {
        std::vector<AsioDoubleBuffer> buffers;
        buffers.reserve(infos.size());
        for (const BufferInfo& info : infos)
        {
            buffers.push_back(AsioDoubleBuffer{{info.buffers[0], info.buffers[1]}});
        }
        return buffers;
    }
} // namespace SushiDSP

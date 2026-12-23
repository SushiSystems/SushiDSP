/**************************************************************************/
/* asio_driver_types.hpp                                                  */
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
 * @file asio_driver_types.hpp
 * @brief Declares the values an ASIO driver exchanges with its host, free of any ASIO library's types.
 * @author Mustafa Garip
 * @see modules/foundation/device/README.md
 */

#pragma once

#include <array>
#include <cstdint>

namespace SushiDSP
{
    /// @brief Holds what a driver call answered; a value not named here is the driver's own error code.
    enum class AsioStatus : std::int32_t
    {
        Ok = 0,            /**< The call succeeded. */
        NotPresent = -1000 /**< The driver lacks what was asked for. */
    };

    /// @brief Names the sample containers this library converts; a driver may answer any other value.
    enum class AsioSampleType : std::int32_t
    {
        Int16Lsb = 16,  /**< Little-endian 16-bit integers. */
        Int32Lsb = 18,  /**< Little-endian 32-bit integers. */
        Float32Lsb = 19 /**< Little-endian 32-bit floats. */
    };

    /// @brief Names the messages a driver sends its host that this library answers.
    enum class AsioMessageSelector : std::int32_t
    {
        SelectorSupported = 1, /**< Asks whether the host answers the selector passed as the value. */
        EngineVersion = 2,     /**< Asks which version of the interface the host speaks. */
        ResetRequest = 3,      /**< Asks the host to close the driver and open it again. */
        ResyncRequest = 5,     /**< Tells that the driver lost its place in the stream. */
        LatenciesChanged = 6,  /**< Tells that the driver's latencies changed. */
        SupportsTimeInfo = 7,  /**< Asks whether the host wants blocks with a time stamp. */
        Overload = 15          /**< Tells that the driver missed a block. */
    };

    /// @brief Names which way a channel runs, seen from the host.
    enum class AsioDirection
    {
        Input, /**< From the hardware to the host. */
        Output /**< From the host to the hardware. */
    };

    /// @brief Holds how many channels a driver offers.
    struct AsioChannelCounts
    {
            std::uint32_t inputs = 0;  /**< The channels that can be recorded. */
            std::uint32_t outputs = 0; /**< The channels that can be played. */
    };

    /// @brief Holds the block sizes a driver accepts, in frames.
    struct AsioBlockSizes
    {
            std::int32_t minimum = 0;     /**< The shortest block. */
            std::int32_t maximum = 0;     /**< The longest block. */
            std::int32_t preferred = 0;   /**< The block the driver runs best. */
            std::int32_t granularity = 0; /**< The step between two sizes; -1 means powers of two. */
    };

    /// @brief Points at the two halves of one channel's buffer, which the driver and the host swap.
    struct AsioDoubleBuffer
    {
            std::array<void*, 2> halves{}; /**< The driver owns both. */
    };
} // namespace SushiDSP

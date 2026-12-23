/**************************************************************************/
/* asio_driver_listener.hpp                                               */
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
 * @file asio_driver_listener.hpp
 * @brief Declares what an open ASIO driver calls on its host.
 * @author Mustafa Garip
 * @see modules/foundation/device/README.md
 */

#pragma once

#include <cstddef>

namespace SushiDSP
{
    /// @brief Receives the blocks and the messages of one open AsioDriver.
    class AsioDriverListener
    {
        public:
            /// @brief Reads and fills the half of every channel's buffer numbered @p half, on the
            /// driver's real-time thread.
            virtual void on_buffer_switch(std::size_t half) noexcept = 0;

            /// @brief Notes a message the host does not act on, on any of the driver's threads.
            virtual void on_driver_message() noexcept = 0;

        protected:
            /// @brief Keeps a driver from destroying its host.
            ~AsioDriverListener() = default;
    };
} // namespace SushiDSP

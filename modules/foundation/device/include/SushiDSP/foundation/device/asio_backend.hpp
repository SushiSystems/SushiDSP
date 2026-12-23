/**************************************************************************/
/* asio_backend.hpp                                                       */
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
 * @file asio_backend.hpp
 * @brief Declares the port through which a host finds and opens ASIO drivers.
 * @author Mustafa Garip
 * @see modules/foundation/device/README.md
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <SushiDSP/foundation/device/asio_driver.hpp>

namespace SushiDSP
{
    /// @brief One library that speaks the ASIO driver interface.
    class AsioBackend
    {
        public:
            virtual ~AsioBackend() = default;

            /// @brief Returns the library's name, which tells its drivers from another library's.
            [[nodiscard]] virtual std::string label() const = 0;

            /// @brief Lists the drivers registered on this machine.
            [[nodiscard]] virtual std::vector<std::string> driver_names() const = 0;

            /// @brief Loads and initialises a driver.
            /// @param driver_name A name driver_names() lists.
            /// @throws std::runtime_error when the driver is not registered, or refuses to load or start up.
            [[nodiscard]] virtual std::unique_ptr<AsioDriver>
            open(const std::string& driver_name) const = 0;
    };
} // namespace SushiDSP

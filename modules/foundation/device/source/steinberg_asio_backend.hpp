/**************************************************************************/
/* steinberg_asio_backend.hpp                                             */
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
 * @file steinberg_asio_backend.hpp
 * @brief Declares the ASIO backend over the Steinberg ASIO SDK.
 * @author Mustafa Garip
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <SushiDSP/foundation/device/asio_backend.hpp>

namespace SushiDSP
{
    /// @brief Opens ASIO drivers through the Steinberg SDK, for builds that are not distributed.
    class SteinbergAsioBackend final : public AsioBackend
    {
        public:
            /// @brief Returns the library's name.
            [[nodiscard]] std::string label() const override;

            /// @brief Lists the drivers registered on this machine.
            [[nodiscard]] std::vector<std::string> driver_names() const override;

            /// @brief Loads and initialises a driver.
            /// @throws std::runtime_error when the driver is not registered, or refuses to load or start up.
            [[nodiscard]] std::unique_ptr<AsioDriver>
            open(const std::string& driver_name) const override;
    };
} // namespace SushiDSP

/**************************************************************************/
/* asio_driver_catalogue.hpp                                              */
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
 * @file asio_driver_catalogue.hpp
 * @brief Declares the list of every ASIO driver a host can open, whichever library opens it.
 * @author Mustafa Garip
 * @see modules/foundation/device/README.md
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <SushiDSP/foundation/device/asio_backend.hpp>

namespace SushiDSP
{
    /// @brief Joins the drivers of several backends into one list of distinct names.
    ///
    /// The first backend's drivers keep their own names. Those of every other backend carry its label,
    /// as in "Interface (Label)", so that one driver can be opened through either.
    class AsioDriverCatalogue final
    {
        public:
            /// @brief Takes the backends, the preferred one first.
            explicit AsioDriverCatalogue(std::vector<std::unique_ptr<AsioBackend>> backends);

            /// @brief Lists the drivers installed now, the preferred backend's first.
            [[nodiscard]] std::vector<std::string> names() const;

            /// @brief Opens the driver names() lists as @p name.
            /// @throws std::runtime_error when no backend lists it, or when it refuses to open.
            [[nodiscard]] std::unique_ptr<AsioDriver> open(const std::string& name) const;

        private:
            /// @brief Holds one driver of the list.
            struct Entry
            {
                    std::string name;           /**< The name in the list. */
                    std::string driver;         /**< The name its backend knows it by. */
                    const AsioBackend* backend; /**< The backend that opens it. */
            };

            /// @brief Reads the drivers installed now.
            [[nodiscard]] std::vector<Entry> read_entries() const;

            /// @brief The backends, the preferred one first.
            std::vector<std::unique_ptr<AsioBackend>> backends_;
    };
} // namespace SushiDSP

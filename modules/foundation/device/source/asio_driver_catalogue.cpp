/**************************************************************************/
/* asio_driver_catalogue.cpp                                              */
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
 * @file asio_driver_catalogue.cpp
 * @brief Implements the list of every ASIO driver a host can open.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/device/asio_driver_catalogue.hpp>

#include <stdexcept>
#include <utility>

namespace SushiDSP
{
    AsioDriverCatalogue::AsioDriverCatalogue(std::vector<std::unique_ptr<AsioBackend>> backends)
        : backends_(std::move(backends))
    {

    }

    std::vector<std::string> AsioDriverCatalogue::names() const
    {
        std::vector<std::string> names;
        for (Entry& entry : read_entries())
        {
            names.push_back(std::move(entry.name));
        }
        return names;
    }

    std::unique_ptr<AsioDriver> AsioDriverCatalogue::open(const std::string& name) const
    {
        if (backends_.empty())
        {
            throw std::runtime_error("this build has no ASIO: '" + name + "' cannot be opened");
        }
        for (const Entry& entry : read_entries())
        {
            if (entry.name == name)
            {
                return entry.backend->open(entry.driver);
            }
        }
        throw std::runtime_error("ASIO driver '" + name + "' is not installed");
    }

    std::vector<AsioDriverCatalogue::Entry> AsioDriverCatalogue::read_entries() const
    {
        std::vector<Entry> entries;
        for (const std::unique_ptr<AsioBackend>& backend : backends_)
        {
            const bool is_preferred = backend == backends_.front();
            const std::string suffix = is_preferred ? std::string() : " (" + backend->label() + ")";
            for (const std::string& driver : backend->driver_names())
            {
                entries.push_back(Entry{driver + suffix, driver, backend.get()});
            }
        }
        return entries;
    }
} // namespace SushiDSP

/**************************************************************************/
/* test_asio_backends.cpp                                                 */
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
 * @file test_asio_backends.cpp
 * @brief Tests the ASIO backends of this build against the machine's own list of drivers.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/device/asio_backends.hpp>

namespace
{
    /// @brief Returns whether @p backend throws when asked for a driver nobody installed.
    bool refuses_an_unknown_driver(const std::unique_ptr<SushiDSP::AsioBackend>& backend)
    {
        try
        {
            static_cast<void>(backend->open("no such driver"));
        }
        catch (const std::runtime_error&)
        {
            return true;
        }
        return false;
    }
} // namespace

TEST(Medium_AsioBackends, EveryBackendRefusesADriverThatIsNotInstalled)
{
    const std::vector<std::unique_ptr<SushiDSP::AsioBackend>> backends = SushiDSP::make_asio_backends();

    EXPECT_TRUE(std::all_of(backends.begin(), backends.end(), refuses_an_unknown_driver));
}

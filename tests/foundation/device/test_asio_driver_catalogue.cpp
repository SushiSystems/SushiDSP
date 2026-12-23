/**************************************************************************/
/* test_asio_driver_catalogue.cpp                                         */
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
 * @file test_asio_driver_catalogue.cpp
 * @brief Tests how the drivers of several ASIO backends are listed and opened.
 * @author Mustafa Garip
 */

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/device/asio_backend.hpp>
#include <SushiDSP/foundation/device/asio_driver_catalogue.hpp>

#include "in_memory_asio_driver.hpp"

namespace
{
    using SushiDSP::AsioDriverCatalogue;

    /// @brief Lists fixed drivers and writes down which one it opens.
    class InMemoryBackend final : public SushiDSP::AsioBackend
    {
        public:
            InMemoryBackend(std::string label, std::vector<std::string> drivers,
                            std::vector<std::string>& journal)
                : label_(std::move(label)), drivers_(std::move(drivers)), journal_(journal)
            {

            }

            std::string label() const override
            {
                return label_;
            }

            std::vector<std::string> driver_names() const override
            {
                return drivers_;
            }

            std::unique_ptr<SushiDSP::AsioDriver> open(const std::string& driver_name) const override
            {
                journal_.push_back(label_ + ":" + driver_name);
                return std::make_unique<SushiDSP::test::InMemoryAsioDriver>(
                    SushiDSP::test::AsioDriverSetup(), journal_);
            }

        private:
            std::string label_;                 /**< Its name. */
            std::vector<std::string> drivers_;  /**< The drivers it lists. */
            std::vector<std::string>& journal_; /**< Where the opened drivers are written down. */
    };

    /// @brief Makes a catalogue of two backends that both know the driver "Interface".
    AsioDriverCatalogue make_catalogue(std::vector<std::string>& journal)
    {
        std::vector<std::unique_ptr<SushiDSP::AsioBackend>> backends;
        backends.push_back(std::make_unique<InMemoryBackend>(
            "First", std::vector<std::string>{"Interface", "Mixer"}, journal));
        backends.push_back(std::make_unique<InMemoryBackend>(
            "Second", std::vector<std::string>{"Interface"}, journal));
        return AsioDriverCatalogue(std::move(backends));
    }
} // namespace

TEST(Small_AsioDriverCatalogue, OnlyTheLaterBackendsDriversCarryItsLabel)
{
    std::vector<std::string> journal;

    EXPECT_EQ(make_catalogue(journal).names(),
              (std::vector<std::string>{"Interface", "Mixer", "Interface (Second)"}));
}

TEST(Small_AsioDriverCatalogue, APlainNameOpensThroughTheFirstBackend)
{
    std::vector<std::string> journal;

    static_cast<void>(make_catalogue(journal).open("Interface"));

    EXPECT_EQ(journal.front(), "First:Interface");
}

TEST(Small_AsioDriverCatalogue, ALabelledNameOpensThroughItsOwnBackend)
{
    std::vector<std::string> journal;

    static_cast<void>(make_catalogue(journal).open("Interface (Second)"));

    EXPECT_EQ(journal.front(), "Second:Interface");
}

TEST(Small_AsioDriverCatalogue, ANameNobodyListsIsRefused)
{
    std::vector<std::string> journal;

    EXPECT_THROW(static_cast<void>(make_catalogue(journal).open("Mixer (Second)")), std::runtime_error);
}

TEST(Small_AsioDriverCatalogue, ABuildWithoutABackendRefusesEveryName)
{
    const AsioDriverCatalogue catalogue({});

    EXPECT_THROW(static_cast<void>(catalogue.open("Interface")), std::runtime_error);
}

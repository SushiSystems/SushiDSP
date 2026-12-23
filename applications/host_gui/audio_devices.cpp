/**************************************************************************/
/* audio_devices.cpp                                                      */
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
 * @file audio_devices.cpp
 * @brief Implements opening the audio devices of this build.
 * @author Mustafa Garip & Sushi Systems
 */

#include "audio_devices.hpp"

#include <cstdint>

#include <SushiDSP/foundation/device/asio_audio_device.hpp>
#include <SushiDSP/foundation/device/asio_backends.hpp>
#include <SushiDSP/foundation/device/asio_driver_catalogue.hpp>
#include <SushiDSP/foundation/device/sdl2_audio_device.hpp>

namespace
{
    /// @brief Holds the format a device is asked for.
    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief Returns the ASIO drivers this build can open.
    SushiDSP::AsioDriverCatalogue asio_drivers()
    {
        return SushiDSP::AsioDriverCatalogue(SushiDSP::make_asio_backends());
    }
} // namespace

std::vector<std::string> asio_driver_names()
{
    return asio_drivers().names();
}

std::unique_ptr<SushiDSP::AudioDevice> open_audio_device(const DeviceChoice& choice)
{
    if (choice.driver.empty())
    {
        return std::make_unique<SushiDSP::Sdl2AudioDevice>(
            SushiDSP::DeviceFormat{K_SAMPLE_RATE, K_BLOCK, 1, 2});
    }
    return std::make_unique<SushiDSP::AsioAudioDevice>(
        asio_drivers().open(choice.driver), SushiDSP::DeviceFormat{K_SAMPLE_RATE, K_BLOCK, 2, 2});
}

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
#include <stdexcept>

#include <SushiDSP/foundation/device/sdl2_audio_device.hpp>

#if defined(SUSHIDSP_HAVE_ASIO)
#include <SushiDSP/foundation/device/asio_audio_device.hpp>
#endif

namespace
{
    /// @brief Holds the format a device is asked for.
    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;
} // namespace

std::vector<std::string> asio_driver_names()
{
#if defined(SUSHIDSP_HAVE_ASIO)
    return SushiDSP::AsioAudioDevice::enumerate_drivers();
#else
    return {};
#endif
}

std::unique_ptr<SushiDSP::AudioDevice> open_audio_device(const DeviceChoice& choice)
{
    if (choice.driver.empty())
    {
        return std::make_unique<SushiDSP::Sdl2AudioDevice>(
            SushiDSP::DeviceFormat{K_SAMPLE_RATE, K_BLOCK, 1, 2});
    }
#if defined(SUSHIDSP_HAVE_ASIO)
    return std::make_unique<SushiDSP::AsioAudioDevice>(
        choice.driver, SushiDSP::DeviceFormat{K_SAMPLE_RATE, K_BLOCK, 2, 2});
#else
    throw std::runtime_error("this build has no ASIO: '" + choice.driver + "' cannot be opened");
#endif
}

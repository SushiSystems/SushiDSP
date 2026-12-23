/**************************************************************************/
/* audio_devices.hpp                                                      */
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
 * @file audio_devices.hpp
 * @brief Declares the audio devices this build can open.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <SushiDSP/foundation/audio_format/channel_selection.hpp>
#include <SushiDSP/foundation/core/audio_device.hpp>

/// @brief Holds which device to open and which of its channels carry the guitar and the rig.
struct DeviceChoice
{
        std::string driver; ///< Holds the ASIO driver's name; empty for the system's own output.
        SushiDSP::ChannelSelection input = SushiDSP::ChannelSelection::Left; ///< The guitar.
        SushiDSP::ChannelSelection output = SushiDSP::ChannelSelection::Stereo; ///< The rig.
};

/// @brief Lists the ASIO drivers installed here; empty in a build without ASIO.
std::vector<std::string> asio_driver_names();

/// @brief Opens a device at 48 kHz and 256 frames, or at what its driver insists on.
/// @throws std::runtime_error when the device refuses to open.
std::unique_ptr<SushiDSP::AudioDevice> open_audio_device(const DeviceChoice& choice);

/**************************************************************************/
/* audio_levels.hpp                                                       */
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
 * @file audio_levels.hpp
 * @brief Declares the interface of the host's input and output levels.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

/// @brief Reads and sets how loud the guitar goes into the rig and the rig into the device. GUI
/// thread only.
class AudioLevels
{
    public:
        virtual ~AudioLevels() = default;

        /// @brief Sets the guitar's level before the rig, in decibels.
        virtual void set_input_level_db(float decibels) noexcept = 0;

        /// @brief Reads the guitar's level, in decibels.
        virtual float input_level_db() const noexcept = 0;

        /// @brief Sets the rig's level before the device, in decibels.
        virtual void set_output_level_db(float decibels) noexcept = 0;

        /// @brief Reads the rig's level, in decibels.
        virtual float output_level_db() const noexcept = 0;

        /// @brief Reads the input's peak since the last call, after its level, and starts over.
        virtual float take_input_peak() noexcept = 0;

        /// @brief Reads the output's peak since the last call, after its level, and starts over.
        virtual float take_output_peak() noexcept = 0;
};

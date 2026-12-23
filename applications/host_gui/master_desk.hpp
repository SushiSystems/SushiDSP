/**************************************************************************/
/* master_desk.hpp                                                        */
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
 * @file master_desk.hpp
 * @brief Declares the interface of the strip the whole mix runs through.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <vector>

#include <SushiDSP/nodes/master/loudness_meter.hpp>

/// @brief Holds one rack unit of the master strip.
struct MasterUnit
{
        bool is_on = false;        ///< Marks the unit switched in.
        std::vector<float> values; ///< Holds its controls, in the order of its descriptor.
};

/// @brief Holds how the master strip stands, in the order the mix runs through it.
struct MasterSettings
{
        MasterUnit equalizer;     ///< Holds the Program EQ.
        MasterUnit limiter;       ///< Holds the FET Limiter.
        float level_db = 0.0f;    ///< Holds the fader, in decibels.
        bool ceiling_on = true;   ///< Marks the ceiling switched in.
        float ceiling_db = -1.0f; ///< Holds the true peak the mix stays under, in dBTP.
};

/// @brief Returns a strip at rest: both units out with their controls at their start, the fader at
/// unity and the ceiling at -1 dBTP.
MasterSettings default_master_settings();

/// @brief Sets the strip the whole mix runs through and reads its meters. GUI thread only.
class MasterDesk
{
    public:
        virtual ~MasterDesk() = default;

        /// @brief Reads how the strip stands.
        virtual const MasterSettings& settings() const noexcept = 0;

        /// @brief Changes how the strip stands.
        /// @pre Each unit holds as many values as its descriptor lists parameters.
        virtual void set_settings(const MasterSettings& settings) = 0;

        /// @brief Reads the loudness and the true peak of what leaves the strip.
        virtual SushiDSP::LoudnessReading loudness() const = 0;

        /// @brief Measures the whole song from now on.
        virtual void restart_loudness() = 0;

        /// @brief Reads how far the ceiling turned the mix down since the last call, in decibels.
        virtual float take_ceiling_reduction_db() = 0;

        /// @brief Counts the frames the units that are switched in hold the mix back.
        virtual std::uint32_t latency_frames() const = 0;
};

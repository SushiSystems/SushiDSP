/**************************************************************************/
/* take_desk.hpp                                                          */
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
 * @file take_desk.hpp
 * @brief Declares the interface that records.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "arrangement.hpp"
#include "wave_peaks.hpp"

/// @brief Holds the take being recorded, for drawing it as it grows.
struct LiveTake
{
        std::size_t lane = 0;              ///< Holds the lane it will land on.
        std::vector<ClipPlacement> passes; ///< Holds its passes so far, the last still growing.
        const WavePeaks* peaks = nullptr;  ///< Holds its picture, or nullptr when none is drawn.
};

/// @brief Records takes. GUI thread only.
class TakeDesk
{
    public:
        virtual ~TakeDesk() = default;

        /// @brief Opens a take's files, counts in when the tape stands still, and records.
        /// @param error_out Receives why it was refused.
        /// @return True when the take records.
        virtual bool arm_recording(const std::string& take_name, std::string& error_out) = 0;

        /// @brief Ends the take and puts it on its lane.
        /// @param error_out Receives why it did not land there; may be null.
        virtual void stop_recording(std::string* error_out = nullptr) = 0;

        /// @brief Follows the take on record and ends one whose file was lost. Call once per GUI
        /// frame.
        /// @param error_out Receives what failed; left as it is otherwise.
        /// @return True when this call ended a take.
        virtual bool poll_recording(std::string& error_out) = 0;

        /// @brief Reports whether a take is being recorded, its count-in included.
        virtual bool recording() const noexcept = 0;

        /// @brief Counts the beats of the count-in still to come; 0 when none is counted.
        virtual std::uint32_t count_in_beats_left() const noexcept = 0;

        /// @brief Counts the blocks takes lost to a slow disk.
        virtual std::uint64_t lost_blocks() const noexcept = 0;

        /// @brief Reads the take being recorded, or nullopt when none is or it lands on no lane.
        virtual std::optional<LiveTake> live_take() const = 0;

        /// @brief Reports whether the input is remembered, so that capture_input() can work.
        virtual bool remembers_input() const noexcept = 0;

        /// @brief Puts what was played in the last minutes on its lane, as if it had been recorded.
        /// @param error_out Receives why there is nothing to put.
        /// @return True when the lane holds it.
        virtual bool capture_input(const std::string& take_name, std::string& error_out) = 0;

        /// @brief Reads how many bars are clicked before a take.
        virtual std::uint32_t count_in_bars() const noexcept = 0;

        /// @brief Chooses how many bars are clicked before a take; 0 for none.
        virtual void set_count_in_bars(std::uint32_t bars) noexcept = 0;

        /// @brief Reads the folder the project's takes are written into, or "" for the host's own.
        virtual std::string take_folder() const = 0;

        /// @brief Chooses the folder the project's takes are written into; "" for the host's own.
        virtual void set_take_folder(const std::string& path) = 0;
};

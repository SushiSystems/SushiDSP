/**************************************************************************/
/* tuner.hpp                                                              */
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
 * @file tuner.hpp
 * @brief Declares the tuner's reading of the live input.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "pitch_tracker.hpp"

/// @brief Follows the note the live input plays. It measures a few times a second, smooths a held
/// note and lets the last one go a while after the string stops.
class Tuner
{
    public:
        /// @brief Fills a buffer with the input's latest samples, oldest first.
        using Listen = std::function<void(std::vector<float>& samples_out)>;

        /// @brief Measures when the last measurement is old enough.
        /// @param listen Reads the input; called only when a measurement is due.
        /// @param sample_rate The input's rate in Hz.
        /// @param now_seconds The time on a clock that only moves forward.
        void update(const Listen& listen, double sample_rate, double now_seconds);

        /// @brief Forgets the note, for another input.
        void reset() noexcept;

        /// @brief Reads the note, or nullopt when nothing has sounded lately.
        std::optional<Note> note() const;

        /// @brief Reads the frequency behind note(), in Hz; 0 without one.
        double frequency_hz() const noexcept;

    private:
        std::vector<float> samples_;
        double frequency_hz_ = 0.0;
        double measured_at_ = -1.0;
        double heard_at_ = 0.0;
};

/**************************************************************************/
/* speaker_excursion.hpp                                                  */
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
 * @file speaker_excursion.hpp
 * @brief Declares what a loudspeaker's motor and suspension do to a loud signal.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <optional>

#include <SushiDSP/foundation/core/rt_swap_slot.hpp>
#include <SushiDSP/nodes/cabinet/speaker_motion.hpp>

namespace SushiDSP
{
    /// @brief Follows a voice coil through its gap and returns the voltage a linear speaker would
    /// need to move the same way, so the cabinet's response behind it stays linear.
    /// @see docs/design/SUSHIDSP/COMPUTED_CABINETS.md
    class SpeakerExcursion
    {
        public:
            /// @brief Fits the speaker to a sample rate.
            explicit SpeakerExcursion(double sample_rate);

            /// @brief Hands the audio thread another speaker, or none. Control thread only.
            void publish(const std::optional<SpeakerMotion>& motion);

            /// @brief Frees the speakers the audio thread has moved past. Control thread only.
            void reclaim();

            /// @brief Plays a block; without a speaker the block passes unchanged. The buffers may
            /// be the same.
            void process(const float* input, float* output, std::uint32_t frames) noexcept;

            /// @brief Brings the cone to rest.
            void reset() noexcept;

        private:
            double step_;               ///< Holds the time between two samples.
            double displacement_ = 0.0; ///< Holds how far the coil is out, in metres.
            double speed_ = 0.0;        ///< Holds how fast it moves, in metres a second.
            RtSwapSlot<SpeakerMotion> slot_;
    };
} // namespace SushiDSP

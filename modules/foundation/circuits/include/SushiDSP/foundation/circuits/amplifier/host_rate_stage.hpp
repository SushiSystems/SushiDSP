/**************************************************************************/
/* host_rate_stage.hpp                                                    */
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
 * @file host_rate_stage.hpp
 * @brief Declares the linear parts of an amplifier that run outside its oversampled region.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <optional>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

namespace SushiDSP
{
    /// @brief A linear part of an amplifier, which makes no harmonics and so runs at the host's
    /// rate. Every call after construction runs on the audio thread and allocates nothing.
    class HostRateStage
    {
        public:
            virtual ~HostRateStage() = default;

            /// @brief Moves the knobs.
            virtual void apply_knobs(const PanelValues& panel) = 0;

            /// @brief Renders samples in place.
            virtual void process(float* samples, std::uint32_t count) = 0;

            /// @brief Returns every filter to rest.
            virtual void reset() = 0;
    };

    /// @brief The parts on either side of an amplifier's oversampled region; an empty one is a
    /// wire.
    struct HostRateStages
    {
            std::optional<Biquad> input_filter;            ///< In front of the preamplifier.
            std::unique_ptr<HostRateStage> master_section; ///< Behind the power amplifier.
    };
} // namespace SushiDSP

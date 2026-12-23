/**************************************************************************/
/* fet_limiter.hpp                                                        */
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
 * @file fet_limiter.hpp
 * @brief Declares the limiter, a rack unit, and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>
#include <SushiDSP/foundation/math/oversampler.hpp>
#include <SushiDSP/foundation/math/smoothed_parameter.hpp>
#include <SushiDSP/nodes/fet_limiter/gain_cell.hpp>

namespace SushiDSP
{
    /// @brief The limiter: a gain, the gain cell inside a 4x-oversampled region and a level. The
    /// threshold is fixed, so the input control says how hard the unit works.
    class FetLimiter final : public AudioNode
    {
        public:
            /// @brief Builds the unit with every control at its start.
            FetLimiter() = default;

            void prepare(const PrepareInfo& info) override;
            void process(ProcessContext& context) override;
            PortLayout ports() const override;
            void reset() override;

            /// @brief Returns the oversampler's round trip; 0 before prepare().
            std::uint32_t latency_samples() const override;

            const char* type_id() const override;
            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief Lists the parameters, one row each.
            static const ParameterTable<FetLimiter, 5>& parameters();

        private:
            /// @brief Returns what the controls set in the circuit.
            fet_limiter::Settings settings() const noexcept;

            SmoothedParameter input_gain_{1.0f};
            SmoothedParameter output_gain_{1.0f};
            float input_db_ = 0.0f;
            float output_db_ = 0.0f;
            float attack_us_ = 200.0f;
            float release_ms_ = 250.0f;
            float ratio_ = 0.0f;

            fet_limiter::GainCell cell_;
            std::unique_ptr<Oversampler4x> oversampler_;
            std::vector<float> scratch_;
            std::vector<float> shaped_;
    };

    /// @brief Returns the limiter's registration, "sushidsp.fet_limiter".
    const NodeDescriptor& fet_limiter_descriptor();
} // namespace SushiDSP

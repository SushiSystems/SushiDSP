/**************************************************************************/
/* noise_gate.hpp                                                         */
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
 * @file noise_gate.hpp
 * @brief Declares the noise gate pedal node and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/noise_gate/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_bank.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>

namespace SushiDSP
{
    namespace NoiseGateParts
    {
        class GateDetector;
        class GateGain;
    } // namespace NoiseGateParts

    /// @brief A noise gate without look-ahead: a filtered detector with hysteresis and hold, and
    /// a release that quickens when the string is muted instead of ringing out.
    class NoiseGate final : public AudioNode
    {
        public:
            /// @brief The size of the panel.
            static constexpr std::size_t K_PARAMETER_COUNT = 6;

            NoiseGate();
            ~NoiseGate() override;

            void prepare(const PrepareInfo& info) override;
            void process(ProcessContext& context) override;
            PortLayout ports() const override;
            void reset() override;

            /// @brief Returns "sushidsp.noise_gate".
            const char* type_id() const override;

            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief Returns the panel's rows, built once on first use.
            static const ParameterTable<NoiseGate, K_PARAMETER_COUNT>& parameters();

        private:
            friend class BankedParameters<NoiseGate, K_PARAMETER_COUNT>;

            /// @brief Returns the panel's store.
            ParameterBank<K_PARAMETER_COUNT>& parameter_bank()
            {
                return bank_;
            }

            /// @brief Returns the panel's store.
            const ParameterBank<K_PARAMETER_COUNT>& parameter_bank() const
            {
                return bank_;
            }

            /// @brief The panel.
            ParameterBank<K_PARAMETER_COUNT> bank_;

            /// @brief One millisecond, in samples; prepare() sets it.
            float samples_per_ms_ = 48.0f;

            /// @brief The detector; null before prepare().
            std::unique_ptr<NoiseGateParts::GateDetector> detector_;

            /// @brief The gain; null before prepare().
            std::unique_ptr<NoiseGateParts::GateGain> gain_;
    };

    /// @brief Returns the descriptor of "sushidsp.noise_gate".
    const NodeDescriptor& noise_gate_descriptor();
} // namespace SushiDSP

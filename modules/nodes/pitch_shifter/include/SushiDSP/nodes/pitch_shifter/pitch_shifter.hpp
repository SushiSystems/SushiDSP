/**************************************************************************/
/* pitch_shifter.hpp                                                      */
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
 * @file pitch_shifter.hpp
 * @brief Declares the pitch shifter pedal node and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/pitch_shifter/README.md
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
    namespace PitchShifterParts
    {
        class SplicingShifter;
    }

    /// @brief A polyphonic pitch shifter over an octave either way that reads its input at the
    /// new pitch and splices the reader back where the string's own period matches.
    class PitchShifter final : public AudioNode
    {
        public:
            /// @brief The size of the panel.
            static constexpr std::size_t K_PARAMETER_COUNT = 4;

            PitchShifter();
            ~PitchShifter() override;

            void prepare(const PrepareInfo& info) override;
            void process(ProcessContext& context) override;
            PortLayout ports() const override;
            void reset() override;

            /// @brief Returns the interpolation kernel's delay, the least the input is heard after.
            std::uint32_t latency_samples() const override;

            /// @brief Returns "sushidsp.pitch_shifter".
            const char* type_id() const override;

            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief Returns the panel's rows, built once on first use.
            static const ParameterTable<PitchShifter, K_PARAMETER_COUNT>& parameters();

        private:
            friend class BankedParameters<PitchShifter, K_PARAMETER_COUNT>;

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

            /// @brief The engine; null before prepare().
            std::unique_ptr<PitchShifterParts::SplicingShifter> shifter_;
    };

    /// @brief Returns the descriptor of "sushidsp.pitch_shifter".
    const NodeDescriptor& pitch_shifter_descriptor();
} // namespace SushiDSP

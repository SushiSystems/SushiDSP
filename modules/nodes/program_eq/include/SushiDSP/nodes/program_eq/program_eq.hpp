/**************************************************************************/
/* program_eq.hpp                                                         */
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
 * @file program_eq.hpp
 * @brief Declares the program equalizer, a rack unit, and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>
#include <SushiDSP/foundation/math/smoothed_parameter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq_circuit.hpp>

namespace SushiDSP
{
    /// @brief The program equalizer: one passive network with a low shelf that boosts and cuts at
    /// once, a resonant high boost and a high cut, followed by the gain that makes up its loss.
    class ProgramEq final : public AudioNode
    {
        public:
            /// @brief Builds the unit with every control at rest.
            ProgramEq();

            void prepare(const PrepareInfo& info) override;
            void process(ProcessContext& context) override;
            PortLayout ports() const override;
            void reset() override;

            /// @brief Returns 0: the network runs at the host's rate and holds nothing back.
            std::uint32_t latency_samples() const override;

            const char* type_id() const override;
            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief Lists the parameters, one row each.
            static const ParameterTable<ProgramEq, 9>& parameters();

        private:
            /// @brief Names the smoothed turns, in the order they are kept.
            enum Turn : std::size_t
            {
                kTurnLowBoost,
                kTurnLowCut,
                kTurnHighBoost,
                kTurnBandwidth,
                kTurnHighCut,
                kTurnCount
            };

            /// @brief Returns a parameter row for one of the five turns.
            template <Turn turn>
            static ParameterBinding<ProgramEq> turn_row(const char* id, const char* label,
                                                    float start);

            /// @brief Returns where the switches are asked to stand.
            program_eq::Switches wanted() const noexcept;

            /// @brief Reads the turns a number of samples further on.
            program_eq::Knobs advance(std::uint32_t samples);

            /// @brief Starts to fade into a network with the switches asked for, when they moved.
            void follow_switches(const program_eq::Knobs& knobs);

            double sample_rate_ = 48000.0;
            std::array<SmoothedParameter, kTurnCount> turns_;
            SmoothedParameter output_gain_{1.0f};
            float output_db_ = 0.0f;
            std::atomic<float> low_{2.0f};
            std::atomic<float> high_{2.0f};
            std::atomic<float> high_cut_{1.0f};

            std::array<program_eq::Network, 2> networks_;
            std::size_t playing_ = 0;
            program_eq::Switches standing_;
            std::uint32_t fade_length_ = 1;
            std::uint32_t fade_left_ = 0;
            bool ready_ = false;
    };

    /// @brief Returns the program equalizer's registration, "sushidsp.program_eq".
    const NodeDescriptor& program_eq_descriptor();
} // namespace SushiDSP

/**************************************************************************/
/* blank_gear.hpp                                                         */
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
 * @file blank_gear.hpp
 * @brief Declares what gear without a stock circuit runs a person's programs in.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/program_slot.hpp>
#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/bench_built_gear.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/parameter_bank.hpp>
#include <SushiDSP/foundation/core/parameter_table.hpp>
#include <SushiDSP/foundation/core/program_fronted_gear.hpp>

namespace SushiDSP
{
    namespace BlankGearParts
    {
        class ProgramPanel;
        class RunRate;
    } // namespace BlankGearParts

    /// @brief Runs a row of programs under numbered knobs. An empty socket passes the signal on, so
    /// the gear without a program is a wire.
    class BlankGear : public AudioNode, public BenchBuiltGear, public ProgramFrontedGear
    {
        public:
            /// @brief How many knobs the panel has, all in [0, 1]: "knob_1" to "knob_16".
            static constexpr std::size_t K_KNOB_COUNT = 16;

            ~BlankGear() override;

            /// @brief Takes the programs over and moves every knob to where they want it.
            void modify(GearModification modification) override;

            const std::vector<ProgramKnob>& program_knobs() const override;

            void prepare(const PrepareInfo& info) override;
            void process(ProcessContext& context) override;
            void reset() override;
            PortLayout ports() const override;
            std::uint32_t latency_samples() const override;
            const char* type_id() const override;
            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;
            void set_parameter_for_audio_thread(std::uint16_t index, float value) override;

            /// @brief Returns the panel's rows, built once on first use.
            static const ParameterTable<BlankGear, K_KNOB_COUNT>& parameters();

        protected:
            /// @param type_id The product's registered id; it outlives the node.
            /// @param sockets The gear's sockets, in the order the signal meets them.
            BlankGear(const char* type_id, std::vector<GearSocket> sockets);

        private:
            friend class BankedParameters<BlankGear, K_KNOB_COUNT>;

            /// @brief Reports whether a socket runs in the part of the gear this node is.
            /// @param socket Index into the sockets the gear was built with.
            [[nodiscard]] virtual bool runs(std::size_t socket) const = 0;

            /// @brief Returns the panel's store.
            ParameterBank<K_KNOB_COUNT>& parameter_bank()
            {
                return bank_;
            }

            /// @brief Returns the panel's store.
            const ParameterBank<K_KNOB_COUNT>& parameter_bank() const
            {
                return bank_;
            }

            /// @brief The product's registered id.
            const char* type_id_;

            /// @brief The sockets, in the order the signal meets them.
            std::vector<GearSocket> places_;

            /// @brief The numbered knobs.
            ParameterBank<K_KNOB_COUNT> bank_;

            /// @brief The programs' knobs behind them.
            std::unique_ptr<BlankGearParts::ProgramPanel> panel_;

            /// @brief The rate the programs run at; prepare() chooses it.
            std::unique_ptr<BlankGearParts::RunRate> rate_;

            /// @brief The program at each socket.
            std::vector<ProgramSlot> slots_;

            /// @brief The block at the programs' rate.
            std::vector<float> raised_;
    };
} // namespace SushiDSP

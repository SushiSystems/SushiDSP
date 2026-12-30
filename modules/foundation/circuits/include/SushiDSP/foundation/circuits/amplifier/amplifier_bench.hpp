/**************************************************************************/
/* amplifier_bench.hpp                                                    */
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
 * @file amplifier_bench.hpp
 * @brief Declares the bench an amplifier is built on, with a person's changes.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_inserts.hpp>
#include <SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp>
#include <SushiDSP/foundation/circuits/amplifier/gear_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/open_loop_power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage_selector.hpp>
#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>

namespace SushiDSP
{
    /// @brief Holds what an amplifier asks for while it is built: beside its parts, the program at
    /// each socket or the stock part. Control thread only.
    class AmplifierBench final : public GearBench
    {
        public:
            /// @param loop_full_scale_volts The loop voltage a full-scale sample stands for.
            /// @see GearBench for the others.
            AmplifierBench(const GearModification& modification, double sample_rate,
                           std::uint32_t max_samples, const PanelControls& controls,
                           float loop_full_scale_volts);

            /// @brief Builds one stage or network at the stages' rate from the drawing's components
            /// with the person's changes.
            /// @param group What the place is called, e.g. "V1A".
            template <typename Stage, typename Components>
            [[nodiscard]] Stage build(const std::string& group, Components drawn)
            {
                return Stage(sample_rate(), fitted(parts(), group, std::move(drawn)));
            }

            /// @brief Returns the program in the socket "preamp" as the only channel, or nothing
            /// where the stock channels stand.
            [[nodiscard]] std::vector<std::unique_ptr<PanelStage>> whole_preamp();

            /// @brief Returns the program in a channel's socket, or the stock channel built on this
            /// bench.
            /// @param socket The socket's id, e.g. "channel_1".
            /// @param label What a person reads for it.
            /// @param arguments What the stock channel takes behind the bench.
            template <typename Channel, typename... Arguments>
            [[nodiscard]] std::unique_ptr<PanelStage> channel(const char* socket, const char* label,
                                                              Arguments... arguments)
            {
                std::unique_ptr<PanelStage> written = replaced_channel(socket, label);
                if (written == nullptr)
                {
                    written = std::make_unique<Channel>(*this, arguments...);
                }
                return written;
            }

            /// @brief Returns what stands behind the loop: the program in the socket "loop_return",
            /// or the stock stage built on this bench.
            template <typename LoopReturn>
            [[nodiscard]] std::vector<std::unique_ptr<PanelStage>> loop_return()
            {
                std::vector<std::unique_ptr<PanelStage>> stages;
                stages.push_back(replaced_loop_return());
                if (stages.front() == nullptr)
                {
                    stages.front() = std::make_unique<LoopReturn>(*this);
                }
                return stages;
            }

            /// @brief Returns the relay that chooses between stages.
            [[nodiscard]] PanelStageSelector
            selector(std::vector<std::unique_ptr<PanelStage>> stages) const;

            /// @brief Builds the power amplifier from the drawing's components.
            [[nodiscard]] PowerAmplifier power_amplifier(PowerAmplifierComponents drawn);

            /// @brief Builds the power amplifier of a model without its global feedback.
            [[nodiscard]] OpenLoopPowerAmplifier power_amplifier(OpenLoopPowerComponents drawn);

            /// @brief Returns the programs between the amplifier's parts.
            [[nodiscard]] AmplifierInserts inserts();

        private:
            /// @brief Returns the program in place of a channel, or nullptr.
            std::unique_ptr<PanelStage> replaced_channel(const char* socket, const char* label);

            /// @brief Returns the program in place of what stands behind the loop, or nullptr.
            std::unique_ptr<PanelStage> replaced_loop_return();

            /// @brief The loop voltage a full-scale sample stands for.
            float loop_volts_;
    };
} // namespace SushiDSP

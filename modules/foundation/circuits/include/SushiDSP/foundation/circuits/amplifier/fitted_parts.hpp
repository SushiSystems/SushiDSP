/**************************************************************************/
/* fitted_parts.hpp                                                       */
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
 * @file fitted_parts.hpp
 * @brief Declares how each network's and each stage's parts pass over a bench.
 * @author Mustafa Garip
 */

#pragma once

#include <string>

#include <SushiDSP/foundation/circuits/amplifier/open_loop_power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/fmv_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/networks/master_control.hpp>
#include <SushiDSP/foundation/circuits/slider_bus_equalizer.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_feedback_triode_stage.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

namespace SushiDSP
{
    /// @name Returns the drawing's components with a person's changes. Every part that is there is
    /// noted on the bench under the group. Control thread only.
    /// @{
    [[nodiscard]] BiasedTriodeComponents fitted(PartBench& bench, const std::string& group,
                                                BiasedTriodeComponents drawn);
    [[nodiscard]] PlateFeedbackComponents fitted(PartBench& bench, const std::string& group,
                                                 PlateFeedbackComponents drawn);
    [[nodiscard]] CoupledDividerComponents fitted(PartBench& bench, const std::string& group,
                                                  CoupledDividerComponents drawn);
    [[nodiscard]] GainControlComponents fitted(PartBench& bench, const std::string& group,
                                               GainControlComponents drawn);
    [[nodiscard]] LoadedToneStackComponents fitted(PartBench& bench, const std::string& group,
                                                   LoadedToneStackComponents drawn);
    [[nodiscard]] MasterControlComponents fitted(PartBench& bench, const std::string& group,
                                                 MasterControlComponents drawn);
    [[nodiscard]] SliderBusEqualizer::Components fitted(PartBench& bench, const std::string& group,
                                                        SliderBusEqualizer::Components drawn);
    [[nodiscard]] FmvComponents fitted(PartBench& bench, const std::string& group,
                                       FmvComponents drawn);
    [[nodiscard]] PowerTubePreset fitted(PartBench& bench, const std::string& group,
                                         const PowerTubePreset& drawn, PowerTubeKind drawn_kind);
    /// @}

    /// @brief Returns an output transformer with a person's changes, noted under its name.
    [[nodiscard]] OutputTransformerComponents fitted(PartBench& bench,
                                                     OutputTransformerComponents drawn);

    /// @brief Returns a supply with a person's changes, noted under "Power supply".
    [[nodiscard]] SupplySag fitted(PartBench& bench, SupplySag drawn);

    /// @brief Returns a power amplifier's components with a person's changes, noted under the
    /// groups "Phase inverter", "Power tubes", "Output transformer", "Power supply" and
    /// "Speaker".
    [[nodiscard]] PowerAmplifierComponents fitted(PartBench& bench, PowerAmplifierComponents drawn);

    /// @brief Returns an open-loop power amplifier's components with a person's changes, noted under
    /// the same groups but "Speaker".
    [[nodiscard]] OpenLoopPowerComponents fitted(PartBench& bench, OpenLoopPowerComponents drawn);
} // namespace SushiDSP

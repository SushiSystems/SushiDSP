/**************************************************************************/
/* panel_stage_selector.cpp                                               */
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
 * @file panel_stage_selector.cpp
 * @brief Implements the fades around a change of amplifier part.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/amplifier/panel_stage_selector.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace SushiDSP
{
    namespace
    {
        /// @brief How long each half of a change takes, in seconds.
        constexpr double K_FADE_SECONDS = 0.004;
    } // namespace

    PanelStageSelector::PanelStageSelector(double sample_rate,
                                           std::vector<std::unique_ptr<PanelStage>> stages)
        : stages_(std::move(stages)),
          fade_step_(static_cast<float>(1.0 / (K_FADE_SECONDS * sample_rate)))
    {
    }

    std::size_t PanelStageSelector::chosen_from(std::size_t wanted) const
    {
        return std::min(wanted, stages_.size() - 1);
    }

    bool PanelStageSelector::has_settled(std::size_t wanted, const PanelValues& panel) const
    {
        return stages_.empty() || (started_ && chosen_from(wanted) == active_ &&
                                   stages_[active_]->switch_positions(panel) == applied_switches_);
    }

    void PanelStageSelector::activate(std::size_t wanted, const PanelValues& panel)
    {
        active_ = wanted;
        PanelStage& stage = *stages_[wanted];
        applied_switches_ = stage.switch_positions(panel);
        stage.apply_switches(panel);
        stage.apply_knobs(panel);
        stage.reset();
        started_ = true;
    }

    void PanelStageSelector::process(std::size_t wanted, const PanelValues& panel,
                                     const float* input, float* output, std::uint32_t samples)
    {
        if (stages_.empty())
        {
            if (input != output)
            {
                std::copy_n(input, samples, output);
            }
            return;
        }
        const std::size_t chosen = chosen_from(wanted);
        if (!started_)
        {
            activate(chosen, panel);
        }

        while (samples > 0)
        {
            const bool changes = !has_settled(wanted, panel);
            if (changes && level_ <= 0.0f)
            {
                activate(chosen, panel);
                continue;
            }

            PanelStage& stage = *stages_[active_];
            if (!changes)
            {
                stage.apply_knobs(panel);
            }

            const float target = changes ? 0.0f : 1.0f;
            std::uint32_t run = samples;
            if (level_ != target)
            {
                const float steps = std::ceil(std::fabs(target - level_) / fade_step_);
                run = std::min(samples, std::max(1u, static_cast<std::uint32_t>(steps)));
            }
            stage.process(input, output, run);
            if (level_ != target)
            {
                const float step = changes ? -fade_step_ : fade_step_;
                for (std::uint32_t i = 0; i < run; ++i)
                {
                    level_ = std::clamp(level_ + step, 0.0f, 1.0f);
                    output[i] *= level_;
                }
            }
            input += run;
            output += run;
            samples -= run;
        }
    }

    void PanelStageSelector::reset()
    {
        for (const std::unique_ptr<PanelStage>& stage : stages_)
        {
            stage->reset();
        }
        level_ = 1.0f;
        started_ = false;
    }

    void PanelStageSelector::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (const std::unique_ptr<PanelStage>& stage : stages_)
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP

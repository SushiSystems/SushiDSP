/**************************************************************************/
/* program_stage.cpp                                                      */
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
 * @file program_stage.cpp
 * @brief Implements the part of an amplifier that a person's own code is.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/amplifier/program_stage.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace SushiDSP
{
    ProgramStage::ProgramStage(const GearProgram& program, double sample_rate,
                               std::uint32_t max_samples, const PanelControls& controls,
                               const ProgramLevels& levels,
                               std::shared_ptr<std::atomic<bool>> stopped)
        : running_(program.start(sample_rate, max_samples)), knobs_(program.knobs(), controls),
          levels_(levels), stopped_(std::move(stopped)), runs_(running_ != nullptr)
    {
        if (!runs_)
        {
            stopped_->store(true, std::memory_order_relaxed);
            return;
        }
        const std::vector<ProgramKnob>& knobs = program.knobs();
        for (std::size_t knob = 0; knob < knobs.size(); ++knob)
        {
            running_->set_knob(knob, knobs[knob].default_value);
        }
    }

    std::uint32_t ProgramStage::switch_positions(const PanelValues& panel) const
    {
        return knobs_.channel(panel);
    }

    void ProgramStage::apply_switches(const PanelValues&)
    {
    }

    void ProgramStage::apply_knobs(const PanelValues& panel)
    {
        if (runs_)
        {
            knobs_.apply(panel, *running_);
        }
    }

    void ProgramStage::process(const float* input, float* output, std::uint32_t samples)
    {
        if (runs_)
        {
            std::transform(input, input + samples, output,
                           [this](float sample)
                           {
                               return sample / levels_.input_units;
                           });
            runs_ = running_->process(output, output, samples) &&
                    std::all_of(output, output + samples,
                                [](float sample)
                                {
                                    return std::isfinite(sample);
                                });
            if (!runs_)
            {
                stopped_->store(true, std::memory_order_relaxed);
            }
        }
        if (!runs_)
        {
            std::fill_n(output, samples, 0.0f);
            return;
        }
        std::transform(output, output + samples, output,
                       [this](float sample)
                       {
                           return sample * levels_.output_units;
                       });
    }

    void ProgramStage::reset()
    {
        if (runs_)
        {
            running_->reset();
        }
    }

    void ProgramStage::take_newton_tally(NewtonRaphsonSolver::Tally&) noexcept
    {
    }
} // namespace SushiDSP

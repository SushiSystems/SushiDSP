/**************************************************************************/
/* blank_gear.cpp                                                         */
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
 * @file blank_gear.cpp
 * @brief Implements what gear without a stock circuit runs programs in.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/blank_gear/blank_gear.hpp>

#include <algorithm>
#include <utility>

#include <SushiDSP/foundation/circuits/amplifier/gear_bench.hpp>

#include "program_panel.hpp"
#include "run_rate.hpp"

namespace SushiDSP
{
    namespace
    {
        /// @brief The time a moved knob takes to reach 63 % of the way.
        constexpr double K_SMOOTHING_MS = 20.0;

        /// @brief Returns the numbered knobs.
        const std::array<ParameterDescriptor, BlankGear::K_KNOB_COUNT>& descriptors()
        {
            static constexpr std::array<const char*, BlankGear::K_KNOB_COUNT> K_IDS{
                "knob_1",  "knob_2",  "knob_3",  "knob_4",  "knob_5",  "knob_6",
                "knob_7",  "knob_8",  "knob_9",  "knob_10", "knob_11", "knob_12",
                "knob_13", "knob_14", "knob_15", "knob_16"};
            static constexpr std::array<const char*, BlankGear::K_KNOB_COUNT> K_LABELS{
                "Knob 1",  "Knob 2",  "Knob 3",  "Knob 4",  "Knob 5",  "Knob 6",
                "Knob 7",  "Knob 8",  "Knob 9",  "Knob 10", "Knob 11", "Knob 12",
                "Knob 13", "Knob 14", "Knob 15", "Knob 16"};
            static const std::array<ParameterDescriptor, BlankGear::K_KNOB_COUNT> rows = []
            {
                std::array<ParameterDescriptor, BlankGear::K_KNOB_COUNT> built{};
                for (std::size_t knob = 0; knob < built.size(); ++knob)
                {
                    built[knob] = {K_IDS[knob], K_LABELS[knob],    0.0f, 1.0f,
                                   0.5f,        ParamKind::Linear, ""};
                }
                return built;
            }();
            return rows;
        }
    } // namespace

    BlankGear::BlankGear(const char* type_id, std::vector<GearSocket> sockets)
        : type_id_(type_id), places_(std::move(sockets)), bank_(descriptors()),
          panel_(std::make_unique<BlankGearParts::ProgramPanel>())
    {
    }

    BlankGear::~BlankGear() = default;

    void BlankGear::modify(GearModification modification)
    {
        BenchBuiltGear::modify(std::move(modification));
        panel_ =
            std::make_unique<BlankGearParts::ProgramPanel>(places_, BenchBuiltGear::modification());
        for (std::size_t knob = 0; knob < panel_->knobs().size(); ++knob)
        {
            bank_.set(knob, panel_->default_position(knob));
        }
    }

    const std::vector<ProgramKnob>& BlankGear::program_knobs() const
    {
        return panel_->knobs();
    }

    void BlankGear::prepare(const PrepareInfo& info)
    {
        bank_.prepare(info.sample_rate, K_SMOOTHING_MS);

        std::uint32_t wanted = 1;
        for (const auto& [socket, program] : modification().programs)
        {
            wanted = std::max(wanted, program == nullptr ? 1u : program->oversampling());
        }
        rate_ = BlankGearParts::make_run_rate(wanted, info.max_block);
        raised_.assign(static_cast<std::size_t>(info.max_block) * rate_->factor(), 0.0f);

        GearBench bench(modification(), info.sample_rate * rate_->factor(),
                        info.max_block * rate_->factor(), panel_->controls());
        slots_.clear();
        for (const GearSocket& place : places_)
        {
            slots_.emplace_back(bench.program(place, {1.0f, 1.0f}));
        }
        adopt(bench);
    }

    void BlankGear::process(ProcessContext& context)
    {
        bank_.advance(context.frames);
        const PanelValues panel(bank_.values());
        const std::uint32_t samples = context.frames * rate_->factor();
        const float* signal = rate_->raise(context.inputs[0], context.frames);
        for (std::size_t socket = 0; socket < slots_.size(); ++socket)
        {
            if (runs(socket))
            {
                signal = slots_[socket].run(panel, signal, raised_.data(), samples);
            }
        }
        if (signal != raised_.data())
        {
            std::copy_n(signal, samples, raised_.data());
        }
        rate_->lower(raised_.data(), context.frames, context.outputs[0]);
    }

    void BlankGear::reset()
    {
        for (ProgramSlot& slot : slots_)
        {
            slot.reset();
        }
        if (rate_ != nullptr)
        {
            rate_->reset();
        }
    }

    PortLayout BlankGear::ports() const
    {
        return {1, 1};
    }

    std::uint32_t BlankGear::latency_samples() const
    {
        return rate_ == nullptr ? 0u : rate_->latency_samples();
    }

    const char* BlankGear::type_id() const
    {
        return type_id_;
    }

    const ParameterTable<BlankGear, BlankGear::K_KNOB_COUNT>& BlankGear::parameters()
    {
        static const ParameterTable<BlankGear, K_KNOB_COUNT> table =
            BankedParameters<BlankGear, K_KNOB_COUNT>::table(descriptors());
        return table;
    }

    float BlankGear::get_parameter(const char* id) const
    {
        return parameters().read(*this, id);
    }

    void BlankGear::set_parameter_for_control_thread(const char* id, float value)
    {
        parameters().write(*this, id, value);
    }

    void BlankGear::set_parameter_for_audio_thread(std::uint16_t index, float value)
    {
        parameters().write(*this, index, value);
    }
} // namespace SushiDSP

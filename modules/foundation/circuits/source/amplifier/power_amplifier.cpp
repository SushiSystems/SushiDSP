/**************************************************************************/
/* power_amplifier.cpp                                                    */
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
 * @file power_amplifier.cpp
 * @brief Implements the push-pull power amplifier's stages in signal order.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>

#include <algorithm>
#include <cassert>

namespace SushiDSP
{
    PowerAmplifier::PowerAmplifier(double sample_rate, const PowerAmplifierComponents& components)
        : sample_rate_(sample_rate), components_(components),
          loop_(sample_rate, components.speaker, components.forward_gain),
          inverter_(make_long_tailed_pair(components.inverter)),
          transformer_(sample_rate, components.transformer.low_rolloff_hz,
                       components.transformer.leakage_hz, components.transformer.saturation_drive),
          sag_(sample_rate, components.supplies.front().amount,
               components.supplies.front().recovery_seconds),
          supply_level_(components.supplies.front().level)
    {
        assert(!components.tube_pairs.empty() && components.tube_pairs.size() <= 16);

        pairs_.reserve(components.tube_pairs.size());
        for (const TubePair& pair : components.tube_pairs)
        {
            const PlateSwing& swing = pair.tubes.plate_swing;
            const float full_travel =
                swing.headroom_to_supply_volts + swing.headroom_to_bottom_volts;
            pairs_.push_back(Pair{PentodeStage(pair.tubes), PentodeStage(pair.tubes),
                                  K_FULL_CLIP_UNITS * pair.output_share / full_travel});
        }
        apply(PowerAmplifierSettings{});
    }

    void PowerAmplifier::apply(const PowerAmplifierSettings& settings)
    {
        loop_.set_divider(settings.feedback);
        loop_.set_closed(settings.feedback_closed);
        if (settings.inverter_low_pass_hz != applied_low_pass_hz_)
        {
            inverter_low_pass_.set_one_pole_low_pass(sample_rate_, settings.inverter_low_pass_hz);
            applied_low_pass_hz_ = settings.inverter_low_pass_hz;
        }
        if (settings.supply != supply_)
        {
            const SupplySag& supply =
                components_.supplies[std::min(settings.supply, components_.supplies.size() - 1)];
            sag_ = PowerSupplySagStage(sample_rate_, supply.amount, supply.recovery_seconds);
            supply_level_ = supply.level;
            supply_ = settings.supply;
        }
        halves_ = settings.halves;
    }

    void PowerAmplifier::process(float* samples, std::uint32_t count)
    {
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const float grid = inverter_low_pass_.process_sample(loop_.process_sample(samples[i]));
            const LongTailedPair::Plates plates = inverter_.process_sample(grid, 0.0f);

            float primary = 0.0f;
            for (std::size_t index = 0; index < pairs_.size(); ++index)
            {
                Pair& pair = pairs_[index];
                const std::uint32_t running = halves_ >> (2 * index);
                if ((running & 1u) != 0u)
                {
                    primary += pair.a.process_sample(plates.a) * pair.to_transformer;
                }
                if ((running & 2u) != 0u)
                {
                    primary -= pair.b.process_sample(plates.b) * pair.to_transformer;
                }
            }
            samples[i] = sag_.process_sample(transformer_.process_sample(primary)) * supply_level_;
        }
    }

    void PowerAmplifier::reset()
    {
        loop_.reset();
        inverter_low_pass_.reset();
        inverter_.reset();
        for (Pair& pair : pairs_)
        {
            pair.a.reset();
            pair.b.reset();
        }
        transformer_.reset();
        sag_.reset();
    }

    void PowerAmplifier::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        inverter_.take_newton_tally(into);
        for (Pair& pair : pairs_)
        {
            pair.a.take_newton_tally(into);
            pair.b.take_newton_tally(into);
        }
    }
} // namespace SushiDSP

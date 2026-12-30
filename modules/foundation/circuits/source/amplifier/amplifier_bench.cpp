/**************************************************************************/
/* amplifier_bench.cpp                                                    */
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
 * @file amplifier_bench.cpp
 * @brief Implements the bench an amplifier is built on.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>

#include <utility>

namespace SushiDSP
{
    AmplifierBench::AmplifierBench(const GearModification& modification, double sample_rate,
                                   std::uint32_t max_samples, const PanelControls& controls,
                                   float loop_full_scale_volts)
        : GearBench(modification, sample_rate, max_samples, controls),
          loop_volts_(loop_full_scale_volts)
    {
    }

    std::unique_ptr<PanelStage> AmplifierBench::replaced_channel(const char* socket,
                                                                 const char* label)
    {
        return program({socket, label, false}, {1.0f, loop_volts_});
    }

    std::unique_ptr<PanelStage> AmplifierBench::replaced_loop_return()
    {
        return program({"loop_return", "Behind the loop", false}, {loop_volts_, loop_volts_});
    }

    std::vector<std::unique_ptr<PanelStage>> AmplifierBench::whole_preamp()
    {
        std::vector<std::unique_ptr<PanelStage>> channels;
        std::unique_ptr<PanelStage> written = replaced_channel("preamp", "Whole preamp");
        if (written != nullptr)
        {
            channels.push_back(std::move(written));
        }
        return channels;
    }

    PanelStageSelector
    AmplifierBench::selector(std::vector<std::unique_ptr<PanelStage>> stages) const
    {
        return PanelStageSelector(sample_rate(), std::move(stages));
    }

    PowerAmplifier AmplifierBench::power_amplifier(PowerAmplifierComponents drawn)
    {
        return PowerAmplifier(sample_rate(), fitted(parts(), std::move(drawn)));
    }

    OpenLoopPowerAmplifier AmplifierBench::power_amplifier(OpenLoopPowerComponents drawn)
    {
        return OpenLoopPowerAmplifier(sample_rate(), fitted(parts(), std::move(drawn)));
    }

    AmplifierInserts AmplifierBench::inserts()
    {
        const float clip = PowerAmplifier::K_FULL_CLIP_UNITS;
        const ProgramLevels jack{1.0f, 1.0f}, loop{loop_volts_, loop_volts_}, speaker{clip, clip};
        AmplifierInserts inserts;
        inserts.input = ProgramSlot(program({"input", "Before the preamp", true}, jack));
        inserts.send = ProgramSlot(program({"send", "Behind the preamp", true}, loop));
        inserts.power_stage =
            ProgramSlot(program({"power_amp", "Power amp", false}, {loop_volts_, clip}));
        inserts.output = ProgramSlot(program({"output", "Behind the power amp", true}, speaker));
        return inserts;
    }
} // namespace SushiDSP

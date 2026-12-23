/**************************************************************************/
/* benchmark_switched_off.cpp                                             */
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
 * @file benchmark_switched_off.cpp
 * @brief Times a block of a rig with its channels muted and with them switched off.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/reference_tone.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "applications/host_gui/path_rig.hpp"
#include "rig_controller.hpp"

namespace
{
    using SushiDSP::bench::K_BLOCK_SIZE;
    using SushiDSP::bench::K_SAMPLE_RATE;

    /// @brief Holds a rig of a pedal, an amplifier and a cabinet, with its mixer, its room and its
    /// direct path.
    class MixedRig
    {
        public:
            /// @brief Builds the rig on the node registry, at the benchmark's block.
            MixedRig()
                : built_(SushiDSP::registry_node_catalogue(), {K_SAMPLE_RATE, K_BLOCK_SIZE, 2})
            {

            }

            /// @brief Switches the cabinets' bus, the room and the direct path off or on.
            void set_on(bool cabinets, bool listener, bool direct)
            {
                const HiddenSlots& hidden = built_.applier.hidden();
                built_.rig.set_switched_off(*hidden.cabinet_bus, !cabinets);
                built_.rig.set_switched_off(*hidden.rooms.front().listener_strip, !listener);
                built_.rig.set_switched_off(*hidden.di_strip, !direct);
            }

            /// @brief Plays the reference tone through one block.
            void render() noexcept
            {
                const float* const inputs[2] = {tone_.data(), tone_.data()};
                float* const outputs[2] = {left_.data(), right_.data()};
                SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK_SIZE, 0.0};
                built_.rig.graph_slot().acquire_for_audio_thread()->process(context);
            }

        private:
            TestSupport::PathRig built_;
            std::vector<float> tone_ = SushiDSP::bench::reference_tone(K_BLOCK_SIZE);
            std::vector<float> left_ = std::vector<float>(K_BLOCK_SIZE);
            std::vector<float> right_ = std::vector<float>(K_BLOCK_SIZE);
    };

    /// @brief Times the rig with the given channels on and prints its row. A mute costs what a
    /// channel that is heard costs, so the row with every channel on is also the muted rig's.
    void report(const char* name, bool cabinets, bool listener, bool direct)
    {
        MixedRig rig;
        rig.set_on(cabinets, listener, direct);
        const auto render = [&rig]
        {
            rig.render();
        };
        SushiDSP::bench::print(SushiDSP::bench::measure_unrecorded(name, K_BLOCK_SIZE,
                                                                   K_SAMPLE_RATE, render),
                               5.33);
    }

    const SushiDSP::bench::BenchmarkRegistration K_SWITCHED_OFF_CASES{
        "SwitchedOff",
        []
        {
            report("Rig, every channel on or muted", true, true, true);
            report("Rig, room off", true, false, true);
            report("Rig, room and DI off", true, false, false);
            report("Rig, cabinets and DI off", false, true, false);
            report("Rig, only the DI on", false, false, true);
        }};
} // namespace

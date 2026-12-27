/**************************************************************************/
/* node_registry.cpp                                                      */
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
 * @file node_registry.cpp
 * @brief Implements the node catalog and the factory that builds a node by id.
 * @author Mustafa Garip
 */

#include <SushiDSP/catalog/node_registry/node_registry.hpp>

#include <cstring>

#include <SushiDSP/nodes/blank_gear/blank_amplifier.hpp>
#include <SushiDSP/nodes/blank_gear/blank_pedal.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>
#include <SushiDSP/nodes/dt3/dt3_delay.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/hv4/hv4.hpp>
#include <SushiDSP/nodes/jmc80/jmc80.hpp>
#include <SushiDSP/nodes/jmc90/jmc90.hpp>
#include <SushiDSP/nodes/mark2k/mark2k.hpp>
#include <SushiDSP/nodes/mark5k/mark5k.hpp>
#include <SushiDSP/nodes/amp5051/amp5051.hpp>
#include <SushiDSP/nodes/microphone/microphone_node.hpp>
#include <SushiDSP/nodes/noise_gate/noise_gate.hpp>
#include <SushiDSP/nodes/pitch_shifter/pitch_shifter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>
#include <SushiDSP/nodes/rektifier/rektifier.hpp>
#include <SushiDSP/nodes/room/room_node.hpp>
#include <SushiDSP/nodes/triple_krown/triple_krown.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>
#include <SushiDSP/nodes/routing/bus_node.hpp>
#include <SushiDSP/nodes/routing/channel_strip_node.hpp>
#include <SushiDSP/nodes/routing/mixer_node.hpp>
#include <SushiDSP/nodes/routing/pan_node.hpp>
#include <SushiDSP/nodes/routing/splitter_node.hpp>
#include <SushiDSP/nodes/routing/stereo_strip_node.hpp>

namespace SushiDSP
{
    const std::vector<NodeEntry>& node_registry()
    {
        static const std::vector<NodeEntry> entries{
            {&tube_dreamer_descriptor(), NodeCategory{"Distortion", NodeRole::Pedal}},
            {&jmc80_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&amp5051_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&mark2k_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&hv4_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&jmc90_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&mark5k_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&dual_rektifier_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&triple_rektifier_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&triple_krown_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&blank_amplifier_descriptor(), NodeCategory{"Amp", NodeRole::Amplifier}},
            {&dt3_descriptor(), NodeCategory{"Delay", NodeRole::Pedal}},
            {&noise_gate_descriptor(), NodeCategory{"Dynamics", NodeRole::Pedal}},
            {&pitch_shifter_descriptor(), NodeCategory{"Pitch", NodeRole::Pedal}},
            {&blank_pedal_descriptor(), NodeCategory{"Your own", NodeRole::Pedal}},
            {&program_eq_descriptor(), NodeCategory{"Equalizer", NodeRole::RackUnit}},
            {&fet_limiter_descriptor(), NodeCategory{"Dynamics", NodeRole::RackUnit}},
            {&splitter_descriptor(), NodeCategory{"Routing", NodeRole::Internal}},
            {&mixer_descriptor(), NodeCategory{"Routing", NodeRole::Internal}},
            {&pan_descriptor(), NodeCategory{"Routing", NodeRole::Internal}},
            {&channel_strip_descriptor(), NodeCategory{"Routing", NodeRole::Internal}},
            {&stereo_strip_descriptor(), NodeCategory{"Routing", NodeRole::Internal}},
            {&bus_descriptor(), NodeCategory{"Routing", NodeRole::Internal}},
            {&room::room_descriptor(), NodeCategory{"Room", NodeRole::Internal}},
            {&microphone_descriptor(), NodeCategory{"Room", NodeRole::Internal}},
            {&cabinet_descriptor(), NodeCategory{"Cabinet", NodeRole::Cabinet}},
        };
        return entries;
    }

    std::unique_ptr<AudioNode> make_node(const char* id, const PrepareInfo& info)
    {
        for (const NodeEntry& entry : node_registry())
        {
            if (std::strcmp(entry.descriptor->id, id) == 0)
            {
                return entry.descriptor->make(info);
            }
        }
        return nullptr;
    }
} // namespace SushiDSP

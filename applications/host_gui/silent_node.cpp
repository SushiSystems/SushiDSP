/**************************************************************************/
/* silent_node.cpp                                                        */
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
 * @file silent_node.cpp
 * @brief Implements the node that plays silence.
 * @author Mustafa Garip & Sushi Systems
 */

#include "silent_node.hpp"

#include <algorithm>

#include <SushiDSP/foundation/core/rig_graph.hpp>

void SilentNode::prepare(const SushiDSP::PrepareInfo&)
{

}

void SilentNode::process(SushiDSP::ProcessContext& context)
{
    if (context.port_outputs == nullptr)
    {
        std::fill_n(context.outputs[0], context.frames, 0.0f);
        return;
    }
    for (std::uint32_t port = 0; port < output_port_count(); ++port)
    {
        if (context.port_outputs[port] != nullptr)
        {
            std::fill_n(context.port_outputs[port][0], context.frames, 0.0f);
        }
    }
}

SushiDSP::PortLayout SilentNode::ports() const
{
    return {0, 1};
}

std::uint32_t SilentNode::output_port_count() const
{
    return SushiDSP::RigGraph::K_MAX_OUTPUT_PORTS;
}

std::uint32_t SilentNode::output_port_channels(std::uint32_t) const
{
    return 1;
}

float SilentNode::get_parameter(const char*) const
{
    return 0.0f;
}

void SilentNode::set_parameter_for_control_thread(const char*, float)
{

}

void SilentNode::reset()
{

}

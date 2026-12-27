/**************************************************************************/
/* gear_maker.cpp                                                         */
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
 * @file gear_maker.cpp
 * @brief Implements what builds a product with a person's changes in it.
 * @author Mustafa Garip
 */

#include "gear_maker.hpp"

#include <exception>
#include <utility>

#include <SushiDSP/foundation/core/modifiable_gear.hpp>
#include <SushiDSP/foundation/core/program_fronted_gear.hpp>
#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

namespace
{
    /// @brief Puts a design into a node; stock gear stays as it was built.
    /// @return Why a program was refused, or "".
    std::string fit(SushiDSP::AudioNode& node, const SushiDSP::GearDesign& design,
                    SushiDSP::ProgramLoader& programs)
    {
        std::string refused;
        auto* const gear = dynamic_cast<SushiDSP::ModifiableGear*>(&node);
        if (gear != nullptr && !SushiDSP::is_stock_circuit(design))
        {
            gear->modify(SushiDSP::modification_of(design, programs, refused));
        }
        return refused;
    }
} // namespace

GearMaker::GearMaker(const SushiDSP::PrepareInfo& info, const SushiDSP::NodeCatalogue& catalogue,
                     SushiDSP::ProgramLoader& programs)
    : info_(info), catalogue_(catalogue), programs_(programs)
{
}

std::unique_ptr<SushiDSP::AudioNode> GearMaker::make(const std::string& product,
                                                     const SushiDSP::GearDesign& design) const
{
    const SushiDSP::NodeDescriptor* const descriptor = catalogue_.find(product.c_str());
    std::unique_ptr<SushiDSP::AudioNode> node =
        descriptor != nullptr ? descriptor->make(info_) : nullptr;
    if (node != nullptr)
    {
        const std::string refused = fit(*node, design, programs_);
        if (!refused.empty())
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "{} plays without some of its code: {}", product,
                        refused);
        }
    }
    return node;
}

std::optional<GearInside> GearMaker::open(const std::string& product,
                                          const SushiDSP::GearDesign& design,
                                          std::string& reason_out) const
{
    const SushiDSP::NodeDescriptor* const descriptor = catalogue_.find(product.c_str());
    if (descriptor == nullptr)
    {
        reason_out = "This SushiDSP has no \"" + product + "\".";
        return std::nullopt;
    }
    const std::unique_ptr<SushiDSP::AudioNode> node = descriptor->make(info_);
    reason_out = fit(*node, design, programs_);
    if (!reason_out.empty())
    {
        return std::nullopt;
    }
    try
    {
        node->prepare(info_);
    }
    catch (const std::exception& error)
    {
        reason_out = error.what();
        return std::nullopt;
    }

    GearInside inside;
    if (const auto* const gear = dynamic_cast<const SushiDSP::ModifiableGear*>(node.get()))
    {
        inside.parts = gear->parts();
        inside.sockets = gear->sockets();
    }
    if (const auto* const fronted = dynamic_cast<const SushiDSP::ProgramFrontedGear*>(node.get()))
    {
        inside.knobs = fronted->program_knobs();
    }
    for (std::uint16_t index = 0; index < descriptor->parameter_count; ++index)
    {
        const SushiDSP::ParameterDescriptor& row = descriptor->parameters[index];
        const float start = node->get_parameter(row.id);
        if (start != row.default_value)
        {
            inside.starts[row.id] = start;
        }
    }
    return inside;
}

SushiDSP::BakeReport GearMaker::check(const std::string& product,
                                      const SushiDSP::GearDesign& design) const
{
    std::string refused;
    const SushiDSP::GearModification modification =
        SushiDSP::modification_of(design, programs_, refused);
    return SushiDSP::check_gear(*catalogue_.find(product.c_str()), modification, design.knobs);
}

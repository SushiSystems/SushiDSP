/**************************************************************************/
/* cabinet_fitter.cpp                                                     */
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
 * @file cabinet_fitter.cpp
 * @brief Implements the recipes and the boxes of the cabinets in a chain.
 * @author Mustafa Garip & Sushi Systems
 */

#include "cabinet_fitter.hpp"

#include <stdexcept>
#include <utility>

#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>

#include "cabinet_shape.hpp"
#include "host_gui_log_category.hpp"

namespace
{
    /// @brief Finds the first cabinet of the path an amplifier stands in.
    /// @return The slot, or nullopt for a path without one.
    std::optional<OpenRig::SlotId> cabinet_behind(const RigTopology& topology,
                                                  OpenRig::SlotId amplifier)
    {
        const std::optional<StageAddress> address = topology.find(amplifier);
        if (!address.has_value() || address->kind != StageKind::Amplifier)
        {
            return std::nullopt;
        }
        for (const StageAddress& stage : topology.stages())
        {
            if (stage.kind == StageKind::Cabinet && !topology.stage(stage).empty() &&
                RigTopology::path_of_cabinet(topology.chain_type(), stage.lane) == address->lane)
            {
                return topology.stage(stage).front();
            }
        }
        return std::nullopt;
    }
} // namespace

CabinetFitter::CabinetFitter(OpenRig& rig, std::string recording,
                             const SushiDSP::host::AudioFiles& files)
    : open_(rig), recording_(std::move(recording)), files_(files)
{
}

std::optional<CabinetOffer> CabinetFitter::cabinet_offer() const
{
    const bool is_open = offer_.has_value() &&
                         cabinet_behind(open_.topology(), offer_->amplifier) == offer_->cabinet;
    return is_open ? offer_ : std::nullopt;
}

void CabinetFitter::keep_cabinet() noexcept
{
    offer_.reset();
}

void CabinetFitter::take_stock_cabinet()
{
    const std::optional<CabinetOffer> offer = cabinet_offer();
    offer_.reset();
    if (!offer.has_value())
    {
        return;
    }
    open_.attempt(
        [&]
        {
            fit_room_box(offer->cabinet, offer->stock);
            write_recipe(offer->cabinet, new_cabinet(offer->stock));
        });
}

std::optional<StockCabinet> CabinetFitter::stock_in(SlotId slot) const
{
    const std::optional<SlotId> room = room_of(slot);
    if (!room.has_value())
    {
        return std::nullopt;
    }
    const SushiDSP::Room::Arrangement arrangement = open_.rig().room_arrangement(*room);
    const SushiDSP::Room::SourcePlacement* source = arrangement.find_source(slot);
    return source != nullptr ? std::optional<StockCabinet>(nearest_stock(source->cabinet))
                             : std::nullopt;
}

CabinetFitter::SlotId CabinetFitter::create(StockCabinet cabinet, RigTransaction& edit) const
{
    const SlotId slot = edit.add(SushiDSP::cabinet_descriptor().id);
    std::string reason;
    if (!edit.set_cabinet(slot, new_cabinet(cabinet), reason))
    {
        throw std::runtime_error(reason);
    }
    return slot;
}

std::optional<CabinetFitter::SlotId> CabinetFitter::fill_path(const std::string& product,
                                                              SlotId amplifier, RigTopology& edited,
                                                              RigTransaction& edit) const
{
    const std::optional<StockCabinet> own = cabinet_of_amplifier(product);
    const std::optional<StageAddress> address = edited.find(amplifier);
    if (!own.has_value() || !address.has_value() || cabinet_behind(edited, amplifier).has_value())
    {
        return std::nullopt;
    }
    const SlotId cabinet = create(*own, edit);
    if (!edited.insert({StageKind::Cabinet, address->lane}, 0, cabinet))
    {
        throw std::runtime_error("That path takes no cabinet.");
    }
    return cabinet;
}

void CabinetFitter::follow(const std::string& product, SlotId amplifier,
                           std::optional<SlotId> brought)
{
    const std::optional<StockCabinet> own = cabinet_of_amplifier(product);
    if (!own.has_value())
    {
        return;
    }
    offer_.reset();
    if (brought.has_value())
    {
        fit(*brought, *own);
        return;
    }
    const std::optional<SlotId> cabinet = cabinet_behind(open_.topology(), amplifier);
    if (cabinet.has_value() && !(open_.rig().cabinet_design(*cabinet) == new_cabinet(*own)))
    {
        offer_ = CabinetOffer{amplifier, *cabinet, *own};
    }
}

void CabinetFitter::fit(SlotId slot, StockCabinet cabinet)
{
    fit_room_box(slot, cabinet);
    SushiDSP::CabinetDesign design = open_.rig().cabinet_design(slot);
    if (design.responses.empty())
    {
        design = new_cabinet(cabinet);
    }
    else if (!design.build.has_value())
    {
        design.build = stock_build(cabinet);
    }
    else
    {
        design.build = stock_build(cabinet, *design.build);
        SushiDSP::CabinetResponse& first = design.responses.front();
        if (cabinet != StockCabinet::FourByTwelve && first.microphone.has_value() &&
            first.file == recording_)
        {
            // The recording is of a 4x12 and says nothing about another box.
            first = SushiDSP::computed_response(*first.microphone);
        }
    }
    if (!stock_figures(cabinet).is_plain)
    {
        design.finish = stock_figures(cabinet).finish;
    }
    write_recipe(slot, design);
}

SushiDSP::CabinetDesign CabinetFitter::new_cabinet(StockCabinet cabinet) const
{
    const StockCabinetFigures& figures = stock_figures(cabinet);
    SushiDSP::CabinetDesign design = SushiDSP::computed_cabinet(figures.layout);
    design.build = stock_build(cabinet);
    design.finish = figures.finish;
    if (cabinet != StockCabinet::FourByTwelve || !files_.exists(recording_))
    {
        return design;
    }
    std::string reason;
    const std::optional<SushiDSP::CabinetResponse> recorded =
        open_.rig().read_response(recording_, reason);
    if (!recorded.has_value())
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the bundled cabinet impulse response '{}' was refused: {}; the cabinet is "
                    "computed",
                    recording_, reason);
        return design;
    }
    SushiDSP::CabinetResponse& played = design.responses.front();
    played.name = recorded->name;
    played.file = recorded->file;
    played.hash = recorded->hash;
    return design;
}

void CabinetFitter::fit_room_box(SlotId slot, StockCabinet cabinet)
{
    const std::optional<SlotId> room = room_of(slot);
    if (!room.has_value())
    {
        throw std::runtime_error("The cabinet stands in no room.");
    }
    SushiDSP::Room::Arrangement arrangement = open_.rig().room_arrangement(*room);
    fit_box(arrangement, slot, geometry_of(stock_build(cabinet)));
    std::string reason;
    if (!open_.rig().set_room_arrangement(*room, arrangement, reason))
    {
        throw std::runtime_error(reason);
    }
}

void CabinetFitter::write_recipe(SlotId slot, const SushiDSP::CabinetDesign& design)
{
    std::string reason;
    if (!open_.rig().set_cabinet_design(slot, design, reason))
    {
        throw std::runtime_error(reason);
    }
}

std::optional<CabinetFitter::SlotId> CabinetFitter::room_of(SlotId cabinet) const
{
    const std::optional<StageAddress> address = open_.topology().find(cabinet);
    if (!address.has_value() || address->kind != StageKind::Cabinet)
    {
        return std::nullopt;
    }
    const std::size_t room = open_.topology().cabinet_room(address->lane);
    return room < open_.hidden().rooms.size() ? open_.hidden().rooms[room].room : std::nullopt;
}

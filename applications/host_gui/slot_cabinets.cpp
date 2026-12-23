/**************************************************************************/
/* slot_cabinets.cpp                                                      */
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
 * @file slot_cabinets.cpp
 * @brief Implements the loading and the installing of impulse responses.
 * @author Mustafa Garip & Sushi Systems
 */

#include "slot_cabinets.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/cabinet_host.hpp>
#include <SushiDSP/foundation/io/ir_loader.hpp>
#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

SlotCabinets::SlotCabinets(double sample_rate, SushiDSP::host::AudioFiles& files)
    : sample_rate_(sample_rate), files_(files)
{

}

void SlotCabinets::node_built(SlotId slot, SushiDSP::AudioNode& node)
{
    if (dynamic_cast<SushiDSP::CabinetHost*>(&node) != nullptr)
    {
        hosts_.insert(slot);
    }
    else
    {
        hosts_.erase(slot);
    }
}

bool SlotCabinets::hosts(SlotId slot) const
{
    return hosts_.count(slot) != 0;
}

bool SlotCabinets::install(SlotId id, SlotStore::Slot& slot, const std::string& path,
                           SushiDSP::AudioNode* node, std::string& reason_out) const
{
    reason_out.clear();
    SushiDSP::Ir impulse_response = read(path);
    if (node != nullptr)
    {
        auto* const host = dynamic_cast<SushiDSP::CabinetHost*>(node);
        if (host == nullptr)
        {
            reason_out = "the node of slot " + std::to_string(id) + " hosts no cabinet";
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "set_cabinet('{}') named slot {} ({}), whose node hosts no cabinet; "
                        "nothing is installed",
                        path, id, slot.descriptor_id);
            return false;
        }
        const SushiDSP::CabinetStatus status = host->set_cabinet(std::move(impulse_response));
        if (status != SushiDSP::CabinetStatus::Installed)
        {
            // The node wrote its own record of the cause; this names the slot and the file.
            reason_out = std::string("the cabinet was refused: ") +
                         SushiDSP::cabinet_status_text(status);
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "slot {} refused cabinet IR '{}' at {} Hz: {}; the slot keeps its "
                        "cabinet",
                        id, path, sample_rate_, SushiDSP::cabinet_status_text(status));
            return false;
        }
    }

    // A bypassed slot has no live node to ask, so the path is kept for the one built next.
    slot.cabinet_path = path;
    return true;
}

void SlotCabinets::restore(SlotId id, SlotStore::Slot& slot, SushiDSP::AudioNode& node) const
{
    if (slot.cabinet_path.empty())
    {
        return;
    }
    auto* const host = dynamic_cast<SushiDSP::CabinetHost*>(&node);
    if (host == nullptr)
    {
        slot.cabinet_path.clear();
        return;
    }
    try
    {
        if (host->set_cabinet(read(slot.cabinet_path)) != SushiDSP::CabinetStatus::Installed)
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "the node of slot {} refused cabinet IR '{}' at {} Hz; the slot forgets "
                        "the path",
                        id, slot.cabinet_path, sample_rate_);
            slot.cabinet_path.clear();
        }
    }
    catch (const std::exception& error)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "loading cabinet IR '{}' for slot {} at {} Hz failed: {}; the slot forgets "
                    "the path",
                    slot.cabinet_path, id, sample_rate_, error.what());
        slot.cabinet_path.clear();
    }
}

void SlotCabinets::reclaim(SushiDSP::AudioNode& node)
{
    if (auto* const host = dynamic_cast<SushiDSP::CabinetHost*>(&node))
    {
        host->reclaim_cabinets();
    }
}

void SlotCabinets::forget(SlotId slot)
{
    hosts_.erase(slot);
}

void SlotCabinets::clear()
{
    hosts_.clear();
}

SushiDSP::Ir SlotCabinets::read(const std::string& path) const
{
    const SushiDSP::Take take = files_.read(path);
    if (take.channels() == 0u)
    {
        throw std::runtime_error("impulse response '" + path + "' holds no channel");
    }
    std::vector<float> mono(take.frames(), 0.0f);
    for (std::uint32_t channel = 0; channel < take.channels(); ++channel)
    {
        const float* samples = take.channel(channel);
        for (std::size_t frame = 0; frame < mono.size(); ++frame)
        {
            mono[frame] += samples[frame];
        }
    }
    for (float& sample : mono)
    {
        sample /= static_cast<float>(take.channels());
    }
    return SushiDSP::IrLoader::prepare(std::move(mono), take.sample_rate(), sample_rate_);
}

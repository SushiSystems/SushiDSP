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
 * @brief Implements the cabinets of a rig's slots.
 * @author Mustafa Garip
 */

#include "slot_cabinets.hpp"

#include <cstdint>
#include <exception>
#include <utility>

#include <SushiDSP/foundation/core/cabinet_host.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_alignment.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_render.hpp>

#include "file_name.hpp"
#include "host_gui_log_category.hpp"

namespace
{
    using Source = std::shared_ptr<const SushiDSP::CabinetSource>;

    /// @brief Lists sounds as the cabinet module reads them.
    SushiDSP::CabinetSources pointers(const std::vector<Source>& sources)
    {
        SushiDSP::CabinetSources result;
        for (const Source& source : sources)
        {
            result.push_back(source.get());
        }
        return result;
    }
} // namespace

SlotCabinets::SlotCabinets(double sample_rate, SushiDSP::host::AudioFiles& files)
    : sample_rate_(sample_rate), files_(files), library_(files)
{
}

void SlotCabinets::set_library(const std::string& folder)
{
    library_.set_folder(folder);
    absent_.clear();
}

bool SlotCabinets::install(SlotId id, SlotStore::Slot& slot, SushiDSP::CabinetDesign design,
                           SushiDSP::AudioNode* node, std::string& reason_out)
{
    reason_out.clear();
    design = within_limits(std::move(design));
    std::vector<Source> sources = open(design);
    if (node != nullptr)
    {
        auto* const host = dynamic_cast<SushiDSP::CabinetHost*>(node);
        if (host == nullptr)
        {
            reason_out = "the node of slot " + std::to_string(id) + " hosts no cabinet";
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "a cabinet named slot {} ({}), whose node hosts none; nothing is installed",
                        id, slot.descriptor_id);
            return false;
        }
        const SushiDSP::CabinetStatus status =
            host->set_cabinet(SushiDSP::render_cabinet(design, pointers(sources), sample_rate_));
        if (status != SushiDSP::CabinetStatus::Installed)
        {
            // The node wrote its own record of the cause; this names the slot.
            reason_out =
                std::string("the cabinet was refused: ") + SushiDSP::cabinet_status_text(status);
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "slot {} refused its cabinet at {} Hz: {}; the slot keeps the one it has",
                        id, sample_rate_, SushiDSP::cabinet_status_text(status));
            return false;
        }
    }

    // A bypassed slot has no live node to ask, so the recipe is kept for the one built next.
    slot.cabinet = std::move(design);
    used_[id] = std::move(sources);
    return true;
}

void SlotCabinets::restore(SlotId id, SlotStore::Slot& slot, SushiDSP::AudioNode& node)
{
    auto* const host = dynamic_cast<SushiDSP::CabinetHost*>(&node);
    if (host == nullptr || slot.cabinet.responses.empty())
    {
        return;
    }
    std::vector<Source> sources = open(slot.cabinet);
    const SushiDSP::CabinetStatus status =
        host->set_cabinet(SushiDSP::render_cabinet(slot.cabinet, pointers(sources), sample_rate_));
    if (status != SushiDSP::CabinetStatus::Installed)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the node of slot {} refused its cabinet at {} Hz: {}; it plays the raw sound",
                    id, sample_rate_, SushiDSP::cabinet_status_text(status));
    }
    used_[id] = std::move(sources);
}

std::optional<SushiDSP::CabinetResponse> SlotCabinets::read(const std::string& path,
                                                            std::string& reason_out)
{
    reason_out.clear();
    absent_.erase(path);
    read_.erase(path);
    SushiDSP::CabinetResponse response;
    response.name = file_stem_of(path);
    response.file = path;
    try
    {
        response.hash = library_.read(path, sample_rate_).hash;
        return response;
    }
    catch (const std::exception& error)
    {
        reason_out = error.what();
        return std::nullopt;
    }
}

std::vector<std::size_t> SlotCabinets::missing(SushiDSP::CabinetDesign design)
{
    std::vector<std::size_t> result;
    for (std::size_t index = 0; index < design.responses.size(); ++index)
    {
        if (open(design.responses[index]) == nullptr)
        {
            result.push_back(index);
        }
    }
    return result;
}

SushiDSP::Ir SlotCabinets::render(SushiDSP::CabinetDesign design)
{
    const std::vector<Source> sources = open(design);
    return SushiDSP::render_cabinet(design, pointers(sources), sample_rate_);
}

SushiDSP::CabinetDesign SlotCabinets::align(SushiDSP::CabinetDesign design)
{
    const std::vector<Source> sources = open(design);
    return SushiDSP::align_to_first(std::move(design), pointers(sources), sample_rate_);
}

bool SlotCabinets::write(SushiDSP::CabinetDesign design, const std::string& path,
                         std::string& reason_out)
{
    const SushiDSP::Ir sound = render(std::move(design));
    return write_wav(path, sound.samples, sound.sample_rate, reason_out);
}

bool SlotCabinets::write_wav(const std::string& path, const std::vector<float>& samples,
                             double sample_rate, std::string& reason_out)
{
    reason_out.clear();
    try
    {
        const std::unique_ptr<SushiDSP::AudioFileWriter> file =
            files_.writer_opener()(path, sample_rate, 1u);
        const float* const channels[1] = {samples.data()};
        file->append(channels, static_cast<std::uint32_t>(samples.size()));
        file->close();
        return true;
    }
    catch (const std::exception& error)
    {
        reason_out = error.what();
        return false;
    }
}

std::optional<SushiDSP::PackagedCabinet> SlotCabinets::pack(SushiDSP::CabinetDesign design,
                                                            std::string& reason_out)
{
    reason_out.clear();
    SushiDSP::PackagedCabinet cabinet;
    for (SushiDSP::CabinetResponse& response : design.responses)
    {
        if (open(response) == nullptr)
        {
            reason_out = "The file of \"" + response.name + "\" is not there.";
            return std::nullopt;
        }
        cabinet.sounds[response.hash] = library_.sound(response.file);
        response.file = file_name_of(response.file);
    }
    cabinet.design = std::move(design);
    return cabinet;
}

std::optional<SushiDSP::CabinetDesign>
SlotCabinets::unpack(const SushiDSP::PackagedCabinet& cabinet, std::string& reason_out)
{
    reason_out.clear();
    SushiDSP::CabinetDesign design = cabinet.design;
    for (SushiDSP::CabinetResponse& response : design.responses)
    {
        // The package's own path means nothing here; only the sound says which file it is.
        const std::string name = response.name.empty() ? design.name : response.name;
        response.file = library_.place_for(name, response.hash);
        const std::string found = library_.find(response);
        const SushiDSP::PackagedSound& sound = cabinet.sounds.at(response.hash);
        if (!found.empty())
        {
            response.file = found;
        }
        else if (!write_wav(response.file, sound.samples, sound.sample_rate, reason_out))
        {
            return std::nullopt;
        }
        absent_.erase(response.file);
    }
    return design;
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
    used_.erase(slot);
}

void SlotCabinets::clear()
{
    used_.clear();
    absent_.clear();
}

std::vector<SlotCabinets::Source> SlotCabinets::open(SushiDSP::CabinetDesign& design)
{
    std::vector<Source> sources;
    for (SushiDSP::CabinetResponse& response : design.responses)
    {
        sources.push_back(open(response));
    }
    return sources;
}

SlotCabinets::Source SlotCabinets::open(SushiDSP::CabinetResponse& response)
{
    const auto known = read_.find(response.file);
    if (known != read_.end())
    {
        const Source held = known->second.lock();
        if (held != nullptr && (response.hash.empty() || response.hash == held->hash))
        {
            response.hash = held->hash;
            return held;
        }
    }
    if (absent_.count(response.file) != 0)
    {
        return nullptr;
    }
    const std::string path = library_.find(response);
    if (!path.empty())
    {
        try
        {
            auto source =
                std::make_shared<const SushiDSP::CabinetSource>(library_.read(path, sample_rate_));
            response.file = path;
            response.hash = source->hash;
            read_[path] = source;
            return source;
        }
        catch (const std::exception& error)
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "reading impulse response '{}' failed: {}", path,
                        error.what());
        }
    }
    SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                "impulse response '{}' is not there; the cabinet plays without it", response.file);
    absent_.insert(response.file);
    return nullptr;
}

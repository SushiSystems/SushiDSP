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
#include <SushiDSP/nodes/cabinet/speaker_host.hpp>
#include <SushiDSP/nodes/cabinet/speaker_motion.hpp>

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

    /// @brief Gives a node the speaker its recipe drives, or takes the last one away.
    void drive_speaker(SushiDSP::AudioNode& node, const SushiDSP::CabinetDesign& design)
    {
        if (auto* const host = dynamic_cast<SushiDSP::SpeakerHost*>(&node))
        {
            host->set_speaker(design.build.has_value() ? SushiDSP::speaker_motion_of(*design.build)
                                                       : std::nullopt);
        }
    }
} // namespace

SlotCabinets::SlotCabinets(double sample_rate, SushiDSP::host::AudioFiles& files)
    : sample_rate_(sample_rate), files_(files), library_(files), compiler_(sample_rate)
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
        drive_speaker(*node, design);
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
    drive_speaker(node, slot.cabinet);
    used_[id] = std::move(sources);
}

std::optional<SushiDSP::CabinetResponse> SlotCabinets::read(const std::string& path,
                                                            std::string& reason_out)
{
    reason_out.clear();
    files_.allow(path);
    // Other files of a computer that was just allowed may be there now.
    absent_.clear();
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
        SushiDSP::CabinetResponse& response = design.responses[index];
        if (!response.is_computed() && open(response.file, response.hash) == nullptr)
        {
            result.push_back(index);
        }
    }
    return result;
}

std::vector<std::size_t> SlotCabinets::missing_speakers(SushiDSP::CabinetDesign design)
{
    const std::vector<Source> sources = open_speakers(design);
    std::vector<std::size_t> result;
    for (std::size_t place = 0; place < sources.size(); ++place)
    {
        if (sources[place] == nullptr && !design.build->speakers[place].file.empty())
        {
            result.push_back(place);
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
    files_.allow(path);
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
        if (!response.is_computed() && !pack(response.file, response.hash, cabinet))
        {
            reason_out = "The file of \"" + response.name + "\" is not there.";
            return std::nullopt;
        }
    }
    if (design.build.has_value())
    {
        for (SushiDSP::CabinetSpeaker& speaker : design.build->speakers)
        {
            if (!speaker.file.empty() && !pack(speaker.file, speaker.hash, cabinet))
            {
                reason_out =
                    "The file of the speaker \"" + file_name_of(speaker.file) + "\" is not there.";
                return std::nullopt;
            }
        }
    }
    cabinet.design = std::move(design);
    return cabinet;
}

bool SlotCabinets::pack(std::string& file, std::string& hash, SushiDSP::PackagedCabinet& cabinet)
{
    if (open(file, hash) == nullptr)
    {
        return false;
    }
    cabinet.sounds[hash] = library_.sound(file);
    file = file_name_of(file);
    return true;
}

std::optional<SushiDSP::CabinetDesign>
SlotCabinets::unpack(const SushiDSP::PackagedCabinet& cabinet, std::string& reason_out)
{
    reason_out.clear();
    SushiDSP::CabinetDesign design = cabinet.design;
    for (SushiDSP::CabinetResponse& response : design.responses)
    {
        const std::string name = response.name.empty() ? design.name : response.name;
        if (!response.is_computed() &&
            !unpack(name, response.hash, cabinet, response.file, reason_out))
        {
            return std::nullopt;
        }
    }
    if (design.build.has_value())
    {
        for (SushiDSP::CabinetSpeaker& speaker : design.build->speakers)
        {
            if (!speaker.file.empty() && !unpack(file_stem_of(speaker.file), speaker.hash, cabinet,
                                                 speaker.file, reason_out))
            {
                return std::nullopt;
            }
        }
    }
    return design;
}

bool SlotCabinets::unpack(const std::string& name, const std::string& hash,
                          const SushiDSP::PackagedCabinet& cabinet, std::string& file,
                          std::string& reason_out)
{
    // The package's own path means nothing here; only the sound says which file it is.
    SushiDSP::CabinetResponse wanted;
    wanted.file = library_.place_for(name, hash);
    wanted.hash = hash;
    const std::string found = library_.find(wanted);
    file = found.empty() ? wanted.file : found;
    const SushiDSP::PackagedSound& sound = cabinet.sounds.at(hash);
    if (found.empty() && !write_wav(file, sound.samples, sound.sample_rate, reason_out))
    {
        return false;
    }
    absent_.erase(file);
    return true;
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
    const std::vector<Source> speakers = open_speakers(design);
    std::vector<Source> sources;
    for (SushiDSP::CabinetResponse& response : design.responses)
    {
        sources.push_back(
            response.is_computed() && design.build.has_value()
                ? compiler_.compile(*design.build, *response.microphone, pointers(speakers))
                : open(response.file, response.hash));
    }
    sources.insert(sources.end(), speakers.begin(), speakers.end());
    return sources;
}

std::vector<SlotCabinets::Source> SlotCabinets::open_speakers(SushiDSP::CabinetDesign& design)
{
    std::vector<Source> sources;
    if (design.build.has_value())
    {
        for (SushiDSP::CabinetSpeaker& speaker : design.build->speakers)
        {
            sources.push_back(speaker.file.empty() ? nullptr : open(speaker.file, speaker.hash));
        }
    }
    return sources;
}

SlotCabinets::Source SlotCabinets::open(std::string& file, std::string& hash)
{
    const auto known = read_.find(file);
    if (known != read_.end())
    {
        const Source held = known->second.lock();
        if (held != nullptr && (hash.empty() || hash == held->hash))
        {
            hash = held->hash;
            return held;
        }
    }
    if (absent_.count(file) != 0)
    {
        return nullptr;
    }
    SushiDSP::CabinetResponse wanted;
    wanted.file = file;
    wanted.hash = hash;
    const std::string path = library_.find(wanted);
    if (!path.empty())
    {
        try
        {
            auto source =
                std::make_shared<const SushiDSP::CabinetSource>(library_.read(path, sample_rate_));
            file = path;
            hash = source->hash;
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
                "impulse response '{}' is not there; the cabinet plays without it", file);
    absent_.insert(file);
    return nullptr;
}

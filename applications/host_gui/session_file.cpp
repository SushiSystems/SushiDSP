/**************************************************************************/
/* session_file.cpp                                                       */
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
 *  @file session_file.cpp
 *  @brief Implements the project document and a track's rig preset file.
 *  @author Mustafa Garip & Sushi Systems
 */

#include "session_file.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <stdexcept>
#include <vector>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>

#include "host_gui_log_category.hpp"
#include "project_format.hpp"
#include "timeline_codec.hpp"

namespace
{
    /// @brief Writes a strip as a JSON object.
    nlohmann::json strip_to_json(const TrackStrip& strip)
    {
        nlohmann::json object = nlohmann::json::object();
        object["level_db"] = strip.level_db;
        object["pan"] = strip.pan;
        object["muted"] = strip.muted;
        object["soloed"] = strip.soloed;
        object["rig_bypassed"] = strip.rig_bypassed;
        return object;
    }

    /// @brief Reads a strip strip_to_json() wrote; a missing key keeps its default.
    TrackStrip strip_from_json(const nlohmann::json& object)
    {
        TrackStrip strip;
        strip.level_db = object.value("level_db", strip.level_db);
        strip.pan = object.value("pan", strip.pan);
        strip.muted = object.value("muted", strip.muted);
        strip.soloed = object.value("soloed", strip.soloed);
        strip.rig_bypassed = object.value("rig_bypassed", strip.rig_bypassed);
        return strip;
    }

    /// @brief Writes a rack unit of the master: its switch and its controls by their ids.
    nlohmann::json unit_to_json(const MasterUnit& unit, const SushiDSP::NodeDescriptor& descriptor)
    {
        nlohmann::json values = nlohmann::json::object();
        for (std::size_t index = 0; index < descriptor.parameter_count; ++index)
        {
            values[descriptor.parameters[index].id] = unit.values[index];
        }
        return {{"on", unit.is_on}, {"values", values}};
    }

    /// @brief Reads a rack unit unit_to_json() wrote; a missing key keeps what is there, and a
    /// control past its range is held to it.
    void read_unit(const nlohmann::json& object, const SushiDSP::NodeDescriptor& descriptor,
                   MasterUnit& unit)
    {
        unit.is_on = object.value("on", unit.is_on);
        const nlohmann::json values = object.value("values", nlohmann::json::object());
        for (std::size_t index = 0; index < descriptor.parameter_count; ++index)
        {
            const SushiDSP::ParameterDescriptor& parameter = descriptor.parameters[index];
            unit.values[index] = std::clamp(values.value(parameter.id, unit.values[index]),
                                            parameter.min, parameter.max);
        }
    }

    /// @brief Writes the master strip.
    nlohmann::json master_to_json(const MasterSettings& master)
    {
        return {{"equalizer",
                 unit_to_json(master.equalizer, SushiDSP::program_eq_descriptor())},
                {"limiter", unit_to_json(master.limiter, SushiDSP::fet_limiter_descriptor())},
                {"level_db", master.level_db},
                {"ceiling_on", master.ceiling_on},
                {"ceiling_db", master.ceiling_db}};
    }

    /// @brief Reads the master strip of a document; one without it gives a strip at rest.
    MasterSettings master_from_json(const nlohmann::json& document)
    {
        MasterSettings master = default_master_settings();
        if (!document.contains("master"))
        {
            return master;
        }
        const nlohmann::json& object = document.at("master");
        const nlohmann::json nothing = nlohmann::json::object();
        read_unit(object.value("equalizer", nothing), SushiDSP::program_eq_descriptor(),
                  master.equalizer);
        read_unit(object.value("limiter", nothing), SushiDSP::fet_limiter_descriptor(),
                  master.limiter);
        master.level_db = object.value("level_db", master.level_db);
        master.ceiling_on = object.value("ceiling_on", master.ceiling_on);
        master.ceiling_db = object.value("ceiling_db", master.ceiling_db);
        return master;
    }

    /// @brief Reads the strip a lane of a one-rig preset had: the lane's own gain, pan, mute and
    /// solo, passing its rig by.
    TrackStrip strip_of_lane(const Session& session, std::size_t index)
    {
        const SushiDSP::TrackPlayer& player = session.timeline().player();
        TrackStrip strip;
        const float gain = player.gain(index);
        strip.level_db = gain > 0.0f ? 20.0f * std::log10(gain) : -120.0f;
        strip.pan = player.pan(index);
        strip.muted = player.muted(index);
        strip.soloed = player.soloed(index);
        strip.rig_bypassed = true;
        return strip;
    }
} // namespace

std::string session_to_json(const Session& session)
{
    nlohmann::json document = nlohmann::json::parse(session.rig(0).save_rig_to_json());
    document["format_version"] = K_PROJECT_FORMAT_VERSION;
    timeline_to_json(session.timeline(), document);
    nlohmann::json rigs = nlohmann::json::array();
    for (std::size_t index = 0; index < session.track_count(); ++index)
    {
        nlohmann::json row = nlohmann::json::object();
        row["index"] = index;
        row["strip"] = strip_to_json(session.strip(index));
        row["preset_path"] = session.preset_path(index);
        // The first track's rig is the document's own nodes, so a rig-only reader still loads it.
        if (index > 0)
        {
            row["rig"] = nlohmann::json::parse(session.rig(index).save_rig_to_json());
        }
        rigs.push_back(row);
    }
    document["track_rigs"] = rigs;
    document["master"] = master_to_json(session.master().settings());
    return document.dump(2);
}

void session_from_json(Session& session, const std::string& json_text)
{
    const nlohmann::json document = nlohmann::json::parse(json_text);
    // The timeline is read before the rig is touched, so a malformed one changes nothing.
    const TimelinePlan timeline = timeline_from_json(upgraded_project(document));
    session.rig(0).load_rig_from_json(json_text);
    apply_timeline(timeline, session.info().sample_rate, session.timeline());
    session.match_timeline();
    session.master().set_settings(master_from_json(document));

    if (!document.contains("track_rigs"))
    {
        // A preset of one rig: its rig is the first track's, and its lanes played beside it.
        for (std::size_t index = 1; index < session.track_count(); ++index)
        {
            session.rig(index).load_rig_from_json(R"({"nodes":[]})");
            session.set_strip(index, strip_of_lane(session, index));
            session.set_preset_path(index, std::string());
        }
        session.set_strip(0, TrackStrip());
        session.select(0);
        session.touch_rigs();
        return;
    }

    for (const nlohmann::json& row : document.at("track_rigs"))
    {
        const std::size_t index = row.value("index", std::size_t{0});
        if (index >= session.track_count())
        {
            continue;
        }
        if (index > 0 && row.contains("rig"))
        {
            session.rig(index).load_rig_from_json(row.at("rig").dump());
        }
        session.set_strip(index, row.contains("strip") ? strip_from_json(row.at("strip"))
                                                        : TrackStrip());
        session.set_preset_path(index, row.value("preset_path", std::string()));
    }
    session.select(0);
    session.touch_rigs();
}

void new_project(Session& session)
{
    std::string ignored;
    while (session.track_count() > 1)
    {
        session.remove_track(session.track_count() - 1, false, ignored);
    }
    SessionTimeline& timeline = session.timeline();
    timeline.clear_track(0);
    timeline.set_track_name(0, SessionTimeline::default_track_name(0));
    timeline.restore(timeline.arrangement());
    session.master().set_settings(default_master_settings());
    session.rig(0).load_rig_from_json(R"({"nodes":[]})");
    session.set_strip(0, TrackStrip());
    session.set_preset_path(0, std::string());
    session.select(0);
    session.touch_rigs();
}

bool load_track_rig(Session& session, std::size_t index, const std::string& path,
                    std::string& error_out, const SushiDSP::host::TextFiles& files)
{
    std::string text;
    if (index >= session.track_count() || !read_text_file(path, text, error_out, files))
    {
        return false;
    }
    try
    {
        session.rig(index).load_rig_from_json(text);
    }
    catch (const std::exception& refusal)
    {
        error_out = refusal.what();
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY,
                     "rig preset '{}' for track {} was refused: {}; the track keeps its rig", path,
                     index, error_out);
        return false;
    }
    session.set_preset_path(index, path);
    session.touch_rigs();
    return true;
}

bool save_track_rig(Session& session, std::size_t index, const std::string& path,
                    std::string& error_out, SushiDSP::host::TextFiles& files)
{
    if (index >= session.track_count())
    {
        return false;
    }
    std::string text;
    try
    {
        // The rig is serialized before the file is opened, since opening truncates it.
        text = session.rig(index).save_rig_to_json();
    }
    catch (const std::exception& refusal)
    {
        error_out = refusal.what();
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY,
                     "the rig of track {} could not be serialized for '{}': {}; no file is written",
                     index, path, error_out);
        return false;
    }
    if (!write_text_file(path, text, error_out, files))
    {
        return false;
    }
    session.set_preset_path(index, path);
    return true;
}

bool read_text_file(const std::string& path, std::string& text_out, std::string& error_out,
                    const SushiDSP::host::TextFiles& files)
{
    if (!files.read(path, text_out, error_out))
    {
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY, "'{}' could not be opened for reading", path);
        return false;
    }
    return true;
}

bool write_text_file(const std::string& path, const std::string& text, std::string& error_out,
                     SushiDSP::host::TextFiles& files)
{
    if (!files.write(path, text, error_out))
    {
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY, "'{}' could not be opened for writing", path);
        return false;
    }
    return true;
}

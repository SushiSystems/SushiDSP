/**************************************************************************/
/* cabinet_codec.cpp                                                      */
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
 * @file cabinet_codec.cpp
 * @brief Implements the reading and writing of a cabinet's recipe.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_package/cabinet_codec.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Hands every setting of a response to a visitor with its key.
        template <typename Response, typename Visitor>
        void visit_response(Response& response, const Visitor& visit)
        {
            visit("name", response.name);
            visit("file", response.file);
            visit("hash", response.hash);
            visit("level_db", response.level_db);
            visit("inverted", response.inverted);
            visit("delay_ms", response.delay_ms);
            visit("start_ms", response.start_ms);
            visit("length_ms", response.length_ms);
            visit("fade_ms", response.fade_ms);
            visit("low_cut_hz", response.low_cut_hz);
            visit("high_cut_hz", response.high_cut_hz);
            visit("muted", response.muted);
            visit("soloed", response.soloed);
        }

        /// @brief Hands every setting of the whole cabinet to a visitor with its key.
        template <typename Design, typename Visitor>
        void visit_whole(Design& design, const Visitor& visit)
        {
            visit("name", design.name);
            visit("author", design.author);
            visit("licence", design.licence);
            visit("notes", design.notes);
            visit("finish", design.finish);
            visit("low_cut_hz", design.low_cut_hz);
            visit("high_cut_hz", design.high_cut_hz);
            visit("level_db", design.level_db);
        }

        /// @brief Names the kinds of capsule in the order of the enumeration.
        constexpr std::array<const char*, K_CAPSULE_KIND_COUNT> K_CAPSULE_KEYS{
            "pressure", "cardioid", "gradient"};

        /// @brief Hands every measure of a build to a visitor with its key.
        template <typename Build, typename Visitor>
        void visit_build(Build& build, const Visitor& visit)
        {
            visit("width_m", build.width_m);
            visit("height_m", build.height_m);
            visit("depth_m", build.depth_m);
            visit("spacing_m", build.spacing_m);
            visit("back_opening", build.back_opening);
            visit("lining", build.lining);
            visit("power_watts", build.power_watts);
        }

        /// @brief Hands every setting of one place on the baffle to a visitor with its key.
        template <typename Speaker, typename Visitor>
        void visit_speaker(Speaker& speaker, const Visitor& visit)
        {
            visit("model", speaker.model);
            visit("file", speaker.file);
            visit("hash", speaker.hash);
        }

        /// @brief Hands every setting of a computed microphone but its capsule to a visitor.
        template <typename Microphone, typename Visitor>
        void visit_microphone(Microphone& microphone, const Visitor& visit)
        {
            visit("speaker", microphone.speaker);
            visit("offset_mm", microphone.offset_mm);
            visit("distance_mm", microphone.distance_mm);
            visit("angle_deg", microphone.angle_deg);
            visit("behind", microphone.behind);
        }

        /// @brief Reads a text, when the key holds one.
        void read_value(const nlohmann::json& value, std::string& setting)
        {
            if (value.is_string())
            {
                setting = value.get<std::string>();
            }
        }

        /// @brief Reads a number, when the key holds one.
        void read_value(const nlohmann::json& value, float& setting)
        {
            if (value.is_number())
            {
                setting = value.get<float>();
            }
        }

        /// @brief Reads a count, when the key holds one.
        void read_value(const nlohmann::json& value, std::uint32_t& setting)
        {
            if (value.is_number_unsigned())
            {
                setting = value.get<std::uint32_t>();
            }
        }

        /// @brief Reads a flag, when the key holds one.
        void read_value(const nlohmann::json& value, bool& setting)
        {
            if (value.is_boolean())
            {
                setting = value.get<bool>();
            }
        }

        /// @brief Writes into an object the settings that differ from those at rest.
        template <typename Settings, typename Visit>
        nlohmann::json written(const Settings& settings, const Visit& visit_all)
        {
            nlohmann::json at_rest = nlohmann::json::object();
            const Settings rest;
            visit_all(rest,
                      [&at_rest](const char* key, const auto& value)
                      {
                          at_rest[key] = value;
                      });
            nlohmann::json object = nlohmann::json::object();
            visit_all(settings,
                      [&at_rest, &object](const char* key, const auto& value)
                      {
                          const nlohmann::json held = value;
                          if (held != at_rest.at(key))
                          {
                              object[key] = held;
                          }
                      });
            return object;
        }

        /// @brief Returns a visitor that reads each setting from its key.
        auto reader_of(const nlohmann::json& object)
        {
            return [&object](const char* key, auto& setting)
            {
                if (const auto found = object.find(key); found != object.end())
                {
                    read_value(*found, setting);
                }
            };
        }

        /// @brief Returns a visitor that writes each setting under its key.
        auto writer_to(nlohmann::json& object)
        {
            return [&object](const char* key, const auto& setting)
            {
                object[key] = setting;
            };
        }

        /// @brief Writes how a cabinet is built.
        nlohmann::json written(const CabinetBuild& build)
        {
            nlohmann::json object = {{"layout", layout_figures(build.layout).key}};
            visit_build(build, writer_to(object));
            object["speakers"] = nlohmann::json::array();
            for (const CabinetSpeaker& speaker : build.speakers)
            {
                nlohmann::json place = nlohmann::json::object();
                visit_speaker(speaker,
                              [&place](const char* key, const std::string& setting)
                              {
                                  if (!setting.empty())
                                  {
                                      place[key] = setting;
                                  }
                              });
                object["speakers"].push_back(place);
            }
            return object;
        }

        /// @brief Reads how a cabinet is built. A layout nobody knows is the usual one.
        CabinetBuild build_from(const nlohmann::json& object)
        {
            std::string key;
            reader_of(object)("layout", key);
            CabinetBuild build;
            for (const CabinetLayoutFigures& figures : cabinet_layouts())
            {
                if (key == figures.key)
                {
                    build = build_of(figures.layout);
                }
            }
            visit_build(build, reader_of(object));
            const auto speakers = object.find("speakers");
            if (speakers != object.end() && speakers->is_array())
            {
                build.speakers.clear();
                for (const nlohmann::json& entry : *speakers)
                {
                    build.speakers.emplace_back();
                    if (entry.is_object())
                    {
                        visit_speaker(build.speakers.back(), reader_of(entry));
                    }
                }
            }
            return build;
        }

        /// @brief Writes where a computed response is heard.
        nlohmann::json written(const ComputedMicrophone& microphone)
        {
            nlohmann::json object = {
                {"capsule", K_CAPSULE_KEYS[static_cast<std::size_t>(microphone.capsule)]}};
            visit_microphone(microphone, writer_to(object));
            return object;
        }

        /// @brief Reads where a computed response is heard.
        ComputedMicrophone microphone_from(const nlohmann::json& object)
        {
            ComputedMicrophone microphone;
            visit_microphone(microphone, reader_of(object));
            std::string key;
            reader_of(object)("capsule", key);
            for (std::size_t kind = 0; kind < K_CAPSULE_KEYS.size(); ++kind)
            {
                if (key == K_CAPSULE_KEYS[kind])
                {
                    microphone.capsule = static_cast<CapsuleKind>(kind);
                }
            }
            return microphone;
        }
    } // namespace

    nlohmann::json cabinet_to_json(const CabinetDesign& design)
    {
        nlohmann::json object = written(design,
                                        [](auto& settings, const auto& visit)
                                        {
                                            visit_whole(settings, visit);
                                        });
        if (design.build.has_value())
        {
            object["build"] = written(*design.build);
        }
        object["responses"] = nlohmann::json::array();
        for (const CabinetResponse& response : design.responses)
        {
            object["responses"].push_back(written(response,
                                                  [](auto& settings, const auto& visit)
                                                  {
                                                      visit_response(settings, visit);
                                                  }));
            if (response.microphone.has_value())
            {
                object["responses"].back()["microphone"] = written(*response.microphone);
            }
        }
        return object;
    }

    CabinetDesign cabinet_from_json(const nlohmann::json& object)
    {
        CabinetDesign design;
        if (!object.is_object())
        {
            return design;
        }
        visit_whole(design, reader_of(object));
        if (const auto build = object.find("build"); build != object.end() && build->is_object())
        {
            design.build = build_from(*build);
        }
        const auto responses = object.find("responses");
        if (responses != object.end() && responses->is_array())
        {
            for (const nlohmann::json& entry : *responses)
            {
                if (entry.is_object())
                {
                    design.responses.emplace_back();
                    visit_response(design.responses.back(), reader_of(entry));
                    const auto microphone = entry.find("microphone");
                    if (microphone != entry.end() && microphone->is_object())
                    {
                        design.responses.back().microphone = microphone_from(*microphone);
                    }
                }
            }
        }
        return within_limits(std::move(design));
    }
} // namespace SushiDSP

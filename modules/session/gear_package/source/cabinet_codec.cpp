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
            visit("low_cut_hz", design.low_cut_hz);
            visit("high_cut_hz", design.high_cut_hz);
            visit("level_db", design.level_db);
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
    } // namespace

    nlohmann::json cabinet_to_json(const CabinetDesign& design)
    {
        nlohmann::json object = written(design,
                                        [](auto& settings, const auto& visit)
                                        {
                                            visit_whole(settings, visit);
                                        });
        object["responses"] = nlohmann::json::array();
        for (const CabinetResponse& response : design.responses)
        {
            object["responses"].push_back(written(response,
                                                  [](auto& settings, const auto& visit)
                                                  {
                                                      visit_response(settings, visit);
                                                  }));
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
        const auto responses = object.find("responses");
        if (responses != object.end() && responses->is_array())
        {
            for (const nlohmann::json& entry : *responses)
            {
                if (entry.is_object())
                {
                    design.responses.emplace_back();
                    visit_response(design.responses.back(), reader_of(entry));
                }
            }
        }
        return within_limits(std::move(design));
    }
} // namespace SushiDSP

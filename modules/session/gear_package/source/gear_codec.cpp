/**************************************************************************/
/* gear_codec.cpp                                                         */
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
 * @file gear_codec.cpp
 * @brief Implements how a design stands in a preset and in a package.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_package/gear_codec.hpp>

#include <optional>
#include <utility>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/io/base64.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Hands every text of a design to a visitor with its key.
        template <typename Design, typename Visitor>
        void visit_texts(Design& design, const Visitor& visit)
        {
            visit("name", design.name);
            visit("author", design.author);
            visit("licence", design.licence);
            visit("notes", design.notes);
            visit("base", design.base);
        }

        /// @brief Reads a text, or "" where the key holds none.
        std::string text_at(const nlohmann::json& object, const char* key)
        {
            const auto found = object.find(key);
            return found != object.end() && found->is_string() ? found->get<std::string>() : "";
        }

        /// @brief Reads an object of numbers.
        std::map<std::string, float> numbers_at(const nlohmann::json& object, const char* key)
        {
            std::map<std::string, float> numbers;
            const auto found = object.find(key);
            if (found != object.end() && found->is_object())
            {
                for (const auto& [id, value] : found->items())
                {
                    if (value.is_number())
                    {
                        numbers[id] = value.get<float>();
                    }
                }
            }
            return numbers;
        }

        /// @brief Reads one program, or nothing when it holds no module.
        std::optional<GearProgramFile> program_from(const nlohmann::json& object)
        {
            if (!object.is_object())
            {
                return std::nullopt;
            }
            std::optional<std::string> module = bytes_of_base64(text_at(object, "module"));
            if (!module.has_value() || module->empty() || module->size() > K_LARGEST_MODULE_BYTES)
            {
                return std::nullopt;
            }
            return GearProgramFile{text_at(object, "name"),
                                   std::make_shared<const std::string>(std::move(*module))};
        }
    } // namespace

    nlohmann::json gear_to_json(const GearDesign& design)
    {
        nlohmann::json object = nlohmann::json::object();
        visit_texts(design,
                    [&object](const char* key, const std::string& text)
                    {
                        if (!text.empty())
                        {
                            object[key] = text;
                        }
                    });
        if (!design.parts.empty())
        {
            object["parts"] = design.parts;
        }
        if (!design.knobs.empty())
        {
            object["knobs"] = design.knobs;
        }
        for (const auto& [socket, program] : design.programs)
        {
            if (program.module != nullptr)
            {
                object["programs"][socket] = {{"name", program.name},
                                              {"module", base64_of(*program.module)}};
            }
        }
        return object;
    }

    GearDesign gear_from_json(const nlohmann::json& object)
    {
        GearDesign design;
        if (!object.is_object())
        {
            return design;
        }
        visit_texts(design,
                    [&object](const char* key, std::string& text)
                    {
                        text = text_at(object, key);
                    });
        design.parts = numbers_at(object, "parts");
        design.knobs = numbers_at(object, "knobs");
        const auto programs = object.find("programs");
        if (programs != object.end() && programs->is_object())
        {
            for (const auto& [socket, entry] : programs->items())
            {
                if (std::optional<GearProgramFile> program = program_from(entry))
                {
                    design.programs[socket] = std::move(*program);
                }
            }
        }
        return design;
    }
} // namespace SushiDSP

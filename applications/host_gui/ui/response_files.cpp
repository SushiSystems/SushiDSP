/**************************************************************************/
/* response_files.cpp                                                     */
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
 * @file response_files.cpp
 * @brief Implements the file window of a cabinet's responses.
 * @author Mustafa Garip
 */

#include "ui/response_files.hpp"

#include <optional>
#include <utility>

#include "ui/response_list.hpp"

namespace ui
{
    ResponseFiles::ResponseFiles(std::string directory) : directory_(std::move(directory))
    {
    }

    std::string ResponseFiles::folder(const CabinetDesk& desk) const
    {
        const std::string last = desk.ir_folder();
        return last.empty() ? directory_ : last;
    }

    void ResponseFiles::ask(Purpose purpose, const CabinetDesk& desk)
    {
        purpose_ = purpose;
        const bool exports = purpose == Purpose::Export;
        dialog_.open({exports ? "Export the cabinet" : "Choose an impulse response",
                      exports ? "Export" : "Open",
                      folder(desk),
                      {".wav"},
                      exports ? "cabinet" : "",
                      exports});
    }

    void ResponseFiles::ask_to_add(const CabinetDesk& desk)
    {
        ask(Purpose::Add, desk);
    }

    void ResponseFiles::ask_to_replace(const CabinetDesk& desk, std::size_t response)
    {
        replaced_ = response;
        ask(Purpose::Replace, desk);
    }

    void ResponseFiles::ask_for_speaker(const CabinetDesk& desk, std::size_t speaker)
    {
        replaced_ = speaker;
        ask(Purpose::Speaker, desk);
    }

    void ResponseFiles::ask_to_export(const CabinetDesk& desk)
    {
        ask(Purpose::Export, desk);
    }

    void ResponseFiles::close() noexcept
    {
        dialog_.close();
    }

    bool ResponseFiles::draw(CabinetDesk& desk, SushiDSP::CabinetDesign& design,
                             std::string& refusal)
    {
        const std::optional<std::string> path = dialog_.draw();
        if (!path.has_value())
        {
            return false;
        }
        desk.set_ir_folder(dialog_.directory());
        refusal.clear();
        if (purpose_ == Purpose::Export)
        {
            desk.export_design(design, *path, refusal);
            return false;
        }
        std::optional<SushiDSP::CabinetResponse> read = desk.read_response(*path, refusal);
        if (!read.has_value())
        {
            return false;
        }
        if (purpose_ == Purpose::Add)
        {
            design.responses.push_back(std::move(*read));
            return true;
        }
        if (purpose_ == Purpose::Speaker)
        {
            if (!design.build.has_value() || replaced_ >= design.build->speakers.size())
            {
                return false;
            }
            design.build->speakers[replaced_].file = read->file;
            design.build->speakers[replaced_].hash = read->hash;
            return true;
        }
        if (replaced_ >= design.responses.size())
        {
            return false;
        }
        // The file changes and everything set on the response stays.
        SushiDSP::CabinetResponse& response = design.responses[replaced_];
        response.name = read->name;
        response.file = read->file;
        response.hash = read->hash;
        return true;
    }

    std::string ResponseFiles::add(CabinetDesk& desk, SlotId cabinet, const std::string& path)
    {
        SushiDSP::CabinetDesign design = desk.cabinet_design(cabinet);
        if (!takes_response(design))
        {
            return "A cabinet holds eight responses and no more.";
        }
        std::string refusal;
        std::optional<SushiDSP::CabinetResponse> response = desk.read_response(path, refusal);
        if (response.has_value())
        {
            design.responses.push_back(std::move(*response));
            desk.set_cabinet_design(cabinet, design, refusal);
        }
        return refusal;
    }
} // namespace ui

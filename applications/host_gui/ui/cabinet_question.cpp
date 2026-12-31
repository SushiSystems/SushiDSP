/**************************************************************************/
/* cabinet_question.cpp                                                   */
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
 * @file cabinet_question.cpp
 * @brief Implements the question whether a new amplifier takes its own cabinet.
 * @author Mustafa Garip
 */

#include "ui/cabinet_question.hpp"

#include <cstddef>
#include <optional>
#include <string>

#include <imgui.h>

#include "gear_catalogue.hpp"
#include "ui/question.hpp"

namespace ui
{
    void draw_cabinet_question(const ChainEdits& chain, CabinetOffers& offers)
    {
        const std::optional<CabinetOffer> offer = offers.cabinet_offer();
        if (!begin_question("Which cabinet?", offer.has_value()))
        {
            return;
        }
        if (!offer.has_value())
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        const std::optional<std::size_t> gear = chain.gear_of(offer->amplifier);
        const std::string amplifier =
            gear.has_value() ? gear_catalogue()[*gear].name : "This amplifier";
        const std::string stock = stock_figures(offer->stock).name;
        ImGui::Text("%s has a cabinet of its own: %s.", amplifier.c_str(), stock.c_str());
        ImGui::TextUnformatted("Another one stands behind it now. Which one do you want?");
        ImGui::Spacing();
        const bool keeps =
            ImGui::Button("Keep the old one") || ImGui::IsKeyPressed(ImGuiKey_Escape);
        ImGui::SameLine();
        const bool takes = ImGui::Button(("Take the " + stock).c_str());
        if (keeps)
        {
            offers.keep_cabinet();
        }
        else if (takes)
        {
            offers.take_stock_cabinet();
        }
        if (keeps || takes)
        {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
} // namespace ui

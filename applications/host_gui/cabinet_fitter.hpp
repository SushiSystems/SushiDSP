/**************************************************************************/
/* cabinet_fitter.hpp                                                     */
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
 * @file cabinet_fitter.hpp
 * @brief Declares what gives the cabinets of a chain their recipes and their boxes.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>
#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include "audio_files.hpp"
#include "cabinet_offer.hpp"
#include "open_rig.hpp"
#include "stock_cabinets.hpp"

/// @brief Makes the cabinets of a chain ready-made ones, brings an amplifier its own and holds the
/// question open whether that one replaces another. GUI thread only.
class CabinetFitter final : public CabinetOffers
{
    public:
        using SlotId = OpenRig::SlotId;

        /// @brief Binds the fitter to the rig and to the recorded response a new 4x12 plays.
        /// @param rig Holds the chain; it outlives the fitter.
        /// @param recording The file; a cabinet is computed when it cannot be read.
        /// @param files Tells whether that file is there; it outlives the fitter.
        CabinetFitter(OpenRig& rig, std::string recording, const SushiDSP::host::AudioFiles& files);

        CabinetFitter(const CabinetFitter&) = delete;
        CabinetFitter& operator=(const CabinetFitter&) = delete;

        std::optional<CabinetOffer> cabinet_offer() const override;
        void keep_cabinet() noexcept override;
        void take_stock_cabinet() override;

        /// @brief Names the ready-made cabinet whose box stands in the room for a slot, or nullopt
        /// for a slot that is no cabinet.
        std::optional<StockCabinet> stock_in(SlotId slot) const;

        /// @brief Makes the slot of a cabinet in a running edit and gives it its recipe.
        /// @throws std::runtime_error with the reason of a refusal.
        SlotId create(StockCabinet cabinet, RigTransaction& edit) const;

        /// @brief Puts an amplifier's own cabinet into its path in a running edit, when the path
        /// has none.
        /// @param product The amplifier; one without a cabinet of its own changes nothing.
        /// @return The new cabinet's slot, or nullopt when none was made.
        std::optional<SlotId> fill_path(const std::string& product, SlotId amplifier,
                                        RigTopology& edited, RigTransaction& edit) const;

        /// @brief Finishes an amplifier that was placed: gives the cabinet it brought its box, or
        /// opens the question when another cabinet stands behind it.
        /// @param brought What fill_path() returned.
        /// @throws std::runtime_error as fit() does.
        void follow(const std::string& product, SlotId amplifier, std::optional<SlotId> brought);

        /// @brief Makes the cabinet in a slot a ready-made one, in its room and in its recipe.
        /// @throws std::runtime_error when the slot stands in no room or the room refuses the box.
        void fit(SlotId slot, StockCabinet cabinet);

    private:
        /// @brief Returns the recipe a new cabinet starts with: its computed box, whose one
        /// response is the recorded file in a plain 4x12 when that file can be read.
        SushiDSP::CabinetDesign new_cabinet(StockCabinet cabinet) const;

        /// @brief Gives the cabinet in a slot the box of a ready-made one in its room.
        /// @throws std::runtime_error when the slot stands in no room or the room refuses the box.
        void fit_room_box(SlotId slot, StockCabinet cabinet);

        /// @brief Gives a cabinet a recipe.
        /// @throws std::runtime_error with the reason of a refusal.
        void write_recipe(SlotId slot, const SushiDSP::CabinetDesign& design);

        /// @brief Finds the room node a cabinet stands in.
        std::optional<SlotId> room_of(SlotId cabinet) const;

        OpenRig& open_;
        std::string recording_;
        const SushiDSP::host::AudioFiles& files_;
        std::optional<CabinetOffer> offer_;
};

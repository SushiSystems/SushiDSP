/**************************************************************************/
/* gear_desk.hpp                                                          */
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
 * @file gear_desk.hpp
 * @brief Declares what a person's workbench asks of a rig.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <SushiDSP/session/gear_package/bake_check.hpp>
#include <SushiDSP/session/gear_package/gear_design.hpp>

#include "gear_maker.hpp"
#include "ui/geometry.hpp"

/// @brief Reads and sets what a person changed inside a rig's gear. GUI thread only.
class GearDesk
{
    public:
        virtual ~GearDesk() = default;

        /// @brief Reads what was changed in a slot's gear, with its product and where its knobs
        /// stand now.
        virtual SushiDSP::GearDesign gear_design(ui::SlotId slot) const = 0;

        /// @brief Builds a slot's gear anew, heard at once. The design's product and knobs are not
        /// read; when its code changes, the knobs its code starts elsewhere move there.
        /// @param reason_out Receives why it cannot be built; the slot then keeps what it has.
        /// @return True when the slot took it.
        virtual bool set_gear_design(ui::SlotId slot, const SushiDSP::GearDesign& design,
                                     std::string& reason_out) = 0;

        /// @brief Reads a number that is another one after every change of a slot's gear, and that
        /// no two slots share.
        virtual std::uint64_t gear_revision(ui::SlotId slot) const = 0;

        /// @brief Reports why this build cannot build a design's product with its changes, or "".
        virtual std::string refusal_of(const SushiDSP::GearDesign& design) const = 0;

        /// @brief Looks into a slot's gear. It is built once more for that, so ask when the
        /// revision changes and not every frame. Code that does not run here is left out.
        /// @return What is inside; nothing for a slot that is not live or cannot be built.
        virtual std::optional<GearInside> gear_inside(ui::SlotId slot) const = 0;

        /// @brief Reports whether code in a slot broke off while it played.
        virtual bool has_stopped_program(ui::SlotId slot) = 0;

        /// @brief Reports whether a slot is heard without its changes, to compare.
        virtual bool plays_stock(ui::SlotId slot) const = 0;

        /// @brief Lets a slot be heard as the product came, or with its changes again. The changes
        /// stay in the slot, and a preset does not keep this.
        virtual void set_plays_stock(ui::SlotId slot, bool stock) = 0;

        /// @brief Plays a slot's gear at every rate and at both ends of its knobs, out of hearing.
        /// About a second.
        /// @param reason_out Receives why the gear cannot be built.
        /// @return What was found, or nothing.
        virtual std::optional<SushiDSP::BakeReport> check_gear(ui::SlotId slot,
                                                               std::string& reason_out) const = 0;
};

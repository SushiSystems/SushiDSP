/**************************************************************************/
/* gear_fronts.hpp                                                        */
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
 * @file gear_fronts.hpp
 * @brief Declares how a slot's gear looks once a person has changed it.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/gear_program.hpp>

#include "gear_catalogue.hpp"
#include "gear_desk.hpp"
#include "ui/geometry.hpp"
#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Holds what the front of one slot shows.
    struct GearFront
    {
            const GearItem* item = nullptr; ///< Holds the product's entry.
            std::string name;               ///< Holds the name a person gave it, or the product's.
            PanelDescriptor panel;          ///< Holds the controls.

            /// @brief Holds the knobs of a person's code, the first standing behind the product's
            /// first parameter; empty for a product with knobs of its own.
            std::vector<SushiDSP::ProgramKnob> knobs;
    };

    /// @brief Returns the front of a slot that holds a catalogue entry.
    using FrontOf = std::function<const GearFront&(SlotId slot, const GearItem& item)>;

    /// @brief Remembers how a rig's slots look and what is inside them, each until its gear is
    /// changed.
    class GearFronts
    {
        public:
            /// @brief Returns a reader of the fronts of one rig.
            /// @param desk The rig's gear; it and this object outlive the reader.
            FrontOf on(const GearDesk& desk);

            /// @brief Returns what is inside a slot's gear.
            const GearInside& inside(SlotId slot, const GearItem& item, const GearDesk& desk);

            /// @brief Forgets everything, for another rig.
            void reset();

        private:
            /// @brief Holds what is known of one slot.
            struct Entry
            {
                    std::uint64_t revision = 0;       ///< Holds the state of the gear it is of.
                    GearFront front;                  ///< Holds the front.
                    std::optional<GearInside> inside; ///< Holds the inside, once asked for.
            };

            /// @brief Returns a slot's entry, worked out anew when its gear changed.
            Entry& entry(SlotId slot, const GearItem& item, const GearDesk& desk);

            std::map<SlotId, Entry> entries_;
    };
} // namespace ui

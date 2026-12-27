/**************************************************************************/
/* rig_view.hpp                                                           */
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
 * @file rig_view.hpp
 * @brief Declares the pages that show one rig.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>
#include <string>

#include "cabinet_desk.hpp"
#include "chain_edits.hpp"
#include "gear_desk.hpp"
#include "mixer_desk.hpp"
#include "package_shelf.hpp"
#include "room_edits.hpp"
#include "slot_settings.hpp"
#include "tuner.hpp"
#include "ui/canvas.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/gear_selector.hpp"
#include "ui/geometry.hpp"
#include "ui/mixer_view.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"
#include "ui/studio_view.hpp"
#include "ui/workbench_page.hpp"

namespace ui
{
    /// @brief Shows a rig: the selected gear, the studio, the mixer or the tuner above, the chain
    /// below, and the gear to choose from on the right.
    class RigView
    {
        public:
            /// @brief Holds what the view shows and changes outside itself.
            struct Surroundings
            {
                    ChainEdits& chain;     ///< Holds the chain.
                    RoomEdits& rooms;      ///< Holds the rooms of its cabinets.
                    MixerDesk& mixer;      ///< Holds the strips.
                    SlotSettings& slots;   ///< Holds the settings of the slots.
                    CabinetDesk& cabinets; ///< Holds the cabinets' recipes.
                    GearDesk& gears;       ///< Holds what was changed inside the gear.
                    PackageShelf& shelf;   ///< Holds the baked gear.
                    Notice& notice;        ///< Shows why a package was refused.
                    const Tuner& tuner;    ///< Holds the note played.
                    bool& muted;           ///< Holds whether the rig is silent, for tuning.
                    Page& page;            ///< Holds the page on show.
            };

            /// @brief Binds the studio to the folder impulse responses are looked for in.
            explicit RigView(std::string response_directory);

            /// @brief Forgets what was selected and looked at, for another rig.
            void reset();

            /// @brief Takes a file dropped on the window: a package onto the shelf, whatever is on
            /// show, and any other when what is on show can use it.
            /// @return Why it was refused, "" when it was taken, or nothing when it is not for
            /// here.
            std::optional<std::string> take_file(const Surroundings& around,
                                                 const std::string& path);

            /// @brief Draws the view and carries out its edits.
            void draw(const Canvas& canvas, Vec2 size, const Surroundings& around);

        private:
            /// @brief Draws the selected gear, or the page over it.
            void draw_stage(const Canvas& canvas, Vec2 size, const Surroundings& around);

            /// @brief Draws the selected gear, its front or its inside.
            void draw_gear(const Canvas& canvas, Vec2 size, const Surroundings& around);

            /// @brief Draws the two buttons that turn from the front of gear to its inside.
            void draw_faces(const Canvas& canvas);

            /// @brief Draws the list of gear and carries out what was chosen in it.
            void draw_selector(const Canvas& canvas, Vec2 size, const Surroundings& around);

            /// @brief Carries out what was chosen among the packages.
            void take_choice(const PackageChoice& choice, const Surroundings& around);

            GearFronts fronts_;
            WorkbenchPage workbench_;
            StudioView studio_;
            MixerView mixer_;
            GearSelector selector_;

            /// @brief Holds whether gear is shown from the inside.
            bool is_open_ = false;

            /// @brief Holds the slot the list turned to last.
            std::optional<SlotId> shown_;
    };
} // namespace ui

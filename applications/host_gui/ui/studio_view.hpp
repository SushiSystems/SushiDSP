/**************************************************************************/
/* studio_view.hpp                                                        */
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
 * @file studio_view.hpp
 * @brief Declares the 3D view of the rooms the cabinets stand in.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/STUDIO.md
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <SushiDSP/nodes/room/microphone_model.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "cabinet_desk.hpp"
#include "chain_edits.hpp"
#include "package_shelf.hpp"
#include "room_edits.hpp"
#include "room_shelf.hpp"
#include "slot_settings.hpp"
#include "ui/build_page.hpp"
#include "ui/cabinet_page.hpp"
#include "ui/canvas.hpp"
#include "ui/page.hpp"
#include "ui/room_drop.hpp"
#include "ui/room_inspector.hpp"
#include "ui/room_saving.hpp"
#include "ui/studio_hand.hpp"
#include "ui/studio_selection.hpp"
#include "ui/studio_stage.hpp"

namespace ui
{
    /// @brief Shows the selected cabinet from three sides: the box and the speakers it is built
    /// of, the impulse responses it is made of, and the rooms of the rig in 3D, where cabinets,
    /// microphones, the listener and the furniture are moved by hand. A cabinet opens on its box.
    /// A room is taken from the shipped and the saved ones or edited freely, and takes the
    /// microphones and the furniture dropped on it.
    class StudioView
    {
        public:
            /// @brief Holds what the view shows and changes outside itself.
            struct Surroundings
            {
                    ChainEdits& chain;     ///< Holds the chain with the cabinets.
                    RoomEdits& rooms;      ///< Holds the rooms.
                    SlotSettings& slots;   ///< Holds the settings of the slots.
                    CabinetDesk& cabinets; ///< Holds the cabinets' recipes.
                    PackageShelf& shelf;   ///< Holds the baked gear.
                    RoomShelf& saved;      ///< Holds the saved rooms.
            };

            /// @brief Binds the view to the folder impulse responses are looked for in.
            explicit StudioView(std::string response_directory);

            /// @brief Forgets the selection and the camera, for another rig.
            void reset();

            /// @brief Lets the cabinet it followed go, for a view that is no longer on show.
            void leave() noexcept;

            /// @brief Draws the view and carries out its edits.
            /// @param size The view's size, the bar under it included.
            /// @param page The page on show; the bar's mixer button turns it.
            void draw(const Canvas& canvas, Vec2 size, const Surroundings& around, Page& page);

            /// @brief Adds a dropped file to the cabinet whose responses are on show.
            /// @return Why it was not added; nothing when no cabinet's responses are on show.
            std::optional<std::string> take_file(const Surroundings& around,
                                                 const std::string& path);

            /// @brief Moves everything in the room worked on into another one.
            void move_into(RoomEdits& rooms, const SushiDSP::room::RoomScene& scene);

            /// @brief Reads the room and the item someone works on.
            const StudioSelection& selection() const noexcept;

        private:
            /// @brief Follows the cabinet selected in the chain and turns to its box.
            void follow(const ChainEdits& chain);

            /// @brief Draws the rooms and hands them the pointer.
            void draw_rooms(const Canvas& canvas, const Rect& view, const Surroundings& around);

            /// @brief Puts down a microphone or a furnishing that is let go over the rooms.
            /// @param spot Where it would land, or nullopt where it cannot.
            void take_load(const Canvas& canvas, const Rect& view, const Surroundings& around,
                           const std::optional<RoomSpot>& spot);

            /// @brief Returns the selected cabinet while its responses or its box are on show.
            std::optional<SlotId> cabinet_on_show(const ChainEdits& chain) const;

            /// @brief Names what the view shows of a cabinet.
            enum class Face : std::uint8_t
            {
                Cabinet,
                Responses,
                Room
            };

            /// @brief Draws the buttons that turn from one face to another.
            void draw_faces(const Canvas& canvas);

            /// @brief Draws the pane that edits the room by number.
            void draw_inspector(const Canvas& canvas, const Rect& side, const Surroundings& around);

            CabinetPage page_;
            BuildPage build_;
            RoomInspector inspector_;
            StudioStage stage_;
            StudioHand hand_;
            RoomSaving saving_;
            StudioSelection selection_;
            std::optional<SlotId> followed_;
            bool inspector_open_ = true;
            Face face_ = Face::Cabinet;
    };
} // namespace ui

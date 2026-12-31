/**************************************************************************/
/* cabinet_offer.hpp                                                      */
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
 * @file cabinet_offer.hpp
 * @brief Declares the offer to put an amplifier's own cabinet in place of the one that stands there.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>

#include "stock_cabinets.hpp"
#include "ui/geometry.hpp"

/// @brief Names the cabinet that stands behind a new amplifier and the one that belongs to it.
struct CabinetOffer
{
        ui::SlotId amplifier; ///< Names the amplifier's slot.
        ui::SlotId cabinet;   ///< Names the slot of the cabinet that stands there.
        StockCabinet stock;   ///< Names the amplifier's own cabinet.
};

/// @brief Asks whether the cabinet behind a new amplifier stays, and carries the answer out. The
/// old cabinet is heard until there is one. GUI thread only.
class CabinetOffers
{
    public:
        virtual ~CabinetOffers() = default;

        /// @brief Reads the open question, or nullopt when there is none. It ends when either piece
        /// of gear leaves the chain.
        virtual std::optional<CabinetOffer> cabinet_offer() const = 0;

        /// @brief Answers that the cabinet stays as it is.
        virtual void keep_cabinet() noexcept = 0;

        /// @brief Answers that the amplifier's own cabinet comes in its place, in the same slot and
        /// at the same place in the room.
        virtual void take_stock_cabinet() = 0;
};

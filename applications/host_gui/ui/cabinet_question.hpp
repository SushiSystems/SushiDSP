/**************************************************************************/
/* cabinet_question.hpp                                                   */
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
 * @file cabinet_question.hpp
 * @brief Declares the question whether a new amplifier takes its own cabinet.
 * @author Mustafa Garip
 */

#pragma once

#include "cabinet_offer.hpp"
#include "chain_edits.hpp"

namespace ui
{
    /// @brief Asks which cabinet a new amplifier is heard through while that is open, and passes
    /// the answer on. Escape keeps the one that stands there.
    void draw_cabinet_question(const ChainEdits& chain, CabinetOffers& offers);
} // namespace ui

/**************************************************************************/
/* cabinet_finish.cpp                                                     */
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
 * @file cabinet_finish.cpp
 * @brief Lists the coverings of a cabinet with their colors.
 * @author Mustafa Garip
 */

#include "ui/cabinet_finish.hpp"

namespace ui
{
    namespace
    {
        constexpr std::array<CabinetFinish, K_CABINET_FINISH_COUNT> K_FINISHES{{
            {"black_gold",
             "Black with gold",
             {rgba(24, 24, 26), rgba(42, 42, 45), rgba(222, 186, 102), rgba(176, 134, 52),
              rgba(22, 22, 24), rgba(242, 242, 242)}},
            {"black_steel",
             "Black with steel",
             {rgba(22, 22, 24), rgba(32, 33, 36), rgba(198, 202, 206), rgba(120, 126, 132),
              rgba(18, 20, 24), rgba(232, 234, 236)}},
            {"black",
             "All black",
             {rgba(20, 20, 22), rgba(34, 34, 36), rgba(40, 40, 42), rgba(18, 18, 20),
              rgba(236, 236, 238), rgba(238, 238, 240)}},
            {"charcoal",
             "Charcoal",
             {rgba(24, 25, 27), rgba(36, 38, 42), rgba(78, 83, 90), rgba(43, 46, 50),
              rgba(240, 240, 238), rgba(222, 226, 230)}},
            {"navy",
             "Navy",
             {rgba(30, 41, 68), rgba(24, 32, 52), rgba(205, 210, 218), rgba(143, 151, 163),
              rgba(20, 26, 40), rgba(214, 222, 238)}},
            {"oxblood",
             "Oxblood",
             {rgba(104, 30, 34), rgba(196, 180, 146), rgba(224, 206, 160), rgba(170, 146, 96),
              rgba(40, 14, 14), rgba(244, 232, 210)}},
            {"cream",
             "Cream",
             {rgba(224, 212, 184), rgba(124, 86, 54), rgba(214, 180, 110), rgba(150, 118, 62),
              rgba(48, 32, 18), rgba(60, 40, 24)}},
            {"white",
             "White",
             {rgba(236, 236, 238), rgba(40, 40, 44), rgba(212, 214, 218), rgba(148, 152, 158),
              rgba(20, 20, 24), rgba(30, 30, 34)}},
            {"tweed",
             "Tweed",
             {rgba(196, 158, 96), rgba(96, 62, 40), rgba(208, 190, 150), rgba(140, 118, 80),
              rgba(44, 28, 14), rgba(52, 32, 16)}},
            {"hardwood",
             "Hardwood and wicker",
             {rgba(96, 56, 34), rgba(176, 144, 96), rgba(26, 26, 28), rgba(14, 14, 16),
              rgba(240, 240, 240), rgba(46, 28, 18)}},
        }};
    } // namespace

    const std::array<CabinetFinish, K_CABINET_FINISH_COUNT>& cabinet_finishes() noexcept
    {
        return K_FINISHES;
    }

    const PanelSkin& skin_of(const std::string& finish, const PanelSkin& amplifier) noexcept
    {
        for (const CabinetFinish& row : K_FINISHES)
        {
            if (finish == row.id)
            {
                return row.skin;
            }
        }
        return amplifier;
    }
} // namespace ui

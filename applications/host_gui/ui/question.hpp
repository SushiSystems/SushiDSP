/**************************************************************************/
/* question.hpp                                                           */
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
 * @file question.hpp
 * @brief Declares the box that asks a question in the middle of the window.
 * @author Mustafa Garip
 */

#pragma once

namespace ui
{
    /// @brief Opens a question in the middle of the window while it is asked. Nothing else takes
    /// the pointer until it is closed.
    /// @param title The words on its bar, unique in the window.
    /// @return True while its content is to be drawn; ImGui::EndPopup() then follows.
    bool begin_question(const char* title, bool is_asked);
} // namespace ui

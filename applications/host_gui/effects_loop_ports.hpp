/**************************************************************************/
/* effects_loop_ports.hpp                                                 */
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
 * @file effects_loop_ports.hpp
 * @brief Names the ports an amplifier's slot carries for its effects loop.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/EFFECTS_LOOP.md
 */

#pragma once

#include <cstdint>

/// @brief Names the output port of an amplifier's slot that the loop's first effect reads. Port 0
/// is the amplifier's speaker output.
inline constexpr std::uint32_t K_LOOP_SEND_PORT = 1;

/// @brief Names the input port of an amplifier's slot that the loop's last effect feeds. Port 0 is
/// the amplifier's input, and no other slot has a second input port.
inline constexpr std::uint32_t K_LOOP_RETURN_PORT = 1;

/**************************************************************************/
/* base64.hpp                                                             */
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
 * @file base64.hpp
 * @brief Declares how bytes are written into a text file.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>
#include <string>

namespace SushiDSP
{
    /// @brief Writes bytes in Base64 with padding (RFC 4648, section 4).
    [[nodiscard]] std::string base64_of(const std::string& bytes);

    /// @brief Reads what base64_of() wrote.
    /// @return The bytes, or nothing for a text that is not Base64 with its padding.
    [[nodiscard]] std::optional<std::string> bytes_of_base64(const std::string& text);
} // namespace SushiDSP

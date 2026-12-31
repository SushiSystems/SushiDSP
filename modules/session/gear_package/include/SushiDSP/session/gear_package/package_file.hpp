/**************************************************************************/
/* package_file.hpp                                                       */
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
 * @file package_file.hpp
 * @brief Declares the .sushidsp file gear and cabinets travel in.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/session/gear_package/gear_design.hpp>

namespace SushiDSP
{
    /// @brief Holds the sound of one response, mono.
    struct PackagedSound
    {
            double sample_rate = 0.0;   ///< Holds the rate, in hertz.
            std::vector<float> samples; ///< Holds the samples.
    };

    /// @brief Holds a cabinet with the sounds its responses and speakers name by their hashes.
    struct PackagedCabinet
    {
            CabinetDesign design;                        ///< Holds the recipe.
            std::map<std::string, PackagedSound> sounds; ///< Holds the sounds by their hashes.
    };

    /// @brief Holds what one file carries.
    using GearPackage = std::variant<GearDesign, PackagedCabinet>;

    /// @brief Names what came of reading a file.
    enum class PackageStatus : std::uint8_t
    {
        Read,        /**< The package was read. */
        TooLarge,    /**< The file holds more than K_LARGEST_PACKAGE_BYTES. */
        NotAPackage, /**< The file is something else, or damaged. */
        NewerFormat, /**< A later release wrote the file. */
        UnknownKind, /**< The file carries what this release does not know. */
        Incomplete   /**< The file lacks a product's id, or a response's sound. */
    };

    /// @brief Holds the file's extension with its dot.
    inline constexpr const char* K_PACKAGE_EXTENSION = ".sushidsp";

    /// @brief Holds the largest file that is read, in bytes.
    inline constexpr std::size_t K_LARGEST_PACKAGE_BYTES = 64u * 1024u * 1024u;

    /// @brief Holds the version the writer writes.
    inline constexpr int K_PACKAGE_FORMAT_VERSION = 2;

    /// @brief Returns a package as a file's bytes.
    [[nodiscard]] std::string package_to_bytes(const GearPackage& package);

    /// @brief Reads a file's bytes. The file may be anybody's: nothing in it is run.
    /// @param package_out Takes the package when the status is Read, and is left alone otherwise.
    [[nodiscard]] PackageStatus package_from_bytes(const std::string& bytes,
                                                   GearPackage& package_out);

    /// @brief Returns what a person reads for a status.
    [[nodiscard]] const char* message_of(PackageStatus status);
} // namespace SushiDSP

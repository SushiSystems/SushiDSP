/**************************************************************************/
/* package_shelf.cpp                                                      */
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
 * @file package_shelf.cpp
 * @brief Implements the folder a person's gear and cabinets stand in.
 * @author Mustafa Garip
 */

#include "package_shelf.hpp"

#include <algorithm>
#include <memory>
#include <utility>
#include <variant>

#include <SushiDSP/session/gear_package/gear_codec.hpp>

#include "file_name.hpp"

namespace
{
    /// @brief Describes a gear for the list.
    ShelvedPackage described(const std::string& path, const SushiDSP::GearDesign& gear)
    {
        return {path, gear.name.empty() ? file_stem_of(path) : gear.name, gear.author, gear.base};
    }

    /// @brief Describes a cabinet for the list.
    ShelvedPackage described(const std::string& path, const SushiDSP::PackagedCabinet& cabinet)
    {
        const SushiDSP::CabinetDesign& design = cabinet.design;
        return {path, design.name.empty() ? file_stem_of(path) : design.name, design.author, ""};
    }

    /// @brief Describes whatever a package holds.
    ShelvedPackage described(const std::string& path, const SushiDSP::GearPackage& package)
    {
        return std::visit(
            [&path](const auto& carried)
            {
                return described(path, carried);
            },
            package);
    }
} // namespace

PackageShelf::PackageShelf(std::string folder, SushiDSP::host::TextFiles& files,
                           const ui::DirectorySource& source)
    : folder_(std::move(folder)), files_(files), source_(source)
{
    refresh();
}

void PackageShelf::refresh()
{
    packages_.clear();
    for (const ui::DirectoryEntry& entry : ui::list_directory(
             folder_, std::vector<std::string>{SushiDSP::K_PACKAGE_EXTENSION}, source_))
    {
        const std::string path = path_in(folder_, entry.name);
        std::string ignored;
        const std::optional<SushiDSP::GearPackage> package =
            entry.is_directory ? std::nullopt : open(path, ignored);
        if (package.has_value())
        {
            packages_.push_back(described(path, *package));
        }
    }
    std::stable_sort(packages_.begin(), packages_.end(),
                     [](const ShelvedPackage& left, const ShelvedPackage& right)
                     {
                         return left.name < right.name;
                     });
}

const std::vector<ShelvedPackage>& PackageShelf::packages() const noexcept
{
    return packages_;
}

std::optional<SushiDSP::GearPackage> PackageShelf::open(const std::string& path,
                                                        std::string& reason_out) const
{
    reason_out.clear();
    std::string bytes;
    if (!files_.read(path, bytes, reason_out))
    {
        return std::nullopt;
    }
    SushiDSP::GearPackage package;
    const SushiDSP::PackageStatus status = SushiDSP::package_from_bytes(bytes, package);
    if (status != SushiDSP::PackageStatus::Read)
    {
        reason_out = SushiDSP::message_of(status);
        return std::nullopt;
    }
    return package;
}

std::optional<SushiDSP::GearProgramFile> PackageShelf::read_code(const std::string& path,
                                                                 std::string& reason_out) const
{
    // Every WebAssembly module opens with these four bytes.
    constexpr char K_MAGIC[] = {'\0', 'a', 's', 'm'};
    reason_out.clear();
    std::string bytes;
    if (!files_.read(path, bytes, reason_out))
    {
        return std::nullopt;
    }
    if (bytes.compare(0, sizeof(K_MAGIC), K_MAGIC, sizeof(K_MAGIC)) != 0)
    {
        reason_out = file_name_of(path) + " holds no compiled code.";
        return std::nullopt;
    }
    if (bytes.size() > SushiDSP::K_LARGEST_MODULE_BYTES)
    {
        reason_out = file_name_of(path) + " is larger than a package takes.";
        return std::nullopt;
    }
    return SushiDSP::GearProgramFile{file_stem_of(path),
                                     std::make_shared<const std::string>(std::move(bytes))};
}

bool PackageShelf::put(const SushiDSP::GearPackage& package, std::string& reason_out)
{
    reason_out.clear();
    const ShelvedPackage shown = described("", package);
    if (shown.name.empty())
    {
        reason_out = "Give it a name first.";
        return false;
    }
    const std::string file =
        safe_file_name(shown.author.empty() ? shown.name : shown.name + " (" + shown.author + ")");
    if (!files_.write(path_in(folder_, file + SushiDSP::K_PACKAGE_EXTENSION),
                      SushiDSP::package_to_bytes(package), reason_out))
    {
        return false;
    }
    refresh();
    return true;
}

std::string PackageShelf::remove(const std::string& path)
{
    const std::string reason = files_.remove(path);
    refresh();
    return reason;
}

const std::string& PackageShelf::folder() const noexcept
{
    return folder_;
}

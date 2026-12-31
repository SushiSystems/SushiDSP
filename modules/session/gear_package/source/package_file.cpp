/**************************************************************************/
/* package_file.cpp                                                       */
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
 * @file package_file.cpp
 * @brief Implements the .sushidsp file gear and cabinets travel in.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_package/package_file.hpp>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/io/base64.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>
#include <SushiDSP/session/gear_package/cabinet_codec.hpp>
#include <SushiDSP/session/gear_package/gear_codec.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief The rates a response is accepted at, in hertz.
        constexpr double K_LOWEST_RATE = 8000.0, K_HIGHEST_RATE = 384000.0;

        /// @brief Returns samples as little-endian 32-bit floats.
        std::string bytes_of(const std::vector<float>& samples)
        {
            std::string bytes;
            bytes.reserve(samples.size() * 4);
            for (const float sample : samples)
            {
                std::uint32_t bits = 0;
                std::memcpy(&bits, &sample, sizeof(bits));
                for (int shift = 0; shift < 32; shift += 8)
                {
                    bytes.push_back(static_cast<char>(bits >> shift & 255u));
                }
            }
            return bytes;
        }

        /// @brief Reads what bytes_of() wrote.
        std::vector<float> samples_of(const std::string& bytes)
        {
            std::vector<float> samples(bytes.size() / 4);
            for (std::size_t index = 0; index < samples.size(); ++index)
            {
                std::uint32_t bits = 0;
                for (std::size_t byte = 0; byte < 4; ++byte)
                {
                    bits |= static_cast<std::uint32_t>(
                                static_cast<unsigned char>(bytes[index * 4 + byte]))
                            << (8 * byte);
                }
                std::memcpy(&samples[index], &bits, sizeof(bits));
            }
            return samples;
        }

        /// @brief Reads one sound and checks it against the hash it stands under.
        std::optional<PackagedSound> sound_from(const std::string& hash,
                                                const nlohmann::json& object)
        {
            const auto rate = object.find("sample_rate");
            const auto text = object.find("samples");
            if (rate == object.end() || !rate->is_number() || text == object.end() ||
                !text->is_string())
            {
                return std::nullopt;
            }
            const std::optional<std::string> bytes = bytes_of_base64(text->get<std::string>());
            PackagedSound sound{rate->get<double>(),
                                bytes.has_value() ? samples_of(*bytes) : std::vector<float>()};
            const bool is_sound = sound.sample_rate >= K_LOWEST_RATE &&
                                  sound.sample_rate <= K_HIGHEST_RATE &&
                                  std::all_of(sound.samples.begin(), sound.samples.end(),
                                              [](float sample)
                                              {
                                                  return std::isfinite(sample);
                                              }) &&
                                  response_hash(sound.samples) == hash;
            return is_sound ? std::optional<PackagedSound>(std::move(sound)) : std::nullopt;
        }

        /// @brief Writes what a package carries, with its kind.
        nlohmann::json written(const GearDesign& design)
        {
            return {{"kind", "gear"}, {"gear", gear_to_json(design)}};
        }

        /// @brief Writes a cabinet with the sounds beside it.
        nlohmann::json written(const PackagedCabinet& cabinet)
        {
            nlohmann::json sounds = nlohmann::json::object();
            for (const auto& [hash, sound] : cabinet.sounds)
            {
                sounds[hash] = {{"sample_rate", sound.sample_rate},
                                {"samples", base64_of(bytes_of(sound.samples))}};
            }
            return {{"kind", "cabinet"},
                    {"cabinet", cabinet_to_json(cabinet.design)},
                    {"sounds", std::move(sounds)}};
        }

        /// @brief Reads a gear, which needs the product it was made from.
        PackageStatus read_gear(const nlohmann::json& document, GearPackage& package_out)
        {
            GearDesign design = gear_from_json(document.value("gear", nlohmann::json::object()));
            if (design.base.empty())
            {
                return PackageStatus::Incomplete;
            }
            package_out = std::move(design);
            return PackageStatus::Read;
        }

        /// @brief Lists the hashes of the sounds a cabinet plays from files.
        std::vector<std::string> sounds_of(const CabinetDesign& design)
        {
            std::vector<std::string> hashes;
            for (const CabinetResponse& response : design.responses)
            {
                if (!response.is_computed())
                {
                    hashes.push_back(response.hash);
                }
            }
            if (design.build.has_value())
            {
                for (const CabinetSpeaker& speaker : design.build->speakers)
                {
                    if (!speaker.file.empty())
                    {
                        hashes.push_back(speaker.hash);
                    }
                }
            }
            return hashes;
        }

        /// @brief Reads a cabinet, which needs a response and the sound of each file it plays.
        PackageStatus read_cabinet(const nlohmann::json& document, GearPackage& package_out)
        {
            PackagedCabinet cabinet;
            cabinet.design = cabinet_from_json(document.value("cabinet", nlohmann::json::object()));
            const nlohmann::json sounds = document.value("sounds", nlohmann::json::object());
            for (const std::string& hash : sounds_of(cabinet.design))
            {
                const auto entry = sounds.find(hash);
                std::optional<PackagedSound> sound = entry != sounds.end() && entry->is_object()
                                                         ? sound_from(hash, *entry)
                                                         : std::nullopt;
                if (!sound.has_value())
                {
                    return PackageStatus::Incomplete;
                }
                cabinet.sounds[hash] = std::move(*sound);
            }
            if (cabinet.design.responses.empty())
            {
                return PackageStatus::Incomplete;
            }
            package_out = std::move(cabinet);
            return PackageStatus::Read;
        }
    } // namespace

    std::string package_to_bytes(const GearPackage& package)
    {
        nlohmann::json document = std::visit(
            [](const auto& carried)
            {
                return written(carried);
            },
            package);
        document["format_version"] = K_PACKAGE_FORMAT_VERSION;
        return document.dump(1);
    }

    PackageStatus package_from_bytes(const std::string& bytes, GearPackage& package_out)
    {
        if (bytes.size() > K_LARGEST_PACKAGE_BYTES)
        {
            return PackageStatus::TooLarge;
        }
        const nlohmann::json document = nlohmann::json::parse(bytes, nullptr, false);
        const auto version =
            document.is_object() ? document.find("format_version") : document.end();
        if (!document.is_object() || version == document.end() || !version->is_number_integer() ||
            version->get<int>() < 1)
        {
            return PackageStatus::NotAPackage;
        }
        if (version->get<int>() > K_PACKAGE_FORMAT_VERSION)
        {
            return PackageStatus::NewerFormat;
        }
        const auto kind = document.find("kind");
        if (kind != document.end() && *kind == "gear")
        {
            return read_gear(document, package_out);
        }
        if (kind != document.end() && *kind == "cabinet")
        {
            return read_cabinet(document, package_out);
        }
        return PackageStatus::UnknownKind;
    }

    const char* message_of(PackageStatus status)
    {
        switch (status)
        {
        case PackageStatus::Read:
            return "The package was read.";
        case PackageStatus::TooLarge:
            return "The file is larger than a package can be.";
        case PackageStatus::NotAPackage:
            return "The file is not a SushiDSP package, or it is damaged.";
        case PackageStatus::NewerFormat:
            return "A newer SushiDSP wrote this package. Update SushiDSP to open it.";
        case PackageStatus::UnknownKind:
            return "This SushiDSP does not know what the package holds.";
        case PackageStatus::Incomplete:
            break;
        }
        return "The package lacks something it needs, so it cannot be used.";
    }
} // namespace SushiDSP

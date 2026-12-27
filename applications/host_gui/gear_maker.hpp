/**************************************************************************/
/* gear_maker.hpp                                                         */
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
 * @file gear_maker.hpp
 * @brief Declares what builds a product with a person's changes in it.
 * @author Mustafa Garip
 */

#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/gear_modification.hpp>
#include <SushiDSP/session/gear_package/bake_check.hpp>
#include <SushiDSP/session/gear_package/gear_design.hpp>
#include <SushiDSP/session/gear_package/program_loader.hpp>
#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

/// @brief Holds what a person finds inside a piece of gear.
struct GearInside
{
        std::vector<SushiDSP::Part> parts;         ///< Holds the parts, as the signal meets them.
        std::vector<SushiDSP::GearSocket> sockets; ///< Holds the places a program can stand in.
        std::vector<SushiDSP::ProgramKnob> knobs;  ///< Holds what blank gear's knobs are.

        /// @brief Holds the knobs that start elsewhere than the product's own defaults.
        std::map<std::string, float> starts;
};

/// @brief Builds the node of a product with the parts and the programs of a design. Control thread
/// only.
class GearMaker
{
    public:
        /// @param info The rate and the block the nodes are built for.
        /// @param catalogue Resolves the products.
        /// @param programs Loads the designs' code; it and the catalogue outlive the maker.
        GearMaker(const SushiDSP::PrepareInfo& info, const SushiDSP::NodeCatalogue& catalogue,
                  SushiDSP::ProgramLoader& programs);

        /// @brief Builds a node that is not prepared yet. A program that is refused leaves its
        /// socket stock and is logged.
        /// @return The node, or nullptr for a product the catalogue does not list.
        std::unique_ptr<SushiDSP::AudioNode> make(const std::string& product,
                                                  const SushiDSP::GearDesign& design) const;

        /// @brief Builds and prepares a node only to look into it.
        /// @param reason_out Receives why the design cannot be built; "" otherwise.
        /// @return What is inside, or nothing.
        std::optional<GearInside> open(const std::string& product,
                                       const SushiDSP::GearDesign& design,
                                       std::string& reason_out) const;

        /// @brief Plays a design at every rate and at both ends of its knobs.
        /// @pre The catalogue lists the product.
        SushiDSP::BakeReport check(const std::string& product,
                                   const SushiDSP::GearDesign& design) const;

    private:
        SushiDSP::PrepareInfo info_;
        const SushiDSP::NodeCatalogue& catalogue_;
        SushiDSP::ProgramLoader& programs_;
};

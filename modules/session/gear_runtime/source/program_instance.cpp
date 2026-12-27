/**************************************************************************/
/* program_instance.cpp                                                   */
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
 * @file program_instance.cpp
 * @brief Implements one running copy of a module.
 * @author Mustafa Garip
 */

#include "program_instance.hpp"

#include <cstring>
#include <utility>

#include <SushiDSP/session/gear_runtime/program_abi.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds how many functions a program's table of them may name.
        constexpr std::int64_t K_MOST_TABLE_ELEMENTS = 65536;

        /// @brief Holds how many tables a program may have.
        constexpr std::int64_t K_MOST_TABLES = 4;
    } // namespace

    std::unique_ptr<ProgramInstance>
    ProgramInstance::start(std::shared_ptr<const ProgramModule> module, std::string& reason_out)
    {
        std::unique_ptr<ProgramInstance> instance(new ProgramInstance(std::move(module)));
        instance->instantiate();
        if (instance->broke_off())
        {
            reason_out = "it did not start: " + instance->failure() + ".";
            return nullptr;
        }
        return instance;
    }

    ProgramInstance::ProgramInstance(std::shared_ptr<const ProgramModule> module)
        : module_(std::move(module)),
          store_(wasmtime_store_new(&module_->engine().get(), nullptr, nullptr)),
          context_(wasmtime_store_context(store_.get()))
    {
        wasmtime_store_limiter(store_.get(), ProgramAbi::K_MOST_MEMORY_BYTES, K_MOST_TABLE_ELEMENTS,
                               1, K_MOST_TABLES, 1);
    }

    void ProgramInstance::instantiate()
    {
        wasmtime_instance_t instance;
        wasm_trap_t* trap = nullptr;
        allow(K_PREPARING_EPOCHS);
        error_.reset(
            wasmtime_instance_new(context_, &module_->get(), nullptr, 0, &instance, &trap));
        trap_.reset(trap);
        if (broke_off())
        {
            return;
        }
        for (std::size_t place = 0; place < functions_.size(); ++place)
        {
            const char* name = K_PROGRAM_FUNCTIONS[place].name;
            wasmtime_extern_t found;
            if (module_->offers(static_cast<ProgramFunction>(place)) &&
                wasmtime_instance_export_get(context_, &instance, name, std::strlen(name), &found))
            {
                functions_[place] = found.of.func;
            }
        }
        wasmtime_extern_t memory;
        if (module_->offers_memory() &&
            wasmtime_instance_export_get(context_, &instance, "memory", std::strlen("memory"),
                                         &memory))
        {
            memory_ = memory.of.memory;
        }
    }

    void ProgramInstance::allow(std::uint64_t epochs) noexcept
    {
        wasmtime_context_set_epoch_deadline(context_, epochs);
    }

    bool ProgramInstance::call(ProgramFunction function, ProgramValues& values) noexcept
    {
        if (broke_off() || !module_->offers(function))
        {
            return false;
        }
        wasm_trap_t* trap = nullptr;
        error_.reset(wasmtime_func_call_unchecked(context_,
                                                  &functions_[static_cast<std::size_t>(function)],
                                                  values.data(), values.size(), &trap));
        trap_.reset(trap);
        return !broke_off();
    }

    std::uint8_t* ProgramInstance::memory_at(std::uint32_t address, std::size_t bytes) noexcept
    {
        const std::size_t size = wasmtime_memory_data_size(context_, &memory_);
        if (address > size || bytes > size - address)
        {
            return nullptr;
        }
        return wasmtime_memory_data(context_, &memory_) + address;
    }

    void ProgramInstance::forbid_growth() noexcept
    {
        const std::size_t size = wasmtime_memory_data_size(context_, &memory_);
        wasmtime_store_limiter(store_.get(), static_cast<std::int64_t>(size), 0, 1, K_MOST_TABLES,
                               1);
    }

    std::string ProgramInstance::failure() const
    {
        return trap_ != nullptr ? cause_of(*trap_) : error_ != nullptr ? cause_of(*error_) : "";
    }

    const ProgramModule& ProgramInstance::module() const noexcept
    {
        return *module_;
    }

    bool ProgramInstance::broke_off() const noexcept
    {
        return error_ != nullptr || trap_ != nullptr;
    }
} // namespace SushiDSP

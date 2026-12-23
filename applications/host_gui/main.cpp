/**************************************************************************/
/* main.cpp                                                               */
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
 * @file main.cpp
 * @brief Runs the desktop host: a window over an audio engine.
 * @author Mustafa Garip & Sushi Systems
 */

#include <clocale>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/foundation/profile/profile_session.hpp>

#include "audio_devices.hpp"
#include "audio_engine.hpp"
#include "file_drop_queue.hpp"
#include "host_folders.hpp"
#include "host_gui_log_category.hpp"
#include "host_window.hpp"
#include "ui/workspace.hpp"

namespace
{
    /// @brief Has every narrow path read and written as UTF-8, which the window, the project file
    /// and the lists of files all use.
    /// @return The path of the running program in that form.
    std::string use_utf8_paths(const char* argv0)
    {
        const std::filesystem::path program(argv0 != nullptr ? argv0 : "");
        std::setlocale(LC_CTYPE, ".UTF-8");
        return program.u8string();
    }

    /// @brief Draws frames until the window is closed and nothing is left unsaved unasked.
    void run(const HostFolders& folders)
    {
        HostWindow window("SushiDSP", folders.fonts);
        AudioEngine engine;
        ui::Workspace workspace(folders, engine, asio_driver_names());
        std::vector<SushiDSP::host::FileDrop> drops;
        while (!workspace.is_finished())
        {
            window.begin_frame();
            if (window.take_close_request())
            {
                workspace.ask_to_close();
            }
            engine.poll();
            drops.clear();
            window.take_drops(drops);
            workspace.draw(window.size(), window.scale(), drops);
            window.end_frame();
        }
    }
} // namespace

int main(int argc, char** argv)
{
    // SD_PROFILE_CONFIG names a profiler configuration; without it nothing is recorded.
    SushiDSP::profile::ProfileSession profiling(std::cout);
    const SushiDSP::profile::ProfileStart started = profiling.start_from_environment();
    if (!started.started() &&
        started.status != SushiDSP::profile::ProfileStartStatus::NotRequested)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "profiling was asked for and did not start: {}; the host runs without it",
                    started.message);
    }
    int result = 0;
    try
    {
        run(host_folders(use_utf8_paths(argc > 0 ? argv[0] : nullptr).c_str()));
    }
    catch (const std::exception& error)
    {
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY, "the host stopped: {}", error.what());
        std::fprintf(stderr, "%s\n", error.what());
        result = 1;
    }
    for (const std::string& problem : profiling.finish().problems)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "the profiling session reported: {}", problem);
    }
    return result;
}

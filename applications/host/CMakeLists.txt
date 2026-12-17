# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

add_executable(sushidsp_host
    main.cpp
    sine_tone_node.cpp
)
target_link_libraries(sushidsp_host PRIVATE SushiDSP::sushi_dsp_sdl2 SushiDSP::tubescreamer SushiDSP::jcm800)
sushidsp_apply_optimization_flags(sushidsp_host)
sushidsp_apply_lto(sushidsp_host)

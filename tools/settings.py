# settings.py
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds the settings of one repository that the shared checkers read."""

from __future__ import annotations

K_TIER_ORDER: tuple[str, ...] = ("foundation", "nodes", "catalog", "session")
K_DOMAIN_TIERS: tuple[str, ...] = ()
K_SAME_TIER_EDGES: frozenset[tuple[str, str]] = frozenset({
    ("circuits", "math"),
    ("io", "math"),
    ("deconvolution", "io"),
    ("deconvolution", "log"),
    ("deconvolution", "math"),
    ("core", "io"),
    ("device", "core"),
    ("device", "audio_format"),
    ("signal_measure", "core"),
    ("signal_measure", "math"),
    ("spice_reference", "math"),
    ("circuit_blocks", "core"),
    ("circuit_blocks", "math"),
    ("circuit_blocks", "circuits"),
    ("benchmark_harness", "core"),
    ("room", "microphone"),
    ("room_scenes", "room"),
    ("gear_runtime", "gear_package"),
    ("golden_compare", "log"),
    ("log_capture", "log"),
    ("io", "log"),
    ("circuits", "core"),
    ("circuits", "log"),
    ("core", "log"),
    ("core", "profile"),
    ("device", "log"),
    ("device", "profile"),
    ("benchmark_harness", "profile"),
})
K_MODULE_FUNCTION = ""
K_PUBLIC_DEPENDS = "DEPENDS"
K_PRIVATE_DEPENDS = "PRIVATE_DEPENDS"
K_INTERNAL_MARK = "INTERNAL"
K_PRIVATE_DEPENDS_ALSO: tuple[str, ...] = ()
K_CLOSED = False
K_MACRO_PREFIXES: tuple[str, ...] = ()
K_LOG_PREFIX = "SD"
K_CONSOLE_PATHS: tuple[str, ...] = ("modules/foundation/benchmark_harness", "modules/foundation/log")
K_DESIGN_TOPICS = True
K_FOLDER_CEILING = 60
K_CLOSED_GRACE_DAYS = 0
K_ARCHIVE_UNTRACKED = True
K_TOOLING_PACKAGE = 'sushicore'
K_TOOLING_MINIMUM_VERSION = '0.32.0'
K_TOOLING_SIBLING_SOURCE = 'sushicore/source'
K_LICENSE_HOLDER = 'Mustafa Garip & Sushi Systems'
K_LICENSE_COMPANY = 'Sushi Systems'
K_LICENSE_SITE = 'https://sushisystems.io'
K_LICENSE_PROJECT = 'SushiDSP'
K_LICENSE_OPEN_LINES = ('Licensed under the Apache License 2.0. See LICENSE.',)
K_LICENSE_CLOSED_LINES = ('All rights reserved. No licence is granted.',)
K_LICENSE_OPEN_BOX_LINES = ('Licensed under the Apache License, Version 2.0 (the "License"); you', 'may not use this file except in compliance with the License. You may', 'obtain a copy of the License at', '', '    https://www.apache.org/licenses/LICENSE-2.0', '', 'Unless required by applicable law or agreed to in writing, software', 'distributed under the License is distributed on an "AS IS" BASIS,', 'WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or', 'implied. See the License for the specific language governing', 'permissions and limitations under the License.')
K_LICENSE_CLOSED_BOX_LINES = ('All rights reserved.', '', 'This file is proprietary and confidential. No licence is granted.', 'Copying, modifying, distributing or using it, in whole or in part,', 'requires prior written permission from Sushi Systems.')
K_LOGGER_MACRO_PREFIX = 'SL'
K_LOGGER_NAMESPACE = 'SushiLog'
K_LOGGER_C_PREFIX = 'sl_'
K_MODULE_MANIFEST = 'sushi-module.toml'
K_MODULE_DEPENDENCY_FILE = 'cli/sushistack.deps.toml'
K_MODULE_HEADINGS = ('## Standalone', '## With SushiHub')
K_MODULE_WORKSPACE_READ = '\\bhub (?:install|add|link|doctor|status|pin)\\b|SUSHISTACK_HOME|\\.sushistack\\b|workspace\\.toml'


# The time limits of the testing skill, read by sushicore.tools.testing.test_budget.
K_TEST_TIMES: dict[str, float] = {
    "small_test_s": 0.1,
    "medium_test_s": 5,
    "large_test_s": 30,
    "pre_merge_s": 600,
}

K_DOCS_FOLLOW_SINCE = "03009b957d9443367dffd18991bbd3557213ad60"

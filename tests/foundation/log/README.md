# `tests/foundation/log`

Tests of SushiDSP's front over SushiLog: the `SD_LOG` macros, and the `sushidsp`
project. `tests/main.cpp` calls `SushiLog::set_log_synchronous(true)` before the first test,
so a record reaches its sink before the call that logs it returns.

`test_sushidsp_log_project.cpp` holds the name of the variable that sets the project's levels.

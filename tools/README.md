# tools

This repository's side of the shared checkers, which run from the sushicore package with
`python -m sushicore.tools check .`:

| Path | Holds |
| --- | --- |
| `settings.py` | The settings the checkers read for this repository |
| `known_findings.toml` | The findings the checkers accept for now, each with its backlog ID |
| `hooks/pre-commit`, `hooks/commit-msg` | The git hooks; `python -m sushicore.tools install-hooks .` points git at them |

## Settings

The "Per-repository settings" table of sushicore's
[`tools/README.md`](https://github.com/SushiSystems/SushiCore/blob/main/source/sushicore/tools/README.md)
says what each `K_` constant of `settings.py` does, its default and the checker that reads it.
`K_TEST_TIMES` is not in that table: it holds the time limits of the testing skill, which
`sushicore.tools.testing.test_budget` reads.

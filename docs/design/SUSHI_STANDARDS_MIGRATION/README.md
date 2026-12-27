# Sushi Systems Programming Standards Migration

**Status:** Open — phases 1, 3 to be verified
**About:** Bringing the repository to the Sushi Systems programming standards: tooling, module tiers, code style and comments.
**Modules:** none

## Problem

SushiDSP predates the SushiSkills rules (first named `sushisystemsprogramming`): its layout,
tooling and code style follow no shared standard. The migration has to keep the build stable and
all 969 baseline unit tests and the host applications passing at every step, so it is a phased
rollout.

## Solution

The repository moves onto the SushiSkills rules in three phases: tooling and documentation layout
first, then the module tier restructuring, then code style and comment compliance. Each phase
lands with its tests green.

## Literature review

None.

## Design

### Canonical verification tooling

The checkers come with the installed `sushicore` package. This repository holds their settings in
`tools/settings.py` and the findings it accepts for now in `tools/known_findings.toml`:

- `sushicore.tools.checking.checker`: shared checker framework and finding reporter.
- `sushicore.tools.documentation.check_source_comments`: source comment and Doxygen block checker.
- `sushicore.tools.documentation.check_docs_layout`: documentation tree and naming validator.
- `sushicore.tools.documentation.check_changelog`: changelog entry formatting and line validator.
- `sushicore.tools.layering.check_layering`: layer dependency validator.
- `tools/README.md`: what the repository's side of the checkers holds.

The `sd` developer CLI (`cli/sushidsp/cli.py`) has a `check` subcommand:

```
sd check [--report] [--rule NAME]
```

Without an option it runs `python -m sushicore.tools check .`, the shared checkers of the
installed sushicore, the repository's own and the checker tests, and returns a non-zero exit code
if any reports violations.

### Root directory and agent entry points

The root directory conforms to `repository-layout`: `CLAUDE.md` and `AGENTS.md` at the repository
root hold the guidelines, architecture rules and the Sushi doctrine. Developer-local artifacts at
the root (`*.png`, `*.wav`, `imgui.ini`) are handled by the repository owner and stay ignored in
`.gitignore`.

### Documentation tree

```
docs/
    README.md
    CONTRIBUTING.md
    DOCUMENTATION_STYLE_GUIDE.md
    publish.toml
    getting_started/
    architecture/
        MODULES.md
    guides/
    reference/
        API_REFERENCE.md
        CHANGELOG.md
        GLOSSARY.md
    backlog/
    design/
        README.md
        <TOPIC>/
            README.md
    agent/
    archive/
```

- The module index is `docs/architecture/MODULES.md`; the Doxygen main page is
  `docs/reference/API_REFERENCE.md`.
- A design topic is a folder in `UPPER_SNAKE_CASE` whose `README.md` opens with a status line, and
  `docs/design/README.md` maps the topics.
- Work to do and known defects are entries of `docs/backlog/`.
- `docs/reference/CHANGELOG.md` complies with `check_changelog.py`: the heading reads
  `## Unreleased`, and each entry follows `- YYYY-MM-DD, scope: Past-tense verb description
  (`path`).` with fewer than 240 characters.

### Module tier restructuring

- Reorganise `src/` and `include/SushiDSP/` into `modules/<tier>/<module>/`.
- State the tier order once in `cmake/SushiDSPLayers.cmake`, with the checker's copy, `K_TIER_ORDER`, in
  `tools/settings.py`.

### Decisions of 2026-10-12

- The core areas are modules of the lowest tier, `foundation`. An edge between two modules of one tier
  is declared in `cmake/SushiDSPLayers.cmake`.
- File names are `snake_case` and constants `K_UPPER_SNAKE`; an interface has no `I` prefix.
- CI builds and tests through `sd`.

### Code style and comment compliance

- Audit and refactor class and interface names.
- Ensure Allman braces and 100-character line width across all C++ translation units.
- Populate license and `@file` blocks matching `source-comments`.

The work folder of phase 1 is in the version history.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Foundational tooling and documentation layout | built |
| 2 | Module tier restructuring | verified |
| 3 | Code style and comment compliance. The names, the comments and the braces follow it. Missing: about 1,900 lines over 100 columns, and the tree has not been through `clang-format` | building |

### Work

<!-- work:begin -->
- [2026_10_12_SUSHI_STANDARDS_MIGRATION](../../agent/2026_10_12_SUSHI_STANDARDS_MIGRATION/SPEC.md): 2
<!-- work:end -->

## Open questions

- Whether every function that can fail moves to one status shape. Exceptions, `bool` and status enums
  stand side by side today, and the change touches public signatures.

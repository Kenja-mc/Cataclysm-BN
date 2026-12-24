# Bright Nights Overhaul: agent guide

This file has two parts. Part 1 is for this fork. Part 2 is the upstream guide. Obey the two parts.

## Part 1: The fork

### Purpose

This repository is a fork of Cataclysm: Bright Nights (BN). The fork makes the game easier to
learn and use. It keeps the BN game rules. `OVERHAUL.md` explains each change.
`CHANGELOG-OVERHAUL.md` lists the changes by date.

### Rules

1. Do not change the game balance. Change the interface, the controls and duplicate item data only.
   Two recorded exceptions, both listed in `OVERHAUL.md`: the item folds (batteries, containers,
   black powder, jewelry, games, variant prices), whose balance changes the owner accepted, and
   ungated fixes for upstream bugs. A fold must still not break play: spawned charges, ammo
   effects, salvage and loot must keep working. Anything else that changes balance needs the
   owner's approval first.
2. Put a new behavior behind an option when a player can want the old behavior.
3. Controls and gameplay information must work in both the curses and tiles builds; purely
   cosmetic visuals may be tiles-only. Current exceptions: numbered list rows (tiles only).
4. Keep the classic control scheme the same as upstream.
5. Do not add AI art.
6. Fork-owned code carries its intent in names, small functions, tests and commit messages, with no
   comments. Fork-owned code is every file the fork added and every line it added to an upstream
   file; upstream lines keep their comments. Lines a tool reads stay: `// *NOPAD*`, `NOLINT`, lint
   pragmas, `//~` translator notes, `/*name*/` and `/*name=*/` parameter comments, shebangs, Lua
   `---@` annotations, docstrings printed as `--help`, license headers.
   `python3 build-scripts/check_fork_comments.py` lists the rest. This overrides the Part 2
   doc-comment rule for fork-owned code.
7. Obey the upstream code rules in Part 2.
8. Never touch the upstream. `cataclysmbn/Cataclysm-BN` is a source to merge from and nothing else:
   do not open a pull request, issue, comment, branch or release there. Everything we submit goes to
   `Kenja-mc/Cataclysm-BN`. The PR workflow in Part 2 predates this fork and applies to the fork only.
   Three guards enforce it: the `gh-fork` wrapper refuses upstream writes, `.githooks/pre-push`
   (enabled with `git config core.hooksPath .githooks`) refuses upstream pushes, and
   `git remote set-url --push upstream DISABLED-fetch-only` blocks the push at the remote. Fetching
   and merging from upstream are unaffected.
9. Before implementing from a ticket, check that its cited test exercises the affected path and that
   the cited line belongs to the function being changed. Use a regression test for the actual path.
10. Close an issue only after its change is on `main`.

### Documentation

Document current behavior concisely. Keep decisions and invariants beside the code they govern,
in nearby documentation and executable tests; Part 1 rule 6 still governs code comments.
Task lists contain only actionable remaining work. Git owns history: do not keep session diaries,
progress logs, machine timings or repeated historical incident narratives in repository documents.
Keep the actual product changes in `CHANGELOG-OVERHAUL.md`.
After formatting docs with generated controls tables, run `python3 build-scripts/gen_controls_guide.py`
and its `--check` mode. The generator owns the embedded tables' formatting.

### Build

Run these from the repository root. `linux-curses` is the fork's terminal build; `linux-full` adds
tiles and sound. Every output path below is relative to `out/build/<preset>/`. `mise.toml` pins
CMake, Ninja, mold and ccache for this checkout and its `bn-wt-*` worktrees; clang comes from the
system. Use Artistic Style 3.4.13 for fork C++ formatting:

```sh
mise install
sudo pacman -S --needed clang
mise exec -- ccache --max-size=20G
```

Run the file-scoped formatter through `uv`, which supplies the pinned astyle without changing the
system installation:

```sh
uv run --no-project --with astyle==3.4.13 build-scripts/format-cpp.sh src/npc.cpp
```

Run the build commands below through `mise exec --` (or with mise shell activation), so the system
CMake and Ninja are never picked up. `clang` is required. If `ccache` or `mold` is absent, configure
warns and uses uncached compilation or the default linker. A build tree caches the Ninja path it
was first configured with; reconfigure an older tree with the scoped CMake
(`bin/dev-iterate.sh` does this itself). After installing the tools, refresh both trees so old
cache overrides do not survive:

```sh
cmake --preset linux-curses --fresh
cmake --build --preset linux-curses --target cataclysm-bn cata_test
cmake --preset linux-full --fresh
cmake --build --preset linux-full --target cataclysm-bn-tiles cata_test-tiles
ccache -s
```

Use `cmake --preset <preset>` without `--fresh` for later configuration changes. A fresh configure
discards tree-specific `-D` overrides, so reapply any intentional ones. Both local presets use
`-O2 -g1`: backtraces retain function names and file/line information in the binary, but debugger
locals and types are omitted. CI and distribution presets keep their existing flags.
Tests build independently of compile-command export.
Local presets also turn off post-link Lua documentation generation, which otherwise runs the
repository-wide formatter. Regenerate documentation explicitly when changing the Lua API.

ccache uses its normal shared cache directory (or an explicit `CCACHE_DIR`); do not copy a cache
into each worktree. Check `ccache -s` after a rebuild to confirm hits. A real source/header change
still needs compilation; a no-op Ninja build does not invoke ccache.
A `preprocessed_cache_hit` means identical preprocessed input for the selected preset, not
identical text in the editor. Code inside `#if defined(SDL_SOUND)` is absent from `linux-curses`,
so editing it can correctly reuse the same object. For a suspected stale hit, build the preset
that includes the changed block and inspect the object with `strings` or compare its checksum
before and after; do not disable ccache based on elapsed time alone.

Moving or renaming the repository invalidates every build tree, because `CMakeCache.txt` and the
`_deps/*-subbuild` caches record absolute source paths, and a configure then fails with "the
current CMakeCache.txt directory is different". Trash `out/build/<preset>` and configure again;
patching the caches is slower and leaves mixed paths behind.

Use absolute paths for file tools in another worktree. A shell command's `cwd` does not change
the root used by subsequent read/edit/write calls.

Each worktree needs its own `out` directory: never symlink another worktree's build tree, because
Ninja records absolute source paths. Serialize configure/build operations on the same tree, for
example from each worktree's own root:

```sh
mkdir -p out/build
flock out/build/linux-curses.lock sh -c \
  'cmake --preset linux-curses -B out/build/linux-curses && cmake --build out/build/linux-curses --target cataclysm-bn cata_test'
```

| Target         | Path                                          |
| -------------- | --------------------------------------------- |
| Terminal game  | `out/build/linux-curses/src/cataclysm-bn`     |
| Terminal tests | `out/build/linux-curses/tests/cata_test`      |
| Tiles game     | `out/build/linux-full/src/cataclysm-bn-tiles` |
| Tiles tests    | `out/build/linux-full/tests/cata_test-tiles`  |

A development-mode configure can instead link `cataclysm-bn` and `cata_test` into the repository
root. Trust the final linker output, not an older executable left in another directory. Check the
configure message and `CMAKE_RUNTIME_OUTPUT_DIRECTORY` before choosing a binary; the end-to-end
harness checks the root executable first.

### Quick iteration

`bin/dev-iterate.sh` (or `just dev`, which needs `just` installed) rebuilds only the game with the
`linux-curses-dev` preset (`--tiles` for `linux-tiles-dev`) and launches it straight into the first
character of world `dev` (`--world NAME`). Saves, config and logs go under `out/dev-userdir/`
because both dev presets build with `USE_XDG_DIR` and `USE_HOME_DIR` off, so a dev run never touches
your normal profile. The first run opens the main menu: create a world **and a character** there
once. A world without a character would make the game quit immediately, so the launcher then falls
back to the main menu instead of passing `--world`. `--no-run` builds and exits without opening
anything and rejects game arguments, which is the noninteractive form for automation; `--no-build`
reuses the last binary. Everything after `--` goes to the game, so pass game arguments through the
script (`bin/dev-iterate.sh … -- ARGS`): `just` consumes the `--` separator itself. While the game
runs it holds a shared lock on the build tree, so a rebuild waits for you to quit instead of
relinking the binary underneath a running game.

The dev presets are an iteration tool, not a validation tool. They compile `RelWithDebInfo` with the
optimization flags replaced by `-O0 -g1 -DNDEBUG`, so `assert()` is compiled out and `RELEASE=1`:
release-only code paths run and the game runs slower. Tests, clang-tidy and Tracy are not built, and
`-g1` is too thin for gdb work — use `linux-curses` or `linux-full` for targeted validation,
performance measurements, or debugging. Editing a widely included header still recompiles its
dependents.

### Test

Before pushing, select checks from the changed paths and affected behavior. Docs-only changes
need no game build or gameplay run. Code changes need the affected game target and targeted
regression checks; data changes need the data check. Harness, build and shared-fixture changes
need their relevant checks and affected E2E modules, not a full local suite.
The full deterministic suite runs nightly before a candidate becomes stable; it is not a local
pre-push or candidate-publication gate.

1. Data check, for changed game data or loaders:

   ```sh
   out/build/linux-curses/src/cataclysm-bn --basepath ./ --userdir /tmp/chk/ --check-all-mods
   ```

   Make sure that there are no errors.

   For data-loader or validation changes, also verify the real CLI's exit status with valid and
   invalid mod data in an isolated temporary directory:

   ```sh
   python3 build-scripts/test_mod_validation.py out/build/linux-curses/src/cataclysm-bn
   ```

   On headless runners, wrap the regression command in `xvfb-run -a` so its child game processes
   inherit the display.

2. Upstream unit tests, for affected core behavior: use the software GPU for file-tag shards, as
   upstream CI does. Xvfb must be installed, and the
   software Vulkan ICD must be reachable; point `VK_DRIVER_FILES` at it. Without the ICD the
   `20-visibility` shard cannot create a GPU device:

   ```sh
   Xvfb :99 &
   DISPLAY=:99 VK_DRIVER_FILES="$HOME/.local/lavapipe/usr/share/vulkan/icd.d/lvp_icd.json" \
     build-scripts/run-linux-test-shards.ts --mode file-tags out/build/linux-curses/tests/cata_test -- --gpu-backend=software
   ```

   `vulkan-swrast` installs the same ICD at `/usr/share/vulkan/icd.d/lvp_icd.x86_64.json`. For a
   single shard or test case, run `out/build/linux-curses/tests/cata_test` directly with
   `CATA_TEST_COMPUTE_ACCELERATION=cpu` and a Catch2 filter. Running every test in one process is
   not supported: some tests leave the map shifted for the next one.

   Known failing unit tests are listed in docs/fork/known-failures.md.

3. Fork end-to-end tests, in proportion to the change:

   | Change                                 | Run                                          |
   | -------------------------------------- | -------------------------------------------- |
   | Docs only                              | Nothing                                      |
   | One feature                            | Its tests, then `--tier=smoke`               |
   | Harness, build, data or shared fixture | Relevant harness checks and affected modules |

   Run named tests with `python3 tests/e2e/run.py <test-name ...>` while iterating. For an
   explicitly requested full local run, use `python3 tests/e2e/run.py --parallel=2` without a
   short command deadline. Do not run other heavy work alongside it: delayed input can fail tests.
   Never raise the 12-live-game limit in `fixtures.py` or run two suites at once on this machine; that
   exhausted 60 GB on 2026-12-24 and the kernel killed the owner's terminal.

   `bin/playtest-container.sh e2e [test-name ...]` runs the same suite inside an unprivileged
   bubblewrap container with a private HOME and `/tmp` and no network, and
   `bin/playtest-container.sh playtest <scenario>` hands a playtest scenario to you there. Building
   inside the box needs root, so build on the host first.

   `tests/e2e/tiles.py`, `rendering.py`, `lighting.py` and `hud_tiles.py` are standalone tiles checks
   run as their own commands (see OVERHAUL.md), not modules registered in `run.py`.

Write one end-to-end test for each new fork feature, in its own module under `tests/e2e/` with a
`TESTS` list registered in `run.py`. Reuse a game per option profile through `fixtures.py` instead
of starting a new one. Do not write unit tests for fork features.

`.github/workflows/fork-e2e.yml` runs the full deterministic suite across eight CI shards for nightly
`fork-promote` stable promotion and selected manual `fork-playtest` runs. Successful package,
unit/data and updater checks publish prerelease candidates. Only a full promotion-suite pass on a
candidate's exact source SHA can promote that candidate and its existing assets; failures, timeouts
and cancellations leave stable unchanged. The default updater remains stable-only. See
[`docs/fork/releasing.md`](docs/fork/releasing.md) when publishing or promoting releases.

- Wait for required screen text with a bounded timeout (`Game.wait_for`), rather than sampling
  once or after a fixed key delay.
- Debug assertions open a modal "An error has occurred!" popup that consumes input. Keep
  `Game.dismiss_error_popup` around every test to answer it and report its text.
- Map-span assertions must include the fixture's full extent, such as a vehicle's length.

### Where to find the fork code

| Subject                           | Location                                                                                                            |
| --------------------------------- | ------------------------------------------------------------------------------------------------------------------- |
| Modern keys                       | `data/raw/control_schemes/modern.json`                                                                              |
| Options                           | `src/options.cpp`                                                                                                   |
| Fork interface                    | `src/hud_boxes.cpp`, `src/body_panel.cpp`, `src/keyhints_panel.cpp`, `src/tile_selection.cpp`, `src/first_tips.cpp` |
| Quick stack and sort pile         | `src/quick_stack.cpp`                                                                                               |
| Item variants and stack modifiers | `src/item_variant.cpp`, `src/stack_modifier.cpp`, `data/json/item_variants.json`                                    |
| Save migrations for removed items | `data/json/obsoletion/`                                                                                             |
| End-to-end tests                  | `tests/e2e/`                                                                                                        |

### Upstream merges

1. Merge the upstream `main` branch. Do not rebase.
2. Upstream can add items that the fork folded, for example `bp_` ammo, jewelry or novels. Fold the
   new items in the same way. Add a migration for each item that you remove.
3. Do not change the authors of upstream commits.
4. `out/build/<preset>/src/cataclysm-bn --basepath ./ --userdir /tmp/chk/ --check-all-mods` must be
   clean.
5. Run `python3 build-scripts/check-json-duplicates.py` before trusting that check. The loader stops
   at the first file it rejects, while a merge can double a key in several files at once and still
   resolve without a textual conflict.

## Part 2: Upstream guide

### Cataclysm: Bright Nights - Agent Guidelines

## HARD CONSTRAINTS (NEVER VIOLATE)

Before writing **ANY** code, verify:

| ❌ VIOLATION                           | ✅ REQUIRED                                                                      |
| -------------------------------------- | -------------------------------------------------------------------------------- |
| manual iterator loops (`it++`, `++it`) | `std::ranges::*`, `collection \| std::views::*`, or range-based `for` if clearer |
| `int foo()`                            | `auto foo() -> int`                                                              |
| `Type x = value`                       | `auto x = value`                                                                 |
| `void fn(a, b, c, d, e)`               | `void fn(options_struct)`                                                        |
| `[](){\n return 1; \n }`               | `[](){ return 1; }`                                                              |

**Prefer `std::ranges`/`std::views`/`std::ranges::to`/cata_algo.h for collection work. Avoid manual iterator increment loops unless required by mutation semantics.**

- Ranges preference means composable iterator/view pipelines. Do not replace a clear counted/nested loop with `views::iota` + `ranges::for_each` just to avoid loop syntax; use a plain `for` when index access, early break, mutation, or nested traversal is clearer.
- prefer function-local `using namespace std::views;` and use `transform`/`filter` unqualified.
- prefer function-local `namespace ranges = std::ranges;` and use `ranges::*` without `std::`
- prefer method/function references over lambdas whenever possible, e.g. `transform( &vpart_position::part_index )` instead of `transform( []( const auto &vp ) { return vp.part_index(); } )`.

## Coding Convention

```c++
const auto foo = 3; //< **MUST** use `auto` for type. `const` **MUST** come before `auto`.

auto bar() -> int; //< **MUST** use trailing return types.
using my_callback_t = std::function<auto( int ) -> bool>; //< **MUST** use trailing return types in type aliases.
auto baz() -> int&; // *NOPAD*  //< **MUST** append `// *NOPAD*` for references/pointer returns to prevent astyle bugs.
auto qux() -> int { return 42; } //< **MUST** use single-line functions whenever possible.

auto qux = my_struct{ .a = 1, .b = 2 }; //< **MUST** use designated initializers.
auto two_value() -> my_data; //< **MUST NOT** use `std::pair`/`std::tuple` for multiple return values. Create a struct instead.
auto may_have_value() -> std::optional<int>; //< **MUST** use `std::optional` for functions that may not return a value.
auto may_fail() -> std::expected<int, std::string>; //< **MUST** use `std::expected` for functions that may fail.

/// **MUST** use triple slash for doc comments like rust's (upstream code; Part 1 rule 6 governs fork-owned code).
/// **MUST** use snake_case for functions and variables.
struct comparable {
  int x;
  int y;
  auto operator<=>( const comparable & ) const = default; // *NOPAD* //< **MUST** use `<=>` for comparisons and append `// *NOPAD*` at the end to prevent astyle bugs.
}

auto values = xs
  | std::views::filter( []( const auto & v ) { return v.is_valid(); } ) //< **MUST** use single line expression if it's single line expression
  | std::views::transform( []( const auto & v ) { return v.get_value(); } ) //< **SHOULD** use `auto` for lambda params
  | std::ranges::to<std::vector>(); //< **MUST** use `std::ranges` over for loops for collections.

namespace { // **MUST** use anonymous namespace for internal linkage over `static`.

// **MUST** use options struct for functions with >3 parameters
struct button_options {
  point pos;
  std::string text;
  nc_color fg = c_white;
  nc_color bg = c_black;
  bool enabled = true;
};
auto print_button( const catacurses::window &w, const button_options &opts ) -> void;

} // namespace
```

- **SHOULD NOT** modify existing headers with >10 usages. Create new header with pure functions.
- **MUST** use modern C++23 features.
- **MUST** preserve unused parameter names as comments instead of deleting them, e.g. `bool /*is_avatar*/` not `bool`; applies to functions and lambdas.
- **MUST** keep Lua function parameters typed with EmmyLua/LuaLS annotations, including existing and local helper functions: `---@param` and table `---@class`/`---@field` shapes where parameters are tables. Do not require or add `---@return` solely for annotation enforcement when the return type is inferable. Before touching Lua, inspect the file's annotation style and preserve complete function typing.
- **MUST** fix missing Lua binding type declarations at the binding/doc-generation source; do not hard-code generated binding classes in `data/raw/generate_types.lua` as a shortcut.
- **MUST** test C++ Lua binding behavior with real bound objects when adding or changing bindings; Lua-only mocks may supplement but must not be the sole validation for binding correctness.
- **MUST** use options struct for functions with more than 3 parameters. Use designated initializers at call sites.
- **MUST NOT** manually write an options/struct type at a call site when the function parameter type makes it inferable; use `{ .field = value }` instead of `options_type{ .field = value }`.
- **SHOULD** search for existing solution because it's a large, legacy codebase.
- **MUST** verify helper-specific matching semantics before relying on string prefixes. For overmap terrain `OtMatchType.PREFIX` / `is_ot_match`, pass the base token without a trailing separator, e.g. `"robofachq"`, because the matcher itself requires the following character to be `_`.

## Workflow

### WHEN given a link to an issue

- **Context**: Fetch issue details via GitHub MCP.
- **Branch**: Use `coderabbitai/git-worktree-runner` to create branch: `git gtr new <type>/<issue-id>/<issue-slug>`
  - type MUST be one of: `feat`, `fix`, `refactor`, `chore`, `build`, `ci`
- **Code**: Refer to [code changes](#when-working-on-code-changes).
- **PR**: Use [Template](./.github/pull_request_template.md). **DO NOT ADD fluff**. create via `git push && gh pr create --web --fill`.
- After opening or updating a Cataclysm-BN PR, track `gh pr checks` until CI finishes or a concrete blocker is identified; inspect failing job logs, fix branch-owned failures, commit, and push before finalizing. For transient or infrastructure failures, rerun when permitted or report the exact failing job and evidence.
- Before running broad formatter targets, prefer file-scoped formatting for touched files when available; if only a broad target exists, inspect and revert unrelated formatter-only changes before continuing.

### WHEN working on code changes

- **Style**: Follow [Code Style](./docs/en/dev/explanation/code_style.md). Use `_( "text" )` for L10n.
- **Format**: Format code before building/testing.

```sh
# Format C++ code
cmake --build --preset linux-curses --target format
# Format JSON files
cmake --build --preset linux-curses --target style-json-parallel
# Format scripts
deno fmt
deno task dprint fmt
```

- **Verify**: Build and fix any issues. Do not skip the game binary target when validating code changes; build `cataclysm-bn-tiles` together with tests.

```sh
# Build project and tests
cmake --preset linux-full
cmake --build --preset linux-full --target cataclysm-bn-tiles cata_test-tiles
```

- **Test**: Create/update relevant `tests/` (Catch2).

```sh
# Run Tests
./out/build/linux-full/tests/cata_test-tiles "[optional-filter]"

# Validate JSON
./build-scripts/lint-json.sh

# Check Mods (validates mod JSON files)
./out/build/linux-full/src/cataclysm-bn-tiles --check-mods

# Generate Lua Documentation (if conflicts with lua_annotations.lua or docs/en/mod/lua/reference/lua.md)
deno task docs:gen
```

- **Commit**: Commit **ATOMICALLY**. **MUST** Follow [Conventional Commits](./docs/en/contribute/changelog_guidelines.md). **MUST NOT** add body/footer unless critical.

## WHEN working on i18n / PO context

- **MUST NOT** reduce requested string/context coverage for review risk or churn. If the user names a word and its meanings, handle every named meaning.
- If adding JSON context requires loader support, add loader support instead of leaving a source uncontexted.
- **MUST** run `msgfmt -f -c -o /tmp/ko.mo lang/po/ko.po` after touching Korean PO files and fix reported errors before PR.
- **MUST** run `./tools/check_po_printf_format.py` after touching PO files and fix reported errors before PR.
- Do not call PO/printf errors pre-existing to skip them when the task touches that locale or validation path.
- If a mistake is found during the task, update AGENTS/skill immediately and fix the current branch before summarizing.

## WHEN translating docs

When translating, MUST search for correct glossary, e.g

```sh
rg -C2 -i '<<TARGET>>' lang/po/<<LANG>>.po | rg -v '^(#:|--)' | head -n 20
rg -C2 -i 'speedway' lang/po/ko.po | rg -v '^(#:|--)' | head -n 20
```

## References

- **Docs**: [Building](./docs/en/dev/guides/building/cmake.md), [Formatting](./docs/en/dev/guides/formatting.md), [Dev Index](./docs/en/dev/).
- **Review**: [LLM Guide](./.github/llm_review_guide.md).

- When fixing a bug, preserve requested behavior and visible content unless the user explicitly asks to remove it; fix the underlying issue instead of suppressing the affected feature.
- UI regression tests must follow the actual refresh path; do not manually prepare layout or paging after an action unless production does so, since that can hide stale display ordering.
- When reviewing PRs that stop tracking generated or externally pulled files, verify ignore rules by running the generator/pull command or checking `git status --ignored`; do not assume removed tracked files are ignored.
- When generated or externally pulled files are removed from tracking, verify all CI and release consumers still receive required files or directories.

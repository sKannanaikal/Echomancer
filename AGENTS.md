## Agent skills

### Issue tracker

Track work and specs in [GitHub Issues](https://github.com/sKannanaikal/Echomancer/issues).
See [issue tracker conventions](docs/agents/issue-tracker.md).

### Triage labels

Use `needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human` and `wontfix`.
See [triage labels](docs/agents/triage-labels.md).

### Domain docs

Echomancer uses a single context with [GLOSSARY.md](GLOSSARY.md) and
[architecture decisions](docs/adr/). See [domain guidance](docs/agents/domain.md).

## GitHub identity

Use the `echomancer-codex` launcher for agent work. Before committing or
writing to GitHub, verify that both Git identities are `echomancer-agent[bot]`,
that origin resolves to this repository over HTTPS, and that `gh` resolves
to `~/.config/echomancer-agent/bin/gh`. If any check fails, stop the write
and report it. Never fall back to personal credentials or print tokens.

## Code layout

- Keep project settings and test selection in the root CMakeLists.txt.
  Register production modules in src/CMakeLists.txt. Each module owns its
  targets, include paths and dependencies in its own CMakeLists.txt.
- Keep the executable entry point in src/main.cpp. Put CLI parsing and
  stream coordination in src/app/.
- Put portable mono Pitch Shift processing in src/pitch_shift/. Keep desktop
  controls, device access and platform headers out of this library.
- Keep native capture and virtual microphone routing in src/pipewire/.
  Add future desktop controls in src/ui/.
  Connect these modules through the app target.
- Add automated checks in tests/ and register them in tests/CMakeLists.txt.
  Build and run CTest before publishing changes.

## Publishing

Push completed work directly to main unless the user requests another workflow.
Use detailed commit messages with a concise subject and a body explaining the
motivation, behavior changes and validation. Keep the GitHub identity checks above.

## C++ conventions and dependencies

- Keep each project function within 40 lines including the signature and braces.
- Document interfaces with Doxygen-style comments. Format project C++ with
  the root .clang-format and leave dependency sources untouched.
- Use C++23 and std::print or std::println for text. Keep binary audio separate.
- Parse CLI arguments with Boost.Program_options in src/app/cli.cpp.
- Write GoogleTest cases in tests/ and use CTest discovery.
- Pin third-party sources as Git submodules under external/. Update
  external/init.sh and external/CMakeLists.txt when dependencies change.
- Run ./external/init.sh before the first build. Configure with
  cmake -S . -B build so clangd can read build/compile_commands.json.

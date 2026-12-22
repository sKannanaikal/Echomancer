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

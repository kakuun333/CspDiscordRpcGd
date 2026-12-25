---
name: git-commit-conventions
description: >
  Enforce consistent, concise, and meaningful Git commit messages
  using predefined commit types, scope naming conventions, and
  formatting rules. Use this skill whenever generating, reviewing,
  validating, or executing Git commits, including when the user
  requests a commit message or Git commit commands.
---

## Git Commit Conventions

All Git commit messages MUST follow the format defined below.

### Format

`<type>(<scope>): <description>`

For breaking changes:

`<type>(<scope>)!: <description>`

### Allowed Types

| Type | Description |
|---|---|
| `init` | Initialize a project. |
| `feat` | Introduce a new feature. |
| `fix` | Fix an existing issue. |
| `style` | Change code formatting without affecting behavior. |
| `theme` | Modify visual appearance or theming. |
| `refactor` | Restructure existing code or configuration without changing behavior. |
| `perf` | Improve performance. |
| `docs` | Update documentation. |
| `chore` | Perform routine maintenance. |
| `build` | Modify the build system or build process. |
| `deps` | Add, remove, or update dependencies. |
| `revert` | Revert a previous change. |
| `remove` | Remove existing features or functionality. |
| `security` | Improve security or fix security vulnerabilities. |

### Rules

- MUST use one of the allowed types.
- MUST use lowercase English for types and scopes.
- MUST use kebab-case for scopes containing multiple words.
- MUST use the affected module, component, or application name as the scope.
- MUST start descriptions with an action verb.
- MUST keep descriptions concise, specific, and meaningful.
- MUST NOT end descriptions with punctuation.
- MUST keep each commit focused on a single logical change.
- MUST accurately describe the actual changes.
- MUST mark breaking changes with `!` immediately after the scope.
- MUST NOT commit credentials, tokens, private keys, or unencrypted secrets.

### Examples

- `feat(niri): Add window switching shortcuts`
- `fix(fcitx5): Fix input method switching issue`
- `theme(noctalia): Enable dynamic wallpaper colors`
- `deps(flake): Update nixpkgs input`
- `refactor(home): Split application modules`
- `build(export): Unify project build and export workflows`
- `perf(renderer): Reduce rendering overhead`
- `remove(legacy): Remove legacy compatibility features`
- `security(auth): Strengthen token validation`
- `refactor(api)!: Restructure public interfaces`
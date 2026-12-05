# Artaku

Personal financial command center for Omarchy Linux.

## Keyboard Shortcuts

| Shortcut | Action |
|---|---|
| `1` – `7` | Switch between Overview, Records, Goals, Roadmap, AI Agents, Reports, and Settings |
| `N` | New financial record (or new goal on Goals view) |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo / Redo |
| `Ctrl+E` | Export JSON backup via `xdg-desktop-portal` |
| `?` | Toggle shortcut help overlay |
| `Q` | Quit |

## Build, Test & Install

```sh
./bin/build
./bin/test
./bin/install
```

## Headless AI Agent CLI

```sh
artaku status --json
artaku records --json
artaku propose --json --file proposal.json
artaku skill install
```

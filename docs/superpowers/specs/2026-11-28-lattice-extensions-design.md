# Lattice extensions, end4-style keybinds, settings panel — design

Date: 2026-11-28 · Status: draft for approval

Publishing: the user approved creating `tarzo-codes/lattice-extensions` as a **public**
GitHub repo and pushing to it, and committing/pushing the lattice changes.

## Intent

lattice (`~/lattice`, github.com/tarzo-codes/lattice) is a DWL v0.9 fork. It must stay a
plain, lightweight DWL: anyone can edit `config.h`, rebuild, and use it with nothing else.

Around it, a separate **extensions** repo holds everything optional: a status bar, a GUI
settings panel, and later the user's own apps (their own terminal, launcher, etc.). The user
wants to log into lattice today, with keybinds that match the end4 Hyprland dotfiles they
already know, and change keybinds and default apps from a GUI instead of editing C.
Settings must move between machines easily (export/import), including keybind sets other
people publish in their own repos.

The user builds their own tools for fun (Tarsh, their shell, is from-scratch C). The bar and
panel start "DWL-like" (small, simple) and grow features later.

## Goals

1. lattice's `config.h` uses end4-style keybinds (Super-based), so the user can log in and work.
2. New public repo `tarzo-codes/lattice-extensions` with:
   - `bar/` — status bar (fork of dwlb), plus a status-text script.
   - `settings/` — GTK4 settings panel (`lattice-settings`).
   - `session/` — `lattice-session` start script and the login-screen `.desktop` file.
   - room for `apps/` later (nothing built there now).
3. Settings panel v1: edit keybinds, pick default apps, a few appearance/input values;
   Apply regenerates lattice's `config.h`, rebuilds and installs lattice; export/import
   settings files.
4. Super+I opens the settings panel (end4's "settings app" key).

## Non-goals (v1)

- Live reload. Changes apply on next login (approach A, chosen by the user).
- Clickable tags in the bar (needs DWL's IPC patch in lattice — a later feature).
- end4 features vanilla DWL can't do: tap-Super launcher, directional focus/move, scratchpad,
  pinning, workspace 10, overview. Later, as lattice patches.
- The user's own terminal/launcher apps. foot and wmenu stay the defaults.
- Editing rules, layouts, monitor rules from the GUI (template keeps upstream defaults).

## Anti-goals

- lattice must never depend on the extensions. Build, install and run without them.
- The panel must never silently destroy a hand-edited `config.h`.
- Importing a file or URL must never run anything. Imported commands are shown before saving.

## Constraints

- Fedora 44, wlroots 0.20.2, DWL v0.9 base. Login manager is **Plasma Login Manager**
  (SDDM fork); it reads `/usr/share/wayland-sessions`, runs sessions via `/bin/sh`
  (`/etc/plasmalogin/wayland-session`, sources `/etc/profile` and `~/.profile`, never the
  user's login shell Tarsh). The greeter user can't read `/home/tarzo` (mode 0700), so
  session files must not use `TryExec` with a home path.
- Everything installs to `~/.local` (PREFIX). Only the session file needs sudo; the user runs
  sudo, never Claude.
- Git identity per repo: `TarZo <212222582+tarzo-codes@users.noreply.github.com>`.
- Look: Nocturne palette (`~/nocturne-kde/src/palette.py`): crust `#090c13`, base `#10151f`,
  surface `#1a2130`, border `#2b3448`, text `#e3e7f1`, subtext `#a3acc2`, muted `#69738c`,
  mint `#3ddbb5` (primary accent), on_mint `#06201a`, violet `#b49cff`, red `#ff6b8b`.
  Font: JetBrainsMono Nerd Font.

## Approaches considered

**Bar:** (A, chosen) fork dwlb (small finished C bar for DWL; libwayland-client, pixman,
fcft) into `bar/`, keeping upstream history via `git subtree` so fixes can be pulled.
(B) DWL's built-in bar patch — not an extension, couples bar to compositor. (C) from-scratch
bar — most fun, but nothing usable for a while.

**Settings panel:** (A, chosen) GTK4 app in C — same language as lattice and Tarsh, GTK4 in
Fedora, styled with Nocturne colours via GTK CSS. (B) Qt6/QML — fits KDE but C++.
(C) terminal UI — not a "panel".

**How config changes apply:** (A, chosen by the user) the panel generates `config.h` and
rebuilds lattice; changes take effect at next login. (B) runtime config file in lattice with
live reload — rejected: big divergence from DWL, and lattice must stay plain DWL.

## Design

### 1. lattice keybinds (lattice repo, `config.h` only)

`MODKEY` becomes `WLR_MODIFIER_LOGO` (Super). Default apps as `static const char *` arrays:
terminal `foot`, launcher `wmenu-run`, file manager `dolphin`, browser `firefox`,
settings `lattice-settings`, lock `swaylock`.

| Keys | Action (DWL function) |
|---|---|
| Super+Return, Super+T, Ctrl+Alt+T | terminal (spawn) |
| Super+Space | launcher (spawn) — replaces end4's tap-Super |
| Super+E / Super+W / Super+I | file manager / browser / settings panel |
| Super+Q | close window (killclient) |
| Super+1…9 | view tag N |
| Super+Alt+1…9 | send window to tag N (tag) — end4 uses Alt for "send" |
| Super+Ctrl+1…9 | toggle tag N in view (toggleview) |
| Super+0 / Super+Alt+0 | view all tags / window on all tags |
| Super+Left/Up, Super+Right/Down | focusstack -1 / +1 |
| Super+Shift+Up | zoom (swap with master) |
| Super+Semicolon / Super+Apostrophe | setmfact -0.05 / +0.05 (end4 split ratio keys) |
| Super+Shift+Left/Right | incnmaster +1 / -1 (my call: closest DWL meaning) |
| Super+Alt+Space | togglefloating |
| Super+F | togglefullscreen |
| Super+D | toggle monocle layout (end4 "maximize") — small `togglemonocle` helper defined in config.h, outside the generated regions (my call; vanilla setlayout can't toggle tile↔monocle) |
| Super+Comma / Super+Period, Super+Shift+Comma/Period | focusmon / tagmon |
| Super+L | lock (`swaylock -f -c 090c13`) |
| Super+Shift+L | suspend (`systemctl suspend`) |
| Ctrl+Alt+Delete | quit lattice → back to login (end4's session-menu key; my call) |
| Volume/mute/mic keys | `wpctl` as end4 does (2% steps, limit 1.5) |
| Brightness keys | `brightnessctl s 5%+/-` |
| Media keys, Super+Shift+N/B/P | `playerctl` next/previous/play-pause |
| Super+Shift+M / Super+Alt+M | mute speaker / mute mic |
| Super+left-drag / Super+right-drag | move / resize (moveresize) |
| Ctrl+Alt+F1…F12 | switch VT (kept from DWL) |

Upstream's Alt-based binds are removed. Colours set to Nocturne (border focus mint, unfocused
border, root bg crust). New runtime deps: `swaylock brightnessctl playerctl` (dnf, user runs).
Binds are emitted using lattice's existing macros (`TAGKEYS` replaced by an end4-style macro).

### 2. extensions repo layout

```
lattice-extensions/
  Makefile            # make / make install PREFIX=~/.local → builds+installs all parts
  bar/                # dwlb via git subtree (upstream github.com/kolunmi/dwlb)
    config.h          # Nocturne colours, JetBrainsMono Nerd Font
    lattice-status    # shell loop: date/time, volume, battery → `dwlb -status all …`
  settings/           # lattice-settings (GTK4, C)
  session/
    lattice-session   # start script (see 3)
    lattice.desktop   # Exec=/home/<user>/.local/bin/lattice-session (generated at install)
  docs/
```

### 3. Session start

`lattice-session` (POSIX sh, installed to `~/.local/bin`):
exports `XDG_CURRENT_DESKTOP=lattice`, prepends `~/.local/bin` to PATH, then
`exec lattice -s 'lattice-status & exec dwlb -font "JetBrainsMono Nerd Font:size=11"'`.
DWL pipes its status output into the `-s` command's stdin, which is how dwlb gets tags,
layout and title without the IPC patch. If dwlb is missing, the script falls back to
plain `exec lattice`. The installed `/usr/share/wayland-sessions/lattice.desktop` changes
from the lattice binary to `lattice-session` (user re-runs the sudo install).
lattice's own `lattice.desktop` stays as is, so lattice works without extensions.

### 4. Settings panel (`lattice-settings`)

**Source of truth:** `~/.config/lattice/lattice.conf` — GLib `GKeyFile` (INI), human
readable, also the export/import format. Sections:

- `[lattice]` `source=~/lattice` (path to the lattice checkout), `version=1`.
- `[apps]` `terminal=foot`, `launcher=wmenu-run`, `filemanager=dolphin`, `browser=firefox`,
  `settings=lattice-settings`, `lock=swaylock -f -c 090c13`, plus user-added names.
- `[keybinds]` one line per bind: `Super+Return=spawn:terminal`, `Super+Q=killclient`,
  `Super+Alt+3=tag:3`, `Super+Space=spawn:launcher`, `Super+X=exec:some command`.
  Action vocabulary = the DWL functions in the table above (spawn app / exec command / view /
  tag / toggleview / toggletag / focusstack / setmfact / incnmaster / zoom / killclient /
  togglefloating / togglefullscreen / setlayout / focusmon / tagmon / quit).
- `[appearance]` `borderpx`, `focuscolor`, `bordercolor`, `rootcolor`, `sloppyfocus`.
- `[input]` `xkb_layout`, `xkb_options`, `repeat_rate`, `repeat_delay`, `tap_to_click`,
  `natural_scrolling`.

Defaults shipped with the panel reproduce section 1 exactly.

**Generation — marked regions (my call, after the builder check):** the panel does *not*
own a full template. lattice's `config.h` (and `config.def.h`, so fresh copies have them too)
contains marker comments around the parts the panel manages:

```c
/* lattice-settings:begin apps */ … /* lattice-settings:end apps */
```

Regions: `appearance`, `input`, `apps`, `keys`, `buttons`. On Apply the panel replaces only
the text between each begin/end pair and leaves everything else in the file untouched — hand
edits to rules, layouts, monitor rules, helper functions and anything future lattice patches
add (IPC, scratchpad…) survive. Missing or duplicated markers → refuse to write and explain.
The markers are plain comments, so lattice builds and runs fine without the extensions.
The section 1 `config.h` is written with these markers, and the panel's defaults must
generate region contents identical to it (a test checks this), so the first Apply on a fresh
setup is a no-op diff.

**Apply:**
1. Validate (no duplicate key combos, known actions, non-empty commands).
2. Hand-edit check: the panel stores the SHA-256 of each region it last wrote in
   `~/.local/state/lattice/regions.sha256`. If a region's current text matches neither that
   hash nor the defaults' output, show which region was edited by hand and ask before
   overwriting it (a backup is kept). Text outside regions is never checked or touched.
3. Copy current `config.h` to `config.h.bak`, write the new one, run `make install` in the
   lattice source dir (async, output shown in an expandable log). On failure restore the
   backup and show the error.
4. On success: "Saved. Log out and back in to apply."
   The panel never commits to git; the change shows up as a normal diff in `~/lattice`.

**Window layout (GTK4, Nocturne CSS):** sidebar with pages *Keybinds*, *Apps*, *Appearance*,
*Input*, *Import/Export*; an Apply button in the header bar.

```
┌ Lattice Settings ─────────────────────────────── [Apply] ┐
│ Keybinds    │  Search binds…                    [+ Add]   │
│ Apps        │  Super+Return     Open terminal    [✎][🗑]   │
│ Appearance  │  Super+Q          Close window     [✎][🗑]   │
│ Input       │  Super+Alt+1      Send to tag 1    [✎][🗑]   │
│ Import/Exp. │  …                                          │
└─────────────┴─────────────────────────────────────────────┘
```

- *Keybinds:* list with search; Add/Edit dialog records a key combo by pressing it
  (GtkEventControllerKey; shows conflicts live) and picks an action from a dropdown
  (spawn → choose from `[apps]`; exec → free command; tag/view → number).
- *Apps:* each role with a picker listing installed apps (from `.desktop` files via
  `GAppInfo`) or a custom command; Add role for new names.
- *Import/Export:* Export writes the current `lattice.conf` (whole file, or keybinds+apps
  only) to a chosen file. Import takes a file or an https URL (raw GitHub etc.), parses it
  with GKeyFile, and shows a review list: added / changed / removed binds and apps with the
  exact commands, each with a checkbox. Nothing is written until the user confirms; the
  merged result lands in the in-memory settings, saved on Apply. `[appearance]` and
  `[input]` changes appear in the same review list; `[lattice]` (machine-specific paths) is
  always ignored on import (my call).
  URL fetch uses libsoup3; non-https URLs are refused.

### 5. Build & install

`make install PREFIX=~/.local` in the extensions repo installs `dwlb`, `lattice-status`,
`lattice-session`, `lattice-settings`, the settings defaults and template under
`~/.local/share/lattice-settings/`, and a `lattice-settings.desktop` app entry. Build deps
(user runs dnf): `fcft-devel gtk4-devel libsoup3-devel` (+ pixman-devel, wayland-devel
already present). The repo README gives the sudo command for the session file.

## Left to the builder

- Exact dwlb `config.h` values beyond colours/font; status script fields and refresh rate.
- GTK widget choices, CSS details, code structure inside `settings/`.
- Template placeholder syntax and how the generator emits C.
- Tests: generator unit tests (conf → config.h, defaults reproduce section 1, round-trip
  export→import), plus building lattice with a generated config.h.

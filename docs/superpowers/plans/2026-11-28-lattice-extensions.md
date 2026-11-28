# Lattice Extensions Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** end4-style keybinds in lattice, plus a new `lattice-extensions` repo with a dwlb-based bar, a session script, and a GTK4 settings panel that rewrites marked regions of lattice's `config.h` and rebuilds it.

**Architecture:** lattice's `config.h` gains comment markers around five regions. A plain-C core library (`settings/core/`, GLib only, no GTK) loads/saves `lattice.conf`, generates region text, splices regions into `config.h`, and diffs imports; it is unit-tested with GLib's `g_test`. A thin GTK4 UI (`settings/ui/`) sits on that core. The bar is dwlb pulled in with `git subtree`.

**Tech Stack:** C11, GLib/GIO (GKeyFile, GChecksum, GSubprocess), GTK4 4.22, libsoup3, dwlb (wayland-client, pixman, fcft), POSIX sh.

**Spec:** `docs/superpowers/specs/2026-11-28-lattice-extensions-design.md` (in `~/lattice`)

## Global Constraints

- Fedora 44, wlroots 0.20.2, lattice = dwl v0.9 at `~/lattice`; everything installs with `PREFIX=$(HOME)/.local`.
- Never run sudo; give the user the exact command.
- Git identity per repo: `TarZo <212222582+tarzo-codes@users.noreply.github.com>`; commits end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- `tarzo-codes/lattice-extensions` is **public**; lattice changes are pushed to `tarzo-codes/lattice`.
- lattice must build and run without the extensions; markers are plain C comments.
- Import never executes anything; non-https URLs refused; `[lattice]` section ignored on import.
- Nocturne colours: crust `#090c13`, base `#10151f`, surface `#1a2130`, border `#2b3448`, text `#e3e7f1`, subtext `#a3acc2`, muted `#69738c`, mint `#3ddbb5`, on_mint `#06201a`, violet `#b49cff`, red `#ff6b8b`. Font: `JetBrainsMono Nerd Font`.
- Session file must not use `TryExec` with a home path (greeter can't read `/home/tarzo`).

## Review Focus

1. Commands containing `"` or `\` (e.g. `exec:notify-send "hi"`) must produce valid, correctly escaped C string literals — test in Task 3 (`test_escape_command`).
2. Shift binds: `Super+Shift+n` and `Super+Shift+comma` must emit the shifted keysym (`XKB_KEY_N`, `XKB_KEY_less`), or the bind silently never fires — test in Task 3 (`test_shift_keysym`).
3. Duplicate combos written differently (`Alt+Super+1` vs `Super+Alt+1`) must be detected as the same combo — test in Task 3 (`test_duplicate_normalized`).
4. `config.h` with a missing or doubled marker must be refused, not half-written — test in Task 4 (`test_splice_bad_markers`).
5. A failed `make install` must restore `config.h.bak` so lattice still builds — test in Task 4 (`test_apply_restores_on_failure`, using a fake source dir whose Makefile exits 1).

---

### Task 1: lattice — end4 keybinds, Nocturne colours, region markers

**Files:**
- Modify: `~/lattice/config.def.h` and `~/lattice/config.h` (identical content after this task)

**Interfaces:**
- Produces: five marker pairs, exactly `/* lattice-settings:begin NAME */` … `/* lattice-settings:end NAME */`, each on its own line, NAME ∈ `appearance`, `input`, `apps`, `keys`, `buttons`. Region bodies are in the canonical format Task 3 emits (see Task 3 "Canonical format").
- Produces: `static void togglemonocle(const Arg *arg);` defined in config.h **outside** regions, after `keys[]`'s forward needs (declare before `keys[]`, define after `buttons[]`): if `selmon->lt[selmon->sellt]->arrange == monocle` → `setlayout(&(Arg){.v = &layouts[0]})`, else `setlayout(&(Arg){.v = &layouts[2]})`.

- [ ] **Step 1:** Wrap `sloppyfocus`, `borderpx`, `rootcolor`, `bordercolor`, `focuscolor`, `urgentcolor` in the `appearance` region with values: sloppyfocus 1, borderpx 2, rootcolor `0x090c13ff`, bordercolor `0x2b3448ff`, focuscolor `0x3ddbb5ff`, urgentcolor `0xff6b8bff`. Leave `snap`, `bypass_surface_visibility`, `fullscreen_bg` outside.
- [ ] **Step 2:** Wrap `xkb_rules` (layout `"us"`, options NULL), `repeat_rate` 25, `repeat_delay` 600, `tap_to_click` 1, `natural_scrolling` 0 in the `input` region (move those definitions next to each other; other libinput settings stay outside).
- [ ] **Step 3:** `#define MODKEY WLR_MODIFIER_LOGO`. Replace `termcmd`/`menucmd` with the `apps` region: one `#define APP_<NAME> "<cmd>"` per role — TERMINAL `foot`, LAUNCHER `wmenu-run`, FILEMANAGER `dolphin`, BROWSER `firefox`, SETTINGS `lattice-settings`, LOCK `swaylock -f -c 090c13`.
- [ ] **Step 4:** Replace `TAGKEYS` and `keys[]` contents with the `keys` region containing every bind in spec §1 table (generated-style: one `{ mods, XKB_KEY_x, func, arg },` per line, no TAGKEYS macro; spawn uses `SHCMD(APP_TERMINAL)`; exec uses `SHCMD("…")`). Keep the `CHVT` define outside the region; the region lists the 12 `chvt` binds explicitly. Remove Ctrl+Alt+BackSpace. Super+D → `togglemonocle`.
- [ ] **Step 5:** Wrap `buttons[]` contents in the `buttons` region (unchanged three binds). Leave `axes[]` untouched.
- [ ] **Step 6:** Copy the result to `config.def.h` (`cp config.h config.def.h`).
- [ ] **Step 7: Verify build.** Run `make clean && make 2>&1 | grep -E 'warning|error'`. Expected: no output, `./lattice -v` prints a version.
- [ ] **Step 8:** `make install`; commit "Use end4-style Super keybinds, Nocturne colours, settings markers"; `git push origin main`.

### Task 2: extensions repo, bar, status script, session

**Files:**
- Create repo `~/lattice-extensions` with: `Makefile`, `README.md`, `LICENSE` (GPL-3.0, matching dwl/dwlb), `.gitignore`
- Create: `bar/` (dwlb subtree), `bar/config.h`, `bar/lattice-status`
- Create: `session/lattice-session`, `session/lattice.desktop.in`

**Interfaces:**
- Produces: top-level `make` builds `bar/dwlb` and `settings/lattice-settings` (settings target added in Task 5; until then `make` builds bar only); `make install` installs to `$(PREFIX)/bin`: `dwlb`, `lattice-status`, `lattice-session`, and `$(PREFIX)/share/lattice-extensions/lattice.desktop` (generated from `.in` with `@BINDIR@` → absolute `$(PREFIX)/bin`).
- Produces: `make test` target (empty until Task 3).

- [ ] **Step 1:** `git init -b main`, set local identity, `git subtree add --prefix=bar https://github.com/kolunmi/dwlb.git main --squash`. Add `upstream-dwlb` note to README.
- [ ] **Step 2:** `bar/config.h` from `bar/config.def.h`: font `"JetBrainsMono Nerd Font:size=11"`; colours — inactive fg text `#e3e7f1` on crust `#090c13`, active fg `on_mint #06201a` on mint `#3ddbb5`, occupied fg mint, urgent fg crust on red `#ff6b8b`, middle (title) fg subtext on base `#10151f`.
- [ ] **Step 3:** `bar/lattice-status` (POSIX sh, executable): loop every 5 s, build `"<vol> │ <bat> │ %a %d %b  %I:%M %p"`; volume from `wpctl get-volume @DEFAULT_AUDIO_SINK@` (`MUTED` → muted icon), battery from `/sys/class/power_supply/BAT*/capacity` (omit segment if none); Nerd Font icons; send with `dwlb -status all "$text"`; exit when `dwlb` is not running (`pgrep -x dwlb` fails 3 times in a row).
- [ ] **Step 4:** `session/lattice-session` (POSIX sh): `export XDG_CURRENT_DESKTOP=lattice XDG_SESSION_TYPE=wayland`; `PATH="$HOME/.local/bin:$PATH"`; if `command -v dwlb` → `exec lattice -s 'lattice-status & exec dwlb -font "JetBrainsMono Nerd Font:size=11"'`, else `exec lattice`.
- [ ] **Step 5:** `session/lattice.desktop.in`: Name=Lattice, Comment, `Exec=@BINDIR@/lattice-session`, Type=Application, DesktopNames=lattice;wlroots. No TryExec.
- [ ] **Step 6: Verify.** `make && make install`; `desktop-file-validate` shows only the DesktopNames notice; `sh -n` passes on both scripts; `dwlb -h` runs.
- [ ] **Step 7:** Commit; `gh repo create tarzo-codes/lattice-extensions --public --source . --remote origin --push --description "Optional extensions for the lattice Wayland compositor: bar, settings panel, apps"`.

### Task 3: settings core — model, conf I/O, region generator

**Files:**
- Create: `settings/core/settings.h`, `settings/core/settings.c` (model + GKeyFile I/O + defaults + validation)
- Create: `settings/core/keys.h`, `settings/core/keys.c` (combo parsing/normalising, keysym mapping)
- Create: `settings/core/generate.h`, `settings/core/generate.c` (region text)
- Create: `settings/data/defaults.conf` (spec §1 as lattice.conf)
- Test: `settings/tests/test_core.c`; Makefile target `make test`

**Interfaces:**
- Produces:
  ```c
  typedef struct { char *combo; char *action; } LsBind;          /* combo normalised */
  typedef struct { char *name; char *command; } LsApp;
  typedef struct {
      char *source;                       /* [lattice] source */
      GPtrArray *apps, *binds;            /* of LsApp*, LsBind* */
      int borderpx, sloppyfocus;
      char *rootcolor, *bordercolor, *focuscolor, *urgentcolor;  /* "#rrggbb" */
      char *xkb_layout, *xkb_options; int repeat_rate, repeat_delay, tap_to_click, natural_scrolling;
  } LsSettings;
  LsSettings *ls_settings_load(const char *path, GError **err);   /* missing file → defaults */
  LsSettings *ls_settings_defaults(void);
  gboolean    ls_settings_save(const LsSettings *s, const char *path, GError **err);
  void        ls_settings_free(LsSettings *s);
  GPtrArray  *ls_settings_validate(const LsSettings *s);          /* of char* messages; empty = ok */
  char       *ls_combo_normalize(const char *combo, GError **err); /* "alt+super+1" → "Super+Alt+1" */
  char       *ls_generate_region(const LsSettings *s, const char *name); /* body text, no markers */
  char       *ls_c_escape(const char *s);
  ```
- Defaults path: `$(PREFIX)/share/lattice-settings/defaults.conf`, overridable with env `LATTICE_SETTINGS_DATA` (tests use the source tree).

**Conf format:** `[keybinds]` key = combo, value = action. GKeyFile keys can't contain `[`/`=` — combos never do. Modifier order canonical: `Super+Ctrl+Alt+Shift+<key>`; key part is an xkb keysym name as typed by user, case-insensitive for letters (stored lowercase), names like `Return`, `space`, `XF86AudioRaiseVolume` kept as given by `xkb_keysym_from_name(..., XKB_KEYSYM_CASE_INSENSITIVE)` → `xkb_keysym_get_name`.

**Actions:** `spawn:<app>`, `exec:<cmd>`, `view:<1-9|all>`, `tag:…`, `toggleview:…`, `toggletag:…`, `focusstack:<+1|-1>`, `setmfact:<±float>`, `incnmaster:<±int>`, `zoom`, `killclient`, `togglefloating`, `togglefullscreen`, `togglemonocle`, `focusmon:<left|right>`, `tagmon:<left|right>`, `chvt:<1-12>`, `quit`.

**Canonical format** (Task 1's hand-written regions must match byte-for-byte):
- appearance: `static const int sloppyfocus = 1;` / `static const unsigned int borderpx = 2;` / `static const float rootcolor[] = COLOR(0x090c13ff);` … one per line, that order.
- input: `static const struct xkb_rule_names xkb_rules = { .layout = "us", .options = NULL };`, then repeat_rate, repeat_delay, tap_to_click, natural_scrolling as `static const int x = N;`.
- apps: `#define APP_TERMINAL "foot"` (name uppercased, non-alnum → `_`), conf order.
- keys: `\t{ MODS, XKB_KEY_x, func, ARG },` per bind in conf order, MODS = `MODKEY` for Super then `|WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT|WLR_MODIFIER_SHIFT`, or `0`; ARG: spawn → `SHCMD(APP_X)`, exec → `SHCMD("escaped")`, tag-like → `{.ui = 1 << (N-1)}` or `{.ui = ~0}`, focusstack/incnmaster → `{.i = N}`, setmfact → `{.f = N.NNf}`, mon → `{.i = WLR_DIRECTION_LEFT}`, chvt → `{.ui = N}`, others → `{0}`.
- buttons: the three upstream button binds, fixed.

Shift keysym rule: with Shift, a letter keysym is uppercased; digits/punctuation map via the US table `1!2@3#4$5%6^7&8*9(0)-_=+[{]}\|;:'",<.>/?`~` (e.g. `comma` → `less`, `1` → `exclam`); other keysyms unchanged.

- [ ] **Step 1: Write failing tests** in `test_core.c` (g_test): `test_defaults_roundtrip` (defaults → save → load equals); `test_combo_normalize` (`"alt+SUPER+1"` → `"Super+Alt+1"`; `"Super+Bogus"` → error); `test_shift_keysym` (`Super+Shift+n` line contains `XKB_KEY_N`; `Super+Shift+comma` → `XKB_KEY_less`); `test_escape_command` (`exec:notify-send "a\b"` → `SHCMD("notify-send \"a\\b\"")`); `test_duplicate_normalized` (binds `Alt+Super+1` and `Super+Alt+1` → validate returns 1 message); `test_validate_unknown_action` and `test_validate_missing_app` (`spawn:nope` with no app → message); `test_defaults_match_lattice` (for each region, `ls_generate_region(defaults)` equals the text between markers in `~/lattice/config.h` — path from env `LATTICE_SRC`, skipped if unset).
- [ ] **Step 2:** `make test` → fails to compile/link.
- [ ] **Step 3:** Implement the interfaces above (link `glib-2.0 xkbcommon`).
- [ ] **Step 4:** `LATTICE_SRC=~/lattice make test` → all pass. If `test_defaults_match_lattice` fails on whitespace only, fix Task 1's `config.h`/`config.def.h` to the generator's output (generator is the source of truth), rebuild lattice, commit in lattice.
- [ ] **Step 5:** Commit.

### Task 4: settings core — splice, apply, hand-edit check, import diff, export

**Files:**
- Create: `settings/core/apply.h`, `settings/core/apply.c`
- Create: `settings/core/porting.h`, `settings/core/porting.c`
- Test: extend `settings/tests/test_core.c`

**Interfaces:**
- Consumes: Task 3 API.
- Produces:
  ```c
  char    *ls_splice(const char *config_text, const LsSettings *s, GError **err); /* replaces 5 region bodies */
  GPtrArray *ls_hand_edited_regions(const char *config_text, const char *state_hash_path); /* names */
  gboolean ls_record_hashes(const char *config_text, const char *state_hash_path, GError **err);
  void     ls_apply_async(const LsSettings *s, GCancellable *c, GAsyncReadyCallback cb, gpointer data);
  gboolean ls_apply_finish(GAsyncResult *r, char **log, GError **err);
  typedef enum { LS_CHANGE_ADDED, LS_CHANGE_CHANGED, LS_CHANGE_REMOVED } LsChangeKind;
  typedef struct { LsChangeKind kind; char *section, *key, *old_value, *new_value; gboolean accepted; } LsChange;
  GPtrArray *ls_import_diff(const LsSettings *current, const LsSettings *incoming); /* of LsChange*, skips [lattice] */
  void       ls_import_apply(LsSettings *current, GPtrArray *changes);          /* only accepted */
  gboolean   ls_export(const LsSettings *s, const char *path, gboolean binds_and_apps_only, GError **err);
  ```
- State hash file: `$XDG_STATE_HOME/lattice/regions.sha256` (default `~/.local/state/lattice/`), lines `NAME SHA256`.
- Apply sequence (in a GTask thread): read `<source>/config.h` → splice (error aborts, nothing written) → copy to `config.h.bak` → write → `GSubprocess` `make install` in source dir, collecting stdout+stderr into `log` → on non-zero exit restore `config.h.bak` and return error with log → on success record hashes.
- Removed entries in an import diff are proposed only when incoming has the section at all (a keybinds-only file never proposes removing apps).

- [ ] **Step 1: Write failing tests:** `test_splice_replaces_only_regions` (text outside markers byte-identical; region bodies = generator output); `test_splice_bad_markers` (missing `end keys` → error, and doubled `begin apps` → error); `test_hand_edit_detect` (record hashes, alter text inside `keys` → returns `["keys"]`; alter text outside regions → empty); `test_apply_restores_on_failure` (temp source dir with valid marked `config.h` and Makefile whose `install:` runs `exit 1` → finish returns FALSE, `config.h` equals original); `test_apply_success` (Makefile `install:` `true` → TRUE, config.h updated, hash file written); `test_import_diff` (changed bind, added app, `[lattice]` difference ignored); `test_export_partial` (binds_and_apps_only → no `[appearance]`/`[input]`/`[lattice]` groups).
- [ ] **Step 2:** `make test` → new tests fail.
- [ ] **Step 3:** Implement.
- [ ] **Step 4:** `make test` → all pass.
- [ ] **Step 5:** Commit.

### Task 5: settings UI (GTK4)

**Files:**
- Create: `settings/ui/main.c` (GtkApplication `io.github.tarzo_codes.LatticeSettings`, window, sidebar + GtkStack), `settings/ui/page_keybinds.c`, `settings/ui/page_apps.c`, `settings/ui/page_appearance.c` (appearance + input as two groups), `settings/ui/page_porting.c` (import/export), `settings/ui/bind_dialog.c`, `settings/ui/fetch.c` (libsoup3 https GET → bytes), `settings/ui/style.css` (embedded via GResource), `settings/ui/ui.h`
- Create: `settings/data/lattice-settings.desktop`
- Modify: top-level `Makefile` (build/install settings; install `defaults.conf` to `$(PREFIX)/share/lattice-settings/`)

**Interfaces:**
- Consumes: Tasks 3–4 API. Settings live in one `LsSettings*` owned by the window; pages mutate it and call `ui_mark_dirty()`.
- Conf path: `$XDG_CONFIG_HOME/lattice/lattice.conf`; created from defaults on first save.

- [ ] **Step 1:** Window per spec §4 mock: header bar with title and `Apply` (suggested-action, insensitive until dirty); sidebar `GtkStackSidebar`: Keybinds, Apps, Appearance, Import/Export. CSS uses Nocturne colours (window bg base, sidebar crust, cards surface, accent mint with on_mint text, borders border colour, font JetBrainsMono Nerd Font for combos).
- [ ] **Step 2:** Keybinds page: `GtkSearchEntry` + `GtkListBox` rows "combo — human description — edit/delete"; human descriptions e.g. `spawn:terminal` → "Open terminal", `tag:3` → "Send window to tag 3". `+ Add` / edit open `bind_dialog`: a "Press keys…" capture area (`GtkEventControllerKey`, builds combo from state+keyval, Esc cancels), live conflict label (uses `ls_combo_normalize` + scan), action dropdown + argument field that switches type (app dropdown / command entry / number spin / direction dropdown).
- [ ] **Step 3:** Apps page: one row per role with command entry and a "Choose…" button listing installed apps from `g_app_info_get_all()` (should_show only; sets command to the app's commandline without field codes `%U %f…`); `+ Add role`; deleting a role used by a bind is refused with a message naming the binds.
- [ ] **Step 4:** Appearance page: spin for borderpx, switch for sloppyfocus, `GtkColorDialogButton` ×4; Input group: layout and options entries, repeat rate/delay spins, tap-to-click and natural-scrolling switches.
- [ ] **Step 5:** Import/Export page: Export (whole / keybinds+apps) via `GtkFileDialog`; Import from file or URL entry (`https://` only, else inline error); load into temp `LsSettings`, show `ls_import_diff` as checkbox list with exact old/new values (commands shown monospace); "Apply selected" → `ls_import_apply` + mark dirty.
- [ ] **Step 6:** Apply: run `ls_settings_validate` (show messages in a dialog and stop if any); `ls_hand_edited_regions` → if non-empty, confirm dialog naming regions ("a backup is kept as config.h.bak"); save conf; `ls_apply_async` with a spinner; result dialog "Saved. Log out and back in to apply." or error with expandable log. Missing `source` dir → error telling the user to set `[lattice] source`.
- [ ] **Step 7: Verify.** `make && make install`; launch `lattice-settings` under Plasma (Wayland); change a bind, Apply → `git -C ~/lattice diff` shows only that line; revert via Apply; export then import the file → diff list empty. Screenshot the window.
- [ ] **Step 8:** Commit and push.

### Task 6: install, session switch, docs

**Files:**
- Modify: `~/lattice-extensions/README.md` (what each part is, deps, build, sudo session command, keybind cheat-sheet)

- [ ] **Step 1:** README with deps line `sudo dnf install fcft-devel gtk4-devel libsoup3-devel swaylock brightnessctl playerctl` and session command `sudo install -m 644 ~/.local/share/lattice-extensions/lattice.desktop /usr/share/wayland-sessions/lattice.desktop`.
- [ ] **Step 2: Verify headless.** `WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 timeout 5 lattice-session` with a nested check: inside, `pgrep -x dwlb` succeeds (run via `-s` override test or log); exit code 124 (timeout) not a crash.
- [ ] **Step 3:** Commit and push both repos; final `git status` clean in both.

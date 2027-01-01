# bed — blood editor

Keyboard-only TUI code editor written in [Blood](https://blood-lang.org). Three panes: project
explorer on the left, a Vim-modal editor with syntax highlighting in the middle, and a read-only
Git status panel on the right (`r` refreshes it).

## Requirements

- Blood 0.0.30+ (`.blood/bin` toolchain)
- Clang 16+ (Blood native backend)
- Optional language servers on `PATH` for LSP diagnostics: `rust-analyzer`, `pyright-langserver`,
  `gopls`, `clangd` (configured manually in `bed/lsp.json` as well)
- Optional Tree-sitter grammar `.so` files for AST navigation/folding/highlighting (see
  [Tree-sitter and AST navigation](#tree-sitter-and-ast-navigation)); without them the editor
  falls back to the built-in lexer highlighting

## Run

```sh
make run                 # open the current directory
make run ARGS="some/dir" # open another project root
```

Other targets:

```sh
make build   # optimized native binary at ./bed
make check   # type/ownership checks
make test    # model, key-handling and headless TUI render tests
make lint    # lint rules
make clean
```

`make build` and `make run` embed the version from `git describe --tags --match 'v*' --dirty`
(falling back to the `package.blood` version when no matching tag exists) and show it at the
bottom left as `bed vX.Y.Z`.

Release targets (require a clean worktree, an `origin` remote and run `check`, `test`, `lint` first):

```sh
make release-patch   # bump patch
make release-minor   # bump minor
make release-major   # bump major
```

Release targets determine the next version from the latest `vX.Y.Z` tag (or `v0.0.0` when there
are no tags), create an annotated tag on `HEAD` and push it to `origin`. They do not modify or
commit project files. Set `RELEASE_DRY_RUN=1` to print the computed tag without changing anything.

## Start screen

Until a file is opened, the Editor pane shows a structured quick-start guide instead of an empty
buffer. **Start here** walks through opening a file (`Enter` in Explorer or `Alt+F` finder),
switching panels (`Tab` / `Shift-Tab`), the basic Vim flow (`i` insert, `Esc` normal, `:w` save),
and full help (`?` / `:help`, `Ctrl+Q` quit). Below it:
- **Panels** — everyday keys for Explorer, Editor, and Git;
- **Alt commands** — `Alt+F` finder, `Alt+H` history, `Alt+T` TODOs, `Alt+D` working diff,
  `Alt+C` conflicts, `Alt+arrows` AST navigation;
- **Ctrl commands** — `Ctrl+Q/C` quit, `Ctrl+E` Explorer, `Ctrl+G` Git, `Ctrl+R` redo,
  `Ctrl+Space` completion, `Ctrl+U` clear input.

The Alt and Ctrl sections sit side by side (shortened labels on narrow panes). The guide adapts to
the editor width and height (fewer rows or no Panels section on short terminals), shows the
currently selected file or an editor message, and keeps `?` / `:help` as the single source for the
complete key map.

## Keys (Vim-style)

Keyboard focus is always active: `Tab` / `Shift-Tab` cycle between visible panels (Explorer,
Editor, Git), and keys bind directly to the focused panel with no separate activation step.

### Panels

| Keys | Action |
|---|---|
| `Tab` / `Shift-Tab` | Cycle keyboard focus between visible panels (Explorer, Editor, Git) |
| `Ctrl-Q` | Quit immediately from any mode, saving the modified buffer first |
| `Ctrl-E` / `Ctrl-G` | Toggle Explorer / Git panel; freed width goes to Editor (except terminal overlay) |
| `Shift-Enter` | Open selected Explorer file or Git Changes file in centered modal editor |
| `~` / `` ` `` | Open centered terminal overlay (works in any non-input mode) |
| `Alt+F` | Open unified picker: Content search by default, `Tab` switches Files / Content (outside editor Insert/Command input) |
| `Alt+D` | Open working-tree diff overlay (same as `d` on Git Changes; outside editor Insert/Command input) |
| `Alt+C` | Open merge-conflict resolver overlay for the active editor buffer (outside editor Insert/Command input) |
| `Alt+H` | Open centered commit-history overlay (outside editor Insert/Command input) |
| `Alt+T` | Open project TODO list overlay (outside editor Insert/Command input) |
| `?` | Toggle key help overlay (in Explorer/Git; in Editor Normal mode use `:help`, while `?` starts backward search) |
| `q` | Quit (in Explorer / Git) |

### Explorer / Git panels

Drag with the mouse inside a panel to select text and copy it immediately via OSC 52; the selection
stays clamped to the panel where the drag started and a small `скопировано` badge appears in the
bottom bar. In the Editor, the line-number/diff gutter is excluded from the copied text. In the
terminal overlay, dragging selects the terminal output rows and copies them as plain text; the
overlay header and the right-hand **Profiles** sidebar (and the session picker/form) are excluded
from selection and cannot be highlighted or copied.

| Keys | Action |
|---|---|
| `j` / `k`, `↓` / `↑` | Move selection in the focused panel |
| `h` / `←` | Collapse directory, or jump to parent directory (Explorer) |
| `l` / `→` | Expand directory, or move to first child (Explorer) |
| `z` / `Z` | Toggle collapse/expand all folders (Explorer) |
| `Enter`, `Space` | Toggle directory, or pin/open selected file in Editor (Explorer) |
| `Shift-Enter` | Open selected Explorer file or Git Changes file in centered modal editor (`Esc`/`q` close in Normal mode; full Vim editing and `:w`) |
| `d` | In Git Changes, open the centered working-tree diff overlay (uncommitted diffs vs `HEAD`) |
| `Enter` | In Git History, open centered commit-details overlay |
| `g g` / `G` | Jump to top / bottom |
| `/` | Search in Explorer (file names) or Git History (tags / commit messages) |
| `c` / `h` | In the Git panel, switch directly to **Changes** / **History** |
| `↓` | In the Git panel, toggle between **Changes** and **History** |
| `r` | Reload tree and Git status/history (Git also auto-refreshes on panel focus/Tab/terminal close) |
| `?` | Toggle key help overlay |
| `q` | Quit |

### Git panel

The right-hand Git panel has working-tree **Changes** (`XY path`, with right-aligned green/red
`+N -M` line counters; `bin`/`large` markers for non-text or oversized files) on top — sized to
their content and capped at half the panel — and **History** below fills all remaining vertical space
for recent commits reachable from `HEAD`
(newest first, up to 200 commits; an unborn branch shows `no commits`). History is grouped into
date sections (`── 2026-01-01 · 3 commits`) with a sticky current-date header while scrolling
and tags rendered as compact yellow pills next to the
short hash before the summary. Press `c` for Changes, `h` for History, or `↓` to toggle the sections;
`j`/`k`, `g g`/`G` and scrolling apply to the selected section. In the Git panel `/` opens a History search over tags
and commit messages (case-insensitive; whitespace-separated terms must all match, across tags and
the commit message); `↑`/`↓` move matches, `Enter` opens the selected commit, and `Esc` closes the
search and restores the full history. History navigation never changes the editor preview.
Press `Alt+H` from the main view to open the same history list in a centered overlay: `j`/`k` or
arrows move the selection, `g`/`G` jump to the first/last commit, `PageUp`/`PageDown`, `Space`/`b`
or `Ctrl-u`/`Ctrl-d` page, `Enter` opens commit details for the selected commit, and `Esc`/`q`/`Alt+H`
close the overlay. Press `/` inside the overlay to filter commits by message, summary and tags
(case-insensitive, whitespace-separated terms); `↑`/`↓` move through matches, `Enter` opens the
selected commit, and `Esc` cancels the search. Press `t` or `v` to toggle the tag-only view:
only tagged commits are listed, grouped by date, with the commit time (`HH:MM`) on the left and
plain tag names separated by `·` in place of the hash and summary.
Pressing `Enter` on a History row opens a large centered commit-details window (4/5 of the screen
by default, like the terminal overlay; `z` toggles maximized). It shows the full hash,
author/committer identity and dates, parents, the complete commit message, then a **Files changed**
summary (`status path (+N -M)` for every file, with totals), then a separate **Diffs** section with
each file's unified patch rendered with old/new line-number gutters, tinted `+`/`-` rows, syntax
highlighting by file extension, stronger inline highlights on the changed part of paired lines,
accented hunk headers, and raised file headers with a status-tinted letter (subject to
binary/large-file and truncation limits).
Pressing `d` on the Git **Changes** section (or `Alt+D` from anywhere outside editor
Insert/Command input) opens the same centered diff window for
**uncommitted changes** (working tree vs `HEAD`, including staged and unstaged edits plus
untracked files as additions); `Enter`/`Space` still opens/pins the selected file in the editor.
Both the Git Changes/status panel and the working-tree diff follow Git's ignore rules, including
the global gitignore (`core.excludesFile` from `~/.gitconfig` or `$XDG_CONFIG_HOME/git/config`,
falling back to `$XDG_CONFIG_HOME/git/ignore` / `~/.config/git/ignore`) together with local
`.gitignore`, `.git/info/exclude` and their `!` re-inclusion precedence; globally ignored files
are omitted instead of appearing as untracked.
The overlay title shows the current branch, uses the same file summary/diff layout and navigation
keys, and `r` reloads the worktree diff without closing it. Both commit and working-tree diff
overlays let you drag with the mouse to select and copy any visible text (file lists, hunks, diff
lines), and **Files changed** status letters use the usual `A` green / `M` yellow / `D` red colors.
Open a conflicted file and press `Alt+C` (or run `:conflicts`) to resolve merge conflicts in a
centered overlay: it lists every conflict, shows the current `OURS`, optional `BASE` (diff3) and
`THEIRS` sections, and lets you accept with `o` ours, `t` theirs, `b` both, `B` base, jump between
conflicts with `n`/`p` (or `j`/`k`), scroll the preview with `PageUp`/`PageDown`, and close with
`Esc`/`q`; resolved buffers are saved immediately. In the editor `]m`/`[m` jump between conflict
markers and conflict marker lines get a red `!` gutter sign.
The diff is loaded only when the window opens, bounded by file/blob/line caps. Metadata,
message, file statistics and individual file diffs are separated by full-width horizontal rules;
tags are rendered as bright yellow pills in the metadata and in the history list. Scroll it with `j`/`k`,
`PageUp`/`PageDown`, `Space`/`b`, `Ctrl-u`/`Ctrl-d`, `g`/`G`; jump between file diffs with
`Tab`/`Shift-Tab`, between hunks with `n`/`p` (or `]`/`[`), resize with `z`, and close with
`Esc`, `Enter` or `q`.
The snapshot (changes, history and the editor diff baseline) refreshes automatically when
closing the terminal overlay, when the app regains terminal focus, when focus moves to the Git
panel, and whenever panel focus or the Git section changes. The event loop also polls a cheap Git metadata fingerprint
(`HEAD`, current branch ref, `packed-refs`, `index`) every 500 ms, so external commits, checkouts
and staging updates appear automatically; a slower 5 s poll refreshes worktree-only status without
walking commit history. History is reloaded only when Git metadata changes, and `r` performs a full
tree + Git reload.

### Git diff gutter (Helix-style)

When a file is open or previewed from a Git repository, the editor compares the buffer against
the `HEAD` blob of that path and renders Helix-style gutter signs:

- `+` added lines — `diff.plus` `#35bf86`
- `~` modified lines — `diff.delta` `#6f44f0`
- `-` deleted lines — `diff.minus` `#f22c86`

Gutter markers update live while editing (autosaved Normal/Visual edits and on Insert `Esc`), and
the editor status line shows `+N -M` stats when focused. `]c` / `[c` jump between changed hunks
with wrap-around. Untracked files (or repositories without `HEAD`) show all lines as added.
Selecting a changed file in the Git panel previews it in the Editor with these markers; `Enter`
or `Space` pins it and focuses the editor. This is the same mental model as Helix: live diff
information lives in the editor gutter, while `d` on the Git Changes section opens a
commit-style modal overlay with the full unified diffs of all uncommitted changes.

### LSP and diagnostics

Language servers run as asynchronous stdio child processes and are auto-discovered from `PATH`
(`rust-analyzer`, `pyright-langserver --stdio`, `gopls`, `clangd`). Add or override servers in
`$XDG_CONFIG_HOME/bed/lsp.json` (or `~/.config/bed/lsp.json`):

```json
{
  "servers": {
    "rust": {
      "command": "rust-analyzer",
      "args": [],
      "extensions": ["rs"],
      "root_markers": ["Cargo.toml"]
    },
    "python": {
      "command": "pyright-langserver",
      "args": ["--stdio"],
      "extensions": ["py", "pyi"],
      "root_markers": ["pyproject.toml", "setup.py"]
    },
    "go": { "disabled": true }
  }
}
```

Each entry overrides the built-in spec with the same language key; `extensions` are matched
case-insensitively without a leading dot, `root_markers` locate the project root for the server
(falling back to the opened project root), and `disabled: true` removes a built-in server. An
invalid `lsp.json` keeps the built-in defaults and shows the error in the status line.

The client implements JSON-RPC 2.0 over stdio with `Content-Length` framing: `initialize` /
`initialized` capability negotiation, `textDocument/didOpen`, debounced `didChange` (120 ms;
incremental UTF-16 ranged changes when the server advertises `change: 2`, full text otherwise),
`didSave` (including text when requested) and `didClose`. Server requests such as
`workspace/configuration` and `client/registerCapability` get proper JSON-RPC replies; stderr is
discarded to prevent pipe backpressure. The TUI event loop multiplexes non-blocking server
stdout with terminal input (20 ms poll only while a server is alive), so indexing and diagnostics
never block typing or rendering.

LSP diagnostics are shown live in the editor: a colored `●` marker in the gutter (error/warning/
info/hint), underlined diagnostic ranges with severity color, an `E/W` count in the editor title,
and server status/errors in the status line. Use `]d` / `[d` in Normal mode to jump to the next /
previous diagnostic, or `:diagnostics` (`:diag`) to open the diagnostics overlay list (`j`/`k` move,
`Enter` jumps, `Esc` closes). Diagnostics refresh for Explorer previews as well. Server work-done
progress (`$/progress`) is shown in the status bar next to the LSP status.

Additional LSP features are wired when advertised by the server in `initialize` capabilities:

- **Signature help**: typing an advertised trigger character (for example `(` or `,`) requests
  `textDocument/signatureHelp`; the active signature and parameter are shown in the bottom hint
  line while in Insert mode, and `Esc` closes them.
- **Inlay hints**: `textDocument/inlayHint` is requested for the whole document after each synced
  version; hints are rendered inline in a dim style at their LSP positions (for example `: i64`).
- **Semantic tokens**: `textDocument/semanticTokens/full` uses the server legend (`tokenTypes`) to
  overlay colors onto Tree-sitter/lexer highlighting for the active document version; stale
  responses are ignored after edits until the next sync.

LSP navigation and editing features work in Normal mode: `K` requests hover documentation in a
scrollable popup, `g d` jumps to the definition (a single location opens immediately; multiple
locations open a selectable list), `g r` lists references in the location overlay (`Enter` jumps,
`j`/`k` move), and `Space r` pre-fills the command line with `:rename ` to rename the symbol under
the cursor; `:rename name`, `:hover`, `:definition`/`:def` and `:references`/`:refs` are also
available as commands. Rename applies the server `WorkspaceEdit` (`changes` and
`documentChanges`) to the active buffer and other files on disk. In Insert mode `Ctrl-Space`
requests completions and the server-provided trigger characters (for example `.`) trigger them
automatically; the completion popup filters by the typed prefix and accepts with `Enter`
(`↑`/`↓`, `Tab`/`Shift-Tab` or `Ctrl-N`/`Ctrl-P` navigate, `Esc` closes).

### TODO comments

TODO-style tags inside comments are highlighted in bold using severity colors: error
(`FIXME`, `FIX`, `BUG`), warning (`HACK`, `WARN`, `WARNING`, `TEMP`), info (`TODO`, `TO-DO`,
`NOTE`, `INFO`, `PERF`, `OPTIMIZE`) and hint (`HINT`, `TIP`, `MARK`, `STUB`, `MOCK`). Tags are
case-sensitive and only match at a word boundary followed by `:` or `(` (for example
`// TODO: ...`, `# FIXME(owner): ...`). The rest of the comment keeps its normal comment color.
Highlights work in regular source files and in fenced code blocks/frontmatter inside Markdown.

Press `Alt+T` outside editor Insert/Command input to open the centered TODO list overlay: it scans
tracked project text files (respecting `.gitignore`, skipping hidden and binary files, bounded by
a per-file byte limit and an item/byte budget with a `truncated` marker) and lists matching tags
with severity letter, `path:line:col` and the trimmed line. Use `j`/`k` or arrows to move,
`PageUp`/`PageDown` or `Ctrl-u`/`Ctrl-d` to page, `Enter` to jump to the tag's file and position,
and `Esc`/`q`/`Alt+T` to close.

### Tree-sitter and AST navigation

The C runtime of Tree-sitter 0.25 is vendored under `vendor/tree_sitter` and linked into the
binary; grammar libraries are loaded dynamically with `dlopen`/`dlsym` (exported symbol
`tree_sitter_<lang>`). `bed` searches for grammar `.so` files in:

1. `BED_GRAMMAR_PATH` (`:`-separated list of directories) and `BED_GRAMMAR_DIR`
2. `$XDG_DATA_HOME/bed/grammars` and `$XDG_DATA_HOME/lapce-nightly/grammars`
3. `~/.local/share/bed/grammars`, `~/.config/bed/grammars`, `~/.local/share/lapce-nightly/grammars`,
   `~/.local/share/tree-sitter/grammars`, `~/.local/share/zed/languages`
4. system library directories (`/usr/lib`, `/usr/local/lib`, …)

Each directory may contain `libtree-sitter-<lang>.so`, `tree-sitter-<lang>.so` or `<lang>.so`.
Built-in extension mapping covers Rust, Python, Go, C, C++, JavaScript/TypeScript, JSON, TOML,
Bash, Markdown, YAML, CSS, HTML, Java, Kotlin, Lua and Ruby. Grammars with ABI 13–15 are accepted.

Each open buffer keeps one parser and parse tree (`src/tree_sitter/ast.blood`). After an edit,
the buffer text is diffed against the previous snapshot, a single `TSInputEdit` is applied to the
old tree and Tree-sitter reparses incrementally; changing files reuses the parser and uses a fresh
tree. The parse cache also stores function/type spans, fold ranges and per-line highlight spans;
large files (>20k lines, >2 MB) skip the cached highlight spans and use the lexer fallback.

- `]f` / `[f` and `]t` / `[t` jump between function/type definitions with wrap-around.
- `g p` / `g c` / `g s` / `g S` (or `Alt` + arrows) walk the AST parent/child/siblings; the cursor
  remembers the selected node so repeated moves walk the tree without re-selecting the leaf.
- `d`/`c`/`y` accept Tree-sitter text objects: `af`/`if` (function body), `ac`/`ic` (type/class),
  and delimiter pairs for `( )`, `[ ]`, `{ }`, double/single quotes and backticks (`a(`, `i(`,
  `a{`, `i{`, `a"`, `i"`, …).
  Visual mode accepts the same `a…`/`i…` sequences to select the span.
- `z a` toggles the fold at the cursor (`z o`/`z c` open/close, `z R`/`z M` open/close all).
  Collapsed folds hide their interior lines in the viewport; vertical motions skip over closed
  folds, and fold starts show `▾`/`…` markers at the end of the line. Editing clears stale fold
  state until the next sync.
- `:ast` prints the loaded grammar and indexed function/type/fold/parse counters in the message
  line. Without a grammar (or for unsupported extensions) navigation, folding and Markdown syntax
  highlighting fall back gracefully to the existing lexer.

### Terminal overlay

Press `~` (or backtick) in any panel or editor Normal/Visual mode to open a centered terminal
window over the editor. In editor Insert/Command mode `~` remains text input. A persistent shell
session is kept alive per app run: hiding the window keeps the process running, and `~` reopens it
with the current screen intact.

- Emulation: `pkg/vt` VT500/xterm emulator (colors, 256/RGB, wide chars, cursor, alt screen,
  scrollback, resize reflow).
- I/O: `pkg/pty` pseudo-terminal; input keys are encoded with the child's active legacy/Kitty
  modes, bracketed paste is forwarded, and the PTY is resized with the overlay.
- Event loop: custom poll over TUI input, PTY fd, wake channel and resize signals — no per-frame
  polling and no I/O in `draw`.
- Keys while terminal is open go to the shell (including `Ctrl-C`), while `Ctrl-Q` still exits
  `bed`; `Esc` collapses the overlay without killing the shell, and `~` restores the same session.
  When the shell exits, `Esc` or `~` hides the exited overlay.
- Rendering uses the Helix palette for default terminal foreground/background and cell colors.

#### SSH profiles

If `$XDG_CONFIG_HOME/bed/ssh_profiles.json` (or `~/.config/bed/ssh_profiles.json`) contains
profiles, the terminal overlay shows a persistent **Profiles** sidebar on the right with the local
shell (`1`) and every SSH profile (`2`, `3`, …):

```json
{
  "profiles": [
    { "name": "prod", "host": "10.0.0.1", "user": "deploy", "port": 22 },
    { "name": "staging", "host": "10.0.0.2", "user": "deploy" },
    { "name": "dev", "host": "10.0.0.3", "user": "dev", "port": 2222, "identity": "~/.ssh/id_ed25519",
      "options": ["-o", "ServerAliveInterval=30"] }
  ]
}
```

Press `Alt+1`/`Alt+2`/`Alt+3`/… to switch directly to that sidebar entry. Every entry (the local
shell and each SSH profile) keeps its own persistent PTY, emulator screen and input state:
switching never closes the previous process, background sessions keep running and their output is
drained into their own scrollback, and switching back restores the screen as you left it.
Selecting an already-active live session keeps it alive; selecting an exited session reconnects
it. All sessions are closed only when the application exits. The active row is highlighted and
the header shows `Terminal · <profile>` or `Terminal · local`; `Esc` hides the overlay without
killing any session. The sidebar shrinks the PTY grid to the remaining width and stays visible
while the management picker is open.

`Ctrl-P` opens the session picker for management/navigation even when no profiles exist yet (only
`local shell` is listed), so the first profile can be created from the UI. In the picker
`j`/`k` (or arrows) select, `Enter` connects, `r` re-checks reachability, and `Esc`/`~` returns to
the session. Press `a` to add a new profile: an inline form asks for **Name**, **Host**, **User**,
**Port** (default `22`) and **Identity**; `Tab`/`Shift-Tab` or `↑`/`↓` move between fields,
`Ctrl-U` clears a field, `Enter` validates and saves the profile to `ssh_profiles.json`, and `Esc`
cancels back to the picker. The new row is selected after saving. Press `e` on a selected SSH row
to edit it: the same form opens prefilled, saving replaces the entry (preserving its `options`),
and duplicate names are rejected. A ready-made sample config lives at
`examples/ssh_profiles.example.json` (`mkdir -p ~/.config/bed && cp
examples/ssh_profiles.example.json ~/.config/bed/ssh_profiles.json`).

Each profile row has a status dot: green `●` when a TCP connect to the SSH port succeeds, red `○`
when unreachable, and `…` while checking. Probing runs on a background worker thread, never on the
UI thread: it resolves hosts and opens non-blocking TCP connects concurrently under a shared
timeout, then closes every socket without sending SSH data or triggering authentication/2FA.
Statuses are cached after the first check; they are re-probed after adding/editing a profile or on
demand with `r`. Selecting a profile starts the system `ssh` binary in the PTY
(`[ssh] [-p port] [-i identity] [options...] [user@]host`); passwords are never stored, and
keys/ssh-agent/`~/.ssh/config` work as usual. `identity` expands a leading `~` and `options` are
passed to `ssh` verbatim, so aliases from `~/.ssh/config` can also be used as `host`.

### Unified picker: content search and files

Press `Alt+F` (anywhere outside editor Insert/Command input) to open the centered unified picker in
its default **Content** mode — a project-wide literal search with smart-case matching. Results are
produced by a background worker, show `path:line` with highlighted matches, and the right-hand
preview pane displays the previous/current/next lines with the match highlighted. `↑`/`↓` (or
`Ctrl-P`/`Ctrl-N`) move, `PageUp`/`PageDown` or `Ctrl-D` page, `Enter` opens the hit at the exact
line/column, `Ctrl-U` clears the query, and `Esc` closes the picker. Press `Tab` to switch to
**Files** mode (and back); each mode keeps its own query and results while the picker is open.
Both modes share the picker shell, tab switcher and preview-split geometry (`ui/picker.blood`).

In Files mode the picker is a centered Helix/Telescope-style file finder over the cached project
tree (no filesystem walk while typing). It uses the pure-Blood `pkg/fuzzy` Smith-Waterman matcher
with smart case, ranked top results (up to 200), matched-character highlighting, and `fzf`-style
multi-term/extended queries (`src main`, `'exact`, `^prefix`, `suffix$`, `!negate`). Searches run
on a background worker thread with a warm matcher; stale results are discarded by query serial and
highlighting reuses one matcher per frame, so typing stays responsive on large trees.

- Type to filter; `Backspace` edits, `Ctrl-U` clears the query.
- `↑`/`↓` or `Ctrl-P`/`Ctrl-N` move the selection; `PageUp`/`PageDown` or `Ctrl-D` page.
- `Enter` opens the selected file in the editor and focuses it (modified buffers are saved first).
- `Tab` switches Files / Content; `Esc` closes the picker.

### File preview while browsing

Moving the Explorer selection over files (`j/k`, `gg/G`, arrows, fold moves) immediately shows the
file in the Editor pane as **Preview · path** while focus stays in Explorer. Press `/` while
Explorer is focused to filter all project files by filename only
(case-insensitive, whitespace-separated terms); `↑`/`↓` move matches, `Enter` opens the selected
file, and `Esc` restores the tree. Selecting a directory
keeps the last preview. `Enter` on the previewed file pins it as the active editable buffer and
moves focus to Editor. A modified buffer is flushed before switching preview; if saving fails the
preview does not change and the error is shown.

Press `Shift-Enter` on a file in Explorer (including a file search result) or on a changed file in
Git **Changes** to open it for editing in a centered modal editor over the whole UI. The modal uses the full Vim key set and editor
features (Insert/Visual/Command modes, `/`-less editor motions, operators, `:w`, autosave, LSP,
Tree-sitter, folds and diagnostics) in a 4/5-screen window. In Normal mode `Esc` or `q` closes the
modal (saving pending changes first) and restores the previously active editor and focus;
`Insert` `Esc` returns to Normal first.

### Editor (Vim modal)

Open a file from Explorer (`Enter` on a file, or from its preview). `Tab` switches focus between
panels; `Esc` in Normal mode cancels pending input and motions.

| Keys | Action |
|---|---|
| `i a I A o O` | Enter Insert mode (before/after/line start/end/new line) |
| `K` | LSP hover popup (`j`/`k` scroll, `Esc` closes) |
| `g d`, `g r` | LSP go to definition / list references |
| `Space r` | Start `:rename ` prompt for the symbol under the cursor |
| `Ctrl-Space` (Insert) | Request LSP completion (also auto-triggered by server trigger chars) |
| `Esc` | Insert/Visual/Command → Normal; Normal cancels pending input |
| `h j k l`, `w b e`, `0 ^ $`, `g g` / `G` | Motions; counts work (`3j`, `2w`, …) |
| `d c y` + motion | Delete / change / yank (`d w`, `c $`, `y j`, …) |
| `d d`, `c c`, `y y` | Linewise delete / change / yank (counts work) |
| `x`, `X`, `D`, `C`, `s`, `S` | Character/line shortcuts |
| `p`, `P` | Paste after / before (charwise or linewise) |
| `v` / `V` | Visual / Visual-line selection (`d`, `c`, `y`, `o`) |
| `u`, `Ctrl-r` | Undo / redo |
| `.` | Repeat the last change (insert sessions, operators, `x`, `dd`, `dw`, pastes, text objects, …; count works) |
| `/`, `?` | In-buffer literal search forward / backward (smart-case; prompt input is plain text) |
| `n`, `N` | Jump to next / previous search match with wrap-around |
| `*` | Search for the whole word under the cursor and jump to its next occurrence |
| `m s <char>`, `m d <char>`, `m r <old> <new>` | Surround add/delete/replace around the current word, enclosing pair, or Visual selection (`() [] {} <> "" '' \`\``) |
| `] m`, `[ m` | Jump to next / previous merge-conflict marker |
| `] c`, `[ c` | Jump to next / previous Git diff hunk |
| `] d`, `[ d` | Jump to next / previous LSP diagnostic |
| `] f`, `[ f` | Jump to next / previous function or method (Tree-sitter) |
| `] t`, `[ t` | Jump to next / previous type/class/trait/impl (Tree-sitter) |
| `g p`, `g c`, `g s`, `g S` | Jump to AST parent / first child / next sibling / previous sibling |
| `g b` | Open commit-details overlay for the commit blamed on the current line (inline blame) |
| `Alt-↑`, `Alt-↓`, `Alt-←`, `Alt-→` | Same AST parent / child / previous sibling / next sibling moves |
| `d/c/y` + `a f`/`i f` | Around/inner function or method (Tree-sitter text object) |
| `d/c/y` + `a c`/`i c` (`a t`/`i t`) | Around/inner type, class, struct, impl, … |
| `d/c/y` + `a(`/`i(`, `a[`/`i[`, `a{`/`i{` or quote/backtick pairs | Around/inner delimiter or quote pair |
| `v` + `a`/`i` + text object | Select the AST text object in Visual mode |
| `z a`, `z o`, `z c` | Toggle / open / close AST fold at cursor |
| `z R`, `z M` | Open all folds / close all folds |
| `:` | Command line: `:12` (go to line), `:diagnostics` / `:diag`, `:conflicts`, `:help`, `:ast`, `:blame`, `:blame-commit`, `:rename name`, `:hover`, `:definition` / `:def`, `:references` / `:refs`, `:w`, `:q`, `:q!`, `:wq`, `:x`, `:qa[!]`, `:e path` |
| `?` | In-buffer backward search in Normal/Visual mode; in Insert mode types `?` (`:help` opens help) |

Syntax highlighting uses Tree-sitter when a matching grammar is installed (cached per-line spans
from the incremental parse tree) and falls back to `pkg/syntax` with per-line incremental
lexer-state caching when no grammar loads, with Helix default theme tones; the editor draws only
visible lines with line numbers, leading-whitespace indent guides (`│` every 4 columns),
cursorline, cursor cell, AST fold markers (`▾` open, `…` collapsed) and visual selection. Insert
`Enter`, Normal `o` and `O` auto-indent new lines from Tree-sitter structure (falling back to
`{`/`(`/`[` heuristics). Long lines word-wrap at whitespace by default (oversized words
hard-wrap at character boundaries), and the viewport scrolls by wrapped segment. The Explorer
panel title is the root directory name. The Git panel title shows the project's newest Git tag in place of `Git` (`vX.Y.Z · <branch>`, falling back to `Git · <branch>` when the repository has no tags); the editor version remains in the bottom-left status bar.

### Inline blame

On the active editor line, `bed` shows a dim, italic GitLens-style inline blame annotation at the
end of the line (when it fits): `Author, 3 days ago • commit summary`, without the commit hash;
commits authored by the configured Git user show `You` instead of the author name. Lines with
uncommitted edits show `You, just now • Uncommitted changes` immediately without running history
work. Committed lines are resolved lazily after a 150ms cursor debounce, cached per `HEAD` line,
and bounded by file/byte/commit limits; blame walks parent commits and skips blobs whose OID did
not change. `g b` opens the commit-details overlay for the blamed commit under the cursor (or
`:blame-commit`); `:blame` toggles inline blame on or off.

### Autosave and modified files

- Normal/Visual edits are autosaved as soon as the command settles; an Insert session is saved
  when `Esc` returns to Normal (regular editors' save-on-edit-completion behavior).
- Leaving the editor, `Ctrl-C` or `Ctrl-Q` also flushes modified buffers; write failures stay
  visible in the message line and keep the buffer marked modified.
- While a buffer is modified, the editor title shows `[+]`, and the edited file is highlighted
  in the Explorer tree with Helix `lightning` color and a `●` marker.
- Manual `:w` still works and reports `written`.

## Layout

```text
bed/
├── package.blood
├── Makefile
├── PLAN.md
├── README.md
├── blood-lint.json
└── src/
    ├── main.blood              # composition root, terminal host, tui.run loop
    ├── app/
    │   ├── state.blood         # State, State.open/refresh, navigation operations
    │   ├── keymap.blood        # mode/key translation (on_event/on_msg)
    │   └── keymap_tests.blood
    ├── editor/
    │   ├── buffer.blood        # lines, cursor, edits, registers, undo/redo, open/save
    │   ├── buffer_tests.blood
    │   ├── editor.blood        # EditorState, Vim modes, viewport/highlight cache
    │   ├── search.blood        # in-buffer smart-case search and match navigation
    │   ├── surround.blood      # add/delete/replace delimiter pairs
    │   ├── conflicts.blood     # merge-conflict scanning, resolution and jumps
    │   ├── vim.blood           # Vim commands: motions, operators, insert, visual, :cmd
    │   ├── vim_tests.blood
    │   ├── git_diff.blood      # HEAD blob lookup + diff gutter marks/hunks (pkg/git, pkg/diff)
    │   ├── diff_tests.blood
    │   ├── highlight.blood     # incremental pkg/syntax cache + Helix tone palette
    │   ├── highlight_tests.blood
    │   ├── markdown.blood      # line-oriented Markdown lexer with fenced code blocks
    │   ├── markdown_tests.blood
    │   ├── wrap.blood          # word-wrap segmentation and visual rows
    │   └── wrap_tests.blood
    ├── project/
    │   ├── tree.blood          # cached project tree via pkg/walk
    │   └── tree_tests.blood
    ├── git/
    │   ├── status.blood        # read-only Git status snapshot via pkg/git
    │   ├── history.blood       # cached HEAD commit history via git.rev walk
    │   ├── commit_content.blood # on-demand changed files + unified diff for commit view
    │   ├── history_tests.blood
    │   └── watch.blood         # cheap HEAD/ref/index fingerprint for event-loop polling
    ├── lsp/
    │   ├── config.blood        # auto-discovery defaults + ~/.config/bed/lsp.json overrides
    │   ├── protocol.blood      # Content-Length framing, JSON-RPC bodies, UTF-16 ranges, parsers
    │   ├── state.blood         # pure LSP lifecycle/document sync/diagnostics model
    │   ├── features.blood      # hover/definition/references/rename/completion state + edits
    │   ├── host.blood          # process spawn + non-blocking stdio multiplexing
    │   ├── lsp_tests.blood     # protocol/config/state/feature tests
    │   └── host_tests.blood    # mock language-server integration tests
    ├── tree_sitter/
    │   ├── ffi.blood           # C runtime extern service + TSNode/TSPoint/TSInputEdit bindings
    │   ├── grammar.blood       # extension -> grammar library/symbol mapping + loader
    │   ├── ast.blood           # parse cache, incremental edits, AST index, folds, highlights, nav
    │   ├── ast_tests.blood
    │   └── ffi_tests.blood
    ├── terminal/
    │   ├── pane.blood          # TerminalPane: vt emulator, key/paste encoding, outbound buffer
    │   ├── pane_tests.blood
    │   ├── host.blood          # custom event loop: PTY + TUI poll integration, resize
    │   ├── view.blood          # centered overlay renderer (pkg/vt -> pkg/tui spans)
    │   └── view_tests.blood
    └── ui/
        ├── theme.blood         # Helix default purple palette -> tui.Theme
        ├── theme_tests.blood
        ├── render.blood        # panes, statusline, hints, overlay (pkg/tui)
        ├── picker.blood        # shared picker sizing and preview split geometry
        ├── grep.blood          # global content grep picker + preview
        ├── conflict_view.blood # centered merge-conflict resolver overlay
        ├── commit_view.blood   # centered commit-details overlay with scrolling
        ├── history_view.blood  # centered commit-history overlay
        ├── diag_view.blood     # LSP diagnostics overlay list
        ├── file_modal.blood    # centered editable modal editor overlay
        ├── lsp_view.blood      # hover, locations and completion overlays
        ├── render_tests.blood
        ├── editor_view.blood   # line numbers, cursorline, cursor, selection, code spans
        └── editor_view_tests.blood
```

- **Architecture:** layered and one-directional — `project`/`git` are data snapshots, `app`
  owns state and transitions, `ui` only reads state and renders, `main` wires capabilities and
  the runtime. No I/O in `render`.
- **Syntax highlighting:** Tree-sitter when a grammar `.so` is available (incremental parse tree
  with cached line spans), falling back to `pkg/syntax` for code languages, plus a built-in line-oriented
  Markdown lexer (`editor/markdown.blood`): headings, emphasis, inline code, links, lists/tasks,
  quotes, rules, YAML frontmatter and fenced code blocks highlighted with `pkg/syntax` for the
  fence language.
- **Theme:** colors are borrowed from Helix's built-in default (purple) theme: midnight/revolver
  surfaces, lilac/lavender text, delta focus borders, Helix selection and help colors,
  mint/lightning/apricot semantic accents; syntax tones follow Helix's default mapping. RGB values
  are quantized by `pkg/terminal` for 256/16-color terminals.
- **Capabilities:** manifest requests `.Env`, `.Fs`, `.Net`, `.Scheduler` and `.Process` (LSP
  child processes); tests use the same `test_caps`.
- **Naming:** `blood-lint.json` enables the `lexicon` lint rules.

## Stage 1 guarantees

- No filesystem or Git I/O while drawing; a frame renders only cached model data, and only the
  visible list rows are emitted (cost depends on terminal height, not project size).
- Explorer shows all project files (hidden and `.gitignore`-ignored paths included) and starts
  with every folder folded; `l`/`Enter` expands a folder and `z` toggles all folds. It skips `.git`,
  sorts folders first with case-insensitive natural names, and bounds cached entries at `MAX_NODES`.
- Git status works without shelling out; outside a repository the panel degrades gracefully.
- Headless tests cover folding, scrolling, navigation, panel focus switching, help state and rendering.
- Roadmap and performance gates: [`PLAN.md`](PLAN.md).

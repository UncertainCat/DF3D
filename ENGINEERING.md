# DF3D engineering reference

Build, run, verification and release guidance, the native bug register, and the per-subsystem
facts a maintainer needs that the code does not record. Project rules and the architecture
contract are in [AGENT_INSTRUCTIONS.md](AGENT_INSTRUCTIONS.md); supported versions are in
[PINS.md](PINS.md). This file describes current behavior. History is in Git.

## Project overview and current scope

DF3D is an experimental 3D frontend for Dwarf Fortress. Dwarf Fortress runs the simulation; the
fortress is explored in Godot; DFHack connects the two.

DF3D has three pieces: the **bridge** (`bridge/plugin`, a DFHack plugin running inside Dwarf
Fortress that publishes game state and executes semantic commands), the **core** (`schema/` and
`worldmodel/`, engine-independent C++), and the **viewer** (`presentations/godot`, a Godot project
plus a native GDExtension).

**Status.** The current management preview is 0.3.0-rc.2. A product launch owns a native DF child
session and renders its terrain, creatures, items and animations. The HUD provides Play and Pause.
Settings provides Save game and Exit game. Public entry points are defined in
`presentations/godot/project/scripts/ui_availability.gd`: the designation and inspection tools
(Dig, Chop trees, Gather plants, Smooth, Remove, Inspect, Inspect buildings), world hover, Reports
and alerts, Build/construction, Stockpiles, Zones and Locations, Work orders, Residents (Citizens),
the Labor workflow (Work Details, Standing orders, Kitchen and Stone use), Stocks, Tasks, Places,
Nobles and administrators, Objects and Justice. The combined "Stockpiles / zones" launcher is
hidden; Stockpiles and Zones are reached through their own routes. Public exposure does not
establish every action, rendering variant or lifecycle case; the owning sections distinguish
accepted workflows from remaining evidence gaps. Windows x64 packages bundle the viewer and a setup
launcher; source builds are also supported. Both require the pinned Steam release of Dwarf
Fortress listed in [PINS.md](PINS.md).

## Viewer preferences

The upper-right gear opens DF3D Settings. Escape opens the menu from normal play and closes it
again; active panels, designation tools and captured Walk input handle Escape first, and holding
Escape does not repeatedly toggle the menu. F10 is the interface recovery shortcut.

In a loaded fortress, **Settings → Save game → Save checkpoint** writes a new manual checkpoint
through DF. Use a new name. Duplicate names are refused. The viewer stays in the fortress and
blocks duplicate submissions and exit confirmation while the save is pending. Exit never saves.

Display offers Windowed or Borderless fullscreen; Apply previews, **Keep changes** persists, and
**Revert**, closing Settings or a 15-second timeout restores the previous window. Interface scale
is automatic by default (the native 190x64 target grid, independent of world zoom; captured in
`fixtures/hud/automatic_scale.json`) or manual 75-400%. Settings is a viewer-owned exception to
native UI parity and exposes no unfinished native Options routes. The main HUD keeps every native
slot at native size even when its route is unfinished (unfinished routes are inert); DFHack logo
and Sitemap adornments are omitted at the maintainer's request. No extracted artwork is packaged.

## Windows package

Run `DF3D-<version>-windows-x64.exe`, choose the installed Dwarf Fortress, acknowledge the
notice and DF3D starts. The launcher discovers Steam libraries and also accepts `DF3D_DF_PATH`
or a folder chosen with **Browse…**. Godot and the required runtimes are included.

Nothing is installed into the game folder. The package carries the DF3D runtime (see
[DF3D runtime](#df3d-runtime)) under `%LOCALAPPDATA%\DF3D\versions`, and a session points the game
at it. For the length of a session the launcher replaces `dfhooks.dll` in the game folder with
the runtime's build and puts the previous file back on exit; the kept copy is under
`%LOCALAPPDATA%\DF3D\shim`. A DFHack the player already has there is not loaded, configured or
changed. Logs, the session's DFHack configuration and startup diagnostics are also under
`%LOCALAPPDATA%\DF3D`.

Versions before this installed their DFHack into the game folder. Such an installation is inert
now. **Restore bridge files** removes it from its recorded backup and refuses to overwrite files
changed since.

The release launcher starts DF and the viewer inside one Windows kill-on-close job and refuses to
attach to an existing DF instance. Either child exiting ends the owned session; launcher failure
and partial-startup errors also clean it up. **Exit game** in Settings and the window close button
show the native quit-without-saving confirmation; unsaved progress is discarded only after explicit
confirmation, and known pending saves or operations disable confirmation until they settle. Exit
never initiates a save. The native DF window remains available during play.

Packaging and checks:

- `python tools/release/build_payload.py [--version V] [--output DIR]` builds the payload and
  launcher; `python tools/release/audit_payload.py DIR` audits it.
- `tools/release/smoke_package.ps1 -Artifact <exe> [-DfPath ...] [-SourceSave ...]` runs the
  exact-package smoke (relocated extraction, the package's own runtime, system-only PATH,
  isolated profile, fortress GPU frame, source-save preservation, a game folder left without
  DFHack files). It permits exactly one change to the copied
  `events-dfhack.log`: the `SC_WORLD_LOADED` line upstream DFHack appends when the copy lives
  under the game's save root.
- `python tools/release/test_lifecycle.py` (gate check `release_lifecycle_test`) tests launcher
  process ownership with stand-ins (cleanup, failed startup, owner crash, duplicate cleanup and
  unrelated-process preservation) and the session's `dfhooks.dll` staging: added, replaced,
  recovered after a session without cleanup, and left alone when something else replaced it. `release_close_test` covers exit confirmation. Neither
  exercises a real save or certifies a package.

## Build from source

What you need:

- Git, and CMake 3.20 or later.
- MSYS2 with `mingw-w64-x86_64-gcc` and `mingw-w64-x86_64-make` (core and Godot extension).
- Visual Studio 2022 C++ build tools with the Windows SDK (the DFHack fork; MSVC is required for
  ABI compatibility with the game, and only the Release configuration is ABI-compatible).
- Strawberry Perl with `XML::LibXML` (df-structures code generation; `tools/build_bridge.ps1` adds
  `C:\Strawberry\perl\bin` to PATH if the perl on PATH lacks the module).
- Python 3.12 for the test suite; `pip install -r requirements-dev.txt` adds `lupa` for the Lua
  adapter checks.
- Dwarf Fortress 53.16 from Steam and Godot 4.7.2 (Steam or official Windows editor).
- PowerShell 7 (`pwsh`) or Windows PowerShell 5.1.

Exact builds are in [PINS.md](PINS.md). DFHack and godot-cpp are pinned Git submodules; a source
ZIP does not include them.

Run everything in one PowerShell session from the repository directory. Edit the paths if your
installs differ:

```powershell
git clone --recurse-submodules https://github.com/UncertainCat/DF3D.git
cd DF3D
$mingwBin = 'C:\msys64\mingw64\bin'
$godotExe = 'C:\Program Files (x86)\Steam\steamapps\common\Godot Engine\godot.windows.opt.tools.64.exe'
$dfPath = 'C:\Program Files (x86)\Steam\steamapps\common\Dwarf Fortress'
$env:Path = "$mingwBin;$env:Path"
```

Prepending MSYS2 matters: a `g++` from Strawberry Perl can otherwise shadow it, and Strawberry's
runtime DLLs can make MSYS2's `g++` crash on launch.

Environment variables can replace the path assignments. `DF3D_DF_PATH` and `DF3D_GODOT` are read
by `Play.cmd`, the QA gate, the smoke scripts and the release builder; `DF3D_MINGW_BIN` is read by
the QA gate, the release builder and some smoke scripts; `DF3D_STEAM_ROOT` selects the Steam root
whose `steamapps/libraryfolders.vdf` lists your libraries. Explicit command-line paths take
priority over environment variables, then Steam discovery (`tools/SteamPaths.psm1`). An invalid
override fails rather than silently selecting another installation.

Build the core and viewer (the core needs only Git, CMake, MSYS2 and the submodules):

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j
ctest --test-dir build --output-on-failure

cmake -S presentations/godot/extension -B build/godot-ext -G "MinGW Makefiles" `
    -DCMAKE_BUILD_TYPE=RelWithDebInfo `
    "-DCMAKE_CXX_COMPILER=$mingwBin/g++.exe" `
    "-DCMAKE_MAKE_PROGRAM=$mingwBin/mingw32-make.exe"
cmake --build build/godot-ext -j
& $godotExe --headless --editor --path presentations/godot/project --import --quit
```

The extension builds `presentations/godot/project/bin/df3d_godot.dll` and refuses a Debug build.
The import step registers its native classes; run it after every extension build, with Godot
closed.

Build the bridge and stage the runtime. Register DF3D as a DFHack external plugin once (the file
is ignored by DFHack's Git), then build the DFHack fork and plugin:

```powershell
New-Item -ItemType Directory -Force external/dfhack/plugins/external | Out-Null
'add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../../../bridge/plugin" df3d-plugin)' |
    Set-Content -Encoding ascii external/dfhack/plugins/external/CMakeLists.txt
./tools/build_bridge.ps1
```

The script installs nothing into Dwarf Fortress. It stages the runtime under `build\df3d-runtime`
and refuses to replace it while DF is running. Rebuild the bridge, core and extension together
whenever a management, session or snapshot version changes; mismatched peers cannot connect.

### DF3D runtime

`tools/stage_runtime.ps1` is the one definition of what DF3D runs inside Dwarf Fortress: DFHack's
core and Lua library, the `df3d` plugin, the `lua` command, and DF3D's own default init files.
It has no other plugins, no other scripts and none of DFHack's tools; the default init starts
nothing, and world load keeps DFHack's `quickfix` library call. `Play.cmd`, every lane and the
Windows package start from this same layout, and a lane adds to it only by asking (below), so a
bridge helper cannot pass in development by leaning on something a full DFHack happens to load.

A session, in development and in the package alike:

- sets `DFHOOKS_LIBRARY` to the runtime's `hack\dfhooks_dfhack.dll`. The `dfhooks.dll` shim then
  loads only that library and ignores the `dfhooks_*` files in the game folder (fork change in
  `depends/dfhooks`). Without the variable the shim behaves like the stock one.
- sets `DFHACK_CONFIG_PATH` to a session-owned folder. DFHack's core keeps its configuration,
  init scripts and `remote-server.json` there, not in the game's `dfhack-config`, and does not
  run the init scripts in the game's root folder or in a save's `init` folder, which belong to
  the player's own DFHack setup (fork changes in `library/include/Core.h`, `library/Core.cpp`
  and `library/RemoteServer.cpp`).
- replaces `dfhooks.dll` in the game folder with the runtime's build and restores the previous
  file afterwards, or at the next session if this one ended without cleanup. A file something
  else replaced meanwhile is left as it is, and the kept copy is then set aside, not deleted.
  The kept copy is removed only once the original is verifiably back. The launcher keeps it
  under `%LOCALAPPDATA%\DF3D\shim`, restores every installation it has a record for when it
  starts, and will not stage over a lane's unfinished staging; a lane keeps it beside the file.

The scripts are left out for a reason beyond size. DFHack's core loads every script at startup,
and several rewrite files under a hardcoded `dfhack-config/` path in the game folder, which the
configuration override cannot redirect.

A lane that needs a DFHack piece the product does not ship asks for it explicitly:
`Enter-Df3dLane -RuntimeExtras art`, `scripts` or `plugin:<name>` runs that lane on a private
copy of the staged runtime (`build\df3d-lane-runtime`) with only those added, and
`Add-DfLaneScript` puts single scripts in the lane's configuration folder. The lanes driven by
`df3d-smoke.lua` and the stockpile oracles use DFHack's UI scripting (`art`), work-orders
acceptance uses the `eventful` plugin, and the arena lane uses DFHack tools (`scripts`). A
lane with `scripts` no longer runs what the product ships; `management_read_live` runs with no
extras for that reason.

## Play

With Dwarf Fortress closed, start the viewer and choose a fortress in the selector; it opens
paused:

```powershell
./Play.cmd -DfPath $dfPath -GodotExe $godotExe
```

For Steam installations `./Play.cmd` alone discovers both paths. `./Play.cmd -CheckInstall` prints
the resolved paths and checks that the executables, extension and staged runtime exist, without
starting the game or changing preferences. It checks file presence only; version compatibility
and runtime loading are checked by the `install_connection_smoke` live lane. `-Profile basic` or
`-Profile deep` enables diagnostic profiling (output under `build/profiles/`).

`Play.cmd` starts a temporary game session on a hidden desktop. **Closing the viewer or launcher
ends that session without saving**, so use Save game in Settings first. Sessions also end after
120 minutes by default; `-MaxMinutes` changes that.

Recovering by hand: a session rewrites `prefs/init.txt` in the Dwarf Fortress folder (backup:
`prefs/init.txt.df3d-backup`) and replaces `dfhooks.dll` there (backup: `dfhooks.dll.df3d-backup`
when there was a file, with `dfhooks.dll.df3d-staged` recording what was put in its place), reverting both on exit. Its DFHack
configuration, including the init file that enables the bridge, is in `build\df3d-lane-config`,
not in the game folder. After an interrupted session the next launch restores both backups; if
`prefs/init.txt` was edited since, it keeps the current file and moves the old backup aside, and
a `dfhooks.dll` that is no longer the runtime's is left alone. To recover by hand with the game
closed, copy each backup over its file, or delete `dfhooks.dll` if it has no backup, and delete the
backup and the `.df3d-staged` record.

Attach to a running game that was started on the DF3D runtime with its bridge enabled:

```powershell
./Play.cmd -Attach -DfPath $dfPath -GodotExe $godotExe
```

Attach requires exactly one running Dwarf Fortress process whose executable matches `-DfPath` and
whose bridge reports mirroring enabled (DFHack port 5010 unless `-Port` is given). It preserves the
game's pause state, does not write the game's preferences or stage anything in its folder, and
leaves the game running when the viewer closes.

## Tests and known problems

There is no CI. All checks run locally and most need the supported game installed. The core C++
tests run with `ctest`; the broader suite is the QA gate:

```powershell
python -m pip install -r requirements-dev.txt
python -m unittest discover -s tools/qa -p "test_*.py"
python tools/qa/verify.py
```

### Fixtures

Recorded mirror fixtures are deterministic `.df3dfix.gz` archives with sibling
`<name>.manifest.json` files under `fixtures/recorded`. The QA gate verifies their hashes, expands
them and checks every snapshot's schema before scheduling dependent tests. Run
`python tools/qa/expand_fixtures.py` before running a fixture-driven Godot test outside the gate.
Consumer validation remains authoritative; the gate's header check only detects missing or
incompatible recordings early.

After a breaking snapshot change, capture fresh semantic data through a protected lane and update
the archive hashes, schema, camera/clock metadata and provenance together. Old recordings are
recaptured, never relabeled or migrated with invented facts. Scene tests and smoke tools read the
manifest view instead of hardcoding coordinates from an older fortress. The paused fixture
establishes replay behavior, not running simulation, deep-pit visibility or native UI acceptance.

### QA gate

`python tools/qa/verify.py` builds and runs the offline gate (lanes `core` and `assets`). Lanes
are registered in `tools/qa/checks.json`:

- `core`: asset-free C++ behavior, transport and headless Godot management contracts.
- `assets`: headless Godot UI and adapter checks that need the installed game assets.
- `gpu`: real renderer storage and upload behavior (runs Godot capped at 30 FPS).
- `bridge`: the pinned MSVC/DFHack build and runtime staging under `build`. No game is started.
- `live`: protected DF processes with authoritative readback (`reload_lane_test`,
  `recorded_session_live`, `install_connection_smoke`, `management_read_live`,
  `audio_takeover_test`). `recorded_session_live` reads a fresh destination catalog, selects a
  new folder on the current timeline, reloads the resulting save and exercises the Settings
  checkpoint control under a unique test name. It also checks that dig command IDs keep
  increasing across a reload. The bridge can still be repeating earlier receipts when
  it creates a new shared memory region, so reusing IDs would invalidate a snapshot.
  `management_read_live` loads a disposable fortress copy and sends the first read of
  each management domain through the viewer's action service, failing on a
  refusal, an unanswered read or a Lua error in DF's log.

Options: `--lane offline|core|assets|gpu|bridge|live`; `--check ID` (repeatable) runs named
checks plus their prerequisites; `--allow-live` authorizes protected live checks (never selected
by default); `--reuse-build` accepts only an exact matching prior build stamp; `--check-timeout S`
overrides check timeouts; `--output DIR` must be empty (default: a timestamped directory under
`build/qa`, of which the newest ten are kept); `--godot` and `--df-path` default to `DF3D_GODOT`
and `DF3D_DF_PATH`. Live checks also require `bridge_attested`: the plugin built by the `bridge`
lane for the current source must be byte-identical to the one in the staged runtime
(`build/df3d-runtime/hack/plugins/df3d.plug.dll`). The gate strips other `DF3D_*` variables from checks, writes
`summary.json`, and exits 0 for `passed` or `passed_with_known_issues`, 1 for `failed` and 2 for
`incomplete` (missing prerequisites or source changed during the run). Tests that need a protected
oracle are listed in the manifest's `exclusions` with the command that drives them.

GPU-lane checks and rendered runs in the smoke scripts pass `--max-fps 30` to limit GPU load.
The cap is not a thermal guarantee: prefer headless checks, keep visual captures brief and
serial, and watch GPU temperature during graphical work. An interrupted capture is incomplete
evidence.

### Diagnostics classification

Known Godot engine diagnostics make a check report `passed_with_known_issues` rather than
pass. The rules live in `tools/qa/diagnostics.py`. Each signature matches the pinned engine's
message together with its adjacent engine callsite. The same message at a different callsite
stays unclassified and fails. The signatures are recognized only for the Steam and official Godot
4.7.2 builds at the exact revision in PINS.md.

Known signatures:

- `godot-separate-thread-notice`: the experimental separate-rendering-thread startup warning
  (`at: setup2 (main/main.cpp:3518)`).
- `godot-device-finalize`: `finalize` called off the render thread at separate-renderer shutdown.
- `godot-shutdown-objects` (anchored to this section): at separate-renderer shutdown the engine
  can leak two plain Objects, logged as `WARNING: 2 ObjectDB instances were leaked at exit` at
  `cleanup (core/object/object.cpp:2536)`. An empty Godot project with no DF3D scripts and no
  GDExtension reproduced it on D3D12 and on Vulkan with the pinned engine. The classifier
  accepts exactly that pair, and only in a process that also shows the pinned D3D12 or Vulkan
  renderer banner, the startup notice and the known finalize callsite. Extra objects, other
  renderers, changed callsites and an isolated leak warning still fail. Raw traces are in
  `build/notes/pm/leak-isolation/` and `build/notes/vulkan-acceptance/empty-vulkan.log`.
  This is a known engine defect, not a clean pass.
- `godot-font-atlas` and `godot-font-atlas-update`: the empty-image texture upload signatures.
  `diagnostics.py` holds the full list.

### Live, capture and acceptance lanes

All live lanes import `tools/smoke/Df3dLane.psm1`, which provides the containment that protects
the player's game and saves:

- A named mutex (`Local\df3d_lane`) allows one DF3D session (Play.cmd or any lane) at a time.
- A lane refuses to start if any Dwarf Fortress is already running, except in attach mode; it never
  stops a DF it did not start, stops its own DF only by PID, and never mid-save.
- Launched processes start suspended, are assigned to a kill-on-close job object and then resumed,
  so DF never runs uncontained; they normally run on a hidden desktop.
- Preferences are staged silent and windowed and restored on exit (see Recovering by hand).
- DF runs the staged DF3D runtime with a lane-owned configuration folder that is recreated for
  each lane (see DF3D runtime). Init files and scripts a lane stages go there.

Write-capable or acceptance lanes use a new disposable copy of a save, never an existing save, and
hash it before and after. `tools/smoke/SaveIsolation.psm1` (`New-DfSaveBackup`,
`Assert-DfSaveBackupUnchanged`) backs up every save root, including DF's shared autosave slots,
before any lane that exercises a native save; a cloned fortress alone does not isolate those. The
acceptance drivers (`construction_acceptance.ps1`, `work_orders_acceptance.ps1`,
`areas_acceptance.ps1`, `designation_acceptance.ps1`, `work_details_acceptance.ps1`) take a
mandatory new `-SaveId` copy of the reference save, never save, and verify the source manifest.
`live_smoke.ps1` and `capture_fixture.ps1` boot DF on a hidden desktop, exercise or record the
bridge stream and stop DF without saving. Native oracle scripts run only inside these protected
lanes; never point a lane at a user's attached game.

`Restart-Df3dFortress` reloads the owned fortress inside a lane, keeping the mutex and staging.
`-Route restart` (default) stops and relaunches the owned process; `-Route inprocess` submits one
semantic quit-without-saving, requires the bridge to report Menu with epoch 0, then loads in the
same process and DLL and verifies the same PID, a new nonzero epoch, the exact save identity and
the paused state. A rejected, unknown or timed-out unload is never retried and never falls back to
a process restart. `tools/smoke/reload_lane_test.ps1 [-Route inprocess] [-OwnedSave DIR
-OwnedSaveManifest FILE]` can reuse an existing disposable owned save after validating its
per-file SHA256 manifest; without those arguments it clones and checks all roots. This shortcut is
only for no-save lanes.

Oracle instrumentation that injects native pointer events must inject and render synchronously;
yielding between them lets native polling clear the injected mouse state.

### Native oracle lanes

Native comparisons for the management screens run inside the protected lanes, on an owned,
paused, never-saved clone:

- `tools/smoke/areas_acceptance.ps1 -SaveId <new df3d-areas- name>` plus one scope switch runs
  the Zones, Stockpiles, Locations, farm and item workflows. Focused scopes cannot be combined
  with each other; the script rejects invalid combinations.
- `tools/smoke/stockpile_layout_native.ps1` and `tools/smoke/stockpile_search_native.ps1` capture
  the native stockpile settings layout and search references. Run them with Windows PowerShell 5.

The launcher and arguments for each manual live test are in the `reason` field of its entry in
`tools/qa/checks.json`. Mutation variants must run with other effect flags off.

The repository has no general native probe runner. A fixture whose `provenance_note` names the
removed probe lane cannot be recaptured with the current tree; recapturing it needs a new
protected lane.

`bridge/plugin/df3d.cpp` registers `df3d` console subcommands that give diagnostic access to the
owned native providers; `df3d` help lists most of them. The set is limited to the subcommands
that a smoke lane or the diagnostics below use, plus the location, paint and room diagnostics.
Run them only through the lane's `Invoke-Dfhack` helpers on a loaded, paused fortress with no
save in progress. Some (`room-create`, `location-staff-set`, `location-access-set`,
`farm-item-edit`, `farm-crop-set`, `farm-fertilize`) perform real game effects, so the lane must
close without saving. Revisions are passed as exact decimal strings taken from the matching
read; do not round them through JSON or Lua numbers. Inspect an Unknown outcome, never replay it.

#### Construction diagnostics (DFHack console)

The bridge registers read-only `df3d` console diagnostics for each native construction stage. They
use owned inputs, never read or drive the native build menu, and return `-1` for unknown (unsupported
build, fingerprint mismatch, invalid input). Use them in protected, paused, never-saved sessions:

- `df3d site-support-read <family> x y z [width height]`: narrow support predicates (Door, Well,
  Hatch/GrateFloor/BarsFloor, Surface, FloorTerrain, FarmPlot/RoadDirt/RoadPaved raw terrain,
  BridgePerimeter with width/height 1..31). `0` supported, positive values are native refusal codes
  (`8` Needs adjacent wall, `16`/`17` the opening refusals). `door-support-read x y z` is a Door alias.
- `df3d construction-terrain-read x y z subtype [x1 y1 width height]`: Construction subtype 0..37;
  the optional rectangle supplies selection bounds, because native checks the selection perimeter.
- `track-terrain-read` (runtime-equivalent Track terrain); `track-terrain-oracle-read` is reference
  capture only, needs a paused native Track selection, and must never serve runtime adapters.
- Per-family tile queries: `extent-tile-read family x y z`, `furniture-tile-read <family> x y z`,
  `ordinary-tile-read <key> x y z`, `opening-tile-read <family> x y z`,
  `special-tile-read <key> x y z <open_mode>`, `bridge-tile-read x y z <anchor>`,
  `pressure-trigger-read <flags>`, `area-connectivity-read`, and
  `farm-warning-read FarmPlot x y z width height mask` (mask is ASCII 0/1, x-major/y-minor).
- Materials: `material-recipe-read <type> <subtype> [custom-id] [plate-flags] [eligible-tiles]`,
  `material-candidates-read <type> <subtype> [custom-id]` and
  `material-candidates-cold-read <type> <subtype> [custom-id]` (forces a historical-figure material
  cache miss on a private copy and checks restoration). `plate-flags` (0..63) is accepted only for
  Pressure Plate; `eligible-tiles` (0..961) only for RoadPaved.

#### Construction profiling

Set `dfhack.df3d_construction_profile={}` before a material lookup in a protected development lane,
then read its scalar rows. Navigation and item-detail rows are nested intervals; do not add them to
elapsed or active time. Set the field to `nil` to disable. Unprofiled lookups run no timers.

The Track route callback test is outside the MinGW build. Build it with
`cmake --build external/dfhack/build/VC2022 --config Release --target df3d_track_callback_test`
and run `python tools/test_track_shape_callback.py <exe>`. It performs no game IO.

### Native capture pitfalls

- Physical Escape goes through native DF's outer dispatch and can close several layers and open
  Options. Injected `LEAVESCREEN` bypasses that dispatch and closes one layer, so injected-command
  checks are not physical Escape evidence (`fixtures/areas/native_escape_dispatch.json`).
- DFHack simulated viewscreen input bypasses native textbox editing and callbacks. To capture
  native text entry, send real character events to the owned game window after graphics frames
  have progressed.
- `gui.simulateInput` overwrites the enabler mouse fields. A held-button or scrollbar-drag probe
  must include the `_MOUSE_L_DOWN` pseudo key on every step.
- Window-message Shift does not set DF's cumulative modifier flag. Oracles that need Shift-click
  set and immediately restore the native modifier byte around the widget feed. This is
  oracle-only input.
- Oracle instrumentation that injects native pointer events must inject and render
  synchronously; yielding between them lets native polling clear the injected mouse state.
- After opening a native screen from an oracle script, yield to DF before reading it; immediate
  reads see unpopulated state.
- Native PNG capture handshakes drop hover overlays. Hover-help evidence comes from text cells,
  not native screenshots.
- The Justice lane must dismiss the first-use Justice help (Okay) on every reopen; it otherwise
  intercepts clicks.
- Assigning native `window_z` directly does not invalidate the native minimap cache; change
  elevation through `CURSOR_UP_Z`/`CURSOR_DOWN_Z` input when capturing minimap references.
- Native pointer pixels map to cells through the viewport inset (at 1200x800, pixel x 968 is
  native cell 120).
- Read fixture or oracle text with an explicit UTF-8 decode; the Windows default encoding
  corrupts accented glyphs. Compare raw native strings byte for byte.
- Capture runners that use System.Drawing must run under Windows PowerShell, not `pwsh`.
- The terrain hover lane (`tools/smoke/terrain_hover_acceptance.ps1`) needs a visible viewer
  window: on a hidden desktop Windows returns invalid cursor coordinates.

### Installation tests

- `tools/release/test_lifecycle.py` covers game validation beside another DFHack or an earlier
  DF3D installation, and staging and restoring `dfhooks.dll`, with isolated synthetic files.
- `tools/release/test_setup_session.ps1 -Payload <payload> -Game <copy>` checks the real scene
  handoff, unchanged process and window identity, startup failure, native DF death, app closure
  and forced termination. The copy is given a stand-in player's DFHack shim and init script;
  every case must leave the game folder as it was and must not run that script. `-Cases` selects
  a subset of `startup-failure`, `bridge-failure` (two minutes: DF starts but its command port
  is taken), `close`, `app-crash`, `df-crash` and `controller-crash`. The game copy must be under `build`. It runs inside the
  protected lane and never loads a save.
- `tools/release/test_setup_ui.ps1 -Payload <extracted-payload> -Game <build-game-copy>` checks
  real UI and backend targeting, acknowledgment and remembered reopen against a disposable copy
  under `build`. Its profile and caches are isolated
  and it does not start a fortress.
- The interactive setup mock runs with `tools/release/MockSetup.cmd` (or
  `powershell -NoProfile -ExecutionPolicy Bypass -File tools/release/mock_setup.ps1`). It uses
  sample installation and save paths and in-memory acceptance and install state. Browse only
  selects a path, Copy path writes the clipboard, and launch is simulated.
  The real installation is read only for UI artwork. Output stays under `build/setup-mock`. It
  never calls the release installer or starts DF. A scenario picker selects setup cases;
  `-Test` runs a self-test. The mock entry point is excluded from exports.
- Discovery and launcher regressions use disposable Steam layouts and stand-in executables:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/smoke/steam_paths_test.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File tools/smoke/menu_startup_test.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File tools/smoke/attach_lifecycle_test.ps1
```

- With DF closed and the runtime staged, this protected check discovers the real
  installation, starts DF at its title screen, verifies the bridge is enabled, and starts the
  headless viewer with a fresh asset cache and a system-only `PATH`. It records binary hashes and
  logs under `build/install-connection-*`, restores preferences, and never loads or saves a
  fortress:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/smoke/install_connection_smoke.ps1
```

  It is also registered as `install_connection_smoke` in the `live` lane, where selecting it
  needs `--allow-live` and an attested bridge. Run directly, it tests the runtime currently
  staged, which may be older than the current checkout.

### Known problems

- The pinned Godot leaks two ObjectDB instances at separate-renderer shutdown
  (`godot-shutdown-objects`, described under Diagnostics classification). It is classified, not
  fixed.
- Native adapter gates are per adapter, not uniform. Every adapter hashes routines it calls, but
  only the roots that carry the PE timestamp and image-size check (and the adapters chained
  from them) are tied to the executable's identity; the rest rely on routine hashes alone. Some
  called routines are not hashed on the path that calls them and sit only behind a PE check,
  where one exists on that path: the executable's operator new and sized delete (`0x1539690`,
  `0x1539680`; expel, nobles draft, residents activity, work-order art draft and conditions),
  the unit lookup `0x73b70` (creature health pages), `0xaa4730` (creature needs, personality
  and preferences), the squad-order resolver `0x13cc1d0` on the Residents activity path, the
  container clear helpers `0x6f850`, `0x66b70`, `0x6f7b0`, `0x6f750` and `0xbb9b0` in the
  work-order condition cleanup, and `0x52c2b0`, `0xa94030`, `0xc3a4f0` and `0x71f30` where an
  adapter calls them without repeating the hash another file holds. A same-build executable
  whose bytes differ at one of these routines (a patch or a hook) would not be refused there.
- Verification is scoped to DF 53.16 and the recorded workflows. It does not establish modded
  species or recipes, every item, portrait and viewport combination, or compatibility on a
  separate machine. Package smoke qualifies relocated install, startup and play only; individual
  management actions rely on their own live evidence.
- Most management acceptance uses paused, controlled fixtures. Outcomes that need the simulation
  to advance naturally (job completion, hauling, power, triggering) are mostly unverified; the
  subsystem sections list the specific gaps.
- An earlier in-game DF3D installation is not removed automatically. It is inert during DF3D
  sessions, but it still loads when the player starts Dwarf Fortress directly, until they use
  **Restore bridge files**.
- The launcher and the lanes use fixed DFHack command ports (5000 and 5010). Something else
  listening there makes startup time out.
- Process cleanup cannot recover unsaved game progress after a crash or forced termination.
- Release artifacts are unsigned.
- Vulkan resize acceptance covers recorded fixtures on one GPU and driver.
- `tools/smoke/construction-acceptance-verify.lua` still checks Trade depot material order by
  geometric distance and applies its own item-flag exclusions. Native candidate collection and
  navigation superseded both, so that check no longer matches current behavior and needs
  updating.
- Limitations of individual features are listed under Subsystem reference.

## Release

### Versioning

DF3D uses Semantic Versioning 2.0.0. The application version is `config/version` in
`presentations/godot/project/project.godot`; release tags are `v` plus that exact version (for
example `v0.1.0`). GitHub Releases is the authoritative list of published artifacts; a local RC
package does not establish publication.

- The compatibility surface is the documented launcher options and environment variables,
  configuration and recording formats, and the public core/consumer interfaces. During `0.x` these
  are experimental.
- Patch releases (`0.1.1`) contain compatible fixes. Feature releases, breaking changes or a change
  of required DF build increment the minor version (`0.2.0`). Release notes identify compatibility
  changes. `1.0.0` establishes a stable compatibility contract, not feature completeness.
- Test packages before a release use distinct prerelease versions (`0.1.0-rc.1`, `0.1.0-rc.2`).
  Never replace a published version's package with different contents.
- The GitHub "prerelease"/"experimental" label is a hosting label, separate from SemVer.
- DF, DFHack, Godot and the wire/schema versions are pinned independently; the app version does not
  imply compatibility with other versions of those components.
- Additive optional mirror fields with explicit unknown defaults keep the mirror schema version;
  old recordings then decode those fields as unknown. A change to what the graphics cache indexes
  bumps the graphics cache format. Rebuild both bridge and viewer to see new bridge facts live.

### Build and verify a distributable

After building the root tools, the extension and the pinned DFHack fork, import the Godot project
and run:

```powershell
python tools/release/build_payload.py
powershell -NoProfile -ExecutionPolicy Bypass -File tools/release/smoke_package.ps1 `
    -Artifact build/release-0.3.0-rc.2/DF3D-0.3.0-rc.2-windows-x64.exe
```

- The builder takes the version from `config/version` in
  `presentations/godot/project/project.godot` (currently `0.3.0-rc.2`; `--version` must match it
  and be SemVer). It discovers the Godot editor, stages DFHack from its build outputs, includes
  notices, and writes the launcher, `SHA256SUMS.txt`, `payload-audit.json` and source-input
  hashes under `build/release-<version>`. It stages the runtime with `tools/stage_runtime.ps1`
  from the DFHack build tree (`--dfhack-build`, default `external/dfhack/build/VC2022`). It needs
  the matching Godot export templates and the pinned Microsoft redistributable.
  For the official editor, put Godot's matching `LICENSE.txt`, `COPYRIGHT.txt` and `icon.png`
  beside the executable, as in the Steam installation. It never
  packages from a Dwarf Fortress installation.
- Builder overrides: `--godot` (default `DF3D_GODOT` or Steam discovery), `--strip` (default
  `DF3D_MINGW_BIN` or `C:/msys64/mingw64/bin`, plus `strip.exe`), `--crt`,
  `--vs-redist-notice`, `--output` and `--payload-only` (skip the outer launcher). These are
  build-machine paths, not launcher runtime dependencies.
- `smoke_package.ps1` takes `-Artifact` (required), `-DfPath` and `-SourceSave <save-directory>`.
  DF must be closed. It extracts the executable into a path with spaces, runs the package's
  runtime against a disposable copy of the local game, uses a fresh asset cache and a
  system-only `PATH`, starts the exported viewer, and checks the copy holds no DFHack files
  afterwards. `-SourceSave` also loads a copy of that
  fortress and captures the GPU-rendered viewer. Logs stay under `build\package smoke <guid>`.
  This is a same-machine portability test, not a substitute for a second machine.
- The asset audit inspects loose files and the Godot pack. The staged runtime carries no DFHack
  UI artwork; the audit would still accept only unchanged upstream files there. Extracted game
  assets and caches are excluded.
- Release artifacts are unsigned. Publish the executable and its checksum. The internal
  `payload.zip` is not a standalone launcher.

### Clean-machine shipping check

Before shipping a binary package, test the exact extracted package on a separate Windows x64
machine or a clean account without build tools. Include a secondary-drive Steam library and paths
containing spaces. Verify discovery, missing and unsupported game errors, a game folder that already holds
DFHack, GPU startup, fortress selection, loading and saving a disposable fortress, relaunch, and cleanup
after normal and forced closes. Record the package hash, Windows and GPU details and the pinned DF
version with the results. Local stand-in tests and headless startup do not establish
clean-machine or GPU compatibility.

## Development

### Repository layout

Authoritative game state flows from the bridge to consumers; validated semantic commands return
to DF through a separate command path.

```
DF  ->  bridge (bridge/)  ->  mirror (schema/)  ->  world model (worldmodel/)  ->  viewer (presentations/godot/)
                                   \-> debug consumer (consumers/)
```

- `bridge/`: the DFHack plugin (`bridge/plugin`) and its build glue.
- `schema/`: the FlatBuffers mirror format shared between processes.
- `worldmodel/`: the engine-independent game state model.
- `presentations/godot/`: the Godot project and native extension. `project/scripts/ui_availability.gd`
  is the registry of exposed UI surfaces.
- `consumers/inspector`: a debug consumer of the mirror, kept working as a check on recordings.
- `fixtures/`: recorded and synthetic mirror captures and native evidence used by tests.
- `third_party/`: vendored FlatBuffers and doctest.
- `external/`: the DFHack fork and godot-cpp submodules.
- `tools/`: the QA gate (`tools/qa`), release packaging (`tools/release`), launch scripts and smoke
  lanes (`tools/smoke`; each script's header describes its use).

The bridge builds against the DFHack fork (github.com/UncertainCat/dfhack, branch `df3d/53.16`)
plus the df-structures and dfhooks forks listed in `PINS.md`.

### Viewer environment hooks

Ordinary startup needs none of these except what the launcher sets. All are read by scripts under
`presentations/godot/project/scripts/`. Hooks read only by `project/tests/` scripts are test
harness inputs and are not listed.

Install and launch:

- `DF3D_DF_PATH`: DF install root for asset loading. A missing or unrecognized install is a hard
  stop with an on-screen error.
- `DF3D_SETUP_CHANNEL`, `DF3D_SETUP_SCRIPT`, `DF3D_SETUP_ICON`: setup-launcher handoff (`entry.gd`,
  `setup_launcher.gd`, `setup_view.gd`). After setup succeeds the launcher sets `DF3D_DF_PATH` and
  `DF3D_RELEASE=1` and clears `DF3D_SETUP_CHANNEL`.
- `DF3D_MOCK_GODOT_ICON`, `DF3D_MOCK_CAPTURE`: setup-view mock mode icon and capture output path.
- `DF3D_UI_SETTINGS_PATH`: overrides the viewer preferences file location.

Fixtures and captures:

- `DF3D_FIXTURE`: replay a recording instead of attaching live. With it, `DF3D_FIXTURE_TICK` fixes
  the render tick and `DF3D_FIXTURE_SPEED` sets replay speed. Replay is forward-only; returning to
  an earlier point requires reloading the fixture.
- `DF3D_SCREENSHOT`: save a frame to this path once the terrain window is built (at least 3 s, at
  most 60 s) and quit. Also silences audio.
- `DF3D_DUMP_COMPOSITES`: directory for unit composite dumps; `DF3D_DUMP_IDS` (comma-separated unit
  IDs) and `DF3D_DUMP_MAX` (default 24) limit them.
- `DF3D_PREVIEW_RECT=x,y,w,h`: in a non-live session, starts a Dig preview rectangle on the top
  level.
- `DF3D_TOP_Z`: requested initial selected level. `DF3D_REVEAL=1`: reveal hidden tiles.
- `DF3D_WINDOW`: terrain depth override for smoke tools and fixture captures.

Camera (offline shots):

- `DF3D_CAM_FOCUS=x,y,z` (DF tile coordinates), `DF3D_CAM_DIST`, `DF3D_CAM_PITCH` (radians,
  negative looks down), `DF3D_CAM_YAW`.
- `DF3D_CAM_POS=x,y,z`: place the eye at a DF tile and print that tile's summary.
- `DF3D_CAM_MODE`: camera mode through the toolbar's public mode transition; overrides the saved
  preference. `DF3D_CAM_ORTHO=1`: orthographic projection in any mode, for art comparison.

Tuning and toggles:

- `DF3D_ENTITY_BUDGET`, `DF3D_COMPOSITE_BUDGET`: per-frame budgets in milliseconds (composite
  default 8).
- `DF3D_OCCLUSION=0`: disable occlusion culling. `DF3D_PRESENTATION_DEMAND=0`: disable presentation
  demand tracking.
- `DF3D_SPATIAL_SPRITES=1` with `DF3D_SPRITE_CELL_XY`/`DF3D_SPRITE_CELL_Z` (defaults 16/1): spatial
  batching for unit sprites. `DF3D_SPATIAL_ITEMS=0` disables item spatial batching (on by default;
  `DF3D_ITEM_CELL_XY`/`DF3D_ITEM_CELL_Z`, defaults 32/1).
- `DF3D_AUDIO_SILENT=1`: no audio (also implied by headless runs). `DF3D_AUDIO_PANEL=1`: show the
  audio debug panel.

Profiling (all opt-in; raw output stays out of normal runs):

- `DF3D_PROFILE=basic|deep` (or `DF3D_STAGE_PROFILE=1` for basic); `DF3D_PROFILE_OUT` sets the
  capture path, otherwise the path is printed at exit. `DF3D_STREAM_LOG=1` logs stream counts
  every 5 s (on whenever profiling is on).
- `DF3D_HITCHES=1`: hitch recorder. `DF3D_HITCH_OUT` sets its output; by default it writes
  `user://hitches/session-<unix>-<pid>.jsonl` and keeps the newest five sessions.
  `DF3D_FRAME_BOUNDARIES=1` adds CPU pre-draw boundaries (a submission boundary, not GPU completion).
- `DF3D_SYNC_PROBE=1`, `DF3D_CPU_BOUNDARIES=1`: frame-lifecycle probes. `DF3D_ITEM_PROBE=1` and
  `DF3D_UNIT_PROBE=1` are intrusive upload probes that only run with `DF3D_PROFILE=deep`.

### Depth setters and bridge diagnostics

- `Df3dWorld.set_window_depth(0)` makes terrain depth follow the current map height across session
  changes. `set_sprite_depth(0)` makes sprite depth inherit terrain depth. Both remain available for
  deterministic tests and diagnostics.
- `df3d bars-connections-read <x> <y> <z>`: read-only native vertical-bar adjacency mask (N/S/W/E,
  0..15), or -1 for unsupported input.
- `df3d bed-choices-read <item-id> <descriptor-color-count>`: native bed sheet, pillow and zero-based
  descriptor color (-1 when no colors exist), computed with independently owned generator state.

### Management transport

Management requests and replies travel through shared memory. The bridge owns one request queue
for all clients and one mailbox per client. `schema/cpp/client_mailbox.h` and
`worldmodel/src/management_client.cpp` hold the contract, and
`presentations/godot/project/scripts/semantic_action_service.gd` is the viewer's single owner of
the channel.

- Batched reads. At one safe point the bridge serves up to 16 queued requests within a soft 8 ms
  allowance that is checked between requests. A batch continues only after a request that
  finished at once without changing DF. A mutation, a request left pending, a spent builder step
  budget or a parked request ends it, so a later request observes the game after DF has run a
  frame.
- Ordered reply queue. Each management mailbox has a reply queue sixteen snapshot capacities
  long. Terminal results and reply pages reach the client only through it, in completion order.
  The snapshot slot carries the latest publication and is the only carrier of non-terminal
  progress.
- Pipelined client. `wm::ManagementClient` keeps up to 8 requests in flight
  (`kPipelineWindow`) and retains terminal replies in send order until they are taken. The
  serial mode with one request in flight remains for callers that do not enable pipelining.
- Windows. The service sends consecutive reads as one window. A mutation or the catalog claim
  travels alone: it is sent after every earlier receipt was observed, and nothing follows it
  until its own receipt.
- Read-ahead. A panel may predict the reads that follow a request, typically the remaining pages
  of a list (`read_ahead`, `read_ahead_pages`). A later identical submission adopts the predicted
  ticket instead of asking DF again. A prediction is never adopted across a later mutation or
  catalog claim, and an answered prediction that nobody adopts by the end of the poll that
  received it is discarded. Predictions belong to the ticket the latest `submit()` returned and
  pass to whichever ticket adopts one of them; `detach` withdraws the owner's predictions that
  have not been sent, so DF never serves them. Only a prediction a later reader could still
  adopt counts as already covering a request. A submission that continues a list from a
  different `offset` or `cursor` than the fixed-step predictions assumed (the bridge may cut a
  page short on its byte budget) withdraws those predictions; reading continues from the real
  cursor.
- Lost and unknown. A reply to a later request marks every earlier request still in flight as
  lost. A lost request and a pipelined ticket that times out both have an unknown outcome: the
  ticket leaves the window, a late reply to it is ignored, and nothing is replayed. A reply
  page is published only after its request ran, so a multi-page reply that fails to reassemble
  is also lost, never a rejection; it carries the transfer's failure reason, which the service
  passes on as `reason`.
- Unknown outcome from the bridge. `ManagementState.outcome_unknown` marks a terminal Rejected
  reply to a request that may have changed the game before it failed. The service publishes it
  with the same `outcome: "unknown"` it uses for lost replies, with the bridge's message; the
  bridge never runs the request again and refreshes the world. A failure before any write
  stays a plain rejection. `bridge/plugin/mutation_outcome.h` holds the rules and
  `management.cpp` the evidence, per request:
  - A Lua helper calls `request.mark_write()` before its first direct write, and after a C++
    mutator it called reported success. After the mark every non-success is unknown: a raised
    error, a broken reply contract and a returned `ok=false`. Placement, queued-construction
    edits and Track commits do not mark; they report their own `construction_outcome`, so a
    partial placement stays Partial.
  - A helper that raises or breaks its reply contract is unknown on any evidence of a write:
    a mark, a change a C++ callback recorded, a placement helper or a synchronous area write.
    A synchronous area write that returns `ok=false` with `work_unknown` is unknown.
  - A native handler records a change (`mutated`) only for an applied or uncertain effect. A
    mutation it rejects after recording one is unknown, which is how the families without an
    outcome field of their own (work orders, levers, selection artwork) report it. The
    per-domain Unknown outcomes are unchanged and still mapped by the service.
  - A reply that fails validation or exceeds the 512 KiB mailbox capacity is replaced by a
    minimal rejection, which is unknown when the request had changed the game. Stocks,
    production and display replies are paged instead; every other family gets the explicit
    size error.
  - A pending request cut short by its 10 s limit, a save or a world change is unknown once it
    has changed the game (a chunked placement that already placed something).
  - A C++ exception that escapes a handler ends the request instead of unwinding through DF's
    update. It is unknown for every mutation, because an unguarded handler leaves no record of
    where it threw.
  An unknown outcome is never stored as Pending: `update()` runs a pending request again.
- Parked requests. The bridge runs a request only when its client's reply queue has room for a
  maximal reply. Otherwise the request parks unrun at the head of the queue. It runs when room
  appears and is dropped unrun after 10 s, which its client reports as unknown. A mailbox that
  let a request wait out the 10 s is stalled: its following requests are dropped at once, until
  it shows room again.
- The mailbox layout and the management protocol version are part of this contract, so the
  bridge and the viewer must be updated together. Mismatched builds fail when the region is
  opened.

Limitations:

- The transport has passed only the offline gate and the bridge compile lane. It has no
  protected live acceptance.
- The bridge serve loop is not unit-tested. `tools/test_bridge_scheduling.cpp` covers the batch
  and parking predicates, `tools/test_mutation_outcome.cpp` the unknown-outcome rules, and
  `tools/test_client_mailbox.cpp` the mailbox. The places in `management.cpp` that apply those
  rules are covered only by the bridge compile lane.
- A request parked on one client's full reply queue holds every other client's requests for up
  to 10 s, once per stall.
- Unknown-outcome evidence is only as good as its marks. A Lua helper that writes without
  `mark_write()` and then returns `ok=false` is still reported as a rejection. Area helpers
  rely on `work_unknown` for C++ mutators that fail part-way. The rollback of a failed queue
  link or of a new area's initialisation is reported unknown although it restored the game.
- Objects the bridge detaches from DF (deleted work orders, conditions and work details,
  replaced area extents, assignment references) are never freed, because native sheets in the
  DF window may still hold pointers to them. One loaded world may detach 4096 order objects,
  256 work details and 1024 area objects; the edit that would exceed a bound is refused until
  another world is loaded or DF restarts.
- Unscoped work-order edits (`workshop_id` -1) are refused by the request validator. The Lua
  work-order helper only observes orders; its unscoped read path has no sender in the viewer.

### Windows rendering backend

Vulkan is the Windows default (`rendering_device/driver.windows="vulkan"` in `project.godot`).
Launch with `--rendering-driver d3d12` for the D3D12 fallback. The pinned Godot D3D12 path
allocates separate vertex, attribute and index resources for each material surface, and small
resources carry large allocation padding that Godot's logical buffer counters do not show.
Vulkan avoids that memory amplification without changing terrain encoding.

Window border-drag resizing is disabled (`window/size/resizable=false`), because horizontal drag
jiggling caused Vulkan device loss. Resolution and display mode change through Settings with
Keep/Revert and a timeout rollback. Apply and Revert pause frame submission and drain rendering
around the bounded window change. Separate-thread rendering stays enabled during normal play.
There is no native window hook and no per-frame synchronization.

Resize acceptance (Godot 4.7.2 Steam, RTX 3080 Ti, 2026-10-07) used recorded fixtures only;
evidence is in `build/notes/vulkan-acceptance/`.

### Setup and session lifetime

- The product is one Godot process with one window. The entry scene shows setup. Play asks the
  hidden C# controller to prepare native DF, then replaces setup with the main game scene in the
  same process and window. Setup releases its art, controls and close handler during the
  transition. There is no hidden setup window and no return to a launcher after play.
- The controller joins a kill-on-close Windows job before it starts any child. That job covers
  the Godot app, native DF, command clients, audio helpers and all their descendants, even after
  the controller is killed. Native DF has its own nested job and a private desktop. Exit of the
  app or of native DF ends the controller and the whole session. The audio guardian gets a
  bounded chance to restore its changes during orderly cleanup. A per-run request/response
  channel serializes setup operations, and Play replies once DF is ready. While Play is pending
  the controller writes the startup stage it has reached to `status.json` in that channel
  (starting DF, waiting for DF to load, starting the bridge, preparing audio) and the setup
  window shows it. Startup errors say which stage failed. The controller claims a request by
  renaming it and answers each request once; a locked channel file is retried.
- A failed startup keeps a folder under `%LOCALAPPDATA%\DF3D\diagnostics` (newest five kept) and
  names it in the error: `summary.txt` (DF3D and Windows versions, DF exit state, the exception),
  the tails of `launcher.log` and the setup window's `ui.log`, and DF's `stderr.log`,
  `stdout.log` and `errorlog.txt` when that attempt wrote them. `launcher.log` records each stage,
  each distinct bridge failure and the stack trace of any unexpected controller exception.
- Setup installs nothing. It validates the chosen game (executable build and `data/vanilla`),
  records the acknowledgment, and launches. Whatever DFHack the game folder holds is neither
  required nor an obstacle. Play stages `dfhooks.dll` for the session and restores it on every
  cleanup path; a killed controller leaves it for the next launch to restore.
- Steam suggestions are validated once before the chooser opens. Manual paths are checked when
  chosen. Acceptance and launch revalidate on disk. Acknowledgment is remembered
  for each installation. A failed startup cleans up native DF and leaves setup available to
  retry. Closing while **Restore bridge files** is working waits for it to finish; closing
  at any other time, including during startup or an unanswered request, ends the session.
- Setup art (including the decorative dwarves) comes from the selected installation; no DF
  artwork is bundled.

### First-person Walk camera

Walk (F5; F4 also exits) transfers the current camera eye and direction into a local gravity
controller. It never chooses terrain, moves the eye to a floor, or changes Truescale, visual
style or creature size. Entry requires loaded terrain. Space above and beside the map is air, and
unknown interior tiles are collision barriers. Releasing the cursor stops movement input while
gravity continues, and modal input blocking pauses movement. Connected stairs move two levels
per second (hold Space to climb, Q to descend) using the full body collision sweep, with no
centering or snapping. Leaving Walk resumes Free camera at the current eye, direction and cutaway.
The controller never sends simulation commands to DF.

### Loading screen

The loading screen hides the world with the camera layer mask while render owners stay active.
Hiding the root node during replacement causes uninitialized-RID errors in the pinned renderer.

### Rendering invariants

**Terrain and sprite depth**

- Terrain and buildings render through the full map depth below the selected level and stay
  resident across level and depth changes; initial preparation covers the whole map, including
  levels above the cut, trading load time and memory for predictable vertical travel. Slice changes
  update material state and slab visibility only (no remesh or upload).
- Items and creatures render on the selected level and eleven below it (sprite depth 12). The range
  check precedes appearance preparation, and cutout picking uses the same filtered arrays. Changes
  outside the window still update retained membership so returning levels show current data.
- Terrain atlas sampling uses per-face cell centers carried in vertex data, never interpolated UVs,
  because MSAA edge fragments extrapolate UVs beyond their primitive.
- Billboard visibility keeps separate source-query `bounds` and renderer `render_bounds`. Never use
  the ceiling-clipped box for roof dependencies: removing a roof must expand visibility again.
  Camera movement does not invalidate these bounds.
- Publishing a terrain batch releases its duplicate source GPU surfaces (CPU arrays, materials and
  bounds are kept), because hidden source meshes still hold GPU buffers and texture-rich maps would
  otherwise exhaust the renderer resource pool. An edited group keeps its published batch until the
  full replacement is attached.
- Terrain preparation and batch flushing use soft budgets of 8 ms while loading and 2 ms afterward;
  groups dirtied by edits take priority and get at least 4 ms of flush budget. One indivisible job
  can exceed its budget; this is not a frame-count guarantee.
- Occluder replacement or removal keeps the old resource until its instance rebind/detach has been
  submitted, so the render thread never receives a resource free before the instance update.

**Native-like world color pipeline**

- Native-style world rendering (`graphics/native_world_rendering`) and texture smoothing
  (`graphics/texture_smoothing`) are saved settings, both off by default, and switch without
  rebuilding meshes or materials.
- When enabled, every world material outputs encoded RGB so hardware blending and MSAA resolve
  in native space, and one `world_color_effect.gd` compute pass decodes after transparent draws,
  before tonemapping and the canvas/HUD pass. New world shaders must use `world_output` (from
  `world_color.gdshaderinc`), additional world cameras must install the matching compositor, and
  linear-light post effects must not run inside the encoded pass.
- Immutable world artwork clears RGB where alpha is zero before publication (mipmaps
  regenerated), because installed PNGs carry hidden white or gray that filtering washes into
  outlines.
- Furniture whose art extends beyond its footprint draws individually with `furniture_order.gd`
  depth sorting; furniture tops use a full source-tile alpha surface, while picking and footprint
  use the original opaque mask.
- `native_tile_composite.gdshader` is a reference-only NEAREST path, not connected to fortress
  rendering. Native nearest sampling selects from each destination pixel's leading edge, and the
  encoded blend must be rounded to 8 bits before decoding.

Rendering limitations: main-world AUTO filtering is not bit-identical to native (the
nearest/Lanczos switch threshold is DF3D policy, accepted by the maintainer). Furniture
transparency is object-level sorting, not a general solution for intersecting transparent
geometry. Full-depth terrain residency costs memory; limiting sprite depth reduces preparation
and drawing, not terrain memory.

### Native pixel reference check

- `python tools/qa/verify.py --check native_pixel_parity_test` runs the GPU-lane check (needs the
  `extension_build` and `real_renderer` prerequisites). It renders synthetic color,
  alpha-gradient and high-frequency atlas tiles through
  `presentations/godot/project/shaders/native_tile_composite.gdshader` and compares whole RGBA
  output hashes with native DF 53.16 at 32, 48 and 64 destination pixels per 32-pixel source tile,
  with zero tolerance. The fixture holds hashes and provenance only, no game art.
- The same lane holds `world_color_pipeline_test` (production world shaders and compositor
  against synthetic native references, ordinary and array paths, MSAA off/on) and
  `furniture_order_test` (overlapping half-alpha furniture ordering across camera modes).

## Native bug register

Confirmed defects in native Dwarf Fortress 53.16 and what DF3D does about each. Native layout,
hierarchy, labels, grouping, actions and copy remain the reference, but DF3D does not reproduce a
confirmed native defect when the intended behavior is unambiguous (maintainer direction of
2026-11-28, `AGENT_INSTRUCTIONS.md` section 3; earlier corrections have their own dated approvals
there). A defect stays reproduced only for a reason its entry states: it is inside a native DF
routine that DF3D calls, correcting it needs visible copy the maintainer has to supply, or the
intended behavior could not be established. Add an entry when a native defect is confirmed, and
keep its status current.

Status values: **Corrected** means DF3D departs from native and the correction is implemented;
the date is the per-bug approval or, from 2026-11-28, the day it was corrected under the standing
direction. **Preserved** means DF3D reproduces the native behavior, for the stated reason.
Corrections dated 2026-11-28 are covered by headless tests (`native_bug_corrections_test`,
`area_menu_test`, `bridge_policy_tests`, `tools/test_production_adapter.py`); none of them has
been compared with the live game, and the bridge-side ones have not run against DF.

Addresses are RVAs in the pinned executable, and addresses and offsets are hexadecimal. Fixture fields are written `file.field`. Captures
named `build/...` are ignored local output and may not exist on another machine; the fixture is
the durable evidence. Reproductions use a paused, disposable, never-saved clone unless stated.

### Zones, locations and animals

- **Zone Active toggle corrupts unrelated zone settings.** Status: Corrected (approved
  2026-11-12). Reproduce: keep the game paused, open Zones, select an unassigned Tomb and enable
  both the citizen and pet burial icons. Click the Active/Suspend flag once: both burial
  permissions turn off along with Active. Click again: Active returns, the permissions stay off.
  Separately give an archery range the direction `dir_x=1, dir_y=0`, then suspend and re-enable
  it: the first click changes `dir_x` to 3 and the second leaves 3. This is a stored settings
  change, not a redraw. The handler at `34b436..34b493` flips Active at zone+154, then ORs 1
  and 2 into the settings union at zone+164 without checking the zone type; the same bits
  encode Tomb burial restrictions and archery direction. DF3D changes only Active, keeps the
  settings word and does not call DFHack's room-membership rebuild. The correction is verified
  on Tomb, ArcheryRange, Pen, Pond and PlantGathering zones with empty contained-building lists;
  populated zones are not verified. Evidence:
  `fixtures/areas/native_zone_defaults.json.active_toggle_reference`.
- **Zones palette runs behind the bottom toolbar at minimum height.** Status: Corrected
  (approved 2026-10-28). At 960x600 native keeps the palette at a fixed size, so its last row
  (Sand and Clay) is partly behind the toolbar; it fits at 1200x800 and 1600x900. DF3D limits
  the palette to the space above the toolbar and lets it scroll; choices and placement are
  unchanged. Evidence: `native_zone_defaults.json.palette_resize_reference`.
- **Animal containment tooltips use swapped X/Y hitboxes.** Status: Corrected (approved
  2026-10-26). Reproduce: open a Pen/Pasture or Pit/Pond animal picker listing a caged or
  chained animal and dwell on the containment icon. Hovering the visible icon at (77,19) shows
  nothing; hovering (19,77) shows the instruction. Callback `3d0260` swaps the coordinates when
  it calls `3acdc0`. DF3D puts all four cage/chain messages on the visible icon with native text
  and timing; clicking there still assigns. Evidence:
  `fixtures/areas/native_zone_animals.json.animal_containment_hover_reference`.
- **Clicks on the animal picker's blank right edge select the map behind it.** Status: Corrected
  (approved 2026-10-26). In native, a click on the blank right part of the visible panel selects
  the zone behind it while the open picker keeps assigning to its original zone; a blank-centre
  click only releases search focus. DF3D consumes clicks inside the visible panel, releasing
  search focus without changing the selection or picker target. Evidence:
  `native_zone_animals.json.animal_blank_input`.
- **Animal picker stays active after the map selection changes.** Status: Corrected (approved
  2026-10-26). Reproduce: open the picker for a Pond, click another zone or empty terrain, press
  Enter: the animal is assigned to the original Pond, which is no longer shown. DF3D closes the
  picker and retires its target when another zone or empty terrain is selected; clicking the
  picker's own zone keeps it open, as native does. Evidence:
  `native_zone_animals.json.animal_outside_panel_selection`.
- **Location staff tooltips activate over the portrait, not the indicator.** Status: Corrected
  (approved 2026-10-27). On Location Details staff rows the occupation, workshop/furnace and
  work-detail help appears when hovering the worker portrait and not when hovering the visible
  indicator icons. DF3D attaches the native text to the visible icons. Evidence:
  `fixtures/areas/native_location_details.json.staff_indicator_reference.help_reference`.
- **Hovering a location staff occupation changes its artwork.** Status: Corrected (approved
  2026-10-27). Hovering a performer's portrait replaces the occupation tile (136347 becomes
  132199): renderer `3b8798` writes hover id 262 into the register that held graphic 388, so
  the tooltip enum is used as the graphic selector. DF3D keeps the icon stable while help shows.
  Evidence: `native_location_details.json.staff_indicator_reference`.
- **Hospital Details draws a staff scrollbar when no staff row fits.** Status: Corrected
  (approved 2026-10-27). Reproduce: open hospital Details at 960x600. Row capacity is 0 (5 at
  1200x800, 8 at 1600x900), from the signed division `(viewport_rows - first_text_row - 8) / 3`
  in renderer `3b1506`, yet a scrollbar arrow is drawn over the soap controls and scroll
  Down/Up moves the invisible list position 0, 1, 0. DF3D hides the bar and cancels scrolling
  when no row fits. Evidence: `native_location_details.json.staff_height_reference`.
- **New historical personality profiles leave focus counters uninitialized.** Status: Preserved
  (native routine). Constructor `5c02a0` leaves `current_focus` and `undistracted_focus` (offsets 0x184/0x188)
  unset; any staff assignment that allocates a new profile exposes it. The profile is
  allocated inside the native assignment routines DF3D calls; the bridge never constructs or
  writes a personality profile itself (it only copies one for display), so the defect is left to
  DF. Comparison oracles exclude only these two counters on newly allocated profiles. Evidence: `native_location_details.json.assignment_cleanup_reference`.

### Stockpiles

- **Stockpile item names spill onto the map at narrow widths.** Status: Corrected (approved
  2026-10-25). Reproduce: open stockpile settings at a window width of 912 or 920 pixels with a
  leaf list long enough to scroll. The caption budget is the column width in 8-pixel cells
  minus 5, minus 2 more with a scrollbar. A budget of 0 to 3 keeps that many characters; a
  negative budget draws the whole name across the border, scrollbar and map. DF3D keeps the
  native caption data and clips the label inside its column. Evidence:
  `fixtures/areas/native_stockpile_search.json.caption_truncation`.
- **Container-limit arrows misbehave on out-of-range stored values.** Status: Corrected
  (2026-11-28). With an artificially out-of-range limit the native increment arrow wraps 32767 to
  -32768 and the decrement arrow does not clamp to the tile count. DF3D owns these arrows (it
  sends an absolute value, which the bridge validates against the usable tile count): the
  increment is disabled at or above that count and the decrement returns an out-of-range value to
  it. Evidence: `fixtures/areas/native_stockpile_storage.json`.

### Construction

- **Track material order depends on stale distances left by unrelated menus.** Status:
  Corrected (approved 2026-10-23). Reproduce: repeat an identical Track selection; all enabled
  candidates share one tied distance. Open and cancel a Floor material picker at the Track
  origin or destination, then repeat the Track selection: the picker now shows many distinct
  distances, a different group order and different preferred items, although nothing was built.
  DF3D orders by a fresh owned native distance query at the Track destination. Eligibility and
  placement are unchanged. Evidence:
  `fixtures/construction/track_negative_distance_probe.json.gz` fields `history_probe` and
  `fresh_order_verification`.
- **Material picker reports negative distances for a blocked projected destination.** Status:
  Corrected in the sense that DF3D has never shown them (recorded 2026-11-28, no code change):
  its owned query treats unreached costs as unreachable. Caller `3bcb50` validates the destination at `selection_pos.z`; if that
  projection is blocked the flood `8d4f20` gets no seed while the generation advances, and group
  distance `8d69a9` subtracts the generation without a reachability check (candidates report
  -1250001). The mechanism is inferred from static call order. Evidence:
  `track_negative_distance_probe.json.gz`.
- **First Track preview overwrites active search costs during lazy walkability rebuilding.**
  Status: Corrected (approved 2026-10-23). When level-map reindexing is pending
  (`reindex_pathfinding` true on entering Track), the first preview rebuilds walkable groups in
  the middle of the route search and overwrites the search's tile costs, so it can choose a
  different equal-length route from every later preview of the same endpoints (north detour
  first, south afterwards in the obstacle fixture). Call chain: Track search `26a7d9`,
  connectivity `dc1af8`, surface `14ae6b4`, lazy walkable-group reader `10afe0`, rebuild
  `103e8d0`, which resets `pathstart`, sets `pathclear`, advances `next_levelmap` and overwrites
  shared tile costs. Clearing the reindex flag before Track input, or restoring the sampled
  costs after the rebuild, makes the first route match later ones. The trigger depends on
  upper-level terrain (one upper floor at start+(2,0,1) is enough). DF3D shows the settled
  route on the first preview and does not restore costs, suppress reindexing or hook the
  rebuild. Evidence: `fixtures/construction/track_route_initialization_probes.json.gz` fields
  `rebuild_mechanism_probe` and `levelmap_reindex_probes`;
  `fixtures/construction/connected_track.json.obstacle_route_history`.
- **Stair redraw hides intermediate-floor errors.** Status: Corrected (approved 2026-10-23,
  display only). Reproduce: select Stairs over four levels with an invalid (for example flooded)
  middle level. Right after the ending click the full-volume error list is shown. Redraw then
  revalidates only the hovered level and replaces the list, so intermediate-floor errors
  disappear, sometimes leaving none; moving the pointer away and back does the same. DF3D keeps
  errors for the whole selected span during preview and after rejection. Validation and refusal
  wording are native. Evidence:
  `fixtures/construction/construction_paint_area.json.gz.stairs_refusal_events`.
- **Five to ten raised spikes draw the wrong lower artwork.** Status: Corrected (approved
  2026-10-24, appearance only). The trap-component graphics decoder (`d007b0`) masks the shifted
  artwork selector with `0x2f` at `d00970`, dropping bit 4, so bottom selectors 16 to 21 map to
  0 to 5 and the spikes draw an inventory icon, weapon-trap art or upper rows. Reproduce: build
  Upright Spike weapons with five to ten spikes, raise them and compare the lower rows with the
  installed `UPRIGHT_nB` definitions. The ordinary-weapon decoder (`cffa00`) uses `0x1f` and is
  correct. DF3D draws the declared lower artwork (`presentations/assets/src/entity_resolver.cpp`).
  Evidence: `fixtures/construction/weapon_rendering.json.gz.upright_spike_bug`.

### Buildings and workshops

- **Long linked-building lists have no scrollbar.** Status: Corrected (approved 2026-11-15).
  Reproduce: create 11 mechanisms, place each in a floodgate with `use_mode` 2 and add one
  BUILDING_TRIGGER reference per mechanism to a lever, giving 12 links. Open Show linked
  buildings at 1200x800: 5 rows, no scrollbar. Clicking where the arrows would be and sending
  STANDARDSCROLL_DOWN leave `scroll_position_linked_buildings` at 0. Renderer `19cd9c` skips the
  scrollbar path `19e05c..19e12f`; building input has no matching handler. DF3D keeps a working
  scrollbar with native row order, artwork, captions and actions. The fixture tests rendering
  and input on duplicate targets, not twelve completed Link jobs. Evidence:
  `fixtures/building_management/native_farm.json`, field
  `completed_sheet_discovery_reference.linked_scroll_correction_reference`.
- **Cancelling demolition of a partly built building drops its construction job.** Status:
  Preserved (native routine). Reproduce: set a 1x1 FarmPlot to build stage 1 of 3, click Remove building, then
  Cancel removal. The sheet reads "Partially constructed." / "Construction inactive.", the stage
  is still 1/3, the job list is empty and Suspend does nothing. Routine `54c130` (from sheet
  input `1b00a3`) cancels all building jobs through `a67820` and does not recreate
  ConstructBuilding. DF3D calls the same routine (`pending_building_native.h`,
  `tasks_action_native.h`, `farm_native.h`) and shows the idle state; recreating the job would
  replace DF's own cancellation logic. Evidence:
  `native_farm.json`, field `pending_construction_reference.removal_return_reference`.
- **Cage sheet draws a blank row for a contained animal item.** Status: Corrected (2026-11-28).
  Reproduce:
  select a cage containing a pet item. The pet occupies a blank, inactive row whose checkbox does
  nothing; an animal that is only assigned renders and can be removed normally. Renderer
  `18d450` stores the contained item in temporary `1710` while `18d959` tests the separate
  `eb8` pointer. DF3D draws the contained pet's row (portrait, name, status and checkbox) like
  any other occupant. Its checkbox stays inactive, as in native: assigning a contained item
  has no native counterpart to compare with and has not been verified live. Evidence:
  `native_farm.json`, fields
  `completed_sheet_discovery_reference.cage_occupant_body_reference` and
  `.cage_parent_effects_reference`.
- **Craftsdwarf's Bone page creates wood jobs for bone tools.** Status: Corrected (2026-11-28).
  Reproduce:
  enable BONE_MAT on a civilization tool (the reference uses ITEM_TOOL_NEST_BOX), open
  Craftsdwarf, then Bone: the page offers "Make wooden nest box" and clicking it creates a job
  with material category 2 and a WOOD input. The write at `8c9061` stores 2 after selecting bone
  tools. DF3D builds this page from DF's task templates and used to rewrite the bone tool's
  category to wood to match; it now queues the template unchanged (category 32), and DF's own
  caption and input generation describe the job. Evidence:
  `fixtures/production/native_workshop.json.craft_runtime_reference`.
- **Workshop Connections collapses at narrow widths.** Status: Corrected (2026-11-28). The
  native panel is limited to the space left of the workshop sheet
  (`33579a..3357de`): 328 pixels wide at 1200x800, 112 at 960x600, 64 at 912x552. Controls
  overlap, Add takes input priority over Done and captions spill outside the panel. DF3D keeps
  the 328-pixel panel at every width, so it covers the left edge of the workshop sheet in narrow
  windows while it is open; linked-stockpile captions are clipped before their remove button.
  Evidence: `native_workshop.json.workshop_connections_reference.responsive_reference`.

### Work orders

- **Quantity increment wraps 32767 to -32768.** Status: Corrected (approved 2026-11-23).
  Reproduce: set a work order's quantity to 32767 and click plus; total and remaining both become
  -32768 (`3c601f..3c6052`). DF3D caps the quantity at 32767; one-step changes above 9999 still
  work, as in native. No fixture field holds this reproduction; it was captured on 2026-11-06.
- **At minimum width, clicking Conditions edits the workshop limit.** Status: Corrected
  (approved 2026-11-06). Reproduce: at 912x552 click the centre of a global Work orders
  Conditions button (456,426): native enters workshop-limit input for that order, and typing 1
  sets `max_workshops` to 1. Input `3c5dc5..3c5dde` tests the broad workshop-limit region before
  Conditions. DF3D gives visible action buttons click and hover priority over the workshop-limit
  controls and keeps native drawing geometry.
- **Tint ingredient captions repeat the source color.** Status: Corrected (2026-11-28). A
  cerulean dye order displays "Tint white cloth white using midnight blue dye": renderer
  `2160f5`/`2161c7` reads the source color both times. DF3D assembles this caption itself from
  native literals and raw color names and now names the tint the order produces ("Tint white
  cloth cerulean using midnight blue dye"). The only capture is local
  (`build/stockpile-storage-native-input-20261105-223741`); no fixture records it.

### Labor, Work Details and Residents

- **Hunter ammunition picker scrollbar clicks use the parent list's offset.** Status: Corrected
  (approved 2026-11-23). Reproduce: Labor, Standing orders, Other, hunter ammunition; open the
  Add type picker at minimum height and scroll the type list to offset 7. The grip draws at
  y 372 to 407 (1200x800), but clicking (816,402) sets the offset to 4 and starts no drag. Input
  `45baf4` (materials) and `45bfd8` (types) hit-test from the parent offset at context+0x4c;
  dragging uses the picker offset at +0x120. DF3D uses the displayed picker's own offset.
  Evidence: `fixtures/production/native_standing_orders.json`, Hunter `drag_reference`.
- **Standing orders Workshops second column draws and clicks at different positions.** Status:
  Corrected (2026-11-28). The second column is drawn 41 cells from the first (`4353ec`) but accepts clicks 51
  cells from it (`433337`): at 1200x800 art starts at x 376 and input at x 456, and clicking
  x 444 toggles first-column weaving. DF3D hit-tests the drawn buttons; where the 50-cell
  buttons overlap, the second column, drawn on top, takes the click. Evidence:
  `native_standing_orders.json.automation_reference`.
- **Work Details sort tooltips advertise keyboard shortcuts that do nothing.** Status:
  Corrected (2026-11-28). The four sort headers share feed `3c6300..3c647e`, which handles only mouse input;
  keyboard sort commands leave the order unchanged while Filter (Ctrl+f) works. In DF3D Ctrl+n
  and Ctrl+i activate the Name and Skills headers as a plain click does, under the right-panel
  keyboard gate Filter uses. The Cat and Prof tooltips show native's unbound-key "?" and have
  no shortcut. Evidence:
  `fixtures/production/native_work_details.json.keyboard_discovery.dispatch_reference`.
- **Work Details long names spill across the worker roster.** Status: Corrected (2026-11-28).
  Custom names
  are unbounded and drawn after the roster. A 40-byte name (39 ASCII bytes plus the first UTF-8
  byte of an accented letter) extends over the portrait and worker region. DF3D clips each
  name inside its sidebar button (21 cells). Evidence:
  `native_work_details.json.rename_view_reference`.
- **Work Details skill text exceeds its fixed worker row.** Status: Corrected (2026-11-28).
  With all 94 labors enabled on one detail,
  builder `1429ef0` creates 2 to 11 skill captions per three-cell row; later rows cover earlier
  captions and the last row's extras run over the search box. DF3D draws the first two
  captions, which are the ones that fit the row's two text lines. Evidence:
  `native_work_details.json.worker_skill_text_reference`.
- **Residents accented search misses the matching activity caption.** Status: Corrected
  (2026-11-28). Reproduce: Residents sorted by Activity; typing `Tâmol` returns no rows while `tamol` returns
  the two "Pray to Tâmol" rows. The textbox keeps UTF-8 and callback `1432700` applies byte
  normalizer `52cee0`, while the activity key is normalized from the CP437 caption.
  `bridge/plugin/residents_query_native.h` uses the same normalizer; DF3D now sends it the
  query as CP437 bytes (`residents_state.gd`), so `Tâmol` matches. The shared filter textbox
  still shows typed non-ASCII characters as their UTF-8 bytes in DF glyphs, as native does.

### Creature sheet

- **Customize keeps nickname focus after the profession field is clicked.** Status: Corrected
  (approved 2026-10-31). Reproduce: open Customize on a citizen with empty custom names, click
  nickname then profession and type: only the nickname changes. The field input
  (`1b07fd..1b08eb`) toggles the two focus flags independently and keyboard dispatch `8bb4af`
  checks nickname first. DF3D types into the last field clicked. Evidence:
  `fixtures/building_management/native_farm.json.unit_header_dual_focus_reference`.
- **Combat history scroll arrows move two rows on their right half.** Status: Corrected
  (approved 2026-10-31). From first row 7, native gives first row 6 for a click on the arrow's
  left half and 5 on its right half; track clicks and drags are unaffected. DF3D steps one row
  across the whole arrow. Evidence: `native_farm.json.unit_reports_scroll_reference`.
- **Relatives expelled together receive RelativeExpelled thoughts about each other.** Status:
  Corrected (approved 2026-10-31). Reproduce: give the selected citizen a present reciprocal
  spouse and confirm Expel. Both leave in one group and each gets thought 241 (Expelled) and
  also 242 (RelativeExpelled). Routine `1b1ab8` checks `game.main_interface.view.expel_total_list`
  (RVA `18a1988`), an obsolete and empty menu vector, instead of the departing group; populating
  that vector by hand removes only the 242 thoughts. DF3D excludes the owned departing group
  from relative thoughts (`bridge/plugin/creature_expel_action_native.h`). Evidence:
  `native_farm.json.unit_expel_effect_reference.family_reference`.
- **Expel refusal always says Nobility.** Status: Preserved (needs native copy).
  Elected office, hereditary office and an absent spouse or child give distinct reason codes
  (1, 0, 3, 7) but the same Nobility text: renderer `15d7c8` switches on global `18a19c0`
  instead of the sheet's reason field at +0x192c. DF3D has the reason code, but the native
  text for each reason has not been captured (only "Holds elected office" for reason 1, from a
  static read of jump table `19eb80`), and agents do not author substitute copy. Evidence:
  `native_farm.json.unit_expel_refusal_reference` and `.unit_expel_family_reference`.
- **Overview shows Pain twice.** Status: Corrected (2026-11-28). The health block evaluates pain at both
  `165cfe` and `1662aa`, so pain 50 shows two Pain rows in palette colors 6 and 14. DF3D's port of that block
  keeps the first evaluation (Pain in color 6, Extreme pain in 14, after Nauseous) and drops the
  second. Evidence:
  `native_farm.json.unit_health_reference`.

### Justice

- **Name sort shortcut does nothing.** Status: Corrected (2026-11-28). The tooltip advertises
  Ctrl+n, but
  `UNITLIST_SORT_NAME` leaves priorities and row order unchanged in Guard, Convicts, Interrogate
  and Convict, while FILTER works. In DF3D Ctrl+n activates the Name header of the open roster
  or picker as a plain click does. Evidence:
  `fixtures/production/native_justice.json.filter_keyboard_reference`.
- **Witness captions extend past the panel edge.** Status: Corrected (2026-11-28). Text
  constructor
  `14195c0` sets the minimum width to the caption length and nothing reduces it; a long witness
  name draws past the panel after the case is reselected. DF3D clips the four witness lines at
  the panel's text margin; it does not apply native's abbreviation routine. Evidence:
  `native_justice.json.witness_intrinsic_width_reference`.
- **Witness list keeps its old row count after the window shrinks.** Status: Corrected
  (approved 2026-11-23). Reproduce: with an open case selected, resize 1200x800 to 912x552;
  native keeps `num_visible` 8 until the same case is reselected, which gives 4. DF3D
  recalculates capacity on resize. Evidence: `native_justice.json.case_responsive_reference`.
- **Intelligence report byline depends on which path rebuilt the text.** Status: Corrected
  (approved 2026-11-23). Renderer `4789b5` writes `Prepared by ` before the officer name; input
  handler `4761bc` writes the name alone. Reproduce by invalidating only the report text width
  and then invoking render or input. DF3D always uses the renderer's form. Evidence:
  `native_justice.json.intelligence_report_byline_reference`.
- **Case title "Conspiracy to alow labor".** Status: Corrected (2026-11-28). Crime type 3 is
  misspelled in both the case widget and formatter `46d660`. DF3D calls the formatter and
  rewrites that exact prefix to "Conspiracy to allow labor". Evidence: `native_justice.json.caption_reference`.
- **Witness "Reported" date uses the event year.** Status: Corrected (2026-11-28). Builder
  `473eaa` takes
  the year from the event (offset 0xc) but day and month from `reported_year_tick`; changing
  only `reported_year` from 106 to 107 still displays "Reported: 15th Slate, 106". DF3D formats
  these two lines itself and uses `reported_year` for the Reported line. Evidence:
  `native_justice.json.witness_dates_reference`.

### Places, Stocks and items

- **Places hospital patient count is drawn over the staff count.** Status: Corrected
  (2026-11-28). With 4
  assigned staff and 1 patient the row reads `1 patientd`: the patient branch
  (`39d857..39db64`) draws at the same coordinates without clearing. DF3D sends the patient
  text separately and draws it on the row's second status line, below the staff count (on the
  first line when there is no staff caption). Evidence:
  `fixtures/production/native_places.json.hospital_queue_reference`.
- **Places empty Stockpiles text lacks its period.** Status: Corrected (2026-11-28). With no
  stockpiles the native tab reads "You do not have any stockpiles"; every other empty tab ends in
  a period, and DF3D adds it. Evidence:
  `native_places.json.empty_reference`.
- **Skin item artwork repeats the first pattern color.** Status: Corrected (2026-11-28).
  Selector `c7f127`
  copies the first packed color into the overlay slot (`c7f1d9`), so a skin item with
  STRIPES_ORANGE_BLACK draws ORANGE on both layers. DF3D's owned selector gives the overlay
  layer the pattern's second color (BLACK). Evidence:
  `fixtures/production/native_stocks.json`, field
  `corpse_item_description_reference.skin_selector_reference`.
- **Stocks Recenter tooltip says "time".** Status: Preserved (needs maintainer copy).
  Instruction 205 reads "recenter the view on the time". Correcting it means choosing the word
  native meant, which agents do not author. Evidence: `native_stocks.json.hover_reference`.
- **Tasks destination names spill outside the panel at narrow widths.** Status: Corrected
  (2026-11-28). Native `399512` abbreviates a destination name to its column but draws the whole
  name outside the panel when the column width is negative, the same mechanism as the stockpile
  item names above. DF3D draws no name then; the zero-to-three cell truncation and the
  abbreviation are native. No fixture records the spill.

### Reports

- **Unit-log "pause on new report" starts with an arbitrary value.** Status: Corrected in the
  sense of an approved simplification (2026-10-02): Pause on new starts off in each fortress
  session and remembers explicit toggles within it. In native the flag differs between reopens
  of the same log with no user input, and the raw byte reads values such as 110, 32 and 105 as
  well as 0 and 1, consistent with uninitialized storage; the constructor mechanism is not
  proven. Evidence: `fixtures/reports/pause_on_new.json.initialization_probe`.

### Native quirks not classified as defects

DF3D reproduces these. They look wrong but have not been confirmed as native defects. Confirm
one (and move it to the register above) before correcting it.

- Tasks at narrow widths draws worker Recenter/View controls outside the panel; the controls
  drawn outside are inactive.
- Chores child captions have no bound or ellipsis, spill across nearby controls, and are partly
  erased by checkbox tiles (`native_standing_orders.json`, Chores `long_name_reference`).
- Kitchen fixed columns overflow the minimum-width frame and its headers clip four cells past
  the right edge (`native_kitchen.json.layout_reference`, `.header_clip_reference`).
- The trade counteroffer scrollbar sizes its thumb from the ordinary goods height but scrolls by
  the requested-item height.
- Nobles furniture help gates every "Needs" caption on the chest requirement
  (`bridge/plugin/nobles_native.h`); not reproduced with divergent requirements.
- Save-name entry: Backspace removes one byte, leaving partial UTF-8, and the 40-byte limit can
  keep only the first byte of a multibyte character (`fixtures/areas/native_save_name.json`).
- Location staff candidate rows overwrite one another's overflowing captions, and the last row
  can run onto the filter and border.
- At 960x600 the minimap map content draws above the alert popup while its frame stays below; a
  click inside the map rectangle navigates the map and keeps the popup open
  (`fixtures/reports/alert_entries.json.popup_minimap_input`).
- The native Pressure Plate picker keeps `count_required=1` after trigger configuration although
  a fresh recipe with the final flags returns 1 to 4.

## Subsystem reference

Per-area limitations, native DF facts and ownership rules. A limitation listed as "unverified"
means no evidence exists for that case, not that it is known to fail. Native routine addresses,
offsets and fingerprints are owned by the `bridge/plugin/*_native.h` and `*_native.cpp` adapters
and by the provenance blocks of the fixtures under `fixtures/`; only facts those files do not
state are repeated here.

### Trade and depot

#### Limitations

**Trade**

- Departure-time caravan accounting is unqualified. Import, export, personal-export and offer
  totals stay zero in the paused fixtures. In the pinned 53.16 binary, export/offer additions
  happen at `a8a02b`/`a8a04e`/`a8a0b5` and `a8b27c`/`a8b34a`/`a8b369`, outside negotiation
  `369490`, and `e53454..e5347e` folds personal-export/offer totals into aggregate statistics.
  Do not add guessed accounting to the owned exchange to compensate.
- A naturally long counteroffer through the live Trade route is unverified. Long lists are
  verified only with synthetic lists and headless integration.
- Minimum-size layouts are unverified for long announcements, long counteroffer lists and the
  action row. DF in the reference installation clamps a 640x480 window to 912x552, so 640x480
  native parity is not established.
- Announcement scrolling is verified for click paging and arrows, not wheel or drag.
- Seize is unverified for container detachment, contained units and the empty-value refusal
  (dialogue 11). Gift is unverified for caged creatures and nested-container shapes other than a
  single populated bin.
- Trade header artwork placement is verified only for a 32x32 merchant sheet. Other creature
  shapes need their native placement checked before they can be trusted.
- The dialogue provider fails closed on unsupported states. Alternative caste profession
  fallbacks are unverified.
- Appraisal at session open is verified below level-up only. Caste learning-rate/RNG variants
  and the level-up, profession-change and thought paths are unverified.
- Rendering of the action row when the merchant civilization cannot be resolved is unverified.
- Trade selects whole stacks only. All seven native callers of selection helper `36a840` pass
  amount 0 and no native partial-quantity UI has been located, so DF3D has no quantity picker.
  Nonzero draft amounts reject.
- Post-effect failure injection and physical disconnect during an exchange are untested; the
  no-replay handling is covered only by session and controller tests.

**Depot goods**

- Depot goods replies that exceed the transport budget reject before publication. There is no
  retained paging for large lists.
- Hauling drafts above 65,536 choices are not supported. They are never split into partial
  commits.
- Nested and empty containers, and merchant-side containers, are unverified in the picker.

#### Native DF facts

- Trade speaker artwork is the full-body sheet image, not the face portrait: native `6d7704`
  tests flag `0x800` and returns `unit.sheet_icon_texpos` (offset `0x1420`); the face portrait is
  at `0x142c`. A merchant can have a face-portrait cache of 0 while a face recipe exists, so a
  portrait resolver gives the wrong Trade image.
- Depot group flags from `37db42..37db56`: flag 1 means every member is selected, flag 2 means
  at least one member is unselected. Flag 2 is not an "any selected" bit.
- The native depot opener `36b970` tears down global menus and commits goods; native trade
  rendering `384850` writes global graphics state and applies appraisal. Neither is callable at
  runtime. `bridge/plugin/trade_entry_native.h` records this.

#### Behavior and ownership

**Trade session**

- Opening a trade session is a mutation, not a read. It consumes a one-shot catalog token, runs
  native appraisal once (training the broker and recording caravan goods history), and only then
  binds the selection source. Reads and refreshes never repeat appraisal.
- Catalog choices are opaque tokens reissued on every catalog read and invalidated on use. No
  caravan index or native address enters the model API; the caravan index inside the bridge is a
  same-safe-point selector only.
- Exchange, Gift, Seize and counteroffer dismissal carry only the session and expected revision.
  The bridge restores its own server-held conversation and goods; clients never supply a draft,
  item list or conversation.
- Each completed action advances the revision and rebinds the selection source after native
  effects. When native requests a goods rebuild, selection and groups reset over fresh goods but
  search strings are kept.
- An Available receipt means the action was processed, which includes a native refusal. It does
  not mean goods changed hands.
- The counteroffer flag and the requested-items list are independent. Native Okay clears only
  the list, so an empty list does not cancel a retained counteroffer, and the requested items,
  not the flag, decide whether the counteroffer pane is shown. Requested IDs must be fortress
  goods while a counteroffer is active; after acceptance they may be on either side.
- Trade and depot source revisions exclude the item `weight_computed` cache bit, because
  ordinary item inspection and row reads set it lazily. No game flag is cleared; the mask is
  applied to a copy.

**Depot panel ownership**

- The furniture owner (`furniture_panel.gd`) makes Move goods and Trade mutually exclusive.
  Closing, opening another target or disabling play retires the active session and hides its view.
- Native Escape from Trade, the merchant chooser or Move goods clears the depot selection
  (`active_id=-1`), so cancelling these screens closes the parent depot panel rather than
  returning to it.
- A depot hauling draft is committed as one batch through `commitDepotGoods`, bound to the source
  revision the draft started from. The revision is a state identity, not a one-use nonce;
  transport epoch, save gating and sequence retirement are separate guards.

### Completed building sheets

#### Limitations

- The legacy `bridge/plugin/trade.lua` adapter (TradeList through TradeExchangeOpen) remains in
  the bridge. Its request path sets `trader_requested` without creating the TradeAtDepot job that
  native DF creates immediately, and its goods scan is reconstructed logic. No viewer product
  script calls these actions; the depot panel uses the building-header DepotMode path.
- Most completed-building acceptance uses paused, controlled fixtures. Natural simulation outcomes
  are not established: lever/plate job completion, pumping after a manual-pump change, natural
  freeze transitions and power transmission, mechanism activation of hatches/grates/bridges,
  natural nesting and hive colony production, trap loading completion, display hauling for item
  families other than the tested amulet, and natural demolition completion.
- Levers and pressure plates: removal while a worker is assigned, target families absent from the
  sampled level, and work-order creation with a manager or a modded lever reaction are unverified.
- Cage parent: long occupant-list scrolling and contained-unit reassignment are unverified.
- Chain: search variants, justice-restraint display, the chained-only row toggle and narrow widths
  have no live acceptance.
- Siege engines: minimum panel dimensions, firing animation and advancing simulation are
  unverified.
- Animal trap occupied/baited bodies and hive colony crowding have static native evidence only.
- Display furniture: long-list and resize behavior, natural large picker lists and live oversized
  post-edit receipts are unverified.
- Shop7: natural occurrence and populated-shop (shopkeeper) variants are unverified.

- No live run has completed demolition by a worker, or cancelled an AI-driven partial
  demolition, for furniture, doors or unfinished buildings. Worker cancellation evidence uses a
  paused, controlled worker association.
- Eligible Melt has not been exercised on farm contents or the item sheet. Only ineligible seed
  and potash refusal are verified.
- The mapping of a physical shift-wheel to contents cell scrolling is unverified.
- Building selection needs visible streamed metadata before the controller fetches fresh
  authority. Remote or offscreen selection and late-arriving metadata are unqualified.
- These tile-selection cases are not live-qualified: collapse at six units, expanded unit
  footprints, hidden tiles, and the full native UI-state guard.
- Engravings: long prose, scrolling and resizing; reuse of the regional artwork mapping; first
  open with no per-tile specification; physical Escape in the image picker (simulated
  LEAVESCREEN leaves it open).
- The road build-duration leaf (`54b370`) has static evidence only, because the test save has
  no roads.
- The vermin selection fallback for a missing small creature tile (MISSING_CREATURE/default art)
  is unqualified.
- Two stockpiles overlapping an item's tile: which one the item sheet selects is unqualified.
- Hover and scrollbar input on the tile-selection group view are unqualified while the stored
  offset exceeds the resized viewport's maximum.

#### Native DF facts

- PE unwind entries can describe only fragments of a routine (notably `5ae710` and `c93160`); do
  not treat the first unwind range as the complete routine when pinning or auditing it.
- Native goods opener `36bc30` performs global menu teardown before enumerating items and is not
  an admissible runtime API (`trade_entry_native.h` records the same for `36b970`).

- Farm contents scroll in 12-pixel cells, three per item. Renderer `19cda1` subtracts
  `scroll_position_item` from the cell origin. `19e0aa` passes page*3 and count*3-1 to scrollbar
  initializer `bb380`, so the range is in cells, not items.
  `presentations/godot/project/scripts/farm_contents_view.gd` keeps a local cell position and
  pages semantic contents at floor(cell/3).
- Native does not clamp the contents scroll position when a resize enlarges the viewport. Keep
  the local position rather than clamping it to the new scrollbar range.
- Contents captions truncate at 31 characters when a scrollbar is shown (27 kept plus an
  ellipsis) and at 33 without one (29 plus an ellipsis). Without a scrollbar, row backgrounds and
  controls widen by 16 pixels.
- Opening a native item sheet sets item flag bit 29 (`weight_computed`). Native readback oracles
  must expect this; it is not a failed flag restoration.
- Forbidding a component or a delivered item clears its job reservation (`in_job`, plus the
  job's item list). Unforbidding does not restore the reservation; Dump keeps it.
- Native item sheets close on the next redraw after the item is consumed. A building sheet closes
  when its building is demolished. In both cases the inactive sheet ID keeps the deleted
  identity.
- Clicking a co-located item alternative and then returning to a farm resets the farm sheet's tab
  to the current season.
- Native building type IDs map to mirror IDs with an offset after Construction's relocated enum
  slot (Construction 31 -> 55). Instrument 51, Bookcase 52, OfferingPlace 54 and Slab 46 keep their
  DF IDs. Holder and map routing depend on this mapping.

#### Behavior and ownership

- Specialized building bodies (depot, well, machinery, siege, nest/trap/hive, cage parent) are
  part of the shared building-header revision. A status change in the body retires an old edit
  receipt, and an unexpected post-action body change yields Unknown, never a success receipt or a
  retryable rejection.
- One native furniture-type list (`FURNITURE_TYPES` in `fortress_ui.gd`) drives holder admission,
  map entry and selection handoff, with mirror-to-native kind conversion in one helper. Duplicated
  lists previously sent new types to the generic inspector instead of the building panel.
- Cage parent and cage picker use separate state-machine instances and separate revision
  authorities (CageRequest operations 2/3 versus 0/1). Parent edits never invoke the native picker
  callback, whose broader detach path differs from the parent's inline unassignment. A zone ID must
  not stand in for cage authority even where animal row components are shared.
- Depot goods group membership comes from the bridge as ordered member item IDs. Godot must not
  reconstruct membership from group names or quantities.

- Map clicks that land on supported building tiles, including loose-item or terrain hits on those
  tiles, go to native tile selection. DF chooses the sheet and the alternatives; the ID of the
  rendered mesh that was hit is not trusted.
- Never call the native tile-selection routine (`1a0d60`) at runtime: it touches menu state,
  graphics and other panels. The bridge owns the projection (`tile_selection_native.h`) and
  reuses only the audited leaf predicates. Godot must not duplicate the grouping rules.
- Item observation and edits belong to the item itself, not to its former containing building.
  Holder and spatial-stockpile links are separate facts. The item-sheet owner uses
  `independent_item` requests, so an item moved out of a farm stays inspectable.
- Building-contents revisions cover the whole ordered list. A change to any other row
  invalidates an edit to the target row. Independent item revisions cover only that item's facts
  and links.
- `missing_building_id` reports a deletion only on an Ok read. Mutations never report deletion
  through it. A panel closes only when the missing identity matches the building it requested.
- The completed-building header transaction must not be extended to unfinished buildings. Their
  stage rules and postconditions differ, and `pending_building_native.h` owns them.
- Holder navigation uses the mirrored building type and completion state only to choose the
  panel. The panel's native provider then fetches fresh authority.

### Workshops, farms and Work orders

#### Limitations

- Native task buttons carry an uninitialized `job.item_type`. Constructor 8b1600 does not set it,
  but action 8c24cc copies it into the created job. Its gameplay effect is unaudited. All workshop
  descriptor and job-effect comparisons exclude this field.
- Workshop Tasks comparisons cover queue creation only. Worker execution, consumed inputs and
  finished products are unverified for every family.
- A controlled Dyer discovery exited DF while entering Tint cloth aqua. The cause is not isolated,
  so it is not a confirmed native bug.
- Tool workshops (type 24) are verified only through a retyped diagnostic building, not a real
  placed tool workshop.
- The Work orders Details image picker and the remaining Details families are incomplete. Workshop
  Details keeps a fixed width without a responsive observation.
- Work orders quantity typing accepts four characters. Global plus/minus reaches 32767.
- Workshop Connections wheel and thumb-drag scrolling and narrow multi-row layouts are unverified.
- Non-ASCII task search input is unverified against native SDL text delivery.
- Farm coverage for mixed footprints, season boundaries and every seed flag is not established.

#### Native DF facts

- The DFHack declaration of the work-order suggestion elements is wrong: native stores pointers
  (a9ce10/14ed50), not values. `work_order_conditions_native.h` uses its own layout.
- Never call native farm list builders 8b1bf0 (reads selected building 24e8078 and rewrites global
  crop/seed vectors 239a528/239a540) or the sheet path 1a1cb0. The plant season-flag reader
  aae1a0..aae2cb spans several PE unwind entries; reading only the first entry truncates two seasons.
- Native farm seed availability rejects seeds whose only flag is `in_building` (mask e98fb0 at
  1a5583). Missing seeds do not prevent planning a crop for a future season.
- At full current fertilization, the native immediate checkbox cancels pending FertilizeField jobs
  without resetting progress. Do not treat it as a settable progress bit.
- The Chair/Table item selectors c7fe08/c7fa6d pack quality, variant, wear and other facts into a
  cache key. The compositors ced0d0..ced78c and cfe230..cfe8ec use only the material class (low two
  bits) and solid color (bits 18..25). They populate graphics caches, so never call them at runtime.
- In Dyer tint ingredient menus, native `get_swatch_color` returns -1, so ingredient rows show text
  only, even though each job's specdata holds the target color.
- The semantic tint mixer gives up to 938 ingredient rows (copper). Sixty-nine tint targets and 45
  mix targets exceed 128 rows. Production recipe replies therefore allow 16384 entries over chunked
  replies, while Work orders keep their own 128 limit.
- The memorial priority predicate 13765f0 requires profession STANDARD/CHILD/BABY and a PET or
  PET_EXOTIC caste (via 1376500). DFHack `isAnimal` is not equivalent.

#### Behavior and ownership

- A native farm keeps its displayed crop order after a selection until the tab rebuilds.
  `farm_state.gd` keeps a local row order for the same reason.
- Workshop Priority treats any production error reply as Unknown and never retries. Legacy error
  replies cannot tell a pre-write rejection from an error after the worker was released.
- Workshop Connections blocks parent tab clicks and map selection while open (verified natively).
  DF3D keeps a modal input gate.

### Items and the creature sheet

#### Limitations

- The Expel view has no user-facing feedback for Reading, Rejected, Unknown or Unavailable: the
  body is blank. Local status wording has not been approved.
- Not covered by Expel acceptance: active-job and squad cleanup, later departure and arrival,
  army-controller lifecycle, thoughts for relatives who are not departing, ordering of multiple
  destination sites, long names, animated name colors and scrollbar hover pixels.
- Native Expel's preview is inlined in input handler `1aa060` (`1b0a75..1b10ed`). The DF3D
  readers cover the verified subset, but there is no single native preview API. Untested:
  historical figures with no local unit, multiple relatives, simultaneous family refusals and
  deeper chains of accompanying units.
- The unit header job/activity formatter (`138ffd0`, ordinary jobs through `d03170`/`d032b0`)
  is accepted only for idle, Drink, Rest, Sleep, on-break and Play Make Believe. Military, social
  and other job captions, and its full callee ownership audit, are pending.
- Item-sheet carrier evidence comes from paused controlled fixtures. Natural hauling, non-Box
  container types and natural cage or animal containment are unverified.
- Header text clipping is verified only at the 488-pixel panel width for ASCII. Other widths,
  non-ASCII boundaries and long unowned names need evidence.
- Creature-sheet variants not yet covered live include noncitizens, caged or contained units,
  missing history or soul, disguised identities, PET/PET_EXOTIC, land-holder title suffixes and
  animated or background name colors. Overview layout is accepted only at 1200x800.

**Knowledge detail formatters**

- Knowledge formatter source validation is partial. Tested event types, agreement artifact
  paths, coin artifacts, competition schedules and recursive masterpiece-lost/performance
  chains are validated before native formatting; other event types and nested item captions
  (container contents, other contained-unit graphs) are not.
- The unnamed-cage-artifact caption path changes the contained unit's cached body/nerve flags
  and the reference's cached index. DF3D has no owned contained-unit context
  for this path; it was only shown to preserve native cache effects for one tested case.
- Corpse captions are verified only for an intact dwarf corpse with valid parent indices;
  wounded, partial, custom-body and other-race corpses are unverified.

**Creature-sheet coverage gaps**

- Skills: long-caption clipping, music/dance subtitles and skill colors for races/castes other
  than the baseline dwarf sample are unverified.
- Health: verified against one specimen plus controlled clinical, History, Description and
  ghost cases; other clinical, curse and appearance variants are open.
- Labor pages (Work details, Workshops, Locations, Work animals): overflow and hover are
  unverified; Locations removal is verified only for the Performer role.

- Item description: seeds (type 53) and BOX are the only accepted item types. Other types stay
  gated because the general formatter has semantic side-effect branches (art-image, Slab).
  Populated magic was verified only with a test-owned ITEM_POWER source.
- Item holder: only the building-holder branch is accepted. Container and unit holders,
  absent/multiple/dangling refs, renamed holders and long-caption truncation are unaccepted.
- Item follow: DF3D settings allow window sizes below native's 912x552 minimum, and those layouts
  are unaccepted. Following an item as it moves in or out of a nested container is not
  established.
- Farm rename: entry accepts ASCII interface tokens; input of Unicode through the real window is
  unverified.
- Assignment pickers: holding a drag across a window resize has not been compared with native.
- Zone Rename has no native hover help.

#### Native DF facts

- Item sheet relations: `In` resolves CONTAINED_IN_ITEM (`153c06` to `cb15d0`), `With` resolves
  UNIT_HOLDER (`153c20` to `cb1640`), and `Owner: ` resolves UNIT_ITEMOWNER through
  `cb1640(item,16)` at `154878`. Owner is independent of the carrier. Precedence is building
  holder, then container, then unit. Owned by `building_item_native.h` and `item_owner_native.h`.
- Item header clipping at the 488-pixel panel: captions and owner names of 38 or more characters
  clip to 34 characters plus `...`. A job indicator lowers the limits to 35 and 31. When an owner
  exists, the item name moves up to the first row.
- Native Customize writes take effect while typing. A nickname write sets `unit.name.nickname`
  and the historical figure's nickname, but not the soul or identity names. A profession write
  sets `unit.custom_profession` only. The field limit is 30 DF bytes. DFHack
  `Units::setNickname` has extra effects and cannot replace this. Owned by
  `creature_header_native.h`.
- The unit camera's native follow survives closing the sheet and hidden terrain for a
  fortress-controlled citizen, and stops on manual panning. An inactive unit loses both follow
  and its sheet, and restoring it does not resume follow. Unit follow eligibility (`137bd50`)
  differs from the item follow policy and must not be replaced by it.
- Direct-entry Combat history (unit header Reports button) closes the unit sheet. Back returns to
  the map, not the sheet. Geometry: origin cell (6,8), width gridX-35, height gridY-14. Row
  capacity is floor((gridY-19)/3), which is 15 rows at 1200x800. Resize keeps the first visible
  report.
- Native Expel confirmation (`1b1825..1b1c26`) creates an army controller with a MOVE_TO_SITE goal
  and removes assignments. It sets visitor flags2 bit 23 and creates travel state. Plain Expel
  also records entity-expels-HF event 111 and Expelled thought 241. Send away records neither. It
  is not equivalent to setting a departure flag.
- Expel destination chooser: it appears before the affected-unit list only when at least one site
  is available, with a leading Expel sentinel (-1). The final button reads `Send away` for a site
  and `Expel` for the sentinel.

- Unnamed cage artifact caption `ca4420` resolves contained units through general-reference
  slot 0x20 and calls `1385b10` on the unit (`ca4586`). A cold read sets unit byte 0x114 from
  0x40 to 0x70 (calculated_nerves/calculated_bodyparts) and the contained reference's cached
  index at +0x0c from -1 to the resolved index. Evidence:
  `fixtures/building_management/native_farm.json` `cage_caption_reference`. Not recorded in code.
- Unnamed statue/figurine artifact captions select description `ca0b40`, which can run image
  initialization `cc84d0` and world-object handling `cc83e0`, and clears the item's
  from_worldgen flag at `ca0b74`. `cc83e0` does not delete the world-object record: it keeps
  it, inserts the item sub-ID into `altered_items` once (`b9e70` sorted unique insert), sets
  item.world_data_id to -1 and keeps world_data_subid; `10a990` creates and registers a
  record on a miss. Each cold description creates one art record. Evidence:
  `artifact_initialization_reference`.
- In the native Knowledge panel, changing the sheet's unit ID while Memories is active keeps
  the previous creature's recent-thought strings; Recent thoughts is populated when Overview
  is visited. Diagnostics must visit Overview before switching creatures.
- Native Skills rows show no hover instruction or XP tooltip (fixture `row_hover_reference`).
- Owning files for the remaining reverse-engineered creature-sheet facts, which the code
  already records: `creature_labor_native.h` (eligibility predicates, Labor collectors,
  workshop/location/animal edits and navigation), `work_detail_native.h` (membership and mode
  handlers), `creature_relations_native.h`, `creature_groups_native.h`,
  `creature_thoughts_native.h`, `creature_military_native.h`, `creature_squad_native.h`,
  `creature_office_native.h` (Rooms), `creature_skills_native.h`, `skills_caption_native.h`,
  `creature_health_pages_native.h`, `dance_detail_native.h` (coin, competition, agreement,
  identity -2 sentinel and recursive-event guards), `item_corpse_native.h` (corpse caption,
  fortress-mode precondition, body predicate `70be40`) and `creature_health_layout.gd`
  (native `858550` wrapping and `[P]` indentation).

- Rename input: native `8bb3eb..8bb4ae` assigns the draft straight to `building.name`. Its helpers
  `c396d0` and `c39700` clear global text bytes, call `SDL_StartTextInput`, write the global
  text-input-active flag and read global right-click state. Never call them, even with owned
  inputs. Recorded in `native_farm.json` `rename_input_reference` and `bridge/plugin/farm_transaction.h`.
- Item follow framing: in DF mode the follow target sits at half the integer tile count (partial
  edge tiles count) minus the whole-tile offset of the 46-column interface. Native follow loops
  `35e8b2` and `8b6c14`. Implemented in `orbit_camera.gd` `native_follow_anchor`, with no native
  citation there.
- DF clamps the client window to at least 912x552 (114x46 UI cells), even when 640x480 is
  requested.
- Native lower farm-sheet divider (`17f5f2..17f619`, bounds from `15143d..151451`) draws only when
  the viewport has at least 52 grid rows (624 px). It is absent at 600 px.
- Picker resize: native keeps the first row and the cursor when resizing, even when shrinking
  hides the cursor. Widening a tail page leaves blank space. Page size counts the rows that
  remain. Recorded in `native_zone_assignment.json` `picker_resize_scroll_reference`.
- Native zone paint help stays anchored at the bottom of the screen, even though the controls sit
  in the left panel. Accept/Cancel and the probed horizontal options show no main-interface help.

#### Behavior and ownership

- The unit header follows a different rule from ordinary queued actions. Closing the sheet or
  Customize drains explicitly typed name text through the service-owned session, as native keeps
  a typed name on close. Ordinary queued actions that are not session typing are cancelled on
  close. The chest rename session (`farm_rename_session` in building-header mode) behaves the same
  way.
- Generic inspector scroll containers save their offset under the tab that created them. Saving
  under the newly selected tab erased the Items offset.
- The shared unit picture frame and native panel helpers cache assembled resources on the asset
  owner, keyed by source texture identity. Callers receive duplicated styles. This avoids GPU
  readbacks on repeated inspector redraws.
- Unit follow and item follow are owned by the fortress UI, independently of the sheets, and are
  mutually exclusive. Manual camera navigation or walk mode stops both. `CreatureLocate` must not
  apply the header editor's hidden-terrain guard, which would wrongly reject controlled units.
- `UNIT_SHEET_REPORTS` is the hover enum. The installed button artwork is
  `UNIT_SHEET_VIEW_REPORTS`.

**Native side effects in owned formatters**

- Owned formatter inputs do not mean every transitive native effect is rolled back. Native
  semantic effects that native itself performs on a read (statue/figurine art initialization
  and worldgen-marker retirement, as in the BOX item provider) are preserved. Lookup caches
  that would otherwise be written on live records are isolated: the unit historical-figure
  cache at unit+0x1274 (written by `b530b0`) is supplied on a copied unit, and the
  historical-material cache is swapped for a private copy by
  `KnowledgeMaterialCacheRestore`, whose nested guards restore the enclosing copy.
- The Knowledge read handler rebuilds the unit's Knowledge list on owned scratch and requires
  the requested kind and entry to be members before formatting. It never trusts the client's
  row list or native sheet selection.

**Creature-sheet navigation state (mirrors native)**

- Skills subtabs share one scroll value; a shorter list clamps the displayed start without
  overwriting it. Entering the Skills tab resets to Labor at the top.
- Health subtabs share one scroll position; a page without overflow draws from its start but
  keeps the shared value. Entering Health resets to Status at row zero. Closing the inspector
  resets local sheet state, including reopening the same creature.
- Knowledge: Escape cancels a pending detail request, then returns from detail to the list,
  then closes the panel. List and detail keep independent scroll positions. Changing Skills
  subtab clears the detail; clicking the already selected Knowledge subtab keeps it. Leaving
  Skills retires the request. Pending or rejected reads leave the list visible without status
  text.

- Item inspection revisions are read after native title, weight and description formatting.
  Native lazy weight computation changes the contents revision, so a revision taken before
  formatting would make the next edit stale at once. The weight cache fill is intended native
  behavior, not an optimistic edit.
- The item sheet (`item_sheet_state.gd`) has its own snapshot with no original-building identity.
  A confirmed edit adopts the fresh snapshot from the typed receipt as a whole. It never splices
  changed flags into old descriptive data.
- `item_follow.gd` owns following separately from the sheet. Closing the sheet keeps following
  active. A repeated camera click, manual pan, explicit focus, elevation navigation, entering Walk
  or a rejected position stops it. Item follow and creature follow exclude each other. Framing is
  redone after viewport, UI scale, projection, orientation or zoom changes, even when the item
  has not moved.
- Farm rename: the bridge checks the `DF2UTF(UTF2DF(name))` roundtrip and enforces DF's 30-byte
  limit (90-byte UTF-8 transport ceiling). Stockpile and zone names keep a 20-byte limit. A sheet
  that is closing must finish `farm_rename_session.gd` and retire only its own observer. It must
  not cancel the session through the farm controller's `close`.
- Tomb: the bridge refuses burial-permission changes while `assigned_unit_id` is not -1, and
  refuses owner reads and reassignment when the assigned owner is inactive. The owner-inactive
  flag is part of the Tomb revision.
- Location access scaffolds own their own Details model. They must not create a second set of
  readers on the mounted editor's model.

### Residents and creature lists

#### Limitations

- Species knowledge artwork supports original tiles and template-free single-cell layered
  recipes only; complex layer conditions, palette/material processing, offsets and templates
  return an explicit fallback with no artwork. Generated or modded raws are unqualified.
- Residents activity descriptions are verified for the observed families only; other event
  families, long/linked text and alternate widths are unverified.
- Edited Residents jobs are verified for immediate paused field effects only: simulation
  execution, repeated edits, and jobs with several independently selectable inputs are
  unverified (one material input of a two-input encrusting job is verified).
- Specialization toggles can make native labor recalculation cancel an incompatible
  equipment-pickup job; that effect is unverified.
- Pets Slaughterability sorting is unverified above 32 entries (the native merge path) and
  after an edit.
- Artwork drafts: manager-owner resize, description scrolling beyond four lines, widths above
  256 transport columns, and intransitive or index-shifting relationship cases are unverified.
- Residents row Ctrl+c/Ctrl+v/Ctrl+z shortcuts dispatch, but their native keyboard effects are
  unverified; happiness tier 6 and mood-override cases are unverified.

#### Native DF facts

- `creatures.current_mode` stays 0 when switching Creatures tabs; it is not authoritative tab
  state. The captured 340-entry candidate vectors are unfiltered and inactive-tab storage is not
  membership evidence; only the selected tab's active rows are.
- Offscreen Creatures rows keep active flags and reuse offscreen rectangles; oracles must
  restrict to visible rows (widget flag 2 or the scroll container's visible range).
- Pet action buttons have `tooltip_type=-1`; help comes from callbacks selecting help IDs.
  Displayed `main.current_hover` IDs are 247/249/250/251/270/271, not the callbacks' immediate
  IDs 590..595 (mapping in `native_pet_help.gd`).
- Native War/Hunting toggled off can leave a `training_assignment` in place; only the trainer
  picker's None removes the whole assignment, including training flags.
- Work-detail enums place Siege Operators at 374, before custom details 375..382, unlike the
  semantic type order (jump table 1429e9c).
- Native creates the Residents Specialization button without ordinary-labor eligibility
  filtering and permits toggles for adults, children and babies; the CitizenWorkScope policy
  adds restrictions and is not Residents parity.
- On the native activity-description page, Close returns to the same sorted roster; Escape
  closes the whole Info screen. In the job artwork editor, Escape at the root leaves it open and
  right-click closes it without changing the job. Improvement-picker Image entry uses artwork
  context 2; a direct job Image option uses context 1.

#### Behavior and ownership

- Creature list identities are typed `(kind,id)` pairs because Pets/Livestock and Other include
  item-backed creatures (PET and VERMIN items). Locally, nonnegative row keys are unit IDs and
  negative keys encode item IDs as `-id-1`; native requests always carry the explicit pair.
  Item sheet handoff opens the item owner; Dead rows with `can_inspect=false` have no sheet or
  Recenter target.
- Recenter uses the row's raw position snapshot (signed, including invalid sentinels for
  contained creatures); the creature-sheet button resolves the holder position through
  CreatureSheetLocate. CreatureLocate (Follow) adds inactive/visibility filters and must not be
  substituted for either.
- The roster view is shared with Work Details, which owns a different state. Sibling cursor
  navigation and out-of-frame pet hit-testing are limited to `residents_state.gd` instances;
  Work Details must not read creature-only `tab` data.
- Species knowledge column widths come from protocol-supplied maximum name and caption lengths
  over the complete list revision, not from the loaded page, because native columns are
  content-sized.

### Labor: Work Details, Standing orders, Kitchen, Stone use

#### Limitations

- Live publication-fault injection (a failure after a write has started) has not been exercised
  for Kitchen, Stone use, Chores, Hunter ammunition, Standing orders or most Work Details writes.
  Only the rename SafeCall fault path is verified live.
- Stone use: full disconnect/reconnect, load and session transitions through the main scene, and
  live deferred-rename handoff are not verified end to end. Downstream job scheduling after a
  restriction change has not been compared with native.
- Labor lifecycle recovery does not cover save/load, a replacement DF process, or mutations that
  are still pending when the transport drops.
- Kitchen: posted `WM_MOUSEWHEEL` delivery, IME and paste input, and scrollbar dragging at sizes
  other than the default are unverified. Food artwork is verified only for the materials that
  were captured.
- Kitchen job effects are verified only for the immediate fields: job existence, flags and item
  count, worker release, and ingredient reservation. Later simulation processing and alternate
  reagents have not been compared.
- Hunter ammunition: choosing a type while an amount draft is suspended is unverified. Delete's
  handling of items that no longer exist is traced statically but has not been exercised.
- Chores: intermediate drag positions, equipment and profession side effects, and changing roster
  membership are unverified.
- Work Details: physical Shift delivery to native DF is unverified (posted Shift never set the
  modifier bit). Numeric 4/6 aliases while editing are not established. Not every sort-direction
  combination has been checked for page retention. The full panel is not pixel-identical: reverse
  Name differs in the animated name column.

#### Native DF facts

- DFHack's `Kitchen.cpp` edits the five Kitchen exclusion vectors directly and never calls the
  native toggle, so it skips the native job and reagent handling. Do not use it as the behavioral
  oracle; native toggle `ac8410` is the reference (pinned in `bridge/plugin/kitchen_native.h`).
- Native routines, offsets and code hashes for Stone use, Kitchen, Chores, Hunter ammunition,
  Standing orders and Work Details live in the matching `bridge/plugin/*_native.h` headers and in
  `fixtures/production/native_{stone_use,kitchen,standing_orders,work_details}.json`. That
  includes the Shift/Ctrl sort-modifier byte at global `238d0b8`, which is set by the SDL handler
  `8eba80` (see `native_kitchen.json` `modifier_sort_reference.input_mapping`).

#### Behavior and ownership

**Labor tab handoffs**

- When the user moves between Work Details, Standing orders, Chores, Kitchen and Stone use,
  local navigation survives. That covers the Kitchen query, sort priorities and cursor; Stone use
  category positions; the Standing orders category; the Work Details selected detail, sort
  priorities, query, roster offset, settings page and offset; and the Kitchen and Chores list
  offsets. Rows, receipts and pending callbacks are retired on departure, and returning always
  issues a fresh native read. Ordinary close and session reset clear the retained navigation.
- A pending mutation blocks tab handoff. If the user clicks while renaming a work detail, the
  click is held as a semantic target, then dispatched after the rename finishes and refreshes.
- The Work Details view clamps its settings offset only against freshly accepted settings, never
  while the catalog receipt is empty during a reload. Clamping against the empty receipt reset the
  retained page.
- On transport recovery, Kitchen, Stone use and Hunter ammunition close and clear their authority
  and stay closed. The user must reopen them explicitly. Hunter's local amount draft is also
  cleared.
- The Work Details rename session is parented to the action service, so text that has already
  been typed still drains after Escape or after the owner is removed.
- The Standing orders Other page's hunter-ammunition button opens a child ammunition owner and
  closes Standing orders. Confirm releases the ammunition owner without reopening Standing orders.

**Input choices taken from native**

- Kitchen and Stone use disable the shared scrollbar's extra wheel handling. Installed wheel
  bindings map to CONTEXT_SCROLL commands, and those commands do not move either native list.
- The Kitchen search box accepts ASCII only, up to 26 bytes. The native box ignores non-ASCII
  character input and filters on the lowercased text while showing the uppercase text that was
  typed.

### Justice, Objects and Nobles

#### Limitations

**Justice**
- Pardon is not implemented. The installed DFHack `justice` script edits `prison_counter`
  directly and does not establish native Pardon semantics.
- Minimum-width Convicts retains three text-edge pixels differing by 3-9 gray levels where crime
  text overlaps row artwork (`roster_resize_reference`); full pixel identity is not claimed.
- Unaccepted: Guard roster overflow; Convicts alternate sorts and long or multiple-crime
  wrapping; Intelligence chart dragging, edge-rasterization patterns beyond the recorded charts,
  report-roster overflow and resized report scrolling; physical Windows wheel and keyboard
  delivery (only interface-key and engine input are verified); numeric/keypad aliases in pickers
  and rosters.
- Interrogation is verified for ordinary figures, a controlled assumed identity and hfid -1;
  naturally disguised visitors, nonnegative dangling figure IDs, missing creatures and
  interviews that progressed through simulation frames are unverified.
- Intelligence Actors: missing historical figures, nameless resolved identities, impersonation
  and equal-name ties are unverified.

**Objects**
- Unverified: longer-list intermediate scroll positions, keyboard paging, hover on scrolled rows,
  nested item holders, office titles other than Manager in Symbols, and save/world replacement.

**Nobles and administrators**
- Unverified: timeout-only late receipts, world-epoch replacement during symbol continuation,
  military-conflict branches beyond the recorded NEW-office case, active manager/bookkeeper job
  cancellation, traveling holders, land titles, long squad-caption truncation, Export/Guild
  mandate urgency boundaries, and the procedural greaves artwork case.
- Pending and Unknown edits have no visible status copy; native has none to copy.
- Suspected but unconfirmed native defect: furniture help gates every "Needs" caption on the
  chest requirement (`429322`/`42952f`/`429724`, noted in `bridge/plugin/nobles_native.h`).
  Not reproduced with divergent furniture requirements; DF3D preserves the gate.

#### Native DF facts

- `justice_interfacest.current_mode` stays 0 while the Justice widget tab changes 0-5; it is
  not an authority for the current native tab.
- Justice Interrogate/Convict buttons (`486d70`/`486b60`, tail-calling `474210`/`474a70`) and
  case-detail builder `472ac0` are UI closures with weak widget ownership, not semantic APIs;
  never invoke them from the bridge.
- A native Convict row click convicts immediately with no confirmation dialog.
- Native Justice resets query, sort and cursor when the panel fully closes; it retains them
  across tab changes. Native SELECT (Enter) in Guard/Convicts does not open the creature sheet.
- Interrogate checkbox toggles keep the current native row order; a scheduled unit moves first
  only after a search, sort or reopen rebuilds the list.
- Native guard roster cache (guardvals) keeps a stale entry after all roles are removed, but the
  displayed roster is empty; it is not a runtime input.
- Nobles symbol picker: toggling only changes the picker's staged index; both Back and Done apply
  the symbol draft on dismissal. Back must not be implemented as discarding the draft.
- Selecting an ordinary (non-artifact) item as a symbol makes native apply routine `4227b0` stop
  at that item; the global update elevates it to an artifact, generates its name, opens the name
  creator ("Name the symbol"), then resumes. The current symbol is assigned while its name editor
  is open, and the next ordinary item waits for the editor to close. Never call the global update
  or name-editor opener; `nobles_symbols_mutation_native.h` owns the continuation.

#### Behavior and ownership

- Nobles header navigation waits for the appointment draft's Applied receipt before forwarding
  the destination; Unknown or Rejected keeps Nobles open and never opens the destination. The
  completed handoff carries a synchronous completion scope, the only path allowed to navigate
  from an inactive Nobles owner. Header navigation discards only unsubmitted symbol checkboxes.
- Escape may dismiss Nobles while an appointment, accounting, symbol or name edit has an Unknown
  outcome (maintainer-approved). Closing clears local state and any pending destination; the
  action service retains the sent work, and symbol close queues only owner retirement.
- Symbol continuation steps are bound to one client, world epoch, original appointment draft and
  opaque step token; another client receives Stale/Rejected. Replaying an earlier continuation
  returns Stale.
- Intelligence publishes the graph only after all four streams (Actors, Organizations, Plots,
  Nodes) load under one receipt and organization node ranges verify; changed receipts are
  rejected without replay. The empty-Intelligence explanation appears only when both report and
  graph reads are Ready and all rosters are empty; pending or failed reads cannot establish
  absence.
- Returning to Justice through an information header retains the selected Justice tab and
  fetches fresh data; explicit close, session change and host reset discard that intent.

### Places, Tasks and Stocks

#### Limitations

- Places: scrollbar track/drag input is unverified, as are pixel parity at other sizes and the
  absent-owner and multiple-squad subtitle branches. Neither siege lane proves that firing jobs
  scheduled naturally on completed engines are cancelled or that worker/item cleanup happens. Both
  lanes used jobs linked through DFHack.
- Tasks: full Details subpage and overflow pixel parity is unverified, as is Repeat hover help.
  Native showed no Repeat help in the captured sample. Cancellation of a partly built workshop is
  verified only up to the queued DestroyBuilding job, not its later completion.
- Nobles symbols: foreign-client, disconnect, epoch-change and unknown-outcome faults are
  unverified. So are intermediate scrollbar-drag position parity and cross-office or
  cross-civilization claims.
- Stocks: physical mouse-wheel delivery, non-ASCII filter casing, long-query clipping,
  large-inventory performance and live failure of an oversized mutation reply are unverified.
- Item sheets: many families exist in the dispatch tables but had no live sample. These include
  VERMIN, eggs, prepared fish, plant growths, meat, cheese, globs, windows, animal traps, scepters,
  siege ammo, trap components and several mechanical parts. Their behavior rests on static
  native-code evidence only. Custom skin overlays with partial alpha are not covered.

#### Native DF facts

- Coin descriptions (`5beeb0`, history via `b957b0`) read `d_init.feature.flags` bit 15,
  SHOW_ALL_HISTORY_IN_DWARF_MODE, at `5bf7c1`/`5bf86d`. When it applies, they record discovery
  effects in history records and the known-art ledger. DF3D keeps these native effects. The code
  pins these routines but does not explain the setting.
- Statue/figurine descriptions (`cc84d0` -> `cc83e0`) change persistent creation-zone records.
  They are not read-only. `bridge/plugin/building_item_native.h` owns this knowledge.

#### Behavior and ownership

- Stocks replies can exceed the 512 KiB management mailbox in more than one way. Group membership
  and group metadata can each exceed it on their own, for example 131072 members in one group or
  10000 single-member groups. Paging only the visible item rows therefore cannot bound replies.
  Oversized validated replies are captured as immutable bytes and served in 256 KiB pages, within
  a 64 MiB retained budget (`schema/cpp/stocks_reply_pages.h`). Continuations read only the captured
  bytes and never native menus. The client exposes no partial inventory. If an edit receipt is
  lost during paging, the outcome is Unknown and the edit is not replayed.
- Paged management reads (Places, Tasks, Nobles, Stocks) revise on ordered membership only, so
  changed captions or artwork do not stale a continuation. Tasks edit revisions also exclude
  artwork and animation phase. A stale page restarts once from offset 0. Repeated staleness waits
  for an explicit refresh.
- Stocks search sends every keystroke in order rather than coalescing them. Each native keystroke
  can change the selected category, so the final selection depends on the history. The Nobles
  symbol name editor does coalesce its word-list queries, because those reads are read-only and
  their order does not matter.

### Locations and animals

#### Limitations

- Location quantity entry: modified keys and clipboard input are unverified.
- Religious staff: live fault injection inside a native transaction is not done (only controlled
  callback faults). Removal has controlled-test coverage only for a disconnect between a completed
  receipt read and the queued mutation. Personality-threshold and pre-existing-plot
  deduplication branches of espionage assignment are unverified.
- Recognition: empty-deity and title-word fallback variants are unverified; oversized
  continuing-agreement lists have no live coverage; lifecycle combinations for the first, empty
  and new-template branches are untested; held-button behaviour has no native reference.
- Staff specialization: eligibility coverage beyond the captured priest/performer cases is
  incomplete.
- Staff indicators: the supported install has no custom furnace raw, so custom-furnace art is
  outside installed-art coverage.
- Name editor: IME, clipboard and non-ASCII editing, OS-delivered wheel messages, short-list drag
  geometry, timed tooltips, nickname-policy variants and automatic interface scaling are
  unverified.
- Petition tracker: popup visual parity is established against cells and installed art, not an
  OS screenshot; arbitrary long location names are untested.
- Squad picker: native tooltip screenshot parity is unverified; a deleted squad identity is
  untested.
- Animal picker: item-portrait missing-art fallback and selected-item capture are open; item text
  variants (named, quality, decorated) are uncovered; VERMIN item colour shares the PET routine
  but has no separate live sample.

#### Native DF facts

- The staff work-detail indicator (renderer `3b8d13`) searches each detail's explicit
  `assigned_units` without testing the detail mode, so an EverybodyDoesThis detail still shows an
  indicator for explicitly listed workers. `location_staff_native.cpp` follows this.
- Installed `data/init/interface.txt` maps mouse wheel and Shift-wheel to `CONTEXT_SCROLL` inputs
  (keys 21..24 in `140f2b0`), not `STANDARDSCROLL`; over the name-editor word list they move 1 and
  15 rows and do nothing over the component controls or outside the panel.
- Clearing a squad's last room-use bit leaves a zero-valued zone-side record but removes the
  squad-side room record; a never-assigned zone has no zone-side record at all.
- Squad picker map boundary is native: clicks on the exposed map while the squad picker is open
  keep the picker and its parent zone (fixture `native_zone_squads.json.lifecycle_reference`).
- Native petition-tracker visibility: Squads and Create Work Order replace the list; Info pages
  (Residents, Stocks, Work Orders), Stockpiles, Zones and Construction keep the list but suppress
  the popup; Dig designation suppresses neither; Reports covers the popup region. The popup appears
  on the first frame inside a row, with no instruction-tooltip delay. Field mappings are in
  `native_petition_tracker.json` (`tracker_visibility_reference`, `tracker_panel_reference`,
  `tracker_mode_reference`).

#### Behavior and ownership

**Location Details quantities**

- Set, Increase and Decrease stay distinct intents so partial raw values keep their remainder
  (steps can cross a bound by less than one unit, as native does).
- The quantity workflow coalesces only consecutive unsent Sets for the same field; every other
  intent waits for a confirmed prior response. Closing Details hides input immediately but keeps
  the quantity owner until its ordered requests settle; reopening waits for that drain, and late
  callbacks cannot target a newly selected location. Rejected, stale or unknown outcomes discard
  dependent drafts without replay.

**Staff, recognition and naming**

- Godot must not infer staff assignment membership from specialization flags or the row's
  location role; the bridge provider returns ordered semantic facts.
- Godot must not infer recognition eligibility from location value, localized position names or
  staff rows. Opening Details recomputes temple tier natively, so a reopened temple can show tier
  guidance after promotion; completion is shown by the absence of the action.
- Occupied native religious rows never open an assignment picker; replacement only arises when a
  target becomes occupied while a vacant-row picker is open. DF3D adds no direct replacement
  control.
- Name-editor filter input is limited to ten bytes of ASCII letters and space; empty-list Random is
  a local no-op. The 4096-byte transport bound is a storage limit, not a UI rule.
- Scrollbar art sources differ by picker: religious, owner and animal pickers use
  `data/art/scrollbar.png`; the squad picker uses the interface-graphics scrollbar.

**Petition tracker**

- The tracker list and popup views are `MOUSE_FILTER_IGNORE` on purpose: native passes clicks on
  the heading, blank rows, separators and border through to the map (`tracker_click_reference`).
  The HUD arbitrates hover prose only and owns its own visibility state; native panel fields are
  never runtime inputs.

**Staff and unit appearance (additional)**

- Native staff assignment changes unit profession and history (a `CHANGE_HF_JOB` event sourced
  from `hf.info.skills.profession`). For hospitals it also changes medical labors. Removal does
  not roll these back. Source: `fixtures/areas/native_location_staff_assignment.json`.
- Toggling `recognized` in native DF does not change the religion's current priest or high-priest
  prompt, so recognition actions cannot be derived from that flag alone.
- Recognition settles every step's compatibility gate, and every check that needs no random
  draw, before it concludes the petition or applies thoughts; a refusal there changes nothing.
  The effects then run in native order. What can still fail after the petition is concluded
  depends on the draws themselves (the chosen deity's colour lists, the generated name word) or
  on native lookups (the site link, the location profile, staff preparation), and is reported as
  an unknown outcome.
- Location value, DFHack profession-caption corrections and unit-appearance rules (forbidden-item
  clauses, dye mode, lazy raw-template expansion) are owned by `location_value_native.h`,
  `location_staff_native.cpp`, `appearance.cpp` and `appearance_template_native.h`.

- Unit appearance: corpse random parts and aging, arbitrary templates and runtime dye-preference
  changes are unverified. The native template-expander call refuses unmatched executables.

### Zones and stockpiles

#### Limitations

- Stockpile and zone renaming and stockpile search have no coverage for OS clipboard paste, IME
  composition or physical keyboard layouts. Windows WM_CHAR delivery and viewer text events are
  covered.
- Multi rejection of a room open to the map edge has only static native evidence (`0x3562ee..
  0x35633b`) and a core regression. No controlled UI capture exists.
- Initial Archery Range direction is verified for one target only. Multiple targets, targets on
  other levels and irregular masks are not covered.
- Zone removal's in-update retirement branch has only static coverage. The controlled link
  fixtures do not create a reciprocal site-building inhabitant record.
- Zone Active-toggle verification used zones with empty contained-building lists. Gameplay with
  populated targets is not claimed.
- Stockpile settings at 640x480 are below DF's observed minimum window. At sizes where the HUD is
  larger than the fitted panel, glyph scales differ from native, so layout matches geometry but
  not whole-screen pixels.
- Evidence of native held-arrow behavior covers about 2.2 seconds of held input, enough to show
  there is no repeat. Arbitrary hold durations and OS event delivery are not covered.
- The owner color resolver and item-type formatter have only static review of invalid
  raw/material fallbacks. The owner name-color reader rejects Adventure mode.

#### Native DF facts

Most native routines for zones and stockpiles are pinned and fingerprinted in `bridge/plugin/zone_native.cpp`,
`stockpile_native.cpp`, `room_discovery_native.cpp`, `room_mutation_native.cpp` and
`location_staff_order_native.h`, and their provenance is in `fixtures/areas/native_zone_*.json`
and `native_stockpile_*.json`. The behavioral facts below are not obvious from the hashes.

- Native zone repaint, removal and Multi creation recompute overlap through shared path-cost and
  search-generation storage (outer routine `0xac8490`, removeUses `0x5874f0` at `0x58752a`,
  generic removal `0x587d80`). DF3D never calls these routines for zones. It uses the read-only
  tile predicate `0x14adea0(false,0)` with an owned overlap map.
- Native zone membership tests each building's x1/y1 against the zone extents. DFHack's old
  helper used the building center.
- Native Multi Undo removes each history entry without a final overlap refresh. Multi creation
  turns Bedroom into Dormitory after categorization when the contained furniture includes at least
  two beds. Discovery ignores hidden designations and enqueues furniture seeds before eligibility,
  so a wall or liquid seed still expands (completing on a wall seed changes tile 430 to 427).
- Native owner assignment `0x557a60` on Tomb clears the first prior owned tomb and sets both burial
  restriction bits. Clearing also sets them. Tomb has no Remove assignment row (`0x3a7c70`).
  An already unassigned room still accepts clear.
- An open owner picker keeps its row order and membership while refreshing displayed names. A
  renamed row stays at its ordinal, and a filtered row stays even when it no longer matches.
- Native stockpile links allow one direction per pair. Choosing the opposite direction replaces
  both reciprocal links. The link list shows vectors in reverse struct order (workshop take,
  workshop give, pile take, pile give), each in native ID order.
- Erasing stockpile cells ignores placement eligibility, including hidden cells. Additions trim
  wall, hidden, occupied and open-space cells, and rejected cells do not extend bounds. Water
  depths 1/2/7 and magma depth 1 are eligible. Creation writes the pile designation before
  completion; without it later paint transfers cannot recognize the new pile.
- Native parent categories sort again after building their default leaf, so rows with identical
  captions (Meat, Ammo, Armor, Leather, Weapons) can differ in identity order between category
  opening and explicit leaf selection. Requests carry `category_opening` for this reason.
- Global stockpile All calls `0x30dde0` with mode 19 directly, keeping existing Refuse/Corpses
  settings. It must not use the clear-then-initialize preset path. Coins, Corpses and Wood have no
  native middle-column header buttons. Legacy mode 109 (`Additional options`) is absent from the
  root catalog despite having renderer code.

#### Behavior and ownership

- Owner candidate lists retain only ordering and filter facts. Each returned page obtains fresh
  native display text, color and appearance. A read lease of 2,400 simulation ticks keeps native
  order and membership while the picker is open. The viewer refreshes up to 18 visible rows once
  per second and holds portrait recipes for a 36-row window.
- The owner filter sends raw query bytes (`query_bytes`, at most 33) and never normalizes in the
  viewer. The bridge applies the native normalizer `0x52cee0`, and replies must echo the exact
  bytes.
- Any failure after entering native zone or stockpile creation or owner assignment is an unknown
  outcome. DF has already registered the object and assignment may transfer a tomb, so DF3D
  never deletes or replays to roll back.
- Stockpile search input policy (letters, space, uppercase, 76 characters, from caller `0x8bb191`)
  is owned by the viewer because the native text wrappers `0xc396d0` and `0xc39700` touch global
  input state and SDL. Rename uses a 20-byte cap and stores UTF-8 verbatim. Settings captions are
  shown exactly as the native row builder produces them, with no extra Unicode recasing.
- Stockpile container limits use the observed native bound `AreaInfo.storage_limit` (occupied tile
  count). The viewer never derives it from geometry, and an unknown bound disables editing.

### Construction

`bridge/plugin/construction.lua` refers here for current construction limitations. Native
evidence is in `fixtures/construction`.

#### Limitations

- Arbitrary modded recipes and unsupported DF builds fail closed. Custom recipes other than the
  installed `SCREW_PRESS` and `SOAP_MAKER` have no material-ordering service and stay unavailable;
  custom Furnace input exists only as a diagnostic with no native picker acceptance.
- Construction acceptance covers creation and natural completion only. Machine power, minecart
  stopping/dumping, trap activation, pressure-plate and lever linking, bridge raising, siege firing,
  workshop production and magma-supplied operation are not verified by construction tests.
- Natural-completion records cover every one of the 93 supported catalog entries, but as
  representative workflows, not every stock, terrain, footprint or mixed-footprint combination.
- Small panel frame and spacing differences from native remain (square frame, refusal baseline
  about 12 pixels higher than the native rounded panel; minor build-menu anchor and compact-ancestor
  width differences). Native sprite pixel parity for completed buildings is not established.
- Mixed queued/new multi-level stair selections have no native material-order evidence; queued
  replacement is verified only for matching-stair and Floor/Wall/Ramp/Fortification/Track cases.

- Material picker opening still costs one long frame (27-30 ms measured with 1,163 items in 30
  groups, about 21 ms after the receipt-header change); there is no 16.7 ms frame guarantee.

**Unexplained live-harness failures (evidence gaps, causes unknown)**

- Intermittent unexpected pauses during construction lanes: an Animal Trap run that created its
  job but stayed paused (`build/animal-trap-main-20261023-004009`), a hidden-target run where DF
  re-paused at frame 1, a Track viewer attempt that timed out paused after diagnostic unpause, and
  an RC5 optimized run that timed out waiting for automatic resume
  (`build/construction-material-profile-20261003-120158`). Later passes use explicit public Play
  and do not establish a cause or a fix.
- `build/construction-hitch-final-20261004-021204` failed a four-click placement assertion without
  per-click records; `build/removal-live-20261004-134433` timed out in the construction setup's
  stress reopen loop. Neither cause is known.

- Non-Track construction families keep a 16-selection material group limit
  (`construction_draft.gd`); native Track evidence shows Closest can consume 17 groups, so the
  limit for other families is unverified against native.
- Track material picker: artifact/improved items (kept individual by the native trace),
  non-ASCII material names and stack consumption on placement have no live evidence.
- Completed Track art: carved colouring is verified for one geology; constructed ramps for two
  materials with lone or single-cardinal support. Cleanup of the native planned layer after
  ordinary (not `build-now`) completion has no evidence.
- Track eligibility: natural hidden, tree and hazard terrain, all building families as
  obstructions, and edge job effects other than the west edge are unverified.

- Natural powered-machine lifecycle is not accepted: no naturally completed Windmill has produced
  power at the tested sites, and powered Roller/Water Wheel animation is verified only on synthetic
  completed machinery over natural river flow.
- In synthetic Gear/Roller setups, disengaging a gear splits the machine and reengaging does not
  merge it back; whether the setup omitted native completion initialization is unresolved. No
  runtime logic depends on this observation.
- Minecart operation, player lever jobs, trap triggering, siege firing/ammunition and Well
  bucket-lowering animation have no rendering or effect acceptance.
- Open-door and wear/damage rendering of Doors/Hatches is unverified.
- Multiple-item artwork precedence for Water Wheels and Windmills is untested, as are Windmill
  orientation vectors outside -1..1 (published as paired unknowns).
- Full world pixel parity for installed beds is unproven (the reference capture is occluded).
- Handheld map-item Instruments use a legacy approximation because map-item streams lack instrument
  definition facts; placed-building Instruments use the native rules.

- No tested gear case selects the south-axle artwork token; it is not proven unused.

#### Native DF facts

- `buildreq::evaluate_buildability`'s tile validator (RVA `0xa81f40`) reads building type/subtype
  from the global buildreq even when the outer request is owned, so neither it nor its outer
  wrapper can be called at runtime; DF3D composes its leaf predicates instead
  (`bridge/plugin/construction_site_native.cpp` owns the addresses and fingerprints).
- The native quantity wrapper `0xaafd10` reads global Track route vectors in its Track branch, and
  its Bridge, AxleHorizontal and Rollers branches call lazy walkable-group reader `0x10afe0`, which
  can rebuild world walkability and change shared path costs. No restoration contract exists, so
  only the guarded RoadPaved branch is called natively; the other final quantities stay in the
  adapter.

- Opening the native material picker stops simulation frames without setting the explicit pause
  flag; cancelling resumes progression. `construction_pause_guard.gd` records the consequence.
- Native construction jobs can be suspended after admission with `Item blocking site` when stock
  sits on the construction tile; DF3D does not override this, and fixtures stage materials off the
  footprint.

- Track hover text says `Hidden, cannot build at this location` on hidden endpoints, but native
  placement with a hidden start or end still creates the jobs; hidden intermediate tiles are
  avoided. Do not turn the hover warning into a refusal (`worldmodel/src/track_path.cpp` owns
  the endpoint policy).
- The five-tile map-edge restriction found in a native building helper does not apply to Track:
  native previews reach all four boundaries and a west-edge placement creates jobs down to x 0.
- DFHack's `Maps::getWalkableGroup` returns uint16 and truncates raw groups (1000047 becomes
  17007); read `map_block.walkable` directly when comparing groups
  (`construction_material_candidate_enabled.lua` records this).
- While paused, native cancellation and completion change the building list without a tick, and a
  completed construction can remain listed at stage 1 of 1; `bridge/plugin/entities.cpp` compares
  the pointer sequence and pending stages for this reason.

Per-family construction artwork rules (stage alpha rounding, palette sources, directional and
machine-phase frame selection) are owned by `presentations/assets/src/entity_resolver.cpp`, with
native evidence and provenance in `fixtures/construction/*_rendering.json[.gz]`,
`machinery_directions.json`, `planned_machine_pixels.json`, `layout_stages.json` and
`bed_bedding.json`. Native routine addresses for Roller (`roller_rendering.json`), Pump and Track
Stop draw paths are recorded in those fixtures; bed appearance routines are in
`bridge/plugin/bed_appearance_native.cpp`. Facts not recorded there:

- Palette recoloring replaces the first 18 palette keys; when a palette key is duplicated, DF uses
  the first occurrence, not the last.
- Pump animation phase derives from a renderer scratch counter that copies `cur_year_tick % 10080`;
  because 10080 is divisible by 20, the semantic calendar tick (`Snapshot.calendar_year_tick`)
  gives the same phase for fortress rendering, and the scratch counter must not be read at runtime.
- Horizontal axles need native `is_vertical` even at 1x1; footprint dimensions are insufficient.
- Synthetic fixtures must set both construction stage and `flags.exists`; setting the stage alone
  leaves a building classified as in progress.
- DF's `setTriggerState` (the virtual call DFHack's instant lever action uses) moves a bridge over
  101 ticks; movement ticks draw the settled artwork for the current raised bit, so no intermediate
  bridge animation exists.

#### Behavior and ownership

- Every supported recipe's tile, support, connectivity and quantity decisions come from native
  predicates composed with owned inputs; there is no generic local terrain/liquid/occupancy
  fallback. A recipe without a verified native route refuses placement with no player-facing text.
  Unknown native answers fail closed, and Place rechecks every native stage before creating jobs.
- Material candidates for every material-bearing family (including Track and the two installed
  custom workshops) come from the owned native collector; missing, failed or malformed native
  results stop the operation instead of falling back to Lua item screening. Candidate admission,
  route-based group enablement, distance ordering, quantity and placement geometry are separate
  stages with separate owners. Material distances come from DF's native flood in
  `bridge/plugin/construction_material_native.cpp`.
- The native flood rewrites per-tile path costs in the map blocks it reaches. Each distance query
  therefore saves every allocated block's costs (about 1 KiB a block) and restores them
  afterwards, so its transient memory and copy time grow with the embark: roughly 60 MB at
  60,000 blocks and about 450 MB at the 460,000 blocks of a 16x16 embark 200 levels deep. There
  is no block-count limit. If the copy cannot be allocated the query refuses before the native
  call, with nothing changed and no player message (native DF has no such limit and no text for
  it). Large embarks have not been measured.
- Native quantity wrappers that borrow menu route data or have unrestored side effects are excluded;
  no build-menu-driven fallback exists.
- Approved departures in construction: fresh Track distances per intent, a stable first-preview
  Track route, persistent full-span stair errors, and correct lower artwork for five-to-ten raised
  spikes. Everything else follows native behavior.
- Construction placement receipts are bookkeeping only. Preview geometry contains only the active
  draft; confirmed buildings and jobs render from the DF-backed model, so old receipts cannot
  resurrect outlines of removed buildings.
- Removal follows native semantics: the mining toolbar's remove-constructions tool designates
  completed constructions through DFHack `Constructions::designateRemove`; the eraser cancels
  designations, including active `RemoveConstruction` jobs, and is not a bulk building demolition
  tool. Ordinary buildings are removed from the building sheet (`BUILDING_SHEET_REMOVE`, then
  `Slated for removal` / `Cancel removal`); explicit cancellation invokes native job cancellation.
  Removal state is selection-owned in the inspector (`building_removal.gd`), not in construction
  placement. Evidence: `fixtures/construction/removal.json`.
- The material pause guard can leave DF paused after a lost connection rather than issue an
  unowned resume.

- Connected Track runtime never reads native picker vectors, viewscreens, buildreq or cached path
  state; native captures of those are oracle inputs only. Material distances come from
  `bridge/plugin/construction_material_native.cpp`, which runs an owned search and restores the
  prior search scratch, generation and frontier. The `df3d material-distances-read`,
  `track-material-order-read` and `track-material-candidates-read` DFHack commands are read-only
  diagnostics over the same implementation; their tile-limit argument is legacy and does not bound
  the native search.
- Track Place runs fresh preflight and the native commit at one safe point; every attempted commit
  retires its cached selection, and confirmed partial or uncertain effects are reported as Partial
  or Unknown, never as zero effects.

- Building appearance consumes only semantic facts published by the bridge (stage, direction,
  first-component identity/material/solid color, contents counts, machine phase, trap state and
  similar). Native graphics caches, renderer scratch and menu state are never runtime inputs;
  diagnostic captures may read them as evidence only.
- `Building.construction_stage` carries the exact native `getBuildStage()` value separately from
  Planned/InProgress/Complete; never infer an exact stage from coarse InProgress.
- Construction-item materials pass through the world model's snapshot-local material remap; a new
  material field that skips this remap shows wrong colors after table reorderings.
- Planned-art alpha rounding is applied to cached source RGBA before mipmap generation, with white
  vertex tint, so native byte values survive filtering; it is not a shader alpha multiply.
- A resolution that legitimately draws zero tiles (raised retracting bridge, empty intermediate road
  stage, completed trap without a mechanism) is a successful result and must not trigger the
  classic glyph fallback.
- Machinery frame changes (Roller, Water Wheel, gear/axle, Windmill, Pump) update shared phase
  textures or a global shader uniform without rebuilding resident geometry. Shader modulo must be
  an explicit signed remainder because shader and native C++ semantics differ for negatives.

### Reports, alerts, minimap, Options and map hover

#### Limitations

- Semantic manual-save overwrite is not implemented. `native_options.gd` can display the native
  `SAVE_OVERWRITE` confirmation and Cancel returns to naming, but `native_options_session.gd`
  never submits an overwrite.
- Native manual overwrite evidence is incomplete:
  `fixtures/areas/native_save_effect.json`, `native_manual_overwrite_recovered_effect`, proves the
  durable effect (changed world file and persisted marker after a separate reload) but the
  runner failed a compound assertion before recording the final completion fields. Future
  captures must record completion fields before asserting them and keep effect and UI acceptance
  separate.
- Reports: speaker magnifier tooltip presentation, recenter target highlighting and native
  hover/tooltip on the red ALERT launcher are unimplemented; no substitute wording is authored.
- Reports pause-on-new is verified only as command routing while already paused, not as
  running-simulation auto-pause latency.
- Reports and alert transport memory caps (65536 references, 32 MiB accounted payload) are
  accounting limits, not measurements of Lua or client heap; maximum-size aggregate memory is
  unaccepted.
- The minimap footprint projects the local 3D camera; it is not native rectangle geometry. Minimap
  color acceptance covers the sampled 192-square world; wider maps, other scales and untested
  material combinations are unverified.

- Map hover returns nothing for unknown executable fingerprints, hidden or invalid tiles, and
  responses over the bounds (4096 entries, 320 KiB text). Adventure-only memory, sound and
  extra-sense views are not fortress routes.

- Save naming: the checkpoint validator still rejects some characters native DF accepts; change
  it only after native submission and path behavior is established. Overwrite confirmation is
  not connected, and the backend still rejects every duplicate name. Native overwrite needs
  explicit target ownership and freshness checks, not removal of that guard.

- Save: an interrupted native writer after submission (UnknownOutcome) and empty or non-ASCII
  timeline names are not live-established.

#### Native DF facts

- Native terrain hover formatter, entry formatter, spoor lookup and the building visibility rule
  are recorded with their RVAs and fingerprints in `bridge/plugin/tile_description_native.cpp`.
  DF's own hover list builder writes global UI scratch and must not be called at runtime.
- Red ALERT right-click clears only the `alert_button_announcement_id` vector (duplicates and
  expired IDs included) and leaves report records, category references and flags unchanged;
  `bridge/plugin/report_alert_dismiss.lua` and `alert_entries.json`
  (`red_alert_native_dismissal`) own this.
- Native minimap colors, below-level liquid rules, the map-edge gray rule and root color live in
  `presentations/godot/mesher/include/df3d_mesher/minimap.h`; press-only navigation is recorded
  in `fortress_minimap.gd`.
- Native `scroll_position_alert` stays 0 and is not a valid scroll oracle for the alert popup.

- Native save and timeline naming rules (40-byte limit, byte-wise Backspace, CP437 display,
  filename exclusions, cursor phase) are in `fixtures/areas/native_save_name.json` and
  `native_timeline_name.json`. Escape and right-click do not dismiss the save-name, retire,
  abandon, quit or overwrite prompts (`native_options_confirmations.json`).
- Native `MAIN_DWARF_SAVE_AND_EXIT_CHOICES` offers a destination only when both world IDs and
  the case-sensitive timeline name match; the manual name and loaded save type do not matter
  (`fixtures/areas/native_save_return_catalog.json`). Timelines share world IDs, so the save
  loader also matches exact timeline-name bytes.

**Reports**

- Reports All and tab membership does not follow alert categories; `bridge/plugin/report_tabs.lua`
  and `fixtures/reports/tab_membership.json` own the classification. Entries popup semantics
  are in `fixtures/reports/alert_entries.json`.
- The native Reports frame draws the standalone `data/art/border.png` and `tabs.png` sheets,
  not the similarly shaped `HOVER_RECTANGLE` and `SHORT_TAB` atlas sprites.

#### Behavior and ownership

**Reports and alert snapshot lifetimes**

- Ordinary Reports tabs show one snapshot for the whole open screen; native does not refresh it
  until close, so automatic ordinary-tab refresh would be a departure. Unit logs follow every raw
  length change of the native log (append or removal), keep removed rows until reopen, and ignore
  same-length ID replacement. Open alert popups keep their snapshot fixed and recapture only on
  Back/reopen; do not add Reports-style polling to the popup.
- Group, ordinary-tab, unit-log and independent Text snapshot owners in the bridge are distinct
  and cannot retire each other; Text pages are published only after full assembly is validated.
- Read failures retry the unadvanced request at 0.5-second intervals; retries never replay pause
  or mutation commands, and a retired snapshot is never silently replaced by a new capture.

**Minimap and HUD layering**

- The minimap map canvas is a separate layer from its frame: layer 2 above the ordinary HUD,
  21 above the native Options HUD (input disabled), 11 for the alert popup. Equal layers let the
  opaque frame cover the map.

- The protected pointer lane for map hover is
  `tools/smoke/terrain_hover_acceptance.ps1 -SavePath <verified clone> -OwnedSaveManifest <manifest>`.
  It verifies the clone manifest before and after, and closes its owned processes without saving.
  It needs a visible viewer window: on a hidden desktop Windows returns invalid cursor
  coordinates.
- Diagnostic bridge commands for isolated native comparisons: `df3d hover-object-read
  Item|Unit|Building id` (native entry formatter on one object) and `df3d hover-list-read x y z`
  (the full runtime collector for one tile).

## Reporting bugs and contributing

Open a GitHub issue using the bug report template; do not upload game assets or saves. Pull
requests describe the problem, the change and the local checks run.

## License

Original DF3D code is [MIT licensed](LICENSE); FlatBuffers is Apache-2.0, doctest and godot-cpp
are MIT, and DFHack is primarily Zlib with component notices. DF3D does not distribute Dwarf
Fortress game assets. Dwarf Fortress is a trademark of Bay 12 Games, and DF3D and its DFHack
forks are independent projects endorsed by neither Bay 12 nor DFHack.

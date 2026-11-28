# Project rules

Engineering rules for anyone, human or AI agent, changing this repo; section 2 is the architecture contract.

Terms used below:

- lane: a group of checks in `tools/qa/checks.json` (core, assets, gpu, bridge, live).
- protected live lane: checks that launch the real game; only selected with `--allow-live`, run one
  at a time via `tools/smoke/Df3dLane.psm1`.
- owned vs attach session: the launcher starts and contains DF (owned) vs connects to a DF you started.
- capture lane: a live lane that records a bridge fixture (`tools/smoke/capture_fixture.ps1`).

## 1. Scope and documentation

`README.md` is reserved for human authorship: the maintainer's own words to readers.
An empty README is intentional until the maintainer writes it; do not fill it with a placeholder.
Agents must not write, rewrite, polish, reformat or automatically update it, including
badges, generated sections and link maintenance. When changes make README facts stale,
tell the maintainer in conversation and update the agent-maintained technical reference;
leave README wording and edits to the maintainer. Do not draft replacement README prose
as part of routine documentation work.

Other first-party files may be agent-maintained within the requested scope. Keep build,
run, verification and release guidance in `ENGINEERING.md`, architecture and engineering
rules here, and compatibility pins in `PINS.md`. This separation preserves a human voice
in the README while letting technical documentation evolve with the implementation.

DF remains the authoritative simulation; DF3D is a swappable presentation with a semantic command
path back to DF. Godot is the current host, not a dependency of the foundation. Do not change
engine, product UX/art direction or distribution posture without maintainer decision.

Working documents (plans, notes, status) stay in ignored scratch space such as `build/notes/` and
are never committed or shipped. Persist a document only when its ongoing value justifies maintaining
it, say why in the change description, and prefer updating an existing reference over adding one;
remove stale material instead of archiving it (Git keeps history).

Write durable docs and comments around current behavior, invariants, ownership and
limitations. Update the owning section instead of appending an iteration log.
Remove superseded plans and references that require conversation or experiment
history to interpret. Keep dated evidence when it establishes provenance, a supported
release's behavior or an unresolved defect; scope its claims to that build/run.

### Current release cut (maintainer direction, 2026-10-01)

Work toward a release candidate using useful verified subsets. If a candidate
expands materially, defer or narrow it for this cut and record why in the release
scope at the top of build/notes/pm/TRACKER.md. A release exclusion does not remove
project requirements, grant native-parity acceptance, or mark a hidden feature
complete. Preserve deferred work and its evidence for later releases. Included
behavior still follows the native-copy, ownership and verification rules below.

Subsequent maintainer clarification, 2026-10-01: the next feature-release targets
are Reports/alerts AND full construction. The maintainer explicitly rejected a
furniture-only construction release. For construction, the earlier scope-cut
permission does not authorize silently dropping tracks, machinery, traps,
variable-size placement or native material-selection modes. Small workflows may
be implementation milestones; the delivered target remains the realized native
construction feature. Track current evidence and gaps in the release tracker.

Maintainer clarification, 2026-10-02: fix the Reports "Pause on new"
initialization issue for this release if feasible; some bugs are acceptable for
this cut. Record retained defects and their practical impact explicitly. This
does not remove project requirements or authorize invented visible copy.

Subsequent maintainer decision, 2026-10-02: "don't fuss it, whatever's simpler.
Player can pause." Pause on new may start off per fortress session and remember
explicit toggles within that session. This specific simplification is accepted;
do not reopen native initialization matching as an RC2 blocker. Explicit toggle
behavior remains supported. Other native-parity and visible-copy rules still apply.

Maintainer request, 2026-10-03: show a visible busy indication while construction
material lookup/placement is pending. A text-free indeterminate animation is
authorized for this asynchronous wait; it does not authorize authored status
copy, fabricated progress percentages or broader native-UI departures.

## 2. Architecture and runtime ownership

- Maintainer direction, 2026-10-13: normal product launches own native DF as a
  child session. Exit game, viewer failure, launcher failure and partial startup
  must clean up that session. Do not silently attach to an independently running
  game. Explicit development attach lanes keep their separate ownership contract.
  Exit uses confirmation for unsaved progress and waits out known pending saves;
  it does not submit an implicit save. Viewer Settings/exit copy is authorized.

- Preserve bridge -> pointer-free mirror -> engine-independent world model ->
  presentation boundaries. Presentations use the model API, never mirror memory.
- Use game semantics below the presentation layer. No renderer/atlas/mesh concepts
  in mirror/model contracts; no raw pointers cross process boundaries.
- Bridge work runs at safe points. Prioritize smooth ordinary gameplay. Routine
  streaming and automatic refreshes should be economical; brief simulation slowdowns
  from opening or using panels are generally acceptable. Use judgment about caching,
  batching, incremental processing or synchronous work, favoring simplicity unless
  there is evidence of a performance problem. Existing streaming implementations can
  stay where useful.
- Maintainer authorization, 2026-10-03: prefer verified native DF APIs over
  recreating DF rules. Native material calculations may run synchronously at a
  safe point with independently owned inputs and scratch restoration. Godot
  frame responsiveness takes priority over simulation throughput during these
  interactive actions. Keep Godot asynchronous and validate native behavior
  before release. Do not drive or borrow the global native build-menu state.
- Maintainer decision, 2026-11-12: after independently reproducing native DF's
  Zone Active toggle corruption, keep unrelated zone settings unchanged when
  switching a zone off/on. Protected native170600 confirms both Tomb burial
  permissions are disabled and archery dir_x changes1 to3 by native clicks.
  Preserve only the intended Active change and document the exact reproduction
  in ENGINEERING.md's native bug register. Do not rebuild room memberships.
- Maintainer decision, 2026-10-23: Track material ordering may use fresh
  DF-calculated distances instead of reproducing the observed stale-distance
  bug, where opening and cancelling an unrelated Floor picker changes suggested
  materials for identical Track intent and stock. This exception covers that
  ordering quirk only. It does not authorize borrowing native menu/search scratch,
  changing placement or eligibility rules, or bypassing cold-route initialization.
- Maintainer decision, 2026-10-23: keep the stable Track route on the first
  preview instead of reproducing the confirmed native active-search cost
  overwrite during lazy walkability rebuilding. This is a separate, narrowly
  scoped first-preview routing exception. It does not authorize runtime menu
  scratch access, debugger hooks, suppressed reindexing or changed eligibility.
- Maintainer decision, 2026-10-23: keep all errors for the selected stair span
  visible during preview and after rejection. Do not reproduce native redraw's
  loss of intermediate-floor errors when the hovered level is revalidated.
  This is a display-only exception; placement validation and refusal wording
  remain unchanged. It does not authorize native menu/cache access.
- Maintainer decision, 2026-10-24: use the correct installed artwork for five-to-ten
  raised spikes instead of reproducing the confirmed native graphics-selector
  mask bug. This is an appearance-only exception; construction and trap behavior
  remain unchanged. It does not authorize native rendering-cache access.
- Maintainer decision, 2026-10-25: keep stockpile item names clipped inside
  the panel at narrow window widths instead of reproducing native negative-width
  text spilling onto the map. This is a display-only exception for item names;
  native captions, order, settings and placement validation remain unchanged.
- Maintainer decision, 2026-10-26: put the four animal containment tooltips on
  their visible cage/chain icons instead of reproducing DF's confirmed swapped
  X/Y hitboxes. Preserve native text, timing and containment semantics. Track
  confirmed native bugs and DF3D corrections in ENGINEERING.md's native bug
  register, distinguishing implemented corrections from approved pending work.
- Maintainer decision, 2026-10-26: keep clicks inside the visible animal panel
  from selecting the map behind it. Native blank-right-edge clicks can change
  the parent zone while the open picker continues assigning to its original
  zone. Preserve focus release and assignment semantics; this exception covers
  the panel's input boundary only. Record it in the native bug register.
- Maintainer decision, 2026-10-26: close the animal picker when map selection
  changes to another zone or empty terrain. Do not retain an active picker
  assigning to the old, no-longer-shown zone as native DF does. This exception
  covers picker retirement on selection changes; record it in the native bug
  register separately from the inside-panel click boundary correction.
- Maintainer decision, 2026-10-27: put location staff-indicator tooltips on
  their visible icons instead of the worker portrait, and keep occupation
  artwork stable while hovering instead of using the unrelated tooltip enum
  as a graphic selector. Preserve native tooltip text, timing and assignment
  semantics. Record both corrections separately in the native bug register.
- Maintainer decision, 2026-10-27: hide the hospital Details staff scrollbar
  when no staff rows fit. Do not reproduce native's malformed scrollbar over
  the soap controls or let it scroll an invisible list. This display/input
  exception is limited to the unusable zero-row scrollbar; record it in the
  native bug register.
- Maintainer decision, 2026-10-28: keep the Zones palette scrollable at minimum
  window height so Sand and Clay remain reachable above the bottom toolbar.
  This exception covers palette overflow only; preserve native choices and
  placement semantics. Record the correction in the native bug register.
- Maintainer decision, 2026-10-31: unit Customize typing affects only the last
  nickname/profession field clicked. Do not reproduce native's retained nickname
  focus overriding a later profession click. This exception covers field focus
  only; preserve native name effects and record the correction in the bug register.
- Maintainer decision, 2026-10-31: creature Combat history scroll arrows move one
  row across the whole arrow. Do not reproduce native's two-row right-half click.
  This exception covers arrow stepping only; preserve track/drag behavior and
  record the correction in the native bug register.
- Maintainer decision, 2026-10-31: suppress relative-expulsion thoughts for
  creatures departing together in the same Expel group, while preserving each
  creature's own expulsion thought. Native consults an obsolete menu vector and
  gives departing relatives both thoughts. Use the owned departing group for
  this exclusion; do not borrow native menu scratch. Record this correction in
  the native bug register separately from the unresolved refusal-message bug.
- Before extending an incomplete gameplay UI, locate the DF routine or existing
  semantic API that supplies its choices, eligibility, ordering and actions.
  Prefer exposing that behavior over reconstructing it in Godot or the bridge.
  A DFHack helper or a file named `native` may itself reconstruct rules; inspect
  its implementation before treating it as a call into DF. Record unresolved
  entry points and ownership constraints rather than assuming an API exists.
  Local navigation, drafts and rendering remain presentation responsibilities.
- Maintainer clarification, 2026-10-03: prioritize prompt responses to explicit
  gameplay actions over simulation throughput during those actions. Larger safe-point
  batches are allowed when measurements justify them; keep the viewer responsive.
- Performance policies do not impose universal step ceilings or require blanket
  rewrites. Correctness, safe-point execution, ownership,
  stale-target checks and unknown-outcome handling remain separate requirements.
  Memory, payload, geometry and retirement-storage limits retain their independent
  justification. Pause, load, slowdown and rewind remain normal lifecycle cases.
- Commands are validated semantic intents with stable IDs and current epochs.
  Sent is not succeeded. Unknown outcomes must not be automatically replayed.
- Panels own local tabs, selection, scrolling and drafts. Native viewscreens,
  widgets, cursor/camera state and staged edits are prohibited runtime inputs.
  Pause/load/save/session lifecycle are explicit global exceptions; existing native
  load/save coupling is not a precedent for ordinary management actions.
- Keep engine resources on the main thread. Worker-prepared data must be immutable
  and identity/revision checked before application. Joining workers, resetting old
  epochs and retiring state are explicit ownership responsibilities.

## 3. Assets and native UI

- Maintainer direction, 2026-11-28: "I gave the bot instructions to meticulously
  recreate the dwarf fortress UI, and it might have taken it a bit too much to
  heart, recreating bugs. It did a good job on the detailing that I want, but
  yeah I don't need the bugs." Native layout, hierarchy, labels, grouping,
  actions and copy remain the reference. Confirmed native bugs recorded in
  ENGINEERING.md's native bug register need not be reproduced and may be
  corrected without a per-bug approval when the intended behavior is
  unambiguous. This does not authorize invented visible copy, layout redesign,
  or replacing native game logic that DF3D reaches by calling DF. Record each
  correction in the register.

- Maintainer decision, 2026-11-23: retain four confirmed native bug fixes:
  Work-order quantity increments stop at32767 instead of wrapping negative;
  Justice witness lists recalculate capacity immediately on resize; Justice
  Intelligence report bylines consistently include the native renderer's
  `Prepared by` prefix; Hunter ammunition picker scrollbar clicks use the
  displayed picker's offset rather than the parent list's offset. These are
  narrowly scoped exceptions; preserve other native behavior and retain their
  reproduction evidence in ENGINEERING.md's native bug register.

- Maintainer decision, 2026-11-15: keep a working scrollbar for long
  linked-building lists. Native DF omits scrolling and leaves later links
  inaccessible in the controlled twelve-link reproduction. Preserve native
  row order, captions and actions; record this correction and its verification
  scope in ENGINEERING.md's native bug register.

- Maintainer decision, 2026-11-11: allow closing Nobles when an edit's outcome
  is unknown, including symbol naming. Closing retires local UI ownership;
  it must not retry the edit or advance an unfinished symbol sequence.
  Reopening reads current DF state. This approval does not authorize new
  status copy. Native safe-point work may hold DF frames as already permitted
  in section2; avoid unnecessary delay while loading panels.

- Maintainer decision, 2026-11-06: at narrow widths, visible Work orders
  buttons take priority over overlapping workshop-limit text and controls.
  Do not reproduce native Conditions clicks editing the workshop limit.
  Preserve other actions and record this input correction in the bug register.

- Maintainer direction, 2026-10-12: expose a focused, viewer-owned 3D settings menu.
  Display, camera and audio preferences may use custom labels and layout; native
  gameplay/options surfaces retain the native-parity rules below.

- Require the supported Steam DF installation and resolve art/graphics definitions from it; ship no
  DF-derived sprites, textures, fonts or audio. Missing/unrecognized installs fail clearly. Derived
  caches and captured art stay ignored and out of distribution. Exceptions require human review.
  Maintainer-approved exception: retain upstream DFHack's bundled UI artwork unchanged with
  its license/permission notices. This does not authorize DF3D to bundle extracted game assets.
- Native DF is the UI reference. Inspect the supported build's actual layout and behavior before
  changing a surface; source/tests alone do not establish visual fidelity. Reuse valid evidence when
  available, otherwise capture through protected lanes; hand-supplied screenshots are a last resort.
- Preserve native hierarchy, labels, grouping and actions; original artwork on an invented layout is
  not parity, though small documented spacing/wrapping differences are acceptable. Use sourced prose
  or factual values; missing descriptions stay blank rather than being fabricated.
- Maintainer clarification, 2026-09-28: agents and generated specs must not author substitute
  visible copy. Map native copy or reproduce it verbatim, with traceable native evidence.
  Bot-authored specs, review approvals and documented departures do not override native DF
  behavior or appearance. Treat conflicting requirements as defects to resolve, not permission
  to ship compromises. Audit labels, tooltips, status/error text and unsupported-state copy;
  flag text without a native source rather than inventing a replacement.
  Synthetic copy in test fixtures is acceptable, but is not evidence for product copy
  and must not become visible runtime text or a native-parity acceptance expectation.
- Specs are implementation guidance, not the product authority. Every worker and reviewer
  must compare its task against the primary objective: native DF behavior and appearance.
  A spec requirement or documented departure that conflicts with native parity is a defect
  in the spec, even if Fable, Astra, or another worker/reviewer approved it. Identify the conflict, correct the
  spec and implementation within the authorized scope, and update tests to verify native
  evidence rather than preserve the compromise. Do not claim completion from compliance
  with a conflicting checklist. Only an explicit maintainer-authorized product departure
  can override the native target; agent/PM acceptance is not that authorization.
- Hidden/disabled screens are unfinished, not complete. Unknown routes stay hidden; no native-screen
  fallback. `ui_availability.gd` defines current exposure.
- Compare rendered output and exercise actual game effects, including cancellation, stale targets,
  disconnects, epoch changes and late replies. Read-only acceptance does not authorize editing; disclose
  gaps.

## 4. Rendering and performance

- Camera/projection/animation changes update view/shader state, not unchanged resident geometry.
  Separate source changes, style transitions and stale demand. Hidden stale groups retain
  invalidations. Global revisions only trigger precise dependency checks; record absent inputs so
  late arrivals repair fallbacks.
- Keep grouping separate from dynamic payloads and object/creature ordinals independent. Coalesce
  dirty causes; immediate repairs consume queued work for the same owner. Preserve picking, ramp
  support and clipping agreement.
- Sparse updates require exact source and storage bases; missed patches or external resets recover
  from complete retained data. Scope/session/asset replacement must invalidate the right owner.
  Record cache identity and reset ownership beside fields.
- Use deterministic work-count regressions, not machine-specific timing thresholds; a between-job
  budget is soft. Profile before optimizing, on equivalent workloads without concurrent build/test noise.
- Keep raw traces in ignored build output and use bounded digests. Overlapping intervals must not be
  added; missing instrumentation is unknown, not zero. Diagnostic clocks/readbacks stay opt-in.
- Known Godot diagnostics (font atlas, render-device shutdown, dummy mesh, occluder) are deferred by
  maintainer decision: do not patch Godot or reprobe them during unrelated work; triage rules and
  upstream references are in `tools/qa/diagnostics.py`.

## 5. Verification and compatibility

- Use fixture-driven, deterministic tests with injected time. Extend reproducing fixtures for bugs.
  Synthetic logic tests do not replace recorded/live evidence; fixture manifests carry provenance and
  omissions. Never use shipped game art to make tests pass. `consumers/inspector` must keep working.
- Schema lives in `schema/mirror.fbs`; update validators, generated contracts and required versions
  together. Breaking schema changes get their own commit with migration notes. Migrations must not
  invent facts absent from old recordings.
- Use the cheapest adequate tests; root CTest runs before commits. Presentation behavior requires
  engine checks; bridge changes and DF/structure version bumps need protected live acceptance.
  Passing headless tests is not GPU/UI parity.
- The offline gate is `python tools/qa/verify.py`. Its manifest defines coverage; missing
  prerequisites mean incomplete, not success. Never count unselected lanes, old binaries or
  assertion completion with unexpected engine errors as success. A run whose only diagnostics are
  the documented signatures reports passed_with_known_issues; keep that distinct from a clean pass.

## 6. Local execution and save protection

- Maintainer reported a GPU overheating/crash incident on 2026-11-06. Prefer
  headless checks; keep necessary graphical runs brief, serial and capped at
  30 FPS. Monitor GPU temperature/load during graphical work and close owned
  test processes afterward. Do not infer the crash cause from later idle readings.
- Prepend your MinGW bin directory to PATH (the gate reads `DF3D_MINGW_BIN`, default
  `C:/msys64/mingw64/bin`); other installed compiler/runtime DLLs can shadow it. Close Godot before
  replacing its loaded extension DLL.
- Run only one live lane at a time through `tools/smoke/Df3dLane.psm1`; check that DF is closed
  before starting an owned lane. Never kill DF by process name.
- Never invoke `dfhack-run.exe` directly from a terminal: it can hide the inherited console. Use
  `Invoke-Dfhack`/`Invoke-DfhackRaw` from the lane module, which provide a private console.
  `console_guard.ps1` diagnoses/restores a hidden console.
- Preserve process/save ownership and verified backups. Owned development sessions end without
  saving; attach sessions leave the game running (see `ENGINEERING.md`).
- Compatibility baselines are in `PINS.md`; exact dependency revisions are Git submodule pointers.
  External trees are separate repositories: DFHack changes go to the fork in `.gitmodules` (the DF3D
  plugin stays in `bridge/plugin`) and are pushed there before this repository's pointer moves;
  nested DFHack dependencies update in DFHack first; godot-cpp stays on upstream unless a change
  requires a fork. A pin change needs the corresponding build/live checks; don't silently upgrade.
- After pulling, check for your own edits inside the dependencies before running
  `git submodule update --init --recursive`. Avoid `--remote`: it upgrades dependencies rather than
  checking out this project's tested versions.

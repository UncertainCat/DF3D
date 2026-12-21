# Version pins

Supported build baseline. Exact dependency revisions are the committed Git submodule pointers;
the hashes below are recorded for cross-checking. A pin change needs the corresponding build and
protected live checks (see `AGENT_INSTRUCTIONS.md` section 6).

## Game

| What | Value |
|---|---|
| Dwarf Fortress version | 53.16 |
| Steam app ID | 975370 |
| Steam build ID | 24557528 (PE timestamp 0x6A70A6D9) |
| Install discovery | `libraryfolders.vdf` → app 975370 (explicit path override supported) |

The viewer checks the build ID and PE timestamp (`presentations/assets/include/df3d_assets/provider.h`)
and refuses other installs. Keep the Steam client from auto-updating DF while working against
this pin.

Bridge adapters that call or mirror native DF routines (`bridge/plugin/*_native.h`,
`*_native.cpp`) each gate their own use. An adapter compares FNV-1a hashes of the bytes of
routines it calls (and of tables and literals it reads) with constants recorded for this build.
About a dozen root adapters also check the executable's PE timestamp and image size, and the
adapters that chain from one of them inherit that check; the others rely on the routine hashes
alone. A few called routines are not hashed on the path that calls them; `ENGINEERING.md`
(Known problems) lists them. These addresses and hashes are valid for this build only. Moving
the game pin means re-deriving and re-verifying every one of them; an adapter whose check fails
reports its feature unavailable rather than calling into DF.

## Bridge stack

| What | Value |
|---|---|
| DFHack | 53.16-r1 + df3d patches (branch `df3d/53.16`, head `2ee1f1a1dbc84f4138a662fe4959b5b834032934`), fork: github.com/UncertainCat/dfhack |
| df-structures | 53.16-r1 + codegen teardown fix (`27097fdca2f4ab81492d0543b45518039d0a7fef`, branch `df3d/53.16`), fork: github.com/UncertainCat/df-structures |
| dfhooks | upstream + C4455 fix and session library selection (`d931bb54f63a256913467a60dd468112cd2739f9`, branch `df3d/fixes`), fork: github.com/UncertainCat/dfhooks |
| Working tree | `external/dfhack` (pinned submodule; its own repository) |

## Wire compatibility

The bridge and viewer must be built from the same revision. Every versioned region rejects a
peer with a different version; there is no negotiation and no backward compatibility.

| Contract | Version | Defined in |
|---|---|---|
| Snapshot schema | 11 | `SchemaVersion.Current` in `schema/mirror.fbs` |
| Snapshot shared-memory layout | 6 | `kLayoutVersion` in `schema/cpp/shm_layout.h` |
| Resident terrain grid layout | 6 | `kTerrainLayoutVersion` in `schema/cpp/shm_layout.h` |
| Session | 12 | `kSessionVersion` in `schema/cpp/session_util.h` |
| Management protocol | 262 | `kManagementVersion` and `kManagementRegionName` in `schema/cpp/management_util.h`; `schema_version` defaults in `schema/mirror.fbs` |

Rules for changing a version:

- A change that alters what either peer must send or accept bumps the version. Update the
  constant, the region name where the version is part of it, the schema defaults and the
  validators together, then rebuild the bridge, restage the runtime (`tools/build_bridge.ps1`)
  and rebuild the viewer together.
- Recorded fixtures and old captures made at an earlier version cannot supply facts that the
  earlier version did not carry. Leave such facts unavailable; never synthesize them during a
  migration.
- Git history of `schema/mirror.fbs` and the constants above is the record of what each past
  version added.

## Viewer host

| What | Value |
|---|---|
| Godot | 4.7.2 stable, Steam (`4.7.2.stable.steam.ed1daf0bf`) or official Windows x64 (`4.7.2.stable.official.ed1daf0bf`) |
| godot-cpp | commit `7e18e40d7591429f915035a7de7cf79457d555cc` at `external/godot-cpp` (bundled extension API: 4.7-stable) |

godot-cpp is pinned to a master commit whose bundled extension API matches Godot 4.7, not to a release tag.

## Tooling (vendored under `third_party/`)

| What | Value |
|---|---|
| FlatBuffers | v25.12.19 (release tag `v25.12.19-2026-02-06-03fffb2`) |
| flatc | Windows release binary from that tag, `third_party/flatbuffers/bin/flatc.exe` |
| doctest | pinned single header, see `third_party/doctest/VERSION` |

## Toolchain (machine-provided, recorded for reproducibility)

| What | Value |
|---|---|
| Compiler | MinGW-w64 g++ 15.1.0 (MSYS2), C++20 |
| CMake | 3.30.5 |
| Generator | MinGW Makefiles (`mingw32-make`) |

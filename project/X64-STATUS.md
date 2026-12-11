# AMD64 status and verified limits

Upstream baseline: `438cdc709afe55e323c835a49fc3a654b6e18c54`.
The requested end state is a fully native AMD64 server, SMC and client stack.
**That end state has not been achieved.** Build configuration and actual source compatibility
are recorded separately below.

## Build configuration and layout

Root build.cmd/build.ps1 are the only public build entry point. The default is complete/x64/Fast.
The complete graph includes 30 native C++ EXE/DLL outputs plus the Rust CertificationServer.
It includes sro_client.exe, Silkroad.exe, SMC, all 16 SMC plugins, CommonGuiControl.dll,
GFXFileManager.dll and ServerFrameworkRes.dll. Microsoft D3DX runtime DLLs are staged and
verified after a successful native client build.

Only build/x64 and build/x86 exist at the build root. Each architecture has ServerFiles, SMC, Certificate and Client product folders.
Objects, libraries, symbols, imports, logs, reports, requests, tests and Rust caches are under
_Build/. Fast/Release share this
architecture directory; Ninja rebuilds when flags/defines change. The IDE configurations use
these same commands and paths, including the SMC/SMPlugins subdirectory.

An actual full AMD64 attempt fails, and the driver records success=false rather than treating
old or partial outputs as a successful build. Required outputs are verified individually by
COFF machine field, including detection of missing files.

## Verified successful work

- Native AMD64 builds now produce GatewayServer.exe, DownloadServer.exe, FarmManager.exe,
  AgentServer.exe, GlobalManager.exe, MachineManager.exe and SR_ShardManager.exe in ServerFiles/.
- All five server variants of BSLib, BSNet and ServerFramework build as AMD64 (15 libraries).
- smc.exe, CommonGuiControl.dll and all 16 SMC plugins build as AMD64. Native loader tests
  load/unload every plugin, resolve its actual factory export, call the reserved-request rejection
  path and verify all 28 GUI ordinal exports. GUI login and live administration remain untested.
- The client pooled STL allocator compiles with modern MSVC. Its native test verifies actual
  standard-string allocations return to the pool, all small-block size classes, repeated reuse,
  container growth/copy/destruction, 32-byte alignment and allocation-size overflow rejection.
- Engine object/instance pools pass x86 and AMD64 tests in both server and client builds:
  block growth/ownership, native links, 32-byte typed alignment, destruction, full-width vtable
  reuse and client size classes. Native block headers reserve separate guard bytes.
- GFXFileManager.dll builds as AMD64 and is staged into ServerFiles/, SMC/ and Client/.
  Native x64 and x86 tests load the actual DLL, create/write/read plain files, and create,
  close/reopen and read an encrypted PK2 container. Cross-architecture tests also passed:
  AMD64 reads an x86-created encrypted PK2/plain file, and x86 reads the AMD64-created files.
- The x86 server_suite built 28 outputs with machine 0x014C: eight server EXEs, smc.exe,
  CommonGuiControl.dll, all 16 SMC plugins, GFXFileManager.dll and ServerFrameworkRes.dll.
  Thread/file/wire, PK2, all plugin factories and pooled client allocator tests passed on x86.
- CertificationServer.exe built natively with machine 0x8664 using portable MSVC-target Rust.
  Its test suite passed 40 tests; two original-server integration tests remain ignored.
- ServerFrameworkRes.dll built as a resource-only AMD64 DLL with machine 0x8664.
- Real 32-bit and 64-bit thread tests passed: suspended startup, resume, pointer context,
  join/handle release, recursive critical sections and scoped locks.
- Thread, synchronization, task and runtime-class declarations now have explicit AMD64
  in-memory layout checks while retaining their original x86 checks. AMD64 does not emit the
  unused x86 thread thunk. Simple-thread lifecycle functions live in SimpleThread.cpp.
- BSDebug uses AMD64 CPU context registers, full-width addresses and the 64-bit DbgHelp
  exports on AMD64. Its base-library translation unit compiles; other framework variants
  still depend on unported client allocators.
- The four client translation units changed by reviewed PRs compile with the x86 baseline.
- Git integration tests passed for review, backup, no-commit merge, conflict stop, abort and
  dirty-tree protection. Configuration tests cover both brace styles and quoted URLs/braces.
- Cleanup was run against the real generated build tree, including read-only disposable Git
  fixtures. Separate tests verified tracked-source/private-config and active-build protection.
- Private publisher/silk keys were extracted from the user's originals into ignored runtime
  configuration without printing them. Original game directories/configurations were preserved.

No game server/client was launched, no SQL migration was executed, and no live database or
full gameplay compatibility test was performed.

## GameServer and client source migration (2026-12-11)

The two requested application outputs, SR_GameServer.exe and sro_client.exe, still do not
build as AMD64. A successful launcher or test executable does not substitute for either one.

- Storage links now carry PCData*, CGItem*, STORAGE_UPDATE* and CGStorage* through the
  actual base/derived interfaces. The inventory parameter keeper is accessed by its member,
  rather than by the inherited x86 byte offset.
- Local AI event/action envelopes retain native pointer width. Specific CSNM callbacks keep
  32-bit game IDs, timers, flags and the -1 timer sentinel; only pointer-bearing arguments
  use native width. Current AI skill selection now carries const RefSkill* end to end.
  AI skill helpers use named reference fields and parsed-parameter pointers instead of x86
  offsets into strings, object records or pointer arrays.
- All 484 reconstructed client metadata overrides return SGWndRuntimeClass* for the parent
  link. The root/registry implementation is linked into the real client_record_tests target;
  registration, name lookup and ancestry preserve full native addresses.
- The production message-map encoder copies the native code pointer separately from MSVC's
  32-bit this adjustment. Real callback invocations verify both single and multiple inheritance
  on x86 and AMD64.
- Production message-stream tests copy/read 9,001 bytes across three nodes, distinguish
  owned and borrowed buffers, and verify the actual COS item-move serializer emits exactly
  nine bytes. No network integer was widened to accommodate a local pointer.
- Reviewed in-memory guards now cover message nodes, UI roots, timers, runtime records,
  geometry, dungeon navigation, dynamic vertex/index buffers and texture/effect caches.
  Their original x86 checks remain enabled. These guards alone do not establish gameplay
  or file/network compatibility for the complete applications.
- Client data registries, primitive/runtime branches, visual-change records, resource-manager
  caches and entity links now have measured AMD64 guards alongside their original x86 guards.
  The client regression target compiles these declarations with the real pooled STL settings.
- Quest/event script blocks, normal-event rewards, trigger conditions and timer declarations
  retain measured in-memory checks for both architectures. spot_tests also compiles
  server_port_layouts.cpp as a separate object so the production header checks do not pull
  unrelated asynchronous-job implementations into its runnable test executable.

Both architectures pass client_record_tests with the actual archive, message stream,
item-operation serializer, pooled allocator, metadata registry and callback encoder.
MSVC AMD64 syntax checking also passes AISkill.cpp, AITactics.cpp, AITactics_ExtRoutine.cpp,
AIState.cpp, the three reviewed storage-operation files, and the BasicQuest declaration.
This is translation-unit validation, not a successful GameServer link or runtime test.

The current source also rebuilds SR_GameServer.exe as x86 (machine 0x014C), and its
native_tests, spot_tests and client_record_tests all pass.
The native_tests, spot_tests and client_record_tests targets pass together on AMD64 after
this batch. The full application build still returns failure and reports both requested
executables as missing. The complete compiler inventory reaches independent failures across
remaining event, renderer, resource, gameplay and settings code; some translation units hit
MSVC's 100-error limit. Its diagnostic count is not a migration-completion percentage.

## Remaining source and dependency blockers

The full, client and SMC AMD64 targets were each attempted:

| Target | Current observed blocker |
|---|---|
| complete | Application ports remain in SR_GameServer, client |
| smc_all | Builds successfully; all plugin factory exports pass the native loader test |
| client | Pooled STL allocator tests pass; client interface/engine object layouts and remaining pointer conversions still need migration |

These are actual compiler failures, not missing architecture labels. Thousands of inherited
in-memory assumptions and raw offset accesses still need per-type review. Fixed-width network,
file and DB fields must remain explicit; do not globally widen DWORD or disable assertions.
The source inventory contains 4,256 C/C++ files and more than 13,000 assertion-line candidates;
text matches include false positives and are not a confirmed defect count.

The local ServerFiles/SMC audit found 47 original EXE/DLL inputs, all x86. Some can be rebuilt
from this source; binary-only legacy helpers cannot be converted by relinking them.
A concrete required dependency is XTrap4Server.dll: AgentServer/XTrap.cpp loads it in-process
and initialization fails if loading fails. This repository contains its interface, not its
implementation source. A compatible AMD64 implementation is required to preserve that feature.
AGENT_XTRAP_DETECTION_OFF does not remove the load/initialization. No anti-cheat checks were
disabled. Launcher now uses locally prepared official ATL/MFC packages matching MSVC 14.44.35207.
All five Microsoft payload hashes are verified before extraction. The native launcher
build now succeeds after the application memory-layout and callback ports;
modern compiler selection alone does not resolve source ABI or external binary compatibility.

## Reproduce and inspect

```powershell
./build.ps1
./build.ps1 -Target client
./build.ps1 -Target smc_all
./build.ps1 -Target @('native_tests','framework_resources')
./build.ps1 -Target certification
./build.ps1 -Target certification_tests
./build.ps1 -Architecture x86 -Target server_suite
```

Logs: build/<architecture>/_Build/logs. Required-output and success reports:
build/<architecture>/_Build/reports/Fast-<target>.json. Examples include Fast-complete.json,
Fast-client.json, Fast-smc_all.json, Fast-certification.json and Fast-server_suite.json.
The report also records the compiler and SDK selected by the environment.
Runtime dependency inventory: build/x64/_Build/reports/runtime-dependencies.json.
Reviewed external changes and withheld requests: project/PR-REVIEW.md.

## Follow-up build and product-layout corrections

The System, SockSystem, IFile, CFileMem, CFileLegacy and CFileMM in-memory declarations now
retain x86 checks and validate native pointer/handle layouts explicitly on AMD64. File size,
position and context identifiers remain 32-bit. Native tests verify independent memory-file
contexts, clamped writes, EOF, disk-file writing, mapped-file reading and cleanup.

CertificationServer and ServerFrameworkRes build into Certificate/ and ServerFiles/ respectively;
SMC and plugins build into SMC/, and the client/launcher into Client/. Compiler symbols and DLL
import libraries are kept in _Build/. No legacy x86 DLL is copied into an AMD64 product folder.
The driver records per-component exit codes, first compiler errors and missing outputs.
Independent certification builds continue after a native compilation failure, while the overall
result remains failure. Cargo's normal stderr no longer becomes NativeCommandError in PowerShell.

The complete C++ AMD64 port is still incomplete. Core server libraries and seven server programs
now link, while remaining applications are checked independently. Do not confuse a successful
library or selected-program build with a complete stack or tested gameplay.

Database indicators and row counts use SQLLEN/SQLULEN. Local trigger arguments preserve native
pointers. Gateway/Agent/GlobalManager relay contexts use stable 32-bit correlation IDs instead
of truncating pointers; IDs are invalidated when objects return to pools. Certification record
encoding retains the original six-, 559- and 40-byte wire layouts while keeping native pointers
out of serialized records. Local FILE_DONE events carry native pointers; progress and session
IDs retain their fixed widths. Native tests cover these contracts and known MD5/Blowfish vectors.

Shard reference/instance records and local navigation contexts now retain native pointers.
Native x86/x64 tests verify unchanged 47/53-byte party messages and the 18-byte world-position
message, native skill parameter pointers, and member callbacks with multiple inheritance.
SR_ShardManager links as AMD64; its database/gameplay runtime remains untested.

## GameServer migration checkpoint

Reviewed GameServer in-memory declarations now check both native AMD64 and inherited x86
layouts for AI, world/layer objects, characters, inventories, lobby entries, quests, shops,
social managers and asynchronous database jobs. Network/file fields keep their original widths.
Assertions remain enabled; these changes do not establish complete GameServer runtime support.

Async-query results now pass an AQ_Base pointer through character/player/pet virtual methods
and every query completion caller. Player record lookup and nearest-teleport selection use
named fields rather than x86 byte offsets. Quest persistence uses sQuestManagerData directly;
the obsolete fixed-offset PC_QUEST_DATA_HEAD overlay has been removed.

Map spots use stable 32-bit protocol tokens instead of truncated pooled addresses. Tokens are
invalidated on both release paths and are not reused when a pooled address is recycled.
`./build.ps1 -Target spot_tests` compiles the real spot, message and synchronization code.
It passes on x86 and AMD64 for 1,200 allocation/release cycles, stable live identifiers,
distinct recycled identifiers, and matching 20/24-byte stream/message encodings.

The GameServer schedule notification reader no longer clears live std::string objects with
memset or reads through a NULL massive-message pointer. It uses a shared field-based reader;
native tests verify all three operation values, a 222-byte notification with a 200-byte name,
valid string reuse and rejection of a missing message.

The updated GameServer and quest sources rebuild and link successfully on x86 (PE 0x014C).
The final x86 run also passes native contract and spot serialization tests. The existing
seven AMD64 server programs, SMC/plugins, GFX and both allocation-pool variants were rebuilt
or reverified successfully alongside these changes; their native tests pass.

SR_GameServer.exe and sro_client.exe still do not have successful AMD64 builds.
Silkroad.exe now builds as AMD64; see the launcher validation below.
Remaining GameServer class declarations, raw offsets and local pointer conversions continue
to fail native compilation. The complete target must continue returning failure until all
required AMD64 outputs are produced and verified.

## Native local contexts and world declarations

Region/cache, public-instance, battle-arena, siege, equipment, COS and skill-result declarations
now retain their inherited x86 checks alongside explicit AMD64 checks. This is an in-memory
migration; fixed-width message/file data still requires field-by-field serialization.

Character backup methods take std::list<std::string>* directly throughout players, COS,
pets and the COS manager. Region transitions take CRegion pointers; position queries return
their actual output pointer. Teleport capability calls take GOBJ_SPAWN_INFO pointers. Factory
initialization preserves message/data pointers through native-width local arguments, and
GAME_POINT preserves its local AJ_POINT_RECORD pointer. Identifiers remain DWORD.

Local object events have explicit native pointer writes and matching pointer reads across
world, siege, quest, monster and trigger handlers. Scalar fields remain DWORD/BYTE. Tests mix
native pointers with unaligned scalar fields and verify complete pointer recovery.

STORAGE_UPDATE keeps its original six DWORD values (24 bytes). Separate AMD64-only local
context holds item/owner pointers; reset, copy and pool reuse retain the intended ownership.
StorageUpdate.cpp contains the production initialization/reset methods used by the tests.
Transaction parameter slots that carry strings, objects or reference data preserve native
pointers; their numeric network encoders/readers still explicitly use DWORD. Log formatting
receives native pointer context separately from the fixed-width database log columns.

Character modifier keys preserve the full item/source pointer. CharacterParam.cpp contains
the original calculation/link/pool methods, shared by GameServer and the native tests.
Tests verify two keys with identical low 32 bits remain distinct on AMD64, linked values
update through the complete source pointer, removal keeps the other modifier, and all
parameter/category objects return to their pools. These tests also exercise storage context
copy/reset and the existing spot token/serialization checks through the spot_tests target.

## Local event, storage and client resource validation

The latest GameServer comparison build and native_tests/spot_tests passed on x86.
AMD64 native_tests/spot_tests cover full-width local event pointers, storage-update
context, distinct parameter-modifier keys with identical low 32 bits, spot-token
reuse and fixed-width message serialization. Storage pointer context is separate
from the six original DWORD parameters; database and network fields remain fixed-width.
Production character-parameter and storage-reset methods are linked into these tests.

Client ObjGeneralInfo and SLight now have measured native memory-layout guards,
with all original x86 checks retained. client_record_tests passes on x86 and AMD64
using the production ObjGeneralInfo and CJArchiveFm implementations. Empty, short,
SSO-boundary and heap-backed ASCII names preserve the original 16-byte scalar
framing and round-trip without serializing native string or pointer internals.

The latest full AMD64 GameServer attempt still fails in item pointer conversions,
composite timed jobs, world-controller and arena layouts. The game client EXE is also incomplete; the launcher subsequently built as AMD64. Passing focused tests does not establish gameplay compatibility.

## Typed summon and teleport follow-up

GItemExpendable.cpp now compiles as AMD64 with pointer-truncation errors enabled.
Summoner lookup returns CInstanceCOS*, siege/mercenary lookup vectors hold actual
reference-row pointers, and teleport-state calls pass const void* directly. Collection
book lookups take const char*. Related code uses named inventory, reference ID, level,
HP and resource-name fields rather than inherited byte offsets. Fixed-width IDs and
numeric timed-job log slots retain their original meaning.

Measured AMD64 guards now cover composite item jobs, world controllers, Roc leave
handlers and point-arena/NPC data. The complete updated GameServer links as x86 and
passes native_tests/spot_tests. AMD64 still fails in damage contexts and further
storage-operation/object declarations; no AMD64 GameServer EXE is claimed.

Client dungeon block/object declarations also retain x86 guards beside measured
AMD64 offsets. The client_record_tests translation unit compiles those declarations;
their loader remains field-by-field and fixed-width. The AMD64 resource tests pass.

## Native launcher build and focused validation

Silkroad.exe now builds as AMD64 (PE 0x8664) in build/x64/Client and as x86
(PE 0x014C) in build/x86/Client. Measured native guards cover its MFC UI classes,
network data, peer table, file-transfer policies and archive streams. Original x86
layout guards are retained. Wire IDs, file headers and resource structures remain fixed-width.

CAutoFileManager accepts PFN_FM_CALLBACK directly on both architectures. PackCallback
has the actual three-argument callback signature; callers no longer truncate function
addresses. gfx_tests links the production DLL owner, loads the actual GFX DLL, checks
manager ownership, triggers the callback through the DLL and verifies release/unload,
alongside the existing plain-file and encrypted-PK2 persistence tests. These pass on x86
and AMD64. No test opens a live game resource container.

The network start context preserves HWND, and the launcher/client decimal command-line
handshake shares native-width formatting/parsing. client_record_tests checks a value with
nonzero upper pointer bits on AMD64, including parsing followed by ordinary client arguments.
ShellExecute status comparisons also retain their native result width.

test_launcher_resources.py verifies the PE machine, seven dialog templates and main icon
of both launcher outputs by mapping resources without executing application code. GUI startup,
patch-server connectivity, launching the game and live SQL/gameplay remain untested.

Remaining unbuilt AMD64 programs: SR_GameServer.exe and sro_client.exe. The complete target
must continue reporting failure until both build and all required runtime dependencies and
integration checks are satisfied.

## Client effect declaration and lifetime checks

The IInterfaceVariable/SIFTVariable, effect reference/group/element and render-data
memory declarations now retain their original x86 guards beside measured AMD64 guards.
The effect lists retain their actual compiler pointer-to-member representation, including
40-byte lists of complete groups and 56-byte lists of forward-declared elements on AMD64.
Render vertices remain 24 bytes and serialized render states remain nine DWORDs (36 bytes).
SEFRenderData serializes resource names/counts separately, never native resource pointers.

client_record_tests now links the real CEERefObject and engine pool implementations. It
checks immediate/deferred retirement, virtual retirement-hook dispatch, intrusive-list
insert/remove/pop/clear, full-width launcher handles and the original resource archive
round trips. These tests pass on both architectures. Variant payload copying and rendering
are not covered; the inherited SIFTVariable shallow-copy issue remains documented in its header.

The next observed game-client failures are further effect/engine declarations and native
pointer assumptions. sro_client.exe remains unbuilt on AMD64; successful tests of these
components do not imply a working client.

## Damage, party and interaction context follow-up

The damage virtual dispatch chain preserves native attacker/hit-context pointers across
players, NPCs, mobs, COS and world controllers. Numeric damage amounts and flags retain
their original widths. The inherited self-hit result can carry the hit context, so the
local result also uses INT_PTR. Death-result pointers, dealt-damage context and related
world-controller target/error pointers no longer pass through 32-bit argument slots.
Party output takes a local pointer, quest-name achievement lookup takes const char*, and
interaction/drop calls preserve the native pointer arguments while keeping IDs/counts DWORD.

Storage-operation, summoned-COS and pet timed-job declarations have measured AMD64 guards
with the x86 guards retained. The character member-function-pointer guard accounts for the
native multiple-inheritance representation. The skill-parameter presence helper now tests
for NULL directly instead of narrowing a pointer to DWORD; owner presence checks do likewise.

GObjChar.cpp and GCharAbnormalStatusMgr.cpp pass native syntax compilation. The complete
updated GameServer links on x86 and native_tests, spot_tests and client_record_tests all
pass. The newest AMD64 GameServer attempt still fails at GCharAutoCommandActor.cpp lines
970/1044: automatic-command pointers enter the inherited DWORD event/AI dispatch interface.
That event route and additional not-yet-compiled source still require migration. No native
GameServer or game-client runtime success is claimed.

## Latest complete-target audit

The complete AMD64 build verifies 29 produced EXE/DLL paths with machine 0x8664,
including the native launcher, SMC/plugins, seven server programs and CertificationServer.
The two missing required outputs are exactly:

- build/x64/ServerFiles/SR_GameServer.exe
- build/x64/Client/sro_client.exe

Fast-complete.json records success=false and the compiler failures. In the complete graph,
further inventory-operation sources are reached: GPCInventoryOP.cpp still has an inherited
in-use-flag offset guard, a PCData pointer passed through the DWORD linked-storage interface,
and a raw owner/parameter offset and truncated modifier key. These require a coordinated
storage-interface/caller port; widening a cast at the final use would lose the original address.
The separate GameServer attempt also records the automatic-command event/AI dispatch blockers.
Neither executable has been replaced with an x86 file or a placeholder.

The public build root contains only x64/ and x86/. Logs and build reports remain under each
architecture's _Build directory. All source changes through the verified damage/client-effect
batch are published on the fork's development branch.

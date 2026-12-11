# AMD64 migration status

Upstream baseline: `438cdc709afe55e323c835a49fc3a654b6e18c54`.
Goal: native x64 server modules. **Not achieved by the tooling setup.**

## Verified baseline

- All eight x86 server executables built successfully through the fork wrapper:
  GatewayServer, DownloadServer, MachineManager, FarmManager, AgentServer, GlobalManager,
  SR_ShardManager and SR_GameServer.
- Their COFF machine fields were verified as `0x014C`; outputs are in `build/x86/fast/bin`.
- Both root CMD and PowerShell wrappers were also verified from outside the source directory.
- Local integration tests passed for upstream review, a merge without a commit, backup branch
  creation, conflict handling, merge abort, and rejection of an uncommitted working tree.
- No server was started and no database or live-client compatibility test was performed.

## Verified blockers

An actual GatewayServer compile with the installed Visual Studio AMD64 compiler and Windows
SDK fails in the existing C++ declarations. Examples:

- `JMX_Library/BSLib/thread/ServiceObject.h`: fixed x86 size/offset assertions.
- `JMX_Library/BSLib/thread/ThreadManager.h:41`: fixed x86 layout assertion, followed by
  more layout assertions at lines 70-74 and 118-121.
- `JMX_Library/BSLib/PoolStl.h`: the code depends on VC2005 STL object layouts. Modern STL
  ABI differences must be reviewed independently of pointer width.
- `JMX_Library/BSLib/DB/Database.cpp:890`: casts a string buffer pointer to DWORD.
- `targets.py`: `/INCLUDE` roots contain x86-decorated symbols. These require x64 symbol
  names or redesigned explicit retention once compilation reaches the link stage.
- Local original DLLs must be audited: a native AMD64 process cannot load an x86 DLL.
  Each required dependency needs an AMD64 build, replacement, or an explicit process boundary.

The local runtime inventory found 22 EXE/DLL files, all x86. A concrete external dependency is
`XTrap4Server.dll`: `JMX_CommonServers/AgentServer/XTrap.cpp:35` loads it in-process;
`XTrap_Initialize` fails when loading fails. The repository contains the interface/wrapper,
not the implementation source needed to rebuild that DLL. A compatible AMD64 implementation
is required to preserve this behavior in an entirely native AMD64 deployment. The existing
`AGENT_XTRAP_DETECTION_OFF` option does not remove the DLL load or its initialization.
No anti-cheat checks were disabled as part of the tooling setup.

The static source inventory examined 4,255 C/C++ files and matched 13,043 layout assertion
lines, 2,551 possible pointer-to-32-bit conversion lines, 500 raw-offset candidates, and eight
inline-assembly candidates. These counts include all upstream source scopes and possible
false positives; they are not a count of confirmed server defects.

The generator preserves assertions and treats pointer truncation warnings C4302/C4311/C4312
as errors. It deliberately does not claim that bypassing assertions is a port.
The currently selected modern compiler/SDK is discovered from the local Visual Studio install;
pin their versions once the source compiles, before distributing release binaries.

## Reproduce

```powershell
.\Build-Project.ps1 -Architecture x64 -Target gateway
python project\audit_architecture.py --runtime C:\Joymax_Bins_VT\ServerFiles
```

Full compiler logs: `build/logs/x64-*.log`.
Inventory with paths and line numbers: `build/reports/architecture.tsv` and `.json`.
The inventory uses text matching: comments and correct fixed-width layouts may appear.
It is a review queue, not a count of confirmed defects.

## Required sequence

1. Preserve a passing x86 baseline for behavioral comparison.
2. Separate ABI-dependent in-memory models from explicit-width packet and file structures.
3. Port BSLib allocators, STL dependencies, task/thread structures, pointer conversions and DB
   bindings. Replace or recalculate each in-memory assertion with evidence; preserve wire/file
   assertions. Confirm allocation/free and concurrent task ownership with runtime tests.
4. Port BSNet and framework IOCP callbacks, completion keys and handles; test packet exchange
   against the existing client without changing protocol widths.
5. Port Gateway/Download/Machine/Farm/Agent/Global/Shard, then GameServer, including third-party
   DLL dependencies. Update x86-only link roots and binary resource assumptions.
6. Verify COFF machine `0x8664` for every required EXE/DLL; then test startup, database access,
   authentication, character login, world loading, movement, combat and disconnect/reconnect.

Client, SMC and additional tools in upstream are separate migration scopes. The current
PowerShell entry point exposes the requested server targets only. Their presence in the
upstream solution does not mean they have been ported to x64.

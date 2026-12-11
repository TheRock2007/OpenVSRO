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

Only build/x64 and build/x86 exist at the build root. Each architecture owns its binaries,
objects, libraries, logs, reports, requests, tests and Rust cache. Fast/Release share this
architecture directory; Ninja rebuilds when flags/defines change. The IDE configurations use
these same commands and paths, including the bin/SMPlugins subdirectory.

An actual full AMD64 attempt fails, and the driver records success=false rather than treating
old or partial outputs as a successful build. Required outputs are verified individually by
COFF machine field, including detection of missing files.

## Verified successful work

- The x86 server_suite built 28 outputs with machine 0x014C: eight server EXEs, smc.exe,
  CommonGuiControl.dll, all 16 SMC plugins, GFXFileManager.dll and ServerFrameworkRes.dll.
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

## Remaining source and dependency blockers

The full, client and SMC AMD64 targets were each attempted:

| Target | Current observed blocker |
|---|---|
| complete | In-memory x86 size/offset assertions in BSLib/file/IFile.h:107 and related file classes |
| smc_all | The same unported shared file/framework declarations, before the full SMC build can complete |
| client | The legacy ClientStl/xmemory and custom allocator implementation do not compile against the selected modern STL; further client object layout and DirectX/MFC work remains |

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
disabled. Launcher also needs a matching native ATL/MFC toolset; modern compiler selection
alone does not resolve either source ABI or external binary compatibility.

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

Logs: build/<architecture>/logs. Required-output and success reports:
build/<architecture>/reports/Fast-<target>.json. Examples include Fast-complete.json,
Fast-client.json, Fast-smc_all.json, Fast-certification.json and Fast-server_suite.json.
The report also records the compiler and SDK selected by the environment.
Runtime dependency inventory: build/x64/reports/runtime-dependencies.json.
Reviewed external changes and withheld requests: project/PR-REVIEW.md.

# Development workflow

Local source: `C:\Joymax_Bins_VT\SRC_VSRO_188`. All project documentation and script messages
are in English. Develop on `development`; preserve upstream history through reviewed merges.

## Build and prepare

One entry point owns the build: root `build.cmd` calls root `build.ps1`.
There are no separate competing build configurations in project/ or the IDE.

```powershell
./build.ps1
./build.ps1 -Target @('servers','gameserver','smc_all','framework_resources')
./build.ps1 -Target client
./build.ps1 -Target gameserver,client -KeepGoing
./build.ps1 -Target launcher
./build.ps1 -Configuration Release -Rebuild
./build.ps1 -Architecture x86 -Target server_suite
./build.ps1 -Target native_tests
./build.ps1 -Target smc_tests
./build.ps1 -Target gfx_tests
./build.ps1 -Target client_allocator_tests
./build.ps1 -Target client_record_tests
./build.ps1 -Target engine_pool_tests,client_engine_pool_tests
./build.ps1 -Target spot_tests
./build.ps1 -Target certification_tests
```

The default `complete` target includes the full source build: eight original server modules,
SMC with all 16 plugins, its GUI DLL, the framework resource DLL, GFXFileManager.dll,
sro_client.exe, Silkroad.exe and the Rust CertificationServer.exe.
`server_suite` includes servers, GameServer, SMC/plugins, GFXFileManager and framework resources.
`client_suite` includes sro_client.exe, Silkroad.exe and GFXFileManager.dll.
The program is named sro_client.exe in the source; there is no sto_client.exe target.

Build outputs live only under `build/x64` and `build/x86`.
Each contains ServerFiles, SMC, Certificate and Client product folders.
SMC plugins retain their loader-required SMC/SMPlugins subdirectory. All objects, libraries,
symbols, imports, logs, reports, requests, Rust caches and tests live under _Build/.
Legacy flat output is preserved under _Build/legacy during migration; only matching-architecture
EXE/DLL files are transferred to product folders, without replacing existing product files.
Fast and Release share an architecture directory; command/define changes trigger Ninja rebuilds.
`-Rebuild` cleans the selected target's dependency graph, without deleting other module outputs.
`-KeepGoing` collects independent compiler failures with Ninja `-k 0`; it still returns failure
when any requested product fails. `-Jobs` controls concurrency. Selected binaries are verified by their real PE COFF machine field.
A missing or mismatched required output fails the build.

The installed MSVC v143 toolset is used for the AMD64 C++ migration. The source still uses legacy
hash containers, so selecting a newer toolset alone does not make it compatible. Launcher also
uses pinned official ATL/MFC v143 headers and AMD64 libraries under toolchain/atlmfc/14.44.35207.
The legacy x86 comparison uses the pinned VC2005 compiler.

`Setup-Project.ps1` configures repository-local Git settings, downloads Ninja, prepares pinned
Microsoft D3DX9 and ATL/MFC AMD64 dependencies, and installs portable MSVC-target Rust under toolchain/.
It does not modify the global PATH. `-IncludeX86Baseline` also fetches the legacy compiler.
`-SkipToolchain` changes only repository Git settings. The x64 build bootstraps missing
Ninja/D3DX/ATL/MFC/Rust dependencies when needed. ATL/MFC payload URLs and SHA256 values are pinned in project/mfc-packages.json;
setup verifies the original Microsoft packages before extracting them locally.
Visual Studio C++ and a Windows SDK must be installed.

An actual full C++ x64 build is still blocked by unported source/ABI assumptions and external
libraries. See X64-STATUS.md. Do not disable layout assertions to manufacture a successful build.

## Private runtime configuration and DLLs

```bat
Prepare-Runtime.cmd
Prepare-Runtime.cmd --architecture x86
```

The command preserves existing private configuration, otherwise copies the user's Server.cfg and
SMC .cfg files into ignored runtime/<architecture>. If originals are unavailable, it uses the
placeholder examples in config/. Missing publisher/silk keys are extracted from the user's own
original executables into the private file; keys are not logged or committed.
The Server.cfg writer supports both brace styles and quoted URLs/braces.
The Rust certification XML is copied from an existing local configuration or the supplied
example. Database connection strings and service topology are not guessed.

Configuration is staged by component: ServerFiles/Server.cfg, SMC/*.cfg and
Certificate/Config/Certification.xml. Shared GFXFileManager.dll is verified before being copied
to its SMC/Client consumers. A failed native build does not prevent the independent Rust
certification component from building, but the complete build still returns failure and lists
missing outputs. Normal tool stderr is logged without synthetic PowerShell exceptions.
Original runtime DLLs are inventoried, never copied wholesale into an AMD64 package.
The report is build/<architecture>/_Build/reports/runtime-dependencies.json. It distinguishes available
source builds from legacy binary-only inputs. XTrap4Server.dll is a concrete in-process x86
external dependency with no implementation source in this repository. Server.cfg cannot change
an executable's architecture. No original server configuration or sibling game files are overwritten.

## Cleanup

```bat
Clean.cmd
Clean.cmd -IncludeIDE
```

Cleanup checks resolved absolute paths and tracked files before deleting the generated build
root, stale legacy Cargo outputs, generated compile_commands.json and Python caches.
It handles read-only Git objects created by disposable integration tests.
Only empty build/x64 and build/x86 remain. Source, toolchains, private runtime configuration,
and the sibling Client/DB/ServerFiles/SMC directories are preserved. IncludeIDE also removes .vs.

## Publish a named fix

```bat
Publish-Fix.cmd
Publish-Fix.cmd -Message "Fix gateway disconnect" -Paths "JMX_CommonServers/GatewayServer"
Publish-Fix.cmd -PushOnly
```

Interactive publishing requests a commit name and explicit paths separated by `|`.
PowerShell also accepts arrays: `./Publish-Fix.ps1 -Message "Fix" -Paths @('project','README.md')`.
The index must initially be empty. Common runtime/private data paths are rejected, but this is
not a complete secret scanner; inspect the source diff. A normal push rejects divergent history.
A failed push leaves the commit intact; after authentication use PushOnly.
Authenticate with `git credential-manager github login --username TheRock2007 --browser` and
complete authorization in Edge. Do not put a token into source or scripts.

## Review upstream

```bat
Sync-Upstream.cmd
Sync-Upstream.cmd -Action Integrate
Sync-Upstream.cmd -Action Abort
```

Check fetches the original repository and writes private/reviews/upstream-review.txt.
It reports incoming committed patches and files changed on both branches; uncommitted edits
are not included. `git cherry` identifies identical patches, but partial/adapted fixes may need
manual comparison. PR-REVIEW.md records those cases.
Integrate requires a clean working tree, creates a backup branch and merges without a commit
or push. Resolve conflicts, inspect git diff --cached, build/test, then commit the integration
and publish with PushOnly. Abort cancels a pending merge. No automatic merge or scheduled task
is installed. Do not rebase published history or force-push.

## Validation

```powershell
python project/tests/test_workflow.py
python project/tests/test_server_cfg.py
python project/tests/test_layout.py
python project/tests/test_launcher_resources.py --architecture x64
./build.ps1 -Target native_tests
./build.ps1 -Target smc_tests
./build.ps1 -Target gfx_tests
./build.ps1 -Target client_allocator_tests
./build.ps1 -Target client_record_tests
./build.ps1 -Target engine_pool_tests,client_engine_pool_tests
./build.ps1 -Architecture x86 -Target native_tests
./build.ps1 -Target certification_tests
python project/audit_architecture.py --runtime C:\Joymax_Bins_VT\ServerFiles
```

Architecture inventory matches are review candidates, not confirmed defects. Fixed-width
network/file/database fields must not be blindly widened with in-memory pointers.
Keep formatting, behavior fixes and ABI changes in separate commits. Preserve upstream folder
layout to keep future merges reviewable. Build success does not establish live DB or gameplay
compatibility; no game server is launched as part of the build.

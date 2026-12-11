# OpenVSRO - TheRock2007 fork

Native AMD64 is the development target. The C++ migration is in progress; a configured x64
build is not a claim that every module currently compiles or runs as AMD64.
See [verified status](project/X64-STATUS.md) and [reviewed upstream fixes](project/PR-REVIEW.md).

## Build

```bat
build.cmd
build.cmd -Target server_suite
build.cmd -Target smc_all
build.cmd -Target client
build.cmd -Configuration Release
build.cmd -Architecture x86 -Target server_suite
```

The default is `complete`, `x64`, `Fast`. `complete` includes all source-built server
executables, SMC, its 16 plugins, CommonGuiControl.dll, ServerFrameworkRes.dll,
GFXFileManager.dll, sro_client.exe, Silkroad.exe and CertificationServer.exe.
PowerShell uses the same implementation: `./build.ps1`.
Open `OpenVSRO.sln` in Visual Studio and select `Fast|x64` or `Release|x64`.
The explicit Win32 configurations are retained for the x86 comparison baseline.

## Output layout

```text
build/
  x64/
    bin/              EXE and DLL outputs; SMC plugins are in bin/SMPlugins
    obj/              intermediate compiler files
    lib/              static libraries
    cargo/            Rust compiler cache
    logs/             build logs
    reports/          required outputs and verified PE machine types
    tests/            generated tests and test binaries
  x86/
    ...               the same layout for the x86 baseline
```

There are no additional top-level folders or loose logs inside `build`.
Fast and Release use the same architecture directory; Ninja rebuilds objects when flags change.
A successful build verifies every selected required EXE/DLL, not just files left by an older build.

## Setup, configuration and cleanup

```powershell
./Setup-Project.ps1
./Setup-Project.ps1 -IncludeX86Baseline
./Prepare-Runtime.cmd
./Clean.cmd
```

Setup prepares pinned build dependencies inside `toolchain/` without changing the global PATH.
Private Server.cfg and SMC configuration live in ignored `runtime/x64` or `runtime/x86`.
Existing originals are preserved; key extraction reads the user's original binaries without
printing their keys. Database topology and connection strings still require valid local values.
See [configuration examples](config/Server.cfg.example) and [workflow details](project/README.md).

Clean deletes known generated output and caches, preserving source, downloaded toolchains,
private runtime configuration, and the sibling Client, DB, ServerFiles and SMC directories.
Use `Clean.cmd -IncludeIDE` to include the generated Visual Studio cache.

## Git workflow

```bat
Sync-Upstream.cmd
Sync-Upstream.cmd -Action Integrate
Publish-Fix.cmd
```

Development branch: `development`. `origin` is TheRock2007/OpenVSRO; `upstream` is
OpenVSRO/OpenVSRO. Upstream integration creates a backup and stops before committing.
Publishing uses explicit paths and a commit name, and never force-pushes.

This research project is not affiliated with Joymax. Original game binaries, data, database
content and credentials are not included in the repository. The inherited technical background
is in docs/INSTALL.md and docs/PORTING_RULES.md; use the commands above for this fork.

# TheRock2007 development workflow

Local source directory: `C:\Joymax_Bins_VT\SRC_VSRO_188`.

`origin` is TheRock2007/OpenVSRO. `upstream` is OpenVSRO/OpenVSRO.
Develop on `development`; keep `master` as the original baseline.
Use a separate, clearly named commit for each fix. Review upstream changes before implementing
the same behavior locally.

## Set up another machine

```powershell
git clone --branch development https://github.com/TheRock2007/OpenVSRO.git
cd OpenVSRO
.\Setup-Project.ps1
```

Setup configures Git inside this repository only, disables pushes to upstream, and downloads
the pinned portable VC2005 compiler and Ninja. For Git configuration only, use `-SkipToolchain`.
Install Visual Studio with Desktop development with C++ and a Windows SDK for the x64 harness.

## Build

PowerShell, from the source directory:

```powershell
.\Build-Project.ps1 -Architecture x86
.\Build-Project.ps1 -Architecture x86 -Target gateway
.\Build-Project.ps1 -Architecture x86 -Release
.\Build-Project.ps1 -Architecture x64 -Target gateway
```

Command Prompt:

```bat
Build-Project.cmd -Architecture x86
Build-Project.cmd -Architecture x64 -Target gateway
```

The default architecture is x64. **This is an experimental migration harness, not a working
x64 server.** The inherited C++ source targets x86. Selecting a compiler cannot fix pointer
widths, object layouts, STL ABI assumptions, or third-party DLLs.
Layout assertions remain enabled. Do not disable them to make the build pass.
After a successful build, the wrapper verifies the actual COFF machine field of every output
EXE/DLL. The default server targets are `servers` and `gameserver`.

| Directory | Purpose |
|---|---|
| `build/x86/fast/bin` | Fast x86 build, selected by `-Architecture x86` |
| `build/x86/release/bin` | x86 build with the original optimization settings and LTCG |
| `build/x64/fast/bin` | Experimental AMD64 outputs, once C++ migration blockers are fixed |
| `build/logs` | Separate log for each build attempt |
| `build/reports` | Upstream review and architecture reports |
| `project` | Fork tooling, separate from upstream build scripts |

`-Jobs 8` limits parallel compilation; change it to suit the machine.
On this machine, VC2005's manifest tool crashes with an access violation while embedding
resources. The wrapper discovers a modern Windows SDK `mt.exe` and uses it with the original
VC2005 compiler. Upstream `build.cmd` does not apply this workaround; use `Build-Project.cmd`.

The sibling Client, DB, ServerFiles and SMC directories remain outside Git. Builds do not copy
outputs into them. Compilation success does not establish runtime compatibility: startup,
database and protocol testing are separate requirements.

## Publish a named fix

```bat
Publish-Fix.cmd
Publish-Fix.cmd -Message "Fix gateway disconnect" -Paths "JMX_CommonServers/GatewayServer"
Publish-Fix.cmd -PushOnly
```

The interactive command requests a commit name and explicit file/folder paths. Separate multiple
paths with `|`. PowerShell also supports arrays:

```powershell
.\Publish-Fix.ps1 -Message "Fix gateway disconnect" -Paths @('JMX_CommonServers/GatewayServer', 'project')
```

The script checks staged paths, creates a commit, and pushes only to `origin/development`.
It rejects common runtime configuration, database and private-data paths. This path check is
not a complete secret scanner: inspect the diff before publishing source changes.
No automatic force-push, reset, or remote merge is performed.
If push fails, the commit remains local. Complete authentication and run `-PushOnly`.

Authenticate once with:

```bat
git credential-manager github login --username TheRock2007 --browser
```

Complete the account authorization yourself in Edge. Never store a token in source files or
scripts. Git uses Windows Credential Manager independently of the browser's signed-in session.

## Review upstream fixes

```bat
Sync-Upstream.cmd
Sync-Upstream.cmd -Action Integrate
Sync-Upstream.cmd -Action Abort
```

The default Check action fetches upstream and reports incoming commits and overlapping files.
It compares committed history; uncommitted changes are not included in the overlap report.
`git cherry` marks equivalent local patches with `-` and incoming patches with `+`.
Rewritten or combined fixes may not be recognized as equivalent; review the actual diff.

Integrate requires a clean working tree, creates a backup branch, and starts a merge without
committing or pushing. It stops on conflicts. Resolve conflicts, inspect the staged diff, and
run the relevant build and behavior checks before committing:

```bat
git diff --cached
git commit -m "Merge reviewed upstream fixes"
Publish-Fix.cmd -PushOnly
```

Abort cancels a pending merge. Backup branches preserve the pre-integration commit.
No automatic merge or scheduled task is installed. Run Check when the original developer
publishes a fix, or ask the agent to review it. Preserve merge history; do not rebase published
commits or force-push. Merge history prevents replaying the same commits, but does not replace
review of overlapping behavior changes.

## Source organization and x64 work

Preserve upstream folder names and formatting to keep future merges manageable. Avoid whole-tree
reformatting. Keep formatting changes, ABI migration and behavior fixes in separate commits.
All project documentation, code comments and script messages must be in English.

Read `docs/INSTALL.md` and `docs/PORTING_RULES.md` for the inherited source assumptions.
The project's final target is AMD64; upstream's VC2005 compatibility rules do not mean that
the x64 migration is complete. See `project/X64-STATUS.md` for verified blockers.

Regenerate the source and local runtime architecture inventory:

```powershell
python project\audit_architecture.py --runtime C:\Joymax_Bins_VT\ServerFiles
```

The reports remain under ignored `build/reports`. Text matches are review candidates, not
confirmed bugs; fixed-width network and file structures may need to remain unchanged on x64.

Validate the integration workflow without network access or changes to user repositories:

```powershell
python project\tests\test_workflow.py
```

# Fork development rules

- Development branch: `development`. Push only to `origin` (TheRock2007/OpenVSRO).
- `upstream` is OpenVSRO/OpenVSRO. Fetch and review its changes; never push to it.
- The requested final architecture is AMD64. The inherited C++ source is x86/VC2005.
- The x64 generator is a migration harness. Never describe the server as x64-ready until
  every required module builds as AMD64 and interoperability/runtime tests pass.
- Do not disable C_ASSERT/static_assert or blindly replace DWORD/int with pointer-sized types.
  Distinguish in-memory pointers from fixed-width network, database, and file data.
- Keep additions in `project/` where possible. Preserve upstream file layout and formatting.
- Use small commits for actual behavior changes. Do not mix wholesale formatting with fixes.
- Use merge history for upstream integration; inspect patch equivalence before cherry-picking.
- Keep all runtime configs, credentials, binaries, database files and dumps out of commits.
- Root build.cmd/build.ps1 are the only build entry point. Default: complete, AMD64, Fast.
- The build root may contain only x64/ and x86/. Keep all logs, reports, caches and intermediates
  under the relevant architecture folder. Never recreate build/artifacts or loose build logs.
- Fast and Release share build/<architecture>; Ninja tracks the active flags and rebuilds.
- Group runnable outputs under ServerFiles/, SMC/ (with SMPlugins/), Certificate/ and Client/
  inside each architecture. Put all build internals under _Build/. Do not recreate flat bin/.
- Never overwrite sibling ServerFiles/Client/SMC/DB. Private configurations live in runtime/.
- Build the x86 comparison with `build.cmd -Architecture x86 -Target server_suite`.
- Full native target: `build.cmd`; client target: `build.cmd -Target client`.
- Cleanup entry point: Clean.cmd. Preserve source, toolchains and private runtime config.
- All project documentation, code comments and script messages must be in English.
- Review `project/README.md` and `project/X64-STATUS.md` for commands and verified limits.

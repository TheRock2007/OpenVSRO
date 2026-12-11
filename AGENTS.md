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
- Build outputs belong under `build/`; never overwrite sibling ServerFiles/Client/SMC/DB.
- Build the x86 baseline with `Build-Project.cmd -Architecture x86`.
- Try the x64 port with `Build-Project.cmd -Architecture x64 -Target gateway`.
- All project documentation, code comments and script messages must be in English.
- Review `project/README.md` and `project/X64-STATUS.md` for commands and verified limits.
